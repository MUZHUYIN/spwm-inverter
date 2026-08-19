/**
  * @file    Button.c
  * @brief   按键模块 - 基于状态机的非阻塞按键驱动，20ms 去抖，1000ms 长按阈值
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"
#include "Button.h"
#include "Delay.h"

/**
  * @brief   按键运行时数据结构，保存单个按键的状态机上下文
  */
typedef struct {
    GPIO_TypeDef *port;         /**< 按键所在的 GPIO 端口 (如 GPIOB) */
    uint16_t      pin;          /**< 按键所在的 GPIO 引脚号 (如 GPIO_Pin_0) */
    ButtonState_t state;        /**< 当前状态机所处的状态 */
    uint32_t      timestamp;    /**< 状态切换时记录的时间戳，用于计算时间间隔 */
    uint8_t       short_flag;   /**< 短按事件标志，置 1 表示检测到短按，读后清零 */
    uint8_t       long_flag;    /**< 长按事件标志，置 1 表示检测到长按，读后清零 */
} Button_t;

/**
  * @brief   按键实例数组，每个元素对应一个物理按键的状态数据
  */
static Button_t buttons[BTN_COUNT];

/**
  * @brief   初始化按键 GPIO (PB0/PB1 上拉输入) 并将所有按键状态机复位为空闲
  * @retval  无
  */
void Button_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // PB0 - 频率增加
    buttons[BTN_FREQ_UP].port = GPIOB;
    buttons[BTN_FREQ_UP].pin  = GPIO_Pin_0;
    buttons[BTN_FREQ_UP].state = BTN_IDLE;
    buttons[BTN_FREQ_UP].timestamp = 0;
    buttons[BTN_FREQ_UP].short_flag = 0;
    buttons[BTN_FREQ_UP].long_flag = 0;

    // PB1 - 频率减少
    buttons[BTN_FREQ_DOWN].port = GPIOB;
    buttons[BTN_FREQ_DOWN].pin  = GPIO_Pin_1;
    buttons[BTN_FREQ_DOWN].state = BTN_IDLE;
    buttons[BTN_FREQ_DOWN].timestamp = 0;
    buttons[BTN_FREQ_DOWN].short_flag = 0;
    buttons[BTN_FREQ_DOWN].long_flag = 0;
}

/**
  * @brief   读取指定按键引脚的当前电平，判断是否被按下
  * @param   btn  指向按键实例的指针
  * @retval  1 表示按键被按下 (低电平)，0 表示未按下 (高电平)
  * @note    硬件采用上拉输入，按下时引脚被拉低
  */
// 读取按键引脚状态, 返回 1 表示按下 (低电平)
static uint8_t Button_IsPressed(Button_t *btn)
{
    return (GPIO_ReadInputDataBit(btn->port, btn->pin) == Bit_RESET) ? 1 : 0;
}

/**
  * @brief   单个按键的状态机处理函数，实现去抖、短按和长按检测逻辑
  * @param   btn  指向按键实例的指针
  * @retval  无
  * @note    状态转移: IDLE -> DEBOUNCE_PRESS -> PRESSED -> DEBOUNCE_RELEASE -> IDLE (短按)
  *          或 IDLE -> DEBOUNCE_PRESS -> PRESSED -> LONG_PRESS -> DEBOUNCE_RELEASE_LONG -> IDLE (长按)
  */
