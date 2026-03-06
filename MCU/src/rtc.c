/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-20     ep       the first version
 */
#include "rtc.h"


#define RTC_I2C_NAME            "i2c2" /* PWM设备名称 */

struct rt_i2c_bus_device *i2c_bus_rtc;

void RtcInit()
{

    i2c_bus_rtc = (struct rt_i2c_bus_device *)rt_device_find(RTC_I2C_NAME);
    if (i2c_bus_rtc == RT_NULL)
         rt_kprintf("can't find %s device!\n", RTC_I2C_NAME);

}




/********************************************************************
函 数 名： GetBM8563(void)
功 能：从 BM8563 的内部寄存器（时间、状态、报警等寄存器）读取数据
说 明：该程序函数用来读取 BM8563 的内部寄存器，譬如时间，报警，状态等寄存器
采用页写的方式，设置数据的个数为 no，no 参数设置为 1 就是单字节方式
调 用：Start_I2C()，SendByte()，RcvByte()，Ack_I2C()，Stop_I2C()
入口参数：slave_add（BM8563 从地址）， rigester（BM8563 内部寄存器地址）
*s（设置读取数据存储的指针）， len（传输数据的个数）
返 回 值：有，用来鉴定传输成功否
***********************************************************************/
uint8_t GetBM8563(uint8_t slave_add,uint8_t rigester,uint8_t *data,uint8_t len)
{
    struct rt_i2c_msg  msgs[2];
    rt_uint8_t send_buff[3]={0};

    rt_mutex_take(&i2c_bus_rtc->lock, 100);



    send_buff[0] = rigester;

    msgs[0].addr = slave_add;        // BQ76940 的 7 位地址
    msgs[0].flags = RT_I2C_WR;  // 读标志
    msgs[0].buf = send_buff;   // 数据缓冲区
    msgs[0].len = 1;            // 写 1 字节


    // 第二步：读取数据（读操作）
    msgs[1].addr = slave_add;        // BQ76940 的 7 位地址
    msgs[1].flags = RT_I2C_RD;  // 读标志
    msgs[1].buf = data;   // 数据缓冲区
    msgs[1].len = len;            // 读取 1 字节

    if (rt_i2c_transfer(i2c_bus_rtc, msgs, 2) == 2)
    {
        rt_mutex_release(&i2c_bus_rtc->lock);
        return 0;  // 读取成功
    }else
    {
        rt_mutex_release(&i2c_bus_rtc->lock);
        return 0xFF;       // 读取失败
    }


    return 0;
}

/********************************************************************
函 数 名：SetBM8563(void)
功 能：设置 BM8563 的内部寄存器（时间，报警等寄存器）
说 明：该程序函数用来设置 BM8563 的内部寄存器，譬如时间，报警，状态等寄存器
采用页写的方式，设置数据的个数为 no，no 参数设置为 1 就是单字节方式
调 用：Start_I2C()，SendByte()，Stop_I2C()
入口参数：slave_add（BM8563 从地址）， rigester（BM8563 内部寄存器地址）
*s（设置初始化数据的指针）， len（传输数据的个数）
返 回 值：有，用来鉴定传输成功否
***********************************************************************/
uint8_t SetBM8563(uint8_t slave_add,uint8_t rigester,uint8_t *s,uint8_t len)
{
    struct rt_i2c_msg  send_byte;
    rt_uint8_t send_buff[30]={0};

    rt_mutex_take(&i2c_bus_rtc->lock, 100);

    send_buff[0] = rigester;
    rt_strncpy((char *)send_buff+1,(const char *)s,len);

    send_byte.addr = slave_add;
    send_byte.flags = RT_I2C_WR;
    send_byte.len = len+1;
    send_byte.buf = send_buff;

    rt_i2c_transfer(i2c_bus_rtc, &send_byte, 1);

    // 释放设备锁
    rt_mutex_release(&i2c_bus_rtc->lock);

    return 0;
}

/********************************************************************
函 数 名：datajust(void)
功 能：将读出的时间数据的无关位屏蔽掉
说 明：BM8563 时钟寄存器中有些是无关位，可以将无效位屏蔽掉
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void datajust(rt_uint8_t *trans_buff)
{

    trans_buff[0] = trans_buff[0]&0x7f;
    trans_buff[1] = trans_buff[1]&0x7f;
    trans_buff[2] = trans_buff[2]&0x3f;
    trans_buff[3] = trans_buff[3]&0x3f;
    trans_buff[4] = trans_buff[4]&0x07;
    trans_buff[5] = trans_buff[5]&0x1f;
    trans_buff[6] = trans_buff[6]&0xff;

}

/********************************************************************
函 数 名：Set_Start_BM8563(void)
功 能：配置启动BM8563
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void Set_Start_BM8563(rt_uint8_t *trans_buff)
{
    rt_uint8_t bm_status;
    //printf_sz_hex(trans_buff,9);
    do
    {
        bm_status = SetBM8563(SLAVE_ADDRESS,0x00,trans_buff,0x09);//设置时间和日期
        //printf("设置时间\r\n");
      //  printf_sz_hex(trans_buff,9);
    }
    while(bm_status==0);
    //printf("设置成功\r\n");

}

/********************************************************************
函 数 名：Read_date(void)
功 能：读取时间
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void Read_date(rt_uint8_t * trans_buff)
{
    GetBM8563(SLAVE_ADDRESS, 0x02, trans_buff, DATE_SIZE);
    //datajust(trans_buff);

}

/********************************************************************
函 数 名：Read_date(void)
功 能：读取时间
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void SetDate(rt_uint8_t * trans_buff)
{
    SetBM8563(SLAVE_ADDRESS, 0x02, trans_buff, DATE_SIZE);

}

/********************************************************************
函 数 名：BCD_to_Dec(rt_uint8_t * bcd_buff,rt_uint8_t *dec_buff,rt_uint8_t len)
功 能：BCD码转换为10进制码
说 明：
调 用：
入口参数：rt_uint8_t * bcd_buff BCD码值表  ,rt_uint8_t *dec_buff  十进制码值表 ,rt_uint8_t len  转换长度
返 回 值：无
***********************************************************************/
void BCD_to_Dec(rt_uint8_t * bcd_buff,rt_uint8_t *dec_buff,rt_uint8_t len)
{
    rt_uint8_t var;

    for (var = 0; var < len; ++var) {
        dec_buff[var] = (bcd_buff[var] >>4 ) *10 + (bcd_buff[var] &0x0f);
    }
    return ;
}







