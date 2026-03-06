/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-09     ep       the first version
 */
#include "battery.h"

uint8_t init_clear_sta =0;
uint8_t cansta =0;
uint8_t power_sta = 0;
extern uint8_t cell_battery_num[];
rt_uint8_t cont[BATTERY_ERROR_NUM *2]={0};
rt_uint8_t warn_cnt[BATTERY_ERROR_NUM *2]={0};

uint16_t Cal_crc(uint8_t *data,uint8_t len);
void findBatteryExtremesPtr(BATTERY_INFO  *Battery);
void error_state_scan(void);
void StateClose(void);
extern void WriteSocEeprom(void);
//上电初始化
void system_Init()
{
    rt_pin_mode(POWER_SWITCH_PIN,PIN_MODE_OUTPUT);
    rt_pin_write(POWER_SWITCH_PIN, PIN_HIGH);

    rt_pin_mode(BEEPER_PIN,PIN_MODE_OUTPUT);
    BEEP_OFF;
    power_sta=1;

}


void  Work_State(void* parameter)
{
   Battery_Sta.work_state = INIT_STATE;
   Battery_Sta.charge_mos_state =0;
   rt_thread_delay(3000);

   while(1)
   {
       //工作状态
      BMS_Wrok_state();
      //报警状态扫描
      WarnStateUpdate();
      //错误状态扫描
      error_state_scan();
      //平衡充
      Balance_Charge_Strate();
      //任务超时
      StateClose();


      rt_thread_delay(THREAD_DELAY_TIME);

   }


}

void StateClose()
{
    static uint16_t init_cnt = 0;
    static uint16_t stand_cnt = 0;
    static uint16_t work_cnt = 0;

    //按键超时
    if (Battery_Sta.work_state == INIT_STATE)  //单机10s无动作 初始化超时
    {
        if(init_clear_sta)
        {
            init_clear_sta =0;
            init_cnt =0;
        }
        else
            init_cnt++;

        if (init_cnt >= KEY_TIMEOUT)//10S
        {
            rt_kprintf("Init timeout off\r\n");
            init_cnt=0;
            //BMS_OFF;//关机
            BmsSystemShutdown();
            power_sta =0;
        }

    }
    else if(init_cnt != 0)
        init_cnt=0;

    //待机超时
    if(Battery_Sta.work_state == STANDARD_STATE)//待机超时
    {
        stand_cnt ++;

        if(cansta ==1)
        {
            cansta =0;
            stand_cnt =0;
        }

        if (stand_cnt >= STAND_TIMEOUT)
        {
            rt_kprintf("STANDARD_STATE timeout off\r\n");
            stand_cnt=0;
            //BMS_OFF;//关机
            BmsSystemShutdown();
            power_sta =0;
        }

    }
    else if(stand_cnt != 0)
        stand_cnt =0;


    //冲放电超时
    if(Battery_Sta.work_state == CHARGE_STATE || Battery_Sta.work_state == DISCHARGE_STATE)
    {
        if(Battery_Sta.battery_current < 100 && Battery_Sta.battery_current >-100)
        {
            work_cnt ++;

            if(cansta ==1)
            {
                cansta =0;
                work_cnt =0;
            }

            if(work_cnt >= STAND_TIMEOUT)
            {
                rt_kprintf("CHARGE_STATE/DISCHARGE_STATE  timeout off\r\n");
                Charge_Mos_Off();
                Discharge_Mos_Off();
                work_cnt =0;
                //BMS_OFF;//关机
                BmsSystemShutdown();
                power_sta =0;
            }

        }
        else if(work_cnt !=0)
            work_cnt = 0;

    }

    //充满电超时
    BatteryFullProtect(Battery_Sta);

}


void BMS_Wrok_state(void)
{
    static uint8_t i=0;
#if 1
    static uint16_t fly_state_cnt=0;

    if(Battery_Sta.work_state == INIT_STATE)
        return;

    if(Battery_Sta.charge_mos_state == false )
    {
        //if(CHARGE_DET == PIN_LOW || LOAD_DET == PIN_LOW)
        {
            //充电异常
            if((Battery_Sta.error_state & (BATTERY_VOLTAGE_HIGH | BATTERY_CELL_VOLTAGE_HIGH | BATTERY_CHARGE_TEMPERATURE_LOW | BATTERY_CHARGE_TEMPERATURE_HIGH | BATTERY_OVERCURRENT |
                       //放电异常
                      MOS_TEMPERATURE_HIGH | BATTERY_CELL_VOLTAGE_LOW | BATTERY_VOLTAGE_LOW | BATTERY_DISCHARGE_TEMPER_HIGH |BATTERY_DISCHARGE_TEMPER_LOW |
                      //短路
                      BATTERY_SHORT_CITCUIT)) ==0)
            {
                Charge_Mos_On();
                Discharge_Mos_On();
                Battery_Sta.charge_mos_state =true;
                Battery_Sta.work_state = DISCHARGE_STATE;
                rt_kprintf("\r\n  open mos \r\n\r\n   open mos   \r\n");

            }

        }

    }
    else
    {
        if(Battery_Sta.battery_current < -100)
        {
            Battery_Sta.work_state = CHARGE_STATE;

        }else if (Battery_Sta.battery_current >= 5000)
        {
            fly_state_cnt++;
            if(fly_state_cnt >= FLY_STATE_NUM)
            {
                fly_state_cnt =0;
                Battery_Sta.work_state = FLY_STATE;
            }

        }else if (Battery_Sta.battery_current > 100)
        {
            if(Battery_Sta.work_state == FLY_STATE)
            {
                fly_state_cnt++;
                if(fly_state_cnt >= FLY_STATE_NUM)
                {
                    fly_state_cnt =0;
                    Battery_Sta.work_state = DISCHARGE_STATE;
                }
            }
            else
                Battery_Sta.work_state = DISCHARGE_STATE;

        }
        if (Battery_Sta.battery_current <=100 && Battery_Sta.battery_current>= -100) {
            if(Battery_Sta.work_state == FLY_STATE)
            {
                fly_state_cnt++;
                if(fly_state_cnt >= FLY_STATE_NUM)
                {
                    fly_state_cnt =0;
                    Battery_Sta.work_state = DISCHARGE_STATE;
                }
            }
        }

    }

#else
   Charge_Mos_On();
   Discharge_Mos_On();

#endif

   //计算电池最大最小值
   findBatteryExtremesPtr(&Battery_Sta);

    i++;
    if(i>=10)
    {
         rt_kprintf("\r\n\r\nwork_state: %d,      1c2dis3fly\r\n   error_state:%d\r\n   warn_state:%d\r\n",Battery_Sta.work_state,Battery_Sta.error_state,Battery_Sta.warn_state);
         rt_kprintf("MOS state : %d\r\n",Battery_Sta.charge_mos_state);
         uint8_t temp111 = CHARGE_DET;
         rt_kprintf("charge access : %d   1close 0open\r\n",temp111);
         temp111 = LOAD_DET;
         rt_kprintf("discharge access : %d  1close 0open\r\n",temp111);
         //rt_kprintf(" single_cell_min_voltage: %d,\r\n single_cell_max_voltage:%d\r\n",Battery_Sta.single_cell_min_voltage,Battery_Sta.single_cell_max_voltage);
         i=0;
    }

}



