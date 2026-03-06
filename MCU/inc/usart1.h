/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-21     ep       the first version
 */
#ifndef _USART1_H_
#define _USART1_H_

#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>

int uart_init(void);
void log_kprintf(const char *fmt, ...);
#endif /* MCU_INC_USART1_H_ */
