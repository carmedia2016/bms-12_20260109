/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-22     ep       the first version
 */

#include "WK_BMS_Flight_control.h"

rt_event_t vk_can_event;         // 系统事件集
static rt_timer_t can_send_timer;
extern rt_thread_t vk_th;
extern uint8_t bms_state;

extern BatteryPackManager battery_manager;
extern BatteryPackState g_pack_state;
#define CONTROLLER_ID      0x01 //控制器节点ID
#define CHARGE_ID          0x0F //充电器节点ID
uint8_t BMS_Node_id=0x0A;
uint8_t sha1_buf[20]={0};
uint8_t rev_len=0;
rt_uint32_t vk_event_recv;

// CAN ID位分配：
// 位26-28: Type (消息类型)
// 位20-25: MsgID (消息ID)
// 位17-19: Flag (固定111)
// 位11-16: DesNodeID (目标节点ID)
// 位5-10:  SrcNodeID (源节点ID)
// 位4:     SOF (包起始标志位)
// 位3:     EOF (包结束标志位)
// 位0-2:   Num (帧序号)

#define CAN_TYPE_DATA      0x0  // 000 - 数据类型
#define CAN_FLAG_FIXED     0x7  // 111 - 固定标志
// 生成CAN ID的函数

uint32_t can_id_set(uint8_t MsgID, uint8_t DesNodeID,
                    uint8_t SrcNodeID, uint8_t SOF,
                    uint8_t eof, uint8_t Num)
{
    uint32_t can_id = 0;

    // 检查输入参数的有效性
    if (MsgID > 0x3F) {        // 6位，最大0x3F
        MsgID = 0x3F;
    }
    if (DesNodeID > 0x3F) {   // 6位，最大0x3F
        DesNodeID = 0x3F;
    }
    if (SrcNodeID > 0x0E ) {   // 6位，最大0x3F  BMS电池id 0x0A-0x0E
        SrcNodeID = 0xE;
    }

    Num = (Num % 7) +1;


    // 组装CAN ID
    can_id |= (CAN_TYPE_DATA & 0x7) << 26;   // 位26-28: Type
    can_id |= (MsgID & 0x3F) << 20;         // 位20-25: MsgID
    can_id |= (CAN_FLAG_FIXED & 0x7) << 17;  // 位17-19: Flag (固定111)
    can_id |= (DesNodeID & 0x3F) << 11;    // 位11-16: DesNodeID
    can_id |= (SrcNodeID & 0x3F) << 5;     // 位5-10: SrcNodeID
    can_id |= (SOF & 0x1) << 4;              // 位4: SOF
    can_id |= (eof & 0x1) << 3;              // 位3: EOF
    can_id |= (Num & 0x7);                   // 位0-2: Num

    return can_id;
}


// 单帧传输的便捷函数 (SOF=1, EOF=1, Num=1)
uint32_t single_can_id(uint8_t MsgID, uint8_t DesNodeID, uint8_t SrcNodeID)
{
    return can_id_set(MsgID, DesNodeID, SrcNodeID, 1, 1, 1);
}

// 多帧传输的便捷函数
uint32_t multi_can_id(uint8_t MsgID, uint8_t DesNodeID,uint8_t SrcNodeID, uint8_t SOF,uint8_t eof, uint8_t Num)
{
    return can_id_set(MsgID, DesNodeID, SrcNodeID, SOF, eof, Num);
}

uint32_t multi_can_send(uint8_t MsgID, uint8_t DesNodeID,uint8_t SrcNodeID,uint8_t buff_len,uint8_t  *send_buff)
{
    uint32_t canid;
    uint8_t data_sent = 0;
    uint8_t total_frames =(buff_len + 7) / 8;
    uint32_t result = 0;

    for (uint8_t frame_num = 0; frame_num < total_frames; frame_num++) {
         // 设置正确的CAN ID
        uint8_t sof = (frame_num == 0) ? 1 : 0;
        uint8_t eof = (frame_num == total_frames - 1) ? 1 : 0;
        uint8_t num = frame_num ;
        canid = multi_can_id(MsgID,DesNodeID,SrcNodeID,sof,eof,num);

        //确定发送长度
        uint8_t frame_data_len;
        if (buff_len - data_sent >= 8) {
            frame_data_len = 8;
        } else {
            frame_data_len = buff_len - data_sent;
        }
        //发送数据
        if (can_send_data(canid, send_buff + data_sent, frame_data_len) != 0)
        {
            // 发送失败处理
            result |= (1 << frame_num); // 标记失败帧
        }

        data_sent += frame_data_len;
    }
    return result;

}


