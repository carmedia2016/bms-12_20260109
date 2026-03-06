/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-08-13     RT-Thread    first version
 */

//cubeMX 头文件
#include "main.h"
#include "adc.h"
#include "can.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

#include "bq76940.h"
#include "ft24c1024.h"
#include "USART2.h"
#include "temper_adc.h"
#include "oled.h"
#include "battery.h"
#include "VG6328A.h"
#include "mcu_can.h"
#include "flash.h"
#include "soc.h"
#include "log.h"
#include "tim.h"
#include <rtthread.h>


#include "PowerDown.h"
#include "skyrc_bms.h"

#define DBG_TAG "main"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

extern float  g_full_capality;
rt_thread_t adc_th;//adc
rt_thread_t bq76940_th; //AFE
rt_thread_t can_th;//can
rt_thread_t state_scan_th;
rt_thread_t flash_th;
rt_thread_t uart2_th;
rt_thread_t oled_th;
rt_thread_t soc_th;

extern float_t g_remain_capality;
extern BatteryPackState g_pack_state;

int main(void)
{
     HAL_Init();
//    SystemClock_Config();
    MX_GPIO_Init();
    MX_CAN_Init();
    //MX_USART1_UART_Init();
    //MX_I2C2_Init();
    MX_ADC1_Init();
    //MX_I2C1_Init();
    MX_SPI1_Init();
    MX_SPI2_Init();
    MX_USART2_UART_Init();

    system_Init();
    //VG6328A_Init();

    rt_kprintf("Hello RT-Thread!g\n");
    g_full_capality = NOMINAL_CAPACITY;
    //uint8_t tempp[4]={0x01,0x02,0x03,0x04};
    //uint8_t tempp1[4]={0};
    //ft24c1024_Read_Random(0x20,tempp1,4);
    //ft24c1024_Write_Page(0x20,tempp,4);
    //ft24c1024_Read_Random(0x20,tempp1,4);

    //

    //电压，电流，温度采样
/**/
    adc_th = rt_thread_create("ADC", adc_app, RT_NULL, 2048, 24, 5);
    if (adc_th != RT_NULL)  rt_thread_startup(adc_th);

    //读取cell电压，总电压
    bq76940_th = rt_thread_create("i2c1",BQ76940_Read , RT_NULL, 2048, 24, 5);
    if (bq76940_th != RT_NULL)  rt_thread_startup(bq76940_th);

    soc_th = rt_thread_create("SOX",Battery_Sox , RT_NULL, 2048, 26, 5);
    if (soc_th != RT_NULL)  rt_thread_startup(soc_th);

    can_th =rt_thread_create("can1", BMS_entry, RT_NULL, 2048, 24, 5);
    if (can_th != RT_NULL)  rt_thread_startup(can_th);

    flash_th = rt_thread_create("flash",log_record , RT_NULL, 3072, 24, 5);//flash_entry
    if (flash_th != RT_NULL)  rt_thread_startup(flash_th);
/**/
    uart2_th = rt_thread_create("Blueteeth", uart_test_thread_entry, RT_NULL, 4096, 26, 5);
    if (uart2_th != RT_NULL)  rt_thread_startup(uart2_th);

    state_scan_th = rt_thread_create("state",Work_State , RT_NULL, 2048, 25, 5);
    if (state_scan_th != RT_NULL)  rt_thread_startup(state_scan_th);

    oled_th = rt_thread_create("SHOW", Show_oled, RT_NULL, 2048, 26, 5);
    if (oled_th != RT_NULL)  rt_thread_startup(oled_th);

    //enter_sleep_mode_safe();

    //hwtimer_sample();
uint8_t dawd[]={0x25,0x30,0x0e,0x32,0x10,0x50,0x08,0x02,0x03,0x00,0x02,0x00,0xF8,0x0C,0x16,0x0d,0x52,0x03,0xee,0x02};


while (1)
    {
        rt_thread_mdelay(10000);
        uart_send((char *)dawd,sizeof(dawd));


#if 0
        adwfqwdqaa();
        static uint32_t add1=0x00;
        ft24c1024_Read_Random(add1,tempp1,4);
        ft24c1024_Write_Page(add1,tempp,4);
        ft24c1024_Read_Random(add1,tempp1,4);
        add1+=4;
        if(add1 > 0x7fff)
        {
            add1=0;
        }

#else

#endif

    }

    return RT_EOK;
}
