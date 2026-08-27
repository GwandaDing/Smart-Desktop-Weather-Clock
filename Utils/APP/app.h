#ifndef __APP_H
#define __APP_H

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化外设与开机流程(连接 WiFi -> 同步时间 -> 获取天气), 内部会阻塞,
 * 但等待期间会持续刷新 LVGL, 开机画面保持动画 */
void app_init(void);

/* 主循环周期调用: 处理每小时天气更新与 RTC 校准 */
void app_poll(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_H */
