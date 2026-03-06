/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-17     ep       the first version
 */
#ifndef MCU_CAN_H_
#define MCU_CAN_H_

#include <rtdevice.h>
//#include "rtdevice.h"
#include "can.h"
#include "WK_BMS_Flight_control.h"
#include "BY_BMS_Flight_control.h"
#include "JY_BMS_Flight_control.h"
#include "battery.h"
#include "EVPeak_bms.h"
#include "skyrc_bms.h"

#define CAN_DEV_NAME "can1" /* 根据实际设备命名 */




// bms状态定义
typedef enum {
    NO_BMS = 0,       //无bms
    VK_BMS = 1,       // VK
    BY_BMS,          //BY
    JY_BMS,         // JY
    EV_BMS,          //EVPEAK 充电协议
    SKYRC_BMS       //天空创新充电协议
} can_bms_state_t;









int can_test(int argc, char *argv[]);
void BMS_entry(void* parameter);
void Can_entry(void* parameter);
int can_init(void);
uint8_t set_can_baud(uint16_t baud);
int can_send_data(rt_uint32_t id, const rt_uint8_t *data, rt_uint8_t len);
#endif /* MCU_INC_MCU_CAN_H_ */
