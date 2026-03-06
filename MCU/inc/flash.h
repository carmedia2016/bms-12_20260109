/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-18     ep       the first version
 */
#ifndef _FLASH_H_
#define _FLASH_H_

#include "main.h"
#include "spi.h"
#include <rtthread.h>

#define FALSH_DEVICE_NAME  "spi1"
#define TIMEOUT      200

#define FLASH_CS_Clr()    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET)
#define FLASH_CS_Set()    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET)


void FLASH_Init(void);
void flash_entry(void* parameter);

void Flash_Write_Enable(void);
void Flash_Page_Erase(uint32_t Read_address);
void Flash_Secter_Erase(uint32_t Read_address);
uint32_t Flash_Read_Device_ID(void);
void Flash_Chip_Erase(void);

void Flash_Write(uint32_t Write_address,uint8_t *w_buff,uint8_t length);
void Flash_Page_Write(uint32_t Write_address,uint8_t *w_buff,uint8_t lenth);
void Flash_Read_Data(uint32_t Read_address,uint8_t * read_buff,uint8_t lenth);
void Flash_Reset_Device(void);
void Flash_Release_Power_Down(void);
void Flash_Power_Down(void);
#endif /* MCU_INC_FLASH_H_ */
