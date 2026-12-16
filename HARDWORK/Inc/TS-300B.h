#ifndef __TS_300B_H
#define	__TS_300B_H
#include "stm32h7xx_hal.h"

#include "delay.h"
#include "math.h"
 
 
#define TS_READ_TIMES	10  //TS浊度传感器ADC循环读取次数
#define TS_K            4.934f
 
/***************根据自己需求更改****************/
// TS GPIO宏定义
 
#define		TS_GPIO_CLK								RCC_APB2Periph_GPIOA
#define 	TS_GPIO_PORT							GPIOA
#define 	TS_GPIO_PIN								GPIO_Pin_0
#define   ADC_CHANNEL								ADC_Channel_0	// ADC 通道宏定义
 
 
/*********************END**********************/
 
 

float TS_GetData(uint16_t ADC_Value);
 
#endif /* __TS_300B_H */

