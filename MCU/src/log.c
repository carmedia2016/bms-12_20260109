/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-19     ep       the first version
 */



#include "log.h"


static rt_timer_t log_timer;
extern BatteryPackManager battery_manager;
extern float_t g_remain_capality;
uint32_t times=0;
uint8_t send_log_state=0;
uint8_t send_version_state =0;
bool log_state =0;

void log_init(void);
rt_uint16_t Cal_crc(uint8_t *data,uint8_t len);
int bytes_turn_to_hex_buffer(const unsigned char *data, int data_len, char *output);
static void log_timer_task(void);

//#define IIC_TECT

void log_record(void* parameter)
{
    FLASH_Init();
    RtcInit();
    log_init();
    log_timer_task();

    //uint8_t dated[DATE_SIZE]={0};

    while(1)
    {
#ifdef IIC_TECT
        uint8_t write_add = LOG_NEXT_ADDRESS;
        uint8_t write_buff[5]={0xf5,0x02,0x03,0x04,0x05};
        uint8_t read_buff[5]={0};
        uint8_t time[7]={0};

        ft24c1024_Read_Random(write_add,read_buff,sizeof(read_buff));
        rt_thread_delay(500);
        ft24c1024_Write_Page(write_add,write_buff,sizeof(write_buff));
        rt_thread_delay(500);
        ft24c1024_Read_Random(write_add,read_buff,sizeof(read_buff));
        rt_thread_delay(500);
        for(uint8_t i=0; i<5;i++)
        {
            ft24c1024_Read_Random(write_add+i,read_buff+i,1);
            rt_thread_delay(50);
        }

        Read_date(time);
        rt_thread_delay(500);
    }
#else

        //if(Battery_Sta.work_state == CHARGE_STATE || Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE)
        {
            //log_state =1;
            if(send_log_state ==0 && log_state)
            {
                log_kprintf("log start \r\n");
                log_wtite();
                log_state = 0;
            }
        }

        if(send_log_state)
        {
            read_log();
            send_log_state=0;
        }

        if(send_version_state)
        {
            ReadVersion();
            send_version_state =0;
        }

        rt_thread_mdelay(100);
    }
#endif

}





static void log_timeout(void *parameter)
{
    log_state=1;

}


static void log_timer_task(void)
{
    // 创建检测帧发送定时器
    log_timer = rt_timer_create("log_send",
                                      log_timeout,
                                      RT_NULL,
                                      RT_TICK_PER_SECOND*61 ,  // 1s *60
                                      RT_TIMER_FLAG_PERIODIC);

    if ( log_timer) {
        // 启动定时器
        rt_timer_start(log_timer);

        rt_kprintf("log timer started\n");
    } else {
        rt_kprintf("Failed to create log timer\n");
    }
}









//事件写入是否跨扇区
uint8_t Is_more_than_4k(uint32_t writeadd)
{
    uint32_t temp;

    if(writeadd > LOG_END_ADDRESS)
        return -1;

    temp = writeadd & 0xfff;    //writeadd % SECTOR_ERESER_SIZE;
    temp = SECTOR_ERESER_SIZE - temp;

    if(temp >=LOG_BYTES)
        return 0;
    else
        return -1;
}


