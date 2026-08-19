/**
  * @file    SPWM.c
  * @brief   SPWM 模块 - TIM1 中心对齐互补 PWM、256 点正弦查找表、DDS 直接数字频率合成
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"
#include "SPWM.h"
#include <math.h>

/** @brief 圆周率常量，用于正弦表计算 */
#define PI  3.14159265358979f

// 256 点正弦查找表, 值范围 0~65535, 中心值 32768
// sine_table[i] = 32768 + 32767 * sin(2*PI*i/256)
/** @brief 256 点正弦查找表，预计算的正弦波 PWM 占空比值 */
const uint16_t sine_table[SPWM_TABLE_SIZE] = {
    32768, 33572, 34375, 35178, 35979, 36779, 37575, 38369,
    39160, 39947, 40729, 41507, 42279, 43046, 43806, 44560,
    45307, 46046, 46777, 47500, 48214, 48918, 49613, 50298,
    50972, 51635, 52287, 52927, 53555, 54170, 54772, 55362,
    55937, 56499, 57046, 57579, 58097, 58599, 59086, 59557,
    60012, 60451, 60873, 61278, 61665, 62036, 62389, 62723,
    63040, 63339, 63619, 63881, 64124, 64348, 64553, 64738,
    64905, 65052, 65180, 65288, 65377, 65446, 65495, 65525,
    65535, 65525, 65495, 65446, 65377, 65288, 65180, 65052,
    64905, 64738, 64553, 64348, 64124, 63881, 63619, 63339,
    63040, 62723, 62389, 62036, 61665, 61278, 60873, 60451,
    60012, 59557, 59086, 58599, 58097, 57579, 57046, 56499,
    55937, 55362, 54772, 54170, 53555, 52927, 52287, 51635,
    50972, 50298, 49613, 48918, 48214, 47500, 46777, 46046,
    45307, 44560, 43806, 43046, 42279, 41507, 40729, 39947,
    39160, 38369, 37575, 36779, 35979, 35178, 34375, 33572,
    32768, 31963, 31160, 30357, 29556, 28756, 27960, 27166,
    26375, 25588, 24806, 24028, 23256, 22489, 21729, 20975,
    20228, 19489, 18758, 18035, 17321, 16617, 15922, 15237,
    14563, 13900, 13248, 12608, 11980, 11365, 10763, 10173,
     9598,  9036,  8489,  7956,  7438,  6936,  6449,  5978,
     5523,  5084,  4662,  4257,  3870,  3499,  3146,  2812,
     2495,  2196,  1916,  1654,  1411,  1187,   982,   797,
      630,   483,   355,   247,   158,    89,    40,    10,
        1,    10,    40,    89,   158,   247,   355,   483,
      630,   797,   982,  1187,  1411,  1654,  1916,  2196,
     2495,  2812,  3146,  3499,  3870,  4257,  4662,  5084,
     5523,  5978,  6449,  6936,  7438,  7956,  8489,  9036,
     9598, 10173, 10763, 11365, 11980, 12608, 13248, 13900,
    14563, 15237, 15922, 16617, 17321, 18035, 18758, 19489,
    20228, 20975, 21729, 22489, 23256, 24028, 24806, 25588,
    26375, 27166, 27960, 28756, 29556, 30357, 31160, 31963,
};

// DDS 相位累加器 (由 TIM1_UP_IRQHandler 访问)
/** @brief DDS 相位累加器，每个载波周期按 g_phase_inc 递增 */
volatile uint32_t g_phase_acc = 0;
/** @brief DDS 相位增量，由 FreqCtrl 模块根据目标频率计算写入 */
volatile uint32_t g_phase_inc = 0;
/** @brief 调制指数，范围 0.0f ~ 1.0f，决定输出电压幅度
 *  @note  默认 0（无输出），由 PID 控制模块在启动后接管并软启动爬升，
 *         避免上电瞬间满占空比输出 */
volatile float    g_mod_index = 0.0f;

/**
  * @brief   初始化 SPWM 模块：配置 TIM1 中心对齐互补 PWM、死区、更新中断及 GPIO
  * @note    包含 GPIO、时基、输出比较、BDTR、NVIC 全部初始化流程
  */
void SPWM_Init(void)
{
    // ========== 1. GPIO 初始化 ==========
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct;

    // PA8  - TIM1_CH1  (桥臂 A 高侧)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PA9  - TIM1_CH2  (桥臂 B 高侧)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PB13 - TIM1_CH1N (桥臂 A 低侧)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // PB14 - TIM1_CH2N (桥臂 B 低侧)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_14;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // ========== 2. TIM1 时基单元 ==========
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_TimeBaseInitStruct.TIM_Prescaler = 0;                              // 不分频, 72MHz
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned1; // 中心对齐模式1
    TIM_TimeBaseInitStruct.TIM_Period = SPWM_ARR_VALUE;                    // ARR = 1799
    // 重要: 中心对齐模式下, RCR=0 时更新事件在上溢和下溢各产生一次 (2×载波频率),
    // 会导致 DDS 中断率为 40kHz 而相位增量按 20kHz 计算, 输出频率翻倍.
    // RCR=1 使更新事件每个完整 PWM 周期(50us)仅产生一次, 与相位增量计算一致.
    TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 1;                      // RCR=1: 每 PWM 周期一次更新
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStruct);

    // ARR 预装载
    TIM_ARRPreloadConfig(TIM1, ENABLE);

    // ========== 3. 输出比较 - CH1 ==========
    TIM_OCInitTypeDef TIM_OCInitStruct;
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStruct.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OC1Init(TIM1, &TIM_OCInitStruct);

    // ========== 4. 输出比较 - CH2 ==========
    TIM_OC2Init(TIM1, &TIM_OCInitStruct);

    // CCR 预装载
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // ========== 5. 死区和刹车 (BDTR) ==========
    TIM_BDTRInitTypeDef TIM_BDTRInitStruct;
    TIM_BDTRInitStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRInitStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRInitStruct.TIM_LOCKLevel = TIM_LOCKLevel_OFF;
    TIM_BDTRInitStruct.TIM_DeadTime = SPWM_DEADTIME;           // ~1.0us
    TIM_BDTRInitStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRInitStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;
    TIM_BDTRInitStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
    TIM_BDTRConfig(TIM1, &TIM_BDTRInitStruct);

    // ========== 6. 使能 MOE ==========
    TIM_CtrlPWMOutputs(TIM1, ENABLE);

    // ========== 7. 更新中断 ==========
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);

    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIM1_UP_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;     // 最高优先级
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    // ========== 8. 使能定时器 ==========
    TIM_Cmd(TIM1, ENABLE);
}

/**
  * @brief   启动 SPWM 输出，清零相位累加器并使能 MOE 和定时器
  */
void SPWM_Start(void)
{
    g_phase_acc = 0;
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}

/**
  * @brief   停止 SPWM 输出，关闭 MOE 禁止所有 PWM 输出
  */
void SPWM_Stop(void)
{
    TIM_CtrlPWMOutputs(TIM1, DISABLE);
}

/**
  * @brief   设置调制指数（调制度）
  * @param   m  调制指数，范围 0.0f ~ 1.0f，超出范围将被限幅
  */
void SPWM_SetModIndex(float m)
{
    if(m < 0.0f) m = 0.0f;
    if(m > 1.0f) m = 1.0f;
    g_mod_index = m;
}

/**
  * @brief   获取当前调制指数
  * @retval  当前调制指数 (0.0f ~ 1.0f)
  */
float SPWM_GetModIndex(void)
{
    return g_mod_index;
}
