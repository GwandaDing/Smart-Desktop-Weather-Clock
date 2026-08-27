#include "app_time.h"

#include "app_config.h"
#include "http_client.h"

#include "cJSON.h"
#include "stm32f4xx_hal.h"

#include <stdio.h>
#include <string.h>

static RTC_HandleTypeDef s_hrtc;
static uint8_t s_time_valid = 0;

/* ------------------------------------------------------------------ */
/* 公历 <-> 天数换算 (Howard Hinnant 算法)                              */
/* ------------------------------------------------------------------ */

static uint32_t days_from_civil(int y, unsigned m, unsigned d)
{
  y -= (m <= 2) ? 1 : 0;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (uint32_t)(era * 146097 + doe - 719468);
}

static void civil_from_days(uint32_t z, int *y, unsigned *m, unsigned *d)
{
  z += 719468;
  int era = (int)(z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - (uint32_t)era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int yy = (int)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  unsigned dd = doy - (153 * mp + 2) / 5 + 1;
  unsigned mm = mp + (mp < 10 ? 3 : -9);
  *y = yy + (mm <= 2 ? 1 : 0);
  *m = mm;
  *d = dd;
}

/* 0=周日 ... 6=周六 */
static uint8_t weekday_from_days(uint32_t z)
{
  return (uint8_t)((z + 4) % 7);
}

/* ------------------------------------------------------------------ */
/* RTC 初始化与读写                                                     */
/* ------------------------------------------------------------------ */

void app_rtc_init(void)
{
  RCC_OscInitTypeDef rcc = {0};
  uint32_t rtc_clock;

  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();

  /* 优先使用外部 32.768kHz 晶振(LSE), 没有就退回内部 LSI */
  rcc.OscillatorType = RCC_OSCILLATORTYPE_LSE;
  rcc.LSEState = RCC_LSE_ON;
  if (HAL_RCC_OscConfig(&rcc) == HAL_OK)
  {
    rtc_clock = RCC_RTCCLKSOURCE_LSE;
  }
  else
  {
    memset(&rcc, 0, sizeof(rcc));
    rcc.OscillatorType = RCC_OSCILLATORTYPE_LSI;
    rcc.LSIState = RCC_LSI_ON;
    HAL_RCC_OscConfig(&rcc);
    rtc_clock = RCC_RTCCLKSOURCE_LSI;
  }

  __HAL_RCC_RTC_CONFIG(rtc_clock);
  __HAL_RCC_RTC_ENABLE();

  s_hrtc.Instance = RTC;
  s_hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  if (rtc_clock == RCC_RTCCLKSOURCE_LSE)
  {
    s_hrtc.Init.AsynchPrediv = 127; /* 128 分频 */
    s_hrtc.Init.SynchPrediv  = 255; /* 256 分频 -> 32768/32768 = 1Hz */
  }
  else
  {
    s_hrtc.Init.AsynchPrediv = 124; /* 125 分频 */
    s_hrtc.Init.SynchPrediv  = 255; /* 256 分频 -> 32000/32000 = 1Hz */
  }
  s_hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  s_hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  s_hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  HAL_RTC_Init(&s_hrtc);

  /* 若 RTC 日历已经初始化过(电池后备), 视为已有有效时间 */
  if (s_hrtc.Instance->ISR & RTC_ISR_INITS)
  {
    s_time_valid = 1;
  }
}

void app_rtc_set_epoch(uint32_t epoch_local)
{
  RTC_DateTypeDef date = {0};
  RTC_TimeTypeDef time = {0};
  int y;
  unsigned m, d, rem;
  uint8_t wd;

  civil_from_days(epoch_local / 86400U, &y, &m, &d);
  rem = epoch_local % 86400U;
  wd = weekday_from_days(epoch_local / 86400U);

  date.Year    = (uint8_t)(y - 2000);
  date.Month   = (uint8_t)m;
  date.Date    = (uint8_t)d;
  date.WeekDay = (wd == 0) ? 7 : wd;   /* STM32: 1=周一 ... 7=周日 */

  time.Hours        = (uint8_t)(rem / 3600U);
  time.Minutes      = (uint8_t)((rem % 3600U) / 60U);
  time.Seconds      = (uint8_t)(rem % 60U);
  time.TimeFormat   = RTC_HOURFORMAT_24;
  time.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  time.StoreOperation = RTC_STOREOPERATION_RESET;

  HAL_RTC_SetDate(&s_hrtc, &date, RTC_FORMAT_BIN);
  HAL_RTC_SetTime(&s_hrtc, &time, RTC_FORMAT_BIN);
  s_time_valid = 1;
}

uint8_t app_rtc_is_set(void)
{
  return s_time_valid;
}

void app_rtc_get_datetime(app_datetime_t *dt)
{
  RTC_DateTypeDef date = {0};
  RTC_TimeTypeDef time = {0};

  HAL_RTC_GetTime(&s_hrtc, &time, RTC_FORMAT_BIN);
  HAL_RTC_GetDate(&s_hrtc, &date, RTC_FORMAT_BIN);

  dt->year    = (uint16_t)(2000 + date.Year);
  dt->month   = date.Month;
  dt->day     = date.Date;
  dt->hour    = time.Hours;
  dt->minute  = time.Minutes;
  dt->second  = time.Seconds;
  dt->weekday = date.WeekDay;
}

/* ------------------------------------------------------------------ */
/* HTTP 时间同步                                                        */
/* ------------------------------------------------------------------ */

static int parse_utc_offset(const char *s, int *hours)
{
  int h = 0, m = 0;
  if (s == NULL || strlen(s) < 6)
  {
    return 0;
  }
  if (sscanf(s + 1, "%d:%d", &h, &m) != 2)
  {
    return 0;
  }
  *hours = h + m / 60;
  if (s[0] == '-')
  {
    *hours = -*hours;
  }
  return 1;
}

uint8_t app_time_sync(void)
{
  char *body = NULL;
  uint16_t blen = 0;
  int32_t epoch_utc = -1;
  int tz_hours = APP_TZ_OFFSET_HOURS;
  uint8_t ok = 0;

  /* 接口 1: WorldTimeAPI */
  if (http_get_body("worldtimeapi.org", 80,
                    "/api/timezone/Asia/Shanghai",
                    &body, &blen, 10000))
  {
    cJSON *root = cJSON_Parse(body);
    if (root != NULL)
    {
      const cJSON *unixtime = cJSON_GetObjectItemCaseSensitive(root, "unixtime");
      const cJSON *offset   = cJSON_GetObjectItemCaseSensitive(root, "utc_offset");
      if (cJSON_IsNumber(unixtime))
      {
        epoch_utc = (int32_t)unixtime->valuedouble;
        if (cJSON_IsString(offset) && offset->valuestring != NULL)
        {
          int oh;
          if (parse_utc_offset(offset->valuestring, &oh))
          {
            tz_hours = oh;
          }
        }
        ok = 1;
      }
      cJSON_Delete(root);
    }
  }

  /* 接口 2: 苏宁时间(返回北京时间字符串)兜底 */
  if (!ok)
  {
    if (http_get_body("quan.suning.com", 80, "/getSysTime.do", &body, &blen, 10000))
    {
      cJSON *root = cJSON_Parse(body);
      if (root != NULL)
      {
        const cJSON *t2 = cJSON_GetObjectItemCaseSensitive(root, "sysTime2");
        int y, mo, d, hh, mi, ss;
        if (cJSON_IsString(t2) &&
            sscanf(t2->valuestring, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &hh, &mi, &ss) == 6)
        {
          uint32_t days = days_from_civil(y, (unsigned)mo, (unsigned)d);
          epoch_utc = (int32_t)(days * 86400U + hh * 3600U + mi * 60U + ss);
          tz_hours = APP_TZ_OFFSET_HOURS;   /* 苏宁返回的就是东八区本地时间 */
          ok = 1;
        }
        cJSON_Delete(root);
      }
    }
  }

  if (ok)
  {
    /* 本地时间戳 = UTC + 时区, 再写入 RTC */
    app_rtc_set_epoch((uint32_t)((int64_t)epoch_utc + (int64_t)tz_hours * 3600));
  }

  return ok;
}
