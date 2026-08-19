#include "main.h"

/**
  * @brief   初始化 PC13 引脚为推挽输出模式，用于驱动板载 LED 状态指示灯
  * @param   无
  * @retval  无
  * @note    LED 低电平点亮，初始化后默认熄灭（置高电平）
  */
// PC13 LED
static void LED_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOC, &GPIO_InitStruct);
    GPIO_SetBits(GPIOC, GPIO_Pin_13);   // 默认熄灭 (低电平点亮)
}

/**
  * @brief   翻转 PC13 LED 输出状态，用于产生心跳指示效果
  * @param   无
  * @retval  无
  * @note    读取当前输出电平后取反：高变低、低变高
  */
static void LED_Toggle(void)
{
    if(GPIO_ReadOutputDataBit(GPIOC, GPIO_Pin_13)){
        GPIO_ResetBits(GPIOC, GPIO_Pin_13);
    } else {
        GPIO_SetBits(GPIOC, GPIO_Pin_13);
    }
}

/**
  * @brief   在 OLED 屏幕上显示 SPWM 逆变器运行界面，包含频率、电压和运行状态
  * @param   freq_0p1hz  当前输出频率，单位 0.1Hz（例如 500 表示 50.0Hz）
  * @param   voltage     当前输出电压有效值，单位 V
  * @retval  无
  * @note    每次调用会先清屏再重绘，显示内容包括标题、频率、电压和 "RUN" 状态
  */
// OLED 显示界面
static void Display_ShowInterface(uint16_t freq_0p1hz, float voltage)
{
    OLED_Clear();

    // 标题
    OLED_ShowString(16, 0, "SPWM Inverter");

    // 频率
    OLED_ShowString(0, 2, "Freq:");
    OLED_ShowFloat(40, 2, freq_0p1hz / 10.0f, 2, 1);
    OLED_ShowString(88, 2, "Hz");

    // 电压
    OLED_ShowString(0, 4, "Volt:");
    OLED_ShowFloat(40, 4, voltage, 3, 1);
    OLED_ShowString(96, 4, "V");

    // 调制指数 + PID 状态 (8x16 字体占两页, y 最大为 6, 不能使用第 7 页)
    OLED_ShowString(0, 6, "M:");
    OLED_ShowFloat(16, 6, SPWM_GetModIndex(), 1, 2);
    OLED_ShowString(64, 6, "PID:OK");

    OLED_Update();
}

/**
  * @brief   SPWM 逆变电源系统主函数，完成所有模块初始化后进入主循环任务调度
  *
  * @details 系统架构概述：
  *          - 时钟：STM32F103 系统时钟 72MHz，由 SystemInit 在启动时配置
  *          - SPWM 核心：TIM1 工作在中心对齐 PWM 模式，带互补输出和死区控制，
  *            通过 DDS（直接数字频率合成）算法在 TIM1 更新中断中实时更新占空比
  *          - 定时基准：SysTick 每 1ms 中断驱动 currentTick 全局计时器
  *          - 人机交互：按键调节输出频率，OLED 显示运行参数，USART 上报状态数据
  *
  * @details 主循环任务调度策略（基于 currentTick 的时间片轮询）：
  *          - 按键扫描：每次循环均执行，实时响应用户操作
  *          - ADC 采样：每 50ms 执行一次，获取输出电压有效值
  *          - OLED 刷新：每 300ms 执行一次，更新显示界面
  *          - USART 发送：每 500ms 执行一次，上报频率/电压/调制度/状态
  *          - LED 心跳：每 500ms 翻转一次，指示系统正常运行
  *
  * @param   无
  * @retval  无（main 函数永不返回）
  */
