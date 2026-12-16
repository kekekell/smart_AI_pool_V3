/********************(C) COPRIGHT 2019 Crownto electronic **************************
 * 文件名  ：TDS.c
**********************************************************************************/

#include <string.h>
#include "delay.h"
#include "TDS.h"
#include "math.h"
#include "DS18B20.h"
#include "stm32h7xx_hal.h"

// 外部ADC句柄
extern ADC_HandleTypeDef hadc1;
 
float TDS=0.0,TDS_voltage;
float TDS_value=0.0,voltage_value;
 
float kValue=0.976;
float TEMP_Value=250;
 
// 用于保存转换计算后的电压值 	 
float ADC_ConvertedValueLocal; 
 
/**************温度采集函数***************/
void TEMP_Value_Conversion()
{
    TEMP_Value=raw_temp*0.0625f;
}
 
/**************TDS值采集函数***************/
float TDS_Value_Conversion(uint16_t ADC_Value)
{
   
    float TDS_DAT;
    TEMP_Value_Conversion();
    
    // // AD转换计算，STM32H743是16位ADC
    // ADC_ConvertedValueLocal=((float)ADC_ConvertedValue/65536*3.3)*(1.0+0.02*(TEMP_Value/10-25.0)); 
    
    // TDS_value=(66.71*ADC_Value*ADC_Value*ADC_Value - 
    // 127.93*ADC_Value*ADC_Value + 428.7*ADC_Value);
    TDS_DAT = (ADC_Value/4095.0)*3.3;
	TDS_DAT = 66.71*TDS_DAT*TDS_DAT*TDS_DAT-127.93*TDS_DAT*TDS_DAT+428.7*TDS_DAT;
    if((TDS_DAT<=0)){TDS_DAT=0;}
    if((TDS_DAT>1400)){TDS_DAT=1400;}	
    return TDS_DAT;
}
 
 
/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */

 
/*********************************************END OF FILE**********************/