/*电池均衡充
 *
   *  均衡策略
 * 1.超过7天无充放电行为开始均衡到3800mv（开始前电压及七天后电压均大于3800）
 * 2.压差超过50mv开始均衡，小于30mv停止
 * 3.温度大于60度不均衡
 * 4.放电时候不均衡
 * 5.均衡电池单体电压需要大于3800mv
 *
 */
void Balance_Charge_Strate(void)
{
    static uint8_t open_time=0,close_time=0;

    if(Battery_Sta.error_state != BATTERY_NOMAL  && (Battery_Sta.error_state & ( BATTERY_VOLTAGE_HIGH |BATTERY_CELL_VOLTAGE_HIGH))== 0)
    {
        if(Battery_Sta.balance_voltage_state != 0)
        {
            Battery_Sta.balance_voltage_state=0;
            Disable_Equalizing_Charge_all();
            return;
        }
    }

    if(Battery_Sta.work_state == CHARGE_STATE  && Battery_Sta.single_cell_min_voltage >= BATTERY_BALANCE_CHARGE_VOLTAGE)//&& Battery_Sta.error_state == BATTERY_NOMAL
    {
            //打开均衡
          if(Battery_Sta.voltage_difference >= BATTERY_BALANCE_CHARGE_OPEN_V  )//||
          {
              open_time++;
              if(open_time >= 5)
              {
                  if(Battery_Sta.cell_max_index > 0  && Battery_Sta.cell_max_index < BATTERY_NUM-1) //第2-11节
                  {
                      if((Battery_Sta.balance_voltage_state & (0x07 << (Battery_Sta.cell_max_index - 1))) == 0)//保证 自己及相邻两节 未均衡
                      {
                          Battery_Sta.balance_voltage_state |= 1 << Battery_Sta.cell_max_index;
                          Enable_Equalizing_Charge((rt_uint16_t)cell_battery_num[Battery_Sta.cell_max_index]);

                          rt_kprintf("\r\n Balance_Charge open : %d \r\n\r\n\r\n",Battery_Sta.cell_max_index);
                      }
                  }
                  else if(Battery_Sta.cell_max_index == 0)//第一节
                  {
                      if((Battery_Sta.balance_voltage_state & 0x03) == 0) //保证自己及第二节未均衡
                      {
                          Battery_Sta.balance_voltage_state |= 0x01 ;
                          Enable_Equalizing_Charge((rt_uint16_t)cell_battery_num[0]);

                          rt_kprintf("\r\n Balance_Charge open : %d \r\n\r\n\r\n",Battery_Sta.cell_max_index);
                      }

                  }
                  else if(Battery_Sta.cell_max_index == (BATTERY_NUM-1))//最后一节
                  {
                      if((Battery_Sta.balance_voltage_state & (0x03 << (Battery_Sta.cell_max_index - 1))) == 0) //保证自己及倒数第二节未均衡
                      {
                          Battery_Sta.balance_voltage_state |= 0x01 << Battery_Sta.cell_max_index;
                          Enable_Equalizing_Charge((rt_uint16_t)cell_battery_num[Battery_Sta.cell_max_index]);

                          open_time=0;
                          rt_kprintf("\r\n Balance_Charge open : %d \r\n\r\n\r\n",Battery_Sta.cell_max_index);
                      }
                  }
                  open_time=0;
              }

          }

          //均衡关闭
          if(Battery_Sta.balance_voltage_state)
          {
              close_time++;
              if(close_time >=5)
              {

                  for (int var = 0; var < BATTERY_NUM; ++var)
                  {
                      if((Battery_Sta.balance_voltage_state & (0x01 << var)) &&
                         (Battery_Sta.battery_cell_voltage[var] - Battery_Sta.single_cell_min_voltage) <= BATTERY_BALANCE_CHARGE_CLOSE_V)
                      {
                          Disable_Equalizing_Charge(cell_battery_num[var]+1);
                          Battery_Sta.balance_voltage_state &= ~(0x01 << var);

                      }
                  }
                  close_time=0;
              }


          }
    }
    else {
        if(Battery_Sta.balance_voltage_state != 0)
        {
            Battery_Sta.balance_voltage_state=0;
            Disable_Equalizing_Charge_all();
        }

    }

}



