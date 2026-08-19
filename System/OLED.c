/**
  * @file    OLED.c
  * @brief   OLED 显示模块 - SSD1306 驱动，1024 字节帧缓冲，I2C 通信，8x16 字体
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#include "stm32f10x.h"
#include "OLED.h"
#include "OLED_Font.h"
#include "I2C.h"
#include <string.h>

/** @brief OLED 帧缓冲区，8 页 x 128 列 = 1024 字节，对应 128x64 像素 */
static uint8_t OLED_Buffer[OLED_PAGES][OLED_WIDTH];

/**
  * @brief   向 SSD1306 发送单字节命令
  * @param   cmd 要发送的命令字节
  * @note    通过 I2C 发送，控制字节 0x00 表示后续为命令
  */
// 发送命令
static void OLED_WriteCmd(uint8_t cmd)
{
    uint8_t data[2] = {0x00, cmd};
    My_I2C_SendBytes(I2C1, OLED_ADDR, data, 2);
}

/**
  * @brief   初始化 OLED 显示屏
  * @note    发送完整的 SSD1306 初始化命令序列，包括：关闭显示、设置时钟分频、
  *          多路复用率、显示偏移、电荷泵、寻址模式、段重映射、COM 扫描方向、
  *          对比度、预充电周期、VCOMH 电平，最后清屏并刷新
  */
void OLED_Init(void)
{
    // 初始化 I2C1 (已在 main 中调用 My_I2C1_Init)
    // SSD1306 初始化序列
    OLED_WriteCmd(0xAE);   // 关闭显示

    OLED_WriteCmd(0xD5);   // 设置显示时钟分频
    OLED_WriteCmd(0x80);

    OLED_WriteCmd(0xA8);   // 设置多路复用率
    OLED_WriteCmd(0x3F);   // 64 行

    OLED_WriteCmd(0xD3);   // 设置显示偏移
    OLED_WriteCmd(0x00);

    OLED_WriteCmd(0x40);   // 设置起始行 = 0

    OLED_WriteCmd(0x8D);   // 使能电荷泵
    OLED_WriteCmd(0x14);

    OLED_WriteCmd(0x20);   // 设置寻址模式
    OLED_WriteCmd(0x02);   // 页寻址模式

    OLED_WriteCmd(0xA1);   // 段重映射 (左右翻转)
    OLED_WriteCmd(0xC8);   // COM 输出扫描方向 (上下翻转)

    OLED_WriteCmd(0xDA);   // COM 引脚硬件配置
    OLED_WriteCmd(0x12);

    OLED_WriteCmd(0x81);   // 设置对比度
    OLED_WriteCmd(0xCF);

    OLED_WriteCmd(0xD9);   // 设置预充电周期
    OLED_WriteCmd(0xF1);

    OLED_WriteCmd(0xDB);   // 设置 VCOMH 取消选择电平
    OLED_WriteCmd(0x30);

    OLED_WriteCmd(0xA4);   // 全局显示开启 (RAM 内容)

    OLED_WriteCmd(0xA6);   // 正常显示 (非反色)

    OLED_WriteCmd(0xAF);   // 打开显示

    OLED_Clear();
    OLED_Update();
}

/**
  * @brief   清除帧缓冲区 (全部填充 0x00)
  */
void OLED_Clear(void)
{
    memset(OLED_Buffer, 0, sizeof(OLED_Buffer));
}

/**
  * @brief   设置 OLED 光标位置 (页地址模式)
  * @param   x   列地址 (0~127)
  * @param   y   页地址 (0~7)
  */
void OLED_SetCursor(uint8_t x, uint8_t y)
{
    OLED_WriteCmd(0xB0 + y);                // 设置页地址
    OLED_WriteCmd(0x00 + (x & 0x0F));       // 设置列地址低 4 位
    OLED_WriteCmd(0x10 + ((x >> 4) & 0x0F));// 设置列地址高 4 位
}

/**
  * @brief   在帧缓冲区指定位置写入单个 ASCII 字符 (8x16 字体)
  * @param   x   起始列地址
  * @param   y   起始页地址 (0~6，字体占两页)
  * @param   ch  ASCII 字符 (0x20~0x7E)，超出范围替换为空格
  * @note    越界保护: 8x16 字体占用两页, y 必须 ≤ 6; x 必须 ≤ 120,
  *          否则直接丢弃本次绘制, 防止破坏帧缓冲区以外的内存
  */
