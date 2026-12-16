
#include "TS-300B.h"

extern ADC_HandleTypeDef hadc1;
// void TS_Init(void)
// {
// 	{
// 		GPIO_InitTypeDef GPIO_InitStructure;
		
// 		RCC_APB2PeriphClockCmd (TS_GPIO_CLK, ENABLE );	// 打开 ADC IO端口时钟
// 		GPIO_InitStructure.GPIO_Pin = TS_GPIO_PIN;					// 配置 ADC IO 引脚模式
// 		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		// 设置为模拟输入
		
// 		GPIO_Init(TS_GPIO_PORT, &GPIO_InitStructure);				// 初始化 ADC IO
 
// 		ADCx_Init();
// 	}
 
// }
 
 
uint16_t TS_ADC_Read(void)
{
	//设置指定ADC的规则组通道，采样时间
	return HAL_ADC_GetValue(&hadc1);
}
 
 
 
float TS_GetData(uint16_t ADC_Value)
{
	float TS_DAT;
	static float filtered = -1.0f;
	static uint16_t startup = 0;

	if (filtered < 0.0f)
		filtered = (float)ADC_Value;

	if (startup < 50)
	{
		startup++;
		filtered = (float)ADC_Value;
	}
	else
	{
		filtered = 0.8f * filtered + 0.2f * (float)ADC_Value;
	}

	TS_DAT = 50.13f - 0.02613f * filtered;

	if (TS_DAT < 0.0f) TS_DAT = 0.0f;
	
	return TS_DAT;

}