/********************************************************************
函 数 名：rt_uint16_t Cal_crc(uint8_t *data,uint8_t len)
功 能：计算crc
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
uint16_t Cal_crc(uint8_t *data,uint8_t len)
{
    rt_uint16_t crc = 0xFFFF;

    for (int i = 0; i < len; ++i) {
        crc ^= (rt_uint16_t)(data[i] << 8);
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}






/********************************************************************
函 数 名：void  error_state_scan(void)
功 能：异常状态监控
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void error_state_scan()
{
    static uint16_t disconnect_cnt =0;
    //总电池过压
          if(Battery_Sta.battery_sum_voltage >= BATTERY_VOLATGE_HH) //总电压大于 4350 * 12
          {
               cont[0]++;
               if(cont[0] > OVER_VOLTAGE_TEMP_NUM )
               {
                  cont[0] =0;
                  if((Battery_Sta.error_state & BATTERY_VOLTAGE_HIGH) ==0)
                      OverLogWrite(EEP_BATTERY_OVERCHARGE);
                  Battery_Sta.error_state |=BATTERY_VOLTAGE_HIGH;
                  rt_kprintf("error: BATTERY_VOLTAGE_HIGH");
               }
          }
          else if(Battery_Sta.battery_sum_voltage <= BATTERY_VOLATGE_HRECORVE  &&  (Battery_Sta.error_state & BATTERY_VOLTAGE_HIGH)) //高压恢复
          {
              cont[1]++;
              if(cont[1] > OVER_VOLTAGE_TEMP_NUM )
              {
                 cont[1] =0;
                 Battery_Sta.error_state &= ~BATTERY_VOLTAGE_HIGH;
                 BEEP_OFF;
              }
          }
          else {
              cont[0] =0;
              cont[1] =0;
          }

          //总电池欠压
          if(Battery_Sta.battery_sum_voltage < BATTERY_VOLATGE_LH)
          {
               cont[2]++;
               if(cont[2] > OVER_VOLTAGE_TEMP_NUM )
               {
                 cont[2] =0;
                 if((Battery_Sta.error_state & BATTERY_VOLTAGE_LOW) ==0)
                     OverLogWrite(EEP_BATTERY_OVERDISCHARGE);
                 Battery_Sta.error_state |=BATTERY_VOLTAGE_LOW;
                 rt_kprintf("error: BATTERY_VOLTAGE_LOW");
               }
          }
          else if(Battery_Sta.battery_sum_voltage >= BATTERY_VOLATGE_LRECORVE  &&  (Battery_Sta.error_state & BATTERY_VOLTAGE_LOW))
          {
              cont[3]++;
              if(cont[3] > OVER_VOLTAGE_TEMP_NUM )
              {
                cont[3] =0;
                Battery_Sta.error_state &= ~BATTERY_VOLTAGE_LOW;
                BEEP_OFF;
              }
          }
          else {
               cont[2] =0;
               cont[3] =0;
          }

          //电池充电低温
          if(Battery_Sta.work_state == CHARGE_STATE &&(Battery_Sta.ntc1 <= BATTERY_CHARGE_TEMP_LL || Battery_Sta.ntc2 <= BATTERY_CHARGE_TEMP_LL ||Battery_Sta.ntc3 <= BATTERY_CHARGE_TEMP_LL))
          {
              cont[8]++;
              if(cont[8] > OVER_VOLTAGE_TEMP_NUM )
              {
                cont[8] =0;
                Battery_Sta.error_state |=BATTERY_CHARGE_TEMPERATURE_LOW;
                rt_kprintf("error: BATTERY_TEMPERATURE_LOW");
              }
          }
          else if((Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE ||
                  (Battery_Sta.ntc1 >= BATTERY_CHARGE_TEMP_LLRECORVE && Battery_Sta.ntc2 >=BATTERY_CHARGE_TEMP_LLRECORVE  && Battery_Sta.ntc3 >=BATTERY_CHARGE_TEMP_LLRECORVE))
                  && (Battery_Sta.error_state & BATTERY_CHARGE_TEMPERATURE_LOW) )
          {
              cont[9]++;
              if(cont[9] > OVER_VOLTAGE_TEMP_NUM )
              {
                cont[9] =0;
                Battery_Sta.error_state &= ~BATTERY_CHARGE_TEMPERATURE_LOW;
                BEEP_OFF;
              }
          }
          else
          {
              cont[8] =0;
              cont[9] =0;
          }

          //电池充电高温
          if(Battery_Sta.work_state == CHARGE_STATE &&
            (Battery_Sta.ntc1 > BATTERY_CHARGE_TEMP_HH || Battery_Sta.ntc2 > BATTERY_CHARGE_TEMP_HH ||Battery_Sta.ntc3 > BATTERY_CHARGE_TEMP_HH))
          {
              cont[4]++;
              if(cont[4] > OVER_VOLTAGE_TEMP_NUM )
              {
                cont[4] =0;
                if((Battery_Sta.error_state & BATTERY_CHARGE_TEMPERATURE_HIGH) ==0)
                    OverLogWrite(EEP_BATTERY_OVERTEMP);
                Battery_Sta.error_state |=BATTERY_CHARGE_TEMPERATURE_HIGH;
                rt_kprintf("error: BATTERY_TEMPERATURE_HIGH");
              }
          }
          else if((Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE ||
                  (Battery_Sta.ntc1 < BATTERY_CHARGE_TEMP_HRECORVE && Battery_Sta.ntc2 <BATTERY_CHARGE_TEMP_HRECORVE && Battery_Sta.ntc3 <BATTERY_CHARGE_TEMP_HRECORVE))
                  && (Battery_Sta.error_state & (BATTERY_CHARGE_TEMPERATURE_HIGH)))
          {
              cont[5]++;
              if(cont[5] > OVER_VOLTAGE_TEMP_NUM )
              {
                cont[5] =0;
                Battery_Sta.error_state &= ~(BATTERY_CHARGE_TEMPERATURE_HIGH );
                BEEP_OFF;
              }
          }
          else {
              cont[5] =0;
              cont[4] =0;
          }

          //MOS温度异常
         if(Battery_Sta.mos_chip_temperature1 <= MOS_TEMP_MIN || Battery_Sta.mos_chip_temperature1 >= MOS_TEMP_HH ||
            Battery_Sta.mos_chip_temperature2 <= MOS_TEMP_MIN || Battery_Sta.mos_chip_temperature2 >= MOS_TEMP_HH)
         {
             cont[6]++;
             if(cont[6] > OVER_VOLTAGE_TEMP_NUM )
             {
                 cont[6] =0;
                 if((Battery_Sta.error_state & MOS_TEMPERATURE_HIGH) ==0)
                     OverLogWrite(EEP_BATTERY_OVERTEMP);
                 Battery_Sta.error_state |= MOS_TEMPERATURE_HIGH;
                 rt_kprintf("error: MOS_TEMPERATURE_HIGH");
             }
         }
         else if(Battery_Sta.mos_chip_temperature1 >= MOS_TEMP_MIN_RECORVE && Battery_Sta.mos_chip_temperature1 <= MOS_TEMP_HRECORVE &&
                 Battery_Sta.mos_chip_temperature2 >= MOS_TEMP_MIN_RECORVE && Battery_Sta.mos_chip_temperature2 <= MOS_TEMP_HRECORVE &&
                 (Battery_Sta.error_state & MOS_TEMPERATURE_HIGH))
         {
             cont[7]++;
             if(cont[7] > OVER_VOLTAGE_TEMP_NUM )
             {
                 cont[7] =0;
                 Battery_Sta.error_state &= ~MOS_TEMPERATURE_HIGH;
                 BEEP_OFF;
             }
         }
         else
         {
             cont[6] =0;
             cont[7] =0;
         }

         //单节电池过压
         if(Battery_Sta.single_cell_max_voltage >= BATTERY_CELL_VOLATGE_HH )
         {
             cont[10]++;
             if(cont[10] > OVER_VOLTAGE_TEMP_NUM )
             {
                 cont[10] =0;
                 if((Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_HIGH) ==0)
                     OverLogWrite(EEP_BATTERY_OVERCHARGE);
                 Battery_Sta.error_state |= BATTERY_CELL_VOLTAGE_HIGH;
                 rt_kprintf("error: BATTERY_CELL_VOLTAGE_HIGH");
             }

         }
         else if(Battery_Sta.single_cell_max_voltage <= BATTERY_CELL_VOLATGE_HRECORVE   &&  (Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_HIGH)) //高压恢复
         {
             cont[11]++;
             if(cont[11] > OVER_VOLTAGE_TEMP_NUM )
             {
                cont[11] =0;
                Battery_Sta.error_state &= ~BATTERY_CELL_VOLTAGE_HIGH;
                BEEP_OFF;
             }
         }
         else {
             cont[10] =0;
             cont[11] =0;
         }

         //单节电池欠压
         if(Battery_Sta.single_cell_min_voltage <= BATTERY_CELL_VOLATGE_LL )
           {
               cont[12]++;
               if(cont[12] > OVER_VOLTAGE_TEMP_NUM )
               {
                   cont[12] =0;
                   if((Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_LOW) ==0)
                       OverLogWrite(EEP_BATTERY_OVERDISCHARGE);
                   Battery_Sta.error_state |= BATTERY_CELL_VOLTAGE_LOW;
                   rt_kprintf("error: BATTERY_CELL_VOLTAGE_LOW");
               }

           }
           else if(Battery_Sta.single_cell_min_voltage >= BATTERY_CELL_VOLATGE_LRECORVE   &&  (Battery_Sta.error_state & BATTERY_CELL_VOLTAGE_LOW)) //高压恢复
           {
               cont[13]++;
               if(cont[13] > OVER_VOLTAGE_TEMP_NUM )
               {
                  cont[13] =0;
                  Battery_Sta.error_state &= ~BATTERY_CELL_VOLTAGE_LOW;
                  BEEP_OFF;
               }
           }
           else {
               cont[12] =0;
               cont[13] =0;
           }

         //放电过流
         if(Battery_Sta.work_state != CHARGE_STATE && Battery_Sta.battery_current >= DISCHARGE_OVERCURRENT )
           {
               cont[14]++;
               if(cont[14] > OVER_CURRENT_NUM )
               {
                   cont[14] =0;
                   if((Battery_Sta.error_state & BATTERY_DIS_OVERCURRENT) ==0)
                       OverLogWrite(EEP_BATTERY_OVERCURRENT);
                   Battery_Sta.error_state |= BATTERY_DIS_OVERCURRENT;
                   rt_kprintf("error: BATTERY_DIS_OVERCURRENT");
               }

           }
           else if(Battery_Sta.work_state == CHARGE_STATE ||(Battery_Sta.battery_current  <  DISCHARGE_OVERCURRENT_RECORVE &&   (Battery_Sta.error_state & DISCHARGE_OVERCURRENT))) //过流恢复
           {
               cont[15]++;
               if(cont[15] > OVER_CURRENT_NUM )
               {
                  cont[15] =0;
                  Battery_Sta.error_state &= ~BATTERY_DIS_OVERCURRENT;

               }
           }
           else {
               cont[14] =0;
               cont[15] =0;
           }

         //电池放电低温
         if(Battery_Sta.work_state != CHARGE_STATE &&
           (Battery_Sta.ntc1 <= BATTERY_DISCHARGE_TEMP_LL || Battery_Sta.ntc2 <= BATTERY_DISCHARGE_TEMP_LL ||Battery_Sta.ntc3 <= BATTERY_DISCHARGE_TEMP_LL))
         {
             cont[16]++;
             if(cont[16] > OVER_VOLTAGE_TEMP_NUM )
             {
               cont[16] =0;
               Battery_Sta.error_state |=BATTERY_DISCHARGE_TEMPER_LOW;
               rt_kprintf("error: BATTERY_TEMPERATURE_LOW");
             }
         }
         else if((Battery_Sta.work_state == CHARGE_STATE ||
                 (Battery_Sta.ntc1 >= BATTERY_DISCHARGE_TEMP_LRECORVE && Battery_Sta.ntc2 >=BATTERY_DISCHARGE_TEMP_LRECORVE  && Battery_Sta.ntc3 >=BATTERY_DISCHARGE_TEMP_LRECORVE))
                 && (Battery_Sta.error_state & BATTERY_DISCHARGE_TEMPER_LOW))
         {
             cont[17]++;
             if(cont[17] > OVER_VOLTAGE_TEMP_NUM )
             {
               cont[17] =0;
               Battery_Sta.error_state &= ~BATTERY_DISCHARGE_TEMPER_LOW;
               BEEP_OFF;
             }
         }
         else
         {
             cont[16] =0;
             cont[17] =0;
         }

         //电池放电高温
         if(Battery_Sta.work_state != CHARGE_STATE &&
           (Battery_Sta.ntc1 > BATTERY_DISCHARGE_TEMP_HH || Battery_Sta.ntc2 > BATTERY_DISCHARGE_TEMP_HH ||Battery_Sta.ntc3 > BATTERY_DISCHARGE_TEMP_HH))
         {
             cont[18]++;
             if(cont[18] > OVER_VOLTAGE_TEMP_NUM )
             {
               cont[18] =0;
               if((Battery_Sta.error_state & BATTERY_DISCHARGE_TEMPER_HIGH) ==0)
                   OverLogWrite(EEP_BATTERY_OVERTEMP);
               Battery_Sta.error_state |=BATTERY_DISCHARGE_TEMPER_HIGH;
               rt_kprintf("error: BATTERY_TEMPERATURE_HIGH");
             }
         }
         else if((Battery_Sta.work_state == CHARGE_STATE  ||
                 (Battery_Sta.ntc1 < BATTERY_DISCHARGE_TEMP_HRECORVE && Battery_Sta.ntc2 <BATTERY_DISCHARGE_TEMP_HRECORVE && Battery_Sta.ntc3 <BATTERY_DISCHARGE_TEMP_HRECORVE))
                 && (Battery_Sta.error_state & BATTERY_DISCHARGE_TEMPER_HIGH))
         {
             cont[19]++;
             if(cont[19] > OVER_VOLTAGE_TEMP_NUM )
             {
               cont[19] =0;
               Battery_Sta.error_state &= ~BATTERY_DISCHARGE_TEMPER_HIGH;
               BEEP_OFF;
             }
         }
         else {
             cont[18] =0;
             cont[19] =0;
         }

         //充电过流
       if(Battery_Sta.work_state == CHARGE_STATE && Battery_Sta.battery_current <= CHARGE_OVERCURRENT )
         {
             cont[21]++;
             if(cont[21] > OVER_CURRENT_NUM )
             {
                 cont[21] =0;
                 if((Battery_Sta.error_state & BATTERY_OVERCURRENT) ==0)
                     OverLogWrite(EEP_BATTERY_OVERCURRENT);
                 Battery_Sta.error_state |= BATTERY_OVERCURRENT;
                 rt_kprintf("error: BATTERY_OVERCURRENT");
             }

         }/*
         else if((Battery_Sta.error_state & BATTERY_OVERCURRENT_WARN) &&
                 ((Battery_Sta.work_state == CHARGE_STATE && Battery_Sta.battery_current  >  CHARGE_OVERCURRENT_RECORVE) || Battery_Sta.work_state != CHARGE_STATE)) //过流恢复
         {
             cont[23]++;
             if(cont[23] > OVER_CURRENT_NUM )
             {
                cont[23] =0;
                Battery_Sta.error_state &= ~BATTERY_OVERCURRENT_WARN;
             }
         }*/
         else {
             cont[21] =0;
             cont[22] =0;
             cont[23] =0;
         }

       //断开连接 异常状态清除
       if(CHARGE_DET == GPIO_PIN_SET && LOAD_DET == GPIO_PIN_SET && Battery_Sta.work_state == STANDARD_STATE)
       {
          disconnect_cnt ++;
          if(disconnect_cnt >= DISCONNECT_TIMEOUT)
          {
              if(Battery_Sta.error_state &
                      (BATTERY_VOLTAGE_HIGH | BATTERY_CELL_VOLTAGE_HIGH | BATTERY_CHARGE_TEMPERATURE_LOW | BATTERY_CHARGE_TEMPERATURE_HIGH | BATTERY_OVERCURRENT |
                        //放电异常
                       BATTERY_CELL_VOLTAGE_LOW | BATTERY_VOLTAGE_LOW))

              {
                  rt_kprintf("\r\n  error state clear   \r\n");
                  Battery_Sta.error_state &= ~(BATTERY_VOLTAGE_HIGH | BATTERY_CELL_VOLTAGE_HIGH | BATTERY_CHARGE_TEMPERATURE_LOW | BATTERY_CHARGE_TEMPERATURE_HIGH | BATTERY_OVERCURRENT |
                                               //放电异常
                                               BATTERY_CELL_VOLTAGE_LOW | BATTERY_VOLTAGE_LOW);
                  disconnect_cnt =0;
                  BEEP_OFF;
              }

          }

       }
       else if(disconnect_cnt != 0)
           disconnect_cnt =0;

       //错误状态处理
       error_state_deal();
 }


