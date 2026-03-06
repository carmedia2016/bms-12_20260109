/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-08     ep       the first version
 */
#include "oled.h"
#include "temper_adc.h"

extern BatteryPackManager battery_manager;
extern uint8_t power_sta;
extern uint8_t g_off_state;
extern BatteryPackState g_pack_state;
void OLED_Clear(void);
//static inline void OLED_Refresh_Gram_Inline(void);

uint8_t OLED_GRAM[8][128];//缓冲区数组
static const uint8_t lut[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};//用于加速描点计算
extern BATTERY_INFO  Battery_Sta;
void OLED_ShowTwoBatteries(uint8_t bat_num1, uint16_t voltage1_mV,
                           uint8_t bat_num2, uint16_t voltage2_mV);


/**内联函数*/
//画点
//x:0~127
//y:0~63
//t:1 填充 0,清空
static inline void OLED_WR_Byte(uint8_t data, uint8_t cmd)
{
    if(cmd)
        OLED_DC_Set();
    else
        OLED_DC_Clr();

    OLED_CS_Clr();
    HAL_SPI_Transmit(&hspi2,&data,1,50);

    OLED_CS_Set();
    OLED_DC_Set();
}


void  Show_oled(void* parameter)
{
    uint8_t delay_time=0;
    OLED_Init();
    static uint8_t show_delay_cnt =0;


    // 显示内容
    //rt_thread_mdelay(300);
    OLED_Clear_Thorough();
    // 绘制边框
/*

*/

        show_open_battery(1);

    while(1)
    {
        show_delay_cnt++;
        OLED_Clear();

        if(g_off_state)
        {
            if(show_delay_cnt >= 5)
            {
                show_delay_cnt =0;
                if(power_sta)
                  show_open_battery(3);
                else
                  show_open_battery(0);
            }

        }
        else {

            if(Battery_Sta.work_state != INIT_STATE && Battery_Sta.work_state != PWOERDOWN_STATE)
            {
                //初次进入，刷新显示
                if(delay_time == 0)
                    show_delay_cnt =30;

                if(show_delay_cnt >= 100)
                {
                    show_delay_cnt =0;
                    //OLED_Clear();
                    if(delay_time % PAGE ==0)
                    {
                        show_page_one();

                    }
                     if (delay_time % PAGE == 1 )
                    {
                        show_page_two();
                    }
                    else if (delay_time % PAGE == 2)
                    {
                        show_page_three();
                    }
#if (PAGE == 4)
                    else if (delay_time % PAGE == 3)
                    {
                        show_page_four();
                    }
#endif
                    if(delay_time > 250)
                        delay_time =1;
                    else
                        delay_time++;

                    show_open_battery(2);

                }
            }
            else if(Battery_Sta.work_state == INIT_STATE)
            {
                if(show_delay_cnt >= 5)
                {
                    show_delay_cnt =0;
                    if(power_sta)
                      show_open_battery(1);
                    else
                      show_open_battery(0);
                }

            }
            else {

            }
        }

        rt_thread_delay(100);
    }

}

void show_open_battery(uint8_t on_off_state)
{
    static uint8_t last_state =0xff;

    //与上一次相同，不刷新
    if(last_state == on_off_state)
        return ;

    //方便下一次进入
    if(on_off_state == 2)
    {
        last_state = on_off_state;
        return ;
    }

    char temp_str1[8]={0};
    OLED_Clear_Thorough();
    OLED_ShowString8x16(36,0,"EP Power");

    snprintf(temp_str1,8,"%.0f%%",g_pack_state.soc);
    //snprintf(display_str, sizeof(display_str), "VOLT: %sV",temp_str1);
    OLED_ShowString8x16(6*8,3,temp_str1);

    if(on_off_state == 1)
       OLED_ShowString8x16(44,6,"START");
    else if(on_off_state == 0)
       OLED_ShowString8x16(52,6,"END");
    else if(on_off_state == 3)
       OLED_ShowString8x16(36,6,"POW OFF");

    OLED_Refresh();
    last_state = on_off_state;

    /*
    snprintf(temp_str1,8,"%.0f%%",battery_manager.state.soc*100);
        snprintf(display_str, sizeof(display_str), "SOC :  %s",temp_str1);
        OLED_ShowString8x16(1,2,display_str);
        */
}

