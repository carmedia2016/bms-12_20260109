/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-11     ep       the first version
 */

#include "soc.h"

extern uint8_t g_off_state;
BatteryPackManager battery_manager;

float_t g_full_capality;
float_t g_remain_capality;
float_t g_real_capality;
uint8_t g_real_soc;
uint8_t g_show_soc;
BatteryPackState g_pack_state;
static ST_STATE_CYCLES g_state_count = {0};

static uint32_t  g_state_delay = 0;
const uint8_t g_tolerarce_value = 10;
#define SOC_CAILBRATE_THRESHOLD     60   // 状态切换后1min才开始校准

bool g_bms_charge_state = true;
bool g_bms_discharge_state = true;

uint32_t g_loop_count = 0;

ST_SOC_VOL g_ocv_soc_charge[] = {{ 3400, 0 },  { 3550, 1 },  { 3590, 2 },  { 3598, 3 },  { 3610, 4 },
                                 { 3613, 5 },  { 3620, 6 },  { 3626, 7 },  { 3634, 8 },  { 3640, 9 },
                                 { 3647, 10 }, { 3650, 11 }, { 3660, 12 }, { 3667, 13 }, { 3672, 14},
                                 { 3677, 15 }, { 3681, 16 }, { 3685, 17},  { 3689, 18 }, { 3693, 19 },
                                 { 3697, 20 }, { 3700, 21 }, { 3703, 22 }, { 3709, 23 }, { 3713, 24},
                                 { 3716, 25 }, { 3719, 26 }, { 3722, 27},  { 3725, 28 }, { 3728, 29 },
                                 { 3731, 30 }, { 3732, 31 }, { 3734, 32 }, { 3737, 33 }, { 3741, 34},
                                 { 3743, 35 }, { 3746, 36 }, { 3763, 40},  { 3778, 45 }, { 3818, 50 },
                                 { 3857, 55 }, { 3905, 60 }, { 3957, 65 }, { 4013, 70 }, { 4071, 75},
                                 { 4133, 80 }, { 4196, 85 }, { 4221, 88 }, { 4234, 89 }, { 4259, 90},
                                 { 4260, 91 }, { 4272, 92 }, { 4284, 93 }, { 4297, 94 }, { 4309, 95},
                                 { 4322, 96 }, { 4334, 97 }, { 4348, 98 }, { 4349, 99 }, { 4350, 100}};

ST_SOC_VOL g_ocv_soc_discharge[] = {{ 3350, 0 },  { 3378, 1 },  { 3394, 2 },  { 3419, 3 },  { 3428, 4 },
                                 { 3437, 5 },  { 3445, 6 },  { 3453, 7 },  { 3461, 8 },  { 3467, 9 },
                                 { 3468, 10 }, { 3481, 11 }, { 3487, 12 }, { 3499, 15 }, { 3524, 20},
                                 { 3547, 25 }, { 3568, 30 }, { 3591, 35},  { 3618, 40 }, { 3651, 45},
                                 { 3691, 50 }, { 3738, 55 }, { 3790, 60 }, { 3840, 64 }, { 3850, 65},
                                 { 3856, 66 }, { 3867, 67 }, { 3878, 68},  { 3891, 69 }, { 3895, 70 },
                                 { 3900, 71 }, { 3913, 72 }, { 3924, 73 }, { 3936, 74 }, { 3948, 75},
                                 { 3960, 76 }, { 3971, 77 }, { 3995, 78},  { 4007, 79 }, { 4018, 80 },
                                 { 4030, 81 }, { 4042, 82 }, { 4053, 83 }, { 4065, 84 }, { 4076, 85},
                                 { 4098, 86 }, { 4090, 87 }, { 4110, 88 }, { 4120, 89 }, { 4130, 90},
                                 { 4141, 91 }, { 4152, 92 }, { 4163, 93 }, { 4175, 94 }, { 4187, 95},
                                 { 4200, 96 }, { 4217, 97 }, { 4235, 98 }, { 4259, 99 }, { 4350, 100}};

