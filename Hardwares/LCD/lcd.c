/**
  ******************************************************************************
  * 2.8inch ILI9341 LCD 驱动(16位 FSMC 接口)
  * 移植自 QDtech 官方 Keil 例程,适配 STM32CubeMX + HAL 工程
  *
  * 接线(与原 Explorer STM32F4 例程一致):
  *   DB0~DB15 : PD14,PD15,PD0,PD1,PE7~PE15,PD8,PD9,PD10
  *   WR=PD5  RD=PD4  RS(A6)=PF12  CS(NE4)=PG12  BL=PB15
  *   RST 接开发板复位按键(无需 GPIO 控制)
  ******************************************************************************
  */
#include "lcd.h"
#include "stdlib.h"
#include "delay.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_rcc_ex.h"
#include "stm32f4xx_hal_gpio_ex.h"

/* LCD 设备结构体 */
_lcd_dev lcddev;

/* 画笔颜色/背景色 */
u16 POINT_COLOR = 0x0000, BACK_COLOR = 0xFFFF;
u16 DeviceCode;

/*****************************************************************************
 * @name       :u16 LCD_read(void)
 * @function   :读取 LCD 数据
 *****************************************************************************/
u16 LCD_read(void)
{
  vu16 data;
  data = LCD->LCD_RAM;
#if LCD_USE8BIT_MODEL
  return (data >> 8);
#else
  return data;
#endif
}

/*****************************************************************************
 * @name       :void LCD_WR_REG(u16 data)
 * @function   :向 LCD 写入 16 位命令
 *****************************************************************************/
void LCD_WR_REG(u16 data)
{
#if LCD_USE8BIT_MODEL
  LCD->LCD_REG = (data << 8);
#else
  LCD->LCD_REG = data;
#endif
}

/*****************************************************************************
 * @name       :void LCD_WR_DATA(u16 data)
 * @function   :向 LCD 写入 16 位数据
 *****************************************************************************/
void LCD_WR_DATA(u16 data)
{
#if LCD_USE8BIT_MODEL
  LCD->LCD_RAM = (data << 8);
#else
  LCD->LCD_RAM = data;
#endif
}

/*****************************************************************************
 * @name       :u16 LCD_RD_DATA(void)
 * @function   :从 LCD 读取 16 位数据
 *****************************************************************************/
u16 LCD_RD_DATA(void)
{
  return LCD_read();
}

/*****************************************************************************
 * @name       :void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue)
 * @function   :向寄存器写入数据
 *****************************************************************************/
void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue)
{
#if LCD_USE8BIT_MODEL
  LCD->LCD_REG = (LCD_Reg << 8);
  LCD->LCD_RAM = (LCD_RegValue << 8);
#else
  LCD->LCD_REG = LCD_Reg;
  LCD->LCD_RAM = LCD_RegValue;
#endif
}

/*****************************************************************************
 * @name       :void LCD_ReadReg(u16 LCD_Reg, u8 *Rval, int n)
 * @function   :读取指定寄存器的值
 *****************************************************************************/
void LCD_ReadReg(u16 LCD_Reg, u8 *Rval, int n)
{
  LCD_WR_REG(LCD_Reg);
  while (n--)
  {
    *(Rval++) = LCD_RD_DATA();
    delay_us(100);
  }
}

/*****************************************************************************
 * @name       :void LCD_WriteRAM_Prepare(void)
 * @function   :写 GRAM 准备
 *****************************************************************************/
void LCD_WriteRAM_Prepare(void)
{
  LCD_WR_REG(lcddev.wramcmd);
}

/*****************************************************************************
 * @name       :void LCD_ReadRAM_Prepare(void)
 * @function   :读 GRAM 准备
 *****************************************************************************/
void LCD_ReadRAM_Prepare(void)
{
  LCD_WR_REG(lcddev.rramcmd);
}

/*****************************************************************************
 * @name       :void Lcd_WriteData_16Bit(u16 Data)
 * @function   :写入 16 位数据
 *****************************************************************************/
