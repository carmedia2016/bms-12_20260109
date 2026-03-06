/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-17     ep       the first version
 */
#include "mcu_can.h"

#define CAN_DEV_NAME    "can1"      /* Can设备名称 */


rt_thread_t vk_th;
rt_thread_t by_th;
rt_thread_t jy_th;
rt_thread_t evp_th;
rt_thread_t skyrc_th;

static struct rt_semaphore can_rx_sem;     /* 用于接收消息的信号量 */
static rt_device_t can_dev;            /* CAN 设备句柄 */
extern uint8_t BMS_Node_id;
//extern system_state_t current_state;
extern rt_event_t vk_can_event;
extern uint8_t BMS_Node_id;
uint8_t  can_read_flag=0;
extern uint8_t can_state;
uint8_t bms_state;
extern uint8_t skyrc_sta;
extern uint8_t cansta;
/* 接收数据回调函数 */
static rt_err_t can_rx_callback(rt_device_t dev, rt_size_t size)
{
    /* CAN 接收到数据后产生中断，调用此回调函数，然后发送接收信号量 */
    rt_sem_release(&can_rx_sem);
    can_read_flag++;
    cansta =1;
    return RT_EOK;
}


/* 发送函数示例 */
int can_send_data(rt_uint32_t id, const rt_uint8_t *data, rt_uint8_t len)
{
    struct rt_can_msg msg = {0};
    rt_size_t size;

    RT_ASSERT(data != RT_NULL);
    RT_ASSERT(len <= 8);  /* 经典CAN每帧最多8字节 */

    msg.id = id;
    msg.ide = RT_CAN_EXTID;  /* 标准帧，若为扩展帧使用RT_CAN_EXTID */
    msg.rtr = RT_CAN_DTR;    /* 数据帧 */
    msg.len = len;
    rt_memcpy(msg.data, data, len);

    size = rt_device_write(can_dev, 0, &msg, sizeof(msg));
    if (size == 0) {
        //rt_kprintf("CAN send failed\n");
        return -RT_ERROR;
    }
    return RT_EOK;
}

/* 接收线程 */
static void can_rx_thread_entry(void *parameter)
{
   // int i;
    struct rt_can_msg rx_msg = {0};

    while (1)
    {
        if (rt_sem_take(&can_rx_sem, RT_WAITING_FOREVER) == RT_EOK)
        {
            /* 从CAN设备读取数据 */
            rt_device_read(can_dev, 0, &rx_msg, sizeof(rx_msg));

            if(bms_state == NO_BMS)
            {
                //VK bms
                if(IsVKBms(rx_msg.id,rx_msg.data,rx_msg.len) ==true)
                {
                    bms_state = VK_BMS;
                    rt_kprintf("get into vk bms\n");
                    rt_event_send(vk_can_event, EVENT_NORMAL_WORK);

                }
                //BY bms
                if(IsBYBMS(rx_msg.id,rx_msg.data,rx_msg.len) ==true)
                {
                    bms_state = BY_BMS;
                    rt_kprintf("get into by bms\n");
                }

                if(IsJYBMS(rx_msg.id,rx_msg.data,rx_msg.len) ==true)
                {
                    bms_state = JY_BMS;
                    rt_kprintf("get into jy bms\n");

                }

                if(IsSKYrcBMS(rx_msg.id,rx_msg.data,rx_msg.len) ==true)
                {
                    //bms_state = SKYRC_BMS;
                    skyrc_sta=true;
                    rt_kprintf("get into SKYRC bms\n");

                }

            }
            else if(bms_state == VK_BMS)
            {
                //有相同canid ，更改为不同
                if(BMS_Node_id == (rx_msg.id & (0x3f << 5)))
                    set_bms_canid();

                    // 在正常工作状态下，根据CAN ID分发到不同事件
                    CAN_data_processing(&rx_msg);


            }



        }

    }
}


int can_init(void)
{
    rt_thread_t thread;
    rt_err_t res;

    /* 查找CAN设备 */
    can_dev = rt_device_find(CAN_DEV_NAME);
    if (!can_dev) {
        rt_kprintf("Find %s failed!\n", CAN_DEV_NAME);
        return -RT_ERROR;
    }

    /* 初始化信号量 */
    rt_sem_init(&can_rx_sem, "can_rx_sem", 0, RT_IPC_FLAG_FIFO);

    /* 设置波特率（可选，默认为1M） */
    res = rt_device_control(can_dev, RT_CAN_CMD_SET_BAUD, (void *)CAN1MBaud);
    if (res != RT_EOK) {
        rt_kprintf("Set baud rate failed.\n");
    }

    /* 以中断收发模式打开设备 */
    res = rt_device_open(can_dev, RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_INT_RX);
    if (res != RT_EOK) {
        rt_kprintf("Open %s failed!\n", CAN_DEV_NAME);
        return res;
    }

    /* 设置接收回调 */
    rt_device_set_rx_indicate(can_dev, can_rx_callback);

    /* 创建接收线程 */
    thread = rt_thread_create("can_rx", can_rx_thread_entry, RT_NULL, 1024, 25, 10);
    if (thread) {
        rt_thread_startup(thread);
    } else {
        rt_kprintf("Create receive thread failed!\n");
        return -RT_ERROR;
    }

    return RT_EOK;
}


uint8_t set_can_baud(uint16_t baud)
{
    uint8_t res;
    res = rt_device_control(can_dev, RT_CAN_CMD_SET_BAUD, (void *)(1000UL *baud));
    if (res != RT_EOK) {
        rt_kprintf("Set baud rate failed.\n");
        return 0xff;
    }

    return 0;
}




/* 导出到 msh 命令列表中 */
//MSH_CMD_EXPORT(can_test, can device sample);


