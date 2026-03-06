/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-02     ep       the first version
 */
#ifndef _FT24C1024_H_
#define _FT24C1024_H_


//#include <rtthread.h>
#include <rtdevice.h>
//#include "at24cxx.h"
//#include <rthw.h>
//#include <drv_soft_i2c.h>


//EEPROM
#define EEPROM_PAGES_SIZES           256    //EEPROM页大小
#define EEPROM_PAGES_NUM             4096   //EEPROM页数量

//SN码
#define SN_SIZE                  8         //sn码字节
#define SERIAL_NUMBER           0x01    //SN码地址
#define BATTERY_MANUFACTURE_ID  0x0D    //电池厂商ID
#define BATTERY_MODEL           0X0F    //电池型号


//VK SHA1 KEY
#define SHA1_A_ADD  0x20
#define SHA1_B_ADD  0x24
#define SHA1_C_ADD  0x28
#define SHA1_D_ADD  0x2C
#define SHA1_E_ADD  0x30


//LOG
#define LOG_CURRENT_NUM       0X40        //日志当前数量   4byte
#define LOG_MAX_STATE         0x44        //日志写满标志   1byte
#define LOG_NEXT_ADDRESS      0x45        //下一条日志地址 4byte
#define LOG_NEXT_BACK_ADD     0x49

//SOX
#define EEP_BATTERY_SOH                     0x4F     //SOH  2byte
#define EEP_BATTERY_SOC                     0x51     //SOC  2byte
#define EEP_BATTERY_CYCLE_NUMS              0x55     //2
#define EEP_BATTERY_FULL_CAPACITY           0x59      // 2
#define EEP_BATTERRY_REMAIN_CAPACITY        0X5D     //2
#define EEP_BATTERRY_ACCUMULATE_CAPACITY    0X62     //2

#define EEP_BATTERY_OVERCHARGE              0x70     //2 电池过充次数
#define EEP_BATTERY_OVERDISCHARGE           0x72     //2 电池过放次数
#define EEP_BATTERY_OVERCURRENT             0x74     //2 电池过流次数
#define EEP_BATTERY_OVERTEMP                0x76     //2 电池过温次数

void Ft24c1024_Init(void);
rt_uint8_t  ft24c1024_Write_Page(rt_uint16_t write_addr,rt_uint8_t *data,rt_uint8_t lenth);
rt_uint8_t  ft24c1024_Read_Random(rt_uint16_t write_addr,rt_uint8_t *data,rt_uint8_t lenth);
uint16_t GetSNLast16bit(void);



#endif /* MCU_INC_FT24C1024_H_ */