void Lcd_WriteData_16Bit(u16 Data)
{
#if LCD_USE8BIT_MODEL
  LCD->LCD_RAM = Data;
  LCD->LCD_RAM = Data << 8;
#else
  LCD->LCD_RAM = Data;
#endif
}

/*****************************************************************************
 * @name       :u16 Color_To_565(u8 r, u8 g, u8 b)
 * @function   :RGB888 转 RGB565
 *****************************************************************************/
u16 Color_To_565(u8 r, u8 g, u8 b)
{
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3);
}

/*****************************************************************************
 * @name       :u16 Lcd_ReadData_16Bit(void)
 * @function   :读取 16 位颜色值
 *****************************************************************************/
u16 Lcd_ReadData_16Bit(void)
{
  u16 r, g, b;
  /* dummy data */
  r = LCD_RD_DATA();
  delay_us(1);
  /* 16bit: red and green data */
  r = LCD_RD_DATA();
  delay_us(1);
  /* 16bit: blue data */
  g = LCD_RD_DATA();
#if LCD_USE8BIT_MODEL
  delay_us(1);
  b = LCD_RD_DATA();
#else
  b = g >> 8;
  g = r & 0xFF;
  r = r >> 8;
#endif
  return Color_To_565(r, g, b);
}

/*****************************************************************************
 * @name       :void LCD_DrawPoint(u16 x, u16 y)
 * @function   :在指定位置画一个点
 *****************************************************************************/
void LCD_DrawPoint(u16 x, u16 y)
{
  LCD_SetCursor(x, y);
  Lcd_WriteData_16Bit(POINT_COLOR);
}

/*****************************************************************************
 * @name       :u16 LCD_ReadPoint(u16 x, u16 y)
 * @function   :读取指定位置像素颜色
 *****************************************************************************/
u16 LCD_ReadPoint(u16 x, u16 y)
{
  u16 color;
  if (x >= lcddev.width || y >= lcddev.height)
  {
    return 0;
  }
  LCD_SetCursor(x, y);
  LCD_ReadRAM_Prepare();
  color = Lcd_ReadData_16Bit();
  return color;
}

/*****************************************************************************
 * @name       :void LCD_Clear(u16 Color)
 * @function   :全屏填充指定颜色
 *****************************************************************************/
void LCD_Clear(u16 Color)
{
  unsigned int i;
  u32 total_point = lcddev.width * lcddev.height;
  LCD_SetWindows(0, 0, lcddev.width - 1, lcddev.height - 1);
  for (i = 0; i < total_point; i++)
  {
#if LCD_USE8BIT_MODEL
    LCD->LCD_RAM = Color;
    LCD->LCD_RAM = Color << 8;
#else
    LCD->LCD_RAM = Color;
#endif
  }
}

/*****************************************************************************
 * @name       :void LCD_GPIOInit(void)
 * @function   :LCD GPIO 与 FSMC 初始化(HAL 版)
 *****************************************************************************/
