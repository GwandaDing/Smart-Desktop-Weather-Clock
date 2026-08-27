#ifndef __SYS_H
#define __SYS_H

#include "stm32f4xx.h"
#include <stdint.h>

/* 基础数据类型定义 */
typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef int8_t    s8;
typedef int16_t   s16;
typedef int32_t   s32;
typedef volatile uint8_t   vu8;
typedef volatile uint16_t  vu16;
typedef volatile uint32_t  vu32;

/* 系统文件是否支持 UCOS(保留自原工程) */
#define SYSTEM_SUPPORT_OS  0

/* 位带操作,实现 51 风格的 GPIO 控制 */
#define BITBAND(addr, bitnum) ((addr & 0xF0000000) + 0x2000000 + ((addr & 0xFFFFF) << 5) + (bitnum << 2))
#define MEM_ADDR(addr)  *((volatile unsigned long *)(addr))
#define BIT_ADDR(addr, bitnum)  MEM_ADDR(BITBAND(addr, bitnum))

/* IO 口地址映射 */
#define GPIOA_ODR_Addr  (GPIOA_BASE + 20)
#define GPIOB_ODR_Addr  (GPIOB_BASE + 20)
#define GPIOC_ODR_Addr  (GPIOC_BASE + 20)
#define GPIOD_ODR_Addr  (GPIOD_BASE + 20)
#define GPIOE_ODR_Addr  (GPIOE_BASE + 20)
#define GPIOF_ODR_Addr  (GPIOF_BASE + 20)
#define GPIOG_ODR_Addr  (GPIOG_BASE + 20)
#define GPIOH_ODR_Addr  (GPIOH_BASE + 20)
#define GPIOI_ODR_Addr  (GPIOI_BASE + 20)

#define GPIOA_IDR_Addr  (GPIOA_BASE + 16)
#define GPIOB_IDR_Addr  (GPIOB_BASE + 16)
#define GPIOC_IDR_Addr  (GPIOC_BASE + 16)
#define GPIOD_IDR_Addr  (GPIOD_BASE + 16)
#define GPIOE_IDR_Addr  (GPIOE_BASE + 16)
#define GPIOF_IDR_Addr  (GPIOF_BASE + 16)
#define GPIOG_IDR_Addr  (GPIOG_BASE + 16)
#define GPIOH_IDR_Addr  (GPIOH_BASE + 16)
#define GPIOI_IDR_Addr  (GPIOI_BASE + 16)

/* IO 口操作,只对单个 IO 口有效(n 必须小于 16) */
#define PAout(n)  BIT_ADDR(GPIOA_ODR_Addr, n)
#define PAin(n)   BIT_ADDR(GPIOA_IDR_Addr, n)
#define PBout(n)  BIT_ADDR(GPIOB_ODR_Addr, n)
#define PBin(n)   BIT_ADDR(GPIOB_IDR_Addr, n)
#define PCout(n)  BIT_ADDR(GPIOC_ODR_Addr, n)
#define PCin(n)   BIT_ADDR(GPIOC_IDR_Addr, n)
#define PDout(n)  BIT_ADDR(GPIOD_ODR_Addr, n)
#define PDin(n)   BIT_ADDR(GPIOD_IDR_Addr, n)
#define PEout(n)  BIT_ADDR(GPIOE_ODR_Addr, n)
#define PEin(n)   BIT_ADDR(GPIOE_IDR_Addr, n)
#define PFout(n)  BIT_ADDR(GPIOF_ODR_Addr, n)
#define PFin(n)   BIT_ADDR(GPIOF_IDR_Addr, n)
#define PGout(n)  BIT_ADDR(GPIOG_ODR_Addr, n)
#define PGin(n)   BIT_ADDR(GPIOG_IDR_Addr, n)
#define PHout(n)  BIT_ADDR(GPIOH_ODR_Addr, n)
#define PHin(n)   BIT_ADDR(GPIOH_IDR_Addr, n)
#define PIout(n)  BIT_ADDR(GPIOI_ODR_Addr, n)
#define PIin(n)   BIT_ADDR(GPIOI_IDR_Addr, n)

/* 其它系统函数 */
void WFI_SET(void);       /* 执行 WFI 指令 */
void INTX_DISABLE(void);  /* 关闭所有中断 */
void INTX_ENABLE(void);   /* 开启所有中断 */
void MSR_MSP(u32 addr);   /* 设置栈地址 */

#endif
