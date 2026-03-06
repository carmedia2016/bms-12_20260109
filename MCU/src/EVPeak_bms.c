/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-20     ep       the first version
 */
#include "EVPeak_bms.h"

static rt_timer_t EVPeak_can_timer;
uint16_t CCITT_CRC16;
bool evp_sta=0;

extern rt_thread_t evp_th;
extern BatteryPackManager battery_manager;
extern BatteryPackState g_pack_state;

void EVPeakSendData(uint8_t const  *data,uint8_t len);

void EVPRealtimeSend()
{
    uint8_t sendbuff[25+2*BATTERY_NUM]={0};
uint16_t temp=0;

    //1.电池厂商ID
    ft24c1024_Read_Random(BATTERY_MANUFACTURE_ID,(uint8_t *)&temp,2);
    sendbuff[2] = temp & 0xff;
    sendbuff[3] = (temp & 0xff00)>>8 ;
    //2.电池型号
    ft24c1024_Read_Random(BATTERY_MODEL,(uint8_t *)&temp,2);
    sendbuff[4] = temp & 0xff;
    sendbuff[5] = (temp & 0xff00)>>8 ;
    //电池总电压
    temp = Battery_Sta.battery_sum_voltage /10;
    sendbuff[6] = temp & 0xff;
    sendbuff[7] = (temp & 0xff00) >>8;
    //电池总电流
    temp = (int)Battery_Sta.battery_current /10;
    temp &= 0x7F;
    sendbuff[8] = temp & 0xff;
    sendbuff[9] = (temp & 0xff00) >>8;
    //电池温度
    temp = ShowBatteryTemperature(Battery_Sta);
    sendbuff[10] = temp & 0xff;
    sendbuff[11] = (temp & 0xff00) >>8;
    //soc
    temp = battery_manager.state.soc;
    sendbuff[12] = temp &0xff;
    sendbuff[13] = (temp & 0xff00) >>8;
    //13.循环次数
    ft24c1024_Read_Random(EEP_BATTERY_CYCLE_NUMS,(uint8_t *)&temp,4);
    sendbuff[14] = temp & 0xff;
    sendbuff[15] = (temp & 0xff00)>>8;
    //6.电池健康度
   ft24c1024_Read_Random(EEP_BATTERY_SOH,(uint8_t *)&temp,2);
   sendbuff[16] = temp & 0xff;
   sendbuff[17] = (temp & 0xff00)>>8;
   //电池组电压
   for (int var = 0; var < BATTERY_NUM ; ++var) {
       temp = Battery_Sta.battery_cell_voltage[var];
       sendbuff[2 *var+18] = temp &0xff;
       sendbuff[2 *var+19] = (temp & 0xff00) >>8;
   }
   //8.电池容量
   temp = BATTERY_CAPACITY/100;
   sendbuff[18+2*BATTERY_NUM] = temp & 0xff;
   sendbuff[19+2*BATTERY_NUM] = (temp & 0xff00)>>8 ;
   //9.剩余容量
   ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY,(uint8_t *)&temp,2);
   sendbuff[20+2*BATTERY_NUM] = temp & 0xff;
   sendbuff[21+2*BATTERY_NUM] = (temp & 0xff00)>>8 ;
   //错误信息
   temp =0;
   if(Battery_Sta.error_state & (BATTERY_DISCHARGE_TEMPER_LOW | BATTERY_CHARGE_TEMPERATURE_LOW))
       temp |= 0x01;
   if(Battery_Sta.error_state & (BATTERY_CHARGE_TEMPERATURE_HIGH | BATTERY_DISCHARGE_TEMPER_HIGH))
       temp |= 0x02;
   if(Battery_Sta.error_state & BATTERY_OVERCURRENT  )
       temp |= 0x04;
   if(Battery_Sta.error_state & BATTERY_DIS_OVERCURRENT )
       temp |= 0x08;
   if(Battery_Sta.error_state & BATTERY_VOLTAGE_LOW  )
       temp |= 0x10;
   if(Battery_Sta.error_state & BATTERY_VOLTAGE_HIGH )
       temp |= 0x20;
   if(Battery_Sta.balance_voltage_state)
       temp |= 0x40;
   if(Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_HIGH )
       temp |= 0x80;
   if(Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_LOW )
       temp |= 0x100;
   if(Battery_Sta.error_state & BATTERY_SHORT_CITCUIT )
       temp |= 0x200;
   if(Battery_Sta.error_state & BATTERY_SHORT_CITCUIT )
       temp |= 0x400;
   if(g_pack_state.soh !=0 && g_pack_state.soh <80)
       temp |= 0x800;
   sendbuff[22+2*BATTERY_NUM] = temp & 0xff;
   sendbuff[23+2*BATTERY_NUM] = (temp & 0xff00)>>8 ;

   //crc
   CCITT_CRCl6lnit(sendbuff+2,sizeof(sendbuff)-2);
   temp = CCITT_CRC16;
   sendbuff[0] = temp & 0xff;
   sendbuff[1] = (temp & 0xff00) >>8;


   //发送数据
   EVPeakSendData(sendbuff,sizeof(sendbuff));
}