void LCD_GPIOInit(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 使能 GPIO 与 FSMC 时钟 */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_FSMC_CLK_ENABLE();

  /* PB15: 背光控制 */
  GPIO_InitStruct.Pin   = GPIO_PIN_15;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* PD0,1,4,5,8,9,10,14,15: FSMC 数据线/控制线, AF12 */
  GPIO_InitStruct.Pin   = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 |
                          GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                          GPIO_PIN_14 | GPIO_PIN_15;
  GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF12_FSMC;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* PE7~PE15: FSMC 数据线, AF12 */
  GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                        GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 |
                        GPIO_PIN_14 | GPIO_PIN_15;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* PF12: FSMC_A6(命令/数据选择线 RS) */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /* PG12: FSMC_NE4(片选) */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*
   * FSMC NOR/SRAM Bank1, NE4
   * BTCR[6]=BCR4, BTCR[7]=BTR4, BWTR[6]=BWTR4(扩展模式写时序)
   * 读时序: ADDSET=15, DATAST=60 (对应原例程 readWriteTiming)
   * 写时序: ADDSET=9,  DATAST=8  (对应原例程 writeTiming)
   */
  /* BCR4: SRAM, 16 位数据宽度, 写使能, 扩展模式 */
  FSMC_Bank1->BTCR[6] = FSMC_BCR1_MBKEN | FSMC_BCR1_MWID_0 |
                        FSMC_BCR1_WREN | FSMC_BCR1_EXTMOD;
  /* BTR4: 读时序 */
  FSMC_Bank1->BTCR[7] = (15U << FSMC_BTR1_ADDSET_Pos) |
                        (60U << FSMC_BTR1_DATAST_Pos);
  /* BWTR4: 写时序(初始) */
  FSMC_Bank1E->BWTR[6] = (9U << FSMC_BWTR1_ADDSET_Pos) |
                         (8U << FSMC_BWTR1_DATAST_Pos);

  /* 与原例程一致,写时序进一步收紧: ADDSET=4, DATAST=3 */
  FSMC_Bank1E->BWTR[6] &= ~((0xFU << FSMC_BWTR1_ADDSET_Pos) |
                            (0xFU << FSMC_BWTR1_DATAST_Pos));
  FSMC_Bank1E->BWTR[6] |= (4U << FSMC_BWTR1_ADDSET_Pos) |
                          (3U << FSMC_BWTR1_DATAST_Pos);
}

/*****************************************************************************
 * @name       :void LCD_Init(void)
 * @function   :LCD 初始化
 *****************************************************************************/
void LCD_Init(void)
{
  LCD_GPIOInit();   /* LCD GPIO 与 FSMC 初始化 */
  delay_ms(100);

  /* 2.8inch ILI9341 初始化序列 */
  LCD_WR_REG(0xCF);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0xC9);
  LCD_WR_DATA(0X30);
  LCD_WR_REG(0xED);
  LCD_WR_DATA(0x64);
  LCD_WR_DATA(0x03);
  LCD_WR_DATA(0X12);
  LCD_WR_DATA(0X81);
  LCD_WR_REG(0xE8);
  LCD_WR_DATA(0x85);
  LCD_WR_DATA(0x10);
  LCD_WR_DATA(0x7A);
  LCD_WR_REG(0xCB);
  LCD_WR_DATA(0x39);
  LCD_WR_DATA(0x2C);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x34);
  LCD_WR_DATA(0x02);
  LCD_WR_REG(0xF7);
  LCD_WR_DATA(0x20);
  LCD_WR_REG(0xEA);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_REG(0xC0);    /* Power control */
  LCD_WR_DATA(0x1B);   /* VRH[5:0] */
  LCD_WR_REG(0xC1);    /* Power control */
  LCD_WR_DATA(0x00);   /* SAP[2:0];BT[3:0] */
  LCD_WR_REG(0xC5);    /* VCM control */
  LCD_WR_DATA(0x30);
  LCD_WR_DATA(0x30);
  LCD_WR_REG(0xC7);    /* VCM control2 */
  LCD_WR_DATA(0XB7);
  LCD_WR_REG(0x36);    /* Memory Access Control */
  LCD_WR_DATA(0x08);
  LCD_WR_REG(0x3A);
  LCD_WR_DATA(0x55);
  LCD_WR_REG(0xB1);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x1A);
  LCD_WR_REG(0xB6);    /* Display Function Control */
  LCD_WR_DATA(0x0A);
  LCD_WR_DATA(0xA2);
  LCD_WR_REG(0xF2);    /* 3Gamma Function Disable */
  LCD_WR_DATA(0x00);
  LCD_WR_REG(0x26);    /* Gamma curve selected */
  LCD_WR_DATA(0x01);
  LCD_WR_REG(0xE0);    /* Set Gamma */
  LCD_WR_DATA(0x0F);
  LCD_WR_DATA(0x2A);
  LCD_WR_DATA(0x28);
  LCD_WR_DATA(0x08);
  LCD_WR_DATA(0x0E);
  LCD_WR_DATA(0x08);
  LCD_WR_DATA(0x54);
  LCD_WR_DATA(0XA9);
  LCD_WR_DATA(0x43);
  LCD_WR_DATA(0x0A);
  LCD_WR_DATA(0x0F);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_REG(0XE1);    /* Set Gamma */
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x15);
  LCD_WR_DATA(0x17);
  LCD_WR_DATA(0x07);
  LCD_WR_DATA(0x11);
  LCD_WR_DATA(0x06);
  LCD_WR_DATA(0x2B);
  LCD_WR_DATA(0x56);
  LCD_WR_DATA(0x3C);
  LCD_WR_DATA(0x05);
  LCD_WR_DATA(0x10);
  LCD_WR_DATA(0x0F);
  LCD_WR_DATA(0x3F);
  LCD_WR_DATA(0x3F);
  LCD_WR_DATA(0x0F);
  LCD_WR_REG(0x2B);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x3f);
  LCD_WR_REG(0x2A);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0xef);
  LCD_WR_REG(0x11);    /* Exit Sleep */
  delay_ms(120);
  LCD_WR_REG(0x29);    /* display on */

  LCD_direction(USE_HORIZONTAL);  /* 设置 LCD 显示方向 */
  LCD_LED = 1;                    /* 点亮背光 */
  LCD_Clear(WHITE);               /* 清屏 */
}

