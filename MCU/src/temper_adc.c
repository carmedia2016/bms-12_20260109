/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-08     ep       the first version
 */
#include "temper_adc.h"
#include "math.h"
#include <stdio.h>
#define ADC_CONVERTED_CHANNEL_NUM 3 // 假设扫描3个通道
uint16_t adc_converted_values[ADC_CONVERTED_CHANNEL_NUM]; // ADC结果数组

static rt_mutex_t adc_mutex = RT_NULL;
//float ntc1_temperature =0;
//float ntc2_temperature =0;
//float ntc3_temperature =0;

int NTC3950_100K[171]={
6059060,5648680,5275800,4935020,4621990,4333220,4065840,3817520,3586310,3370600,
3169000,2980330,2803600,2637910,2482470,2336580,2199620,2071020,1950230,1836790,
1730230,1630150,1536140,1447840,1364900,1287000,1213820,1145090,1080530,1019890,
962912,909379,859074,811797,767359,725581,686296,649348,614590,581883,
551100,522117,494824,469113,444886,422050,400518,380209,361048,342963,
326560,309764,294529,280131,266520,253647,241470,229946,219036,208706,
198920,189647,180857,172523,164618,157118,150000,143243,136827,130731,
124940,119435,114202,109225,104491,100000,95699,91617,87731,84028,
80501,77140,73936,70881,67968,65188,62537,60006,57590,55283,
53080,50976,48965,47044,45207,43451,41771,40165,38628,37157,
35750,34402,33112,31876,30692,29558,28471,27429,26430,25472,
24554,23672,22827,22016,21237,20489,19771,19082,18420,17784,
17172,16585,16020,15477,14955,14453,13970,13505,13058,12628,
12213,11815,11431,11061,10705,10362,10031,9712,9405,9110,
8824,8549,8284,8028,7782,7544,7314,7093,6879,6673,
6474,6281,6096,5916,5743,5576,5415,5259,5108,4963,
4822,4687,4555,4428,4306,4187,4073,3962,3855,3751,
3651,
};
// 函数：将temp_ad转换为温度值，精确到0.1℃
float ad_to_temperature(int temp_ad) {
    int i;
    // 找到temp_ad在ad_table中的位置
    for (i = 0; i < 171; i++) {
        if (temp_ad >= NTC3950_100K[i + 1]) {
            break;
        }
    }
    // 线性插值计算温度值(-50)
    float temp = i + (float)(temp_ad - NTC3950_100K[i]) / (NTC3950_100K[i + 1] - NTC3950_100K[i]);
    return temp;
}

#define  R1  100000
#define  B1  3950
#define  R0  100000
#define  T0  (25+273.15)

float cal_NTC_temperature(uint16_t ad_value)
{
    if(ad_value >= 4000)
        return 300.0;
    else if(ad_value <= 100)
        return -300.0;

    float V_adc = (float)ad_value/4096 *3.3;
    float Resistor = R1 * V_adc/(3.3 - V_adc);
    float log_value = log(Resistor/R0);
    float value_temp =  (1000.0/B1) *log_value ;
    float temperature=
            (1000.0)/((1000.0)/T0+ value_temp) - 273.15;

    /*
           float value_temp = (10000/B1) *log_value ;
           float temperature=
           10000.0/(10000/T0+ value_temp) - 273.15;
     * */

    return temperature;
}


int8_t   ntc_100k_temp[]=  { -30,   -25,   -23,   -20,      -18,    -15,    -10 ,   -5,     -3,    0,      3,       5,     10,    20,  25,   30,   40,    50,   55,      58,   60,     63,    65,     70,     80,     90,    100};
float ntc_100k_resist[]={1730.230, 1287, 1145.09,962.912, 859.074,725.581 ,551.1, 422.05, 380.209,326.56, 280.131,253.647,198.92,124.94,100,80.501,53.08, 35.75,29.558, 26.43, 24.554, 22.016,20.489, 17.172,  12.213, 8.824, 6.474};