void WriteSocEeprom (void)
{
    g_show_soc = (uint8_t) g_pack_state.soc;
    ft24c1024_Write_Page(EEP_BATTERY_SOC, (uint8_t *) &g_show_soc, sizeof(g_show_soc));
    rt_thread_mdelay(5);

    uint16_t full_cap = (uint16_t) g_full_capality;
    ft24c1024_Write_Page(EEP_BATTERY_FULL_CAPACITY, (uint8_t *) &full_cap, sizeof(full_cap));
    rt_thread_mdelay(5);
    uint16_t remain_cap = (uint16_t) g_remain_capality;
    ft24c1024_Write_Page(EEP_BATTERRY_REMAIN_CAPACITY, (uint8_t *) &remain_cap, sizeof(remain_cap));
    rt_thread_mdelay(5);

    rt_kprintf("WriteSocEeprom  g_show_soc = %d, full_cap = %d,remain_cap=%d\n", g_show_soc,full_cap,remain_cap);
}

void ReadSocEeprom(void)
{
    // 读eeprom
    ft24c1024_Read_Random(EEP_BATTERY_SOC, &g_show_soc, sizeof(g_show_soc));

    uint16_t full_cap;
    ft24c1024_Read_Random(EEP_BATTERY_FULL_CAPACITY, (uint8_t *) &full_cap, sizeof(full_cap));
    g_full_capality = full_cap;

    uint16_t remain_cap;
    ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY, (uint8_t *) &remain_cap, sizeof(remain_cap));
    g_remain_capality = (float) remain_cap;

    g_pack_state.soc = (float) g_show_soc;

    rt_kprintf("ReadSocEeprom  g_show_soc = %d, full_cap = %d,remain_cap=%d\n", g_show_soc,full_cap,remain_cap);
    rt_kprintf("ReadSocEeprom  g_pack_state.soc = %d, g_full_capality = %d,g_remain_capality=%d\n", (g_pack_state.soc *1000),(g_full_capality*1000),(g_remain_capality *1000));


#if 0
    if (g_show_soc == 100 && (g_full_capality >= (NOMINAL_CAPACITY * 0.8)))
    {
        g_full_capality = NOMINAL_CAPACITY;
        g_remain_capality = NOMINAL_CAPACITY;

    }
#endif

}

void GetOcvCailbrateValue()
{

    if (((Battery_Sta.battery_sum_voltage <= (g_ocv_soc_charge[0].avg_vol * BATTERY_NUM))&&(Battery_Sta.battery_current < 0))
       ||((Battery_Sta.battery_current > 0) && (Battery_Sta.battery_sum_voltage <= (g_ocv_soc_discharge[0].avg_vol * BATTERY_NUM))))
    {
        g_real_soc = 0;

    }
    else if (((Battery_Sta.battery_current < 0) && (Battery_Sta.battery_sum_voltage >= (g_ocv_soc_charge[SOC_ADJ_NUM - 1].avg_vol * BATTERY_NUM)))
            || ((Battery_Sta.battery_current > 0) && (Battery_Sta.battery_sum_voltage >= (g_ocv_soc_discharge[SOC_ADJ_NUM - 1].avg_vol * BATTERY_NUM))))
    {
        g_real_soc = 100;
    }
    else
    {
        for (uint8_t i = 0; i < (SOC_ADJ_NUM - 1); i++)
        {

            if (((Battery_Sta.battery_current < 0) && (Battery_Sta.battery_sum_voltage < (g_ocv_soc_charge[i + 1].avg_vol * BATTERY_NUM)
                    && (Battery_Sta.battery_sum_voltage > (g_ocv_soc_charge[i].avg_vol * BATTERY_NUM)))))

            {
                g_real_soc = g_ocv_soc_charge[i].soc_value;
            }
            else if (((Battery_Sta.battery_current > 0) && (Battery_Sta.battery_sum_voltage < (g_ocv_soc_discharge[i + 1].avg_vol * BATTERY_NUM)
                    && (Battery_Sta.battery_sum_voltage > (g_ocv_soc_discharge[i].avg_vol * BATTERY_NUM)))))
            {
                g_real_soc = g_ocv_soc_discharge[i].soc_value;
            }


        }
    }
    g_real_capality = (g_real_soc * g_full_capality) / 100;
}