//判断是否是VKid
uint8_t IsVKBms(uint32_t id,uint8_t *rec_buf,uint8_t len)
{
    if(id == 0x3e5039)
        return true;
    /*
    if((id & (7 << 26)) ==0) //VK消息类型
    {
        if((id & (7 << 17)) ==0) //VK固定字符
        {
            if(((id & (0x3f << 5) >>5) == 0x01) || ((id & (0x3f << 5) >>5) == 0x0f)) //控制器/bms充电器
            {
                if(len ==2 && rec_buf[0]==0x56 && rec_buf[1] ==0x31)
                    return true;

            }

        }

    }
    */
    return false;

}

// 检查是否是发给当前节点的消息 (节点ID为0x0A)
int is_message_for_me(uint32_t can_id, uint8_t my_node_id)
{
    uint8_t des_node_id = (can_id >> 11) & 0x3F;
    return (des_node_id == my_node_id);
}

//发送波特率识别包
void Send_BaudRate_Detect()
{
    uint32_t canid;
    uint8_t send_buf[2]={0x56,0x31};

    canid = single_can_id(BAUD_RATE_DETECT_MSGID,CONTROLLER_ID,BMS_Node_id);

    can_send_data(canid, send_buf,sizeof(send_buf));
}

//发送实时信息包  5hz
void Send_Real_Time_Info()
{
    volatile uint32_t temp;
    uint8_t sum_send_buff[20+2*BATTERY_NUM]={0};
    uint16_t crc_temp;

    //总电压
    temp = Battery_Sta.battery_sum_voltage /10;
    sum_send_buff[2] = temp & 0xff;
    sum_send_buff[3] = (temp & 0xff00) >>8;

    //电流
    temp =(int)Battery_Sta.battery_current;
    sum_send_buff[4] = temp &0xff;
    sum_send_buff[5] = (temp & 0xff00) >>8;
    sum_send_buff[6] = (temp & 0xff0000) >>16;
    sum_send_buff[7] = (temp & 0xff000000) >>24;

    //电芯温度
    temp = (int)10 *(Battery_Sta.ntc1 > Battery_Sta.ntc2?
                    (Battery_Sta.ntc1 > Battery_Sta.ntc3 ? Battery_Sta.ntc1 : Battery_Sta.ntc3)
                    :(Battery_Sta.ntc2 > Battery_Sta.ntc3 ?Battery_Sta.ntc2:Battery_Sta.ntc3 ));
    sum_send_buff[8] = temp &0xff;
    sum_send_buff[9] = (temp & 0xff00) >>8;

    //mos温度
    temp = 10*(Battery_Sta.mos_chip_temperature1 >Battery_Sta.mos_chip_temperature2?
            Battery_Sta.mos_chip_temperature1 : Battery_Sta.mos_chip_temperature2);
    sum_send_buff[10] = temp &0xff;
    sum_send_buff[11] = (temp & 0xff00) >>8;
    //soc
    temp = 10 *g_pack_state.soc;
    sum_send_buff[12] = temp &0xff;
    sum_send_buff[13] = (temp & 0xff00) >>8;

    //电池组状态
    temp=0;
#if 1
    if(Battery_Sta.error_state & (BATTERY_OVERCURRENT | BATTERY_DIS_OVERCURRENT))
        temp |= 0x01;
    if(Battery_Sta.error_state & (BATTERY_VOLTAGE_HIGH | BATTERY_CELL_VOLTAGE_HIGH))
        temp |= 0x02;
    if(Battery_Sta.error_state & (BATTERY_VOLTAGE_LOW | BATTERY_CELL_VOLTAGE_LOW))
        temp |= 0x04;
    if(Battery_Sta.error_state & (BATTERY_CHARGE_TEMPERATURE_HIGH | BATTERY_DISCHARGE_TEMPER_HIGH))
        temp |= 0x08;
    if(Battery_Sta.error_state & (BATTERY_CHARGE_TEMPERATURE_LOW | BATTERY_DISCHARGE_TEMPER_LOW))
        temp |= 0x10;
    if(Battery_Sta.single_cell_max_voltage - Battery_Sta.single_cell_min_voltage >= 1000)
        temp |= 0x20;
    if(g_pack_state.soc <= 0.05)
        temp |= 0x40;
    if(g_pack_state.soh <= 0.7)
        temp |= 0x80;
    if(Battery_Sta.work_state == CHARGE_STATE && Battery_Sta.battery_current >= 250000)
        temp |= 0x100;
 #else
    static uint8_t testi =0;
    static uint8_t offseti =0;
    testi++;
    if(testi >=100)
    {
        testi =0;
        if(offseti < 9)
            offseti++;
        else
            offseti =0;
    }
    temp = 1<<offseti;

 #endif
    sum_send_buff[14] = temp &0xff;
    sum_send_buff[15] = (temp & 0xff00) >>8;
    sum_send_buff[16] = (temp & 0xff0000) >>16;
    sum_send_buff[17] = (temp & 0xff000000) >>24;





    //电池包电压
        VkBattertMessage(sum_send_buff+18);

    //crc
    crc_temp = Get_VK_Crc16(sum_send_buff+2,sizeof(sum_send_buff)-2);
    sum_send_buff[0] = crc_temp & 0xff;
    sum_send_buff[1] = (crc_temp & 0xff00) >>8;

    //数据发送
    multi_can_send(REALTIME_INFO_MSGID,CONTROLLER_ID,BMS_Node_id,sizeof(sum_send_buff),sum_send_buff);
}


