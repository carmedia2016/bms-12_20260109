/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-17     ep       the first version
 */

#include "BY_BMS_Flight_control.h"
extern rt_thread_t by_th;

uint16_t BY_Crc(uint8_t *bytes,uint8_t len);
uint8_t bysocid=0;
extern BatteryPackState g_pack_state;
void BY_send_data(uint8_t *sendbuff,uint8_t len,uint16_t msgid);
static void BY_timer_task(void);
void BY_BMS_Init(void);

rt_event_t BY_event;         // 系统事件集
static rt_timer_t BYcan_timer;
rt_uint32_t by_event_recv;
extern uint8_t bms_state;





void BY_BMS_Init()
{
    bysocid = GetSNLast16bit();
    bysocid &= 0x7f;


    if(bysocid <6)
    {
        bysocid +=6;
    }

    if(bysocid >128)
    {
        bysocid -=128;

    }

}



uint32_t BYcan_id_set(uint16_t MsgID,uint8_t eof, uint8_t Num)
{
    const uint8_t id =0x03;
    const uint8_t send_method =0x02;

    uint32_t can_id = 0;

    // 组装CAN ID
    can_id |= MsgID << 19;            //消息id类型
    can_id |= send_method << 17;//发送形式
    can_id |= bysocid << 10;  //发送节点id
    can_id |= Num << 4;        //包计数
    can_id |= eof <<3;         //最后一包标识
    can_id |= id ;      //发送端id







    return can_id;
}






//发送握手包
void BYSendHandShakeData()
{
    uint32_t canid;
    uint8_t send_data = 0xA1;

    canid = BYcan_id_set(BY_HANDSHAKE_ID,1,0);

    can_send_data(canid, &send_data,sizeof(send_data));

}

//发送实时数据
void BYSendRealTimeData()
{
    uint8_t sendbuff[12+BATTERY_NUM*2]={0};/*{0x00,0x00,0x34,0x12,0x78,0x56,0xab,0x90,
                                        0xef,0xcd,0xef,0xcd,0xef,0xcd,0xef,0xcd,
                                        0xef,0xcd,0xef,0xcd,0xef,0xcd,0xef,0xcd,
                                        0xef,0xcd,0xef,0xcd,0xef,0xcd,0xef,0xcd,
                                        0xef,0xcd,0xef,0xcd,};*/

    uint16_t temp=0;

    //电池总电压
    temp = Battery_Sta.battery_sum_voltage /10;
    sendbuff[2] = temp & 0xff;
    sendbuff[3] = (temp & 0xff00) >>8;
    //电池总电流
    temp = (int)Battery_Sta.battery_current /10;
    temp |= 0x80;
    sendbuff[4] = temp & 0xff;
    sendbuff[5] = (temp & 0xff00) >>8;
    //剩余容量
    temp = g_pack_state.soc *10;
    sendbuff[6] = temp & 0xff;
    sendbuff[7] = (temp & 0xff00) >>8;
    //电池温度
    temp = ShowBatteryTemperature(Battery_Sta)*10;
    sendbuff[8] = temp & 0xff;
    sendbuff[9] = (temp & 0xff00) >>8;
    //电池组状态
    temp = 0;
#if 0
    if(Battery_Sta.error_state & (BATTERY_DISCHARGE_TEMPER_HIGH))
        temp |= 0x01;
    if(Battery_Sta.single_cell_max_voltage - Battery_Sta.single_cell_min_voltage >= 1000)
        temp |= 0x02;
    if(Battery_Sta.single_cell_max_voltage >= 5000 || Battery_Sta.single_cell_min_voltage <= 2000)
        temp |= 0x04;
    if(Battery_Sta.error_state & (BATTERY_SHORT_CITCUIT |BATTERY_DIS_OVERCURRENT))
        temp |= 0x08;
    if(g_pack_state.soh !=0 && g_pack_state.soh <80)
        temp |= 0x10;
    if(Battery_Sta.error_state & (BATTERY_VOLTAGE_HIGH | BATTERY_CELL_VOLTAGE_HIGH))
        temp |= 0x100;
    if(Battery_Sta.error_state & (BATTERY_OVERCURRENT))
        temp |= 0x200;
    if(Battery_Sta.error_state & BATTERY_CHARGE_TEMPERATURE_HIGH)
        temp |= 0x400;
    if(Battery_Sta.error_state & (BATTERY_VOLTAGE_LOW | BATTERY_CELL_VOLTAGE_LOW))
        temp |= 0x800;

#else
    static uint8_t by_i=0;
    static uint8_t by_offset=0;

    by_i++;
    if(by_i >= 100)
    {
        by_i=0;
        if(by_offset < 9)
            by_offset++;
        else
            by_offset =0;

    }
    temp = 1 << by_offset ;

#endif

    sendbuff[10] = temp & 0xff;
    sendbuff[11] = (temp & 0xff00) >>8;

    //电池组电压
    for (int var = 0; var < BATTERY_NUM ; ++var) {
        temp = Battery_Sta.battery_cell_voltage[var];
        sendbuff[2 *var+12] = temp &0xff;
        sendbuff[2 *var+13] = (temp & 0xff00) >>8;
    }

    //crc
    temp = BY_Crc(sendbuff+2,sizeof(sendbuff)-2);
    sendbuff[0] = temp & 0xff;
    sendbuff[1] = (temp & 0xff00) >>8;

    BY_send_data(sendbuff,sizeof(sendbuff),BY_REALTIME_ID);

}