int main(void)
{
    // 系统时钟 72MHz (由 SystemInit 配置)

    // 模块初始化
    Delay_Init();               // SysTick + currentTick
    My_I2C1_Init();             // I2C1 (PB8/PB9 重映射)
    SPWM_Init();                // TIM1 中心对齐 PWM + 死区
    FreqCtrl_Init();            // 默认 50.0Hz
    ADC_Sample_Init();          // ADC1 PA0
    Button_Init();              // PB0/PB1 按键
    OLED_Init();                // SSD1306 显示
    Usart_Init();               // USART2 PA2/PA3
    LED_Init();                 // PC13 状态灯
    PID_Init();                 // PID 闭环稳压控制

    // 启动 SPWM 输出 (初始调制指数由 PID 控制接管)
    SPWM_Start();

    /* ======== 主循环工作变量 ======== */
    /* 上电先采一次真实电压再进入主循环: 否则首个 PID 计算 (t=10ms) 会拿到 0V,
       误差被限幅到最大, 调制指数直接跳到 1.0 (满输出), 产生上电冲击.
       现在 PID 从真实电压起算, 配合 SPWM 默认调制指数 0, 实现软启动爬升 */
    float    g_voltage = ADC_Sample_GetVoltage();  /**< 输出电压缓存 (V)，供 PID、OLED、USART 使用 */
    uint32_t last_pid_tick = 0;         /**< 上次 PID 计算的时间戳 (ms)，用于 10ms PID 控制周期判断 */
    uint32_t last_adc_tick = 0;         /**< 上次 ADC 采样的时间戳 (ms)，用于 50ms 采样周期判断 */
    uint32_t last_display_tick = 0;     /**< 上次 OLED 刷新的时间戳 (ms)，用于 300ms 显示周期判断 */
    uint32_t last_usart_tick = 0;       /**< 上次 USART 发送的时间戳 (ms)，用于 500ms 上报周期判断 */
    uint32_t last_led_tick = 0;         /**< 上次 LED 翻转的时间戳 (ms)，用于 500ms 心跳周期判断 */

    while(1)
    {
        uint32_t now = currentTick;     /**< 读取当前系统时间快照，避免多次读取 volatile 变量 */

        /* ======== 1. 按键处理 (每次循环均执行，确保实时响应) ======== */
        Button_Process();
        if(Button_GetShortPress(BTN_FREQ_UP)){
            FreqCtrl_Increase();        // 短按: 频率 +1.0 Hz
        }
        if(Button_GetShortPress(BTN_FREQ_DOWN)){
            FreqCtrl_Decrease();        // 短按: 频率 -1.0 Hz
        }
        if(Button_GetLongPress(BTN_FREQ_UP)){
            FreqCtrl_IncreaseLarge();   // 长按: 频率 +10.0 Hz
        }
        if(Button_GetLongPress(BTN_FREQ_DOWN)){
            FreqCtrl_DecreaseLarge();   // 长按: 频率 -10.0 Hz
        }

        /* ======== 2. 时间片任务调度 (else-if 链：同一毫秒内最多执行一个任务) ======== */
        if(now - last_pid_tick >= PID_PERIOD_MS){
            /* --- PID 控制任务 (每 10ms)：根据电压误差计算调制指数 --- */
            last_pid_tick = now;
            float pid_out = PID_Compute(g_voltage);  // 执行 PID 位置式运算
            SPWM_SetModIndex(pid_out);              // 将 PID 输出写入调制指数
        }
        else if(now - last_adc_tick >= 50){
            /* --- ADC 采样任务 (每 50ms)：读取输出电压，更新缓存 --- */
            last_adc_tick = now;
            g_voltage = ADC_Sample_GetVoltage();
        }
        else if(now - last_display_tick >= 300){
            /* --- OLED 显示任务 (每 300ms)：刷新频率、电压、状态界面 --- */
            last_display_tick = now;
            Display_ShowInterface(FreqCtrl_GetFreq(), g_voltage);
        }
        else if(now - last_usart_tick >= 500){
            /* --- USART 上报任务 (每 500ms)：发送运行状态数据帧到 PC --- */
            last_usart_tick = now;
            Usart_SendStatus(FreqCtrl_GetFreq(), g_voltage,
                           SPWM_GetModIndex(), "RUN");
        }
        else if(now - last_led_tick >= 500){
            /* --- LED 心跳任务 (每 500ms)：翻转 PC13 指示系统正常运行 --- */
            last_led_tick = now;
            LED_Toggle();
        }
    }
}
