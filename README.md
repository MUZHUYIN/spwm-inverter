# SPWM 数字逆变电源

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

基于 STM32F103C8T6 的数字逆变电源系统，采用全桥拓扑，通过 SPWM（正弦脉宽调变）算法实现 DC-AC 变换，支持按键实时调频、PID 闭环稳压、OLED 显示和串口数据上报。

---

## 技术参数

| 参数 | 值 |
|------|-----|
| 主控芯片 | STM32F103C8T6 (Cortex-M3, 72MHz) |
| PWM 载波频率 | 20 kHz |
| PWM 计数模式 | 中心对齐模式 1 |
| 重复计数器 RCR | 1 (每 PWM 周期一次更新事件，防止输出频率翻倍) |
| 死区时间 | ~1.0 us |
| SPWM 正弦表 | 256 点/周期 |
| 频率合成方式 | DDS (直接数字频率合成)，32 位相位累加器 |
| 默认输出频率 | 50.0 Hz |
| 频率调节范围 | 40.0 ~ 70.0 Hz |
| 频率分辨率 | 0.000005 Hz (DDS 固有精度) |
| 调制指数 | 0.0 ~ 1.0 (PID 闭环控制，上电从 0 软启动) |
| PID 稳压 | 位置式 PID，目标 30.0 V (分压比 11 量程内留余量)，10ms 周期 |
| ADC 分辨率 | 12 位 |
| ADC 采样通道 | CH0 (PA0)，16 点滑动平均 |
| 串口通信 | USART2, 115200 8N1 |
| 显示屏 | SSD1306 OLED, 128x64, I2C 400kHz |
| 开发环境 | Keil5 MDK, STM32 StdPeriphLib V3.5.0 |

---

## 硬件设计

### 引脚分配

```
┌─────────────────────────────────────────────────────┐
│                   STM32F103C8T6                      │
├──────────┬──────────┬───────────────────────────────┤
│   引脚   │   功能   │           说明                │
├──────────┼──────────┼───────────────────────────────┤
│   PA0    │ ADC1_CH0 │ 输出电压采样 (经分压电阻)     │
│   PA2    │ USART2_TX│ 串口发送 (连接 PC)            │
│   PA3    │ USART2_RX│ 串口接收                      │
│   PA8    │ TIM1_CH1 │ H 桥 A 臂高侧 PWM            │
│   PA9    │ TIM1_CH2 │ H 桥 B 臂高侧 PWM            │
│   PB0    │ GPIO_IN  │ 频率增加按键 (上拉输入)       │
│   PB1    │ GPIO_IN  │ 频率减少按键 (上拉输入)       │
│   PB8    │ I2C1_SCL │ OLED 时钟线 (需硬件重映射)    │
│   PB9    │ I2C1_SDA │ OLED 数据线 (需硬件重映射)    │
│   PB13   │ TIM1_CH1N│ H 桥 A 臂低侧 PWM (互补)     │
│   PB14   │ TIM1_CH2N│ H 桥 B 臂低侧 PWM (互补)     │
│   PC13   │ GPIO_OUT │ 板载 LED 状态指示灯 (低电平亮)│
└──────────┴──────────┴───────────────────────────────┘
```

### 全桥拓扑原理

```
        VDC+
         │
    ┌────┴────┐
    │  Q1(CH1)│  Q3(CH2)
    │  PA8    │  PA9
    ├────┐  ┌─┤
    │    │  │ │
    │   负载  │
    │    │  │ │
    ├────┘  └─┤
    │  Q2(CH1N)│ Q4(CH2N)
    │  PB13   │  PB14
    └────┬────┘
         │
        GND

- 正半周: Q1 + Q4 导通, 负载电压 = +VDC
- 负半周: Q2 + Q3 导通, 负载电压 = -VDC
- 死区: 所有 MOSFET 关闭, 防止直通
```

---

## 软件架构

### 目录结构

