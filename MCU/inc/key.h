/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-25     ep       the first version
 */
#ifndef _KEY_H_
#define _KEY_H_

#include "flexible_button.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include "battery.h"

#define PIN_KEY0    GET_PIN(A, 0)  // PA0


typedef enum
{
    USER_BUTTON_0 = 0, //按键1
    USER_BUTTON_MAX
} user_button_t;
static flex_button_t user_button[USER_BUTTON_MAX];




#endif /* MCU_INC_KEY_H_ */