//日志记录初始化
void log_init()
{
    uint8_t data[]={0x01,0x14,0x16,0x25,0x04,0x12,0x25};
    uint8_t sn[SN_SIZE]={0x49 ,0x50,0x51,0x52,0x53,0x54,0x55,0x56};
    volatile uint32_t init_temp=0;
    rt_thread_mdelay(1000);
    for (int var = 0; var < 5; ++var) {
        Flash_Read_Data(INIT_CHECK,(uint8_t *)&init_temp,sizeof(init_temp));
        if(init_temp != CHECK_NUM)
        {
            rt_thread_mdelay(100);
        }
    }

    //SetDate(data);

    if(init_temp != CHECK_NUM)
    {
        //flash
        Flash_Secter_Erase(INIT_CHECK);
        rt_thread_mdelay(5);
        Flash_Secter_Erase(LOG_START_ADDRESS);
        rt_thread_mdelay(5);

        //Flash_Chip_Erase();
        Flash_Read_Data(INIT_CHECK,(uint8_t *)&init_temp,sizeof(init_temp));
        init_temp = CHECK_NUM;
        Flash_Page_Write(INIT_CHECK,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        Flash_Read_Data(INIT_CHECK,(uint8_t *)&init_temp,sizeof(init_temp));


        //eeprom
        init_temp = 0;
        ft24c1024_Write_Page(LOG_CURRENT_NUM,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        ft24c1024_Write_Page(EEP_BATTERY_CYCLE_NUMS,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        ft24c1024_Write_Page(LOG_MAX_STATE,(uint8_t *)&init_temp,1);
        rt_thread_mdelay(5);
        init_temp = LOG_START_ADDRESS;
        ft24c1024_Write_Page(LOG_NEXT_ADDRESS,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        uint32_t next_add_temp=0;
        ft24c1024_Read_Random(LOG_NEXT_ADDRESS,(uint8_t *)&next_add_temp,sizeof(next_add_temp));
        rt_thread_mdelay(5);
        ft24c1024_Write_Page(SERIAL_NUMBER,sn,SN_SIZE);
        rt_thread_mdelay(5);
        init_temp =14;
        ft24c1024_Write_Page(BATTERY_MODEL,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        init_temp =0xeb;
        ft24c1024_Write_Page(BATTERY_MANUFACTURE_ID,(uint8_t *)&init_temp,sizeof(init_temp));
        rt_thread_mdelay(5);
        SetDate(data);
        rt_thread_mdelay(5);
    }


}



void log_wtite()
{
    uint8_t log_buff[LOG_BYTES]={0};
    uint8_t date[DATE_SIZE]={0};
    uint16_t log_temp;
    static uint32_t last_add=0;
    volatile static uint32_t u32_temp;

    if(LOG_CRC+1 > LOG_BYTES )
    {
        rt_kprintf("log error \r\n");
         return ;
    }


//读取时间 1s
    Read_date(date);
    rt_thread_mdelay(5);
   //年月日时分  循环次数  电压 电流 容量 温度 c1 - c12
    log_buff[LOG_YEAR] = date[6];
    log_buff[LOG_MONTH] = date[5];
    log_buff[LOG_DAY] = date[3];
    log_buff[LOG_HOUR] = date[2];
    log_buff[LOG_MINUTE] = date[1];
    //循环次数
    ft24c1024_Read_Random(EEP_BATTERY_CYCLE_NUMS,(uint8_t *)log_buff+LOG_CYCLE_NUMS,2);
    //
    log_temp = Battery_Sta.battery_sum_voltage/10;
    log_buff[LOG_SUM_VOLTAGE] = (log_temp & 0xff);
    log_buff[LOG_SUM_VOLTAGE + 1] = (log_temp & 0xff00) >>8;

    log_temp = (int)Battery_Sta.battery_current/10;
    log_buff[LOG_SUM_CURRENT] = (log_temp & 0xff);
    log_buff[LOG_SUM_CURRENT + 1] = (log_temp & 0xff00) >>8;

    log_temp = g_remain_capality;
    log_buff[LOG_CAPACITY] = (log_temp & 0xff);
    log_buff[LOG_CAPACITY + 1] = (log_temp & 0xff00) >>8;

    log_temp = 50+(Battery_Sta.ntc1 > Battery_Sta.ntc2?(Battery_Sta.ntc1 > Battery_Sta.ntc3 ? Battery_Sta.ntc1 : Battery_Sta.ntc3):(Battery_Sta.ntc2 > Battery_Sta.ntc3 ?Battery_Sta.ntc2:Battery_Sta.ntc3 ));
    log_buff[LOG_BATTERY_TEMPER] = log_temp & 0xff;
    //log_buff[LOG_BATTERY_TEMPER + 1] = (log_temp & 0xff);

    rt_strncpy((char *)log_buff+LOG_CELL_BATTERY,(char *)Battery_Sta.battery_cell_voltage,sizeof(Battery_Sta.battery_cell_voltage));
    //异常状态
    log_temp = Battery_Sta.error_state;
    log_buff[LOG_EVENT] = (log_temp & 0xff);
    log_buff[LOG_EVENT + 1] = (log_temp & 0xff00) >>8;
    //crc
    log_temp = Cal_crc(log_buff,LOG_BYTES-2);
    log_buff[LOG_CRC] = (log_temp & 0xff);
    log_buff[LOG_CRC+1] = (log_temp & 0xff00) >>8;

    rt_thread_mdelay(5);
    u32_temp=0;
    ft24c1024_Read_Random(LOG_NEXT_ADDRESS,(uint8_t *)&u32_temp,sizeof(u32_temp));
    /*
    if(u32_temp ==0)
    {
        for(uint8_t read_fail=0;read_fail <10;read_fail++)
        {
            rt_thread_mdelay(10);
            ft24c1024_Read_Random(LOG_NEXT_ADDRESS,(uint8_t *)&u32_temp,sizeof(u32_temp));
            if(u32_temp !=0)
                break;
        }

    }
    */
    if(last_add != u32_temp && last_add !=0)
        u32_temp = last_add;

    rt_thread_mdelay(5);
    log_kprintf("current add :%d \r\n",u32_temp);
    //判断是否会扇区溢出
    if(Is_more_than_4k(u32_temp) !=0)
      u32_temp = (u32_temp & 0xfffff000) + SECTOR_ERESER_SIZE;
    //是否需要擦除扇区
    if((u32_temp & 0xfff) ==0)
        Flash_Secter_Erase(u32_temp);
    //日志记录
    Flash_Write(u32_temp,log_buff,LOG_BYTES);
    char log_char_buff[2 *LOG_BYTES]={0};
    bytes_turn_to_hex_buffer(log_buff,LOG_BYTES,log_char_buff);
    log_kprintf("%s \r\n",log_char_buff);

    //crc校验  读出来
    Flash_Read_Data(u32_temp,log_buff,LOG_BYTES-2);
    log_temp = Cal_crc(log_buff,LOG_BYTES-2);
    if(log_buff[LOG_CRC] != (log_temp & 0xff) ||
       log_buff[LOG_CRC+1] != ((log_temp & 0xff00) >>8))
    {
        rt_kprintf("log crc error \r\n");
    }
    //设置下一次写入地址
    u32_temp +=  LOG_BYTES;
    if(u32_temp >= LOG_END_ADDRESS)
    {
        u32_temp = LOG_START_ADDRESS;
        log_temp=0x01;
        ft24c1024_Write_Page(LOG_MAX_STATE,(uint8_t *)&log_temp,1);
        rt_thread_delay(5);
        log_kprintf("log max \r\n");
    }
    ft24c1024_Write_Page(LOG_NEXT_ADDRESS,(uint8_t *)&u32_temp,sizeof(u32_temp));
    rt_thread_delay(5);
    ft24c1024_Read_Random(LOG_NEXT_ADDRESS,(uint8_t *)&u32_temp,sizeof(u32_temp));
    last_add = u32_temp;
    log_kprintf("next add :%d \r\n",u32_temp);
    //计算日志数量
    ft24c1024_Read_Random(LOG_CURRENT_NUM,(uint8_t *)&u32_temp,sizeof(u32_temp));
    rt_thread_delay(5);
    ft24c1024_Read_Random(LOG_MAX_STATE,(uint8_t *)&log_temp,1);
    rt_thread_delay(5);
    if(!log_temp)
    {
        u32_temp++;
        ft24c1024_Write_Page(LOG_CURRENT_NUM,(uint8_t *)&u32_temp,sizeof(u32_temp));
    }
}




void read_log()
{
    uint8_t log_buff[LOG_BYTES]={0};
    char log_char_buff[2 *LOG_BYTES]={0};
    volatile uint32_t u32_log_add = 0;
    uint16_t u16_log_temp = 0,u16_sector_num=1;


    ft24c1024_Read_Random(LOG_NEXT_ADDRESS,(uint8_t *)&u32_log_add,sizeof(u32_log_add));
    rt_thread_delay(5);
    ft24c1024_Read_Random(LOG_MAX_STATE,(uint8_t *)&u16_log_temp,1);
    if(u16_log_temp > 0)
    {
        u16_sector_num += ((LOG_END_ADDRESS - LOG_START_ADDRESS) >> 12) ;//0x1000
        for (int var = 0; var < u16_sector_num; ++var)
        {
            while((u32_log_add & 0xfff))
            {
                u32_log_add -= LOG_BYTES;
                Flash_Read_Data(u32_log_add,log_buff,LOG_BYTES);
                bytes_turn_to_hex_buffer(log_buff,LOG_BYTES,log_char_buff);
                log_kprintf("%s \r\n",log_char_buff);
                //rt_thread_mdelay(5);
            }
            //循环读
            if(u32_log_add == LOG_START_ADDRESS)
            {
                u32_log_add =LOG_END_ADDRESS;
                u32_log_add -= (SECTOR_ERESER_SIZE % LOG_BYTES);
            }
            else
                u32_log_add -= (SECTOR_ERESER_SIZE % LOG_BYTES);

        }
    }
    else
    {
        //ft24c1024_Read_Random(LOG_CURRENT_NUM,(uint8_t *)&u16_log_temp,4);
        //log_kprintf("%d \r\n",u16_log_temp);

        //计算
        u16_sector_num += ((u32_log_add - LOG_START_ADDRESS) >> 12) ;//0x1000
        for (int var = 0; var < u16_sector_num; ++var)
        {
            while((u32_log_add & 0xfff))
            {
                u32_log_add -= LOG_BYTES;
                Flash_Read_Data(u32_log_add,log_buff,LOG_BYTES);
                bytes_turn_to_hex_buffer(log_buff,LOG_BYTES,log_char_buff);
                log_kprintf("%s \r\n",log_char_buff);
                //rt_thread_mdelay(5);
            }

            if(u16_sector_num != var +1)
            {
                u32_log_add -= (SECTOR_ERESER_SIZE % LOG_BYTES);

            }


        }

    }
}




void OverLogWrite(uint16_t add)
{
    uint16_t temp;
    ft24c1024_Read_Random(add,(uint8_t *)&temp,2);
    temp++;
    ft24c1024_Write_Page(add,(uint8_t *)&temp,2);
}



void ReadVersion()
{
    uint16_t temp;
    temp = SOFT_VERSION;
    log_kprintf("soft version : v%d \r\n",temp);
    temp = HARDWARE_WERSION;
    log_kprintf("hardware version : v%d \r\n",temp);

}










/**
 * @brief 将单个字节转换为两个大写十六进制字符
 * @param byte 要转换的字节
 * @param high 存储高4位字符的指针
 * @param low 存储低4位字符的指针
 */
void byte_turn_to_hex_chars(unsigned char byte, char *high, char *low) {
    // 处理高4位
    unsigned char high_nibble = (byte >> 4) & 0x0F;
    *high = (high_nibble < 10) ? ('0' + high_nibble) : ('A' + high_nibble - 10);

    // 处理低4位
    unsigned char low_nibble = byte & 0x0F;
    *low = (low_nibble < 10) ? ('0' + low_nibble) : ('A' + low_nibble - 10);
}

/**
 * @brief 将字节数组转换为大写十六进制字符串（使用预分配缓冲区）
 * @param data 输入字节数组
 * @param data_len 字节数组长度
 * @param output 输出缓冲区（需要至少 data_len * 2 + 1 的大小）
 * @return 成功返回0，失败返回-1
 */
int bytes_turn_to_hex_buffer(const unsigned char *data, int data_len, char *output) {
    if (data == NULL || output == NULL || data_len <= 0) {
        return -1;
    }

    for (int i = 0; i < data_len; i++) {
        byte_turn_to_hex_chars(data[i], &output[i * 2], &output[i * 2 + 1]);
    }

    output[data_len * 2] = '\0'; // 字符串结束符
    return 0;
}