void OLED_ShowChar(uint8_t x, uint8_t y, char ch)
{
    if(y >= OLED_PAGES - 1) return;      // 越界保护: y=7 时下半页会写穿缓冲区
    if(x > OLED_WIDTH - 8)  return;      // 越界保护: 字符宽度 8 像素
    if(ch < ' ' || ch > '~') ch = ' ';
    uint8_t idx = ch - ' ';

    // 使用 8x16 字体
    for(uint8_t i = 0; i < 8; i++){
        OLED_Buffer[y][x + i] = OLED_F8x16[idx][i];
    }
    for(uint8_t i = 0; i < 8; i++){
        OLED_Buffer[y + 1][x + i] = OLED_F8x16[idx][i + 8];
    }
}

/**
  * @brief   在帧缓冲区指定位置写入 ASCII 字符串 (8x16 字体)
  * @param   x   起始列地址
  * @param   y   起始页地址
  * @param   str 以 '\0' 结尾的字符串
  * @note    自动换行：列坐标超出屏幕宽度时自动切换到下两页
  */
void OLED_ShowString(uint8_t x, uint8_t y, char *str)
{
    while(*str){
        if(x + 8 > OLED_WIDTH){
            x = 0;
            y += 2;
            if(y >= OLED_PAGES) break;
        }
        OLED_ShowChar(x, y, *str);
        x += 8;
        str++;
    }
}

/**
  * @brief   在帧缓冲区指定位置写入无符号十进制整数
  * @param   x   起始列地址
  * @param   y   起始页地址
  * @param   num 要显示的无符号整数
  * @param   len 显示位数 (不足时补前导零)
  */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len)
{
    char buf[12];
    uint8_t i;

    for(i = 0; i < len && i < 11; i++){
        buf[len - 1 - i] = '0' + (num % 10);
        num /= 10;
    }
    buf[len] = '\0';
    OLED_ShowString(x, y, buf);
}

/**
  * @brief   在帧缓冲区指定位置写入浮点数
  * @param   x        起始列地址
  * @param   y        起始页地址
  * @param   num      要显示的浮点数 (支持负数)
  * @param   int_len  整数部分最小位数 (不足补前导零)
  * @param   dec_len  小数部分位数 (四舍五入)
  */
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t int_len, uint8_t dec_len)
{
    char buf[20];
    uint8_t idx = 0;
    uint32_t int_part;
    uint32_t dec_part;
    float multiplier;
    uint8_t i;

    if(num < 0){
        buf[idx++] = '-';
        num = -num;
    }

    int_part = (uint32_t)num;

    // 整数部分
    char int_buf[12];
    uint8_t int_idx = 0;
    if(int_part == 0){
        int_buf[int_idx++] = '0';
    } else {
        while(int_part > 0){
            int_buf[int_idx++] = '0' + (int_part % 10);
            int_part /= 10;
        }
    }
    // 补前导零
    while(int_idx < int_len){
        int_buf[int_idx++] = '0';
    }
    // 反转
    for(i = 0; i < int_idx; i++){
        buf[idx++] = int_buf[int_idx - 1 - i];
    }

    // 小数点
    buf[idx++] = '.';

    // 小数部分
    multiplier = 1.0f;
    for(i = 0; i < dec_len; i++) multiplier *= 10.0f;
    dec_part = (uint32_t)((num - (uint32_t)num) * multiplier + 0.5f);

    char dec_buf[8];
    for(i = 0; i < dec_len; i++){
        dec_buf[dec_len - 1 - i] = '0' + (dec_part % 10);
        dec_part /= 10;
    }
    for(i = 0; i < dec_len; i++){
        buf[idx++] = dec_buf[i];
    }

    buf[idx] = '\0';
    OLED_ShowString(x, y, buf);
}

/**
  * @brief   将帧缓冲区数据刷新到 OLED 屏幕
  * @note    逐页发送 128 字节数据 (共 8 页)，每页发送前先设置光标位置，
  *          数据前缀 0x40 表示后续为显存数据
  */
// 将帧缓冲区刷新到 OLED
void OLED_Update(void)
{
    for(uint8_t page = 0; page < OLED_PAGES; page++){
        OLED_SetCursor(0, page);
        // 发送整行数据 (128 字节)
        // 由于 My_I2C_SendBytes 需要连续发送, 先发送前缀
        uint8_t buf[129];
        buf[0] = 0x40;  // 数据前缀
        for(uint8_t col = 0; col < OLED_WIDTH; col++){
            buf[col + 1] = OLED_Buffer[page][col];
        }
        My_I2C_SendBytes(I2C1, OLED_ADDR, buf, 129);
    }
}
