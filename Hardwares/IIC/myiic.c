#include "myiic.h"
#include "delay.h"
#include "stm32f4xx_hal.h"

/*****************************************************************************
 * @name       :void IIC_Init(void)
 * @function   :初始化 IIC(HAL 版)
 *****************************************************************************/
void IIC_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* PB8/PB9 输出模式 */
  GPIO_InitStruct.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  IIC_SCL = 1;
  IIC_SDA = 1;
}

/*****************************************************************************
 * @name       :void IIC_Start(void)
 * @function   :产生 IIC 起始信号
 *****************************************************************************/
void IIC_Start(void)
{
  SDA_OUT();       /* sda 线输出 */
  IIC_SDA = 1;
  IIC_SCL = 1;
  delay_us(4);
  IIC_SDA = 0;     /* START: CLK 高电平期间, DATA 由高变低 */
  delay_us(4);
  IIC_SCL = 0;     /* 钳住 I2C 总线, 准备发送/接收数据 */
}

/*****************************************************************************
 * @name       :void IIC_Stop(void)
 * @function   :产生 IIC 停止信号
 *****************************************************************************/
void IIC_Stop(void)
{
  SDA_OUT();       /* sda 线输出 */
  IIC_SCL = 0;
  IIC_SDA = 0;     /* STOP: CLK 高电平期间, DATA 由低变高 */
  delay_us(4);
  IIC_SCL = 1;
  IIC_SDA = 1;     /* 释放 I2C 总线 */
  delay_us(4);
}

/*****************************************************************************
 * @name       :u8 IIC_Wait_Ack(void)
 * @function   :等待应答信号
 * @retvalue   :0-成功, 1-失败
 *****************************************************************************/
u8 IIC_Wait_Ack(void)
{
  u8 ucErrTime = 0;
  SDA_IN();        /* SDA 设置为输入 */
  IIC_SDA = 1;
  delay_us(1);
  IIC_SCL = 1;
  delay_us(1);
  while (READ_SDA)
  {
    ucErrTime++;
    if (ucErrTime > 250)
    {
      IIC_Stop();
      return 1;
    }
  }
  IIC_SCL = 0;     /* 时钟拉低 */
  return 0;
}

/*****************************************************************************
 * @name       :void IIC_Ack(void)
 * @function   :产生 ACK 应答信号
 *****************************************************************************/
void IIC_Ack(void)
{
  IIC_SCL = 0;
  SDA_OUT();
  IIC_SDA = 0;
  delay_us(2);
  IIC_SCL = 1;
  delay_us(2);
  IIC_SCL = 0;
}

/*****************************************************************************
 * @name       :void IIC_NAck(void)
 * @function   :不产生 ACK 应答信号
 *****************************************************************************/
void IIC_NAck(void)
{
  IIC_SCL = 0;
  SDA_OUT();
  IIC_SDA = 1;
  delay_us(2);
  IIC_SCL = 1;
  delay_us(2);
  IIC_SCL = 0;
}

/*****************************************************************************
 * @name       :void IIC_Send_Byte(u8 txd)
 * @function   :通过 IIC 总线发送一个字节
 *****************************************************************************/
void IIC_Send_Byte(u8 txd)
{
  u8 t;
  SDA_OUT();
  IIC_SCL = 0;     /* 拉低时钟开始数据传输 */
  for (t = 0; t < 8; t++)
  {
    IIC_SDA = (txd & 0x80) >> 7;
    txd <<= 1;
    delay_us(2);
    IIC_SCL = 1;
    delay_us(2);
    IIC_SCL = 0;
    delay_us(2);
  }
}

/*****************************************************************************
 * @name       :u8 IIC_Read_Byte(unsigned char ack)
 * @function   :通过 IIC 总线读取一个字节
 * @parameters :ack: 0-发送 nACK, 1-发送 ACK
 *****************************************************************************/
u8 IIC_Read_Byte(unsigned char ack)
{
  unsigned char i, receive = 0;
  SDA_IN();        /* SDA 设置为输入 */
  for (i = 0; i < 8; i++)
  {
    IIC_SCL = 0;
    delay_us(2);
    IIC_SCL = 1;
    receive <<= 1;
    if (READ_SDA) receive++;
    delay_us(1);
  }
  if (!ack)
    IIC_NAck();    /* 发送 nACK */
  else
    IIC_Ack();     /* 发送 ACK */
  return receive;
}
