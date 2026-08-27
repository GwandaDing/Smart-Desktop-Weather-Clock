/**
  ******************************************************************************
  * XPT2046 电阻触摸屏驱动(4 线 SPI)
  * 移植自 QDtech 官方 Keil 例程,适配 STM32CubeMX + HAL 工程
  *
  * 接线(与原 Explorer STM32F4 例程一致):
  *   PEN=PB1  DOUT(MISO)=PB2  TDIN(MOSI)=PF11  TCLK(SCK)=PB0  TCS=PC13
  ******************************************************************************
  */
#include "touch.h"
#include "lcd.h"
#include "delay.h"
#include "stdlib.h"
#include "24cxx.h"
#include "gui.h"
#include "stm32f4xx_hal.h"

_m_tp_dev tp_dev =
{
  TP_Init,
  TP_Scan,
  TP_Adjust,
  0, 0, 0, 0, 0,
  0, 0, 0, 0
};

/* 默认 touchtype=0 */
u8 CMD_RDX = 0XD0;
u8 CMD_RDY = 0X90;

/*****************************************************************************
 * @name       :void TP_Write_Byte(u8 num)
 * @function   :通过 SPI 总线向触摸芯片写入一个字节
 *****************************************************************************/
void TP_Write_Byte(u8 num)
{
  u8 count = 0;
  for (count = 0; count < 8; count++)
  {
    if (num & 0x80) TDIN = 1;
    else TDIN = 0;
    num <<= 1;
    TCLK = 0;
    delay_us(1);
    TCLK = 1;    /* 上升沿有效 */
  }
}

/*****************************************************************************
 * @name       :u16 TP_Read_AD(u8 CMD)
 * @function   :通过 SPI 总线读取触摸芯片 AD 值
 * @parameters :CMD: 读取命令, 0xD0 为 X, 0x90 为 Y
 *****************************************************************************/
u16 TP_Read_AD(u8 CMD)
{
  u8 count = 0;
  u16 Num = 0;
  TCLK = 0;     /* 拉低时钟 */
  TDIN = 0;     /* 拉低数据线 */
  TCS = 0;      /* 选中触摸芯片 */
  TP_Write_Byte(CMD);   /* 发送读取命令 */
  delay_us(6);  /* ADS7846 转换时间最长 6us */
  TCLK = 0;
  delay_us(1);
  TCLK = 1;     /* 第 1 个时钟, 清除 BUSY */
  delay_us(1);
  TCLK = 0;
  for (count = 0; count < 16; count++)   /* 读取 16 位数据, 只有高 12 位有效 */
  {
    Num <<= 1;
    TCLK = 0;   /* 下降沿有效 */
    delay_us(1);
    TCLK = 1;
    if (DOUT) Num++;
  }
  Num >>= 4;    /* 只有高 12 位有效 */
  TCS = 1;      /* 释放片选 */
  return Num;
}

#define READ_TIMES 5    /* 读取次数 */
#define LOST_VAL   1    /* 丢弃值 */

/*****************************************************************************
 * @name       :u16 TP_Read_XOY(u8 xy)
 * @function   :连续读取 READ_TIMES 次并排序, 去掉最小/最大各 LOST_VAL 个后取平均
 *****************************************************************************/
u16 TP_Read_XOY(u8 xy)
{
  u16 i, j;
  u16 buf[READ_TIMES];
  u16 sum = 0;
  u16 temp;
  for (i = 0; i < READ_TIMES; i++) buf[i] = TP_Read_AD(xy);
  for (i = 0; i < READ_TIMES - 1; i++)     /* 冒泡排序 */
  {
    for (j = i + 1; j < READ_TIMES; j++)
    {
      if (buf[i] > buf[j])
      {
        temp = buf[i];
        buf[i] = buf[j];
        buf[j] = temp;
      }
    }
  }
  sum = 0;
  for (i = LOST_VAL; i < READ_TIMES - LOST_VAL; i++) sum += buf[i];
  temp = sum / (READ_TIMES - 2 * LOST_VAL);
  return temp;
}

/*****************************************************************************
 * @name       :u8 TP_Read_XY(u16 *x, u16 *y)
 * @function   :读取触摸屏 X/Y 坐标
 * @retvalue   :0-失败, 1-成功
 *****************************************************************************/
u8 TP_Read_XY(u16 *x, u16 *y)
{
  u16 xtemp, ytemp;
  xtemp = TP_Read_XOY(CMD_RDX);
  ytemp = TP_Read_XOY(CMD_RDY);
  *x = xtemp;
  *y = ytemp;
  return 1;
}

