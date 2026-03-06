/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-09     ep       the first version
 */
#ifndef _BATTERY_H
#define _BATTERY_H

#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include <board.h>
#include "main.h"
#include "VG6328A.h"
#include "bq76940.h"
#include "stdbool.h"
#include "ft24c1024.h"
#include "log.h"

//软件版本
#define SOFT_VERSION      0x09
#define HARDWARE_WERSION  11

#define BATTERY_NUM                  14                 //电池总数
#define BATTERY_CAPACITY             22000              //电池容量
#define BATTERY_DISCHARGE_RATE       20                 //放电倍率
#define CELL_STANDARD_VOLTAGE        3800               //标称电压
#define BATTERY_MAX_VOLATAGE         4350               //满电电压
//均衡充电
#define BATTERY_BALANCE_CHARGE_VOLTAGE    3800          //均衡冲电压条件
#define BATTERY_BALANCE_CHARGE_OPEN_V     50            //均衡冲开启压差
#define BATTERY_BALANCE_CHARGE_CLOSE_V    15            //均衡冲关闭压差
//总过压保护
#define BATTERY_VOLATGE_HH         4355*BATTERY_NUM      //电池过压保护电压
#define BATTERY_VOLATGE_HM         4335*BATTERY_NUM      //电池过压报警电压
#define BATTERY_VOLATGE_HRECORVE   4250*BATTERY_NUM      //电池过压恢复电压
//总欠压保护
#define BATTERY_VOLATGE_LH         3140*BATTERY_NUM      //电池欠压保护电压
#define BATTERY_VOLATGE_LM         3140*BATTERY_NUM      //电池欠压报警电压
#define BATTERY_VOLATGE_LRECORVE   3500*BATTERY_NUM      //电池欠压恢复电压

//过压保护
#define BATTERY_CELL_VOLATGE_HH           4360           //单节电池过压保护电压
#define BATTERY_CELL_VOLATGE_HM           4345           //单节电池过压报警电压
#define BATTERY_CELL_VOLATGE_HRECORVE     4250           //单节电池过压恢复电压 4150
//欠压保护
#define BATTERY_CELL_VOLATGE_LL           3100           // 单节电池欠压电压保护电压  3270
#define BATTERY_CELL_VOLATGE_LM           3400           //单节电池欠压报警电压
#define BATTERY_CELL_VOLATGE_LRECORVE     3500             //单节电池欠压恢复电压
//充电低温保护
#define BATTERY_CHARGE_TEMP_LL              5                //电池充电低温保护
#define BATTERY_CHARGE_TEMP_LLRECORVE       6                //电池充电低温保护恢复
#define BATTERY_CHARGE_TEMP_LM              10                //电池充电低温报警
#define BATTERY_CHARGE_TEMP_LMRECORVE       11                //电池充电低温报警恢复
//充电高温保护
#define BATTERY_CHARGE_TEMP_HH              70.0                //电池充电高温保护
#define BATTERY_CHARGE_TEMP_HM             68.0                //电池充电高温报警
#define BATTERY_CHARGE_TEMP_HRECORVE       60.0                //电池充电高温恢复
//充电过流
#define CHARGE_OVERCURRENT                   -64000             //充电过流 44A
#define CHARGE_OVERCURRENT_WARN              -60000             //充电过流 42A
#define CHARGE_OVERCURRENT_RECORVE           -55000             //充电过流恢复
//放电低温保护
#define BATTERY_DISCHARGE_TEMP_LL          -20.0                //电池放电低温保护
#define BATTERY_DISCHARGE_TEMP_LM          -12.0                //电池放电低温报警
#define BATTERY_DISCHARGE_TEMP_LRECORVE    -10.0                //电池放电低温恢复
//放电高温保护
#define BATTERY_DISCHARGE_TEMP_HH           70.0                //电池放电高温保护
#define BATTERY_DISCHARGE_TEMP_HM           68.0                //电池放电高温报警
#define BATTERY_DISCHARGE_TEMP_HRECORVE     60.0                //电池放电高温恢复
//放电过流
#define DISCHARGE_OVERCURRENT         125000             //放电过流 80A
#define DISCHARGE_OVERCURRENT_RECORVE         120000             //放电过流恢复
//mos温度
#define MOS_TEMP_MIN                 -20                //MOS最低温度
#define MOS_TEMP_MIN_RECORVE         -15                //MOS低温恢复
#define MOS_TEMP_HH                  110               //MOS保护温度
#define MOS_TEMP_HM                  100               //MOS报警温度
#define MOS_TEMP_HRECORVE            60                //MOS高温恢复


