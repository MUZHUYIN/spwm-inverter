/**
  * @file    main.h
  * @brief   主程序头文件 - 包含所有模块头文件的聚合头文件
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __MAIN_H
#define __MAIN_H

/* ======== STM32 标准外设库 ======== */
#include "stm32f10x.h"

/* ======== 系统基础模块 ======== */
#include "Delay.h"          // 延时模块：SysTick 延时、currentTick 计时器

/* ======== 通信接口模块 ======== */
#include "I2C.h"            // I2C 驱动：用于 OLED 等外设通信
#include "Usart.h"          // 串口模块：USART2 数据发送

/* ======== SPWM 逆变核心模块 ======== */
#include "SPWM.h"           // SPWM 模块：TIM1 中心对齐 PWM、DDS 相位累加、死区控制
#include "FreqCtrl.h"       // 频率控制模块：输出频率设定与调节

/* ======== 信号采集与人机交互模块 ======== */
#include "ADC_Sample.h"     // ADC 采样模块：输出电压检测
#include "Button.h"         // 按键模块：频率调节按键处理
#include "OLED.h"           // OLED 显示模块：SSD1306 驱动与界面显示

/* ======== 控制算法模块 ======== */
#include "PID.h"            // PID 控制模块：闭环反馈稳压控制，自动调节调制指数

#endif