void SocUpdate(void)
{
    g_state_delay++;
#if 1
    static uint32_t last_update_tick = 0;
    uint32_t current_tick = rt_tick_get();
    float delta_time_hours = 0.0f;

    if (last_update_tick > 0)
    {
        // 使用RT-Thread的tick计算时间差，更精确
        delta_time_hours = (current_tick - last_update_tick) / 1000.0f;
    }
    else
    {
        delta_time_hours = 1.0f / 3600.0f; // 默认1秒
    }
#endif

    float charge_cap_value =  ((float)(abs(Battery_Sta.battery_current)) / TIME_CONVERSION);

#ifdef SOC_PRINTF
    uint32_t charge_cap  = (uint32_t)charge_cap_value;
    rt_kprintf("charge_cap_value = %d\n", charge_cap);

    rt_kprintf("charge_cap_value_test = %d\n", (uint32_t)(charge_cap_value * 1000));
#endif

    float charge_run_cap_value, discharge_run_cap_value;

    if (Battery_Sta.battery_current < 0) // 充电
    {
        g_remain_capality = g_remain_capality + charge_cap_value;

        rt_kprintf("charge g_remain_capality  = %d\n", (uint32_t)(g_remain_capality *1000));

        if (/*Battery_Sta.battery_current < BATTERY_STATE_BOUNDARY*/Battery_Sta.work_state == CHARGE_STATE)
        {
            g_state_count.charge_state_count++;
            g_state_count.discharge_state_count = 0;

            g_bms_discharge_state = true;

            if (g_real_capality >= g_remain_capality)
            {
                charge_run_cap_value =  ((float)(abs(Battery_Sta.battery_current)) / TIME_CONVERSION);

                //uint32_t run_cap  = (uint32_t)charge_run_cap_value;
                //rt_kprintf("charge run_cap_value = %d\n", run_cap);

                g_remain_capality = g_remain_capality + charge_run_cap_value;
                rt_kprintf("charge222 g_remain_capality  = %d\n", (uint32_t)(g_remain_capality *1000));
            }
            if (g_state_count.charge_state_count >= SOC_CAILBRATE_THRESHOLD && g_bms_charge_state == true)
            {
                rt_kprintf("charge eeprom save!! g_state_count.charge_state_count = %d\n", g_state_count.charge_state_count);
                GetOcvCailbrateValue();
                //ReadSocEeprom();
                g_state_count.charge_state_count = 0;
                g_bms_charge_state = false;


            }
        }
#ifdef SOC_PRINTF
        rt_kprintf("charge run!! g_state_count.charge_state_count = %d\n", g_state_count.charge_state_count);
        rt_kprintf("charge run!! g_state_count.discharge_state_count = %d\n", g_state_count.discharge_state_count);
        rt_kprintf("charge run!! g_bms_charge_state = %d\n", g_bms_charge_state);
        rt_kprintf("charge run!! g_bms_discharge_state = %d\n", g_bms_discharge_state);
#endif
    }
    else if (Battery_Sta.battery_current > 0)  // 放电
    {
#ifdef SOC_PRINTF
        uint32_t current  = (uint32_t)Battery_Sta.battery_current;
        rt_kprintf("Battery_Sta.battery_current = %d\n", current);
        rt_kprintf("abs(Battery_Sta.battery_current111) = %d\n", (uint32_t)(abs(Battery_Sta.battery_current)));
#endif
        g_remain_capality = g_remain_capality - charge_cap_value;

        rt_kprintf("discharge g_remain_capality  = %d\n", (uint32_t)(g_remain_capality *1000));

        if (/*Battery_Sta.battery_current > BATTERY_STATE_BOUNDARY*/Battery_Sta.work_state != CHARGE_STATE)
        {
            g_state_count.charge_state_count = 0;
            g_state_count.discharge_state_count++;

            g_bms_charge_state = true;

            if (g_real_capality < g_remain_capality)
            {
                discharge_run_cap_value =  ((float)(abs(Battery_Sta.battery_current)) / TIME_CONVERSION);

#ifdef SOC_PRINTF
                uint32_t run_cap  = (uint32_t)discharge_run_cap_value;
                rt_kprintf("Battery_Sta.battery_current = %d\n", (uint32_t)Battery_Sta.battery_current);
                rt_kprintf("abs(Battery_Sta.battery_current) = %d\n", (uint32_t)(abs(Battery_Sta.battery_current)));

                rt_kprintf("discharge run_cap_value = %d\n", run_cap);

                rt_kprintf("discharge discharge_run_cap_value  = %d\n", (uint32_t)(discharge_run_cap_value *1000));
#endif

                g_remain_capality = g_remain_capality - discharge_run_cap_value;
            }

            if (g_state_count.discharge_state_count >= SOC_CAILBRATE_THRESHOLD && g_bms_discharge_state == true)
            {
                rt_kprintf("discharge eeprom save!! g_state_count.charge_state_count = %d\n", g_state_count.discharge_state_count);
                GetOcvCailbrateValue();
                //ReadSocEeprom();
                g_state_count.discharge_state_count = 0;
                g_bms_discharge_state = false;
            }
        }
#ifdef SOC_PRINTF
        rt_kprintf("discharge run!! g_state_count.charge_state_count = %d\n", g_state_count.charge_state_count);
        rt_kprintf("discharge run!! g_state_count.discharge_state_count = %d\n", g_state_count.discharge_state_count);

        rt_kprintf("discharge run!! g_bms_charge_state = %d\n", g_bms_charge_state);
        rt_kprintf("discharge run!! g_bms_discharge_state = %d\n", g_bms_discharge_state);

#endif
    }

#if 1
    if (g_remain_capality <= g_full_capality)
    {
        g_pack_state.soc = (float) (((float) (g_remain_capality * 100) / g_full_capality) + 0.5);

        rt_kprintf("g_pack_state.soc_testing  = %d\n", (uint32_t)g_pack_state.soc);

    } else {
        g_pack_state.soc = 100;
        rt_kprintf("g_pack_state.soc_full  = %d\n", (uint32_t)g_pack_state.soc);

    }
#endif
#if 0
    g_pack_state.soc = (float) (((float) (g_remain_capality * 100) / g_full_capality) + 0.5);

    if (g_pack_state.soc >= 100)
    {
        g_pack_state.soc = 100;
    }
#endif
    g_show_soc = (uint8_t) g_pack_state.soc;

    if (((Battery_Sta.error_state & (BATTERY_CELL_VOLTAGE_HIGH | BATTERY_VOLTAGE_HIGH))) /*|| g_show_soc > 100*/ || (Battery_Sta.single_cell_max_voltage >= 4300))
    {
        if (g_state_delay >= 60)
        {
            if (g_pack_state.soc > 100)
            {
                g_pack_state.soc = 100;
                g_show_soc = 100;
            }
            g_remain_capality = g_full_capality;
            g_real_capality = g_full_capality;
            g_real_soc = 0;
            WriteSocEeprom();
        }
    }

    if ((Battery_Sta.error_state & (BATTERY_CELL_VOLTAGE_LOW | BATTERY_VOLTAGE_LOW)) || (g_pack_state.soc <= -1) || (Battery_Sta.single_cell_min_voltage <= 3150))
    {
        if (g_state_delay >= 60)
        {
            g_pack_state.soc = 0;
            g_show_soc = 0;
            g_remain_capality = 0;
            g_real_capality = 0;
            g_real_soc = 0;
            WriteSocEeprom();
        }
    }

    rt_kprintf("WriteEeprom Begfor g_off_state = %d, delta_time_hours = %d,\n", g_off_state, delta_time_hours);

    if (g_off_state == 1 || (((uint32_t)delta_time_hours % 600 == 0) && (delta_time_hours > 10)))
    {
        WriteSocEeprom();
        rt_kprintf("WriteEeprom Affer g_off_state = %d, delta_time_hours = %d,\n", g_off_state,delta_time_hours);
    }
}