void show_warning_or_error()
{
    if(Battery_Sta.error_state & BATTERY_SHORT_CITCUIT)
    {
        OLED_ShowString8x16(12,0,"Short-current");
    }
    else if (Battery_Sta.warn_state & (BATTERY_VOLTAGE_LOW_WARN | BATTERY_CELL_VOLTAGE_LOW_WARN)) {
        OLED_ShowString8x16(12,0,"Under-voltage");

    } else if (Battery_Sta.warn_state & (BATTERY_VOLTAGE_HIGH_WARN | BATTERY_CELL_VOLTAGE_HIGH_WARN)) {
        OLED_ShowString8x16(16,0,"Over-voltage");

    } else if (Battery_Sta.warn_state & (BATTERY_OVERCURRENT_WARN |  BATTERY_DIS_OVERCURRENT_WARN)) {
        OLED_ShowString8x16(16,0,"Over-current");

    } else if (Battery_Sta.warn_state & ( BATTERY_CHARGE_TEMPERATURE_HIGH_WARN | BATTERY_DISCHARGE_TEMPER_HIGH_WARN)) {
        OLED_ShowString8x16(32,0,"Overheat");

    }else if(Battery_Sta.warn_state & (BATTERY_CHARGE_TEMPERATURE_LOW_WARN | BATTERY_DISCHARGE_TEMPER_LOW_WARN))
    {
        OLED_ShowString8x16(28,0,"Underheat");

    }
    else if (Battery_Sta.balance_voltage_state) {
        OLED_ShowString8x16(28,0,"Unbalanced");

    }else {
        OLED_ShowString8x16(36,0,"EP Power");
    }
}


void show_page_one()
{
    char temp_str1[8],display_str[32]={0};
    float temper =0;

    show_warning_or_error();

    snprintf(temp_str1,8,"%.0f%%",g_pack_state.soc);
    snprintf(display_str, sizeof(display_str), "SOC :  %s",temp_str1);
    OLED_ShowString8x16(1,2,display_str);

    rt_memset(temp_str1,0,sizeof(temp_str1));
    rt_memset(display_str,0,sizeof(display_str));
    snprintf(temp_str1,8,"%.2f",Battery_Sta.battery_sum_voltage/1000.0);
    snprintf(display_str, sizeof(display_str), "VOLT: %sV",temp_str1);
    OLED_ShowString8x16(1,4,display_str);

    if(BATTERY_MAX_VOLATAGE >= 4300)
        OLED_ShowString8x16(12*8,4,"[HV]");
    else
        OLED_ShowString8x16(12*8,4,"[LV]");


    rt_memset(display_str, 0, sizeof(display_str));
    rt_memset(temp_str1, 0, sizeof(temp_str1));
    temper = ShowBatteryTemperature(Battery_Sta);
    snprintf(temp_str1,8,"%.1f",temper);
    snprintf(display_str, sizeof(display_str),"TEMP: %s",temp_str1);
    OLED_ShowString8x16(1,6,display_str);
    OLED_Refresh();

}

void show_page_two()
{


    show_warning_or_error();
    for (int var = 0; var < 6; var+=2) {
        OLED_ShowTwoBatteries(var+1,Battery_Sta.battery_cell_voltage[var],
                              var+2,Battery_Sta.battery_cell_voltage[var+1]);
    }

    OLED_Refresh();


}

void show_page_three()
{

    show_warning_or_error();
    for (int var = 6; var < 12; var+=2) {
        OLED_ShowTwoBatteries(var+1,Battery_Sta.battery_cell_voltage[var],
                              var+2,Battery_Sta.battery_cell_voltage[var+1]);
    }
    OLED_Refresh();

}

void show_page_four()
{

    show_warning_or_error();
    for (int var = 12; var < 14; var+=2) {
        OLED_ShowTwoBatteries(var+1,Battery_Sta.battery_cell_voltage[var],
                              var+2,Battery_Sta.battery_cell_voltage[var+1]);
    }
    OLED_Refresh();

}

