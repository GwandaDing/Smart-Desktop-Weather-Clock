#include "24cxx.h"
#include "delay.h"

/*****************************************************************************
 * @name       :void AT24CXX_Init(void)
 * @function   :初始化 IIC 接口
 *****************************************************************************/
void AT24CXX_Init(void)
{
  IIC_Init();
}

/*****************************************************************************
 * @name       :u8 AT24CXX_ReadOneByte(u16 ReadAddr)
 * @function   :在指定地址读取一个字节
 *****************************************************************************/
u8 AT24CXX_ReadOneByte(u16 ReadAddr)
{
  u8 temp = 0;
  IIC_Start();
  if (EE_TYPE > AT24C16)
  {
    IIC_Send_Byte(0XA0);        /* 发送写命令 */
    IIC_Wait_Ack();
    IIC_Send_Byte(ReadAddr >> 8); /* 发送高地址 */
    IIC_Wait_Ack();
  }
  else
  {
    IIC_Send_Byte(0XA0 + ((ReadAddr / 256) << 1)); /* 发送器件地址 0XA0, 写数据 */
  }
  IIC_Wait_Ack();
  IIC_Send_Byte(ReadAddr % 256);  /* 发送低地址 */
  IIC_Wait_Ack();
  IIC_Start();
  IIC_Send_Byte(0XA1);            /* 进入接收模式 */
  IIC_Wait_Ack();
  temp = IIC_Read_Byte(0);
  IIC_Stop();
  return temp;
}

/*****************************************************************************
 * @name       :void AT24CXX_WriteOneByte(u16 WriteAddr, u8 DataToWrite)
 * @function   :在指定地址写入一个字节
 *****************************************************************************/
void AT24CXX_WriteOneByte(u16 WriteAddr, u8 DataToWrite)
{
  IIC_Start();
  if (EE_TYPE > AT24C16)
  {
    IIC_Send_Byte(0XA0);        /* 发送写命令 */
    IIC_Wait_Ack();
    IIC_Send_Byte(WriteAddr >> 8); /* 发送高地址 */
    IIC_Wait_Ack();
  }
  else
  {
    IIC_Send_Byte(0XA0 + ((WriteAddr / 256) << 1)); /* 发送器件地址 0XA0, 写数据 */
  }
  IIC_Wait_Ack();
  IIC_Send_Byte(WriteAddr % 256); /* 发送低地址 */
  IIC_Wait_Ack();
  IIC_Send_Byte(DataToWrite);     /* 发送字节 */
  IIC_Wait_Ack();
  IIC_Stop();
  delay_ms(10);
}

/*****************************************************************************
 * @name       :void AT24CXX_WriteLenByte(u16 WriteAddr, u32 DataToWrite, u8 Len)
 * @function   :在指定地址开始写入指定长度的数据(Len 为 2 或 4)
 *****************************************************************************/
void AT24CXX_WriteLenByte(u16 WriteAddr, u32 DataToWrite, u8 Len)
{
  u8 t;
  for (t = 0; t < Len; t++)
  {
    AT24CXX_WriteOneByte(WriteAddr + t, (DataToWrite >> (8 * t)) & 0xff);
  }
}

/*****************************************************************************
 * @name       :u32 AT24CXX_ReadLenByte(u16 ReadAddr, u8 Len)
 * @function   :在指定地址开始读取指定长度的数据(Len 为 2 或 4)
 *****************************************************************************/
u32 AT24CXX_ReadLenByte(u16 ReadAddr, u8 Len)
{
  u8 t;
  u32 temp = 0;
  for (t = 0; t < Len; t++)
  {
    temp <<= 8;
    temp += AT24CXX_ReadOneByte(ReadAddr + Len - t - 1);
  }
  return temp;
}

/*****************************************************************************
 * @name       :u8 AT24CXX_Check(void)
 * @function   :检查 AT24CXX 是否正常
 * @retvalue   :0-正常, 1-失败
 *****************************************************************************/
u8 AT24CXX_Check(void)
{
  u8 temp;
  temp = AT24CXX_ReadOneByte(255);
  if (temp == 0X55) return 0;
  else
  {
    AT24CXX_WriteOneByte(255, 0X55);
    temp = AT24CXX_ReadOneByte(255);
    if (temp == 0X55) return 0;
  }
  return 1;
}

/*****************************************************************************
 * @name       :void AT24CXX_Read(u16 ReadAddr, u8 *pBuffer, u16 NumToRead)
 * @function   :从指定地址开始读取指定数量的数据
 *****************************************************************************/
void AT24CXX_Read(u16 ReadAddr, u8 *pBuffer, u16 NumToRead)
{
  while (NumToRead)
  {
    *pBuffer++ = AT24CXX_ReadOneByte(ReadAddr++);
    NumToRead--;
  }
}

/*****************************************************************************
 * @name       :void AT24CXX_Write(u16 WriteAddr, u8 *pBuffer, u16 NumToWrite)
 * @function   :从指定地址开始写入指定数量的数据
 *****************************************************************************/
void AT24CXX_Write(u16 WriteAddr, u8 *pBuffer, u16 NumToWrite)
{
  while (NumToWrite--)
  {
    AT24CXX_WriteOneByte(WriteAddr, *pBuffer);
    WriteAddr++;
    pBuffer++;
  }
}
