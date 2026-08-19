/**
  * @file    stm32f10x_it.c
  * @brief   中断处理文件 - 包含 Cortex-M3 系统异常和 STM32 外设中断处理函数
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x_it.h"
#include "SPWM.h"
#include "Delay.h"

// 外部变量 (定义在 SPWM.c)
extern volatile uint32_t g_phase_acc;
extern volatile uint32_t g_phase_inc;
extern volatile float    g_mod_index;
extern const uint16_t    sine_table[SPWM_TABLE_SIZE];

/**
  * @brief   NMI 不可屏蔽中断处理函数
  * @note    NMI 由硬件触发（如时钟安全系统 CSS），此处为空实现
  */
void NMI_Handler(void)
{
}

/**
  * @brief   硬件故障异常处理函数
  * @note    发生硬件错误（如非法内存访问、除零等）时进入死循环，便于调试器捕获
  */
void HardFault_Handler(void)
{
    while(1);
}

/**
  * @brief   内存管理故障异常处理函数
  * @note    发生 MPU 访问违规时进入死循环，便于调试器捕获
  */
void MemManage_Handler(void)
{
    while(1);
}

/**
  * @brief   总线故障异常处理函数
  * @note    发生总线访问错误（如访问不存在的外设地址）时进入死循环
  */
void BusFault_Handler(void)
{
    while(1);
}

/**
  * @brief   用法故障异常处理函数
  * @note    发生指令执行错误（如未定义指令、非法状态切换）时进入死循环
  */
void UsageFault_Handler(void)
{
    while(1);
}

/**
  * @brief   系统服务调用异常处理函数
  * @note    SVC 指令触发的异常，本项目未使用 RTOS，此处为空实现
  */
void SVC_Handler(void)
{
}

/**
  * @brief   调试监控异常处理函数
  * @note    调试器相关异常，此处为空实现
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief   PendSV 可挂起系统服务异常处理函数
  * @note    本项目未使用 RTOS 上下文切换，此处为空实现
  */
void PendSV_Handler(void)
{
}

/**
  * @brief   SysTick 定时器中断处理函数，每 1ms 触发一次，将 currentTick 自增 1
  * @note    currentTick 是系统全局毫秒级时基，供 main 循环中的时间片任务调度使用
  */
void SysTick_Handler(void)
{
    currentTick++;
}

/**
  * @brief   TIM1 更新中断处理函数 - SPWM DDS 核心算法执行入口
  *
  * @details DDS（直接数字频率合成）算法工作流程：
  *          1. 相位累加：每次中断将 g_phase_inc（相位增量）加到 g_phase_acc（相位累加器）上
  *             - g_phase_inc 决定输出频率：freq_out = f_clk * g_phase_inc / 2^32
  *             - 其中 f_clk 为 TIM1 更新频率（即 PWM 载波频率）
  *          2. 相位-幅度转换：取 g_phase_acc 的高 8 位作为正弦表索引
  *             - sine_table[256] 存储了一个完整正弦周期的 256 个采样点
  *             - 高 8 位溢出自动实现 2*pi 取模，无需额外判断
  *          3. 占空比计算：将正弦值乘以调制度 g_mod_index 后缩放到 ARR 范围
  *             - ccr = sine_val * g_mod_index * arr / 65536
  *             - g_mod_index 范围 0~1.0，控制输出电压幅度
  *          4. PWM 输出：
  *             - CCR1 = ccr        → CH1 输出正半周 PWM 波形
  *             - CCR2 = arr - ccr  → CH2 输出反相 PWM 波形（负半周）
  *             - 两路互补信号经 H 桥驱动后合成完整的正弦波输出
  *
  * @note    此中断由 TIM1 溢出事件触发，频率等于 PWM 载波频率（中心对齐模式下为 f_clk/(2*ARR)）
  */
// TIM1 更新中断 - SPWM 核心: DDS 相位累加 + CCR 更新
void TIM1_UP_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)
    {
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);

        // DDS 相位累加
        g_phase_acc += g_phase_inc;

        // 取高 8 位作为正弦表索引
        uint8_t index = (uint8_t)(g_phase_acc >> 24);

        // 读取正弦值并缩放到 ARR
        uint16_t sine_val = sine_table[index];
        uint16_t arr = TIM1->ARR;
        uint16_t ccr = (uint16_t)((uint32_t)(sine_val * g_mod_index) * arr / 65536);

        // 更新 CCR: CH1 正半周, CH2 反相
        TIM1->CCR1 = ccr;
        TIM1->CCR2 = arr - ccr;
    }
}