void CalSoh(void)
{
    static uint8_t last_work_sta = 0;
    static uint16_t start_capacity = 0;
    uint16_t soh_temp = 0;
    uint8_t current_work_sta = Battery_Sta.work_state;

    if (last_work_sta != CHARGE_STATE && current_work_sta == CHARGE_STATE)
    {
        //记录开始充电时的容量
        ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY, (uint8_t *) &start_capacity, 2);
    }

    if (last_work_sta == CHARGE_STATE && (current_work_sta != CHARGE_STATE || Battery_Sta.battery_current > -300))
    {
        //读取满充容量
        uint16_t full_capacity = 0;
        ft24c1024_Read_Random(EEP_BATTERY_FULL_CAPACITY, (uint8_t *) &full_capacity, 2);
        //读取充电结束的电量
        uint16_t end_capacity = 0;
        ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY, (uint8_t *) &end_capacity, 2);
        //读取累积电量
        uint16_t acc_capacity = 0;
        ft24c1024_Read_Random(EEP_BATTERRY_ACCUMULATE_CAPACITY, (uint8_t *) &acc_capacity, 2);

        soh_temp = acc_capacity + end_capacity - start_capacity;
        if (soh_temp >= (0.8 * full_capacity))  //
        {
            //将累积充电量刷新
            soh_temp -= 0.8 * full_capacity;
            ft24c1024_Write_Page(EEP_BATTERRY_ACCUMULATE_CAPACITY, (uint8_t *) &soh_temp, 2);

            uint16_t cycle_num = 0;
            //达到充电电量的80% ，循环次数+1
            ft24c1024_Read_Random(EEP_BATTERY_CYCLE_NUMS, (uint8_t *) &cycle_num, 2);
            cycle_num++;
            ft24c1024_Write_Page(EEP_BATTERY_CYCLE_NUMS, (uint8_t *) &cycle_num, 2);

            //读取之前soh
            uint8_t last_soh;
            ft24c1024_Read_Random(EEP_BATTERY_SOH, (uint8_t *) &last_soh, sizeof(last_soh));
            //计算当前soh
            soh_temp = (cycle_num + SOH_ATTENUATION - 1) / SOH_ATTENUATION;
            soh_temp = 100 - soh_temp;
            if (last_soh > soh_temp)
            {
                last_soh = soh_temp;
                ft24c1024_Write_Page(EEP_BATTERY_SOH, (uint8_t *) &last_soh, sizeof(last_soh));
                //
                g_pack_state.soh = soh_temp;
            }
        }
        else
        {
            //充电未满80%
            //将累积充电量刷新
            ft24c1024_Write_Page(EEP_BATTERRY_ACCUMULATE_CAPACITY, (uint8_t *) &soh_temp, 2);

        }

    }

    if (last_work_sta != Battery_Sta.work_state)
        last_work_sta = Battery_Sta.work_state;

}