// 显示两节电池电压（紧凑格式）
void OLED_ShowTwoBatteries(uint8_t bat_num1, uint16_t voltage1_mV, uint8_t bat_num2, uint16_t voltage2_mV) {
    char volt_str1[8], volt_str2[8];
    char display_str[32];
    snprintf(volt_str1,8,"%.2f",voltage1_mV/1000.0);
    snprintf(volt_str2,8,"%.2f",voltage2_mV/1000.0);

    if (bat_num1 < 10 && bat_num2 < 10) {
        snprintf(display_str, sizeof(display_str), "0%d)%s 0%d)%s", bat_num1, volt_str1, bat_num2, volt_str2);
    } else if (bat_num1 < 10) {
        snprintf(display_str, sizeof(display_str), "0%d)%s %d)%s", bat_num1, volt_str1, bat_num2, volt_str2);
    } else {
        snprintf(display_str, sizeof(display_str), "%d)%s %d)%s", bat_num1, volt_str1, bat_num2, volt_str2);
    }

    if(bat_num1 %6 ==1)
        OLED_ShowString8x16(1,2,display_str);
    if(bat_num1 %6 ==3)
        OLED_ShowString8x16(1,4,display_str);
    if(bat_num1 %6 ==5)
        OLED_ShowString8x16(1,6,display_str);
}



void Oled_gpio_init()
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOC, SPI2_CS_Pin|OLED_DC_Pin|OLED_RES_Pin, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = SPI2_CS_Pin|OLED_DC_Pin|OLED_RES_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

void OLED_Clear_Thorough(void);
void OLED_Init(void) {
    rt_thread_mdelay(100);  // 上电延时

    //io口配置
    Oled_gpio_init();

    // 确保电源稳定
       rt_thread_mdelay(200);

       // 更长的复位时序
       OLED_RES_Clr();
       rt_thread_mdelay(150);
       OLED_RES_Set();
       rt_thread_mdelay(150);


       // 完整的SSD1315初始化序列
           OLED_WR_Byte(0xAE, OLED_CMD); // Display OFF (sleep mode)

           // 基础时序设置
           OLED_WR_Byte(0xD5, OLED_CMD); // Set Display Clock Divide Ratio/Oscillator Frequency
           OLED_WR_Byte(0x80, OLED_CMD); // 建议值

           OLED_WR_Byte(0xA8, OLED_CMD); // Set Multiplex Ratio
           OLED_WR_Byte(0x3F, OLED_CMD); // 1/64 Duty (0x3F = 64-1)

           OLED_WR_Byte(0xD3, OLED_CMD); // Set Display Offset
           OLED_WR_Byte(0x00, OLED_CMD); // No Offset

           OLED_WR_Byte(0x40, OLED_CMD); // Set Display Start Line

           // 电荷泵必须正确设置
           OLED_WR_Byte(0x8D, OLED_CMD); // Charge Pump Setting
           OLED_WR_Byte(0x14, OLED_CMD); // Enable Charge Pump

           // 内存地址模式设置
           OLED_WR_Byte(0x20, OLED_CMD); // Set Memory Addressing Mode
           OLED_WR_Byte(0x00, OLED_CMD); // Horizontal Addressing Mode

           // 关键：映射设置 - 如果花屏尝试交换这些设置
           OLED_WR_Byte(0xA1, OLED_CMD); // Set Segment Re-map (A1=reverse, A0=normal)
           OLED_WR_Byte(0xC8, OLED_CMD); // Set COM Output Scan Direction (C8=reverse, C0=normal)

           // COM引脚配置
           OLED_WR_Byte(0xDA, OLED_CMD); // Set COM Pins Hardware Configuration
           OLED_WR_Byte(0x12, OLED_CMD); // Sequential, disable COM left/right remap

           // 对比度设置
           OLED_WR_Byte(0x81, OLED_CMD); // Set Contrast Control
           OLED_WR_Byte(0x7F, OLED_CMD); // 中等对比度

           // 预充电设置
           OLED_WR_Byte(0xD9, OLED_CMD); // Set Pre-charge Period
           OLED_WR_Byte(0xF1, OLED_CMD); // Phase1=15, Phase2=1

           // VCOMH设置
           OLED_WR_Byte(0xDB, OLED_CMD); // Set VCOMH Deselect Level
           OLED_WR_Byte(0x40, OLED_CMD); // ~0.77 x VCC

           // 显示设置
           OLED_WR_Byte(0xA4, OLED_CMD); // Entire Display ON (resume to RAM content)
           OLED_WR_Byte(0xA6, OLED_CMD); // Set Normal Display (non-inverted)

           // 清空显示内存（重要！）
           OLED_Clear_Thorough();

           // 最后开启显示
           OLED_WR_Byte(0xAF, OLED_CMD); // Display ON
}


