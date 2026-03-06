/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-20     ep       the first version
 */
#ifndef _EVPEAK_BMS_H_
#define _EVPEAK_BMS_H_

#include "mcu_can.h"
#include "ft24c1024.h"
#include "temper_adc.h"
#include "soc.h"






void EVPeak_Bms_entry(void* parameter);
uint8_t EVPeak_bms_delete();
void CCITT_CRCl6lnit(uint8_t const * bytes, uint16_t  len);


#endif /* MCU_SRC_EVPEAK_BMS_H_ */
