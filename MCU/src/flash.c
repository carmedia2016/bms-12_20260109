/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-18     ep       the first version
 */
#include "flash.h"


void FLASH_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = SPI1_CS_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(SPI1_CS_GPIO_Port, &GPIO_InitStruct);


    //Flash_Chip_Erase();
    //Flash_Power_Down();
}


void flash_entry(void* parameter)
{
    uint8_t data[] = {0x65, 0x43, 0x21, 0x00};
    uint8_t read_buf[4]={0};
    uint32_t add=0x00;

    Flash_Write_Enable();
    Flash_Chip_Erase();
    while(1){

       Flash_Read_Data(add,read_buf,4);
       Flash_Page_Write(add,data,4);
       Flash_Read_Data(add,read_buf,4);
       //add+=4;
       if(add >= 0xffffff)
       {
           add=0;
           Flash_Chip_Erase();
       }
       rt_thread_delay(1000);

    }



}








void Flash_Write_Enable(void)
{
    uint8_t command=0x06;
    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,&command,1,TIMEOUT);
    FLASH_CS_Set();
}


void Flash_Volatile_Write_Enable(void)
{
    uint8_t command=0x50;
    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,&command,1,TIMEOUT);
    FLASH_CS_Set();
}

void Flash_Write_Disable(void)
{
    uint8_t command=0x04;
    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,&command,1,TIMEOUT);
    FLASH_CS_Set();
}


uint32_t Flash_Read_Status_Register(void)
{
    uint8_t command = 0x05; // 读状态寄存器1指令
    uint8_t status = 0;

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1, &command, 1, TIMEOUT);
    HAL_SPI_Receive(&hspi1, &status, 1, TIMEOUT);
    FLASH_CS_Set();

    return status;

}


void Flash_Read_Data(uint32_t Read_address,uint8_t * read_buff,uint8_t lenth)
{
    uint8_t command_buff[4];

    command_buff[0]=0x03;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    HAL_SPI_Receive(&hspi1,read_buff,lenth,TIMEOUT);
    FLASH_CS_Set();

}


void Flash_Fast_Read(uint32_t Read_address,uint8_t * read_buff,uint8_t lenth)
{
    uint8_t command_buff[4];

    command_buff[0]=0x0B;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    HAL_SPI_Receive(&hspi1,read_buff,lenth,TIMEOUT);
    FLASH_CS_Set();
}

//一页 256 byte
void Flash_Page_Write(uint32_t Write_address,uint8_t *w_buff,uint8_t lenth)
{
    uint8_t command_buff[256+4];



    command_buff[0]=0x02;
    command_buff[1]=(Write_address &0xff0000) >>16;
    command_buff[2]=(Write_address &0xff00) >>8;
    command_buff[3]=(Write_address &0xff);

    for (int var = 0; var < lenth; ++var) {
        command_buff[var + 4] = w_buff[var];
    }


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,lenth+4,TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());


}

//flash写函数，带跨页功能
void Flash_Write(uint32_t Write_address,uint8_t *w_buff,uint8_t length)
{
    uint32_t current_address = Write_address;
    uint8_t *current_buffer = w_buff;
    uint32_t remaining_length = length;

    // 参数检查
    if (w_buff == NULL || length == 0)
        return ;

    while (remaining_length > 0)
    {
        // 计算当前页的剩余空间
        uint32_t page_remaining = 0x100 - (current_address & 0xff);

        // 本次写入的长度（取剩余数据和页剩余空间的最小值）
        uint32_t write_length = (remaining_length < page_remaining) ?
                               remaining_length : page_remaining;

        // 执行单页写入
        Flash_Page_Write(current_address,current_buffer,write_length);

        //更新指针和计数器
        current_address += write_length;
        current_buffer += write_length;
        remaining_length -= write_length;
    }
}

//4k 一扇区
void Flash_Secter_Erase(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x20;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());
}



//32k   块
void Flash_Block_Erase(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x52;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());
}



void Flash_64K_Block_Erase(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x52;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());


}


void Flash_Chip_Erase(void)
{
    uint8_t command=0xc7;

    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,&command,1,TIMEOUT*10);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());
}


void Flash_Power_Down()
{
    uint8_t command=0xB9;
    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,&command,1,TIMEOUT);
    FLASH_CS_Set();


}

void Flash_Release_Power_Down()//3个虚拟字节
{
    uint8_t command[4]={0xAB};
    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command,1,TIMEOUT);
    FLASH_CS_Set();

    rt_thread_mdelay(5);

}


uint32_t Flash_Read_Device_ID()
{
    uint8_t command_buff[4];
    uint32_t de_id ;
    command_buff[0]=0x90;
    command_buff[1]=0x00;
    command_buff[2]=0x00;
    command_buff[3]=0x00;


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_TransmitReceive(&hspi1,command_buff,(uint8_t *)&de_id,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    return de_id;
}



void Flash_Sector_lock(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x36;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());

}

void Flash_Sector_unlock(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x39;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);

    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());



}

void Flash_Read_Sector_lock(uint32_t Read_address)
{
    uint8_t command_buff[4];

    command_buff[0]=0x3D;
    command_buff[1]=(Read_address &0xff0000) >>16;
    command_buff[2]=(Read_address &0xff00) >>8;
    command_buff[3]=(Read_address &0xff);


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

    while(Flash_Read_Status_Register());

}



void Flash_Reset_Device()
{
    uint8_t command_buff[2];

    command_buff[0]=0x66;
    command_buff[1]=0x99;


    Flash_Write_Enable();

    FLASH_CS_Clr();
    HAL_SPI_Transmit(&hspi1,command_buff,sizeof(command_buff),TIMEOUT);
    FLASH_CS_Set();

   // while(Flash_Read_Status_Register());


}
