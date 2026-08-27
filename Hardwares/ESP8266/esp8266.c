#include "esp8266.h"

#include "stm32f4xx_hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* 串口外设配置(如需换串口, 改这里)                                    */
/* ------------------------------------------------------------------ */
#define ESP8266_USART        USART3
#define ESP8266_USART_IRQn   USART3_IRQn
#define ESP8266_GPIO_CLK     __HAL_RCC_GPIOB_CLK_ENABLE
#define ESP8266_USART_CLK    __HAL_RCC_USART3_CLK_ENABLE

#define RING_SIZE    1024
#define TX_BUF_SIZE  512
#define SCAN_SIZE    40

static UART_HandleTypeDef s_huart;

static volatile uint8_t  s_rx_ring[RING_SIZE];
static volatile uint16_t s_rx_head = 0;   /* 写指针(中断里推进) */
static volatile uint16_t s_rx_tail = 0;   /* 读指针 */
static volatile uint8_t  s_rx_slot = 0;

static char s_tx_buf[TX_BUF_SIZE];
static esp8266_pump_cb_t s_pump = NULL;

/* ------------------------------------------------------------------ */
/* 底层收发                                                             */
/* ------------------------------------------------------------------ */

static void pump(void)
{
  if (s_pump != NULL)
  {
    s_pump();
  }
}

static void uart_write_str(const char *s)
{
  HAL_UART_Transmit(&s_huart, (uint8_t *)s, (uint16_t)strlen(s), 2000);
}

static void uart_write_raw(const char *s, uint16_t len)
{
  HAL_UART_Transmit(&s_huart, (uint8_t *)s, len, 2000);
}

static uint8_t rx_avail(void)
{
  return (uint8_t)(s_rx_head != s_rx_tail);
}

static char rx_read(void)
{
  char c = (char)s_rx_ring[s_rx_tail];
  s_rx_tail = (uint16_t)((s_rx_tail + 1) % RING_SIZE);
  return c;
}

static void rx_flush(void)
{
  s_rx_head = 0;
  s_rx_tail = 0;
}

/*
 * 行匹配等待: 逐行扫描 AT 响应, 某行包含 expect 则成功;
 * fail_on_err 时, 遇到 ERROR/FAIL/busy/CLOSED 直接判失败。
 */
static uint8_t esp_wait_line(const char *expect, uint32_t timeout_ms, uint8_t fail_on_err)
{
  static char line[128];
  static uint16_t len = 0;
  uint32_t start = HAL_GetTick();

  len = 0;
  while (HAL_GetTick() - start < timeout_ms)
  {
    while (rx_avail())
    {
      char c = rx_read();
      if (c == '\n')
      {
        line[len] = '\0';
        if (fail_on_err &&
            (strstr(line, "ERROR") || strstr(line, "FAIL") || strstr(line, "Fail") ||
             strstr(line, "busy p") || strstr(line, "CLOSED")))
        {
          len = 0;
          return 0;
        }
        if (strstr(line, expect) != NULL)
        {
          len = 0;
          return 1;
        }
        len = 0;
      }
      else if (len < sizeof(line) - 1)
      {
        line[len++] = c;
      }
    }
    pump();
  }
  len = 0;
  return 0;
}

/* 等待 CIPSEND 的 '>' 提示符(任意字节匹配, 不带换行) */
static uint8_t esp_wait_prompt(uint32_t timeout_ms)
{
  uint32_t start = HAL_GetTick();
  while (HAL_GetTick() - start < timeout_ms)
  {
    while (rx_avail())
    {
      if (rx_read() == '>')
      {
        return 1;
      }
    }
    pump();
  }
  return 0;
}

/*
 * 收集 +IPD,<len>:<data> 帧数据。
 * 返回收集到的字节数(写入 out 并追加 '\0')。
 */
static uint16_t ipd_collect(char *out, uint16_t max, uint32_t idle_ms, uint32_t total_ms)
{
  enum
  {
    IPD_SCAN,
    IPD_COPY
  } state = IPD_SCAN;

  char scan[SCAN_SIZE];
  uint16_t slen = 0;
  uint32_t remain = 0;
  uint16_t olen = 0;
  uint32_t start = HAL_GetTick();
  uint32_t last = start;

  while (HAL_GetTick() - start < total_ms)
  {
    uint8_t got = 0;

    while (rx_avail())
    {
      char c = rx_read();
      got = 1;
      last = HAL_GetTick();

      if (state == IPD_SCAN)
      {
        if (slen < SCAN_SIZE - 1)
        {
          scan[slen++] = c;
        }
        else
        {
          memmove(scan, scan + 1, SCAN_SIZE - 2);
          scan[SCAN_SIZE - 2] = c;
          slen = SCAN_SIZE - 1;
        }
        scan[slen] = '\0';

        char *p = strstr(scan, "+IPD,");
        if (p != NULL)
        {
          char *colon = strchr(p + 5, ':');
          if (colon != NULL)
          {
            *colon = '\0';
            remain = strtoul(p + 5, NULL, 10);
            state = IPD_COPY;

            /* ':' 之后可能已经缓冲了部分载荷字节, 先取走 */
            p = colon + 1;
            while (*p != '\0' && remain > 0)
            {
              if (olen < max - 1)
              {
                out[olen++] = *p;
              }
              remain--;
              p++;
            }
            slen = 0;
          }
        }
      }
      else /* IPD_COPY */
      {
        if (remain > 0)
        {
          if (olen < max - 1)
          {
            out[olen++] = c;
          }
          remain--;
        }
        else
        {
          state = IPD_SCAN;
        }
      }
    }

    if (!got)
    {
      if (HAL_GetTick() - last >= idle_ms)
      {
        break;
      }
      pump();
    }
  }

  out[olen] = '\0';
  return olen;
}

