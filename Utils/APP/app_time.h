#ifndef __APP_TIME_H
#define __APP_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  uint16_t year;    /* 如 2026 */
  uint8_t  month;   /* 1-12 */
  uint8_t  day;
  uint8_t  hour;
  uint8_t  minute;
  uint8_t  second;
  uint8_t  weekday; /* 1=周一 ... 7=周日 */
} app_datetime_t;

/* 初始化 STM32 内部 RTC: 优先 LSE, 无晶振自动退回 LSI */
void app_rtc_init(void);

/* 用本地时间戳(自 1970 起的秒数)设置 RTC */
void app_rtc_set_epoch(uint32_t epoch_local);

/* RTC 是否已有有效时间(开机时若后备电池还在走时则为 1) */
uint8_t app_rtc_is_set(void);

/* 读取当前时间 */
void app_rtc_get_datetime(app_datetime_t *dt);

/*
 * 通过 HTTP 同步时间: 先请求 WorldTimeAPI, 失败则请求苏宁时间接口兜底。
 * 成功返回 1, 并把时间写入 RTC。
 */
uint8_t app_time_sync(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_TIME_H */