//参数数据
void BYSendParameterData()
{
    uint8_t sendbuff[42]={0};
    uint16_t temp=0;
    //1.电池厂商ID
    //ft24c1024_Read_Random(BATTERY_MANUFACTURE_ID,(uint8_t *)&temp,2);
    sendbuff[2] = 0x45;//temp & 0xff;
    //2.电池型号
    //ft24c1024_Read_Random(BATTERY_MODEL,(uint8_t *)&temp,2);
    //sendbuff[3] = temp & 0xff;
    if(BATTERY_NUM ==12)
        sendbuff[3] =0x0C;
    else if(BATTERY_NUM ==14)
        sendbuff[3] =0x0E;
    //3.硬件版本
    sendbuff[4] = HARDWARE_WERSION;
    //4.软件版本
    sendbuff[5] = SOFT_VERSION;
    //5.SN码
    ft24c1024_Read_Random(SERIAL_NUMBER,sendbuff+6,SN_SIZE);
    //6.电池健康度
   ft24c1024_Read_Random(EEP_BATTERY_SOH,(uint8_t *)&temp,1);
   sendbuff[18] = temp & 0xff;
   //7.放电倍率
   temp = BATTERY_DISCHARGE_RATE;
   sendbuff[19] = temp & 0xff;
    //8.电池容量
    temp = BATTERY_CAPACITY/100;
    sendbuff[20] = temp & 0xff;
    sendbuff[21] = (temp & 0xff00)>>8 ;
    //9.实际容量
    ft24c1024_Read_Random(EEP_BATTERY_FULL_CAPACITY,(uint8_t *)&temp,2);
    sendbuff[22] = temp & 0xff;
    sendbuff[23] = (temp & 0xff00)>>8 ;
    //10.最大输出功率
    temp = (CELL_STANDARD_VOLTAGE/100 *BATTERY_NUM) *(BATTERY_CAPACITY/200);
    sendbuff[24] = temp & 0xff;
    sendbuff[25] = (temp & 0xff00)>>8 ;
    //11.标称电压
    temp = CELL_STANDARD_VOLTAGE/10;
    sendbuff[26] = temp & 0xff;
    sendbuff[27] = (temp & 0xff00)>>8 ;
    //12.电池充满电压
    temp = BATTERY_MAX_VOLATAGE;
    sendbuff[28] = temp & 0xff;
    sendbuff[29] = (temp & 0xff00)>>8 ;
    //13.循环次数
    ft24c1024_Read_Random(EEP_BATTERY_CYCLE_NUMS,(uint8_t *)&temp,4);
    sendbuff[30] = temp & 0xff;
    sendbuff[31] = (temp & 0xff00)>>8;
    //14.过充次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERCHARGE,(uint8_t *)&temp,2);
    sendbuff[32] = temp & 0xff;
    sendbuff[33] = (temp & 0xff00)>>8;
    //15.过放次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERDISCHARGE,(uint8_t *)&temp,2);
    sendbuff[34] = temp & 0xff;
    sendbuff[35] = (temp & 0xff00)>>8;
    //16.过温次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERTEMP,(uint8_t *)&temp,2);
    sendbuff[36] = temp & 0xff;
    sendbuff[37] = (temp & 0xff00)>>8;
    //17.过流次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERCURRENT,(uint8_t *)&temp,2);
    sendbuff[38] = temp & 0xff;
    sendbuff[39] = (temp & 0xff00)>>8;
    //18.非法充电次数
    sendbuff[40] = 0;
    sendbuff[41] = 0;
    //crc
    temp = BY_Crc(sendbuff+2,sizeof(sendbuff)-2);
    sendbuff[0] = temp & 0xff;
    sendbuff[1] = (temp & 0xff00) >>8;

    BY_send_data(sendbuff,sizeof(sendbuff),BY_PARAMETER_ID);


}