//
void VkBattertMessage(uint8_t *data_buff)
{
    uint16_t temp;
    uint8_t *temp_add = data_buff;

    temp = BATTERY_NUM;
    temp_add[0] = temp &0xff;
    temp_add[1] = (temp & 0xff00) >>8;

    temp_add += 2;

    for (int var = 0; var < BATTERY_NUM ; ++var) {
        temp = Battery_Sta.battery_cell_voltage[var];
        temp_add[2 *var] = temp &0xff;
        temp_add[2 *var+1] = (temp & 0xff00) >>8;
    }
}
//发送电池包电压
void send_cell_voltage()
{
    uint8_t total_frames = (BATTERY_NUM + 1 + 3) / 4; //发送组数 电池数（1）+电池数量+3（ 向上取整）
    uint32_t canid;
    uint8_t current_battery = 0;
    uint16_t temp;
    uint8_t send_buf[8] = {0};

    for (uint8_t frame_num = 0; frame_num < total_frames; frame_num++) {
        rt_memset(send_buf, 0, sizeof(send_buf));
        uint8_t data_index = 0;

        // 第一帧包含电池数量
        if (frame_num == 0) {
            temp = BATTERY_NUM;
            send_buf[data_index++] = temp & 0xff;
            send_buf[data_index++] = (temp >> 8) & 0xff;
        }

        // 计算本帧能容纳的电池数量
        uint8_t cells_in_this_frame = (frame_num == 0) ? 3 : 4;
        cells_in_this_frame = (current_battery + cells_in_this_frame > BATTERY_NUM) ?
                             (BATTERY_NUM - current_battery) : cells_in_this_frame;

        // 填充电池电压数据
        for (uint8_t i = 0; i < cells_in_this_frame; i++) {
            temp = Battery_Sta.battery_cell_voltage[current_battery++];
            send_buf[data_index++] = temp & 0xff;
            send_buf[data_index++] = (temp >> 8) & 0xff;
        }

        // 设置正确的CAN ID参数
        //uint8_t sof = (frame_num == 0) ? 1 : 0;
        uint8_t eof = (frame_num == total_frames - 1) ? 1 : 0;
        uint8_t num = frame_num + 3; // 帧序号从3开始

        canid = multi_can_id(REALTIME_INFO_MSGID, CONTROLLER_ID, BMS_Node_id, 0, eof, num);
        can_send_data(canid, send_buf, data_index);
    }
}

