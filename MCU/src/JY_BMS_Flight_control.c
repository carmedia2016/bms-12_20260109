/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-19     ep       the first version
 */
#include "JY_BMS_Flight_control.h"

extern const unsigned int table[256];
extern BatteryPackState g_pack_state;
uint16_t jysocid = 0;

rt_event_t JY_event;         // 系统事件集
static rt_timer_t JYcan_timer;
rt_uint32_t jy_event_recv;

extern rt_thread_t jy_th;


void JY_BMS_Init()
{
    jysocid = GetSNLast16bit();

}


uint8_t IsJYBMS(uint32_t id,uint8_t *rec_buf,uint8_t len)
{
    if(id == 0x50 || id == 0x51 || id == 0x52)
    {
        //if(rec_buf[0] == 0xA1)
        return true;
    }

    return false;


}






uint32_t JYcan_id_set(uint8_t MsgID, uint8_t Num)
{
    uint32_t can_id = 0;

    // 组装CAN ID
    can_id |= MsgID <<22;            //消息id类型
    can_id |= jysocid <<6;         //电池SN
    can_id |= Num ;      //包计数



    return can_id;
}


void JY_send_data(uint8_t *sendbuff,uint8_t len,uint16_t msgid)
{
    uint8_t num =0;
    uint32_t canid=0;
    while(len)
    {
        canid = JYcan_id_set(msgid,num);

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



uint16_t JY_Crc(uint8_t *bytes,uint8_t len)
{
    uint16_t value_ = 0xa635;
    while (len--)
    {
        value_ = table [(value_ >> 8 ^ *bytes++) & 0xff] ^ (value_ << 8);
    }

    return value_;
}



//发送握手包
void JYSendHandShakeData()
{
    uint32_t canid = 0x50;
    uint8_t send_data = 0xA1;

    can_send_data(canid, &send_data,sizeof(send_data));

}

//发送实时数据
void JYSendRealTimeData()
{
    uint8_t sendbuff[12+BATTERY_NUM*2]={0};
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

    sendbuff[10] = temp & 0xff;
    sendbuff[11] = (temp & 0xff00) >>8;

    //电池组电压
    for (int var = 0; var < BATTERY_NUM ; ++var) {
        temp = Battery_Sta.battery_cell_voltage[var];
        sendbuff[2 *var+12] = temp &0xff;
        sendbuff[2 *var+13] = (temp & 0xff00) >>8;
    }
    //crc
    temp = JY_Crc(sendbuff+2,sizeof(sendbuff)-2);
    sendbuff[0] = temp & 0xff;
    sendbuff[1] = (temp & 0xff00) >>8;

    JY_send_data(sendbuff,sizeof(sendbuff),JY_REALTIME_ID);

}


//参数数据
void JYSendParameterData()
{
    uint8_t sendbuff[42]={0};
    uint16_t temp=0;
    //1.电池厂商ID
    //ft24c1024_Read_Random(BATTERY_MANUFACTURE_ID,(uint8_t *)&temp,2);
    sendbuff[2] = 0x45;//temp & 0xff;
    //2.电池型号
    ft24c1024_Read_Random(BATTERY_MODEL,(uint8_t *)&temp,2);
    sendbuff[3] = temp & 0xff;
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
    temp = JY_Crc(sendbuff+2,sizeof(sendbuff)-2);
    sendbuff[0] = temp & 0xff;
    sendbuff[1] = (temp & 0xff00) >>8;

    JY_send_data(sendbuff,sizeof(sendbuff),JY_PARAMETER_ID);


}




static void JY_timer_timeout(void *parameter)
{
    static uint8_t by_time_cnt=0;
    by_time_cnt++;
    if(by_time_cnt % 8 ==0) //4s
    {
        rt_event_send(JY_event, JY_EVENT_PARAMETER);
        by_time_cnt =0;
    }
    else //if((by_time_cnt & 0x01) ==0 ) //500ms
    {
        rt_event_send(JY_event, JY_EVENT_REALTIME);
    }


}

// CAN定时发送任务
static void JY_timer_task(void)
{
    //rt_kprintf("Starting CAN baudrate detection...\n");


    // 创建检测帧发送定时器（5Hz = 200ms）
    JYcan_timer = rt_timer_create("JYbmstimer",
                                      JY_timer_timeout,
                                      RT_NULL,
                                      RT_TICK_PER_SECOND /2,  // 500ms
                                      RT_TIMER_FLAG_PERIODIC);

    if ( JYcan_timer) {
        // 启动定时器
        rt_timer_start(JYcan_timer);

        rt_kprintf("JY can timer start scusses \r\n");
    } else {
        rt_kprintf("JY can timer start Failed \r\n");
        rt_thread_mdelay(100);

    }
}


uint8_t JY_bms_delete()
{
    if(rt_timer_stop(JYcan_timer) != RT_EOK)
    {
        rt_kprintf("delete jy timer failure.\r\n");
        return 1;
    }

    if(rt_event_delete(JY_event) !=RT_EOK)
    {
        rt_kprintf("delete jy event failure.\r\n");
        return 2;
    }


    if(RT_EOK != rt_thread_delete(jy_th))
    {
        rt_kprintf("delete jy thread failure.\r\n");
        return 3;
    }

    return 0;

}



void JY_Bms_entry(void* parameter)
{
    rt_err_t result;

    JY_BMS_Init();

    // 创建系统事件集
    JY_event = rt_event_create("JY_bms_event", RT_IPC_FLAG_FIFO);
    if (JY_event == RT_NULL) {
        rt_kprintf("Create JY_event  failed!\n");
        //return -RT_ERROR;
    }


    JYSendHandShakeData();
    //打开定时器，周期触发事件
    JY_timer_task();

    while(1)
    {
        // 等待事件发生，永久等待
        result = rt_event_recv(JY_event,
                JY_EVENT_HANDSHAKE | JY_EVENT_REALTIME |JY_EVENT_PARAMETER ,
                              RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                              RT_WAITING_FOREVER, &jy_event_recv);

        if (result == RT_EOK)
        {
            if (jy_event_recv & JY_EVENT_HANDSHAKE)
            {
                rt_kprintf("JY_STATE_HANDSHAKE\r\n");
                JYSendHandShakeData();
            }
            else if(jy_event_recv & JY_EVENT_REALTIME)
            {
                rt_kprintf("JY_STATE_REALTIME\r\n");
                JYSendRealTimeData();
            }
            else if(jy_event_recv & JY_EVENT_PARAMETER)
            {
                rt_kprintf("JY_STATE_PARAMETER\r\n");
                JYSendParameterData();
            }


        }


    }

}


