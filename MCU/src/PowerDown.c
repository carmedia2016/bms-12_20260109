/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-22     ep       the first version
 */
#include "PowerDown.h"

extern rt_thread_t adc_th;//adc
extern rt_thread_t bq76940_th; //AFE
extern rt_thread_t can_th;//can
extern rt_thread_t state_scan_th;
extern rt_thread_t flash_th;
extern rt_thread_t uart2_th;
extern rt_thread_t oled_th;
extern rt_thread_t soc_th;


rt_device_t hw_dev = RT_NULL;   /* 定时器设备句柄 */
rt_hwtimerval_t timeout_s;      /* 定时器超时值 */

//static void smart_compensate_ticks(uint32_t slept_ms);


//static rt_sem_t wakeup_sem;
//中断回调函数
static void MCU_IRQ_WAKE(void *args)
{
        rt_kprintf("IRQ_WAKE!\n");

        rt_device_read(hw_dev, 0, &timeout_s, sizeof(timeout_s));
        rt_kprintf("Read: Sec = %d, Usec = %d\n", timeout_s.sec, timeout_s.usec);
        // 释放信号量唤醒测试线程
            //rt_sem_release(wakeup_sem);
}


//低功耗中断设置
void PMWakeUpIrqEnable()
{
    /* 按键0引脚为输入模式 */
    //rt_pin_mode(MCU_IRQ_WAKE_PIN, PIN_MODE_INPUT_PULLDOWN);
    /* 绑定中断，下降沿模式*/
    rt_pin_attach_irq(KEY_PIN, PIN_IRQ_MODE_FALLING, MCU_IRQ_WAKE, RT_NULL);

    rt_pin_attach_irq(DISCHARGE_WAKE_PIN, PIN_IRQ_MODE_FALLING, MCU_IRQ_WAKE, RT_NULL);

    rt_pin_attach_irq(CHARGE_WAKE_PIN, PIN_IRQ_MODE_FALLING, MCU_IRQ_WAKE, RT_NULL);
    /* 使能中断 */
    rt_pin_irq_enable(KEY_PIN, PIN_IRQ_ENABLE);
    rt_pin_irq_enable(CHARGE_WAKE_PIN, PIN_IRQ_ENABLE);
    rt_pin_irq_enable(DISCHARGE_WAKE_PIN, PIN_IRQ_ENABLE);

}

//中断失能
void PMWakeUpIrqDisable()
{
    rt_pin_detach_irq(KEY_PIN);
    rt_pin_detach_irq(CHARGE_WAKE_PIN);
    rt_pin_detach_irq(DISCHARGE_WAKE_PIN);

    rt_pin_irq_enable(KEY_PIN, PIN_IRQ_DISABLE);
    rt_pin_irq_enable(CHARGE_WAKE_PIN, PIN_IRQ_DISABLE);
    rt_pin_irq_enable(DISCHARGE_WAKE_PIN, PIN_IRQ_DISABLE);
}







#if 0

/* 安全的SLEEP模式进入函数 */
void enter_sleep_mode_safe()
{
    uint32_t sleep_end_us =0;
    rt_thread_mdelay(5000);

    rt_kprintf("[Sleep] getinto sleep mode...\r\n");


    // 1. 记录睡眠开始时间
    hwtimer_sample();

    PMWakeUpIrqEnable();

    // 2. 禁用SysTick中断（防止周期性唤醒）
    uint32_t systick_backup = SysTick->CTRL;
    SysTick->CTRL=0;
    //SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    // 3. 关闭不必要的外设以降低功耗（SLEEP模式可保持外设运行）
    //OLED_RES_Clr(); // 如果OLED在睡眠时不需要显示
    // 可以关闭其他不必要的外设时钟

    // 4. 进入SLEEP模式（外设时钟保持运行）
    rt_thread_mdelay(100);
        // 无限睡眠：等待中断唤醒
    HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);


    // 5. 唤醒后恢复
   SysTick->CTRL = systick_backup; // 恢复SysTick

    // 6. 计算实际睡眠时间
    rt_device_read(hw_dev, 0, &timeout_s, sizeof(timeout_s));
    sleep_end_us = timeout_s.sec *1000000 +timeout_s.usec;
    if (sleep_end_us != 0 && sleep_end_us <= (600000000 - 1) )
    {

    } else {
        // 处理32位计数器溢出
        sleep_end_us = (600000000 -1 - sleep_end_us);
    }

    // 7. 补偿RT-Thread的tick
    smart_compensate_ticks(sleep_end_us / 1000); // 转换为ms

    // 8. 恢复外设
     //OLED_RES_Set();
    PMWakeUpIrqDisable();


}


