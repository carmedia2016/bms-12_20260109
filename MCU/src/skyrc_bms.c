/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-12-31     ep       the first version
 */
#include "skyrc_bms.h"


static rt_timer_t Skyrc_can_timer;
bool skyrc_sta=false ;

extern uint8_t bms_state;


uint8_t IsSKYrcBMS(uint32_t id,uint8_t *rec_buf,uint8_t len)
{
     if(id == 0x01A5A5A5) //确定发送端id
     {
         if(rec_buf[0] ==0xA5 && rec_buf[7] ==0x5A)
         {
             return true;
         }
     }

     return false;

}

void SKYrc_send_data(uint8_t *sendbuff,uint8_t len)
{
    uint8_t num =0;
    uint32_t canid=0x02B5B5B5;
    while(len)
    {
        if(len <=8)
        {
            can_send_data(canid, sendbuff+8*num,len);
            len =0;

        }else {
            can_send_data(canid, sendbuff+8*num,8);
            len -=8;
            num++;
        }

    }



}


void SKYRCRealtimeSend()
{
    uint8_t send_buff[48]={0};
    uint16_t temp;

    send_buff[0] = 0xB5;
    send_buff[1] = 0xB6;
    send_buff[2] = 0xB7;
    send_buff[3] = 0x30;
    //电池数量
    send_buff[4] =BATTERY_NUM;
    //电芯温度
    send_buff[5] = (uint8_t)ShowBatteryTemperature(Battery_Sta) +40;
    //电池总电压
    temp = Battery_Sta.battery_sum_voltage /10;
    send_buff[6] = (temp & 0xff00) >>8;
    send_buff[7] = temp & 0xff;
    //电池组电压
    for (int var = 0; var < BATTERY_NUM ; ++var) {
        temp = Battery_Sta.battery_cell_voltage[var];
        send_buff[2 *var+8] = (temp & 0xff00) >>8;
        send_buff[2 *var+9] = temp &0xff;
    }
    //CRC
    temp=0;
    for(int var = 0; var < 45 ; ++var)
    {
        temp += send_buff[var];
    }
    send_buff[45] = (temp & 0xff00) >>8;
    send_buff[46] = temp &0xff;

    send_buff[47] = 0x5B;
    SKYrc_send_data(send_buff,sizeof(send_buff));
}



void Skyrc_timer_timeout()
{
    if(bms_state == SKYRC_BMS || bms_state == NO_BMS)
        skyrc_sta=true;
}


void Skyrc_Bms_entry(void* parameter)
{

    Skyrc_can_timer = rt_timer_create("Skyrcbmstimer",
                                        Skyrc_timer_timeout,
                                          RT_NULL,
                                          RT_TICK_PER_SECOND ,  // 1s
                                          RT_TIMER_FLAG_PERIODIC);

        if ( Skyrc_can_timer) {
            // 启动定时器
            rt_timer_start(Skyrc_can_timer);

            rt_kprintf("Skyrc can timer start scusses \r\n");
        } else {
            rt_kprintf("Skyrc can timer start Failed \r\n");

        }

        while(1)
        {
            if(skyrc_sta)
            {
                skyrc_sta = false;

                SKYRCRealtimeSend();
            }


            rt_thread_mdelay(400);
        }

}
