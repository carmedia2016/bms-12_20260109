/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-12-31     ep       the first version
 */
#ifndef _SKYRC_BMS_H_
#define _SKYRC_H_

#include "mcu_can.h"
#include "ft24c1024.h"
#include "temper_adc.h"
#include "soc.h"






uint8_t IsSKYrcBMS(uint32_t id,uint8_t *rec_buf,uint8_t len);
void Skyrc_Bms_entry(void* parameter);
void SKYRCRealtimeSend(void);

#endif /* MCU_INC_SKYRC_BMS_H_ */