void Battery_Sox(void* parameter)
{
    rt_thread_mdelay(200);

    ft24c1024_Read_Random(EEP_BATTERY_SOH, (uint8_t *) &g_pack_state.soh, 1);

    while (1)
    {
        g_loop_count++;

        if (g_loop_count < g_tolerarce_value)
        {
            ReadSocEeprom();
            rt_kprintf("Soc Bengin！！ g_loop_count = %d， g_tolerarce_value = %d, charge_state_count = %d,discharge_state_count = %d\n",
                    g_loop_count,g_tolerarce_value,g_state_count.charge_state_count,g_state_count.discharge_state_count);
#if 0
            // 读eeprom
            ft24c1024_Read_Random(EEP_BATTERY_SOC, &g_show_soc, sizeof(g_show_soc));

            uint16_t full_cap;
            ft24c1024_Read_Random(EEP_BATTERY_FULL_CAPACITY, (uint8_t *) &full_cap, sizeof(full_cap));
            g_full_capality = full_cap;

            uint16_t remain_cap;
            ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY, (uint8_t *) &remain_cap, sizeof(remain_cap));
            g_remain_capality = (float) remain_cap;

            g_pack_state.soc = (float) g_show_soc;

            if (g_show_soc == 100 && (g_full_capality >= (NOMINAL_CAPACITY * 0.8)))
            {
                g_full_capality = NOMINAL_CAPACITY;
                g_remain_capality = NOMINAL_CAPACITY;

            }
#endif
            //g_loop_count = g_loop_count + g_tolerarce_value;
            g_state_count.charge_state_count = 0;
            g_state_count.discharge_state_count = 0;
        }

        if (g_loop_count > (SOC_CAILBRATE_THRESHOLD + g_tolerarce_value))
        {
            GetOcvCailbrateValue();
        }

        SocUpdate();
        CalSoh();

#ifdef SOC_PRINTF
        uint32_t remain_capality = (uint32_t)g_remain_capality;
        uint32_t full_capality = (uint32_t)g_full_capality;
        uint32_t real_capality = (uint32_t)g_real_capality;
        rt_kprintf("g_pack_state.soc = %d\n", (uint8_t)g_pack_state.soc);
        rt_kprintf("g_show_soc = %d\n", g_show_soc);
        rt_kprintf("g_real_soc = %d\n", g_real_soc);

        rt_kprintf("g_full_capality = %d\n", full_capality);
        rt_kprintf("g_remain_capalityc = %d\n", remain_capality);
        rt_kprintf("g_real_capality = %d\n", real_capality);

        rt_kprintf("g_pack_state.soh = %d\n", (uint8_t)g_pack_state.soh);

        rt_kprintf("g_loop_count = %d\n", (uint32_t)g_loop_count);

#endif
        rt_thread_delay(1000);
    }

}