//发送bms身份信息
void send_Basic_info01()
{
    uint8_t send_buf[82] = {0};
    uint16_t crc_temp;
    uint8_t temp=0;

    //读取有效数据
    //厂商信息 EnrichPower
    send_buf[2] =69;
    send_buf[3] =110;
    send_buf[4] =114;
    send_buf[5] =105;
    send_buf[6] =99;
    send_buf[7] =104;
    send_buf[8] =80;
    send_buf[9] =111;
    send_buf[10] =119;
    send_buf[11] =101;
    send_buf[12] =114;
    //电池型号信息
    send_buf[32] =65;
    send_buf[33] =77;
    send_buf[34] =78;
    send_buf[35] =49;
    if(BATTERY_NUM ==14)
        send_buf[36] =52;
    else if(BATTERY_NUM ==12)
        send_buf[36] =50;
    //sn
    ft24c1024_Read_Random(SERIAL_NUMBER,(uint8_t *)send_buf+42,SN_SIZE);
    //硬件版本
    temp = HARDWARE_WERSION;
    send_buf[62] = temp &0xff;
    send_buf[63] = (temp & 0xff00) >>8;
    //软件版本
    temp = SOFT_VERSION;
    send_buf[72] = temp &0xff;
    send_buf[73] = (temp & 0xff00) >>8;

    //crc
    crc_temp = Get_VK_Crc16(send_buf+2,sizeof(send_buf)-2);
    send_buf[0] = crc_temp & 0xff;
    send_buf[1] = (crc_temp & 0xff00) >>8;

    //发送数据
    multi_can_send(BATTERY_BASIC_INFO_MSGID_01,CONTROLLER_ID,BMS_Node_id,sizeof(send_buf),send_buf);
}

//发送bms基本信息
void send_Basic_info02()
{
    uint32_t canid;
    uint8_t send_buf[8] = {0};
    uint16_t temp=0;

    canid = single_can_id(BATTERY_BASIC_INFO_MSGID_02,CONTROLLER_ID,BMS_Node_id);
    //电池容量
    temp = BATTERY_CAPACITY/100;
    send_buf[0] = temp & 0xff;
    send_buf[1] = (temp & 0xff00)>>8 ;
    //放电倍率
    temp = BATTERY_DISCHARGE_RATE;
    send_buf[2] = temp & 0xff;
    send_buf[3] = (temp & 0xff00)>>8 ;
    //标称电压
    temp = CELL_STANDARD_VOLTAGE/10;
    send_buf[4] = temp & 0xff;
    send_buf[5] = (temp & 0xff00)>>8 ;
    //电池串数
    temp = BATTERY_NUM;
    send_buf[6] = temp & 0xff;
    send_buf[7] = (temp & 0xff00)>>8 ;

    can_send_data(canid, send_buf, 8);
}