void WarnStateUpdate()
{
    static uint16_t clear_cnt=0;
    //Battery_Sta.work_state = CHARGE_STATE;

    //总电池过压
          if(Battery_Sta.battery_sum_voltage >= BATTERY_VOLATGE_HM) //总电压大于 4350 * 12
          {
              warn_cnt[0]++;
               if(warn_cnt[0] > OVER_VOLTAGE_TEMP_NUM )
               {
                   warn_cnt[0] =0;
                  Battery_Sta.warn_state |=BATTERY_VOLTAGE_HIGH_WARN;
                  rt_kprintf("warn: BATTERY_VOLTAGE_HIGH_WARN");
               }
          }
          else if(Battery_Sta.battery_sum_voltage <= BATTERY_VOLATGE_HRECORVE  &&  (Battery_Sta.warn_state & BATTERY_VOLTAGE_HIGH_WARN)) //高压恢复
          {
              warn_cnt[1]++;
              if(warn_cnt[1] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[1] =0;
                 Battery_Sta.warn_state &= ~BATTERY_VOLTAGE_HIGH_WARN;
              }
          }
          else {
              warn_cnt[0] =0;
              warn_cnt[1] =0;
          }

          //总电池欠压
          if(Battery_Sta.battery_sum_voltage < BATTERY_VOLATGE_LM)
          {
              warn_cnt[2]++;
               if(warn_cnt[2] > OVER_VOLTAGE_TEMP_NUM )
               {
                   warn_cnt[2] =0;
                 Battery_Sta.warn_state |=BATTERY_VOLTAGE_LOW_WARN;
                 rt_kprintf("warn: BATTERY_VOLTAGE_LOW_WARN");
               }
          }
          else if(Battery_Sta.battery_sum_voltage >= BATTERY_VOLATGE_LRECORVE  &&  (Battery_Sta.warn_state & BATTERY_VOLTAGE_LOW_WARN))
          {
              warn_cnt[3]++;
              if(warn_cnt[3] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[3] =0;
                Battery_Sta.warn_state &= ~BATTERY_VOLTAGE_LOW_WARN;
              }
          }
          else {
              warn_cnt[2] =0;
              warn_cnt[3] =0;
          }

          //电池充电低温
          if(Battery_Sta.work_state == CHARGE_STATE &&(Battery_Sta.ntc1 <= BATTERY_CHARGE_TEMP_LM || Battery_Sta.ntc2 <= BATTERY_CHARGE_TEMP_LM ||Battery_Sta.ntc3 <= BATTERY_CHARGE_TEMP_LM))
          {
              warn_cnt[8]++;
              if(warn_cnt[8] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[8] =0;
                Battery_Sta.warn_state |=BATTERY_CHARGE_TEMPERATURE_LOW_WARN;
                rt_kprintf("warn: BATTERY_CHARGE_TEMPERATURE_LOW_WARN");
              }
          }
          else if((Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE ||
                  (Battery_Sta.ntc1 >= BATTERY_CHARGE_TEMP_LMRECORVE && Battery_Sta.ntc2 >=BATTERY_CHARGE_TEMP_LMRECORVE  && Battery_Sta.ntc3 >=BATTERY_CHARGE_TEMP_LMRECORVE))
                  && (Battery_Sta.warn_state & BATTERY_CHARGE_TEMPERATURE_LOW_WARN) )
          {
              warn_cnt[9]++;
              if(warn_cnt[9] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[9] =0;
                Battery_Sta.warn_state &= ~BATTERY_CHARGE_TEMPERATURE_LOW_WARN;
              }
          }
          else
          {
              warn_cnt[8] =0;
              warn_cnt[9] =0;
          }

          //电池充电高温
          if(Battery_Sta.work_state == CHARGE_STATE &&
            (Battery_Sta.ntc1 > BATTERY_CHARGE_TEMP_HM || Battery_Sta.ntc2 > BATTERY_CHARGE_TEMP_HM ||Battery_Sta.ntc3 > BATTERY_CHARGE_TEMP_HM))
          {
              warn_cnt[4]++;
              if(warn_cnt[4] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[4] =0;
                Battery_Sta.warn_state |=BATTERY_CHARGE_TEMPERATURE_HIGH_WARN;
                rt_kprintf("warn: BATTERY_CHARGE_TEMPERATURE_HIGH_WARN");
              }
          }
          else if((Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE ||
                  (Battery_Sta.ntc1 < BATTERY_CHARGE_TEMP_HRECORVE && Battery_Sta.ntc2 <BATTERY_CHARGE_TEMP_HRECORVE && Battery_Sta.ntc3 <BATTERY_CHARGE_TEMP_HRECORVE))
                  && (Battery_Sta.warn_state & (BATTERY_CHARGE_TEMPERATURE_HIGH_WARN)))
          {
              warn_cnt[5]++;
              if(warn_cnt[5] > OVER_VOLTAGE_TEMP_NUM )
              {
                  warn_cnt[5] =0;
                Battery_Sta.warn_state &= ~(BATTERY_CHARGE_TEMPERATURE_HIGH_WARN );
              }
          }
          else {
              warn_cnt[5] =0;
              warn_cnt[4] =0;
          }

          //MOS温度异常
         if(Battery_Sta.mos_chip_temperature1 <= MOS_TEMP_MIN || Battery_Sta.mos_chip_temperature1 >= MOS_TEMP_HM ||
            Battery_Sta.mos_chip_temperature2 <= MOS_TEMP_MIN || Battery_Sta.mos_chip_temperature2 >= MOS_TEMP_HM)
         {
             warn_cnt[6]++;
             if(warn_cnt[6] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[6] =0;
                 Battery_Sta.warn_state |= MOS_TEMPERATURE_HIGH_WARN;
                 rt_kprintf("warn: MOS_TEMPERATURE_HIGH_WARN");
             }
         }
         else if(Battery_Sta.mos_chip_temperature1 >= MOS_TEMP_MIN_RECORVE && Battery_Sta.mos_chip_temperature1 <= MOS_TEMP_HRECORVE &&
                 Battery_Sta.mos_chip_temperature2 >= MOS_TEMP_MIN_RECORVE && Battery_Sta.mos_chip_temperature2 <= MOS_TEMP_HRECORVE &&
                 (Battery_Sta.warn_state & MOS_TEMPERATURE_HIGH_WARN))
         {
             warn_cnt[7]++;
             if(warn_cnt[7] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[7] =0;
                 Battery_Sta.warn_state &= ~MOS_TEMPERATURE_HIGH_WARN;
             }
         }
         else
         {
             warn_cnt[6] =0;
             warn_cnt[7] =0;
         }

         //单节电池过压
         if(Battery_Sta.single_cell_max_voltage >= BATTERY_CELL_VOLATGE_HM )
         {
             warn_cnt[10]++;
             if(warn_cnt[10] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[10] =0;
                 Battery_Sta.warn_state |= BATTERY_CELL_VOLTAGE_HIGH_WARN;
                 rt_kprintf("warn: BATTERY_CELL_VOLTAGE_HIGH_WARN");
             }

         }
         else if(Battery_Sta.single_cell_max_voltage <= BATTERY_CELL_VOLATGE_HRECORVE   &&  (Battery_Sta.warn_state & BATTERY_CELL_VOLTAGE_HIGH_WARN)) //高压恢复
         {
             warn_cnt[11]++;
             if(warn_cnt[11] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[11] =0;
                Battery_Sta.warn_state &= ~BATTERY_CELL_VOLTAGE_HIGH_WARN;
             }
         }
         else {
             warn_cnt[10] =0;
             warn_cnt[11] =0;
         }

         //单节电池欠压
         if(Battery_Sta.single_cell_min_voltage <= BATTERY_CELL_VOLATGE_LL ||
           (Battery_Sta.single_cell_min_voltage <= BATTERY_CELL_VOLATGE_LM && Battery_Sta.battery_current <= 10000))
           {
             warn_cnt[12]++;
               if(warn_cnt[12] > OVER_VOLTAGE_TEMP_NUM )
               {
                   warn_cnt[12] =0;
                   Battery_Sta.warn_state |= BATTERY_CELL_VOLTAGE_LOW_WARN;
                   rt_kprintf("warn: BATTERY_CELL_VOLTAGE_LOW_WARN");
               }

           }
           else if(Battery_Sta.single_cell_min_voltage >= BATTERY_CELL_VOLATGE_LRECORVE   &&  (Battery_Sta.warn_state & BATTERY_CELL_VOLTAGE_LOW_WARN)) //高压恢复
           {
               warn_cnt[13]++;
               if(warn_cnt[13] > OVER_VOLTAGE_TEMP_NUM )
               {
                   warn_cnt[13] =0;
                  Battery_Sta.warn_state &= ~BATTERY_CELL_VOLTAGE_LOW_WARN;
               }
           }
           else {
               warn_cnt[12] =0;
               warn_cnt[13] =0;
           }

         //放电过流
         if(Battery_Sta.work_state != CHARGE_STATE && Battery_Sta.battery_current >= DISCHARGE_OVERCURRENT )
           {
             warn_cnt[14]++;
               if(warn_cnt[14] > OVER_CURRENT_NUM )
               {
                   warn_cnt[14] =0;
                   Battery_Sta.warn_state |= BATTERY_DIS_OVERCURRENT_WARN;
                   rt_kprintf("warn: BATTERY_DIS_OVERCURRENT_WARN");
               }

           }
           else if(Battery_Sta.work_state == CHARGE_STATE ||(Battery_Sta.battery_current  <  DISCHARGE_OVERCURRENT_RECORVE &&   (Battery_Sta.warn_state & BATTERY_DIS_OVERCURRENT_WARN))) //过流恢复
           {
               warn_cnt[15]++;
               if(warn_cnt[15] > OVER_CURRENT_NUM )
               {
                   warn_cnt[15] =0;
                  Battery_Sta.warn_state &= ~BATTERY_DIS_OVERCURRENT_WARN;
               }
           }
           else {
               warn_cnt[14] =0;
               warn_cnt[15] =0;
           }

         //电池放电低温
         if(Battery_Sta.work_state != CHARGE_STATE &&
           (Battery_Sta.ntc1 <= BATTERY_DISCHARGE_TEMP_LM || Battery_Sta.ntc2 <= BATTERY_DISCHARGE_TEMP_LM ||Battery_Sta.ntc3 <= BATTERY_DISCHARGE_TEMP_LM))
         {
             warn_cnt[16]++;
             if(warn_cnt[16] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[16] =0;
               Battery_Sta.warn_state |=BATTERY_DISCHARGE_TEMPER_LOW_WARN;
               rt_kprintf("warn: BATTERY_DISCHARGE_TEMPER_LOW_WARN");
             }
         }
         else if((Battery_Sta.work_state == CHARGE_STATE ||
                 (Battery_Sta.ntc1 >= BATTERY_DISCHARGE_TEMP_LRECORVE && Battery_Sta.ntc2 >=BATTERY_DISCHARGE_TEMP_LRECORVE  && Battery_Sta.ntc3 >=BATTERY_DISCHARGE_TEMP_LRECORVE))
                 && (Battery_Sta.warn_state & BATTERY_DISCHARGE_TEMPER_LOW_WARN))
         {
             warn_cnt[17]++;
             if(warn_cnt[17] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[17] =0;
               Battery_Sta.warn_state &= ~BATTERY_DISCHARGE_TEMPER_LOW_WARN;
             }
         }
         else
         {
             warn_cnt[16] =0;
             warn_cnt[17] =0;
         }

         //电池放电高温
         if(Battery_Sta.work_state != CHARGE_STATE &&
           (Battery_Sta.ntc1 > BATTERY_DISCHARGE_TEMP_HM || Battery_Sta.ntc2 > BATTERY_DISCHARGE_TEMP_HM ||Battery_Sta.ntc3 > BATTERY_DISCHARGE_TEMP_HM))
         {
             warn_cnt[18]++;
             if(warn_cnt[18] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[18] =0;
               Battery_Sta.warn_state |=BATTERY_DISCHARGE_TEMPER_HIGH_WARN;
               rt_kprintf("warn: BATTERY_DISCHARGE_TEMPER_HIGH_WARN");
             }
         }
         else if((Battery_Sta.work_state == CHARGE_STATE  ||
                 (Battery_Sta.ntc1 < BATTERY_DISCHARGE_TEMP_HRECORVE && Battery_Sta.ntc2 <BATTERY_DISCHARGE_TEMP_HRECORVE && Battery_Sta.ntc3 <BATTERY_DISCHARGE_TEMP_HRECORVE))
                 && (Battery_Sta.warn_state & BATTERY_DISCHARGE_TEMPER_HIGH_WARN))
         {
             warn_cnt[19]++;
             if(warn_cnt[19] > OVER_VOLTAGE_TEMP_NUM )
             {
                 warn_cnt[19] =0;
               Battery_Sta.warn_state &= ~BATTERY_DISCHARGE_TEMPER_HIGH_WARN;
             }
         }
         else {
             warn_cnt[18] =0;
             warn_cnt[19] =0;
         }

         //充电过流
       if(Battery_Sta.work_state == CHARGE_STATE && Battery_Sta.battery_current <= CHARGE_OVERCURRENT_WARN )
         {
           warn_cnt[21]++;
             if(warn_cnt[21] > OVER_CURRENT_NUM )
             {
                 warn_cnt[21] =0;
                 Battery_Sta.warn_state |= BATTERY_OVERCURRENT_WARN;
                 rt_kprintf("warn: BATTERY_OVERCURRENT_WARN");
             }

         }
         else if((Battery_Sta.warn_state & BATTERY_OVERCURRENT_WARN) &&
                 (Battery_Sta.work_state == CHARGE_STATE && Battery_Sta.battery_current  >  CHARGE_OVERCURRENT_RECORVE) ) //过流恢复
         {
             warn_cnt[23]++;
             if(warn_cnt[23] > OVER_CURRENT_NUM )
             {
                 warn_cnt[23] =0;
                Battery_Sta.warn_state &= ~BATTERY_OVERCURRENT_WARN;
             }
         }
         else {
             warn_cnt[21] =0;
             warn_cnt[22] =0;
             warn_cnt[23] =0;
         }

       //断开连接 异常状态清除
       if(CHARGE_DET == GPIO_PIN_SET && LOAD_DET == GPIO_PIN_SET && Battery_Sta.work_state == STANDARD_STATE)
       {
           clear_cnt ++;
          if(clear_cnt >= DISCONNECT_TIMEOUT)
          {
              if(Battery_Sta.warn_state & (BATTERY_OVERCURRENT_WARN ))

              {
                  rt_kprintf("\r\n  warn state clear   \r\n");
                  Battery_Sta.warn_state &= ~BATTERY_OVERCURRENT_WARN;
                  clear_cnt =0;
              }

          }

       }
       else if(clear_cnt != 0)
           clear_cnt =0;
 }


