/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-14     ep       the first version
 */

#include "VG6328A.h"


extern BatteryPackState g_pack_state;

rt_uint8_t uart_rt_flag=0;
uint8_t usart_Tx_buff[512] ={0};

/* 串口配置 */
#define BLUETEETH_UART_NAME    "uart2"      /* 串口设备名称 */
#define UART2_BAUD_RATE      115200       /* 波特率 */
#define UART2_BUFFER_SIZE    128          /* 接收缓冲区大小 */
#define SEND_DATA           "Hello, RT-Thread UART!\r\n"

static rt_device_t uart2_serial;               /* 串口设备句柄 */
static struct rt_semaphore uart2_rx_sem;       /* 接收信号量 */
char uart_rx_buffer[UART2_BUFFER_SIZE]; /* 接收缓冲区 */
//static rt_size_t rx_length = 0;          /* 接收数据长度 */

/* 串口接收回调函数 */
static rt_err_t uart2_receive_callback(rt_device_t dev, rt_size_t size)
{
    /* 当接收到数据时，释放信号量通知接收线程 */
    rt_sem_release(&uart2_rx_sem);
    return RT_EOK;
}



uint8_t VG6328A_Init(void)
{

#if 0
    uart_strcpy((char *)usart_Tx_buff,(const char *)READ_SPGN,(uint16_t)sizeof(READ_SPGN)-1);

    HAL_UART_Transmit(&huart2,usart_Tx_buff,strlen((const char *)usart_Tx_buff),100);

    memset(usart_Tx_buff,0,512);
    uart_strcpy((char *)usart_Tx_buff,(const char *)READ_SPGN,(uint16_t)sizeof(READ_SPGN)-1);
    HAL_UART_Transmit(&huart2,usart_Tx_buff,strlen((const char *)usart_Tx_buff),100);//获取ssp蓝牙名称
    //while(!uart_rt_flag);
    uart_rt_flag =0;
    if (uart_strcmp((char *)Usart_Receive_buff,BLUETEETH_NAME,(uint16_t)sizeof(BLUETEETH_NAME)-1) !=0) {//修改为 EPPOWER
        memset(usart_Tx_buff,0,512);
        uart_strcpy((char *)usart_Tx_buff,(const char *)SET_SPP_NAME,(uint16_t)sizeof(SET_SPP_NAME)-1);
        uart_strcpy((char *)usart_Tx_buff+7,(const char *)READ_SPGN,(uint16_t)sizeof(READ_SPGN)-1);
        HAL_UART_Transmit(&huart2,usart_Tx_buff,strlen((const char *)usart_Tx_buff),100);//
    }

#else
    rt_err_t ret = RT_EOK;

    uart2_serial = rt_device_find(BLUETEETH_UART_NAME);
    if (!uart2_serial) {
        rt_kprintf("找不到设备: %s\n", BLUETEETH_UART_NAME);
        return -RT_ERROR;
    }

    /* 配置串口参数（可选） */
    struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT; /* 使用默认配置 */
    config.baud_rate = UART2_BAUD_RATE; /* 修改波特率 */
    config.data_bits = DATA_BITS_8; /* 数据位 */
    config.stop_bits = STOP_BITS_1; /* 停止位 */
    config.parity = PARITY_NONE; /* 校验位 */
    config.bufsz = 128; /* 缓冲区大小 */

    /* 使用 control 方法应用配置 */
    rt_device_control(uart2_serial, RT_DEVICE_CTRL_CONFIG, &config);

    /* 初始化信号量 */
    ret = rt_sem_init(&uart2_rx_sem, "uart_rx", 0, RT_IPC_FLAG_FIFO);
    if (ret != RT_EOK)
    {
        rt_kprintf("uart2初始化信号量失败\n");
        return ret;
    }


    /* 以指定模式打开串口设备 */
    ret = rt_device_open(uart2_serial, RT_DEVICE_FLAG_INT_RX);
    if (ret != RT_EOK) {
        rt_kprintf("打开串口中断失败\n");
        return ret;
    }

    /* 设置接收回调函数 */
       rt_device_set_rx_indicate(uart2_serial, uart2_receive_callback);
#endif
       return 0;
}

/* 串口数据发送函数 */
int uart_send(const char *data, rt_size_t length)
{
    rt_size_t sent_len = 0;

    if (uart2_serial == RT_NULL)
    {
        rt_kprintf("串口设备未初始化\n");
        return -RT_ERROR;
    }

    /* 发送数据 */
    sent_len = rt_device_write(uart2_serial, 0, data, length);

    if (sent_len != length)
    {
        rt_kprintf("串口发送数据不完整：%d/%d\n", sent_len, length);
        return -RT_ERROR;
    }

    rt_kprintf("发送数据成功，长度：%d\n", sent_len);
    return sent_len;
}

/* 串口数据接收函数（阻塞式） */
static int uart_receive(char *buffer, rt_size_t buffer_size, rt_int32_t timeout)
{
    rt_size_t read_len = 0;
    rt_err_t result;

    if (uart2_serial == RT_NULL)
    {
        rt_kprintf("串口设备未初始化\n");
        return -RT_ERROR;
    }

    /* 等待接收信号量，超时时间为 timeout 毫秒 */
    result = rt_sem_take(&uart2_rx_sem, rt_tick_from_millisecond(timeout));
    if (result != RT_EOK)
    {
        /* 超时返回 */
        return 0;
    }

    /* 从串口读取数据 */
    read_len = rt_device_read(uart2_serial, 0, buffer, buffer_size - 1);

    if (read_len > 0)
    {
        buffer[read_len] = '\0';  /* 添加字符串结束符 */
        rt_kprintf("接收到数据，长度：%d，内容：", read_len);
        rt_kprintf("%s\n", buffer);
    }

    return read_len;
}


