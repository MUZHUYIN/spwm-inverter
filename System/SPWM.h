/**
  * @file    SPWM.h
  * @brief   SPWM 模块头文件 - 正弦脉宽调变核心算法及 TIM1 高级定时器配置
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __SPWM_H
#define __SPWM_H

#include "stm32f10x.h"

/** @brief 载波频率 20kHz */
#define SPWM_CARRIER_FREQ   20000       // 载波频率 20kHz

/** @brief ARR = 72MHz/(2*20kHz) - 1，中心对齐模式下定时器自动重装载值 */
#define SPWM_ARR_VALUE      1799        // ARR = 72MHz/(2*20kHz) - 1

/** @brief 死区时间 ~1.0us (72 * 13.89ns)，防止上下桥臂直通 */
#define SPWM_DEADTIME       72          // 死区 ~1.0us (72 * 13.89ns)

/** @brief 正弦查找表点数，DDS 相位累加器以此为周期查表 */
#define SPWM_TABLE_SIZE     256         // 正弦表点数

/** @brief 256 点正弦查找表声明，值范围 0~65535，中心值 32768 */
extern const uint16_t sine_table[SPWM_TABLE_SIZE];

/**
  * @brief   初始化 SPWM 模块：配置 TIM1 中心对齐互补 PWM、死区、更新中断及 GPIO
  * @note    包含 GPIO、时基、输出比较、BDTR、NVIC 全部初始化流程
  */
void SPWM_Init(void);

/**
  * @brief   启动 SPWM 输出，清零相位累加器并使能 MOE 和定时器
  */
void SPWM_Start(void);

/**
  * @brief   停止 SPWM 输出，关闭 MOE 禁止所有 PWM 输出
  */
void SPWM_Stop(void);

/**
  * @brief   设置调制指数（调制度）
  * @param   m  调制指数，范围 0.0f ~ 1.0f
  */
void SPWM_SetModIndex(float m);

/**
  * @brief   获取当前调制指数
  * @retval  当前调制指数 (0.0f ~ 1.0f)
  */
float SPWM_GetModIndex(void);

#endif
