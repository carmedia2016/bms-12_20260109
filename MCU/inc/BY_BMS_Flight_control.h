/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-17     ep       the first version
 */
#ifndef BY_BMS_FLIGHT_CONTROL_H_
#define BY_BMS_FLIGHT_CONTROL_H_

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
    BY_REALTIME_ID= 0x2D0,

#elif (BATTERY_NUM == 14)
    BY_REALTIME_ID =0x2D1,

#elif (BATTERY_NUM == 6)
    BY_REALTIME_ID =0x2D2,

#elif (BATTERY_NUM == 13)
    BY_REALTIME_ID =0x2D3,

#elif (BATTERY_NUM == 28)
    BY_REALTIME_ID =0x2D4,

#elif (BATTERY_NUM == 18)
    BY_REALTIME_ID =0x2D5,

#elif (BATTERY_NUM == 16)
    BY_REALTIME_ID =0x2D6,

#elif (BATTERY_NUM == 24)
    BY_REALTIME_ID =0x2D7,

#endif

    BY_PARAMETER_ID = 0x2DA,
    BY_HANDSHAKE_ID = 0x2E4,


} by_msgid;



#define BY_EVENT_HANDSHAKE             (1 << 0)  // 握手事件
#define BY_EVENT_REALTIME              (1 << 1)  // 实时状态信息事件
#define BY_EVENT_PARAMETER             (1 << 2)  // 电池参数事件






// 系统状态定义
typedef enum {
    BY_STATE_INIT =0,
    BY_STATE_HANDSHAKE,       // 握手状态
    BY_STATE_REALTIME,          // 实时状态信息状态
    BY_STATE_PARAMETER         // 电池参数状态
} by_system_state_t;











void BY_Bms_entry(void* parameter);
uint8_t BY_bms_delete();
uint8_t IsBYBMS(uint32_t id,uint8_t *rec_buf,uint8_t len);
void BY_BMS_Init(void);



#endif /* MCU_INC_BY_BMS_FLIGHT_CONTROL_H_ */
