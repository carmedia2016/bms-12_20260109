/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-04     ep       the first version
 */
#ifndef OLEDFONT_H_
#define OLEDFONT_H_

#include "main.h"

extern const unsigned char asc0816[];
extern const unsigned char F8X16[];
extern const unsigned char Font16x16_Table[];
extern const unsigned char Font16x64_Table[][128];


// 字符映射表
uint8_t CHAR_TO_INDEX_8x16(char c);
uint8_t CHAR_TO_INDEX_16x64(char c);


#endif /* MCU_INC_OLEDFONT_H_ */