void OledClose()
{
    OLED_Clear_Thorough();

    OLED_WR_Byte(0xAE, OLED_CMD); // Display OFF (sleep mode)
}

void OledOpen()
{
    for (int x = 0; x < 128; x++) {
        OLED_DrawPoint(x, 0, 1);
        OLED_DrawPoint(x, 63, 1);
    }
    for (int y = 0; y < 63; y++) {
        OLED_DrawPoint(0, y, 1);
        OLED_DrawPoint(127, y, 1);
    }

    OLED_WR_Byte(0xAF, OLED_CMD); // Display ON
}


void OLED_Clear_Thorough(void)
{
#if 0
    uint8_t i, j;

    // 设置列地址范围（整个屏幕宽度）
    OLED_WR_Byte(0x21, OLED_CMD); // Set Column Address
    OLED_WR_Byte(0x00, OLED_CMD); // Column start address
    OLED_WR_Byte(0x7F, OLED_CMD); // Column end address

    // 设置页地址范围（整个屏幕高度）
    OLED_WR_Byte(0x22, OLED_CMD); // Set Page Address
    OLED_WR_Byte(0x00, OLED_CMD); // Page start address
    OLED_WR_Byte(0x07, OLED_CMD); // Page end address

    // 写入全0数据到整个GDDRAM
    for(i = 0; i < 8; i++) {
        for(j = 0; j < OLED_WIDTH; j++) {
            OLED_WR_Byte(0x00, OLED_DATA);
        }
    }
#else
    for (uint8_t page = 0; page < 8; page++) {
            OLED_WR_Byte(0xB0 + page, OLED_CMD); // 设置页地址
            OLED_WR_Byte(0x00, OLED_CMD);        // 设置列地址低4位
            OLED_WR_Byte(0x10, OLED_CMD);        // 设置列地址高4位

            for (uint8_t col = 0; col < 128; col++) {
                OLED_WR_Byte(OLED_GRAM[page][col], OLED_DATA);
            }
        }
#endif
    OLED_Refresh();
}


// 清屏
void OLED_Clear(void) {
    rt_memset(OLED_GRAM, 0x00, sizeof(OLED_GRAM));
}

// 刷新显示 - 将显存内容发送到OLED[citation:9]
void OLED_Refresh(void) {
#if 1
    for (uint8_t page = 0; page < OLED_HEIGHT / 8; page++) {
        OLED_WR_Byte(0xB0 + page, OLED_CMD); // 设置页地址
        OLED_WR_Byte(0x00, OLED_CMD);        // 设置列地址低4位
        OLED_WR_Byte(0x10, OLED_CMD);        // 设置列地址高4位

        for (uint8_t col = 0; col < OLED_WIDTH; col++) {
            OLED_WR_Byte(OLED_GRAM[page][col], OLED_DATA);
            //OLED_WR_Byte(0x40, OLED_GRAM[page][col]);
        }
    }
#else
    // 设置列地址范围
    OLED_WR_Byte(0x21, OLED_CMD); // 设置列地址命令
    OLED_WR_Byte(0x00, OLED_CMD); // 起始列地址 = 0
    OLED_WR_Byte(0x7F, OLED_CMD); // 结束列地址 = 127

    // 设置页地址范围
    OLED_WR_Byte(0x22, OLED_CMD); // 设置页地址命令
    OLED_WR_Byte(0x00, OLED_CMD); // 起始页地址 = 0
    OLED_WR_Byte(0x07, OLED_CMD); // 结束页地址 = 7 (对于64行) 或 0x03 (对于32行)

    // 连续写入所有数据
    for (uint8_t page = 0; page < OLED_HEIGHT / 8; page++) {
        for (uint8_t col = 0; col < OLED_WIDTH; col++) {
            OLED_WR_Byte(OLED_GRAM[page][col], OLED_DATA);
        }
    }
#endif
}

// 设置显示位置
void OLED_SetPos(uint8_t x, uint8_t y) {
    OLED_WR_Byte(0xB0 + y, OLED_CMD);
    OLED_WR_Byte(((x & 0xF0) >> 4) | 0x10, OLED_CMD);
    OLED_WR_Byte((x & 0x0F) | 0x01, OLED_CMD);
}