```
逆变电源/
├── Inverter.uvprojx          ← Keil5 工程文件 (双击打开)
├── keilkill.bat              ← 清理编译产物脚本
├── README.md                 ← 本文档
│
├── Start/                    ← CMSIS 核心 + 启动文件 (ST 官方)
│   ├── core_cm3.c/h          ← Cortex-M3 内核寄存器定义
│   ├── stm32f10x.h           ← STM32F10x 寄存器总头文件
│   ├── system_stm32f10x.c/h  ← 系统时钟配置 (SystemInit)
│   └── startup_stm32f10x_md.s← 中等容量启动文件 (STM32F103C8)
│
├── Library/                  ← STM32 标准外设库 V3.5.0 (ST 官方)
│   ├── misc.c/h              ← NVIC、SysTick 配置
│   ├── stm32f10x_gpio.c/h   ← GPIO 驱动
│   ├── stm32f10x_rcc.c/h    ← 时钟配置
│   ├── stm32f10x_tim.c/h    ← 定时器驱动 (含高级定时器 TIM1)
│   ├── stm32f10x_adc.c/h    ← ADC 驱动
│   ├── stm32f10x_i2c.c/h    ← 硬件 I2C 驱动
│   ├── stm32f10x_usart.c/h  ← USART 驱动
│   ├── stm32f10x_dma.c/h    ← DMA 驱动
│   ├── stm32f10x_exti.c/h   ← 外部中断
│   ├── stm32f10x_flash.c/h  ← Flash 操作
│   └── stm32f10x_pwr.c/h    ← 电源管理
│
├── System/                   ← 应用层驱动模块 (本项目编写)
│   ├── SPWM.c/h              ← ★ SPWM 核心算法模块
│   ├── FreqCtrl.c/h          ← ★ 频率控制模块
│   ├── PID.c/h               ← ★ PID 闭环稳压模块 (输出调制指数)
│   ├── ADC_Sample.c/h        ← ADC 电压采样模块
│   ├── Button.c/h            ← 按键状态机模块
│   ├── OLED.c/h              ← OLED 显示驱动模块
│   ├── OLED_Font.h           ← ASCII 字体数据 (6x8 + 8x16)
│   ├── I2C.c/h               ← 硬件 I2C1 驱动 (复用)
│   ├── Usart.c/h             ← USART2 串口通信模块
│   └── Delay.c/h             ← 延时 + 系统毫秒计时器
│
└── User/                     ← 用户主程序
    ├── main.c/h              ← 主函数 + 主循环任务调度
    ├── stm32f10x_it.c/h      ← 中断处理函数
    └── stm32f10x_conf.h      ← 外设库配置 (包含所有外设头文件)
```

### 模块依赖关系

```
main.c
  ├── SPWM.c      ──→ TIM1 硬件 (中心对齐 PWM + 死区 + RCR=1)
  ├── FreqCtrl.c  ──→ SPWM.c (写入 g_phase_inc)
  ├── PID.c       ──→ SPWM.c (写入 g_mod_index) + ADC_Sample.c (读电压)
  ├── ADC_Sample.c──→ ADC1 硬件 (PA0 电压采样)
  ├── Button.c    ──→ GPIO (PB0/PB1) + Delay.c (currentTick)
  ├── OLED.c      ──→ I2C.c ──→ I2C1 硬件 (PB8/PB9)
  ├── Usart.c     ──→ USART2 硬件 (PA2/PA3)
  └── Delay.c     ──→ SysTick (1ms 中断)

stm32f10x_it.c
  └── TIM1_UP_IRQHandler ──→ SPWM.c (DDS 相位累加 + CCR 更新, 20kHz)
```

### 中断架构

| 中断源 | 优先级 | 周期 | 功能 |
|--------|--------|------|------|
| TIM1_UP (更新中断) | 0 (最高) | 50us (20kHz) | DDS 相位累加，查正弦表，更新 CCR1/CCR2 |
| SysTick | 15 (最低) | 1ms | currentTick 自增，驱动主循环时间片调度 |

> **RCR 说明**：TIM1 配置 `TIM_RepetitionCounter = 1`，使中心对齐模式下更新事件
> 每个完整 PWM 周期（50us）仅产生一次。若 RCR=0，更新事件在上溢和下溢各产生
> 一次（40kHz），DDS 相位增量按 20kHz 计算会导致**输出频率翻倍**。

---

## 模块详解

### SPWM.c / SPWM.h — SPWM 核心算法

**功能**：配置 TIM1 高级定时器生成中心对齐互补 PWM，管理 256 点正弦查找表和 DDS 相位累加器。

**关键数据**：
- `sine_table[256]` — 预计算的正弦表，值范围 0~65535，中心值 32768
- `g_phase_acc` — 32 位 DDS 相位累加器，每个载波周期按 g_phase_inc 递增
- `g_phase_inc` — 相位增量，决定输出频率：`freq_out = g_phase_inc * 20000 / 2^32`
- `g_mod_index` — 调制指数 (0.0~1.0)，控制输出电压幅度

