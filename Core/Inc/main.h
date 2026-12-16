/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define voice_contorl_Pin GPIO_PIN_5
#define voice_contorl_GPIO_Port GPIOB
#define ESPCS_Pin GPIO_PIN_4
#define ESPCS_GPIO_Port GPIOD
#define Reliefvalve_Pin GPIO_PIN_8
#define Reliefvalve_GPIO_Port GPIOA
#define Aeration_Pin GPIO_PIN_12
#define Aeration_GPIO_Port GPIOA
#define Flocculant_Pin GPIO_PIN_11
#define Flocculant_GPIO_Port GPIOA
#define Light_Pin GPIO_PIN_2
#define Light_GPIO_Port GPIOA
#define Pump_Pin GPIO_PIN_10
#define Pump_GPIO_Port GPIOB
#define Beef_Pin GPIO_PIN_11
#define Beef_GPIO_Port GPIOB
#define PH_adjust_Pin GPIO_PIN_7
#define PH_adjust_GPIO_Port GPIOA
#define Backwash_Pin GPIO_PIN_5
#define Backwash_GPIO_Port GPIOA
#define Bisinfection_Pin GPIO_PIN_3
#define Bisinfection_GPIO_Port GPIOA
#define display_Pin GPIO_PIN_0
#define display_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
extern volatile uint8_t g_touchgfxRedrawNeeded;
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
