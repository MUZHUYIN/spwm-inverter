/**
  * @file    ADC_Sample.c
  * @brief   ADC 采样模块 - PA0 模拟输入，12 位 ADC，16 点滑动平均，电压分压比换算
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */

#include "stm32f10x.h"
#include "ADC_Sample.h"

/**
  * @brief   滑动平均采样值环形缓冲区，长度为 ADC_AVG_SAMPLES
  */
static uint16_t adc_buf[ADC_AVG_SAMPLES];

/**
  * @brief   环形缓冲区当前写入位置索引，到达末尾后回绕到 0
  */
static uint8_t  adc_idx = 0;

/**
  * @brief   已采集的有效样本计数，用于在缓冲区未填满时仅对已有数据求平均
  */
static uint8_t  adc_cnt = 0;

/**
  * @brief   初始化 ADC1 通道 0，配置 PA0 为模拟输入，执行 ADC 校准并清零采样缓冲区
  * @retval  无
  * @note    ADC 时钟 = PCLK2/6 = 12 MHz，单通道单次转换，采样时间 13.5 周期
  */
void ADC_Sample_Init(void)
{
    // PA0 模拟输入
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // ADC 时钟: PCLK2/6 = 12MHz
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    // ADC 基本参数
    ADC_InitTypeDef ADC_InitStruct = {0};
    ADC_InitStruct.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStruct.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStruct.ADC_NbrOfChannel = 1;
    ADC_InitStruct.ADC_ScanConvMode = DISABLE;
    ADC_Init(ADC1, &ADC_InitStruct);

    // 通道 0, 采样时间 13.5 周期
    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_13Cycles5);

    ADC_ExternalTrigConvCmd(ADC1, ENABLE);

    // ADC 校准
    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));

    // 初始化缓冲区
    for(uint8_t i = 0; i < ADC_AVG_SAMPLES; i++){
        adc_buf[i] = 0;
    }
}

/**
  * @brief   触发一次软件 ADC 转换并阻塞等待结果
  * @retval  ADC 原始 12 位转换值 (0~4095)
  * @note    先清除 EOC 标志再启动转换，轮询等待 EOC 置位后读取数据寄存器
  */
uint16_t ADC_Sample_GetRaw(void)
{
    ADC_ClearFlag(ADC1, ADC_FLAG_EOC);
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
    return ADC_GetConversionValue(ADC1);
}

/**
  * @brief   获取经滑动平均和分压比换算后的实际电压
  * @retval  实际电压值 (单位: V)
  * @note    采样值写入 16 点环形缓冲区后求平均，
  *          再按 3.3V / 4095 转换为引脚电压，最后乘以分压比得到实际电压
  */
float ADC_Sample_GetVoltage(void)
{
    uint16_t raw = ADC_Sample_GetRaw();

    // 滑动平均
    adc_buf[adc_idx] = raw;
    adc_idx = (adc_idx + 1) % ADC_AVG_SAMPLES;
    if(adc_cnt < ADC_AVG_SAMPLES) adc_cnt++;

    uint32_t sum = 0;
    for(uint8_t i = 0; i < adc_cnt; i++){
        sum += adc_buf[i];
    }
    uint16_t avg = sum / adc_cnt;

    // 转换为实际电压
    float pin_voltage = avg * (3.3f / 4095.0f);
    return pin_voltage * ADC_DIVIDER_RATIO;
}