**TIM1 配置**：
- 计数模式：中心对齐模式 1 (先上计数再下计数)
- ARR = 1799 → 载波频率 = 72MHz / (2 × 1800) = 20kHz
- **RCR = 1** → 更新事件每 PWM 周期一次 (RCR=0 时上下溢各一次, 输出频率翻倍)
- CH1 (PA8) + CH1N (PB13)：桥臂 A 互补输出
- CH2 (PA9) + CH2N (PB14)：桥臂 B 互补输出
- 死区 DTG = 72 → ~1.0us (72 × 13.89ns)

**API**：
```c
void  SPWM_Init(void);          // 初始化 TIM1 + GPIO + 中断
void  SPWM_Start(void);         // 启动 SPWM 输出
void  SPWM_Stop(void);          // 停止 SPWM 输出
void  SPWM_SetModIndex(float m); // 设置调制指数
float SPWM_GetModIndex(void);   // 获取调制指数
```

---

### FreqCtrl.c / FreqCtrl.h — 频率控制

**功能**：管理输出频率，将目标频率转换为 DDS 相位增量，提供按键调频接口。

**频率单位**：内部使用 0.1Hz 为单位 (例如 500 = 50.0Hz)，避免浮点运算。

**DDS 相位增量计算**：
```
phase_inc = freq_0p1hz × 21474.83648
          = (freq_Hz) × 2^32 / 20000
```

**频率范围**：40.0Hz ~ 70.0Hz，步进 1.0Hz (短按) / 10.0Hz (长按)。

**API**：
```c
void     FreqCtrl_Init(void);              // 初始化，默认 50.0Hz
void     FreqCtrl_SetFreq(uint16_t freq);  // 设置频率 (0.1Hz 单位)
void     FreqCtrl_Increase(void);          // +1.0 Hz
void     FreqCtrl_Decrease(void);          // -1.0 Hz
void     FreqCtrl_IncreaseLarge(void);     // +10.0 Hz
void     FreqCtrl_DecreaseLarge(void);     // -10.0 Hz
uint16_t FreqCtrl_GetFreq(void);           // 获取当前频率
uint32_t FreqCtrl_GetPhaseInc(void);       // 获取 DDS 相位增量
```

---

### PID.c / PID.h — 闭环稳压

**功能**：位置式 PID 控制器，以输出电压为被控量、调制指数为控制量，实现闭环稳压。PID 输出直接写入 SPWM 调制指数，自动补偿负载变化引起的电压跌落。

**关键参数**：
- 目标电压 30.0V —— 与 ADC 分压比 11.0 匹配（量程上限 36.3V），留出调节余量
- Kp=0.005 / Ki=0.001 / Kd=0.002，控制周期 10ms（主循环调用）
- 积分限幅 ±0.5（抗积分饱和），输出限幅 0.0~1.0（调制指数范围）
- 改变设定值或参数时自动复位积分/微分历史，防止输出突变

**软启动**：`g_mod_index` 默认 0（无输出），主循环进入前先采样一次真实电压，
PID 从真实电压起算、从零调制指数爬升，避免上电瞬间满占空比冲击。

**API**：
```c
void  PID_Init(void);                                  // 初始化 (默认参数)
void  PID_SetSetpoint(float setpoint);                 // 设置目标电压 (V)
float PID_GetSetpoint(void);                           // 获取目标电压
float PID_Compute(float measured_value);               // 执行一次 PID 计算, 返回调制指数
void  PID_SetTunings(float Kp, float Ki, float Kd);    // 在线调参
void  PID_Reset(void);                                 // 复位积分与微分历史
```

---

### ADC_Sample.c / ADC_Sample.h — 电压采样

**功能**：通过 ADC1 通道 0 (PA0) 采集输出电压，带 16 点滑动平均滤波。

**工作流程**：
1. 软件触发 ADC 单次转换，阻塞等待 EOC
2. 原始值写入 16 点环形缓冲区
3. 对缓冲区求平均，消除噪声
4. 按 3.3V/4095 转换为引脚电压，再乘以分压比 (11.0) 得到实际电压

> **量程注意**：分压比 11.0 时最大可测电压 = 3.3V × 11 = **36.3V**，
> PID 目标电压须在此范围内（当前 30V）。若硬件分压比不同，需同步修改
> `ADC_DIVIDER_RATIO` 与 `PID_SETPOINT_DEFAULT`。

**API**：
```c
void    ADC_Sample_Init(void);       // 初始化 ADC1 + 校准
uint16_t ADC_Sample_GetRaw(void);    // 获取原始 12 位 ADC 值
float   ADC_Sample_GetVoltage(void); // 获取实际电压 (V)
```

