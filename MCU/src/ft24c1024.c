/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-02     ep       the first version
 */
#include "ft24c1024.h"

//
#define FT24Cxx_I2C_NAME            "i2c2" /* PWM设备名称 */
#define FT24CXX_ADDR (0xA0 >> 1) //A0 A1 A2 connect GND





#define buff_size 250





rt_uint8_t  ft24c1024_Write_Byte(rt_uint16_t write_addr,rt_uint8_t data)
{
    struct rt_i2c_msg  send_byte;
    rt_uint8_t send_buff[4]={0};
//    * 查找I2C总线设备，获取I2C总线设备句柄 *
    struct rt_i2c_bus_device *i2c_bus_eeprom;
    i2c_bus_eeprom = (struct rt_i2c_bus_device *)rt_device_find(FT24Cxx_I2C_NAME);
    if (i2c_bus_eeprom == RT_NULL)
         rt_kprintf("can't find %s device!\n", FT24Cxx_I2C_NAME);
//     else
//         rt_kprintf("find %s device success!\n", BQ76940_I2C_BUS_NAME);


    send_buff[0] = (write_addr & 0xff00)>>8;
    send_buff[1] = write_addr & 0xff;
    send_buff[2] = data;

    send_byte.addr = FT24CXX_ADDR;
    send_byte.flags = RT_I2C_WR;
    send_byte.len = 3;
    send_byte.buf = send_buff;

    rt_i2c_transfer(i2c_bus_eeprom, &send_byte, 1);

    return 0;
}



rt_uint8_t  ft24c1024_Write_Page(rt_uint16_t write_addr,rt_uint8_t *data,rt_uint8_t lenth)
{
    struct rt_i2c_msg  send_byte;
    rt_uint8_t send_buff[64]={0};

    struct rt_i2c_bus_device *i2c_bus_eeprom;
    i2c_bus_eeprom = (struct rt_i2c_bus_device *)rt_device_find(FT24Cxx_I2C_NAME);
    if (i2c_bus_eeprom == RT_NULL)
         rt_kprintf("can't find %s device!\n", FT24Cxx_I2C_NAME);

    //rt_mutex_take(&i2c_bus_eeprom->lock, 100);

    if(lenth >64)
    {
        rt_kprintf("data is too much!\n");
        lenth = 64;
        return 1;
    }


    send_buff[0] = (write_addr & 0xff00)>>8;
    send_buff[1] = write_addr & 0xff;
    for(uint8_t num=0;num < lenth ;num++)
    {
        send_buff[2+num] = data[num];

    }
    //rt_strncpy((char *)send_buff+2,(const char *)data,lenth);


    send_byte.addr = FT24CXX_ADDR;
    send_byte.flags = RT_I2C_WR;
    send_byte.len = lenth+2;
    send_byte.buf = send_buff;

    rt_i2c_transfer(i2c_bus_eeprom, &send_byte, 1);

    // 释放设备锁
    //rt_mutex_release(&i2c_bus_eeprom->lock);
    return 0;
}

rt_uint8_t  ft24c1024_Read_Byte()
{
    uint8_t read_data=0;
    struct rt_i2c_msg  msgs;

    struct rt_i2c_bus_device *i2c_bus_eeprom;
    i2c_bus_eeprom = (struct rt_i2c_bus_device *)rt_device_find(FT24Cxx_I2C_NAME);
    if (i2c_bus_eeprom == RT_NULL)
         rt_kprintf("can't find %s device!\n", FT24Cxx_I2C_NAME);

    // 第二步：读取数据（读操作）
      msgs.addr = FT24CXX_ADDR;        // BQ76940 的 7 位地址
      msgs.flags = RT_I2C_RD;  // 读标志
      msgs.buf = &read_data;   // 数据缓冲区
      msgs.len = 1;            // 读取 1 字节

      // 执行传输（这会自动生成重复起始条件）
      if (rt_i2c_transfer(i2c_bus_eeprom, &msgs, 1) == 1)
      {
          return read_data;  // 读取成功
      }else
      {
          return 0xFF;       // 读取失败
      }

}


rt_uint8_t  ft24c1024_Read_Random(rt_uint16_t write_addr,rt_uint8_t *data,rt_uint8_t lenth)
{
    struct rt_i2c_msg  msgs[2];
    rt_uint8_t send_buff[3]={0};


    struct rt_i2c_bus_device *i2c_bus_eeprom;
    i2c_bus_eeprom = (struct rt_i2c_bus_device *)rt_device_find(FT24Cxx_I2C_NAME);
    if (i2c_bus_eeprom == RT_NULL)
         rt_kprintf("can't find %s device!\n", FT24Cxx_I2C_NAME);

    //rt_mutex_take(&i2c_bus_eeprom->lock, 100);



    send_buff[0] =  (write_addr & 0xff00) >>8;
    send_buff[1] = write_addr & 0xff;

    msgs[0].addr = FT24CXX_ADDR;        // BQ76940 的 7 位地址
    msgs[0].flags = RT_I2C_WR | RT_I2C_NO_STOP;  // 读标志
    msgs[0].buf = send_buff;   // 数据缓冲区
    msgs[0].len = 2;            // 写 1 字节

    // 第二步：读取数据（读操作）
    msgs[1].addr = FT24CXX_ADDR;        // BQ76940 的 7 位地址
    msgs[1].flags =  RT_I2C_RD;  // 读标志
    msgs[1].buf = data;   // 数据缓冲区
    msgs[1].len = lenth;            // 读取 1 字节

    if (rt_i2c_transfer(i2c_bus_eeprom, msgs, 2) == 2)
    {
        //rt_mutex_release(&i2c_bus_eeprom->lock);
        return 0;  // 读取成功
    }else
    {
        //rt_mutex_release(&i2c_bus_eeprom->lock);
        return 0xFF;       // 读取失败
    }

   // rt_i2c_master_recv(i2c_bus_eeprom,write_addr,RT_I2C_NO_READ_ACK,data,lenth);
    //rt_mutex_release(&i2c_bus_eeprom->lock);

}

void Ft24c1024_Init()
{
    struct rt_i2c_bus_device *i2c_bus_eeprom;
        i2c_bus_eeprom = (struct rt_i2c_bus_device *)rt_device_find(FT24Cxx_I2C_NAME);
        if (i2c_bus_eeprom == RT_NULL)
             rt_kprintf("can't find %s device!\n", FT24Cxx_I2C_NAME);

    rt_mutex_init(&i2c_bus_eeprom->lock, "ft24c1024_mutex", RT_IPC_FLAG_FIFO);  // 正确！


}


uint16_t GetSNLast16bit()
{
    uint16_t temp;
    //读取序列码
    ft24c1024_Read_Random(SERIAL_NUMBER+SN_SIZE-2,(uint8_t *)&temp,2);

    return temp;

}