/* ------------------------------------------------------------------ */
/* 对外接口                                                             */
/* ------------------------------------------------------------------ */

void esp8266_init(esp8266_pump_cb_t pump)
{
  GPIO_InitTypeDef gpio = {0};

  s_pump = pump;

  ESP8266_GPIO_CLK();
  ESP8266_USART_CLK();

  gpio.Pin       = ESP8266_TX_PIN | ESP8266_RX_PIN;
  gpio.Mode      = GPIO_MODE_AF_PP;
  gpio.Pull      = GPIO_PULLUP;
  gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
  gpio.Alternate = GPIO_AF7_USART3;
  HAL_GPIO_Init(ESP8266_GPIO_PORT, &gpio);

  s_huart.Instance                    = ESP8266_USART;
  s_huart.Init.BaudRate               = ESP8266_BAUDRATE;
  s_huart.Init.WordLength             = UART_WORDLENGTH_8B;
  s_huart.Init.StopBits               = UART_STOPBITS_1;
  s_huart.Init.Parity                 = UART_PARITY_NONE;
  s_huart.Init.Mode                   = UART_MODE_TX_RX;
  s_huart.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
  s_huart.Init.OverSampling           = UART_OVERSAMPLING_16;
  HAL_UART_Init(&s_huart);

  HAL_NVIC_SetPriority(ESP8266_USART_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(ESP8266_USART_IRQn);

  rx_flush();
  HAL_UART_Receive_IT(&s_huart, (uint8_t *)&s_rx_slot, 1);
}

uint8_t esp8266_connect_wifi(const char *ssid, const char *password, uint32_t timeout_ms)
{
  uint8_t ok;

  rx_flush();
  uart_write_str("AT+CWMODE=1\r\n");
  esp_wait_line("OK", 3000, 0);

  rx_flush();
  snprintf(s_tx_buf, sizeof(s_tx_buf), "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);
  uart_write_str(s_tx_buf);

  ok = esp_wait_line("WIFI GOT IP", timeout_ms, 1);
  if (!ok)
  {
    /* 可能已经连上了, 模块直接回 OK */
    ok = esp_wait_line("OK", 2000, 1);
  }
  return ok;
}

uint8_t esp8266_http_get(const char *host, uint16_t port, const char *path,
                         char *response, uint16_t resp_max,
                         uint32_t timeout_ms, uint32_t idle_ms)
{
  uint8_t ok = 0;
  uint16_t req_len;
  static char req[512];

  rx_flush();
  snprintf(s_tx_buf, sizeof(s_tx_buf), "AT+CIPSTART=\"TCP\",\"%s\",%u\r\n", host, port);
  uart_write_str(s_tx_buf);

  if (!esp_wait_line("CONNECT", 8000, 1))
  {
    if (!esp_wait_line("OK", 2000, 1))
    {
      esp8266_close_tcp();
      return 0;
    }
  }

  req_len = (uint16_t)snprintf(req, sizeof(req),
                               "GET %s HTTP/1.1\r\n"
                               "Host: %s\r\n"
                               "User-Agent: STM32F407-Ornament/1.0\r\n"
                               "Connection: close\r\n"
                               "\r\n",
                               path, host);

  rx_flush();
  snprintf(s_tx_buf, sizeof(s_tx_buf), "AT+CIPSEND=%u\r\n", req_len);
  uart_write_str(s_tx_buf);
  if (!esp_wait_prompt(8000))
  {
    esp8266_close_tcp();
    return 0;
  }

  uart_write_raw(req, req_len);

  /* 等响应: 先等一小段头, 再收集 +IPD 数据 */
  if (ipd_collect(response, resp_max, idle_ms, timeout_ms) > 0)
  {
    ok = 1;
  }

  esp8266_close_tcp();
  return ok;
}

void esp8266_close_tcp(void)
{
  rx_flush();
  uart_write_str("AT+CIPCLOSE\r\n");
  esp_wait_line("OK", 2000, 0);
}

/* ------------------------------------------------------------------ */
/* 串口中断                                                             */
/* ------------------------------------------------------------------ */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == ESP8266_USART)
  {
    uint16_t next = (uint16_t)((s_rx_head + 1) % RING_SIZE);
    if (next != s_rx_tail)
    {
      s_rx_ring[s_rx_head] = s_rx_slot;
      s_rx_head = next;
    }
    /* 环形缓冲满时丢弃该字节, 但必须继续接收, 否则串口会停收 */
    HAL_UART_Receive_IT(&s_huart, (uint8_t *)&s_rx_slot, 1);
  }
}

void USART3_IRQHandler(void)
{
  HAL_UART_IRQHandler(&s_huart);
}