void CreateBMSThread(uint8_t bms)
{
    switch(bms)
    {
        case NO_BMS:
            break;

        case VK_BMS:
            if(vk_th->stat == RT_THREAD_INIT) //创建vkbms线程
            {
                vk_th =rt_thread_create("VK_bms", VK_Bms_entry, RT_NULL, 2048, 24, 5);
                if (vk_th != RT_NULL)  rt_thread_startup(vk_th);
                rt_kprintf("create vk thread success.\r\n");
            }

            break;

        case BY_BMS:
            if(by_th->stat == RT_THREAD_INIT) //创建by bms线程
            {
                by_th =rt_thread_create("BY_bms", BY_Bms_entry, RT_NULL, 2048, 24, 5);
                if (by_th != RT_NULL)  rt_thread_startup(by_th);
                rt_kprintf("create by thread success.\r\n");
            }
            break;

        case JY_BMS:
            if(jy_th->stat == RT_THREAD_INIT) //创建jy bms线程
            {
                jy_th =rt_thread_create("JY_bms", JY_Bms_entry, RT_NULL, 2048, 24, 5);
                if (jy_th != RT_NULL)  rt_thread_startup(jy_th);
                rt_kprintf("create JY thread success.\r\n");
            }
            break;

        case EV_BMS:
            if(evp_th->stat == RT_THREAD_INIT) //创建ev bms线程
            {
                evp_th =rt_thread_create("EVP_bms", EVPeak_Bms_entry, RT_NULL, 2048, 24, 5);
                if (evp_th != RT_NULL)  rt_thread_startup(evp_th);
                rt_kprintf("create evpeak thread success.\r\n");
            }
            break;
         case SKYRC_BMS:
            if(skyrc_th->stat == RT_THREAD_INIT) //创建ev bms线程
            {
                skyrc_th =rt_thread_create("SKYrc_bms", Skyrc_Bms_entry, RT_NULL, 1024, 24, 5);
                if (skyrc_th != RT_NULL)  rt_thread_startup(skyrc_th);
                rt_kprintf("create skyrc thread success.\r\n");
            }
            break;

        default:
            break;
    }
}


void DeleteBMSThread(uint8_t bms)
{


    /*
    uint8_t bms_err_sta=0;

    switch(bms)
    {
        case NO_BMS:
            break;

        case VK_BMS:

            if(rt_thread_find(vk_th) != RT_NULL) //删除vk线程
            {
                bms_err_sta = VK_bms_delete();
                if(RT_EOK != bms_err_sta)
                    rt_kprintf("delete vk thread failure. %d\r\n",bms_err_sta);
            }
            break;

        case BY_BMS:
            if(rt_thread_find(by_th) != RT_NULL) //删除by线程
            {
                bms_err_sta = BY_bms_delete();
                if(RT_EOK != bms_err_sta)
                    rt_kprintf("delete by thread failure. %d\r\n",bms_err_sta);

            }
            break;

        case JY_BMS:
            if(rt_thread_find(jy_th) != RT_NULL) //删除by线程
            {
                bms_err_sta = JY_bms_delete();
                if(RT_EOK != bms_err_sta)
                    rt_kprintf("delete jy thread failure. %d\r\n",bms_err_sta);

            }
            break;

        case EV_BMS:
            if(rt_thread_find(evp_th) != RT_NULL) //删除by线程
            {
                bms_err_sta = EVPeak_bms_delete();
                if(RT_EOK != bms_err_sta)
                    rt_kprintf("delete ev thread failure. %d\r\n",bms_err_sta);

            }
            break;
        default:
            break;
    }

*/


}



void BMS_entry(void* parameter)
{

    bms_state = NO_BMS;


    //can初始化
    can_init();



    while(1)
    {
        //进入放电状态
        //Battery_Sta.work_state = CHARGE_STATE;
        if(Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE)
        {
            switch(bms_state)
            {
                case NO_BMS:
                    CreateBMSThread(VK_BMS);
                    CreateBMSThread(BY_BMS);

                    break;
                case VK_BMS:
                     DeleteBMSThread(BY_BMS);

                    break;
                case BY_BMS:
                     CreateBMSThread(BY_BMS);

                     DeleteBMSThread(VK_BMS);

                    break;
                case JY_BMS:
                    CreateBMSThread(JY_BMS);

                    DeleteBMSThread(BY_BMS);
                    DeleteBMSThread(VK_BMS);

                    break;
                default:
                    break;

            }

        }
        else if(Battery_Sta.work_state == CHARGE_STATE)
        {
            if(bms_state == SKYRC_BMS)
            {
                CreateBMSThread(SKYRC_BMS);
            }
            /*
             CreateBMSThread(EV_BMS);

             DeleteBMSThread(JY_BMS);
             DeleteBMSThread(BY_BMS);
             DeleteBMSThread(VK_BMS);
             */

        }
        else if(bms_state != NO_BMS)
        {
            bms_state = NO_BMS;
            DeleteBMSThread(EV_BMS);
            DeleteBMSThread(JY_BMS);
            DeleteBMSThread(BY_BMS);
            DeleteBMSThread(VK_BMS);
        }

        if(bms_state == NO_BMS || bms_state == SKYRC_BMS)
            SKYRCRealtimeSend();


        rt_kprintf("current BMS  %d\r\n",bms_state);
        rt_thread_mdelay(300);
    }


}


void Can_entry(void* parameter)
{
    volatile uint8_t delay_time;
    can_init();


    uint8_t data[] = {0x11, 0x22, 0x33, 0x44};
    while(1)
    {

        delay_time++;

        if(delay_time >=200 )
            delay_time =0;
            rt_thread_mdelay(1);


        can_send_data(0x123, data,4 );
        rt_thread_mdelay(10000);
        if(can_read_flag)
            data[0]++;

    }


}



