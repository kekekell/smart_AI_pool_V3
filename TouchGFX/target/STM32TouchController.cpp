/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : STM32TouchController.cpp
  ******************************************************************************
  * This file was created by TouchGFX Generator 4.26.1. This file is only
  * generated once! Delete this file from your project and re-generate code
  * using STM32CubeMX or change this file manually to update it.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* USER CODE BEGIN STM32TouchController */

#include <STM32TouchController.hpp>
extern "C" 
{
           
	#include "tough_800x480.h"
}
void STM32TouchController::init()
{
    /**
     * Initialize touch controller and driver
     *
     */

}

bool STM32TouchController::sampleTouch(int32_t& x, int32_t& y)
{
// 需要注意的是，GT9xx系列的触摸IC，触摸扫描的周期需要大于10ms（电容屏坐标检测需要一定的时间）
// TouchGFX的 tick 刷新是在LTDC的行中断里进行的，按照例程的配置，也就是刷新率在60HZ左右，完全满足条件
	
	Touch_Scan();	// 调用触摸扫描

	if(touchInfo.flag == 1)		// 如果检测到触摸
	{
		x = touchInfo.x[0];		// 赋予坐标值
		y = touchInfo.y[0];
		return true;
	}
	else
	{
		return false;	
	}
}



/* USER CODE END STM32TouchController */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