/********************************************************************
函 数 名：void  error_state_scan(void)
功 能：异常状态监控
说 明：
调 用：
入口参数：
返 回 值：无
***********************************************************************/
void error_state_deal(void)
{
    //static uint16_t charge_over_time=0;
    if (Battery_Sta.battery_current <=100 && Battery_Sta.battery_current>= -100) {
        //放电保护
        if((Battery_Sta.work_state == DISCHARGE_STATE || Battery_Sta.work_state == FLY_STATE) &&
          (Battery_Sta.error_state & (BATTERY_CELL_VOLTAGE_LOW | BATTERY_VOLTAGE_LOW |BATTERY_DISCHARGE_TEMPER_HIGH |
                                      BATTERY_DISCHARGE_TEMPER_LOW | MOS_TEMPERATURE_HIGH | BATTERY_SHORT_CITCUIT)))
        {
            //charge_over_time++;
            //if(charge_over_time >= EVENT_CONT_NUM)
            //{
                Battery_Sta.charge_mos_state = false;
                Battery_Sta.work_state = STANDARD_STATE;
                //charge_over_time =0;
                Charge_Mos_Off();
                Discharge_Mos_Off();
                BEEP_ON;
            //}
        }

    }
    //else
        //charge_over_time = 0;


    //充电保护
    if(Battery_Sta.work_state == CHARGE_STATE &&  Battery_Sta.charge_mos_state ==true &&
      (Battery_Sta.error_state & (BATTERY_CELL_VOLTAGE_HIGH | BATTERY_VOLTAGE_HIGH |BATTERY_CHARGE_TEMPERATURE_HIGH |BATTERY_CHARGE_TEMPERATURE_LOW | BATTERY_OVERCURRENT)))//
    {
        //关闭充电mos
        Battery_Sta.work_state = STANDARD_STATE;
        Charge_Mos_Off();
        Battery_Sta.charge_mos_state =0;
        Discharge_Mos_Off();
        BEEP_ON;
    }

}




