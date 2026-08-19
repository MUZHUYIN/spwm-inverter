/**
  * @file    Button.h
  * @brief   按键模块头文件 - 非阻塞状态机，支持短按和长按检测
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#ifndef __BUTTON_H
#define __BUTTON_H

#include "stm32f10x.h"

/**
  * @brief   频率增加按键的按钮 ID，对应 PB0 引脚
  */
#define BTN_FREQ_UP     0       // PB0 - 频率增加

/**
  * @brief   频率减少按键的按钮 ID，对应 PB1 引脚
  */
#define BTN_FREQ_DOWN   1       // PB1 - 频率减少

/**
  * @brief   系统按键总数
  */
#define BTN_COUNT       2

/**
  * @brief   按键去抖时间阈值 (单位: ms)，低于此时间的电平抖动将被过滤
  */
#define BTN_DEBOUNCE_MS     20      // 去抖时间

/**
  * @brief   长按判定时间阈值 (单位: ms)，持续按下超过此时长视为长按
  */
#define BTN_LONG_PRESS_MS   1000    // 长按阈值

/**
  * @brief   按键状态机枚举，定义按键在检测过程中的各个状态
  */
typedef enum {
    BTN_IDLE,                   /**< 空闲状态，等待按键按下 */
    BTN_DEBOUNCE_PRESS,         /**< 按下去抖状态，等待去抖时间确认按下有效 */
    BTN_PRESSED,                /**< 已确认按下状态，等待释放或达到长按阈值 */
    BTN_DEBOUNCE_RELEASE,       /**< 释放去抖状态 (短按)，等待去抖时间确认释放有效 */
    BTN_LONG_PRESS,             /**< 长按已触发状态，等待按键释放 */
    BTN_DEBOUNCE_RELEASE_LONG   /**< 释放去抖状态 (长按后)，等待去抖时间确认释放 */
} ButtonState_t;

/**
  * @brief   初始化按键 GPIO 及按键状态机数据结构
  * @retval  无
  * @note    配置 PB0、PB1 为上拉输入，初始化所有按键为空闲状态
  */
void    Button_Init(void);

/**
  * @brief   遍历所有按键并执行状态机更新，需在主循环中周期性调用
  * @retval  无
  * @note    非阻塞函数，依赖全局 tick 计数器 currentTick 计算时间间隔
  */
void    Button_Process(void);

/**
  * @brief   查询指定按键的短按事件标志 (读后自动清零)
  * @param   btn_id  按键 ID (BTN_FREQ_UP 或 BTN_FREQ_DOWN)
  * @retval  1 表示发生了短按事件，0 表示无短按事件
  * @note    具有读清特性，调用后标志自动复位
  */
uint8_t Button_GetShortPress(uint8_t btn_id);

/**
  * @brief   查询指定按键的长按事件标志 (读后自动清零)
  * @param   btn_id  按键 ID (BTN_FREQ_UP 或 BTN_FREQ_DOWN)
  * @retval  1 表示发生了长按事件，0 表示无长按事件
  * @note    具有读清特性，调用后标志自动复位
  */
uint8_t Button_GetLongPress(uint8_t btn_id);

#endif
