#ifndef __APP_WEATHER_H
#define __APP_WEATHER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
  WICON_SUN = 0,
  WICON_MOON,
  WICON_CLOUD,
  WICON_RAIN,
  WICON_SNOW,
  WICON_THUNDER,
  WICON_FOG
} wicon_t;

typedef struct
{
  int16_t  code;     /* WMO weather code */
  int16_t  temp;     /* 摄氏度(整数) */
  uint16_t wind;     /* 风速 km/h */
  char     desc[24]; /* 中文描述 */
  char     updated[8]; /* "HH:MM" */
  wicon_t  icon;
  uint8_t  valid;
} app_weather_t;

/* 请求一次当前天气(Open-Meteo, 无需 Key), 成功返回 1 */
uint8_t app_weather_fetch(void);

/* 获取天气数据与更新序号(序号变化表示有新的天气数据) */
const app_weather_t *app_weather_get(void);
uint8_t app_weather_seq(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WEATHER_H */