//发送bms监控信息
void send_Bms_Monitor_info()
{
    uint8_t send_buf[24] = {0};
    uint16_t temp=0;
    uint16_t crc_temp;

    //电池健康度
    ft24c1024_Read_Random(EEP_BATTERY_SOH,(uint8_t *)&temp,1);
    send_buf[2] = temp & 0xff;
    send_buf[3] = (temp & 0xff00)>>8;
    //循环次数
    ft24c1024_Read_Random(EEP_BATTERY_CYCLE_NUMS,(uint8_t *)&temp,4);
    send_buf[4] = temp & 0xff;
    send_buf[5] = (temp & 0xff00)>>8;
    //过充次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERCHARGE,(uint8_t *)&temp,2);
    send_buf[6] = temp & 0xff;
    send_buf[7] = (temp & 0xff00)>>8;
    //过放次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERDISCHARGE,(uint8_t *)&temp,2);
    send_buf[8] = temp & 0xff;
    send_buf[9] = (temp & 0xff00)>>8;
    //过流次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERCURRENT,(uint8_t *)&temp,2);
    send_buf[10] = temp & 0xff;
    send_buf[11] = (temp & 0xff00)>>8;
    //过温次数
    ft24c1024_Read_Random(EEP_BATTERY_OVERTEMP,(uint8_t *)&temp,2);
    send_buf[12] = temp & 0xff;
    send_buf[13] = (temp & 0xff00)>>8;
    //soc
    ft24c1024_Read_Random(EEP_BATTERY_SOC,(uint8_t *)&temp,2);
    send_buf[14] = temp & 0xff;
    send_buf[15] = (temp & 0xff00)>>8;
    //soh
    ft24c1024_Read_Random(EEP_BATTERY_SOH,(uint8_t *)&temp,2);
    send_buf[16] = temp & 0xff;
    send_buf[17] = (temp & 0xff00)>>8;
    //充电容量  100mah
    ft24c1024_Read_Random(EEP_BATTERY_FULL_CAPACITY,(uint8_t *)&temp,2);
    temp /= 100;
    send_buf[18] = temp & 0xff;
    send_buf[19] = (temp & 0xff00)>>8;
    //剩余容量  100mah
    ft24c1024_Read_Random(EEP_BATTERRY_REMAIN_CAPACITY,(uint8_t *)&temp,2);
    temp /= 100;
    send_buf[20] = temp & 0xff;
    send_buf[21] = (temp & 0xff00)>>8;
    //电池内阻值 m欧
    //ft24c1024_Read_Random(0x1,(uint8_t *)&temp,2);
    temp = 10;
    send_buf[22] = temp & 0xff;
    send_buf[23] = (temp & 0xff00)>>8;

    //crc
    crc_temp = Get_VK_Crc16(send_buf+2,sizeof(send_buf)-2);
    send_buf[0] = crc_temp & 0xff;
    send_buf[1] = (crc_temp & 0xff00) >>8;

    //发送数据
    multi_can_send(BATTERY_MONITOR_INFO_MSGID,CONTROLLER_ID,BMS_Node_id,sizeof(send_buf),send_buf);
}

//设置sha1 密钥
void set_SHA1_key(uint8_t len)
{
    uint32_t canid;
    uint8_t send_buf[8] = {0};

    if(len > 20)
    {
        rt_kprintf("Set SHA1 failure, len is larger than 20\n");
        return;
    }

    //数据补齐
    if(len <20)
        ft24c1024_Read_Random(SHA1_A_ADD+len,sha1_buf+len,20-len);

    rt_strncpy((char *)send_buf,(char *)sha1_buf, 8);
    canid = multi_can_id(BMS_SHA1_KEY,CONTROLLER_ID,BMS_Node_id,1,0,1);
    can_send_data(canid, send_buf, 8);

    rt_strncpy((char *)send_buf, (char *)sha1_buf+8, 8);
    canid = multi_can_id(BMS_SHA1_KEY,CONTROLLER_ID,BMS_Node_id,0,0,2);
    can_send_data(canid, send_buf, 8);

    if(len == 12)
    {
        rt_strncpy((char *)send_buf,(char *) sha1_buf+16, 1);
        send_buf[1] = 0x41;
        send_buf[2] = 0x42;
        send_buf[3] = 0x43;

    }
    else
    {
        rt_strncpy((char *)send_buf, (char *)sha1_buf+16, 4);
    }

    ft24c1024_Write_Page(SHA1_A_ADD,sha1_buf,20);
    canid = multi_can_id(BMS_SHA1_KEY,CONTROLLER_ID,BMS_Node_id,0,1,3);
    can_send_data(canid, send_buf, 4);

}

//交互sha1密文
void communicate_sha1_ciphertext()
{
    uint32_t canid;
    uint8_t temp_buf[]="BatteryManagementSystem";
    uint8_t send_buf[20] = {0};
    sha1_optimized(temp_buf,sizeof(temp_buf),send_buf);

    canid = multi_can_id(BMS_SHA1_CIPHERTEXT,CONTROLLER_ID,BMS_Node_id,1,0,1);
    can_send_data(canid, send_buf, 8);
    canid = multi_can_id(BMS_SHA1_CIPHERTEXT,CONTROLLER_ID,BMS_Node_id,0,0,2);
    can_send_data(canid, send_buf+8, 8);
    canid = multi_can_id(BMS_SHA1_CIPHERTEXT,CONTROLLER_ID,BMS_Node_id,0,1,3);
    can_send_data(canid, send_buf+16,4);

}