#define ERR_RANGE 50   /* 误差范围 */

/*****************************************************************************
 * @name       :u8 TP_Read_XY2(u16 *x, u16 *y)
 * @function   :连续读取两次坐标, 偏差不超过 ERR_RANGE 则认为正确(提高精度)
 *****************************************************************************/
u8 TP_Read_XY2(u16 *x, u16 *y)
{
  u16 x1, y1;
  u16 x2, y2;
  u8 flag;
  flag = TP_Read_XY(&x1, &y1);
  if (flag == 0) return 0;
  flag = TP_Read_XY(&x2, &y2);
  if (flag == 0) return 0;
  if (((x2 <= x1 && x1 < x2 + ERR_RANGE) || (x1 <= x2 && x2 < x1 + ERR_RANGE)) &&
      ((y2 <= y1 && y1 < y2 + ERR_RANGE) || (y1 <= y2 && y2 < y1 + ERR_RANGE)))
  {
    *x = (x1 + x2) / 2;
    *y = (y1 + y2) / 2;
    return 1;
  }
  else return 0;
}

/*****************************************************************************
 * @name       :void TP_Drow_Touch_Point(u16 x, u16 y, u16 color)
 * @function   :画一个校准点(十字 + 圆圈)
 *****************************************************************************/
void TP_Drow_Touch_Point(u16 x, u16 y, u16 color)
{
  POINT_COLOR = color;
  LCD_DrawLine(x - 12, y, x + 13, y);     /* 横线 */
  LCD_DrawLine(x, y - 12, x, y + 13);     /* 竖线 */
  LCD_DrawPoint(x + 1, y + 1);
  LCD_DrawPoint(x - 1, y + 1);
  LCD_DrawPoint(x + 1, y - 1);
  LCD_DrawPoint(x - 1, y - 1);
  gui_circle(x, y, POINT_COLOR, 6, 0);    /* 圆圈 */
}

/*****************************************************************************
 * @name       :void TP_Draw_Big_Point(u16 x, u16 y, u16 color)
 * @function   :画一个大点(2*2)
 *****************************************************************************/
void TP_Draw_Big_Point(u16 x, u16 y, u16 color)
{
  POINT_COLOR = color;
  LCD_DrawPoint(x, y);
  LCD_DrawPoint(x + 1, y);
  LCD_DrawPoint(x, y + 1);
  LCD_DrawPoint(x + 1, y + 1);
}

/*****************************************************************************
 * @name       :u8 TP_Scan(u8 tp)
 * @function   :扫描触摸事件
 * @parameters :tp: 0-屏幕坐标; 1-物理坐标(校准等特殊场合)
 * @retvalue   :当前触摸状态, 0-未按下, 1-按下
 *****************************************************************************/
u8 TP_Scan(u8 tp)
{
  if (PEN == 0)   /* 有按键按下 */
  {
    if (tp) TP_Read_XY2(&tp_dev.x, &tp_dev.y);          /* 读取物理坐标 */
    else if (TP_Read_XY2(&tp_dev.x, &tp_dev.y))         /* 读取屏幕坐标 */
    {
      tp_dev.x = tp_dev.xfac * tp_dev.x + tp_dev.xoff;  /* 转换为屏幕坐标 */
      tp_dev.y = tp_dev.yfac * tp_dev.y + tp_dev.yoff;
    }
    if ((tp_dev.sta & TP_PRES_DOWN) == 0)               /* 之前没有被按下 */
    {
      tp_dev.sta = TP_PRES_DOWN | TP_CATH_PRES;         /* 本次按下 */
      tp_dev.x0 = tp_dev.x;                             /* 记录第一次按下坐标 */
      tp_dev.y0 = tp_dev.y;
    }
  }
  else
  {
    if (tp_dev.sta & TP_PRES_DOWN)                      /* 之前是按下状态 */
    {
      tp_dev.sta &= ~(1 << 7);                          /* 当前松开 */
    }
    else                                                /* 之前没有按下 */
    {
      tp_dev.x0 = 0;
      tp_dev.y0 = 0;
      tp_dev.x = 0xffff;
      tp_dev.y = 0xffff;
    }
  }
  return tp_dev.sta & TP_PRES_DOWN;
}

/* 保存在 EEPROM 中的地址(占用 14 个字节: SAVE_ADDR_BASE ~ +13) */
#define SAVE_ADDR_BASE 40

