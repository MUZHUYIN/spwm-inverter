/**
  * @file    FreqCtrl.c
  * @brief   频率控制模块 - 管理输出频率，计算 DDS 相位增量，支持按键调频
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"
#include "FreqCtrl.h"
#include "SPWM.h"

/** @brief 当前输出频率，单位 0.1Hz（例如 500 代表 50.0Hz） */
static uint16_t g_freq_0p1hz = FREQ_DEFAULT;   // 当前频率 (0.1Hz 单位)

// 外部变量 (定义在 SPWM.c)
/** @brief DDS 相位增量，由 SPWM 模块定义，本模块负责计算并写入 */
extern volatile uint32_t g_phase_inc;

// 根据频率计算 DDS 相位增量并更新全局变量
// phase_inc = (freq_0p1hz / 10.0) * 2^32 / 20000.0
//           = freq_0p1hz * 21474.83648

/**
  * @brief   根据当前频率计算 DDS 相位增量并更新 g_phase_inc
  * @note    计算公式: phase_inc = freq_0p1hz * 21474.83648
  *          等效于 (freq_Hz) * 2^32 / 20000（载波频率）
  */
static void FreqCtrl_UpdatePhaseInc(void)
{
    g_phase_inc = (uint32_t)((double)g_freq_0p1hz * 21474.83648);
}

/**
  * @brief   初始化频率控制模块，将频率设为默认值并更新 DDS 相位增量
  */
void FreqCtrl_Init(void)
{
    g_freq_0p1hz = FREQ_DEFAULT;
    FreqCtrl_UpdatePhaseInc();
}

/**
  * @brief   设置目标输出频率
  * @param   freq_0p1hz  目标频率，单位 0.1Hz（例如 500 代表 50.0Hz）
  * @note    超出 FREQ_MIN ~ FREQ_MAX 范围将被限幅
  */
void FreqCtrl_SetFreq(uint16_t freq_0p1hz)
{
    if(freq_0p1hz < FREQ_MIN) freq_0p1hz = FREQ_MIN;
    if(freq_0p1hz > FREQ_MAX) freq_0p1hz = FREQ_MAX;
    g_freq_0p1hz = freq_0p1hz;
    FreqCtrl_UpdatePhaseInc();
}

/**
  * @brief   小步进增加频率（+1.0 Hz）
  */
void FreqCtrl_Increase(void)
{
    uint16_t new_freq = g_freq_0p1hz + FREQ_STEP_SMALL;
    if(new_freq > FREQ_MAX) new_freq = FREQ_MAX;
    FreqCtrl_SetFreq(new_freq);
}

/**
  * @brief   小步进降低频率（-1.0 Hz）
  */
void FreqCtrl_Decrease(void)
{
    uint16_t new_freq = g_freq_0p1hz;
    if(new_freq < FREQ_MIN + FREQ_STEP_SMALL){
        new_freq = FREQ_MIN;
    } else {
        new_freq -= FREQ_STEP_SMALL;
    }
    FreqCtrl_SetFreq(new_freq);
}

/**
  * @brief   大步进增加频率（+10.0 Hz）
  */
void FreqCtrl_IncreaseLarge(void)
{
    uint16_t new_freq = g_freq_0p1hz + FREQ_STEP_LARGE;
    if(new_freq > FREQ_MAX) new_freq = FREQ_MAX;
    FreqCtrl_SetFreq(new_freq);
}

/**
  * @brief   大步进降低频率（-10.0 Hz）
  */
void FreqCtrl_DecreaseLarge(void)
{
    uint16_t new_freq = g_freq_0p1hz;
    if(new_freq < FREQ_MIN + FREQ_STEP_LARGE){
        new_freq = FREQ_MIN;
    } else {
        new_freq -= FREQ_STEP_LARGE;
    }
    FreqCtrl_SetFreq(new_freq);
}

/**
  * @brief   获取当前输出频率
  * @retval  当前频率，单位 0.1Hz（例如 500 代表 50.0Hz）
  */
uint16_t FreqCtrl_GetFreq(void)
{
    return g_freq_0p1hz;
}

/**
  * @brief   获取当前 DDS 相位增量值
  * @retval  当前相位增量，可直接用于 ISR 中的相位累加
  */
uint32_t FreqCtrl_GetPhaseInc(void)
{
    return g_phase_inc;
}
