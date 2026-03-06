/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-19     ep       the first version
 */
#ifndef _LOG_H_
#define _LOG_H_

#include "flash.h"
#include "ft24c1024.h"
#include "battery.h"
#include "soc.h"
#include "usart1.h"
#include "rtc.h"


//EEPROM








/***************************FLASH*********************************/
//log基本信息
#define SECTOR_ERESER_SIZE    0x1000    //扇区擦除 4kb=4096 byte
#define LOG_START_ADDRESS     0x0A00000 //事件记录起始地址
#define LOG_END_ADDRESS       0x8000000 //事件记录结束地址
//#define LOG_RECORD_BYTES          42    //单个事件所占字节数

#define LOG_BYTES                  (18 + (2*BATTERY_NUM))    //事件占用总字节
#define LOG_YEAR                   0     //年  1byte
#define LOG_MONTH                  1     //月  1byte
#define LOG_DAY                    2     //日  1byte
#define LOG_HOUR                   3     //时  1byte
#define LOG_MINUTE                 4     //分  1byte
#define LOG_CYCLE_NUMS             5     //循环次数   2byte
#define LOG_SUM_VOLTAGE            7     //电池电压   2byte
#define LOG_SUM_CURRENT            9     //电池电流   2byte
#define LOG_CAPACITY               11    //电池容量   2byte
#define LOG_BATTERY_TEMPER         13    //电池温度   1byte
#define LOG_EVENT                  14    //异常事件    2byte
#define LOG_CELL_BATTERY           16    //单节电池电压 2byte *BATTERY_NUM
#define LOG_CRC                    (16 + (2*BATTERY_NUM))    //CRC        2byte


//
#define INIT_CHECK      0x0100                      //初次上电初始化
#define CHECK_NUM       0x5a5a5a55                 //校验数值

//OTA
#define  OTA_STATE            0x1001   //ota状态标志位
#define  OTA_PROGRAM_ADD      0x2000   //ota程序地址


typedef enum {
    OTA_NONE =0,  //无ota升级
    OTA_lOAD_FALSH_BEGIN,    //接收到ota信号开始接收数据写入flash
    OTA_lOAD_FALSH_END,
    OTA_LOAD_STM_BEGIN,     //数据开始写入stm32
    OTA_LOAD_STM_END

}OTA_State;


void log_wtite(void);
void read_log(void);
void ReadVersion(void);
void log_record(void* parameter);
void OverLogWrite(uint16_t add);
#endif /* _LOG_H_ */
