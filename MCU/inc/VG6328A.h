/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-14     ep       the first version
 */
#ifndef _VG6328A_H
#define _VG6328A_H


#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_usart.h"
#include "main.h"
#include "usart.h"
#include "string.h"
#include <board.h>
#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include "battery.h"

#define  READ_FUID             "AT+FUID\r\n"                    //读出设备FLASH UID
#define  READ_VERS             "AT+VERS\r\n"                    //查询固件版本
#define  READ_CONN             "AT+CONN\r\n"                    //读取蓝牙连接状态
#define  READ_SPGN             "AT+SPGN\r\n"                    //获取SPP蓝牙名称
#define  READ_LEGN             "AT+LEGN\r\n"                    //获取BLE蓝牙名称
#define  READ_SPGA             "AT+SPGA\r\n"                    //获取SPP蓝牙地址
#define  READ_LEGA             "AT+LEGA\r\n"                    //获取BLE蓝牙地址
#define  READ_ENAT             "AT+ENAT\r\n"                    //进入命令模式
#define  READ_EXAT             "AT+EXAT\r\n"                    //进入数据模式
#define  READ_LEON             "AT+LEON\r\n"                    //开启BLE广播
#define  READ_LEOF             "AT+LEOF\r\n"                    //关闭BLE广播
#define  READ_SPON             "AT+SPON\r\n"                    //开启SPP广播
#define  READ_SPOF             "AT+SPOF\r\n"                    //关闭SPP广播
#define  SET_SPP_NAME          "AT+SPNA"                        //修改SPP名称
#define  SET_BLE_NAME          "AT+LENA"                        //修改BLE名称
#define  SET_SPP_ADDRESS       "AT+ AT+SPAD0123456789AC\r\n"    //设置SPP地址
#define  SET_BLE_ADDRESS       "AT+ AT+LEAD0123456789AC\r\n"    //设置BLE地址
#define  DISCONN_SPP           "AT+SPNC\r\n"                    //断开SPP连接
#define  DISCONN_BLE           "AT+LENC\r\n"                    //断开BLE连接
#define  SET_BUAD_9600         "AT+BAUD0"                       //设置波特率为9600
#define  SET_BUAD_19200        "AT+BAUD1"                       //设置波特率为19200
#define  SET_BUAD_38400        "AT+BAUD2"                       //设置波特率为38400
#define  SET_BUAD_57600        "AT+BAUD3"                       //设置波特率为57600
#define  SET_BUAD_115200       "AT+BAUD4"                       //设置波特率为115200
#define  SET_RESAT             "AT+REST"                        //蓝牙模块复位
#define  SET_INIT              "AT+RDEF"                        //恢复出场设置





#define  BLUETEETH_NAME    "EP_POWER"


extern uint8_t Usart_Receive_buff[512];



void  adwfqwdqaa(void);


void uart_test_thread_entry(void *parameter);
uint8_t VG6328A_Init(void);

void uart_strcpy(char *buff1,const char *buff2,uint16_t length);
uint8_t uart_strcmp(char *buff1,const char *buff2,uint16_t length);
int uart_send(const char *data, rt_size_t length);
#endif
