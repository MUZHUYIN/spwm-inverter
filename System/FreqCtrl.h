/**
  * @file    FreqCtrl.h
  * @brief   频率控制模块头文件 - 通过 DDS 相位增量实现输出频率的数字控制
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __FREQ_CTRL_H
#define __FREQ_CTRL_H

#include "stm32f10x.h"

/** @brief 最低允许频率 40.0 Hz（单位 0.1Hz） */
#define FREQ_MIN        400     // 40.0 Hz (0.1Hz 单位)

/** @brief 最高允许频率 70.0 Hz（单位 0.1Hz） */
#define FREQ_MAX        700     // 70.0 Hz

/** @brief 默认输出频率 50.0 Hz（单位 0.1Hz） */
#define FREQ_DEFAULT    500     // 50.0 Hz

/** @brief 小步进频率调整量 1.0 Hz（单位 0.1Hz） */
#define FREQ_STEP_SMALL 10      // 1.0 Hz

/** @brief 大步进频率调整量 10.0 Hz（单位 0.1Hz） */
#define FREQ_STEP_LARGE 100     // 10.0 Hz

/**
  * @brief   初始化频率控制模块，将频率设为默认值并更新 DDS 相位增量
  */
void     FreqCtrl_Init(void);

/**
  * @brief   设置目标输出频率
  * @param   freq_0p1hz  目标频率，单位 0.1Hz（例如 500 代表 50.0Hz）
  * @note    超出 FREQ_MIN ~ FREQ_MAX 范围将被限幅
  */
void     FreqCtrl_SetFreq(uint16_t freq_0p1hz);

/**
  * @brief   小步进增加频率（+1.0 Hz）
  */
void     FreqCtrl_Increase(void);

/**
  * @brief   小步进降低频率（-1.0 Hz）
  */
void     FreqCtrl_Decrease(void);

/**
  * @brief   大步进增加频率（+10.0 Hz）
  */
void     FreqCtrl_IncreaseLarge(void);

/**
  * @brief   大步进降低频率（-10.0 Hz）
  */
void     FreqCtrl_DecreaseLarge(void);

/**
  * @brief   获取当前输出频率
  * @retval  当前频率，单位 0.1Hz（例如 500 代表 50.0Hz）
  */
uint16_t FreqCtrl_GetFreq(void);

/**
  * @brief   获取当前 DDS 相位增量值
  * @retval  当前相位增量，可直接用于 ISR 中的相位累加
  */
uint32_t FreqCtrl_GetPhaseInc(void);

#endif