#define THREAD_DELAY_TIME             100                //线程延迟
#define EVENT_CONT_NUM                10                //事件错误次数
#define OVER_VOLTAGE_TEMP_NUM              (10*1)       //过压过温 报警延迟
#define OVER_CURRENT_NUM                   (10*1)       //过流报警延迟
#define FLY_STATE_NUM                 (10 *10)          //飞行状态进入退出延迟
#define DISCONNECT_TIMEOUT             (10 * 2)        //断开连接超时
#define KEY_TIMEOUT                    (10 *10)         //按键超时
#define STAND_TIMEOUT                  (10* 600)        //待机超时
#define CAN_TIMEOUT                    (10 * 5)          //can超时
#define FULL_PROTECT_TIMEOUT           (10 * 300)        //充电充满超时
#define WRITE_EEPROM_TIMEOUT           (2)

#define POWER_SWITCH_PIN                    GET_PIN(C, 2)
#define BEEPER_PIN                          GET_PIN(B, 9)

#define BMS_ON           rt_pin_write(POWER_SWITCH_PIN, PIN_HIGH)
#define BMS_OFF          rt_pin_write(POWER_SWITCH_PIN, PIN_LOW)

#define MOS_ON           HAL_GPIO_WritePin(ALERT_GPIO_Port, ALERT_Pin, GPIO_PIN_RESET)
#define MOS_OFF          HAL_GPIO_WritePin(ALERT_GPIO_Port, ALERT_Pin, GPIO_PIN_SET)

#define BEEP_ON          rt_pin_write(BEEPER_PIN, PIN_HIGH)
#define BEEP_OFF          rt_pin_write(BEEPER_PIN, PIN_LOW)

#define CHARGE_DET       HAL_GPIO_ReadPin(CHG_DET_GPIO_Port,CHG_DET_Pin)
#define LOAD_DET         HAL_GPIO_ReadPin(LOAD_DET_GPIO_Port,LOAD_DET_Pin)

typedef struct
{
 volatile uint8_t work_state;                                  //工作状态   飞行，充电，静置

  float ntc1;                                        //ntc1 温度

  float ntc2;                                        //ntc2 温度

  float ntc3;                                        //ntc3 温度

  uint32_t battery_sum_voltage;                         //电池总电压

  float battery_current;                             //电池电流

  uint16_t single_cell_max_voltage;                     //单节电池最高电压

  uint8_t cell_max_index;                               //最高电池编号

  uint16_t single_cell_min_voltage;                     //单节电池最低电压

  uint8_t cell_min_index;                               //最低电池编号

  uint16_t voltage_difference;                          //电压差

  uint16_t mos_chip_temperature1;                       //mos管，芯片温度1

  uint16_t mos_chip_temperature2;                       //mos管，芯片温度2

  uint16_t battery_cell_voltage[BATTERY_NUM];        //单节电池电压

  volatile uint16_t error_state;                               //异常状态

  volatile uint16_t warn_state;

  uint16_t balance_voltage_state;                         //均衡充电标志

  bool charge_mos_state;                          //充电mos状态

  //bool discharge_mos_state;                       //放电mos状态

  bool error_recorve_state;                       //错误状态恢复

}BATTERY_INFO;

