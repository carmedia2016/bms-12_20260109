/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-01     ep       the first version
 */
#include "bq76940.h"
#define BQ76940_I2C_BUS_NAME            "i2c1" /* PWM设备名称 */
#define BQ76940_ADDR (0x08)
extern BATTERY_INFO Battery_Sta;
//ship模式转normal模式  delay800ms
/*
 * P20   电压转换
 *  The process is as follows:
1. Periodically measure VSTACK.a. VSTACK = VAD × (R1 + R2) / R1
2. Read out all VCELL ADC readings from the BQ769x0 and apply the standard GAIN and OFFSET values stored in the BQ769x0.a. V(1) = GAIN x ADC1 + OFFSET, V(2) = GAIN x ADC2 + OFFSET, and so on
3. Sum up all VCELL values, VSUM.a. VSUM = V(1) + V(2) + V(3) …
4. Calculate GAIN2.
a. GAIN2 = VSTACK / VSUM


内部芯片温度   P21
VTSX = (ADC in Decimal) x 382 µV/LSB
RTS = (10,000 × VTSX) ÷ (3.3 – VTSX)



电池包电压 ：p22 总电压
V(BAT) = 4 × GAIN × ADC(cell) + (#Cells x OFFSET)


过压阈值  P23
a. OV_TRIP_FULL = (OV – ADCOFFSET) ÷ ADCGAINb.
UV_TRIP_FULL = (UV – ADCOFFSET) ÷ ADCGAIN


热敏电阻转换   P21
下列方程展示了如何利用TS1、TS2和TS3的14位ADC读数确定外部103AT热敏电阻的阻值：
VTSX = (十进制ADC值) × 382 µV/LSB (4)
RTS = (10,000 × VTSX) ÷ (3.3 – VTSX) (5)
 *
 *
 */

rt_uint8_t BQ76940_Write(rt_uint8_t register_addr,rt_uint8_t cmd);
rt_uint8_t read_bq76940_register(rt_uint8_t reg_addr);
rt_uint16_t  Get_Gain_Value(void);
rt_int8_t Get_Offset_Value(void);
rt_uint8_t  Caculate_CRC(const rt_uint8_t *data, rt_uint8_t length);
void Sort_Battery_voltage(rt_uint16_t *cell_voltage,rt_uint16_t cell_num);
float calculate_temperature(float resistance);
void read_mos_TS2_temperture(void);
void read_mos_TS3_temperture(void);
void read_current(void);
void  read_voltage(void);
void read_voltage_start(void);
void ClearOVState(void);
rt_uint16_t battery_sum_voltage=0;
rt_uint16_t TS1_temp = 0, TS2_temp = 0, TS3_temp = 0;

/**
 *
 * AFE初始化
 *
 */