/*****************************************************************************
 * @name       :void TP_Save_Adjdata(void)
 * @function   :保存校准参数到 EEPROM
 *****************************************************************************/
void TP_Save_Adjdata(void)
{
  s32 temp;
  /* 保存校准参数 */
  temp = tp_dev.xfac * 100000000;                       /* 保存 x 校准因子 */
  AT24CXX_WriteLenByte(SAVE_ADDR_BASE, temp, 4);
  temp = tp_dev.yfac * 100000000;                       /* 保存 y 校准因子 */
  AT24CXX_WriteLenByte(SAVE_ADDR_BASE + 4, temp, 4);
  /* 保存 x 偏移量 */
  AT24CXX_WriteLenByte(SAVE_ADDR_BASE + 8, tp_dev.xoff, 2);
  /* 保存 y 偏移量 */
  AT24CXX_WriteLenByte(SAVE_ADDR_BASE + 10, tp_dev.yoff, 2);
  /* 保存触摸类型 */
  AT24CXX_WriteOneByte(SAVE_ADDR_BASE + 12, tp_dev.touchtype);
  temp = 0X0A;                                          /* 已校准标志 */
  AT24CXX_WriteOneByte(SAVE_ADDR_BASE + 13, temp);
}

/*****************************************************************************
 * @name       :u8 TP_Get_Adjdata(void)
 * @function   :从 EEPROM 获取校准参数
 * @retvalue   :1-成功, 0-未校准
 *****************************************************************************/
u8 TP_Get_Adjdata(void)
{
  s32 tempfac;
  tempfac = AT24CXX_ReadOneByte(SAVE_ADDR_BASE + 13);   /* 读取已校准标志 */
  if (tempfac == 0X0A)                                  /* 已经校准过了 */
  {
    tempfac = AT24CXX_ReadLenByte(SAVE_ADDR_BASE, 4);
    tp_dev.xfac = (float)tempfac / 100000000;           /* 得到 x 校准因子 */
    tempfac = AT24CXX_ReadLenByte(SAVE_ADDR_BASE + 4, 4);
    tp_dev.yfac = (float)tempfac / 100000000;           /* 得到 y 校准因子 */
    tp_dev.xoff = AT24CXX_ReadLenByte(SAVE_ADDR_BASE + 8, 2);
    tp_dev.yoff = AT24CXX_ReadLenByte(SAVE_ADDR_BASE + 10, 2);
    tp_dev.touchtype = AT24CXX_ReadOneByte(SAVE_ADDR_BASE + 12);
    if (tp_dev.touchtype)                               /* X/Y 与屏幕相反 */
    {
      CMD_RDX = 0X90;
      CMD_RDY = 0XD0;
    }
    else                                                /* X/Y 与屏幕一致 */
    {
      CMD_RDX = 0XD0;
      CMD_RDY = 0X90;
    }
    return 1;
  }
  return 0;
}

/*****************************************************************************
 * @name       :void TP_Adj_Info_Show(...)
 * @function   :显示校准信息
 *****************************************************************************/
void TP_Adj_Info_Show(u16 x0, u16 y0, u16 x1, u16 y1, u16 x2, u16 y2, u16 x3, u16 y3, u16 fac)
{
  POINT_COLOR = RED;
  LCD_ShowString(40, 140, 16, "x1:", 1);
  LCD_ShowString(40 + 80, 140, 16, "y1:", 1);
  LCD_ShowString(40, 160, 16, "x2:", 1);
  LCD_ShowString(40 + 80, 160, 16, "y2:", 1);
  LCD_ShowString(40, 180, 16, "x3:", 1);
  LCD_ShowString(40 + 80, 180, 16, "y3:", 1);
  LCD_ShowString(40, 200, 16, "x4:", 1);
  LCD_ShowString(40 + 80, 200, 16, "y4:", 1);
  LCD_ShowString(40, 220, 16, "fac is:", 1);
  LCD_ShowNum(40 + 24, 140, x0, 4, 16);
  LCD_ShowNum(40 + 24 + 80, 140, y0, 4, 16);
  LCD_ShowNum(40 + 24, 160, x1, 4, 16);
  LCD_ShowNum(40 + 24 + 80, 160, y1, 4, 16);
  LCD_ShowNum(40 + 24, 180, x2, 4, 16);
  LCD_ShowNum(40 + 24 + 80, 180, y2, 4, 16);
  LCD_ShowNum(40 + 24, 200, x3, 4, 16);
  LCD_ShowNum(40 + 24 + 80, 200, y3, 4, 16);
  LCD_ShowNum(40 + 56, 220, fac, 3, 16);
}

/*****************************************************************************
 * @name       :void TP_Adjust(void)
 * @function   :触摸屏校准(4 点校准, 参数保存到 EEPROM)
 *****************************************************************************/
void TP_Adjust(void)
{
  u16 pos_temp[4][2];
  u8  cnt = 0;
  u16 d1, d2;
  u32 tem1, tem2;
  float fac;
  u16 outtime = 0;

  cnt = 0;
  POINT_COLOR = BLUE;
  BACK_COLOR = WHITE;
  LCD_Clear(WHITE);
  POINT_COLOR = RED;
  LCD_Clear(WHITE);
  POINT_COLOR = BLACK;
  LCD_ShowString(10, 40, 16, "Please use the stylus click", 1);
  LCD_ShowString(10, 56, 16, "the cross on the screen.", 1);
  LCD_ShowString(10, 72, 16, "The cross will always move", 1);
  LCD_ShowString(10, 88, 16, "until the screen adjustment", 1);
  LCD_ShowString(10, 104, 16, "is completed.", 1);

  TP_Drow_Touch_Point(20, 20, RED);    /* 校准点 1 */
  tp_dev.sta = 0;
  tp_dev.xfac = 0;                     /* 校准之前禁止使用 */
  while (1)                            /* 若 10 秒没有按下, 自动退出 */
  {
    tp_dev.scan(1);                    /* 扫描物理坐标 */
    if ((tp_dev.sta & 0xc0) == TP_CATH_PRES)   /* 按下并且已松开 */
    {
      outtime = 0;
      tp_dev.sta &= ~(1 << 6);
      pos_temp[cnt][0] = tp_dev.x;
      pos_temp[cnt][1] = tp_dev.y;
      cnt++;
      switch (cnt)
      {
        case 1:
          TP_Drow_Touch_Point(20, 20, WHITE);
          TP_Drow_Touch_Point(lcddev.width - 20, 20, RED);   /* 校准点 2 */
          break;
        case 2:
          TP_Drow_Touch_Point(lcddev.width - 20, 20, WHITE);
          TP_Drow_Touch_Point(20, lcddev.height - 20, RED);  /* 校准点 3 */
          break;
        case 3:
          TP_Drow_Touch_Point(20, lcddev.height - 20, WHITE);
          TP_Drow_Touch_Point(lcddev.width - 20, lcddev.height - 20, RED); /* 校准点 4 */
          break;
        case 4:   /* 全部四个点已经得到 */
          /* 对比 1,2 与 3,4 的距离 */
          tem1 = abs(pos_temp[0][0] - pos_temp[1][0]);
          tem2 = abs(pos_temp[0][1] - pos_temp[1][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d1 = tem1 + tem2;            /* 得到 1,2 距离的平方 */
          tem1 = abs(pos_temp[2][0] - pos_temp[3][0]);
          tem2 = abs(pos_temp[2][1] - pos_temp[3][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d2 = tem1 + tem2;            /* 得到 3,4 距离的平方 */
          fac = (float)d1 / d2;
          if (d1 == 0 || d2 == 0 ||
              (u32)((uint64_t)d1 * 10000) < (u32)((uint64_t)d2 * 9025) ||
              (u32)((uint64_t)d1 * 10000) > (u32)((uint64_t)d2 * 11025))   /* 不合格 */
          {
            cnt = 0;
            TP_Drow_Touch_Point(lcddev.width - 20, lcddev.height - 20, WHITE);
            TP_Drow_Touch_Point(20, 20, RED);
            TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1],
                             pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100);
            continue;
          }
          /* 对比 1,3 与 2,4 的距离 */
          tem1 = abs(pos_temp[0][0] - pos_temp[2][0]);
          tem2 = abs(pos_temp[0][1] - pos_temp[2][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d1 = tem1 + tem2;
          tem1 = abs(pos_temp[1][0] - pos_temp[3][0]);
          tem2 = abs(pos_temp[1][1] - pos_temp[3][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d2 = tem1 + tem2;
          fac = (float)d1 / d2;
          if (d1 == 0 || d2 == 0 ||
              (u32)((uint64_t)d1 * 10000) < (u32)((uint64_t)d2 * 9025) ||
              (u32)((uint64_t)d1 * 10000) > (u32)((uint64_t)d2 * 11025))   /* 不合格 */
          {
            cnt = 0;
            TP_Drow_Touch_Point(lcddev.width - 20, lcddev.height - 20, WHITE);
            TP_Drow_Touch_Point(20, 20, RED);
            TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1],
                             pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100);
            continue;
          }
          /* 对角线对比 */
          tem1 = abs(pos_temp[1][0] - pos_temp[2][0]);
          tem2 = abs(pos_temp[1][1] - pos_temp[2][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d1 = tem1 + tem2;
          tem1 = abs(pos_temp[0][0] - pos_temp[3][0]);
          tem2 = abs(pos_temp[0][1] - pos_temp[3][1]);
          tem1 *= tem1;
          tem2 *= tem2;
          d2 = tem1 + tem2;
          fac = (float)d1 / d2;
          if (d1 == 0 || d2 == 0 ||
              (u32)((uint64_t)d1 * 10000) < (u32)((uint64_t)d2 * 9025) ||
              (u32)((uint64_t)d1 * 10000) > (u32)((uint64_t)d2 * 11025))   /* 不合格 */
          {
            cnt = 0;
            TP_Drow_Touch_Point(lcddev.width - 20, lcddev.height - 20, WHITE);
            TP_Drow_Touch_Point(20, 20, RED);
            TP_Adj_Info_Show(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1],
                             pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1], fac * 100);
            continue;
          }
          /* 计算校准参数 */
          tp_dev.xfac = (float)(lcddev.width - 40) / (pos_temp[1][0] - pos_temp[0][0]);
          tp_dev.xoff = (lcddev.width - tp_dev.xfac * (pos_temp[1][0] + pos_temp[0][0])) / 2;
          tp_dev.yfac = (float)(lcddev.height - 40) / (pos_temp[2][1] - pos_temp[0][1]);
          tp_dev.yoff = (lcddev.height - tp_dev.yfac * (pos_temp[2][1] + pos_temp[0][1])) / 2;
          if (abs(tp_dev.xfac) > 2 || abs(tp_dev.yfac) > 2)   /* 坐标方向反了 */
          {
            cnt = 0;
            TP_Drow_Touch_Point(lcddev.width - 20, lcddev.height - 20, WHITE);
            TP_Drow_Touch_Point(20, 20, RED);
            LCD_ShowString(40, 26, 16, "TP Need readjust!", 1);
            tp_dev.touchtype = !tp_dev.touchtype;   /* 修改触摸类型 */
            if (tp_dev.touchtype)
            {
              CMD_RDX = 0X90;
              CMD_RDY = 0XD0;
            }
            else
            {
              CMD_RDX = 0XD0;
              CMD_RDY = 0X90;
            }
            continue;
          }
          POINT_COLOR = BLUE;
          LCD_Clear(WHITE);
          LCD_ShowString(35, 110, 16, "Touch Screen Adjust OK!", 1);
          delay_ms(1000);
          TP_Save_Adjdata();
          LCD_Clear(WHITE);
          return;
      }
    }
    delay_ms(10);
    outtime++;
    if (outtime > 1000)
    {
      TP_Get_Adjdata();
      break;
    }
  }
}

/*****************************************************************************
 * @name       :u8 TP_Init(void)
 * @function   :初始化触摸屏
 * @retvalue   :0-已校准, 1-未校准(使用默认线性映射)
 *****************************************************************************/
u8 TP_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 使能 GPIO 时钟 */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();

  /* PB1/PB2: PEN/DOUT 输入, 上拉 */
  GPIO_InitStruct.Pin   = GPIO_PIN_1 | GPIO_PIN_2;
  GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* PB0: TCLK 输出 */
  GPIO_InitStruct.Pin   = GPIO_PIN_0;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* PC13: TCS 输出 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* PF11: TDIN 输出 */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  TP_Read_XY(&tp_dev.x, &tp_dev.y);    /* 第一次读取初始化 */

  /* 默认线性校准: 原始 ADC 0~4095 -> 屏幕坐标 */
  tp_dev.xfac = (float)lcddev.width / 4096.0f;
  tp_dev.yfac = (float)lcddev.height / 4096.0f;
  tp_dev.xoff = 0;
  tp_dev.yoff = 0;
  tp_dev.touchtype = 0;

  /* 如果板载 24C02 存在且有校准数据, 用保存的参数覆盖默认值 */
  AT24CXX_Init();
  if (AT24CXX_Check() == 0)
  {
    TP_Get_Adjdata();
  }

  return 1;
}
