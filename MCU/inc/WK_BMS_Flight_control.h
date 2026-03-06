/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-22     ep       the first version
 */
#ifndef WK_BMS_FLIGHT_CONTROL_H_
#define WK_BMS_FLIGHT_CONTROL_H_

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

#define VK_PRINTF 1

//CAN ID
#define BAUD_RATE_DETECT_MSGID        0x01
#define REALTIME_INFO_MSGID           0x02
#define BATTERY_BASIC_INFO_MSGID_01   0x03
#define BATTERY_BASIC_INFO_MSGID_02   0x04
#define BATTERY_MONITOR_INFO_MSGID    0x05
#define BMS_SHA1_KEY                  0x06
#define BMS_SHA1_CIPHERTEXT           0x07
#define BATTERY_MOS_CONTROL           0x08

// CAN相关定义
#define CAN_BAUDRATE_500K    500
#define CAN_BAUDRATE_1M      1000

// 事件定义 - 整合所有事件
#define EVENT_BAUDRATE_DETECT             (1 << 0)  // 波特率识别事件
#define EVENT_NORMAL_WORK                 (1 << 1)  // 正常工作事件
#define EVENT_BASIC_INFO_MSGID_01         (1 << 2)  // 发送电池基本信息01
#define EVENT_BASIC_INFO_MSGID_02         (1 << 3)  // 发送电池基本信息02
#define EVENT_MONITOR_INFO_MSGID          (1 << 4)  // 发送电池监控信息
#define EVENT_SHA1_KEY                    (1 << 5)  // 设置SHA1密钥
#define EVENT_SHA1_CIPHERTEX              (1 << 6)  // 验证SHA1密钥
#define EVENT_MOS_CONTROL                 (1 << 7)  // mos控制
#define EVENT_BAUDRATE_SWITCH             (1 << 8)  // 波特率切换

#define EVENT_COMM_ACK_ALL       (EVENT_BASIC_INFO_MSGID_01 | EVENT_BASIC_INFO_MSGID_02 | EVENT_MONITOR_INFO_MSGID | \
                                  EVENT_SHA1_KEY | EVENT_SHA1_CIPHERTEX | EVENT_MOS_CONTROL)
// 系统状态定义
typedef enum {
    VK_STATE_INIT = 0,              // 初始化状态
    VK_STATE_HANDSHAKE,             // 波特率识别状态
    VK_STATE_BAUDSWITCH,            //波特率切换
    VK_STATE_NORMAL_WORK,           // 正常工作状态
    VK_STATE_COMM_PROCESSING        // 通信处理状态
} vk_system_state_t;



void VK_Bms_entry(void* parameter);

void send_cell_voltage(void);
void set_bms_canid(void);
void CAN_data_processing(struct rt_can_msg *msg);
void send_Basic_info01(void);
uint8_t IsVKBms(uint32_t id,uint8_t *rec_buf,uint8_t len);

uint16_t Get_VK_Crc16(uint8_t *puchMsg, uint16_t usDataLen);
void VkBattertMessage(uint8_t *data_buff);
uint8_t VK_bms_delete();
#endif /* MCU_INC_WK_BMS_FLIGHT_CONTROL_H_ */
