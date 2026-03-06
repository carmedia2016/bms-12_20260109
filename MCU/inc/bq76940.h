/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-01     ep       the first version
 */
#ifndef _BQ76940_H
#define _BQ76940_H

#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include <board.h>
#include <drv_soft_i2c.h>
#include "drv_soft_i2c.h"
#include "battery.h"



//rtt
//#define BQ76940_I2C_BUS_NAME            "i2c1"  /* 传感器连接的I2C总线设备名称 */
//#define BQ76940_ADDR                  (0x08 >> 1)    /* 从机地址 */

//static struct rt_i2c_bus_device *i2c_bus = RT_NULL;     /* I2C总线设备句柄 */

//
#define TS1_PIN                             GET_PIN(B, 5)

//通讯地址
#define SLAVE_ADDRESS_W         0x80
#define SLAVE_ADDRESS_R         0x81
//寄存器地址
#define SYS_STAT_ADDRESS        0x00      //bit7：库仑计读数标志位   bit5：内部芯片故障标志位   bit4：ALERT引脚外部上拉标志 bit3：欠压故障标志 bit2：过压故障标志 bit1：放电短路标志 bit0：放电过流标志
#define CELLBAL1_ADDRESS        0x01      //均衡充 bit4-0： 1使能       1-5节电池
#define CELLBAL2_ADDRESS        0x02      //均衡充 bit4-0： 1使能       6-10节电池
#define CELLBAL3_ADDRESS        0x03      //均衡充 bit4-0： 1使能       11-15节电池
#define SYS_CTRL1_ADDRESS       0x04      //bit7:OR 充电首次拉高状态标志  bit4：电压,温度ADC使能   bit3:置0-》TSx 保存内部芯片温度电压，置1-热敏电阻  bit1-0：起始状态 00；写入步骤1：01;写入步骤2：10
#define SYS_CTRL2_ADDRESS       0x05      //bit7:1->生产测试  bit6:1->启用库仑计数器连续计数  bit5：启用单次库伦计数  bit1：1-》DSG开启 bit0:1->CHG开启
#define PROTECT1_ADDRESS        0x06      //bit7：1-》OCD,SCD阈值处于高范围  bit4-3：放电短路延迟时间设置  bit2-0：(SCD)放电短路阈值设置
#define PROTECT2_ADDRESS        0x07      //bit6-4: (OCD)放电过流时间设置 bit3-0:OCD阈值设置
#define PROTECT3_ADDRESS        0x08      //bit7-6:欠压延迟设置  bit5-4：过压延迟设置
#define OV_TRIP_ADDRESS         0x09
#define UV_TRIP_ADDRESS         0x0A
#define CC_CFG_ADDRESS          0x0B
#define VC1_HI_ADDRESS          0x0C
#define VC1_LO_ADDRESS          0x0D
#define VC2_HI_ADDRESS          0x0E
#define VC2_LO_ADDRESS          0x0F
#define VC3_HI_ADDRESS          0x10
#define VC3_LO_ADDRESS          0x11
#define VC4_HI_ADDRESS          0x12
#define VC4_LO_ADDRESS          0x13
#define VC5_HI_ADDRESS          0x14
#define VC5_LO_ADDRESS          0x15
#define VC6_HI_ADDRESS          0x16
#define VC6_LO_ADDRESS          0x17
#define VC7_HI_ADDRESS          0x18
#define VC7_LO_ADDRESS          0x19
#define VC8_HI_ADDRESS          0x1A
#define VC8_LO_ADDRESS          0x1B
#define VC9_HI_ADDRESS          0x1C
#define VC9_LO_ADDRESS          0x1D
#define VC10_HI_ADDRESS         0x1E
#define VC10_LO_ADDRESS         0x1F
#define VC11_HI_ADDRESS         0x20
#define VC11_LO_ADDRESS         0x21
#define VC12_HI_ADDRESS         0x22
#define VC12_LO_ADDRESS         0x23
#define VC13_HI_ADDRESS         0x24
#define VC13_LO_ADDRESS         0x25
#define VC14_HI_ADDRESS         0x26
#define VC14_LO_ADDRESS         0x27
#define VC15_HI_ADDRESS         0x28
#define VC15_LO_ADDRESS         0x29
#define BAT_HI_ADDRESS          0x2A
#define BAT_LO_ADDRESS          0x2B
#define TS1_HI_ADDRESS          0x2C
#define TS1_LO_ADDRESS          0x2D
#define TS2_HI_ADDRESS          0x2E
#define TS2_LO_ADDRESS          0x2F
#define TS3_HI_ADDRESS          0x30
#define TS3_LO_ADDRESS          0x31
#define CC_HI_ADDRESS           0x32
#define CC_LO_ADDRESS           0x33
#define ADCGAIN1_ADDRESS        0x50
#define ADCOFFSET_ADDRESS       0x51
#define ADCGAIN2_ADDRESS        0x59


uint8_t IIC_test(void);
void BQ76940_init(void);
void BQ76940_into_ship(void);
void BQ76940_into_normal(void);

uint8_t Load_Dectect(void);
void Charge_Mos_On(void);
void Charge_Mos_Off(void);
void Discharge_Mos_On(void);
void Discharge_Mos_Off(void);
void BQ76940_Read(void* parameter);
void Enable_Equalizing_Charge(rt_uint16_t battery_cell_num);
void Disable_Equalizing_Charge(rt_uint16_t battery_cell_num);
void Disable_Equalizing_Charge_all(void);

float read_sum_Voltage(void);


#endif