/* 数据处理函数（示例：回显接收到的数据） */
static void uart_echo_data(const char *data, rt_size_t length)
{
    if (length > 0)
    {
        rt_kprintf("回显数据：");
        uart_send(data, length);

        /* 如果是换行符，添加回车 */
        if (data[length - 1] == '\n')
        {
            uart_send("\r", 1);
        }
    }
}

void  adwfqwdqaa(void)
{
    uint8_t send[4]={0x01,0x02,0x03,0x04};

    if(send[0] == 0x01)
    {
        uart_strcpy((char *)usart_Tx_buff,(const char *)READ_ENAT,(uint16_t)sizeof(READ_ENAT)-1);
        uart_send((char *)usart_Tx_buff, rt_strlen((char *)usart_Tx_buff));
        memset(usart_Tx_buff,0,512);
        //send[0] =0x05;

    }

    //uart_strcpy((char *)usart_Tx_buff,(const char *)READ_SPGN,(uint16_t)sizeof(READ_SPGN)-1);
    //uart_send(usart_Tx_buff, sizeof(usart_Tx_buff));
}

/* 串口测试线程 */
void uart_test_thread_entry(void *parameter)
{
    int recv_len;
    //char temp_buffer[64];


    /* 初始化串口 */
    if (VG6328A_Init() != RT_EOK)
    {
        rt_kprintf("VG6328A uart init failure \r\n");
        return;
    }

    /* 发送测试数据 */

    uart_strcpy((char *)usart_Tx_buff,(const char *)READ_SPGN,(uint16_t)sizeof(READ_SPGN)-1);
    uart_send((const char *)usart_Tx_buff, rt_strlen((char *)usart_Tx_buff));

    while (1)
    {
        /* 等待接收数据，超时时间 1000ms */
        recv_len = uart_receive(uart_rx_buffer, sizeof(uart_rx_buffer), 1000);

        if (recv_len > 0)
        {
            /* 处理接收到的数据：回显 */
            uart_echo_data(uart_rx_buffer, recv_len);

            /* 如果是退出命令，则退出测试 */
            if (rt_strncmp(uart_rx_buffer, "exit", 4) == 0)
            {
                rt_kprintf("uart exit \r\n");
                break;
            }


            /* */
            if(recv_len ==1 && uart_rx_buffer[0] == 0xb1)
            {
                uint8_t send_buff[18] = {0};
                uint16_t temp =0;
                send_buff[0] = g_pack_state.soc;
                send_buff[1] = g_pack_state.soh;
                send_buff[2] = BATTERY_NUM;
                temp = Battery_Sta.battery_sum_voltage;
                send_buff[3] = (temp & 0xff00) >> 8;
                send_buff[4] = temp & 0xff;
                temp = Battery_Sta.battery_current;
                send_buff[5] = (temp & 0xff00) >> 8;
                send_buff[6] = temp & 0xff;

                send_buff[7] = 0;
                temp = Battery_Sta.warn_state;
                send_buff[8] = (temp & 0xff00) >> 8;
                send_buff[9] = temp & 0xff;
                temp = Battery_Sta.error_state;
                send_buff[10] = (temp & 0xff00) >> 8;
                send_buff[11] = temp & 0xff;
                temp = Battery_Sta.single_cell_max_voltage;
                send_buff[12] = (temp & 0xff00) >> 8;
                send_buff[13] = temp & 0xff;
                temp = Battery_Sta.single_cell_min_voltage;
                send_buff[14] = (temp & 0xff00) >> 8;
                send_buff[15] = temp & 0xff;

                uint16_t a = Battery_Sta.ntc1;
                uint16_t b = Battery_Sta.ntc2;
                uint16_t c = Battery_Sta.ntc3;
                temp = (a < b) ? (a < c ? a : c) : (b < c ? b : c);
                send_buff[16] = (temp & 0xff00) >> 8;
                send_buff[17] = temp & 0xff;
                temp = (a > b) ? (a > c ? a : c) : (b > c ? b : c);
                send_buff[16] = (temp & 0xff00) >> 8;
                send_buff[17] = temp & 0xff;

                uart_send((char *)send_buff,sizeof(send_buff));
            }
        }
        else
        {
            /*
            //超时，可以在这里执行其他任务
            static int timeout_count = 0;
            timeout_count++;

            if (timeout_count % 5 == 0)
            {
                // 每5次超时发送一次心跳数据
                //uart_send("UART is alive!\r\n", rt_strlen("UART is alive!\r\n"));
            }*/
        }
    }

    /* 关闭串口设备 */
    if (uart2_serial != RT_NULL)
    {
        rt_device_close(uart2_serial);
        rt_sem_detach(&uart2_rx_sem);
        rt_kprintf("close uart device \r\n");
    }
}




























void uart_strcpy(char *buff1,const char *buff2,uint16_t length)
{
    for (int var = 0; var < length; ++var) {
        buff1[var] = buff2[var];
    }
}

uint8_t uart_strcmp(char *buff1,const char *buff2,uint16_t length)
{
    for (int var = 0; var < length; ++var) {
        if(buff1[var] != buff2[var])
            return 1;
    }

    return 0;
}