// 单个按键状态机处理
static void Button_ProcessOne(Button_t *btn)
{
    uint32_t now = currentTick;

    switch(btn->state)
    {
        case BTN_IDLE:
            /* 空闲状态: 检测到引脚低电平 (按下) 时，记录时间戳并转入按下去抖状态 */
            if(Button_IsPressed(btn)){
                btn->timestamp = now;
                btn->state = BTN_DEBOUNCE_PRESS;
            }
            break;

        case BTN_DEBOUNCE_PRESS:
            /* 按下去抖状态: 等待去抖时间到达后再次确认按键仍处于按下状态；
               若确认按下则转入已确认按下状态，否则认为是抖动回到空闲 */
            if((now - btn->timestamp) >= BTN_DEBOUNCE_MS){
                if(Button_IsPressed(btn)){
                    btn->state = BTN_PRESSED;
                    btn->timestamp = now;
                } else {
                    btn->state = BTN_IDLE;
                }
            }
            break;

        case BTN_PRESSED:
            /* 已确认按下状态: 持续监测引脚电平；
               若按键释放则记录时间戳并转入释放去抖状态等待确认；
               若持续按下时间超过长按阈值则触发长按标志并转入长按状态 */
            if(!Button_IsPressed(btn)){
                btn->timestamp = now;
                btn->state = BTN_DEBOUNCE_RELEASE;
            } else if((now - btn->timestamp) >= BTN_LONG_PRESS_MS){
                btn->state = BTN_LONG_PRESS;
                btn->long_flag = 1;
            }
            break;

        case BTN_DEBOUNCE_RELEASE:
            /* 短按释放去抖状态: 等待去抖时间到达后确认按键确实已释放；
               若确认释放则置位短按标志并回到空闲，否则视为抖动重新回到按下状态 */
            if((now - btn->timestamp) >= BTN_DEBOUNCE_MS){
                if(!Button_IsPressed(btn)){
                    // 短按确认
                    btn->short_flag = 1;
                    btn->state = BTN_IDLE;
                } else {
                    btn->state = BTN_PRESSED;
                    btn->timestamp = now;
                }
            }
            break;

        case BTN_LONG_PRESS:
            /* 长按已触发状态: 长按标志已置位，等待用户松开按键；
               按键释放后记录时间戳并转入长按释放去抖状态 */
            if(!Button_IsPressed(btn)){
                btn->timestamp = now;
                btn->state = BTN_DEBOUNCE_RELEASE_LONG;
            }
            break;

        case BTN_DEBOUNCE_RELEASE_LONG:
            /* 长按释放去抖状态: 等待去抖时间到达后确认按键已完全释放，
               然后回到空闲状态，准备接受下一次按键操作 */
            if((now - btn->timestamp) >= BTN_DEBOUNCE_MS){
                btn->state = BTN_IDLE;
            }
            break;

        default:
            /* 异常保护: 未知状态时强制复位为空闲 */
            btn->state = BTN_IDLE;
            break;
    }
}

/**
  * @brief   处理所有按键的状态机更新，需在主循环中周期性调用
  * @retval  无
  */
void Button_Process(void)
{
    for(uint8_t i = 0; i < BTN_COUNT; i++){
        Button_ProcessOne(&buttons[i]);
    }
}

/**
  * @brief   查询并清除指定按键的短按事件标志
  * @param   btn_id  按键 ID (BTN_FREQ_UP 或 BTN_FREQ_DOWN)
  * @retval  1 表示有短按事件发生，0 表示无事件或 ID 非法
  * @note    读取后标志自动清零，同一事件不会被重复读取
  */
uint8_t Button_GetShortPress(uint8_t btn_id)
{
    if(btn_id >= BTN_COUNT) return 0;
    uint8_t flag = buttons[btn_id].short_flag;
    buttons[btn_id].short_flag = 0;
    return flag;
}

/**
  * @brief   查询并清除指定按键的长按事件标志
  * @param   btn_id  按键 ID (BTN_FREQ_UP 或 BTN_FREQ_DOWN)
  * @retval  1 表示有长按事件发生，0 表示无事件或 ID 非法
  * @note    读取后标志自动清零，同一事件不会被重复读取
  */
uint8_t Button_GetLongPress(uint8_t btn_id)
{
    if(btn_id >= BTN_COUNT) return 0;
    uint8_t flag = buttons[btn_id].long_flag;
    buttons[btn_id].long_flag = 0;
    return flag;
}