---

### Button.c / Button.h — 按键状态机

**功能**：非阻塞式按键驱动，支持短按和长按检测，20ms 去抖。

**状态机流程**：
```
空闲 → [按下检测] → 按下去抖(20ms) → 已确认按下 → [释放/超时]
                                                    ├─ 释放 → 释放去抖(20ms) → 短按事件 → 空闲
                                                    └─ 超过1000ms → 长按事件 → 等待释放 → 空闲
```

**按键分配**：
- PB0 — 频率增加 (短按 +1Hz，长按 +10Hz)
- PB1 — 频率减少 (短按 -1Hz，长按 -10Hz)

**API**：
```c
void    Button_Init(void);                      // 初始化 GPIO
void    Button_Process(void);                   // 状态机更新 (主循环调用)
uint8_t Button_GetShortPress(uint8_t btn_id);   // 查询短按标志 (读后清零)
uint8_t Button_GetLongPress(uint8_t btn_id);    // 查询长按标志 (读后清零)
```

---

### OLED.c / OLED.h — OLED 显示驱动

**功能**：SSD1306 128x64 OLED 屏驱动，采用 1024 字节帧缓冲模式。

**工作方式**：
1. 所有绘图操作写入本地帧缓冲区 (1024 字节)
2. `OLED_Update()` 将缓冲区一次性刷新到屏幕 (减少 I2C 事务)

**显示界面**：
```
┌────────────────────────┐
│    SPWM Inverter       │  ← 标题
│                        │
│ Freq:  50.0 Hz         │  ← 输出频率
│                        │
│ Volt:   30.0 V         │  ← 输出电压 (PID 目标)
│                        │
│ M:0.80  PID:OK         │  ← 调制指数 + PID 状态
└────────────────────────┘
```

> **注意**：8x16 字体占用上下两页，所有显示起始页必须 ≤ 6
> （`OLED_ShowChar` 内置越界保护，y=7 时绘制会被丢弃）。

**API**：
```c
void OLED_Init(void);                                            // 初始化 SSD1306
void OLED_Clear(void);                                           // 清屏
void OLED_SetCursor(uint8_t x, uint8_t y);                       // 设置光标
void OLED_ShowChar(uint8_t x, uint8_t y, char ch);               // 显示字符
void OLED_ShowString(uint8_t x, uint8_t y, char *str);           // 显示字符串
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len); // 显示整数
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t int_len, uint8_t dec_len); // 显示浮点数
void OLED_Update(void);                                          // 刷新到屏幕
```

---

### Usart.c / Usart.h — 串口通信

**功能**：USART2 串口驱动 (PA2-TX, PA3-RX)，支持 printf 重定向和运行状态上报。

**串口协议**：ASCII 文本，每 500ms 发送一帧：
```
F:50.0,V:220.5,M:0.80,S:RUN\r\n
```

| 字段 | 含义 | 示例 |
|------|------|------|
| F:xx.x | 输出频率 (Hz) | F:50.0 |
| V:xxx.x | 输出电压 (V) | V:220.5 |
| M:x.xx | 调制指数 | M:0.80 |
| S:xxx | 运行状态 | S:RUN / S:STOP / S:FAULT |

**API**：
```c
void Usart_Init(void);                                      // 初始化 USART2
void Usart_SendByte(uint8_t Byte);                          // 发送单字节
void Usart_SendString(char *str);                           // 发送字符串
void Usart_Printf(char *format, ...);                       // 格式化打印
void Usart_SendStatus(uint16_t freq, float volt, float mod, char *status); // 发送状态帧
```

---

### I2C.c / I2C.h — 硬件 I2C 驱动

**功能**：I2C1 主机驱动 (PB8-SCL, PB9-SDA)，400kHz 快速模式，供 OLED 使用。

**API**：
```c
void My_I2C1_Init(void);                                               // 初始化 I2C1
int  My_I2C_SendBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pData, uint16_t Size);  // 发送
int  My_I2C_ReceiveBytes(I2C_TypeDef *I2Cx, uint8_t Addr, uint8_t *pData, uint16_t Size); // 接收
```

---

### Delay.c / Delay.h — 延时与系统计时

**功能**：SysTick 微秒/毫秒/秒级延时函数 + 系统毫秒级时基 `currentTick`。

**`currentTick`**：由 SysTick_Handler 每 1ms 自增，是主循环时间片调度的基础。

