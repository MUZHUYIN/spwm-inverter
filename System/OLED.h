/**
  * @file    OLED.h
  * @brief   OLED 显示模块头文件 - SSD1306 128x64 OLED 屏驱动，帧缓冲模式
  * @author  SPWM Inverter Project
  * @date    2026-05-25
  */
#ifndef __OLED_H
#define __OLED_H

#include "stm32f10x.h"

/** @brief SSD1306 I2C 从机地址 (0x3C 左移一位) */
#define OLED_ADDR       0x78        // SSD1306 I2C 地址 (0x3C << 1)
/** @brief OLED 屏幕宽度 (像素) */
#define OLED_WIDTH      128
/** @brief OLED 屏幕高度 (像素) */
#define OLED_HEIGHT     64
/** @brief OLED 页数 (高度 / 8，每页 8 像素行) */
#define OLED_PAGES      8           // 64 / 8

/**
  * @brief   初始化 OLED 显示屏
  * @note    发送 SSD1306 初始化命令序列，清屏并刷新
  */
void OLED_Init(void);

/**
  * @brief   清除帧缓冲区 (全部置零)
  */
void OLED_Clear(void);

/**
  * @brief   设置 OLED 光标位置 (页地址模式)
  * @param   x   列地址 (0~127)
  * @param   y   页地址 (0~7)
  */
void OLED_SetCursor(uint8_t x, uint8_t y);

/**
  * @brief   在指定位置显示单个 ASCII 字符 (8x16 字体)
  * @param   x   起始列地址 (0~127)
  * @param   y   起始页地址 (0~6，因字体占两页)
  * @param   ch  要显示的 ASCII 字符 (0x20~0x7E)
  */
void OLED_ShowChar(uint8_t x, uint8_t y, char ch);

/**
  * @brief   在指定位置显示 ASCII 字符串 (8x16 字体)
  * @param   x   起始列地址
  * @param   y   起始页地址
  * @param   str 以 '\0' 结尾的字符串指针
  * @note    自动换行：到达行尾时自动切换到下两页
  */
void OLED_ShowString(uint8_t x, uint8_t y, char *str);

/**
  * @brief   在指定位置显示无符号十进制整数
  * @param   x   起始列地址
  * @param   y   起始页地址
  * @param   num 要显示的无符号整数
  * @param   len 显示位数 (不足位补前导零)
  */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len);

/**
  * @brief   在指定位置显示浮点数
  * @param   x        起始列地址
  * @param   y        起始页地址
  * @param   num      要显示的浮点数
  * @param   int_len  整数部分最小位数 (不足补前导零)
  * @param   dec_len  小数部分位数
  */
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t int_len, uint8_t dec_len);

/**
  * @brief   将帧缓冲区数据刷新到 OLED 屏幕
  * @note    逐页发送 128 字节数据，共 8 页，总计 1024 字节
  */
void OLED_Update(void);

#endif
