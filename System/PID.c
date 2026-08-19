/**
  * @file    PID.c
  * @brief   PID 控制模块 - 位置式 PID 算法实现，带积分抗饱和和输出限幅
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"
#include "PID.h"

/* ======== PID 控制器内部状态变量 ======== */

/** @brief 比例系数 Kp，决定对当前误差的响应强度 */
static float pid_Kp = PID_KP_DEFAULT;

/** @brief 积分系数 Ki，决定对历史累积误差的响应强度 */
static float pid_Ki = PID_KI_DEFAULT;

/** @brief 微分系数 Kd，决定对误差变化趋势的响应强度 */
static float pid_Kd = PID_KD_DEFAULT;

/** @brief 目标设定值 (V)，PID 努力使输出电压趋近此值 */
static float pid_setpoint = PID_SETPOINT_DEFAULT;

/** @brief 积分累加器，累计所有历史误差 (已限幅) */
static float pid_integral = 0.0f;

/** @brief 上一次的误差值，用于计算微分项 [e(k)-e(k-1)] */
static float pid_prev_error = 0.0f;

/* ======== PID 函数实现 ======== */

/**
  * @brief   初始化 PID 控制器
  * @retval  无
  * @note    设置默认的 Kp/Ki/Kd 参数和目标值 30V (与 ADC 分压比 11 的量程匹配)，
  *          并清零积分累加器和上一次误差
  */
void PID_Init(void)
{
    pid_Kp       = PID_KP_DEFAULT;       // 比例系数: 0.005
    pid_Ki       = PID_KI_DEFAULT;       // 积分系数: 0.001
    pid_Kd       = PID_KD_DEFAULT;       // 微分系数: 0.002
    pid_setpoint = PID_SETPOINT_DEFAULT; // 目标电压: 30V (量程内)
    pid_integral = 0.0f;                 // 积分累加器清零
    pid_prev_error = 0.0f;              // 上一次误差清零
}

/**
  * @brief   设置 PID 目标值
  * @param   setpoint  目标电压值 (V)
  * @note    修改设定值后自动复位积分和微分项，
  *          避免旧误差对新目标的干扰
  */
void PID_SetSetpoint(float setpoint)
{
    pid_setpoint = setpoint;
    pid_integral = 0.0f;                 // 换目标时清除累计积分
    pid_prev_error = 0.0f;              // 清除上一次误差
}

/**
  * @brief   获取当前 PID 目标值
  * @retval  当前目标电压值 (V)
  */
float PID_GetSetpoint(void)
{
    return pid_setpoint;
}

/**
  * @brief   执行一次 PID 位置式计算
  * @param   measured_value  当前 ADC 测量到的实际电压值 (V)
  * @retval  控制输出 (0.0~1.0)，可直接写入调制指数 g_mod_index
  *
  * @details PID 位置式算法流程:
  *          1. 计算当前误差: error = setpoint - measured_value
  *             - 误差 > 0: 实际电压低于目标，需要增大调制指数
  *             - 误差 < 0: 实际电压高于目标，需要减小调制指数
  *
  *          2. 比例项 (P): Kp × error
  *             - 对当前误差做出即时响应
  *             - Kp 越大, 响应越快, 但过大可能导致振荡
  *
  *          3. 积分项 (I): 累计 Ki × error
  *             - 积分累加: integral += Ki × error
  *             - 限幅后得到积分项, 消除稳态误差
  *             - 限幅范围 PID_INTEGRAL_MIN ~ PID_INTEGRAL_MAX
  *             - 作用: 让输出电压精确等于设定值 (消除静差)
  *
  *          4. 微分项 (D): Kd × [error - prev_error]
  *             - 计算误差变化率, 预测未来趋势
  *             - 作用: 抑制超调和振荡, 提高稳定性
  *
  *          5. 综合输出: output = P + I + D
  *             - 输出限幅在 PID_OUTPUT_MIN ~ PID_OUTPUT_MAX
  *             - 即 0.0 ~ 1.0, 对应调制指数的有效范围
  *
  *          6. 保存误差: 供下次调用时计算微分项
  *
  * @note    这是位置式 PID, 输出直接是控制量 (调制指数)
  *          与增量式 PID 不同, 位置式不需要手动积分
  */
float PID_Compute(float measured_value)
{
    /* ------ 1. 计算当前误差 ------ */
    float error = pid_setpoint - measured_value;

    /* ------ 2. 比例项 (P 项): 对当前误差成比例响应 ------ */
    float p_term = pid_Kp * error;

    /* ------ 3. 积分项 (I 项): 累计历史误差, 消除静差 ------ */
    pid_integral += pid_Ki * error;

    /* 积分限幅：防止积分项无限累积导致饱和 (抗积分饱和) */
    if(pid_integral > PID_INTEGRAL_MAX){
        pid_integral = PID_INTEGRAL_MAX;    // 积分达到正上限, 不再增加
    } else if(pid_integral < PID_INTEGRAL_MIN){
        pid_integral = PID_INTEGRAL_MIN;    // 积分达到负下限, 不再减少
    }
    float i_term = pid_integral;            // 限幅后的积分值作为 I 项

    /* ------ 4. 微分项 (D 项): 误差变化趋势, 抑制振荡 ------ */
    float d_term = pid_Kd * (error - pid_prev_error);

    /* ------ 5. 综合输出 = P + I + D ------ */
    float output = p_term + i_term + d_term;

    /* 输出限幅：确保输出在调制指数有效范围 0.0 ~ 1.0 */
    if(output > PID_OUTPUT_MAX){
        output = PID_OUTPUT_MAX;            // 最大调制指数 1.0
    } else if(output < PID_OUTPUT_MIN){
        output = PID_OUTPUT_MIN;            // 最小调制指数 0.0 (无输出)
    }

    /* ------ 6. 保存本次误差, 供下次计算微分项使用 ------ */
    pid_prev_error = error;

    return output;
}

/**
  * @brief   在线调整 PID 三个系数
  * @param   Kp  新的比例系数
  * @param   Ki  新的积分系数
  * @param   Kd  新的微分系数
  * @note    修改参数后复位积分和微分历史状态，
  *          避免用新参数计算旧数据导致输出突变
  */
void PID_SetTunings(float Kp, float Ki, float Kd)
{
    pid_Kp = Kp;
    pid_Ki = Ki;
    pid_Kd = Kd;
    PID_Reset();                            // 参数变更后复位状态
}

/**
  * @brief   复位 PID 积分项和上一次误差
  * @retval  无
  * @note    使控制器从零积分、零微分状态重新开始调节
  */
void PID_Reset(void)
{
    pid_integral   = 0.0f;                  // 积分清零
    pid_prev_error = 0.0f;                  // 上一次误差清零
}
