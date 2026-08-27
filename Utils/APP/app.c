#include "app.h"

#include "app_config.h"
#include "app_time.h"
#include "app_ui.h"
#include "app_weather.h"
#include "esp8266.h"
#include "http_client.h"
#include "lvgl.h"
#include "stm32f4xx_hal.h"

static uint32_t s_last_weather_try = 0;
static uint32_t s_last_time_sync = 0;
static uint8_t  s_net_ok = 0;

/* 网络等待期间泵 LVGL, 保持动画 */
static void lv_pump(void)
{
  lv_timer_handler();
}

static uint8_t ensure_wifi(void)
{
  if (!s_net_ok)
  {
    s_net_ok = esp8266_connect_wifi(APP_WIFI_SSID, APP_WIFI_PASSWORD, 10000);
  }
  return s_net_ok;
}

void app_init(void)
{
  app_rtc_init();
  esp8266_init(lv_pump);
  app_ui_init();

  app_ui_boot_msg("正在连接WiFi...");
  s_net_ok = esp8266_connect_wifi(APP_WIFI_SSID, APP_WIFI_PASSWORD,
                                  APP_WIFI_CONNECT_TIMEOUT_MS);

  if (s_net_ok)
  {
    app_ui_boot_msg("正在同步时间...");
    if (app_time_sync())
    {
      s_last_time_sync = HAL_GetTick();
    }
    else if (APP_TIME_RESYNC_S != 0)
    {
      /* 同步失败: 10 分钟后再试一次 */
      s_last_time_sync = HAL_GetTick() - APP_TIME_RESYNC_S * 1000UL + 600UL * 1000UL;
    }

    app_ui_boot_msg("正在获取天气...");
    if (app_weather_fetch())
    {
      s_last_weather_try = HAL_GetTick();
    }
    else
    {
      /* 失败: 把下次尝试时间提前到 APP_WEATHER_RETRY_S 之后 */
      s_last_weather_try = HAL_GetTick() - APP_WEATHER_INTERVAL_S * 1000UL
                          + APP_WEATHER_RETRY_S * 1000UL;
    }
  }
  else
  {
    app_ui_boot_msg("连接失败 正在重试");
    s_last_weather_try = HAL_GetTick() - APP_WEATHER_INTERVAL_S * 1000UL
                         + APP_WEATHER_RETRY_S * 1000UL;
  }

  app_ui_enter_main();
}

void app_poll(void)
{
  uint32_t now = HAL_GetTick();

  /* 每小时更新天气 */
  if (now - s_last_weather_try >= APP_WEATHER_INTERVAL_S * 1000UL)
  {
    if (ensure_wifi() && app_weather_fetch())
    {
      s_last_weather_try = now;
    }
    else
    {
      s_last_weather_try = now - APP_WEATHER_INTERVAL_S * 1000UL
                           + APP_WEATHER_RETRY_S * 1000UL;
    }
  }

  /* 定期校准 RTC */
  if (APP_TIME_RESYNC_S != 0 &&
      now - s_last_time_sync >= APP_TIME_RESYNC_S * 1000UL)
  {
    if (ensure_wifi() && app_time_sync())
    {
      s_last_time_sync = now;
    }
  }
}
