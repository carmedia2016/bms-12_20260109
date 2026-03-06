/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-05     ep       the first version
 */

#include "USART2.h"


#define SAMPLE_UART_NAME "uart2"    /* 需要操作的设备名称 */
//rt_device_t serial;                 /* 设备句柄 */
#define BSP_UART1_RX_BUFSIZE  128

/* 串口接收消息结构 */
struct rx_msg
{
    rt_device_t dev;
    rt_size_t size;
};
/* 串口设备句柄 */
static rt_device_t serial;
/* 消息队列控制块 */
static struct rt_messagequeue rx_mq;

/* 接收数据回调函数 */
static rt_err_t uart_input(rt_device_t dev, rt_size_t size)
{
    struct rx_msg msg;
    rt_err_t result;
    msg.dev = dev;
    msg.size = size;

    result = rt_mq_send(&rx_mq, &msg, sizeof(msg));
    if (result == -RT_EFULL)
    {
        /* 消息队列满 */
        rt_kprintf("message queue full！\n");
    }
    return result;
}

static void serial_thread_entry(void *parameter)
{
    struct rx_msg msg;
    rt_err_t result;
    rt_uint32_t rx_length;
    static char rx_buffer[BSP_UART1_RX_BUFSIZE + 1];

    while (1)
    {
        rt_memset(&msg, 0, sizeof(msg));
        /* 从消息队列中读取消息 */
        result = rt_mq_recv(&rx_mq, &msg, sizeof(msg), RT_WAITING_FOREVER);
        if (result > 0)
        {
            /* 从串口读取数据 */
            rx_length = rt_device_read(msg.dev, 0, rx_buffer, msg.size);
            rx_buffer[rx_length] = '\0';
            /* 通过串口设备 serial 输出读取到的消息 */
            rt_device_write(serial, 0, rx_buffer, rx_length);
            /* 打印数据 */
            rt_kprintf("%s\n",rx_buffer);
        }
    }
}


static int uart_dma_sample(int argc, char *argv[])
{
    rt_err_t ret = RT_EOK;
    char uart_name[RT_NAME_MAX];
    static char msg_pool[256];
    char str[] = "hello RT-Thread!\r\n";

    if (argc == 2)
    {
        rt_strncpy(uart_name, argv[1], RT_NAME_MAX);
    }
    else
    {
        rt_strncpy(uart_name, SAMPLE_UART_NAME, RT_NAME_MAX);
    }

    /* 查找串口设备 */
    serial = rt_device_find(uart_name);
    if (!serial)
    {
        rt_kprintf("find %s failed!\n", uart_name);
        return RT_ERROR;
    }

    /* 初始化消息队列 */
    rt_mq_init(&rx_mq, "rx_mq",
               msg_pool,                 /* 存放消息的缓冲区 */
               sizeof(struct rx_msg),    /* 一条消息的最大长度 */
               sizeof(msg_pool),         /* 存放消息的缓冲区大小 */
               RT_IPC_FLAG_FIFO);        /* 如果有多个线程等待，按照先来先得到的方法分配消息 */

    /* 以 DMA 接收及轮询发送方式打开串口设备 */
    rt_device_open(serial,  RT_DEVICE_FLAG_ACTIVATED );
    /* 设置接收回调函数 */
    rt_device_set_rx_indicate(serial, uart_input);
    /* 发送字符串 */
    rt_device_write(serial, 0, str, (sizeof(str) - 1));

    /* 创建 serial 线程 */
    rt_thread_t thread = rt_thread_create("serial", serial_thread_entry, RT_NULL, 1024, 25, 10);
    /* 创建成功则启动线程 */
    if (thread != RT_NULL)
    {
        rt_thread_startup(thread);
    }
    else
    {
        ret = RT_ERROR;
    }

    return ret;
}
/* 导出到 msh 命令列表中 */
MSH_CMD_EXPORT(uart_dma_sample, uart device dma sample);




















































void usart2_init(void)
{
    char hello_str[] = "Hello, RT-Thread!\r\n";
    rt_device_t uart_dec =rt_device_find("uart2");
    if (uart_dec == RT_NULL)
        rt_kprintf("can't find %s device!\n", "uart2");
    else
        rt_kprintf("find %s device success!\n", "uart2");

    struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT; /* 获取默认配置 */
    config.baud_rate = BAUD_RATE_115200;  /* 修改波特率为115200 */
    config.data_bits = DATA_BITS_8;     /* 数据位8 */
    config.stop_bits = STOP_BITS_1;     /* 停止位1 */
    config.bufsz = 128;                 /* 修改接收缓冲区大小为128 */
    config.parity = PARITY_NONE;        /* 无校验 */

    /* 配置串口设备参数 */
    rt_device_control(uart_dec, RT_DEVICE_CTRL_CONFIG, &config);

    /* 以中断接收及轮询发送模式打开串口设备 */
    rt_err_t ret = rt_device_open(uart_dec, RT_DEVICE_FLAG_WRONLY);
    if (ret != RT_EOK)
    {
        rt_kprintf("open device failed\r\n");
        //return -RT_ERROR;
    }

    rt_size_t send_len = rt_device_write(uart_dec, 0, hello_str, rt_strlen(hello_str));
    if (send_len != rt_strlen(hello_str))
    {
        rt_kprintf("send data failed\r\n");
    }
    else
    {
        rt_kprintf("send data success\r\n");
    }
    /* 4. 关闭设备（如果后续不再使用） */
    rt_device_close(uart_dec);
}














