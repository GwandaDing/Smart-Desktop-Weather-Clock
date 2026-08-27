#ifndef __MYIIC_H
#define __MYIIC_H

#include "sys.h"

/* IO 方向设置(软件 I2C, PB8=SCL, PB9=SDA) */
#define SDA_IN()  {GPIOB->MODER &= ~(3 << (9 * 2)); GPIOB->MODER |= 0 << (9 * 2);}  /* PB9 输入 */
#define SDA_OUT() {GPIOB->MODER &= ~(3 << (9 * 2)); GPIOB->MODER |= 1 << (9 * 2);}  /* PB9 输出 */

/* IO 操作 */
#define IIC_SCL    PBout(8)   /* SCL */
#define IIC_SDA    PBout(9)   /* SDA */
#define READ_SDA   PBin(9)    /* 读 SDA */

/* IIC 操作函数 */
void IIC_Init(void);                 /* 初始化 IIC IO */
void IIC_Start(void);                /* 产生 IIC 起始信号 */
void IIC_Stop(void);                 /* 产生 IIC 停止信号 */
void IIC_Send_Byte(u8 txd);          /* IIC 发送一个字节 */
u8   IIC_Read_Byte(unsigned char ack); /* IIC 读取一个字节 */
u8   IIC_Wait_Ack(void);             /* IIC 等待 ACK */
void IIC_Ack(void);                  /* IIC 产生 ACK */
void IIC_NAck(void);                 /* IIC 不产生 ACK */

#endif
