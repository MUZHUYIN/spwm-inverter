/**
  * @file    ADC_Sample.h
  * @brief   ADC 采样模块头文件 - 基于 ADC1 通道 0 的电压采集，带滑动平均滤波
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __ADC_SAMPLE_H
#define __ADC_SAMPLE_H

#include "stm32f10x.h"

/**
  * @brief   电压分压电阻比值，硬件采用 (10k+1k)/1k 分压网络
  */
#define ADC_DIVIDER_RATIO   11.0f       // 电压分压比 (10k+1k)/1k

/**
  * @brief   滑动平均滤波的采样缓冲区深度，取 16 点平均
  */
#define ADC_AVG_SAMPLES     16          // 滑动平均采样数

/**
  * @brief   初始化 ADC1 通道 0 及相关 GPIO，配置 12 位单次转换模式
  * @retval  无
  */
void ADC_Sample_Init(void);

/**
  * @brief   执行一次 ADC 单次转换并返回原始 12 位数字值
  * @retval  0~4095 的 ADC 原始采样值
  * @note    函数内部阻塞等待转换完成
  */
uint16_t ADC_Sample_GetRaw(void);

/**
  * @brief   获取经滑动平均滤波和分压比换算后的实际电压值
  * @retval  实际电压值 (单位: V)，已乘以 ADC_DIVIDER_RATIO
  * @note    内部维护 16 点环形缓冲区，在缓冲区填满前使用已有数据平均
  */
float ADC_Sample_GetVoltage(void);

#endif
