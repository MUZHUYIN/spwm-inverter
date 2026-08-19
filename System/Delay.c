/**
  * @file    Delay.c
  * @brief   延时模块 - SysTick 延时函数、系统毫秒计时器 currentTick、TIM3 定时器初始化
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"

volatile uint32_t currentTick = 0;

/**
  * @brief  SysTick 初始化, 每 1ms 产生一次中断, 驱动 currentTick
  */
void Delay_Init(void)
{
    // SysTick: 72MHz / 72000 = 1kHz (1ms)
    SysTick_Config(72000);
}

/**
  * @brief  微秒级延时
  * @param  xus 延时时长，范围：0~233015
  * @retval 无
  * @warning 本函数会直接改写 SysTick 的 LOAD/VAL/CTRL 寄存器,
  *          与 Delay_Init() 配置的 1ms 中断时基冲突!
  *          调用后将破坏 currentTick 毫秒计时 (主循环时间片调度会紊乱).
  *          当前工程无运行期调用者, 若将来需要延时请优先使用
  *          My_Delay() (基于 currentTick, 不影响时基).
  */
void Delay_us(uint32_t xus)
{
	SysTick->LOAD = 72 * xus;				//设置定时器重装值
	SysTick->VAL = 0x00;					//清空当前计数值
	SysTick->CTRL = 0x00000005;				//设置时钟源为HCLK，启动定时器
	while(!(SysTick->CTRL & 0x00010000));	//等待计数到0
	SysTick->CTRL = 0x00000004;				//关闭定时器
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
	while(xms--)
	{
		Delay_us(1000);
	}
}

/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
}



/**
  * @brief   基于 currentTick 的非阻塞毫秒延时，等待期间 CPU 空转直到 currentTick 达到目标值
  * @param   ms  延时时长，单位毫秒
  * @retval  无
  * @note    与 Delay_ms 不同，此函数依赖 SysTick 中断驱动的 currentTick，精度为 1ms
  */
void My_Delay(uint32_t ms)
{
	uint32_t expireTime = currentTick + ms;

	while(currentTick < expireTime);
}

/**
  * @brief   初始化 TIM3 时基单元，预分频器 PSC=71、自动重装载值 ARR=999，产生 1kHz 定时基准
  * @param   无
  * @retval  无
  * @note    时钟源 72MHz / (71+1) / (999+1) = 1kHz，计数模式为向上计数，初始化后立即启动定时器
  */
void My_TIM3_TimeBaseInit(void)
{
	// 1.开启定时器 3 的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

	// 2.配置时基单元参数
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 71;						// PSC
	TIM_TimeBaseInitStruct.TIM_Period = 999;						// ARR
	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;	// 上计数
	TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;				// RCR
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStruct);

	TIM_Cmd(TIM3, ENABLE);
}

/**
  * @brief   初始化 TIM3 并使能其更新中断，配置 NVIC 优先级组为 Group2，抢占优先级 0，子优先级 0
  * @param   无
  * @retval  无
  * @note    内部先调用 My_TIM3_TimeBaseInit 完成时基配置，再使能 TIM_IT_Update 中断并配置 NVIC
  */
// 使能 定时器 3 的 Update 中断
void My_TIM3_IT_Init(void)
{
	My_TIM3_TimeBaseInit();

	/**
	 * void TIM_ITConfig(TIM_TypeDef *TIMx, uint16_t TIM_IT, FunctionalState NewState)
	 *
	 * @简介：使能/禁止定时器中断
	 * @参数：TIM_IT 中断的名字。TIM_IT_Update，TIM_IT_Trigger，TIM_IT_CC1，...
	 * @参数：NewState 使能/禁止 ENABLE，DISABLE
	 */
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);


	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	// 配置 NVIC 模块
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel = TIM3_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStruct);
}
