/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-11     ep       the first version
 */
#ifndef _SOC_H_
#define _SOC_H_

#include "main.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include "battery.h"
#include "math.h"
#include "bq76940.h"
#include "ft24c1024.h"

#define NOMINAL_CAPACITY        22000     //mAH

#define NOMINAL_VOLTAGE         3800   //mV
#define FULL_VOLTAGE            4350   //mV
#define SOH_ATTENUATION         10

#define STANDARD_CAPACITY       (22000.0f)     //mAH
#define SOC_ADJ_NUM             (60)
#define TIME_CONVERSION         (3600.0)
#define BATTERY_STATE_BOUNDARY  (100)

//#define SOC_PRINTF   1

// 电池组参数结构体
typedef struct {
    float capacity_ah;          // 电池组总容量(Ah)
    uint16_t nominal_voltage;      // 电池组标称电压(mV)
    uint16_t max_voltage;         // 电池组最大电压(mV)
    uint16_t min_voltage;         // 电池组最小电压(mV)
    float internal_resistance; // 电池组内阻(Ω)
    float coulomb_efficiency;  // 库伦效率
    int series_count;          // 串联节数(12)
} BatteryPackParams;

// 电池组状态
typedef struct {
    uint16_t total_voltage;       // 总电压(mV)
    float current;                // 总电流(mA)
    uint16_t avg_cell_voltage;    // 平均单节电压(mV)
    uint16_t min_cell_voltage;    // 最低单节电压(mV)
    uint16_t max_cell_voltage;    // 最高单节电压(mV)
    float avg_temperature;     // 平均温度(℃)
    float soc;                 // 电池组SOC(0-1)
    float soh;                 // 电池组SOH(0-1)
    uint32_t timestamp;        // 时间戳
} BatteryPackState;

// 12节电池组管理器
typedef struct {
    BatteryPackParams params;  // 电池组参数
    BatteryPackState state;    // 电池组状态

    // 内部状态
    float accumulated_charge;  // 累计电荷量
    uint32_t last_update_time; // 最后更新时间
    bool is_initialized;       // 初始化标志

    // 统计数据
    float voltage_imbalance;   // 电压不均衡度
    int weak_cell_index;       // 最弱电芯索引

} BatteryPackManager;

typedef struct
{
    uint32_t  avg_vol;
    uint8_t   soc_value;

}ST_SOC_VOL;


typedef struct
{
    uint32_t  charge_state_count;
    uint32_t  discharge_state_count;

}ST_STATE_CYCLES;
// 函数声明

// 初始化电池组管理器
bool battery_pack_init(BatteryPackManager *manager, const BatteryPackParams *params);

// 更新电池组状态
void battery_pack_update(BatteryPackManager *manager);

// 获取电池组SOC
float battery_pack_get_soc(const BatteryPackManager *manager);

// 获取电池组SOH
float battery_pack_get_soh(const BatteryPackManager *manager);

// 获取电池组总电压
float battery_pack_get_voltage(const BatteryPackManager *manager);

// 获取电池组电流
float battery_pack_get_current(const BatteryPackManager *manager);

// 获取电压不均衡度
float battery_pack_get_imbalance(const BatteryPackManager *manager);

// 获取最弱电芯索引
int battery_pack_get_weakest_cell(const BatteryPackManager *manager);

// 手动校准SOC
void battery_pack_calibrate_soc(BatteryPackManager *manager, float soc);

// 重置电池组状态
void battery_pack_reset(BatteryPackManager *manager);

// 获取电池组完整状态
BatteryPackState battery_pack_get_state(const BatteryPackManager *manager);
void  Battery_Sox(void* parameter);

void CalSoh(void);

void  SocUpdate(void);

#endif /* MCU_INC_SOC_H_ */
