#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/*
 * ============================================================
 *  桌面摆件 - 用户配置区(改这里即可, 不用动其它代码)
 * ============================================================
 */0

/* ---------------- WiFi ---------------- */
#define APP_WIFI_SSID               "Gwanda"
#define APP_WIFI_PASSWORD           "gwandading"
#define APP_WIFI_CONNECT_TIMEOUT_MS 20000UL   /* 开机单次连接超时 */

/* ---------------- 位置与天气 ---------------- */
#define APP_CITY_NAME       "深圳"            /* 显示的城市名(需在字库中, 默认已含主要城市) */
#define APP_LATITUDE        "22.54"           /* 纬度, 天气接口用 */
#define APP_LONGITUDE       "114.06"          /* 经度 */
#define APP_TZ_OFFSET_HOURS 8                 /* 时区, 北京时间 = UTC+8 */

/* 天气接口(默认 Open-Meteo, 免费无需 Key)。
 * 如果该接口在你的网络环境下不通, 可换成其它 JSON 天气 API,
 * 并同步修改 Utils/APP/app_weather.c 里的解析逻辑。 */
#define APP_WEATHER_HOST          "api.open-meteo.com"
#define APP_WEATHER_PATH_PATTERN  "/v1/forecast?latitude=%s&longitude=%s&current_weather=true&timezone=auto"

/* ---------------- 刷新策略 ---------------- */
#define APP_WEATHER_INTERVAL_S 3600UL         /* 天气更新间隔(秒), 默认 1 小时 */
#define APP_WEATHER_RETRY_S    600UL          /* 天气获取失败后的重试间隔(秒) */
#define APP_TIME_RESYNC_S      86400UL        /* 每隔多久重新校准一次 RTC(秒), 0=仅开机校准 */

#endif /* __APP_CONFIG_H */
