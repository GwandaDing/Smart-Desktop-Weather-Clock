#ifndef __TOUCH_H__
#define __TOUCH_H__

#include "sys.h"

#define TP_PRES_DOWN 0x80   /* 笔按下标志 */
#define TP_CATH_PRES 0x40   /* 笔按下后松开标志 */

/* 触摸屏设备结构体 */
typedef struct
{
  u8 (*init)(void);       /* 初始化触摸屏 */
  u8 (*scan)(u8);         /* 扫描触摸屏: 0-屏幕坐标; 1-物理坐标 */
  void (*adjust)(void);   /* 触摸屏校准 */
  u16 x0;                 /* 原始坐标(第一次按下时记录) */
  u16 y0;
  u16 x;                  /* 当前坐标 */
  u16 y;
  u8  sta;                /* 笔的状态: b7-按下1/松开0; b6-有按下动作 */

  /* 触摸屏校准参数 */
  float xfac;
  float yfac;
  short xoff;
  short yoff;
  u8 touchtype;           /* 0:X/Y 与屏幕一致; 1:X/Y 相反 */
} _m_tp_dev;

extern _m_tp_dev tp_dev;

/* 与触摸芯片连接的引脚 */
#define PEN   PBin(1)    /* T_PEN */
#define DOUT  PBin(2)    /* T_MISO */
#define TDIN  PFout(11)  /* T_MOSI */
#define TCLK  PBout(0)   /* T_SCK */
#define TCS   PCout(13)  /* T_CS */

void TP_Write_Byte(u8 num);                        /* 向触摸芯片写入一个字节 */
u16  TP_Read_AD(u8 CMD);                           /* 读取 AD 转换值 */
u16  TP_Read_XOY(u8 xy);                           /* 滤波后读取 (X/Y) */
u8   TP_Read_XY(u16 *x, u16 *y);                   /* 双重读取获取 (X+Y) */
u8   TP_Read_XY2(u16 *x, u16 *y);                  /* 强滤波双重读取 */
void TP_Drow_Touch_Point(u16 x, u16 y, u16 color); /* 画校准点 */
void TP_Draw_Big_Point(u16 x, u16 y, u16 color);   /* 画大点 */
u8   TP_Scan(u8 tp);                               /* 扫描触摸 */
void TP_Save_Adjdata(void);                        /* 保存校准参数 */
u8   TP_Get_Adjdata(void);                         /* 获取校准参数 */
void TP_Adjust(void);                              /* 触摸屏校准 */
u8   TP_Init(void);                                /* 初始化 */
void TP_Adj_Info_Show(u16 x0, u16 y0, u16 x1, u16 y1, u16 x2, u16 y2, u16 x3, u16 y3, u16 fac);

#endif
