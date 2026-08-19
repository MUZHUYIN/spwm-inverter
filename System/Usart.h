/**
  * @file    Usart.h
  * @brief   串口通信模块头文件 - USART2 串口驱动，支持 printf 重定向和状态数据上报
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/**
  * @brief   初始化 USART2 串口 (PA2-TX, PA3-RX, 115200 8N1)
  */
void Usart_Init(void);

/**
  * @brief   通过 USART2 发送单个字节
  * @param   Byte 要发送的字节数据
  */
void Usart_SendByte(uint8_t Byte);

/**
  * @brief   通过 USART2 发送字符串
  * @param   str 以 '\0' 结尾的字符串指针
  * @note    等待最后一个字节发送完成 (TC 标志) 后返回
  */
void Usart_SendString(char *str);

/**
  * @brief   格式化打印函数 (类似 printf)
  * @param   format 格式化字符串
  * @param   ...    可变参数列表
  * @note    内部使用 128 字节缓冲区，超出部分将被截断
  */
void Usart_Printf(char *format, ...);

/**
  * @brief   发送逆变器运行状态数据帧
  * @param   freq_0p1hz 频率值，单位 0.1Hz (如 5000 表示 500.0Hz)
  * @param   voltage    输出电压有效值 (V)
  * @param   mod_index  调制度 (0.0~1.0)
  * @param   status     状态字符串 (如 "RUN", "STOP", "FAULT")
  * @note    数据帧格式: F:50.0,V:220.5,M:0.80,S:RUN\r\n
  */
void Usart_SendStatus(uint16_t freq_0p1hz, float voltage, float mod_index, char *status);

#endif
