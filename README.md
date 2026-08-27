# STM32F407 桌面摆件

一块 240x320 TFT-LCD 桌面摆件：开机自动连 WiFi，连上后通过 HTTP + cJSON 同步时间到 STM32 内部 RTC，之后由 RTC 自动走时；同时获取当地天气并每小时刷新一次。界面用 LVGL 8.2 绘制，触摸屏上滑/下滑在 **三套主题** 之间切换。

## 功能流程

```
上电 → 初始化 RTC/LVGL/ESP8266 → 连接 WiFi → 同步时间(WorldTimeAPI, 苏宁兜底)
     → 获取天气(Open-Meteo) → 进入主界面
主界面: RTC 每秒刷新时钟; 每 1 小时刷新天气; 每 24 小时校准一次 RTC
触摸:   上滑/下滑切换三套主题
```

网络等待期间 LVGL 会持续刷新，开机画面上的转圈动画不会卡住。

## 硬件接线

WiFi 模块使用 **ESP8266（AT 固件）**，默认接在 **USART3**（正点原子探索者 F407 板载 ATK-ESP8266 模块座的默认接法）：

| ESP8266 引脚 | STM32F407 | 说明 |
| --- | --- | --- |
| VCC | 3.3V | 注意模块供电电流，请用可靠 3.3V 电源 |
| GND | GND | |
| TXD | PB11 (USART3_RX) | 模块发送 → MCU 接收 |
| RXD | PB10 (USART3_TX) | MCU 发送 → 模块接收 |
| CH_PD/EN | 3.3V | 使能，接高 |

如果模块接在其它串口，修改 [esp8266.h](Hardwares/ESP8266/esp8266.h) 里的引脚宏，以及 [esp8266.c](Hardwares/ESP8266/esp8266.c) 里的串口外设、时钟、中断函数名即可。

## 配置

所有用户配置集中在 [app_config.h](Utils/APP/app_config.h)：

- `APP_WIFI_SSID` / `APP_WIFI_PASSWORD`：WiFi 账号密码
- `APP_CITY_NAME`：屏幕显示的城市名（默认“深圳”，字库已含主要城市，生僻字需重新生成字库）
- `APP_LATITUDE` / `APP_LONGITUDE`：天气接口用坐标
- `APP_TZ_OFFSET_HOURS`：时区，北京时间 = 8
- `APP_WEATHER_INTERVAL_S`：天气刷新间隔（秒），默认 3600（1 小时）
- `APP_TIME_RESYNC_S`：RTC 校准间隔（秒），默认 86400（1 天），设 0 则仅开机校准
- `APP_WEATHER_HOST` / `APP_WEATHER_PATH_PATTERN`：天气接口地址

## 三套主题

主界面用 LVGL `tileview` 垂直排列三个页面，**上滑进入下一套、下滑返回上一套**，底部有小圆点指示当前位置：

1. **午夜星辰**（深蓝渐变 + 星星 + 月牙，冰蓝点缀）—— 安静、适合夜晚桌面
2. **奶油晨曦**（暖白/杏色渐变 + 太阳光晕，陶土色文字）—— 柔和、治愈系
3. **霓虹极光**（近黑背景 + 青绿/紫极光弧带，霓虹文字）—— 赛博风

三套主题共用同一组数据（时间、日期、天气），只是配色和装饰不同；天气小图标（晴/云/雨/雪/雷/雾/月）是用 LVGL 图元程序化绘制的，随主题换色。

## 接口说明

### 时间

1. 苏宁时间接口 `http://quan.suning.com/getSysTime.do`，解析 `sysTime2`（返回的就是东八区本地时间，国内网络最快）
2. 失败时兜底：[WorldTimeAPI](http://worldtimeapi.org) `/api/timezone/Asia/Shanghai`，解析 `unixtime` 并加上 `utc_offset` 时区

### 天气

默认使用 [Open-Meteo](https://open-meteo.com)（免费、无需 Key）：

```
/v1/forecast?latitude=22.54&longitude=114.06&current_weather=true&timezone=auto
```

解析 `current_weather` 里的 `temperature` / `weathercode` / `windspeed` / `time`，把 WMO 天气码映射为中文描述。如果该接口在你的网络环境下不通，可在 `app_config.h` 换成其它 JSON 天气 API（如和风天气），并同步修改 [app_weather.c](Utils/APP/app_weather.c) 的解析字段。

## RTC 时钟源

[app_time.c](Utils/APP/app_time.c) 优先使用外部 32.768kHz 晶振（LSE），没有晶振时自动退回内部 LSI（精度较差，但每天校准一次仍可用）。探索者开发板一般带 LSE 晶振。

## 构建与烧录

工程基于 EIDE（VS Code 的 Embedded IDE 插件），Toolchain 为 `arm-none-eabi-gcc`，烧录用 ST-Link：

1. 用 VS Code 打开工程，EIDE 插件里选择 `Debug` 目标并构建
2. 构建产物：`build/Debug/f407_2.hex`
3. ST-Link 烧录后上电即可

> 注意：本项目为 CubeMX 生成的骨架，但 LCD/触摸/软件 I2C 等驱动都在 `Hardwares/` 下手写初始化，不依赖 CubeMX 重新生成。为支持 WiFi 和 RTC，本次新增了 HAL 的 UART/RTC 模块：
>
> - `Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c`、`stm32f4xx_hal_rtc.c`、`stm32f4xx_hal_rtc_ex.c`（从 STM32Cube FW_F4 V1.28.3 拷贝）
> - 对应头文件已放入 `Inc/`
> - `Core/Inc/stm32f4xx_hal_conf.h` 中已打开 `HAL_UART_MODULE_ENABLED` 和 `HAL_RTC_MODULE_ENABLED`
>
> 如果以后用 CubeMX 重新生成工程，需要确认这两个宏仍被打开，且不要用 CubeMX 再生成一个 `USART3_IRQHandler`（本工程在 `esp8266.c` 里已实现，重复会链接报错）。

## 中文字库

LVGL 自带的 SimSun CJK 字体主要是繁体/日文汉字，简体覆盖不全，因此本项目用本机 `simhei.ttf` 重新生成了 16px 简体字库 [font_chs_16.c](Utils/APP/font_chs_16.c)，只包含界面用到的字符（约 130 个），体积约 150KB Flash。

需要新增汉字时（比如城市名），编辑 `Utils/APP/chs_symbols.txt` 追加字符，然后重新生成：

```bash
lv_font_conv --font C:\Windows\Fonts\simhei.ttf --size 16 --bpp 4 --no-prefilter \
  --no-compress --force-fast-kern-format --format lvgl \
  --symbols "$(Get-Content Utils\APP\chs_symbols.txt -Raw)" \
  --range 0x20-0x7E --lv-font-name lv_font_chs_16 --lv-include "lvgl.h" \
  -o Utils/APP/font_chs_16.c
```

## 常见问题

- **一直卡在开机“连接失败”**：检查 ESP8266 供电（3.3V 大电流）、串口接法、SSID/密码；模块固件需为 AT 固件（波特率 115200）
- **连上 WiFi 但时间/天气不更新**：确认网络能访问 `worldtimeapi.org` 和 `api.open-meteo.com`；国内网络如果访问不了 Open-Meteo，按上文换天气接口
- **时间不准**：检查 RTC 用的是 LSE 还是 LSI（无晶振时 LSI 会漂）；`APP_TIME_RESYNC_S` 可改小
- **触摸不准/没反应**：首次使用可在 `TP_Init` 校准流程里校准一次，校准数据存 24C02
- **中文字显示成空白**：说明用到的字不在字库，按上文重新生成字库
