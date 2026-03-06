/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-21     ep       the first version
 */
#include "usart1.h"


#define SAMPLE_UART_NAME "uart1"    /* 需要操作的设备名称 */
//rt_device_t serial;                 /* 设备句柄 */
#define BSP_UART1_RX_BUFSIZE  128

static struct rt_semaphore rx_sem;
static rt_device_t serial;                /* 串口设备句柄 */
struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT;  /* 初始化配置参数 */

#if defined(RT_USING_DEVICE) && defined(RT_USING_CONSOLE)
extern rt_device_t _console_device;
#endif

/* 接收回调函数 */
static rt_err_t uart_rx_indicate(rt_device_t dev, rt_size_t size) {
    rt_sem_release(&rx_sem); /* 释放信号量 */
    return RT_EOK;
}

static void uart_read_thread_entry(void *parameter) {
    char ch;
    while (1) {
        rt_sem_take(&rx_sem, RT_WAITING_FOREVER); /* 等待信号量 */
        rt_device_read(serial, 0, &ch, 1); /* 每次读取1字节 */
        rt_kprintf("Received: %c\n", ch);

        /*
        if (ch == EVENT_INFO_LOAD_DOWN_COMMAND) {
            record_state =1;
            //rt_kprintf("start event reading \n", ch);
        } else {

        }
        */
    }
}


int uart_init(void) {
    serial = rt_device_find(SAMPLE_UART_NAME);
    if (!serial) {
        rt_kprintf("Find UART failed!\n");
        return RT_ERROR;
    }

    /* step2：修改串口配置参数 */
    config.baud_rate = BAUD_RATE_115200;        //修改波特率为 9600
    config.data_bits = DATA_BITS_8;           //数据位 8
    config.stop_bits = STOP_BITS_1;           //停止位 1
    config.bufsz     = 1024;                   //修改缓冲区 buff size 为 128
    config.parity    = PARITY_NONE;           //无奇偶校验位

    /* step3：控制串口设备。通过控制接口传入命令控制字，与控制参数 */
    rt_device_control(serial, RT_DEVICE_CTRL_CONFIG, &config);
    /* 初始化信号量 */
    rt_sem_init(&rx_sem, "rx_sem", 0, RT_IPC_FLAG_FIFO);
    /* 以中断接收及轮询发送模式打开串口设备 */
    rt_device_open(serial, RT_DEVICE_FLAG_INT_RX );//|RT_DEVICE_FLAG_DMA_TX
    /* 设置接收回调函数 */
    rt_device_set_rx_indicate(serial, uart_rx_indicate);

    rt_thread_t thread = rt_thread_create("uart4", uart_read_thread_entry, RT_NULL, 1024, 25, 4);
    if (thread) rt_thread_startup(thread);

    //rt_device_write(serial, 0, &ch, 1);

    return RT_EOK;
}

void log_kprintf(const char *fmt, ...)
{
    va_list args;
    rt_size_t length;
    static char rt_log_buf[RT_CONSOLEBUF_SIZE];

    va_start(args, fmt);
    /* the return value of vsnprintf is the number of bytes that would be
     * written to buffer had if the size of the buffer been sufficiently
     * large excluding the terminating null byte. If the output string
     * would be larger than the rt_log_buf, we have to adjust the output
     * length. */
    length = rt_vsnprintf(rt_log_buf, sizeof(rt_log_buf) - 1, fmt, args);
    if (length > RT_CONSOLEBUF_SIZE - 1)
        length = RT_CONSOLEBUF_SIZE - 1;
#ifdef RT_USING_DEVICE
    if (_console_device == RT_NULL)
    {
        rt_hw_console_output(rt_log_buf);
    }
    else
    {
        rt_uint16_t old_flag = _console_device->open_flag;

        _console_device->open_flag |= RT_DEVICE_FLAG_STREAM;
        rt_device_write(_console_device, 0, rt_log_buf, length);
        _console_device->open_flag = old_flag;
    }
#else
    rt_hw_console_output(rt_log_buf);
#endif
    va_end(args);
}







