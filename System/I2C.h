/**
  * @file    I2C.h
  * @brief   硬件 I2C 驱动模块头文件 - I2C1 初始化及数据收发接口
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#ifndef _I2C_H_
#define _I2C_H_

#include "stm32f10x.h"

/**
  * @brief   初始化 I2C1 外设 (PB8-SCL, PB9-SDA, 400kHz 快速模式)
  */
void My_I2C1_Init(void);

/**
  * @brief   通过 I2C 向从机发送若干字节数据
  * @param   I2Cx   I2C 外设指针 (I2C1 或 I2C2)
  * @param   Addr   从机 7 位地址 (最低位自动清零为写模式)
  * @param   pData  待发送数据缓冲区指针
  * @param   Size   发送字节数
  * @retval  0  发送成功
  * @retval  -1 寻址失败 (未收到 ACK)
  * @retval  -2 数据被从机拒绝
  */
int My_I2C_SendBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pData, uint16_t Size);

/**
  * @brief   通过 I2C 从从机接收若干字节数据
  * @param   I2Cx   I2C 外设指针 (I2C1 或 I2C2)
  * @param   Addr   从机 7 位地址 (最低位自动置位为读模式)
  * @param   pData  接收数据缓冲区指针
  * @param   Size   接收字节数
  * @retval  0  接收成功
  * @retval  -1 寻址失败 (未收到 ACK)
  */
int My_I2C_ReceiveBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pData, uint16_t Size);

#endif