/*
void set_can_baud11(uint16_t baud)
{
    uint32_t canid;
    uint8_t send_buf[] = {0x56,0x31};
    uint8_t res;

    if(baud == 500)
    {
        res = rt_device_control(can_dev, RT_CAN_CMD_SET_BAUD, (void *)CAN500kBaud);
        if (res != RT_EOK) {
            rt_kprintf("Set baud rate failed.\n");
        }
        canid = single_can_id(BAUD_RATE_DETECT_MSGID,CONTROLLER_ID,BMS_Node_id);
        can_send_data(canid, send_buf,2);
    }
    else {
        res = rt_device_control(can_dev, RT_CAN_CMD_SET_BAUD, (void *)CAN1MBaud);
        if (res != RT_EOK) {
            rt_kprintf("Set baud rate failed.\n");
        }
        canid = single_can_id(BAUD_RATE_DETECT_MSGID,CONTROLLER_ID,BMS_Node_id);
        can_send_data(canid, send_buf,2);
    }

}
*/

//设置canid
void set_bms_canid()
{
    BMS_Node_id ++;
    if(BMS_Node_id >= 0x0E)
        BMS_Node_id = 0X0E;
}



/* ========== CAN波特率检测相关函数 ========== */



//
static void VKBmstimeout(void *parameter)
{
    static uint8_t vk_time_cont=0;

    if(bms_state == NO_BMS)
    {
        vk_time_cont++;
        if(vk_time_cont % 5 ==0)
        {
            vk_time_cont=0;
            rt_event_send(vk_can_event, EVENT_BAUDRATE_SWITCH);

#ifdef VK_PRINTF

#endif
        }
        else
            rt_event_send(vk_can_event, EVENT_BAUDRATE_DETECT);

    }
    else if(bms_state == VK_BMS)
    {
        vk_time_cont=0;
        rt_event_send(vk_can_event, EVENT_NORMAL_WORK);

    }

}


// CAN波特率检测任务
static void can_timer_task(void)
{
    rt_kprintf("Starting CAN baudrate detection...\n");


    // 创建检测帧发送定时器（5Hz = 200ms）
    can_send_timer = rt_timer_create("vk_bms_timer",
                                      VKBmstimeout,
                                      RT_NULL,
                                      199,//RT_TICK_PER_SECOND / 5,  // 200ms
                                      RT_TIMER_FLAG_PERIODIC);

    if ( can_send_timer) {
        // 启动定时器
        rt_timer_start(can_send_timer);

        rt_kprintf("Baudrate detection timers started\n");
    } else {
        rt_kprintf("Failed to create detection timers\n");
        rt_thread_mdelay(100);
        //rt_event_send(can_event, EVENT_BAUDRATE_DETECT);
    }
}

/*
// 停止波特率检测
static void stop_baudrate_detection(void)
{

    if (can_send_timer) {
        rt_timer_stop(can_send_timer);
        rt_timer_delete(can_send_timer);
        can_send_timer = RT_NULL;
    }

    //rt_kprintf("Baudrate detection stopped, locked at: %d\n", current_baudrate);
}
*/

// 处理正常工作状态下的CAN帧
void CAN_data_processing(struct rt_can_msg *msg)
{
    // 根据CAN ID映射到不同的事件
    uint8_t  temp_id = (msg->id >> 20) & 0x3f;
    switch(temp_id)
    {
        case 0x03:  // 示例：通信应答3对应的CAN ID
            rt_event_send(vk_can_event, EVENT_BASIC_INFO_MSGID_01);
            break;
        case 0x04:  // 通信应答4
            rt_event_send(vk_can_event, EVENT_BASIC_INFO_MSGID_02);
            break;
        case 0x05:  // 通信应答5
            rt_event_send(vk_can_event, EVENT_MONITOR_INFO_MSGID);
            break;
        case 0x06:  // 通信应答6
            if((msg->id & 0x07) == 1)//起始帧
            {
                rt_strncpy((char *)sha1_buf,(char *) msg->data, msg->len);
                rev_len = msg->len;
            }
            else if((msg->id & 0x07) == 2)
            {
                 rt_strncpy((char *)sha1_buf+8,(char *) msg->data, msg->len);
                 rev_len += msg->len;
            }
            else if((msg->id & 0x07) == 3)
            {
                rt_strncpy((char *)sha1_buf+16,(char *) msg->data, msg->len);
                rev_len += msg->len;
            }
            if(msg->id & 0x08) //结束帧
                rt_event_send(vk_can_event, EVENT_SHA1_KEY);
            break;
        case 0x07:  // 通信应答7
            rt_event_send(vk_can_event, EVENT_SHA1_CIPHERTEX);
            break;
        case 0x08:  // 通信应答8
            rt_event_send(vk_can_event, EVENT_MOS_CONTROL);
            break;
        default:
            // 其他CAN帧处理
            break;
    }
}


