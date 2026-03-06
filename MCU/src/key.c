/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-25     ep       the first version
 */

#include "key.h"


extern uint8_t power_sta;
static void button_0_state(flex_button_t *btn);
static uint8_t button_key0_read(void);

uint8_t g_off_state = 0;
extern uint8_t init_clear_sta ;

/* 假设有1个按键 */
static flex_button_t user_button[USER_BUTTON_MAX];

static void user_button_init(void)
{
    int i;

    /* 初始化按键数据结构 */
    rt_memset(&user_button[0], 0x0, sizeof(user_button));
    user_button[USER_BUTTON_0].usr_button_read = button_key0_read;
    user_button[USER_BUTTON_0].cb = (flex_button_response_callback)button_0_state;

    /* 初始化按键GPIO引脚，以RT-Thread的PIN设备为例 */
    rt_pin_mode(PIN_KEY0, PIN_MODE_INPUT);


    /* 核心的按键配置
     * pressed_logic_level，设置按键按下的逻辑电平
     * click_start_tick，设置触发按键按下事件的起始 tick（用于消抖）
     * short_press_start_tick，设置短按事件触发的起始 tick
     * long_press_start_tick，设置长按事件触发的起始 tick
     * long_hold_start_tick，设置长按保持事件触发的起始 tick
     */
    for (i = 0; i < USER_BUTTON_MAX; i ++)
    {
        user_button[i].pressed_logic_level = 0;
        user_button[i].click_start_tick = 30;
        user_button[i].short_press_start_tick = 100;
        user_button[i].long_press_start_tick = 200;
        user_button[i].long_hold_start_tick = 300;

        flex_button_register(&user_button[i]);
    }
}

static void button_0_state(flex_button_t *btn)
{
    rt_kprintf("btn_0_cb\n");

    switch (btn->event)
    {
        case FLEX_BTN_PRESS_DOWN:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_DOWN]\n");
            init_clear_sta =1;
            break;
        case FLEX_BTN_PRESS_CLICK:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_CLICK]\n");

            if(Battery_Sta.work_state == STANDARD_STATE ||    //标准状态 或者  充放电状态 但是电流小于100mA
              ((Battery_Sta.work_state == CHARGE_STATE  || Battery_Sta.work_state == DISCHARGE_STATE) &&
                Battery_Sta.battery_current <= 100 && Battery_Sta.battery_current >= -100))
                g_off_state = 1;
                BEEP_OFF;    // 短按键时，把蜂鸣器关闭掉  20260113
            break;
        case FLEX_BTN_PRESS_DOUBLE_CLICK:


            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_DOUBLE_CLICK]\n");
            break;
        case FLEX_BTN_PRESS_SHORT_START:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_SHORT_START]\n");

            if(Battery_Sta.work_state == INIT_STATE)
            {
                Battery_Sta.work_state = STANDARD_STATE;
            }

            if(g_off_state == 1 )//&& Battery_Sta.work_state == STANDARD_STATE
            {
                Battery_Sta.work_state = INIT_STATE;
                Charge_Mos_Off();
                Discharge_Mos_Off();
                //BMS_OFF;
                BmsSystemShutdown();
                g_off_state = 0;
                power_sta = 0;
            }
            break;
        case FLEX_BTN_PRESS_SHORT_UP:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_SHORT_UP]\n");
            break;
        case FLEX_BTN_PRESS_LONG_START:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_LONG_START]\n");
            break;
        case FLEX_BTN_PRESS_LONG_UP:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_LONG_UP]\n");

            break;
        case FLEX_BTN_PRESS_LONG_HOLD:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_LONG_HOLD]\n");
            break;
        case FLEX_BTN_PRESS_LONG_HOLD_UP:
            rt_kprintf("btn_0_cb [FLEX_BTN_PRESS_LONG_HOLD_UP]\n");
            break;
    }
}


static uint8_t button_key0_read(void)
{
    return rt_pin_read(PIN_KEY0);
}

static void button_scan_entry(void *parameter)
{

    static uint16_t key_timeout = 0;

    while (1)
    {
        flex_button_scan(); // 执行按键扫描
        rt_thread_mdelay(10); // 建议扫描间隔为10-20ms[citation:3][citation:4]



        if (g_off_state == 1)  //按键按下 后3s内无动作
        {
            key_timeout ++;
            if(key_timeout >= 30*10) //3s
            {
                g_off_state = 0;
                key_timeout=0;
            }
        }
        else if(key_timeout !=0)
            key_timeout =0;

    }
}

int flex_button_main(void)
{
    rt_thread_t tid;

    user_button_init(); // 初始化按键

    /* 创建按键扫描线程 */
    tid = rt_thread_create("flex_btn",
                          button_scan_entry,
                          RT_NULL,
                          1024,
                          10,
                          10);
    if (tid != RT_NULL)
    {
        rt_thread_startup(tid);
    }

    return 0;
}

/* 可以使用 RT-Thread 的自动初始化机制 */
INIT_APP_EXPORT(flex_button_main);