//CRC

#define CRC_CCITT_INIT 0xFFFF
#define CRC_CCITT_POLY 0x1021U

void CCITT_CRCStep(uint8_t byte)
{
    uint32_t j;
    CCITT_CRC16 ^=((uint16_t)byte <<8);

    for (j= 0; j< 8; j++)
        CCITT_CRC16=(CCITT_CRC16 & 0x8000U)?((CCITT_CRC16  <<1)^CRC_CCITT_POLY):(CCITT_CRC16 << 1);
}

void CCITT_CRC_ARRAY(uint8_t const *bytes, uint16_t len)
{
   while (len--)
       CCITT_CRCStep(*bytes++);
}


void CCITT_CRCl6lnit(uint8_t const * bytes, uint16_t  len)
{
    CCITT_CRC16 = CRC_CCITT_INIT;
    CCITT_CRC_ARRAY(bytes,len);
}




//发送数据

void EVPeakSendData(uint8_t const  *data,uint8_t len)
{
    const uint32_t canid = 0x109216;
    uint8_t sendbuf[8]={0};
    uint8_t tail_byte =0;
    //单帧
    if(len <= 7)
    {
        rt_strncpy((char *)sendbuf, (char *)data, 7);
        sendbuf[8] =0xC0;
        can_send_data(canid, sendbuf,sizeof(sendbuf));

    }
    else //多帧
    {
        uint8_t num =0;
        while(len)
        {
            if(num == 0)
                tail_byte = 0x80;
            else if(len <=7)
                tail_byte = 0x40 | num;
            else
                tail_byte = num;

            if(len >=7 )
            {
                rt_strncpy((char *)sendbuf, (char *)data+num*7, 7);
                sendbuf[7] =tail_byte;
                can_send_data(canid, sendbuf,sizeof(sendbuf));
                len -=7;
            }
            else
            {
                rt_strncpy((char *)sendbuf, (char *)data+num*7, len);
                sendbuf[len+1] =tail_byte;
                can_send_data(canid, sendbuf,len+1);
                len =0;
            }



            if(num > 31)
                num =0;
            else
                num++;
        }

    }


}




void EVPeak_timer_timeout()
{
    evp_sta=true;
}


uint8_t EVPeak_bms_delete()
{
    if(rt_timer_stop(EVPeak_can_timer) != RT_EOK)
    {
        rt_kprintf("delete evpeak timer failure.\r\n");
        return 1;
    }

    if(RT_EOK != rt_thread_delete(evp_th))
    {
        rt_kprintf("delete by thread failure.\r\n");
        return 3;
    }

    return 0;
}


void EVPeak_Bms_entry(void* parameter)
{
    EVPeak_can_timer = rt_timer_create("EVPeakbmstimer",
                                        EVPeak_timer_timeout,
                                          RT_NULL,
                                          RT_TICK_PER_SECOND ,  // 1s
                                          RT_TIMER_FLAG_PERIODIC);

        if ( EVPeak_can_timer) {
            // 启动定时器
            rt_timer_start(EVPeak_can_timer);

            rt_kprintf("EVPeak can timer start scusses \r\n");
        } else {
            rt_kprintf("EVPeak can timer start Failed \r\n");

        }

        while(1)
        {
            if(evp_sta)
            {
                evp_sta =false;

                EVPRealtimeSend();
            }


            rt_thread_mdelay(500);
        }

}














