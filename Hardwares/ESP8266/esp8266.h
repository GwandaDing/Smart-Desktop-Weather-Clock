#ifndef __ESP8266_H
#define __ESP8266_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ESP8266 (AT 固件) 串口驱动
 *
 * 默认使用 USART3: PB10 = USART3_TX -> ESP8266 RXD
 *                   PB11 = USART3_RX <- ESP8266 TXD
 * 这是正点原子探索者 F407 板载 ATK-ESP8266 模块座的默认接法。
 * 如果你的模块接在别的串口, 请同时修改:
 *   1. 本文件中的引脚宏
 *   2. esp8266.c 中串口外设/时钟/中断函数名
 */

#define ESP8266_GPIO_PORT        GPIOB
#define ESP8266_TX_PIN           GPIO_PIN_10
#define ESP8266_RX_PIN           GPIO_PIN_11
#define ESP8266_BAUDRATE         115200

typedef void (*esp8266_pump_cb_t)(void);

/* 初始化串口和接收中断; pump 是阻塞等待期间被周期调用的回调(用来刷新 LVGL) */
void esp8266_init(esp8266_pump_cb_t pump);

/* 连接 WiFi, 成功返回 1 */
uint8_t esp8266_connect_wifi(const char *ssid, const char *password, uint32_t timeout_ms);

/*
 * 发送 HTTP GET 请求并把响应(含 HTTP 头)收到 response 中, 成功返回 1。
 * timeout_ms: 整次请求超时; idle_ms: 响应数据空闲判定时间。
 */
uint8_t esp8266_http_get(const char *host, uint16_t port, const char *path,
                         char *response, uint16_t resp_max,
                         uint32_t timeout_ms, uint32_t idle_ms);

/* 关闭 TCP 连接 */
void esp8266_close_tcp(void);

#ifdef __cplusplus
}
#endif

#endif /* __ESP8266_H */