void OLED_ShowChar8x16(uint8_t x, uint8_t y, char ch) {
    uint8_t index = CHAR_TO_INDEX_8x16(ch);
         const uint8_t *font = &F8X16[index * 16];

         // 8x16字符，每个字节代表一列的8个像素
         for (uint8_t col = 0; col < 8; col++) {
             // 获取当前列的上下两个字节
             uint8_t upper_byte = font[col];      // 上半部分 (0-7行)
             uint8_t lower_byte = font[col + 8];  // 下半部分 (8-15行)

             // 处理上半部分 (第0页)
             for (uint8_t bit = 0; bit < 8; bit++) {
                 uint8_t pixel = (upper_byte >> bit) & 0x01;
                 uint8_t page = y; // 上半部分在第y页
                 uint8_t oled_col = x + col;
                 uint8_t line = bit; // 页内的行位置

                 if (page < 8 && oled_col < 128 && pixel) {
                     OLED_GRAM[page][oled_col] |= (1 << line);
                 }
             }

             // 处理下半部分 (第y+1页)
             for (uint8_t bit = 0; bit < 8; bit++) {
                 uint8_t pixel = (lower_byte >> bit) & 0x01;
                 uint8_t page = y + 1; // 下半部分在第y+1页
                 uint8_t oled_col = x + col;
                 uint8_t line = bit; // 页内的行位置

                 if (page < 8 && oled_col < 128 && pixel) {
                     OLED_GRAM[page][oled_col] |= (1 << line);
                 }
             }
         }
}

// 显示字符串
void OLED_ShowString8x16(uint8_t x, uint8_t y, char *str) {
    uint8_t start_x = x;
    uint8_t start_y = y;

    while (*str) {
        // 换行处理：如果超出屏幕宽度或遇到换行符
        if (*str == '\n' || start_x > 128 - 8) {
            start_x = 0;  // 回到行首
            start_y += 2; // 换到下一行（16像素高度）

            // 如果超出屏幕底部，停止显示
            if (start_y >= 8) {
                break;
            }

            // 如果是换行符，跳过这个字符
            if (*str == '\n') {
                str++;
                continue;
            }
        }

        // 显示当前字符
        OLED_ShowChar8x16(start_x, start_y, *str);

        // 移动到下一个字符位置
        start_x += 8;
        str++;
    }
}


// 显示16x64字符（大字体）
void OLED_ShowChar16x64(uint8_t x, uint8_t y, char ch) {
    uint8_t index = CHAR_TO_INDEX_16x64(ch);
    const uint8_t *font = Font16x64_Table[index];

    // 16x64字符占用8页高度（64行/8=8页）
    for (uint8_t page = 0; page < 8; page++) {
        uint8_t current_page = y + page;
        if (current_page >= 8) continue;

        // 设置页地址和列地址
        OLED_WR_Byte(0xB0 + current_page, OLED_CMD); // 设置页地址
        OLED_WR_Byte(x & 0x0F, OLED_CMD);           // 设置列地址低4位
        OLED_WR_Byte(0x10 | (x >> 4), OLED_CMD);    // 设置列地址高4位

        // 写入当前页的16列数据（16字节）
        for (uint8_t col = 0; col < 16; col++) {
            uint8_t data = font[page * 16 + col];
            OLED_WR_Byte(data, OLED_DATA);
        }
    }
}

// 显示16x64字符串
void OLED_ShowString16x64(uint8_t x, uint8_t y, const char *str) {
    uint8_t start_x = x;
    uint8_t start_y = y;

    while (*str && *str != '\0') {
        // 换行处理
        if (start_x > 112) { // 128 - 16 = 112
            start_x = 0;
            start_y += 8; // 16x64字符高度为8页
            if (start_y >= 8) break;
        }

        OLED_ShowChar16x64(start_x, start_y, *str);
        start_x += 16; // 每个字符宽度16字节
        str++;
    }
}





// 画点函数
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t mode) {
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) return;

    uint8_t page = y / 8;
    uint8_t bit_pos = y % 8;

    if (mode) {
        OLED_GRAM[page][x] |= (1 << bit_pos);
    } else {
        OLED_GRAM[page][x] &= ~(1 << bit_pos);
    }
}

// 画线函数
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
    int16_t dx = abs(x2 - x1);
    int16_t dy = abs(y2 - y1);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx - dy;

    while (1) {
        OLED_DrawPoint(x1, y1, 1);
        if (x1 == x2 && y1 == y2) break;
        int16_t e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}


