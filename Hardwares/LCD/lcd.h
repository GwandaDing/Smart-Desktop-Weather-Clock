#ifndef __LCD_H
#define __LCD_H

#include "sys.h"
#include "stdlib.h"

/* LCD 重要参数 */
typedef struct
{
  u16 width;       /* LCD 宽度 */
  u16 height;      /* LCD 高度 */
  u16 id;          /* LCD ID */
  u8  dir;         /* 横竖屏控制:0 竖屏,1 横屏 */
  u16 wramcmd;     /* 开始写 gram 指令 */
  u16 rramcmd;     /* 开始读 gram 指令 */
  u16 setxcmd;     /* 设置 x 坐标指令 */
  u16 setycmd;     /* 设置 y 坐标指令 */
} _lcd_dev;

/* LCD 参数结构体 */
extern _lcd_dev lcddev;

/* 用户配置区 */
#define USE_HORIZONTAL    0   /* 0-0度,1-90度,2-180度,3-270度 */
#define LCD_USE8BIT_MODEL 0   /* 0:16位模式,1:8位模式 */

/* LCD 尺寸 */
#define LCD_W  240
#define LCD_H  320

/* 前景色/背景色 */
extern u16 POINT_COLOR;
extern u16 BACK_COLOR;

/* LCD 端口定义 */
#define LED  15   /* 背光控制引脚: PB15 */
#define LCD_LED PBout(LED)

/* LCD 地址结构体 */
typedef struct
{
  vu16 LCD_REG;
  vu16 LCD_RAM;
} LCD_TypeDef;

/*
 * 使用 NOR/SRAM 的 Bank1.sector4,地址位 HADDR[27,26]=11,
 * A6 作为命令/数据选择线。16 位模式下 FSMC 内部地址右移一位:
 * 1111110 = 0X7E
 */
#define LCD_BASE  ((u32)(0x6C000000 | 0x0000007E))
#define LCD       ((LCD_TypeDef *)LCD_BASE)

/* 常用颜色 */
#define WHITE    0xFFFF
#define BLACK    0x0000
#define BLUE     0x001F
#define BRED     0XF81F
#define GRED     0XFFE0
#define GBLUE    0X07FF
#define RED      0xF800
#define MAGENTA  0xF81F
#define GREEN    0x07E0
#define CYAN     0x7FFF
#define YELLOW   0xFFE0
#define BROWN    0XBC40
#define BRRED    0XFC07
#define GRAY     0X8430

/* GUI 颜色 */
#define DARKBLUE   0X01CF
#define LIGHTBLUE  0X7D7C
#define GRAYBLUE   0X5458
#define LIGHTGREEN 0X841F
#define LIGHTGRAY  0XEF5B
#define LGRAY      0XC618
#define LGRAYBLUE  0XA651
#define LBBLUE     0X2B12

void LCD_Init(void);
u16  LCD_read(void);
void LCD_Clear(u16 Color);
void LCD_SetCursor(u16 Xpos, u16 Ypos);
void LCD_DrawPoint(u16 x, u16 y);
u16  LCD_ReadPoint(u16 x, u16 y);
void LCD_SetWindows(u16 xStar, u16 yStar, u16 xEnd, u16 yEnd);
u16  LCD_RD_DATA(void);
void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue);
void LCD_WR_REG(u16 data);
void LCD_WR_DATA(u16 data);
void LCD_ReadReg(u16 LCD_Reg, u8 *Rval, int n);
void LCD_WriteRAM_Prepare(void);
void LCD_ReadRAM_Prepare(void);
void Lcd_WriteData_16Bit(u16 Data);
u16  Lcd_ReadData_16Bit(void);
void LCD_direction(u8 direction);
u16  Color_To_565(u8 r, u8 g, u8 b);
u16  LCD_Read_ID(void);

#endif