**API**：
```c
void Delay_Init(void);           // 配置 SysTick 1ms 中断
void Delay_us(uint32_t us);      // 微秒延时 (阻塞)
void Delay_ms(uint32_t ms);      // 毫秒延时 (阻塞)
void Delay_s(uint32_t s);        // 秒延时 (阻塞)
extern volatile uint32_t currentTick;  // 系统毫秒计时器
```

---

### stm32f10x_it.c — 中断处理

**关键中断**：
- `TIM1_UP_IRQHandler` — SPWM 核心：DDS 相位累加 → 查正弦表 → 计算占空比 → 更新 CCR1/CCR2
- `SysTick_Handler` — 驱动 currentTick 毫秒计时器
- 其他异常处理 (HardFault 等) — 死循环便于调试器捕获

---

## SPWM 算法原理

### DDS (直接数字频率合成)

```
每个 TIM1 更新中断 (20kHz):
  1. g_phase_acc += g_phase_inc      ← 相位累加
  2. index = g_phase_acc >> 24       ← 取高 8 位作为正弦表索引 (0~255)
  3. sine_val = sine_table[index]    ← 查表获取正弦值 (0~65535)
  4. ccr = sine_val × mod_index × ARR / 65536  ← 计算占空比
  5. CCR1 = ccr                      ← CH1 输出正半周
     CCR2 = ARR - ccr                ← CH2 输出反相 (负半周)
```

### 中心对齐 PWM

```
计数器: 0 → ARR → 0 → ARR → 0 ...
                ↓
        自然产生中心对齐 PWM 波形
        谐波含量比边沿对齐更低
```

### 死区保护

```
CH1:  ──────┐         ┌──────
            │         │
            └─────────┘

CH1N: ──┐         ┌──────────
        │  死区   │
        └─────────┘

死区期间所有输出关闭，防止同一桥臂上下管直通
```

---

## 主循环设计

系统采用 **合作式时间片调度**，基于 `currentTick` 毫秒计时器：

```
while(1) {
    ┌─────────────────────────────────────────┐
    │ 1. 按键扫描 (每次循环，确保实时响应)      │
    │    → Button_Process() + 事件分发          │
    ├─────────────────────────────────────────┤
    │ 2. 时间片任务 (else-if 链，每周期最多一个)│
    │    ├─ PID 计算  (每 10ms, 输出调制指数)   │
    │    ├─ ADC 采样  (每 50ms)                 │
    │    ├─ OLED 刷新 (每 300ms)                │
    │    ├─ USART 发送 (每 500ms)               │
    │    └─ LED 心跳  (每 500ms)                │
    └─────────────────────────────────────────┘
}
```

**效率说明**：
- if 判断仅需 ~42ns (3 个时钟周期 @72MHz)
- 真正耗时的是 I/O 操作 (OLED ~20ms, USART ~1ms)
- else-if 链确保同一毫秒内最多执行一个阻塞任务

---

## 使用方法

### 1. 编译
- 用 Keil5 打开 `Inverter.uvprojx`
- 按 F7 编译，确认 0 Error 0 Warning

### 2. 烧录
- 连接 ST-Link 或 J-Link 调试器
- 按 F8 下载到 STM32F103C8T6

### 3. 测试
- **PWM 波形**：示波器检查 PA8/PB13 (桥臂 A) 和 PA9/PB14 (桥臂 B)
  - 应看到互补 PWM，频率 20kHz，死区约 1us
  - 两桥臂之间相位差 180 度
- **输出正弦波**：LC 滤波后示波器量输出端，**频率必须与 OLED 显示一致**
  - 显示 50.0Hz 时输出必须是 50Hz（若为 100Hz 说明更新事件频率配置有误）
- **调频**：按 PB0/PB1，OLED 显示频率变化
- **串口**：PC 端打开串口助手 (115200 8N1)，查看状态数据
- **LED**：PC13 每 500ms 翻转一次，指示系统正常运行

### 4. 串口数据可视化
PC 端可用 Python + pyserial 接收数据并实时绘图：
```python
import serial
ser = serial.Serial('COM3', 115200)
while True:
    line = ser.readline().decode().strip()
    print(line)  # F:50.0,V:220.5,M:0.80,S:RUN
```

---

## 开发环境

- **IDE**：Keil MDK V5 (ARM Compiler V5.06)
- **芯片包**：Keil.STM32F1xx_DFP.2.2.0
- **固件库**：STM32F10x Standard Peripheral Library V3.5.0
- **调试器**：ST-Link V2 或 J-Link

---

## License

本项目采用 [MIT License](LICENSE) 开源许可，Copyright © 2026 MUZHUYIN。