/*****************************************************************************
 * @name       :void LCD_SetWindows(u16 xStar, u16 yStar, u16 xEnd, u16 yEnd)
 * @function   :设置 LCD 显示窗口
 *****************************************************************************/
void LCD_SetWindows(u16 xStar, u16 yStar, u16 xEnd, u16 yEnd)
{
  LCD_WR_REG(lcddev.setxcmd);
  LCD_WR_DATA(xStar >> 8);
  LCD_WR_DATA(0x00FF & xStar);
  LCD_WR_DATA(xEnd >> 8);
  LCD_WR_DATA(0x00FF & xEnd);

  LCD_WR_REG(lcddev.setycmd);
  LCD_WR_DATA(yStar >> 8);
  LCD_WR_DATA(0x00FF & yStar);
  LCD_WR_DATA(yEnd >> 8);
  LCD_WR_DATA(0x00FF & yEnd);

  LCD_WriteRAM_Prepare();  /* 准备写 GRAM */
}

/*****************************************************************************
 * @name       :void LCD_SetCursor(u16 Xpos, u16 Ypos)
 * @function   :设置坐标
 *****************************************************************************/
void LCD_SetCursor(u16 Xpos, u16 Ypos)
{
  LCD_SetWindows(Xpos, Ypos, Xpos, Ypos);
}

/*****************************************************************************
 * @name       :void LCD_direction(u8 direction)
 * @function   :设置 LCD 显示方向
 * @parameters :direction: 0-0度, 1-90度, 2-180度, 3-270度
 *****************************************************************************/
void LCD_direction(u8 direction)
{
  lcddev.setxcmd = 0x2A;
  lcddev.setycmd = 0x2B;
  lcddev.wramcmd = 0x2C;
  lcddev.rramcmd = 0x2E;
  switch (direction)
  {
    case 0:
      lcddev.width = LCD_W;
      lcddev.height = LCD_H;
      LCD_WriteReg(0x36, (1 << 3));
      break;
    case 1:
      lcddev.width = LCD_H;
      lcddev.height = LCD_W;
      LCD_WriteReg(0x36, (1 << 3) | (1 << 5) | (1 << 6));
      break;
    case 2:
      lcddev.width = LCD_W;
      lcddev.height = LCD_H;
      LCD_WriteReg(0x36, (1 << 3) | (1 << 7) | (1 << 4) | (1 << 6));
      break;
    case 3:
      lcddev.width = LCD_H;
      lcddev.height = LCD_W;
      LCD_WriteReg(0x36, (1 << 3) | (1 << 7) | (1 << 5) | (1 << 4));
      break;
    default:
      break;
  }
}

/*****************************************************************************
 * @name       :u16 LCD_Read_ID(void)
 * @function   :读取 LCD ID
 *****************************************************************************/
u16 LCD_Read_ID(void)
{
  u8 val[4] = {0};
  LCD_ReadReg(0xD3, val, 4);
  return (val[2] << 8) | val[3];
}