/* ========== 通信应答处理函数 ========== */

// 通信应答处理函数
static void process_communication_ack(rt_uint32_t event)
{
    rt_kprintf("Processing communication ACK: ");

    switch(event) {
        case EVENT_BASIC_INFO_MSGID_01:
            rt_kprintf("Battery Basic info 01\n");
            send_Basic_info01();
            break;

        case EVENT_BASIC_INFO_MSGID_02:
            rt_kprintf("Battery Basic info 02\n");
            send_Basic_info02();
            break;

        case EVENT_MONITOR_INFO_MSGID:
            rt_kprintf("Send Monitor info \n");
            send_Bms_Monitor_info();
            break;

        case EVENT_SHA1_KEY:
            rt_kprintf("Set SHA1 Key \n");
            set_SHA1_key(rev_len);
            break;

        case EVENT_SHA1_CIPHERTEX:
            rt_kprintf("SHA1 COMPETELE\n");
            communicate_sha1_ciphertext();
            break;

        case EVENT_MOS_CONTROL:
            rt_kprintf("Mos Control \n");
            //process_config_update_ack();
            break;

        default:
            rt_kprintf("Unknown ACK\n");
            break;
    }
}

/*******************     CRC 校验 **************************/
// CRC高位字节值表
const uint8_t auchCRCHi[] =
{
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40
};
// CRC 低位字节值表
const uint8_t auchCRCLo[] =
{
    0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7,
    0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E,
    0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09, 0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9,
    0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC,
    0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
    0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32,
    0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D,
    0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A, 0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38,
    0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF,
    0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
    0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1,
    0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4,
    0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F, 0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB,
    0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA,
    0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
    0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0,
    0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97,
    0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C, 0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E,
    0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89,
    0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
    0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83,
    0x41, 0x81, 0x80, 0x40
};
// puchMsg:要校验的数组
// usDataLen:校验的长度
//返回值:CRC16码
uint16_t Get_VK_Crc16(uint8_t *puchMsg, uint16_t usDataLen)
{
    uint8_t uchCRCHi = 0xFF; //高CRC 字节初始化
    uint8_t uchCRCLo = 0xFF; //低CRC 字节初始化
    uint32_t uIndex;         // CRC 循环中的索引
    while (usDataLen--)      //传输消息缓冲区
    {
        uIndex = uchCRCLo ^ *puchMsg++; //计算CRC
        uchCRCLo = uchCRCHi ^ auchCRCHi[uIndex];
        uchCRCHi = auchCRCLo[uIndex];
    }
    return (uchCRCHi << 8 | uchCRCLo);
}



uint8_t VK_bms_delete()
{
    if(rt_timer_stop(can_send_timer) != RT_EOK)
    {
        rt_kprintf("delete VK timer failure.\r\n");
        return 1;
    }

    if(rt_event_delete(vk_can_event) !=RT_EOK)
    {
        rt_kprintf("delete VK event failure.\r\n");
        return 2;
    }


    if(RT_EOK != rt_thread_delete( vk_th))
    {
        rt_kprintf("delete vk thread failure.\r\n");
        return 3;
    }

    return 0;
}

