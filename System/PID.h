/**
  * @file    PID.h
  * @brief   PID 控制模块头文件 - 位置式 PID 算法，带积分抗饱和
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __PID_H
#define __PID_H

/** @brief PID 默认比例系数 */
#define PID_KP_DEFAULT      0.005f

/** @brief PID 默认积分系数 */
#define PID_KI_DEFAULT      0.001f

/** @brief PID 默认微分系数 */
#define PID_KD_DEFAULT      0.002f

/** @brief PID 默认目标电压 (V)
 *  @note  与 ADC 分压比 11.0 匹配: ADC 量程上限 = 3.3V × 11 = 36.3V,
 *         目标取 30V 留出调节余量. 若硬件分压比不同, 需同步修改
 *         ADC_Sample.h 的 ADC_DIVIDER_RATIO 与本站 */
#define PID_SETPOINT_DEFAULT 30.0f

/** @brief 积分项上限，防止积分饱和 */
#define PID_INTEGRAL_MAX     0.5f

/** @brief 积分项下限，防止积分饱和 */
#define PID_INTEGRAL_MIN    -0.5f

/** @brief PID 输出上限 (对应调制指数最大值) */
#define PID_OUTPUT_MAX       1.0f

/** @brief PID 输出下限 (对应调制指数最小值) */
#define PID_OUTPUT_MIN       0.0f

/** @brief PID 控制周期 (ms)，在主循环中按此周期调用 PID_Compute */
#define PID_PERIOD_MS        10

/**
  * @brief   初始化 PID 控制器，设置默认 Kp/Ki/Kd 参数和设定值
  * @retval  无
  * @note    同时复位积分项和微分项，PID 从零状态开始
  */
void  PID_Init(void);

/**
  * @brief   设置 PID 目标值（设定点）
  * @param   setpoint  目标电压值 (V)
  */
void  PID_SetSetpoint(float setpoint);

/**
  * @brief   获取当前 PID 目标值
  * @retval  当前目标电压值 (V)
  */
float PID_GetSetpoint(void);

/**
  * @brief   执行一次 PID 位置式计算，返回控制输出
  * @param   measured_value  当前 ADC 测量到的实际电压值 (V)
  * @retval  计算出的控制量 (0.0~1.0)，可直接作为调制指数使用
  *
  * @note    算法公式: output = Kp*e(k) + Ki*Σe(i) + Kd*[e(k)-e(k-1)]
  *          其中 e(k) = setpoint - measured_value
  *          输出自动限幅在 PID_OUTPUT_MIN ~ PID_OUTPUT_MAX
  *          积分项自动限幅在 PID_INTEGRAL_MIN ~ PID_INTEGRAL_MAX
  *          建议以 PID_PERIOD_MS 为周期在主循环中调用
  */
float PID_Compute(float measured_value);

/**
  * @brief   在线调整 PID 三个系数
  * @param   Kp  新的比例系数
  * @param   Ki  新的积分系数
  * @param   Kd  新的微分系数
  * @note    修改参数后自动复位历史状态，避免参数突变
  */
void  PID_SetTunings(float Kp, float Ki, float Kd);

/**
  * @brief   复位 PID 积分项和上一次误差，使控制器从零状态重新开始
  * @retval  无
  * @note    适用于启动、故障恢复或参数突变后重新开始调节
  */
void  PID_Reset(void);

#endif