/********************************************************************
函 数 名：void  findBatteryExtremesPtr(BATTERY_INFO  *Battery)
功 能：确定电池最高最低电压以及对应编号
说 明：
调 用：
入口参数：BATTERY_INFO  *Battery
返 回 值：无
***********************************************************************/
void findBatteryExtremesPtr(BATTERY_INFO  *Battery)
{
    float max_volt = Battery->battery_cell_voltage[0];
    float min_volt = Battery->battery_cell_voltage[0];
    Battery->cell_max_index = 0;
    Battery->cell_min_index = 0;

    for (int i = 0; i < BATTERY_NUM; i++) {
        if (Battery->battery_cell_voltage[i] > max_volt) {
            max_volt = Battery->battery_cell_voltage[i];
            Battery->cell_max_index = i ;
        } else if (Battery->battery_cell_voltage[i] < min_volt) {
            min_volt = Battery->battery_cell_voltage[i];
            Battery->cell_min_index = i ;
        }
    }

    Battery->single_cell_max_voltage = max_volt;
    Battery->single_cell_min_voltage = min_volt;
    Battery->voltage_difference = max_volt - min_volt;

}



void BatteryFullProtect(BATTERY_INFO Battery)
{
    static uint16_t full_volt_cnt = 0;

    if(Battery_Sta.work_state == CHARGE_STATE)
    {
        if(Battery.single_cell_min_voltage >= 4300)
        {
            if(Battery.battery_current <= 0 && Battery.battery_current >=  -500)
            {
                full_volt_cnt++;
                if(FULL_PROTECT_TIMEOUT <= full_volt_cnt)
                {
                    rt_kprintf("battery voltage max  timeout off\r\n");
                    Charge_Mos_Off();
                    Battery_Sta.charge_mos_state =0;
                    Discharge_Mos_Off();
                    //BMS_OFF;//关机
                    BmsSystemShutdown();
                }

            }else if(full_volt_cnt)
                full_volt_cnt =0;

        }else if(full_volt_cnt)
            full_volt_cnt =0;

    }
    else if(full_volt_cnt)
        full_volt_cnt =0;


}

void BmsSystemShutdown(void)
{
 //   static uint16_t delay_time = 0;
    WriteSocEeprom ();

#if 0
    delay_time++;
    if (delay_time >= WRITE_EEPROM_TIMEOUT)
    {
        delay_time = 0;
#endif
        BMS_OFF;

}


