#include "app_weather.h"

#include "app_config.h"
#include "app_time.h"
#include "http_client.h"

#include "cJSON.h"

#include <stdio.h>
#include <string.h>

static app_weather_t s_weather;
static uint8_t s_seq = 0;

static void code_to_text(int code, int night, app_weather_t *w)
{
  switch (code)
  {
    case 0:
      strcpy(w->desc, "晴");
      w->icon = night ? WICON_MOON : WICON_SUN;
      break;
    case 1:
      strcpy(w->desc, "少云");
      w->icon = night ? WICON_MOON : WICON_SUN;
      break;
    case 2:
      strcpy(w->desc, "多云");
      w->icon = WICON_CLOUD;
      break;
    case 3:
      strcpy(w->desc, "阴");
      w->icon = WICON_CLOUD;
      break;
    case 45:
    case 48:
      strcpy(w->desc, "雾");
      w->icon = WICON_FOG;
      break;
    case 51:
    case 53:
    case 55:
    case 56:
    case 57:
      strcpy(w->desc, "毛毛雨");
      w->icon = WICON_RAIN;
      break;
    case 61:
    case 66:
    case 67:
      strcpy(w->desc, "小雨");
      w->icon = WICON_RAIN;
      break;
    case 63:
      strcpy(w->desc, "中雨");
      w->icon = WICON_RAIN;
      break;
    case 65:
      strcpy(w->desc, "大雨");
      w->icon = WICON_RAIN;
      break;
    case 71:
    case 85:
      strcpy(w->desc, "小雪");
      w->icon = WICON_SNOW;
      break;
    case 73:
    case 86:
      strcpy(w->desc, "中雪");
      w->icon = WICON_SNOW;
      break;
    case 75:
    case 77:
      strcpy(w->desc, "大雪");
      w->icon = WICON_SNOW;
      break;
    case 80:
    case 81:
    case 82:
      strcpy(w->desc, "阵雨");
      w->icon = WICON_RAIN;
      break;
    case 95:
    case 96:
    case 99:
      strcpy(w->desc, "雷阵雨");
      w->icon = WICON_THUNDER;
      break;
    default:
      strcpy(w->desc, "多云");
      w->icon = WICON_CLOUD;
      break;
  }
}

uint8_t app_weather_fetch(void)
{
  char path[160];
  char *body = NULL;
  uint16_t blen = 0;
  app_weather_t tmp;
  int night = 0;

  memset(&tmp, 0, sizeof(tmp));

  snprintf(path, sizeof(path), APP_WEATHER_PATH_PATTERN, APP_LATITUDE, APP_LONGITUDE);

  if (!http_get_body(APP_WEATHER_HOST, 80, path, &body, &blen, 15000))
  {
    return 0;
  }

  cJSON *root = cJSON_Parse(body);
  if (root == NULL)
  {
    return 0;
  }

  const cJSON *cw = cJSON_GetObjectItemCaseSensitive(root, "current_weather");
  if (cw == NULL || !cJSON_IsObject(cw))
  {
    cJSON_Delete(root);
    return 0;
  }

  const cJSON *temperature = cJSON_GetObjectItemCaseSensitive(cw, "temperature");
  const cJSON *weathercode = cJSON_GetObjectItemCaseSensitive(cw, "weathercode");
  const cJSON *windspeed   = cJSON_GetObjectItemCaseSensitive(cw, "windspeed");
  const cJSON *wtime       = cJSON_GetObjectItemCaseSensitive(cw, "time");

  if (!cJSON_IsNumber(temperature) || !cJSON_IsNumber(weathercode))
  {
    cJSON_Delete(root);
    return 0;
  }

  tmp.temp = (int16_t)(temperature->valuedouble + 0.5);
  tmp.code = (int16_t)weathercode->valueint;
  tmp.wind = cJSON_IsNumber(windspeed) ? (uint16_t)(windspeed->valuedouble + 0.5) : 0;

  app_datetime_t dt;
  app_rtc_get_datetime(&dt);

  /* 更新时间优先用设备本地时钟记录, 保证与主界面时间一致;
   * 若时钟未校时, 才回退到天气接口返回的时间 */
  if (app_rtc_is_set())
  {
    snprintf(tmp.updated, sizeof(tmp.updated), "%02d:%02d", dt.hour, dt.minute);
  }
  else if (cJSON_IsString(wtime) && wtime->valuestring != NULL && strlen(wtime->valuestring) >= 16)
  {
    memcpy(tmp.updated, wtime->valuestring + 11, 5);
    tmp.updated[5] = '\0';
  }
  else
  {
    strcpy(tmp.updated, "--:--");
  }

  night = (dt.hour >= 19 || dt.hour < 6);

  code_to_text(tmp.code, night, &tmp);
  tmp.valid = 1;

  cJSON_Delete(root);
  s_weather = tmp;
  s_seq++;
  return 1;
}

const app_weather_t *app_weather_get(void)
{
  return &s_weather;
}

uint8_t app_weather_seq(void)
{
  return s_seq;
}
