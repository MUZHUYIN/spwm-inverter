/**
  * @file    I2C.c
  * @brief   硬件 I2C 驱动模块 - I2C1 主机通信，支持多字节发送和接收
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#include "stm32f10x.h"                  // Device header

/**
  * @brief   初始化 I2C1 外设 (主机模式，400kHz 快速模式)
  * @note    引脚重映射至 PB8 (SCL) / PB9 (SDA)，开漏输出，
  *          配置 400kHz 时钟速率、占空比 2:1，软件复位后使能
  */
void My_I2C1_Init(void)
{
	// 1. IO 引脚初始化
	// 对 I2C1 进行重映射
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_I2C1, ENABLE);

	// 2.对 PB8 PB9 进行初始化
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	// 3.初始化 I2C
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);	// 开启 I2C 时钟
	RCC_APB1PeriphResetCmd(RCC_APB1Periph_I2C1, ENABLE);	// 施加复位信号
	RCC_APB1PeriphResetCmd(RCC_APB1Periph_I2C1, DISABLE);	// 释放复位信号

	I2C_InitTypeDef I2C_InitStruct;
	I2C_InitStruct.I2C_ClockSpeed = 400000;		// 波特率 400k
	I2C_InitStruct.I2C_Mode = I2C_Mode_I2C;		// 标准的 I2C
	I2C_InitStruct.I2C_DutyCycle = I2C_DutyCycle_2;		// 占空比 2：1
	I2C_Init(I2C1, &I2C_InitStruct);

	I2C_Cmd(I2C1, ENABLE);		// 闭合 I2C 总开关
}

/**
 * @简介：通过 I2C 向从机发送若干个字节
 * @返回值：0 - 成功
 *         -1 - 寻址失败
 *         -2 - 发送的数据被拒绝 
 */
int My_I2C_SendBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pData, uint16_t Size)
{
    // 1.等待总线空闲
    while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_BUSY) == SET);

    // 2.发送起始位
    I2C_GenerateSTART(I2Cx, ENABLE);
    while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_SB) == RESET);

    // 3.寻址阶段
    // 清除 AF
    I2C_ClearFlag(I2Cx, I2C_FLAG_AF);

    // 发送 地址+RW#
    I2C_SendData(I2Cx, Addr & 0xfe);

    while(1){
        // 寻址成功
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_ADDR) == SET){
            break;
        }
        // 未收到 ACK，寻址应答失败
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_AF) == SET){
            I2C_GenerateSTOP(I2Cx, ENABLE);     // 发送停止位
            return -1;
        }
    }
    // 清除 ADDR （先读 SR1，再读 SR2）
    I2C_ReadRegister(I2Cx, I2C_Register_SR1);
    I2C_ReadRegister(I2Cx, I2C_Register_SR2);

    // 4.发送数据
    for(uint16_t i = 0; i < Size; i++){
        while(1){
            if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_AF) == SET){
                I2C_GenerateSTOP(I2Cx, ENABLE);     // 发送停止位
                return -2;      // 上一字节数据被拒收
            }
            if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_TXE) == SET){
                break;
            }
        }

        I2C_SendData(I2Cx, pData[i]);
    }

    while(1){
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_AF) == SET){
            I2C_GenerateSTOP(I2Cx, ENABLE);     // 发送停止位
            return -2;      // 上一字节数据被拒收
        }
        // 数据发送完成
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_BTF) == SET){
            break;
        }
    }

    // 5.发送停止位
    I2C_GenerateSTOP(I2Cx, ENABLE);

    return 0;   // 成功
}

/**
 * @简介：通过 I2C 从从机读取若干个字节
 * @返回值：0 - 读取成功
 *         -1 - 寻址失败
 */
int My_I2C_ReceiveBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pBuffer, uint16_t Size)
{
    // 1.等待总线空闲
    while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_BUSY) == SET);

    // 2.发送起始位
    I2C_GenerateSTART(I2Cx, ENABLE);
    while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_SB) == RESET);

    // 3.寻址阶段
    // 清除 AF
    I2C_ClearFlag(I2Cx, I2C_FLAG_AF);

    // 发送 地址+RW#
    I2C_SendData(I2Cx, Addr | 0x01);

    while(1){
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_ADDR) == SET){
            break;
        }
        if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_AF) == SET){
            I2C_GenerateSTOP(I2Cx, ENABLE);
            return -1;
        }
    }
    // 清除 ADDR
    I2C_ReadRegister(I2Cx, I2C_Register_SR1);
    I2C_ReadRegister(I2Cx, I2C_Register_SR2);

    // 4.接收数据
    if(Size == 1){
        // 向 ACK 写 0
        I2C_AcknowledgeConfig(I2Cx, DISABLE);
        // 发送停止位
        I2C_GenerateSTOP(I2Cx, ENABLE);
        // 等待 RXNE 置位
        while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_RXNE) == RESET);
        // 读取数据
        pBuffer[0] = I2C_ReceiveData(I2Cx);
    }
    else if(Size == 2){
        // 向 ACK 写 1
        I2C_AcknowledgeConfig(I2Cx, ENABLE);
        // 等待 RXNE 置位
        while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_RXNE) == RESET);
        // 读取数据
        pBuffer[0] = I2C_ReceiveData(I2Cx);

        // 向 ACK 写 0
        I2C_AcknowledgeConfig(I2Cx, DISABLE);
        // 发送停止位
        I2C_GenerateSTOP(I2Cx, ENABLE);
        // 等待 RXNE 置位
        while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_RXNE) == RESET);
        // 读取数据
        pBuffer[1] = I2C_ReceiveData(I2Cx);
    }
    else{
        // 向 ACK 写 1
        I2C_AcknowledgeConfig(I2Cx, ENABLE);
        for(uint16_t i = 0; i < Size - 1; i++){
            // 等待 RXNE 置位
            while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_RXNE) == RESET);
            // 读取数据
            pBuffer[i] = I2C_ReceiveData(I2Cx);
        }

        // 向 ACK 写 0
        I2C_AcknowledgeConfig(I2Cx, DISABLE);
        // 发送停止位
        I2C_GenerateSTOP(I2Cx, ENABLE);
        // 等待 RXNE 置位
        while(I2C_GetFlagStatus(I2Cx, I2C_FLAG_RXNE) == RESET);
        // 读取最后一个数据
        pBuffer[Size - 1] = I2C_ReceiveData(I2Cx);
    }

    // 5.发送停止位
    // I2C_GenerateSTOP(I2Cx, ENABLE);

    return 0;
}
