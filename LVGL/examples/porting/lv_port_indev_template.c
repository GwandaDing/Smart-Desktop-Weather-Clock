/**
 * @file lv_port_indev_template.c
 * LVGL 输入设备移植: XPT2046 电阻触摸屏
 */

 /*Copy this file as "lv_port_indev.c" and set this value to "1" to enable content*/
#if 1

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev_template.h"
#include "../../lvgl.h"
#include "touch.h"

/*********************
 *  STATIC PROTOTYPES
 *********************/
static void touchpad_init(void);
static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data);

/*********************
 *  STATIC VARIABLES
 *********************/
lv_indev_t *indev_touchpad;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
void lv_port_indev_init(void)
{
    static lv_indev_drv_t indev_drv;

    /* 初始化触摸屏(XPT2046) */
    touchpad_init();

    /* 注册触摸输入设备 */
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;
    indev_touchpad = lv_indev_drv_register(&indev_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/* 初始化触摸屏 */
static void touchpad_init(void)
{
    TP_Init();
}

/* 读取触摸屏状态, 供 LVGL 周期调用 */
static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    /* TP_Scan(0): 返回屏幕坐标(已做校准变换), 非 0 表示按下 */
    if (TP_Scan(0))
    {
        last_x = tp_dev.x;
        last_y = tp_dev.y;
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = last_x;
    data->point.y = last_y;
}

#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif
