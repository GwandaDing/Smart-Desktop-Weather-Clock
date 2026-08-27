#include "delay.h"

static u32 fac_us = 168;  /* 1us 对应的 DWT 计数个数(即 SYSCLK MHz 数) */

/**
 * @brief  延时初始化(基于 DWT 周期计数器,不占用 SysTick)
 * @param  SYSCLK: 系统主频,单位 MHz,例如 168MHz 传入 168
 */
void delay_init(u8 SYSCLK)
{
  /* 使能 DWT 访问 */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  /* 复位计数器 */
  DWT->CYCCNT = 0;
  /* 使能 CYCCNT */
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  fac_us = SYSCLK;
}

/**
 * @brief  微秒延时
 * @param  nus: 延时微秒数
 */
void delay_us(u32 nus)
{
  u32 start = DWT->CYCCNT;
  u32 ticks = nus * fac_us;

  while ((DWT->CYCCNT - start) < ticks)
  {
  }
}

/**
 * @brief  毫秒延时
 * @param  nms: 延时毫秒数
 */
void delay_ms(u16 nms)
{
  while (nms--)
  {
    delay_us(1000);
  }
}