void BY_send_data(uint8_t *sendbuff,uint8_t len,uint16_t msgid)
{
    uint8_t num =0;
    uint32_t canid=0;
    while(len)
    {
        if(len <=8)
        {
            canid = BYcan_id_set(msgid,1,num);
            can_send_data(canid, sendbuff+8*num,len);
            len =0;

        }else {
            canid = BYcan_id_set(msgid,0,num);
            can_send_data(canid, sendbuff+8*num,8);
            len -=8;
            num++;
        }

    }



}


static void BY_timer_timeout(void *parameter)
{
    static uint8_t by_time_cnt=0;
    by_time_cnt++;
    if(bms_state == NO_BMS)
    {
        if((by_time_cnt & 0x11) ==0) //1s
        {
            by_time_cnt =0;
            //rt_event_send(BY_event, BY_EVENT_HANDSHAKE);
        }

    }else if(bms_state == BY_BMS)
    {
        if(by_time_cnt % 8 ==0) //4s
        {
            rt_event_send(BY_event, BY_EVENT_PARAMETER);
            by_time_cnt =0;
        }
        else //if((by_time_cnt ) ==0 ) //500ms
        {
            rt_event_send(BY_event, BY_EVENT_REALTIME);
            rt_kprintf("BY_EVENT_REALTIME\r\n");
        }
    }

}

// CAN定时发送任务
static void BY_timer_task(void)
{
    rt_kprintf("Starting CAN baudrate detection...\n");


    // 创建检测帧发送定时器（5Hz = 200ms）
    BYcan_timer = rt_timer_create("BYbmstimer",
                                   BY_timer_timeout,
                                      RT_NULL,
                                      RT_TICK_PER_SECOND /2,  // 500
                                      RT_TIMER_FLAG_PERIODIC);

    if ( BYcan_timer) {
        // 启动定时器
        rt_timer_start(BYcan_timer);

        rt_kprintf("BY can timer start scusses \r\n");
    } else {
        rt_kprintf("BY can timer start Failed \r\n");
        rt_thread_mdelay(100);

    }
}


uint8_t IsBYBMS(uint32_t id,uint8_t *rec_buf,uint8_t len)
{
    if(((id & 0x3740403) == 0x3740403)  || id ==0xA04040B)
        return true;

     if((id & (0x03 << 26)) == 0) //确定发送端id
     {
         if((id & (0x02 << 10)) == 0)
         {
             if(len ==1 && rec_buf[0] ==0xA1)
             {
                 return true;
             }

         }

     }

     return false;

}

const unsigned int table[256] = {
0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

uint16_t BY_Crc(uint8_t *bytes,uint8_t len)
{
    uint16_t value_ = 0xa635;
    while (len--)
    {
        value_ = table [(value_ >> 8 ^ *bytes++) & 0xff] ^ (value_ << 8);
    }

    return value_;
}
























uint8_t BY_bms_delete()
{
    if(rt_timer_stop(BYcan_timer) != RT_EOK)
    {
        rt_kprintf("delete by timer failure.\r\n");
        return 1;
    }

    if(rt_event_delete(BY_event) !=RT_EOK)
    {
        rt_kprintf("delete by event failure.\r\n");
        return 2;
    }


    if(RT_EOK != rt_thread_delete(by_th))
    {
        rt_kprintf("delete by thread failure.\r\n");
        return 3;
    }

    return 0;

}





void BY_Bms_entry(void* parameter)
{
    rt_err_t result;

    BY_BMS_Init();

    // 创建系统事件集
    BY_event = rt_event_create("BY_bms_event", RT_IPC_FLAG_FIFO);
    if (BY_event == RT_NULL) {
        rt_kprintf("Create BY_event  failed!\n");
        //return -RT_ERROR;
    }



    //打开定时器，周期触发事件
    BY_timer_task();

    while(1)
    {
        // 等待事件发生，永久等待
        result = rt_event_recv(BY_event,
                BY_EVENT_HANDSHAKE | BY_EVENT_REALTIME |BY_EVENT_PARAMETER ,
                              RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                              RT_WAITING_FOREVER, &by_event_recv);

        if (result == RT_EOK)
        {
            if (by_event_recv & BY_EVENT_HANDSHAKE)
            {
                rt_kprintf("BY_STATE_HANDSHAKE\r\n");
                BYSendHandShakeData();
            }
            else if(by_event_recv & BY_EVENT_REALTIME)
            {
                rt_kprintf("BY_STATE_REALTIME\r\n");
                BYSendRealTimeData();
            }
            else if(by_event_recv & BY_EVENT_PARAMETER)
            {
                rt_kprintf("BY_STATE_PARAMETER\r\n");
                BYSendParameterData();
            }


        }


    }

}


