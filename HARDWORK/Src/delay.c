#include "delay.h"
#include "cmsis_os2.h"
extern TIM_HandleTypeDef htim16;
void delay_ms(uint16_t ms){
    osDelay(ms);
}

   void delay_us(uint32_t nus)
{

    uint16_t  differ = 0xffff-nus-5;
    //设置定时器2的技术初始值
  __HAL_TIM_SetCounter(&htim16,differ);
  //开启定时器
  HAL_TIM_Base_Start(&htim16);

  while( differ<0xffff-5)
    {
        differ = __HAL_TIM_GetCounter(&htim16);
    };
 //关闭定时器
  HAL_TIM_Base_Stop(&htim16);
}