//
float Ntc_temperature_Table(int ad_value) {
    int i;
    int table_size = sizeof(ntc_100k_temp) / sizeof(ntc_100k_temp[0]);

    float V_adc = (float)ad_value/4096 *3.3;
    float resistance = R1 * V_adc/(3.3 - V_adc)/1000.0;

    // 检查边界条件
    if (resistance >= ntc_100k_resist[0]) {
        return ntc_100k_temp[0]; // 超过上限，返回最低温度
    }
    if (resistance <= ntc_100k_resist[table_size - 1]) {
        return ntc_100k_temp[table_size - 1]; // 超过下限，返回最高温度
    }

    // 查找阻值所在的区间
    for (i = 0; i < table_size - 1; i++) {
        if (resistance <= ntc_100k_resist[i] && resistance >= ntc_100k_resist[i + 1]) {
            // 线性插值计算温度
            float temp_range = ntc_100k_temp[i + 1] - ntc_100k_temp[i];
            float resist_range = ntc_100k_resist[i] - ntc_100k_resist[i + 1];
            float ratio = (ntc_100k_resist[i] - resistance) / resist_range;

            return ntc_100k_temp[i] + ratio * temp_range;
        }
    }

    return -999.0; // 默认返回值
}


void adc_app(void* parameter){

//    rt_uint32_t  resistance1,resistance2,resistance3;
    rt_kprintf("adc_entry \n");
    uint8_t time_adc=0;

    adc_mutex = rt_mutex_create("adc_mutex", RT_IPC_FLAG_PRIO);

    while(1)
    {
        if (rt_mutex_take(adc_mutex, rt_tick_from_millisecond(200)) == RT_EOK) {
            for (int var = 0; var < ADC_CONVERTED_CHANNEL_NUM; ++var) {
                HAL_ADC_Start(&hadc1);
                // 等待转换完成，超时时间设为10ms
                if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
                {
                    // 读取转换值（12位分辨率下为0-4095）
                     adc_converted_values[var] = HAL_ADC_GetValue(&hadc1);
                    // ... 处理adcValue，例如转换为电压
                }

            }
            HAL_ADC_Stop(&hadc1); // 停止ADC


            rt_mutex_release(adc_mutex);
        }

        Battery_Sta.ntc1 = Ntc_temperature_Table (adc_converted_values[0]);
        Battery_Sta.ntc2 = Ntc_temperature_Table (adc_converted_values[1]);
        Battery_Sta.ntc3 = Ntc_temperature_Table (adc_converted_values[2]);



//        resistance1 = adc_converted_values[0]*300000/(4096-adc_converted_values[0]);
//        resistance2 = adc_converted_values[1]*300000/(4096-adc_converted_values[1]);
//        resistance3 = adc_converted_values[2]*300000/(4096-adc_converted_values[2]);
        ;
        time_adc++;
        if(time_adc >= 25)
        {
           rt_kprintf("NTC1: %d,NTC2: %d,NTC3: %d\n",adc_converted_values[0],adc_converted_values[1],adc_converted_values[2]);
           rt_kprintf("NTC1: %d,NTC2: %d,NTC3: %d\n", (int)(Battery_Sta.ntc1*100),(int)(Battery_Sta.ntc2*100 ),(int)(Battery_Sta.ntc3*100 ));
           time_adc=0;
        }

        rt_thread_mdelay(200);

    }

}



/**
 * @brief 获取三个温度中的最大值
 */
static float get_max_temp(BATTERY_INFO Battery_state) {
    float max = Battery_state.ntc1;
    if (Battery_state.ntc2 > max) max = Battery_state.ntc2;
    if (Battery_state.ntc3 > max) max = Battery_state.ntc3;
    return max;
}

/**
 * @brief 获取三个温度中的最小值
 */
static float get_min_temp(BATTERY_INFO Battery_state) {
    float min = Battery_state.ntc1;;
    if (Battery_state.ntc2 < min) min = Battery_state.ntc2;
    if (Battery_state.ntc3 < min) min = Battery_state.ntc3;
    return min;
}


 float ShowBatteryTemperature(BATTERY_INFO Battery_state)
{
    //充放电过温
    float max_temp = get_max_temp(Battery_state);
    float min_temp =  get_min_temp(Battery_state);
    if(Battery_state.error_state & ( BATTERY_CHARGE_TEMPERATURE_HIGH_WARN  | BATTERY_DISCHARGE_TEMPER_HIGH_WARN))
    {
         return max_temp;
    }
    //充放电欠温
    if(Battery_state.error_state & ( BATTERY_DISCHARGE_TEMPER_LOW_WARN | BATTERY_CHARGE_TEMPERATURE_LOW_WARN ))
    {
       return min_temp;
    }

    if(max_temp < 10)
    {
        return min_temp;
    }
    else
    {
        return max_temp;
    }

    return max_temp;
}