BATTERY_INFO  Battery_Sta;


//保护状态定义
#define BATTERY_ERROR_NUM                   12
#define BATTERY_NOMAL                       0                   //电池正常工作
#define BATTERY_VOLTAGE_HIGH               (0x01 <<0)             //电池总电压过高    0x0001
#define BATTERY_VOLTAGE_LOW                (0x01 <<1)             //电池总电压欠压    0x0002
#define BATTERY_CELL_VOLTAGE_HIGH          (0x01 <<2)             //单节电池过压        0x0004
#define BATTERY_CELL_VOLTAGE_LOW           (0x01 <<3)             //单节电池欠压        0x0008
#define BATTERY_CHARGE_TEMPERATURE_HIGH    (0x01 <<4)             //电池充电温度过高     0x0010
#define BATTERY_CHARGE_TEMPERATURE_LOW     (0x01 <<5)             //电池充电温度过低    0x0020
#define MOS_TEMPERATURE_HIGH               (0x01 <<6)             //mos/芯片温度过高 0x0040
#define BATTERY_OVERCURRENT                (0x01 <<7)             //充电过流                     0x0080
#define BATTERY_DISCHARGE_TEMPER_HIGH      (0x01 <<8)            //电池放电温度过高    0x0100
#define BATTERY_DISCHARGE_TEMPER_LOW       (0x01 <<9)            //电池放电温度过低    0x0200
#define BATTERY_DIS_OVERCURRENT            (0X01 <<10)            //放电过流
#define BATTERY_SHORT_CITCUIT              (0x01 <<11)            //短路

//报警状态定义
#define BATTERY_WARN_NUM                   11
#define BATTERY_VOLTAGE_HIGH_WARN                 (0x01 <<0)             //电池总电压过高    0x0001
#define BATTERY_VOLTAGE_LOW_WARN                  (0x01 <<1)             //电池总电压欠压    0x0002
#define BATTERY_CELL_VOLTAGE_HIGH_WARN            (0x01 <<2)             //单节电池过压        0x0004
#define BATTERY_CELL_VOLTAGE_LOW_WARN             (0x01 <<3)             //单节电池欠压        0x0008
#define BATTERY_CHARGE_TEMPERATURE_HIGH_WARN      (0x01 <<4)             //电池充电温度过高     0x0010
#define BATTERY_CHARGE_TEMPERATURE_LOW_WARN       (0x01 <<5)             //电池充电温度过低    0x0020
#define MOS_TEMPERATURE_HIGH_WARN                 (0x01 <<6)             //mos/芯片温度过高 0x0040
#define BATTERY_OVERCURRENT_WARN                  (0x01 <<7)             //充电过流                     0x0080
#define BATTERY_DISCHARGE_TEMPER_HIGH_WARN        (0x01 <<8)            //电池放电温度过高    0x0100
#define BATTERY_DISCHARGE_TEMPER_LOW_WARN         (0x01 <<9)            //电池放电温度过低    0x0200
#define BATTERY_DIS_OVERCURRENT_WARN              (0X01 <<10)            //放电过流


//工作状态
#define STANDARD_STATE              0x00                  //标准状态
#define CHARGE_STATE                0x01                  //充电状态
#define DISCHARGE_STATE             0x02                  //放电状态
#define FLY_STATE                   0x03                  //飞行状态
#define PWOERDOWN_STATE             0x04                  //低功耗状态
#define ERROR_STATE                 0x05                  //错误状态
#define INIT_STATE                  0x06                  //开启状态

void system_Init(void);
void  Work_State(void* parameter);
void WarnStateUpdate(void);
void error_state_deal(void);
void BMS_Wrok_state(void);
void Balance_Charge_Strate(void);
void BatteryFullProtect(BATTERY_INFO Battery);

void BmsSystemShutdown(void);
#endif

