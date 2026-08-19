/**
  * @file    Usart.c
  * @brief   串口通信模块 - USART2 (PA2/PA3)，115200 8N1，printf 重定向，运行状态上报
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#include "stm32f10x.h"
#include "Usart.h"
#include <stdio.h>
#include <stdarg.h>

/**
  * @brief   初始化 USART2 串口外设
  * @note    配置 PA2 为复用推挽输出 (TX)，PA3 为上拉输入 (RX)，
  *          波特率 115200，8 位数据，无校验，1 位停止位
  */
void Usart_Init(void)
{
    // USART2: PA2-TX, PA3-RX
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    // PA2 - TX (AF 推挽)
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PA3 - RX (上拉输入)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // USART2 参数: 115200, 8N1
    USART_InitTypeDef USART_InitStruct;
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_Init(USART2, &USART_InitStruct);

    USART_Cmd(USART2, ENABLE);
}

/**
  * @brief   通过 USART2 发送单个字节
  * @param   Byte 要发送的字节数据
  * @note    阻塞等待 TXE (发送数据寄存器空) 标志置位后返回
  */
void Usart_SendByte(uint8_t Byte)
{
    USART_SendData(USART2, Byte);
    while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
}

/**
  * @brief   通过 USART2 发送以 '\0' 结尾的字符串
  * @param   str 字符串指针
  * @note    逐字节发送，最后等待 TC (发送完成) 标志置位
  */
void Usart_SendString(char *str)
{
    while(*str){
        Usart_SendByte((uint8_t)*str);
        str++;
    }
    while(USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
}

/**
  * @brief   fputc 重定向函数 - 将 printf 输出重定向到 USART2
  * @param   ch  要输出的字符
  * @param   f   文件指针 (未使用)
  * @retval  输出的字符
  * @note    配合 MicroLIB 或标准库使用，使 printf / puts 等函数输出到串口
  */
// printf 重定向
int fputc(int ch, FILE *f)
{
    Usart_SendByte((uint8_t)ch);
    return ch;
}

/**
  * @brief   格式化串口打印函数
  * @param   format 格式化字符串 (支持 %d, %f, %s 等标准格式符)
  * @param   ...    可变参数
  * @note    内部使用 128 字节栈缓冲区，格式化后通过 USART2 发送
  */
void Usart_Printf(char *format, ...)
{
    char buf[128];
    va_list arg;
    va_start(arg, format);
    vsnprintf(buf, sizeof(buf), format, arg);
    va_end(arg);
    Usart_SendString(buf);
}

/**
  * @brief   发送逆变器运行状态数据帧
  * @param   freq_0p1hz 频率值，单位 0.1Hz (如 5000 表示 500.0Hz)
  * @param   voltage    输出电压有效值 (V)
  * @param   mod_index  SPWM 调制度 (0.0~1.0)
  * @param   status     状态字符串 ("RUN" / "STOP" / "FAULT")
  * @note    协议格式: F:频率,V:电压,M:调制度,S:状态\r\n
  *          示例: F:50.0,V:220.5,M:0.80,S:RUN\r\n
  */
// 发送运行状态数据
// 格式: F:50.0,V:220.5,M:0.80,S:RUN\r\n
void Usart_SendStatus(uint16_t freq_0p1hz, float voltage, float mod_index, char *status)
{
    char buf[64];
    uint16_t freq_int = freq_0p1hz / 10;
    uint16_t freq_dec = freq_0p1hz % 10;
    uint16_t volt_int = (uint16_t)voltage;
    uint16_t volt_dec = (uint16_t)((voltage - volt_int) * 10);
    uint16_t mod_int = (uint16_t)mod_index;
    uint16_t mod_dec = (uint16_t)((mod_index - mod_int) * 100);

    snprintf(buf, sizeof(buf), "F:%d.%d,V:%d.%d,M:%d.%02d,S:%s\r\n",
             freq_int, freq_dec, volt_int, volt_dec,
             mod_int, mod_dec, status);
    Usart_SendString(buf);
}
