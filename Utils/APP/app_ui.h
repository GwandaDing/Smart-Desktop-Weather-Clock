#ifndef __APP_UI_H
#define __APP_UI_H

#ifdef __cplusplus
extern "C" {
#endif

/* 开机界面 */
void app_ui_init(void);
void app_ui_boot_msg(const char *msg);

/* 进入主界面(三个主题的 tileview), 之后自动上下滑切换 */
void app_ui_enter_main(void);

/* 周期性刷新(时间每秒、天气按更新序号) */
void app_ui_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_UI_H */
