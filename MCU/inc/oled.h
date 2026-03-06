/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-08     ep       the first version
 */
#ifndef _OLED_H

#define _OLED_H

#include "main.h"
#include "gpio.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include <board.h>
#include "stm32f1xx_hal.h"
#include "spi.h"
#include "oledfont.h"
#include "battery.h"
#include "stdio.h"
#include "soc.h"

extern SPI_HandleTypeDef hspi2;

#define OLED_CMD   0   //write command
#define OLED_DATA  1   //write data


#define OLED_RES_Clr()   HAL_GPIO_WritePin(OLED_RES_GPIO_Port, OLED_RES_Pin, GPIO_PIN_RESET)
#define OLED_RES_Set()   HAL_GPIO_WritePin(OLED_RES_GPIO_Port, OLED_RES_Pin, GPIO_PIN_SET)
#define OLED_DC_Clr()    HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_PIN_RESET)
#define OLED_DC_Set()    HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_PIN_SET)
#define OLED_CS_Clr()    HAL_GPIO_WritePin(SPI2_CS_GPIO_Port, SPI2_CS_Pin, GPIO_PIN_RESET)
#define OLED_CS_Set()    HAL_GPIO_WritePin(SPI2_CS_GPIO_Port, SPI2_CS_Pin, GPIO_PIN_SET)



// OLED 控制命令
#define OLED_CMD_SET_CONTRAST      0x81
#define OLED_CMD_DISPLAY_ALL_ON    0xA5
#define OLED_CMD_DISPLAY_ALL_OFF   0xA4
#define OLED_CMD_NORMAL_DISPLAY    0xA6
#define OLED_CMD_INVERSE_DISPLAY   0xA7
#define OLED_CMD_DISPLAY_OFF       0xAE
#define OLED_CMD_DISPLAY_ON        0xAF

// OLED 地址定义
#define OLED_ADDRESS               0x3C  // 或 0x3D，根据具体模块[citation:1]

// 屏幕尺寸定义
#define OLED_WIDTH                 128
#define OLED_HEIGHT                64

#if (BATTERY_NUM == 12)
#define PAGE 3

#elif (BATTERY_NUM ==14)
#define PAGE  4

#endif


// 函数声明
void OledOpen(void);
void OledClose(void);
void  Show_oled(void* parameter);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_ShowChar(uint8_t x, uint8_t y, char ch, uint8_t mode);
void OLED_ShowString(uint8_t x, uint8_t y, char *str);
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t *ch);
void OLED_SetPos(uint8_t x, uint8_t y);
//void OLED_WR_Byte(uint8_t data, uint8_t cmd);
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t mode);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

void OLED_Clear_Thorough(void);
void OLED_ShowChar8x16(uint8_t x, uint8_t y, char ch);
void OLED_ShowString8x16(uint8_t x, uint8_t y, char *str);
void OLED_ShowChar16x64(uint8_t x, uint8_t y, char ch);
void show_open_battery(uint8_t on_off_state);
void show_page_one(void);
void show_page_two(void);
void show_page_three(void);
void show_page_four(void);










#endif