//飞控协议进程
void VK_Bms_entry(void* parameter)
{

    rt_err_t result;
    //can_init();

    // 创建系统事件集
    vk_can_event = rt_event_create("sys_evt", RT_IPC_FLAG_FIFO);
    if (vk_can_event == RT_NULL) {
        rt_kprintf("Create can event failed!\n");
        //return -RT_ERROR;
    }


    can_timer_task();


    while (1) {
        // 等待事件发生，永久等待
        result = rt_event_recv(vk_can_event,
                              EVENT_BAUDRATE_DETECT | EVENT_NORMAL_WORK |
                              EVENT_COMM_ACK_ALL | EVENT_BAUDRATE_SWITCH,
                              RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                              RT_WAITING_FOREVER, &vk_event_recv);

        if (result == RT_EOK)
        {
#ifdef VK_PRINTF
            rt_kprintf("event ok ...................\r\n\r\n");
#endif

            if (vk_event_recv & EVENT_BAUDRATE_DETECT)
           {
               rt_kprintf("EVENT_BAUDRATE_DETECT\r\n");
               Send_BaudRate_Detect();
           }
           else if(vk_event_recv & EVENT_NORMAL_WORK)
           {
               rt_kprintf("EVENT_NORMAL_WORK\r\n");
               Send_Real_Time_Info();
           }

           if(vk_event_recv & EVENT_COMM_ACK_ALL)
           {
#ifdef VK_PRINTF
                rt_kprintf("Transition to COMM_PROCESSING state\n");
#endif
                // 处理通信应答
                process_communication_ack(vk_event_recv);
           }

        }


/*
            switch (current_state)
            {
                case SYSTEM_STATE_INIT:
                    rt_kprintf("System INIT state\n");
                    if (event_recv & EVENT_BAUDRATE_DETECT)
                    {
                        current_state = SYSTEM_STATE_BAUDRATE_DETECT;
                        rt_kprintf("Transition to BAUDRATE_DETECT state\n");
                        can_timer_task();
                    }
                    break;

                case SYSTEM_STATE_BAUDRATE_DETECT:

                    if (event_recv & EVENT_NORMAL_WORK)
                    {
                        // 接收到有效CAN帧，波特率检测成功
                        //stop_baudrate_detection();
                        current_state = SYSTEM_STATE_NORMAL_WORK;
                        rt_kprintf("Transition to NORMAL_WORK state\n");

                        // 发送正常事件，开始正常工作
                        rt_event_send(can_event, EVENT_NORMAL_WORK);
                    } else if (event_recv & EVENT_BAUDRATE_DETECT )
                    {
                        if( can_send_timer == RT_NULL)
                        {
                            // 重试波特率检测
                            //can_baudrate_detect_task();
                        }

#ifdef VK_PRINTF
                        rt_kprintf("BAUDRATE_DETECT state\n");
#endif
                    }
                    else if(event_recv & EVENT_BAUDRATE_SWITCH)
                    {
                        baud_switch_time++;
                        if(baud_switch_time %2 ==0)
                        {
                            baud_switch_time=0;
                            //设置波特率 500k
                            set_can_baud(500);
                        }
                        else
                            set_can_baud(1000); //设置波特率1000k
#ifdef VK_PRINTF
                        rt_kprintf("BAUDRATE_SWITCH\n");
#endif
                        Send_BaudRate_Detect();
                    }
                    break;

                case SYSTEM_STATE_NORMAL_WORK:
                    if (event_recv & EVENT_NORMAL_WORK)
                    {
                        // 正常工作模式

                    } else if (event_recv & EVENT_COMM_ACK_ALL) {
                        current_state = SYSTEM_STATE_COMM_PROCESSING;


                        // 处理完成后回到正常工作状态
                        current_state = SYSTEM_STATE_NORMAL_WORK;
#ifdef VK_PRINTF
                        rt_kprintf("Return to NORMAL_WORK state\n");
#endif
                    }
                    break;

                case SYSTEM_STATE_COMM_PROCESSING:
                    // 临时状态，在处理通信应答时使用
                    // 处理完成后会立即返回NORMAL_WORK状态
                    break;

                default:
                    rt_kprintf("Unknown state: %d\n", current_state);
                    break;
            }
        }

        //Send_Real_Time_Info();
*/
        rt_thread_mdelay(10);
    }
}

