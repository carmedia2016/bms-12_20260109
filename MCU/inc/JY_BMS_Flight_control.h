/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-19     ep       the first version
 */
#ifndef JY_BMS_FLIGHT_CONTROL_H_
#define JY_BMS_FLIGHT_CONTROL_H_

#include <stdint.h>
#include <string.h>
#include "mcu_can.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "can.h"
#include "rtdevice.h"
#include "battery.h"
#include "soc.h"
#include "ft24c1024.h"
#include "mbedtls.h"
#include "temper_adc.h"







// 消息id
typedef enum {
#if (BATTERY_NUM == 12)
    JY_REALTIME_ID= 0x14,

#elif (BATTERY_NUM == 14)
    JY_REALTIME_ID =0x15,

#elif (BATTERY_NUM == 6)
    JY_REALTIME_ID =0x16,

#elif (BATTERY_NUM == 13)
    JY_REALTIME_ID =0x17,

#elif (BATTERY_NUM == 28)
    JY_REALTIME_ID =0x18,

#elif (BATTERY_NUM == 18)
    JY_REALTIME_ID =0x19,

#elif (BATTERY_NUM == 16)
    JY_REALTIME_ID =0x1A,

#elif (BATTERY_NUM == 24)
    JY_REALTIME_ID =0x1B,

#endif

    JY_PARAMETER_ID = 0x1E,
    JY_HANDSHAKE_ID = 0x50,


} jy_msgid;


#define JY_EVENT_HANDSHAKE             (1 << 0)  // 握手事件
#define JY_EVENT_REALTIME              (1 << 1)  // 实时状态信息事件
#define JY_EVENT_PARAMETER             (1 << 2)  // 电池参数事件

// 系统状态定义
typedef enum {
    JY_STATE_INIT=0,
    JY_STATE_HANDSHAKE,       // 握手状态
    JY_STATE_REALTIME,          // 实时状态信息状态
    JY_STATE_PARAMETER         // 电池参数状态
} jy_system_state_t;


void JY_Bms_entry(void* parameter);
void JY_BMS_Init(void);
uint8_t JY_bms_delete(void);
uint8_t IsJYBMS(uint32_t id,uint8_t *rec_buf,uint8_t len);

#endif /* MCU_INC_JY_BMS_FLIGHT_CONTROL_H_ */
