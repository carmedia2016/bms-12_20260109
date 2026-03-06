/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-22     ep       the first version
 */
#ifndef _POWERDOWN_H_
#define _POWERDOWN_H_

#include "main.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "stm32f1xx_hal.h"
#include "drv_common.h"
#include "oled.h"
#include <drivers/pm.h>
#include "tim.h"

#define HWTIMER_DEV_NAME   "timer2"     /* 定时器名称 */


#define CHARGE_WAKE_PIN      GET_PIN(B, 12)
#define DISCHARGE_WAKE_PIN   GET_PIN(C, 9)
#define KEY_PIN              GET_PIN(A, 0)  // PA0

int pm_app_init(void);

void direct_hardware_sleep_test(void);
void enter_sleep_mode_safe(void);
int hwtimer_sample(void);
#endif /* MCU_INC_POWERDOWN_H_ */
