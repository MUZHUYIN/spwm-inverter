/**
  * @file    Delay.h
  * @brief   延时模块头文件 - SysTick 微秒/毫秒/秒级延时及毫秒级系统滴答计时器
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/**
  * @brief   初始化 SysTick 定时器，配置为每 1ms 产生一次中断，驱动 currentTick 自增
  * @param   无
  * @retval  无
  */
void Delay_Init(void);

/**
  * @brief   微秒级阻塞延时，基于 SysTick 轮询计数实现
  * @param   us  延时时长，单位微秒，范围：0~233015
  * @retval  无
  */
void Delay_us(uint32_t us);

/**
  * @brief   毫秒级阻塞延时，内部循环调用 Delay_us(1000) 实现
  * @param   ms  延时时长，单位毫秒，范围：0~4294967295
  * @retval  无
  */
void Delay_ms(uint32_t ms);

/**
  * @brief   秒级阻塞延时，内部循环调用 Delay_ms(1000) 实现
  * @param   s   延时时长，单位秒，范围：0~4294967295
  * @retval  无
  */
void Delay_s(uint32_t s);

/**
  * @brief   全局毫秒级系统滴答计时器，由 SysTick_Handler 每 1ms 自增
  * @note    使用 volatile 修饰，确保在中断与主循环之间可见性正确
  */
extern volatile uint32_t currentTick;       // 声明，不是定义，不分配内存

/**
  * @brief   基于 currentTick 的非阻塞毫秒延时，等待期间 CPU 空转
  * @param   ms  延时时长，单位毫秒
  * @retval  无
  * @note    与 Delay_ms 不同，此函数依赖 SysTick 中断驱动的 currentTick 计数器
  */
void My_Delay(uint32_t ms);

/**
  * @brief   初始化 TIM3 时基单元，配置为 1kHz 上计数模式（PSC=71, ARR=999）
  * @param   无
  * @retval  无
  * @note    时钟源 72MHz / (71+1) / (999+1) = 1kHz，即 1ms 周期
  */
void My_TIM3_TimeBaseInit(void);

/**
  * @brief   初始化 TIM3 并使能其更新中断，配置 NVIC 优先级为抢占 0 / 子优先级 0
  * @param   无
  * @retval  无
  * @note    内部先调用 My_TIM3_TimeBaseInit 完成时基配置，再使能 TIM_IT_Update 中断
  */
void My_TIM3_IT_Init(void);

#endif
