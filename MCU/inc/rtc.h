/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-20     ep       the first version
 */
#ifndef _RTC_H_
#define _RTC_H_

#include <rtthread.h>
#include <rtdevice.h>


#define SLAVE_ADDRESS 0xA2>>1    //从设备地址

#define DATE_SIZE   0x07
#define RTC_YEAR    6
#define RTC_MONTH   5
#define RTC_DAY     5
#define RTC_WEEK    4
#define RTC_HOUR    3
#define RTC_MINUTE  1
#define RTC_SECOND  0



void RtcInit(void);
void Set_Start_BM8563(rt_uint8_t *trans_buff);
void Read_date(rt_uint8_t * trans_buff);
void SetDate(rt_uint8_t * trans_buff);

#endif /* MCU_INC_RTC_H_ */
