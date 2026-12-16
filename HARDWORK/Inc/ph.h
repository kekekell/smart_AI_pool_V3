#ifndef __PH_H
#define	__PH_H
#include "delay.h"
#include "main.h"
 
/*****************辰哥单片机设计******************
											STM32
 * 文件			:	PH传感器h文件                   
 * 版本			: V1.0
 * 日期			: 2025.2.4
 * MCU			:	STM32F103C8T6
 * 接口			:	见代码							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥
**********************BEGIN***********************/
 
#define PH_READ_TIMES	10  //PH传感器ADC循环读取次数
 
/***************根据自己需求更改****************/
// PH GPIO宏定义
 
// #define		PH_GPIO_CLK								RCC_APB2Periph_GPIOA
// #define 	PH_GPIO_PORT							GPIOA
// #define 	PH_GPIO_PIN								GPIO_Pin_0
// #define   ADC_CHANNEL								ADC_Channel_0	// ADC 通道宏定义
 
 
/*********************END**********************/
 
 
void PH_Init(void);
float PH_GetData(uint16_t ADC_Value);
 
#endif /* __PH_H */
 