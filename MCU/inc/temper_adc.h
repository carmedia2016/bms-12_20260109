/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-08     ep       the first version
 */
#ifndef _TEMPER_ADC_H
#define _TEMPER_ADC_H

#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include <board.h>
#include "adc.h"
#include "stm32f1xx_hal.h"
#include "battery.h"

extern ADC_HandleTypeDef hadc1;

#define ADC_DEV_NAME        "adc1"  /* ADC 设备名称 */
#define ADC_DEV_CHANNEL     15       /* ADC 通道 */
#define ADC_DEV_NAME_2       "adc1"
#define ADC_DEV_CHANNEL_2   8
#define ADC_DEV_NAME_3       "adc1"
#define ADC_DEV_CHANNEL_3   9

#define ADV_DEV_VOUT_PIN    GET_PIN(C,5) /* adc 采样参考电压输出引脚 */
#define ADV_DEV_VOUT_PIN_2    GET_PIN(B,0)
#define ADV_DEV_VOUT_PIN_3    GET_PIN(B,1)
#define REFER_VOLTAGE       330         /* 参考电压 3.3V,数据精度乘以100保留2位小数*/
#define CONVERT_BITS        (1 << 12)   /* 转换位数为12位 */









void ADC_INIT(void);
void adc_app(void* parameter);
float ShowBatteryTemperature(BATTERY_INFO Battery_state);

extern BATTERY_INFO Battery_Sta;



#endif