/* 精确补偿tick */
/**
 * 智能混合补偿方案
 * - 小量补偿：循环调用rt_tick_increase()
 * - 大量补偿：直接增加rt_tick，然后补充检查
 */
static void smart_compensate_ticks(uint32_t slept_ms)
{
    if (slept_ms == 0) return;

    uint32_t ticks_to_compensate = slept_ms * RT_TICK_PER_SECOND / 1000;
    if (ticks_to_compensate == 0) ticks_to_compensate = 1;

    rt_kprintf("[Sleep] compensate if %lu ticks (%.1f秒)...\n",
               ticks_to_compensate, slept_ms / 1000.0);

    // 将大量补偿分块处理，避免长时间阻塞
    #define BLOCK_SIZE 50

    uint32_t full_blocks = ticks_to_compensate / BLOCK_SIZE;
    uint32_t remainder = ticks_to_compensate % BLOCK_SIZE;

    // 处理完整块
    for (uint32_t block = 0; block < full_blocks; block++) {
        for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
            rt_tick_increase();
        }

        // 每处理10个块（500个tick）让出CPU一次
        if (block > 0 && block % 10 == 0) {
            rt_thread_yield();
        }
    }

    // 处理剩余的tick
    for (uint32_t i = 0; i < remainder; i++) {
        rt_tick_increase();
    }

    rt_kprintf("[Sleep] tick compensate complete, current tick is: %lu\n", rt_tick_get());
}

#endif





/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
///
///
///
///
/// 定时器


/* 定时器超时回调函数 */
static rt_err_t Tim2TimeOutCallBack(rt_device_t dev, rt_size_t size)
{
    rt_kprintf("this is hwtimer timeout callback fucntion!\n");
    //rt_kprintf("tick is :%d !\n", rt_tick_get());
    rt_device_read(hw_dev, 0, &timeout_s, sizeof(timeout_s));
    rt_kprintf("Read: Sec = %d, Usec = %d\n", timeout_s.sec, timeout_s.usec);
    rt_thread_resume(soc_th);
    rt_thread_resume(bq76940_th);
    rt_thread_resume(can_th);
    rt_thread_resume(state_scan_th);
    rt_thread_resume(flash_th);
    rt_thread_resume(uart2_th);
    rt_thread_resume(oled_th);
    rt_thread_resume(adc_th);
    return 0;
}



int hwtimer_sample(void)
{
    rt_err_t ret = RT_EOK;
    MX_TIM2_Init();

    rt_hwtimer_mode_t mode;         /* 定时器模式 */
    rt_uint32_t freq = 1000;               /* 计数频率 */

    /* 查找定时器设备 */
    hw_dev = rt_device_find(HWTIMER_DEV_NAME);
    if (hw_dev == RT_NULL)
    {
        rt_kprintf("hwtimer run failed! can't find %s device!\n", HWTIMER_DEV_NAME);
        return RT_ERROR;
    }

    /* 以读写方式打开设备 */
    ret = rt_device_open(hw_dev, RT_DEVICE_OFLAG_RDWR);
    if (ret != RT_EOK)
    {
        rt_kprintf("open %s device failed!\n", HWTIMER_DEV_NAME);
        return ret;
    }

    /* 设置超时回调函数 */
    rt_device_set_rx_indicate(hw_dev, Tim2TimeOutCallBack);

    /* 设置计数频率(若未设置该项，默认为1Mhz 或 支持的最小计数频率) */
    rt_device_control(hw_dev, HWTIMER_CTRL_FREQ_SET, &freq);
    /* 设置模式为一次性（若未设置，默认是HWTIMER_MODE_ONESHOT）*/
    mode = HWTIMER_MODE_ONESHOT;
    ret = rt_device_control(hw_dev, HWTIMER_CTRL_MODE_SET, &mode);
    if (ret != RT_EOK)
    {
        rt_kprintf("set mode failed! ret is :%d\n", ret);
        return ret;
    }

    /* 设置定时器超时值为5s并启动定时器 */
    timeout_s.sec = 10;      /* 秒 */
    timeout_s.usec = 0;     /* 微秒 */
    if (rt_device_write(hw_dev, 0, &timeout_s, sizeof(timeout_s)) != sizeof(timeout_s))
    {
        rt_kprintf("set timeout value failed\n");
        return RT_ERROR;
    }

    /*
    // 延时3500ms
    rt_thread_mdelay(3500);

    //读取定时器当前值 /
    rt_device_read(hw_dev, 0, &timeout_s, sizeof(timeout_s));
    rt_kprintf("Read: Sec = %d, Usec = %d\n", timeout_s.sec, timeout_s.usec);
*/
    return ret;
}