void BQ76940_init(void)
{
    rt_uint8_t  rev_temp=0;
    //睡眠唤醒
    HAL_GPIO_WritePin(TS1_GPIO_Port, TS1_Pin, GPIO_PIN_SET);
    rt_thread_mdelay(10);

    BQ76940_into_normal();
    rt_thread_mdelay(5);
    BQ76940_Write(SYS_STAT_ADDRESS,0xFF);  // 清除异常标志位
    rt_kprintf("\r\n");
    rev_temp =read_bq76940_register(SYS_STAT_ADDRESS);
    if(rev_temp != 0x00)
    {
        rt_kprintf("%d device config failure!\n", SYS_STAT_ADDRESS);
    }

    rt_thread_mdelay(5);
    BQ76940_Write(CELLBAL1_ADDRESS,0x00);  // 1-5节电池均衡充使能    0x1B
    rt_kprintf("\r\n");
    rev_temp =read_bq76940_register(CELLBAL1_ADDRESS);
    if(rev_temp != 0x00)
    {
        rt_kprintf("%d device config failure! %d,balance_charge\r\n", CELLBAL1_ADDRESS,rev_temp);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(CELLBAL2_ADDRESS,0x00);  // 6-10节电池均衡充使能
    rt_kprintf("\r\n");
    rev_temp =read_bq76940_register(CELLBAL2_ADDRESS);
    if(rev_temp != 0x00)
    {
        rt_kprintf("%d device config failure! %d,balance_charge\r\n", CELLBAL2_ADDRESS,rev_temp);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(CELLBAL3_ADDRESS,0x00);  // 11-15节电池均衡充使能
    rev_temp =read_bq76940_register(CELLBAL3_ADDRESS);
    if(rev_temp != 0x00)
    {
        rt_kprintf("%d device config failure! %d,balance_charge\r\n", CELLBAL3_ADDRESS,rev_temp);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(SYS_CTRL1_ADDRESS,0x18);  // adc，电压采样使能，采集热敏电阻
    rev_temp =read_bq76940_register(SYS_CTRL1_ADDRESS);
    if(rev_temp != 0x10)
    {
        rt_kprintf("%d device config failure!\n", SYS_CTRL1_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(SYS_CTRL2_ADDRESS,0x20);  //启用库仑计单次计数， 开启CHG DSG
    rev_temp =read_bq76940_register(SYS_CTRL2_ADDRESS);
    if(rev_temp != 0x23)
    {
        rt_kprintf("%d device config failure!\n", SYS_CTRL2_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(PROTECT1_ADDRESS,0x80);  // CHG DSG阈值变高，延迟时间设置    短路保护 70us 440A  20260117
    rev_temp =read_bq76940_register(PROTECT1_ADDRESS);
    if(rev_temp != 0x82)
    {
        rt_kprintf("%d device config failure!\n", PROTECT1_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(PROTECT2_ADDRESS,0x4F);  // OCD时间，阈值设置
    rev_temp =read_bq76940_register(PROTECT2_ADDRESS);
    if(rev_temp != 0x4F   )
    {
        rt_kprintf("%d device config failure!\n", PROTECT2_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(PROTECT3_ADDRESS,0xB0);  // 欠压，过压延迟设置
    rev_temp =read_bq76940_register(PROTECT3_ADDRESS);
    if(rev_temp != 0xB0   )
    {
        rt_kprintf("%d device config failure!\n", PROTECT3_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(OV_TRIP_ADDRESS,0xD1);
    rev_temp =read_bq76940_register(OV_TRIP_ADDRESS);  //过压 4.4V
    if(rev_temp != 0xD1   )
    {
        rt_kprintf("%d device config failure!\n", OV_TRIP_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(UV_TRIP_ADDRESS,0x97);
    rev_temp =read_bq76940_register(UV_TRIP_ADDRESS);
    if(rev_temp != 0x97   )
    {
        rt_kprintf("%d device config failure!\n", UV_TRIP_ADDRESS);
    }
    rt_thread_mdelay(5);
    BQ76940_Write(CC_CFG_ADDRESS,0x19);
    rev_temp =read_bq76940_register(CC_CFG_ADDRESS);
    if(rev_temp != 0x19   )
    {
        rt_kprintf("%d device config failure!\n", CC_CFG_ADDRESS);
    }
    rt_thread_mdelay(5);
    //rt_thread_mdelay(100);

}

#if (BATTERY_NUM == 12)
uint8_t cell_battery_num[12]={0,1,2,4, 5,6,7,9, 10,11,12,14};
//0 1 2 4 5 6 7 9 10 11 12 14
//对应电池偏移
rt_uint8_t battery_number[12] ={0,2,4,8,10,12,14,18,20,22,24,28};
#elif (BATTERY_NUM == 14)
uint8_t cell_battery_num[14]={0,1,2,3,4, 5,6,7,8,9,10,11,12,14};
//0 1 2 4 5 6 7 9 10 11 12 14
//对应电池偏移
rt_uint8_t battery_number[14] ={0,2,4,6,8,10,12,14,16,18,20,22,24,28};

#endif


int8_t ntc_10k_temp[]=  {-20,     -10 ,    0,     10,      20,    30,   40,    50,     60,   70,     80,    90,    100,   110};
float ntc_10k_resist[]={68.237, 42.506 ,27.219, 17.926, 12.081, 8.315,5.834, 4.1610, 3.014, 2.228, 1.669, 1.270, 0.976, 0.759};

/**
 *
 * 读取电压值
 *
 */
void BQ76940_Read(void* parameter)
{
    rt_uint16_t i=0,temp1;

    //AFE 使能
    BQ76940_init();

    read_voltage_start();

    while(1)
    {
        i++;
        //读取状态寄存器

       if(i % 10 == 0)
       {
           temp1 =read_bq76940_register(SYS_STAT_ADDRESS);
           if(temp1 & 0x2D)
           {
               rt_kprintf("find %d error!\r\n*************************\r\n******************\r\n*******************", temp1);
               BQ76940_Write(SYS_STAT_ADDRESS,0x2D);  // 清除异常标志位
           }
           else if(temp1 & 0x02)
           {   //短路
               rt_kprintf("find %d error!  Short circuit!  \r\n*************************\r\n******************\r\n*******************", temp1);
               Battery_Sta.error_state |= BATTERY_SHORT_CITCUIT;
               Charge_Mos_Off();
               Discharge_Mos_Off();
           }
       }

       if(i % 20 == 0)
       {
           read_voltage();
       }
       if(i % 15 ==0)
       {
          read_current();
       }
       if(i % 50 ==0)
       {
          read_mos_TS2_temperture();
          read_mos_TS3_temperture();
       }

       if(i >= 300)
         i=1;


        rt_thread_mdelay(10);
    }
}

void get_voltage_value(uint16_t input[10], uint16_t output[4]) {
    int temp[10];
    memcpy(temp, input, sizeof(temp));

    // 部分排序：确保索引3-6的位置是正确的中间值
    for(int i = 3; i <= 6; i++) {
        for(int j = i + 1; j < 10; j++) {
            if(temp[j] < temp[i]) {
                int swap = temp[i];
                temp[i] = temp[j];
                temp[j] = swap;
            }
        }
    }

    // 复制中间4个值
    for(int i = 0; i < 4; i++) {
        output[i] = temp[3 + i];
    }
}

void read_voltage_start()
{
    rt_uint8_t temp1,temp2;
    rt_uint16_t u16_temp;
    rt_uint16_t gain=0;
    rt_int8_t offset=0;

    gain = Get_Gain_Value();
    rt_thread_mdelay(1);
    offset = Get_Offset_Value();
    rt_thread_mdelay(1);

    for (int var = 0; var < BATTERY_NUM; ++var) {
            temp1 = read_bq76940_register(VC1_HI_ADDRESS + battery_number[var]);
            temp1 &= 0x3f;
            temp2 = read_bq76940_register(VC1_LO_ADDRESS + battery_number[var]);
            u16_temp = temp1<<8 |temp2;
            Battery_Sta.battery_cell_voltage[var] = (uint32_t)gain *u16_temp/1000 +offset;
            rt_thread_mdelay(1);
    }

    Battery_Sta.battery_sum_voltage=0;
    //电池电压累加
    for (int var = 0; var < 12; ++var)
        Battery_Sta.battery_sum_voltage +=Battery_Sta.battery_cell_voltage[var];
}


void  read_voltage()
{
    rt_uint8_t temp1=0,temp2=0;
    rt_uint16_t gain=0;
    rt_int8_t offset=0;
    uint16_t v_temp[10]={0};
    uint32_t voltage_value=0;

    for (int var = 0; var < BATTERY_NUM; ++var) {
        for (int volt_var = 0; volt_var < 10; ++volt_var) {
            temp1 = read_bq76940_register(VC1_HI_ADDRESS + battery_number[var]);
            temp1 &= 0x3f;
            temp2 = read_bq76940_register(VC1_LO_ADDRESS + battery_number[var]);

            v_temp[volt_var] = temp1<<8 |temp2;
            gain = Get_Gain_Value();
            rt_thread_delay(2);
            offset = Get_Offset_Value();
            rt_thread_delay(2);
            v_temp[volt_var] = (uint32_t)gain *v_temp[volt_var]/1000 +offset;
            rt_thread_delay(3);
        }
        get_voltage_value(v_temp,v_temp);
        voltage_value =0;
        for(int i = 3;  i < 7; ++i) {
            voltage_value += v_temp[i];
        }
        Battery_Sta.battery_cell_voltage[var] = voltage_value>>2;
    }

    //读取总电压
#if 0
    temp1 = read_bq76940_register(BAT_HI_ADDRESS);
    temp2 = read_bq76940_register(BAT_LO_ADDRESS);
    battery_sum_voltage = temp1<<8 |temp2;
    battery_sum_voltage = 4 * gain * battery_sum_voltage + 12*offset;
#else

    Battery_Sta.battery_sum_voltage=0;
    //电池电压累加
    for (int var = 0; var < BATTERY_NUM; ++var)
    {
        Battery_Sta.battery_sum_voltage +=Battery_Sta.battery_cell_voltage[var];
        rt_kprintf("%d voltage:%d!\n", var,Battery_Sta.battery_cell_voltage[var]);
    }

#endif
    rt_kprintf("sum voltage:%d!\n", Battery_Sta.battery_sum_voltage);

}

 //读取电流
void read_current()
{
    rt_uint8_t temp1=0,temp2=0;
    rt_uint16_t current_temp=0;

    temp1 =read_bq76940_register(SYS_CTRL2_ADDRESS);
    temp1 &= 0x9f;
    temp1 |= 0x20;
    BQ76940_Write(SYS_CTRL2_ADDRESS,temp1);  //启用库仑计单次计数
    BQ76940_Write(SYS_STAT_ADDRESS,0x80);  // 清除cc完成标志位
    rt_thread_mdelay(300);
    temp1 = read_bq76940_register(CC_HI_ADDRESS);
    temp2 = read_bq76940_register(CC_LO_ADDRESS);
    current_temp = temp1 << 8| temp2;

    //rt_kprintf("VALUE ADC is %d \n", current_temp);

    if(current_temp <= 0x8000)
    {
#if (HARDWARE_WERSION == 10)
        Battery_Sta.battery_current = -current_temp * 18.568    ;//  adc *  8.44 uV /r
#else
        Battery_Sta.battery_current = -(current_temp -1)  * 84.4    ;//  adc *  8.44 uV /r
#endif
        rt_kprintf("current: %d mA!\n", (int)Battery_Sta.battery_current);
    }
    else
    {
        current_temp = 0x10000 -current_temp;

#if (HARDWARE_WERSION == 10)                                    //8.44 *10(-6)/(4 * 10(-4)) ->0.4毫欧 21.1 *0.88 = 18.568
        Battery_Sta.battery_current = current_temp * 18.568    ;//  adc *  8.44 uV /r
#else                                                           //8.44 *10(-6)/(1 * 10(-4)) ->0.1毫欧 84.4
        Battery_Sta.battery_current = (current_temp -1) * 84.4    ;//  adc *  8.44 uV /r
#endif

        rt_kprintf("current: %d mA!\n", (int)Battery_Sta.battery_current);
    }


}


void read_mos_TS2_temperture()
{
    rt_uint8_t temp1=0,temp2=0;
    rt_uint32_t ts_temp=0;
    float ts_temp_float=0;
    //读取 mos温度  Ts2 温度
    temp1 =read_bq76940_register(TS2_HI_ADDRESS);
    temp1 &= 0x3f;
    temp2 = read_bq76940_register(TS2_LO_ADDRESS);
    ts_temp = temp1<<8 |temp2;
    ts_temp_float =ts_temp * 0.000382;
    Battery_Sta.mos_chip_temperature1 = (ts_temp_float *10000) / (3.3 -ts_temp_float);
    Battery_Sta.mos_chip_temperature1 = calculate_temperature(Battery_Sta.mos_chip_temperature1/1000.0);
    rt_kprintf("TS2_TEMP temperature: %d !\n", (Battery_Sta.mos_chip_temperature1 *100));
}


void read_mos_TS3_temperture()
{
    rt_uint8_t temp1=0,temp2=0;
    rt_uint32_t ts_temp=0;
    float ts_temp_float=0;

    //读取 mos温度  Ts3 温度
    temp1 =read_bq76940_register(TS3_HI_ADDRESS);
    temp1 &= 0x3f;
    temp2 = read_bq76940_register(TS3_LO_ADDRESS);
    ts_temp = temp1<<8 |temp2;
    ts_temp_float =ts_temp * 0.000382;
    Battery_Sta.mos_chip_temperature2 = (ts_temp_float *10000) / (3.3 -ts_temp_float);
    Battery_Sta.mos_chip_temperature2 = calculate_temperature(Battery_Sta.mos_chip_temperature2/1000.0);
    rt_kprintf("TS3_TEMP temperature : %d !\n", (Battery_Sta.mos_chip_temperature2 *100));
}

float read_sum_Voltage()
{
    uint8_t temp1,temp2,gain,offset;
    uint16_t battery_sum_voltage;
    temp1 = read_bq76940_register(BAT_HI_ADDRESS);
    temp2 = read_bq76940_register(BAT_LO_ADDRESS);
    gain = Get_Gain_Value();
    offset = Get_Offset_Value();
    battery_sum_voltage = temp1<<8 |temp2;
    battery_sum_voltage = 4 * gain * battery_sum_voltage + 12*offset;

    return battery_sum_voltage;
}

//均衡充使能
void Enable_Equalizing_Charge(rt_uint16_t battery_cell_num)
{
    rt_uint8_t temp;
    rt_uint8_t rev_temp;



    if(battery_cell_num >= 0 && battery_cell_num <=4)
    {
        temp = read_bq76940_register(CELLBAL1_ADDRESS);
        temp |= 0x01 << (battery_cell_num);
        BQ76940_Write(CELLBAL1_ADDRESS,temp);  // 1-5节电池均衡充使能    0x1B
        rev_temp =read_bq76940_register(CELLBAL1_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge open failure! %d\n", CELLBAL1_ADDRESS,rev_temp);
        }
    }
    else if(battery_cell_num > 4 && battery_cell_num <= 9)
    {
        temp = read_bq76940_register(CELLBAL1_ADDRESS);
        temp |= 0x01 << (battery_cell_num -5);
        BQ76940_Write(CELLBAL2_ADDRESS,temp);  // 6-10节电池均衡充使能
        rev_temp =read_bq76940_register(CELLBAL2_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge open failure! %d\n", CELLBAL2_ADDRESS,rev_temp);
        }
    }
    else if(battery_cell_num > 9 && battery_cell_num <= 14)
    {
        temp = read_bq76940_register(CELLBAL1_ADDRESS);
        temp |= 0x01 << (battery_cell_num -10);
        BQ76940_Write(CELLBAL3_ADDRESS,temp);  // 10-15节电池均衡充使能
        rev_temp =read_bq76940_register(CELLBAL3_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge open failure! %d\n", CELLBAL3_ADDRESS,rev_temp);
        }
    }
}





void Disable_Equalizing_Charge(rt_uint16_t battery_cell_num)
{
    rt_uint8_t temp = 0x00;
    rt_uint8_t rev_temp;
    if(battery_cell_num>=1 && battery_cell_num <=5)
    {
        BQ76940_Write(CELLBAL1_ADDRESS,temp);  // 1-5节电池均衡充使能    0x1B
        rev_temp =read_bq76940_register(CELLBAL1_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge close failure! %d\n", CELLBAL1_ADDRESS,rev_temp);
        }
        else
            rt_kprintf("%d disable balance charge  %d\r\n",battery_cell_num,rev_temp);
    }
    else if(battery_cell_num>5 && battery_cell_num <=10)
    {
        BQ76940_Write(CELLBAL2_ADDRESS,temp);  // 6-10节电池均衡充使能
        rev_temp =read_bq76940_register(CELLBAL2_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge close failure! %d\n", CELLBAL2_ADDRESS,rev_temp);
        }
        else
            rt_kprintf("%d disable balance charge  %d\r\n",battery_cell_num,rev_temp);
    }
    else if(battery_cell_num>10 && battery_cell_num <=15)
    {
        BQ76940_Write(CELLBAL3_ADDRESS,temp);  // 10-15节电池均衡充使能
        rev_temp =read_bq76940_register(CELLBAL3_ADDRESS);
        if(rev_temp != temp)
        {
            rt_kprintf("%d device Equalizing_Charge close failure! %d\n", CELLBAL3_ADDRESS,rev_temp);
        }
        else
            rt_kprintf("%d disable balance charge  %d\r\n",battery_cell_num,rev_temp);
    }
}

void Disable_Equalizing_Charge_all()
{
    BQ76940_Write(CELLBAL1_ADDRESS,0x00);
    BQ76940_Write(CELLBAL2_ADDRESS,0x00);
    BQ76940_Write(CELLBAL3_ADDRESS,0x00);

}









/**
 *
 * 读取 BQ76940 寄存器
 *
 */
rt_uint8_t read_bq76940_register(rt_uint8_t reg_addr)
{
    struct rt_i2c_msg msgs[2];
    rt_uint8_t read_data = 0;

    struct rt_i2c_bus_device *i2c_bus_bq76940;
    i2c_bus_bq76940 = (struct rt_i2c_bus_device *)rt_device_find(BQ76940_I2C_BUS_NAME);
    if (i2c_bus_bq76940 == RT_NULL)
         rt_kprintf("can't find %s device!\n", BQ76940_I2C_BUS_NAME);
    // else
    //     rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);

    // 第一步：发送要读取的寄存器地址（写操作）
    msgs[0].addr = BQ76940_ADDR;        // BQ76940 的 7 位地址
    msgs[0].flags = RT_I2C_WR;  // 写标志
    msgs[0].buf = &reg_addr;    // 寄存器地址
    msgs[0].len = 1;            // 地址长度

    // 第二步：读取数据（读操作）
    msgs[1].addr = BQ76940_ADDR;        // BQ76940 的 7 位地址
    msgs[1].flags = RT_I2C_RD;  // 读标志
    msgs[1].buf = &read_data;   // 数据缓冲区
    msgs[1].len = 1;            // 读取 1 字节

    // 执行传输（这会自动生成重复起始条件）
    if (rt_i2c_transfer(i2c_bus_bq76940, msgs, 2) == 2)
    {
        return read_data;  // 读取成功
    }else
    {
        return 0xFF;       // 读取失败
    }
}

/**
 *
 * 写 BQ76940 寄存器
 *
 */
rt_uint8_t  BQ76940_Write(rt_uint8_t register_addr,rt_uint8_t cmd)
{

    rt_uint8_t temp[3]={0};
    rt_uint8_t send_buff[3]={0};
    temp[0] = register_addr;
    temp[1]=cmd;

//    * 查找I2C总线设备，获取I2C总线设备句柄 *
    struct rt_i2c_bus_device *i2c_bus_bq76940;
    i2c_bus_bq76940 = (struct rt_i2c_bus_device *)rt_device_find(BQ76940_I2C_BUS_NAME);
    if (i2c_bus_bq76940 == RT_NULL)
         rt_kprintf("can't find %s device!\n", BQ76940_I2C_BUS_NAME);
//     else
//         rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);

    send_buff[0] = BQ76940_ADDR <<1;
    send_buff[1] = register_addr;
    send_buff[2] = cmd;
    temp[2] = Caculate_CRC(send_buff,3);

    rt_i2c_master_send(i2c_bus_bq76940, BQ76940_ADDR, RT_I2C_WR,(const rt_uint8_t * )&temp, sizeof(temp));

    return 0;



}



/**
 *
 * BQ76940 进入运输模式
 *
 */
void BQ76940_into_ship(void)
{
    rt_uint8_t temp[3]={0x10,0x11,0x12};
    struct rt_i2c_bus_device *i2c_bus_bq76940;
    i2c_bus_bq76940 = (struct rt_i2c_bus_device *)rt_device_find(BQ76940_I2C_BUS_NAME);
    if (i2c_bus_bq76940 == RT_NULL)
         rt_kprintf("can't find %s device!\n", BQ76940_I2C_BUS_NAME);
     else
         rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);

    rt_i2c_master_send(i2c_bus_bq76940, BQ76940_ADDR, RT_I2C_WR,(const rt_uint8_t * )&temp, sizeof(temp));
}


/**
 *
 * BQ76940 进入正常工作模式
 *
 */
void BQ76940_into_normal(void)
{
    rt_uint8_t temp=0x10;
    struct rt_i2c_bus_device *i2c_bus_bq76940;
    i2c_bus_bq76940 = (struct rt_i2c_bus_device *)rt_device_find(BQ76940_I2C_BUS_NAME);
    if (i2c_bus_bq76940 == RT_NULL)
         rt_kprintf("can't find %s device!\n", BQ76940_I2C_BUS_NAME);
     else
         rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);

    rt_i2c_master_send(i2c_bus_bq76940, BQ76940_ADDR, RT_I2C_WR,(const rt_uint8_t * )&temp, sizeof(temp));
}



/**
 *
 * 获取 BQ76940 增益有效值
 *
 */
rt_uint16_t  Get_Gain_Value(void)
{
    rt_uint8_t gain1=0,gain2=0,gain_value;

    gain1 = read_bq76940_register(ADCGAIN1_ADDRESS);
    gain1 &= 0x0C;
    gain2 = read_bq76940_register(ADCGAIN2_ADDRESS);
    gain2 &= 0xE0;
    gain_value = (gain1 <<1) | (gain2 >> 5);

    return gain_value +365;
}



/**
 *
 * 读取 BQ76940 补偿值
 *
 */
rt_int8_t Get_Offset_Value(void)
{
    rt_uint8_t offset;
    offset =read_bq76940_register(ADCOFFSET_ADDRESS);
    if(offset < 0x80)
    {
        return offset;
    }else
    {
        return offset - 0x100;
    }

}


/**
 *
 * CRC校验
 * The CRC polynomial is x8 + x2 + x + 1, and the initial value is 0.
 */
rt_uint8_t  Caculate_CRC(const rt_uint8_t *data, rt_uint8_t length)
{
    rt_uint8_t crc = 0; // 初始值为0

    for (rt_uint8_t i = 0; i < length; i++) {
        crc ^= data[i]; // 与当前数据字节异或

        // 处理每个字节的8位
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) {
                // 如果最高位为1，则左移并与多项式异或
                crc = (crc << 1) ^ 0x07; // 多项式0x107去掉最高位后是0x07
            } else {
                // 否则只是左移
                crc = crc << 1;
            }
        }
    }

    return crc;
}


void Charge_Mos_On()
{
    uint8_t temp=0;
    temp =  read_bq76940_register(SYS_CTRL2_ADDRESS);
    if((temp & 0x01) ==0)
    {
        temp |= 0x01;
        BQ76940_Write(SYS_CTRL2_ADDRESS,temp);
    }
}

void Charge_Mos_Off()
{
    uint8_t temp=0;
    temp =  read_bq76940_register(SYS_CTRL2_ADDRESS);
    temp &= 0xFE;
    BQ76940_Write(SYS_CTRL2_ADDRESS,temp);
}

void Discharge_Mos_On()
{
    uint8_t temp=0;
    temp =  read_bq76940_register(SYS_CTRL2_ADDRESS);
    if((temp & 0x02) ==0)
    {
        temp |= 0x02;
        BQ76940_Write(SYS_CTRL2_ADDRESS,temp);
    }

}

void Discharge_Mos_Off()
{
    uint8_t temp=0;
    temp =  read_bq76940_register(SYS_CTRL2_ADDRESS);
    temp &= 0xFD;
    BQ76940_Write(SYS_CTRL2_ADDRESS,temp);
}


uint8_t Load_Dectect()
{
    uint8_t temp=0;
    temp =  read_bq76940_register(SYS_CTRL2_ADDRESS);
    if(temp & 0x80)
        return 1;
    else
        return 0;
}



void Sort_Battery_voltage(rt_uint16_t *cell_voltage,rt_uint16_t cell_num)
{
    rt_uint16_t temp_buff[BATTERY_NUM] ={0};
    uart_strcpy((char *)temp_buff,(const char *)cell_voltage,cell_num);
    for (int i = 0; i < cell_num - 1; i++) {
           // 标记是否发生交换，用于优化
           int swapped = 0;
           for (int j = 0; j < cell_num - i - 1; j++) {
               if (temp_buff[j] > temp_buff[j + 1]) {
                   // 交换元素
                   int temp = temp_buff[j];
                   temp_buff[j] = temp_buff[j + 1];
                   temp_buff[j + 1] = temp;
                   swapped = 1;
               }
           }

           // 如果这一轮没有交换，说明已经有序，提前结束
           if (!swapped) break;
       }

    Battery_Sta.single_cell_max_voltage = temp_buff[cell_num-1];
    Battery_Sta.single_cell_min_voltage = temp_buff[0];
}


float calculate_temperature(float resistance) {
    int i;
    int table_size = sizeof(ntc_10k_temp) / sizeof(ntc_10k_temp[0]);

    // 检查边界条件
    if (resistance >= ntc_10k_resist[0]) {
        return ntc_10k_temp[0]; // 超过上限，返回最低温度
    }
    if (resistance <= ntc_10k_resist[table_size - 1]) {
        return ntc_10k_temp[table_size - 1]; // 超过下限，返回最高温度
    }

    // 查找阻值所在的区间
    for (i = 0; i < table_size - 1; i++) {
        if (resistance <= ntc_10k_resist[i] && resistance >= ntc_10k_resist[i + 1]) {
            // 线性插值计算温度
            float temp_range = ntc_10k_temp[i + 1] - ntc_10k_temp[i];
            float resist_range = ntc_10k_resist[i] - ntc_10k_resist[i + 1];
            float ratio = (ntc_10k_resist[i] - resistance) / resist_range;

            return ntc_10k_temp[i] + ratio * temp_range;
        }
    }

    return -999.0; // 默认返回值
}







/**
 *
 * iic测试
 *
 */
uint8_t IIC_test(void)
{
    //rt_size_t  sent_len=0;

    /* 查找I2C总线设备，获取I2C总线设备句柄 */
    struct rt_i2c_bus_device *i2c_bus_bq76940;
    i2c_bus_bq76940 = (struct rt_i2c_bus_device *)rt_device_find(BQ76940_I2C_BUS_NAME);
    if (i2c_bus_bq76940 == RT_NULL)
    {
         rt_kprintf("can't find %s device!\n", BQ76940_I2C_BUS_NAME);
         return 1;
    }
     else
         rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);


    static int i=0;
    rt_uint8_t reg_addr[3] = {0x03,0x06,0x09};
    i++;
    if(i%2==0)
    {
      rt_i2c_master_send(i2c_bus_bq76940, 0x08, RT_I2C_IGNORE_NACK,( const rt_uint8_t * ) &reg_addr, sizeof(reg_addr));

        i=0;

    }
    return 0;
}











