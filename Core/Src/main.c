/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "app_touchgfx.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "dcmi_ov2640.h" 
//#include "ff.h"
#include "lcd_fonts.h"
#include "sdram.h"
#include "led.h"
#include "ltdc.h"
//#include <cstdint>
//#include <cstdint>
#include <stdio.h>
#include <stdlib.h>
#include "stm32h7xx_hal_adc.h"
#include "stm32h7xx_hal_adc_ex.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_uart.h"
#include "tough_800x480.h"
#include "Data_mit.h"
#include "save_config.h"
#include "DS18B20.h"
#include "TS-300B.h"
#include "TDS.h"
#include "Beef.h"
#include "ph.h"
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <sys/_types.h>
#include "yf-s401.h"
#include "yewei.h"
#include "MPU6050.h"
#include "task.h"
#include "portable.h"
#include "Bsp.h"
//#include "dcmi_ov2640.h"
#include "AI_main.h"
#include "serial.h"
#include "sd_storage.h"
#include "NanoEdgeAI.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
osMessageQueueId_t AISLActQueueHandle;
const osMessageQueueAttr_t AISLActQueue_attributes = {
  .name = "AISLActQueue"
};
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
extern osMessageQueueId_t SensordataHandle;
extern osMessageQueueId_t Sensordata1Handle;
extern osMessageQueueId_t Sensordata2Handle;
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

CRC_HandleTypeDef hcrc;

DCMI_HandleTypeDef hdcmi;
DMA_HandleTypeDef hdma_dcmi;

DMA2D_HandleTypeDef hdma2d;

I2C_HandleTypeDef hi2c1;

IWDG_HandleTypeDef hiwdg1;

LTDC_HandleTypeDef hltdc;

RTC_HandleTypeDef hrtc;

SD_HandleTypeDef hsd1;

SPI_HandleTypeDef hspi2;
DMA_HandleTypeDef hdma_spi2_tx;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim7;
TIM_HandleTypeDef htim16;

UART_HandleTypeDef huart4;
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart1_tx;

SDRAM_HandleTypeDef hsdram1;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for ledTask02 */
osThreadId_t ledTask02Handle;
const osThreadAttr_t ledTask02_attributes = {
  .name = "ledTask02",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for SensorTask03 */
osThreadId_t SensorTask03Handle;
const osThreadAttr_t SensorTask03_attributes = {
  .name = "SensorTask03",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for ai_Task */
osThreadId_t ai_TaskHandle;
const osThreadAttr_t ai_Task_attributes = {
  .name = "ai_Task",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for LogTask */
osThreadId_t LogTaskHandle;
const osThreadAttr_t LogTask_attributes = {
  .name = "LogTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for ControlTask */
osThreadId_t ControlTaskHandle;
const osThreadAttr_t ControlTask_attributes = {
  .name = "ControlTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal7,
};
/* Definitions for OV2640Task */
osThreadId_t OV2640TaskHandle;
const osThreadAttr_t OV2640Task_attributes = {
  .name = "OV2640Task",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal3,
};
/* Definitions for DebugTask */
osThreadId_t DebugTaskHandle;
const osThreadAttr_t DebugTask_attributes = {
  .name = "DebugTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for SPITask */
osThreadId_t SPITaskHandle;
const osThreadAttr_t SPITask_attributes = {
  .name = "SPITask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow7,
};
/* Definitions for Sensordata */
osMessageQueueId_t SensordataHandle;
const osMessageQueueAttr_t Sensordata_attributes = {
  .name = "Sensordata"
};
/* Definitions for timedata */
osMessageQueueId_t timedataHandle;
const osMessageQueueAttr_t timedata_attributes = {
  .name = "timedata"
};
/* Definitions for usartdata */
osMessageQueueId_t usartdataHandle;
const osMessageQueueAttr_t usartdata_attributes = {
  .name = "usartdata"
};
/* Definitions for usartrxdata */
osMessageQueueId_t usartrxdataHandle;
const osMessageQueueAttr_t usartrxdata_attributes = {
  .name = "usartrxdata"
};
/* Definitions for Logdata */
osMessageQueueId_t LogdataHandle;
const osMessageQueueAttr_t Logdata_attributes = {
  .name = "Logdata"
};
/* Definitions for Safetydata */
osMessageQueueId_t SafetydataHandle;
const osMessageQueueAttr_t Safetydata_attributes = {
  .name = "Safetydata"
};
/* Definitions for AIPagedata */
osMessageQueueId_t AIPagedataHandle;
const osMessageQueueAttr_t AIPagedata_attributes = {
  .name = "AIPagedata"
};
/* Definitions for usartAIslmdata */
osMessageQueueId_t usartAIslmdataHandle;
const osMessageQueueAttr_t usartAIslmdata_attributes = {
  .name = "usartAIslmdata"
};
/* Definitions for usartAIpagedata */
osMessageQueueId_t usartAIpagedataHandle;
const osMessageQueueAttr_t usartAIpagedata_attributes = {
  .name = "usartAIpagedata"
};
/* Definitions for Sensorcmd */
osMessageQueueId_t SensorcmdHandle;
const osMessageQueueAttr_t Sensorcmd_attributes = {
  .name = "Sensorcmd"
};
/* Definitions for ContorlQueueData */
osMessageQueueId_t ContorlQueueDataHandle;
const osMessageQueueAttr_t ContorlQueueData_attributes = {
  .name = "ContorlQueueData"
};
/* Definitions for Sensordata1 */
osMessageQueueId_t Sensordata1Handle;
const osMessageQueueAttr_t Sensordata1_attributes = {
  .name = "Sensordata1"
};
/* Definitions for Sensordata2 */
osMessageQueueId_t Sensordata2Handle;
const osMessageQueueAttr_t Sensordata2_attributes = {
  .name = "Sensordata2"
};
/* Definitions for Logdata1 */
osMessageQueueId_t Logdata1Handle;
const osMessageQueueAttr_t Logdata1_attributes = {
  .name = "Logdata1"
};
/* Definitions for AIViewdata */
osMessageQueueId_t AIViewdataHandle;
const osMessageQueueAttr_t AIViewdata_attributes = {
  .name = "AIViewdata"
};
/* Definitions for BspData */
osMessageQueueId_t BspDataHandle;
const osMessageQueueAttr_t BspData_attributes = {
  .name = "BspData"
};
/* Definitions for usartESPdata */
osMessageQueueId_t usartESPdataHandle;
const osMessageQueueAttr_t usartESPdata_attributes = {
  .name = "usartESPdata"
};
/* Definitions for SnapUpdate */
osMessageQueueId_t SnapUpdateHandle;
const osMessageQueueAttr_t SnapUpdate_attributes = {
  .name = "SnapUpdate"
};
/* Definitions for ImgNavHandle */
osMessageQueueId_t ImgNavHandleHandle;
const osMessageQueueAttr_t ImgNavHandle_attributes = {
  .name = "ImgNavHandle"
};
/* Definitions for JournalNav */
osMessageQueueId_t JournalNavHandle;
const osMessageQueueAttr_t JournalNav_attributes = {
  .name = "JournalNav"
};
/* Definitions for ContorlStatus */
osMessageQueueId_t ContorlStatusHandle;
const osMessageQueueAttr_t ContorlStatus_attributes = {
  .name = "ContorlStatus"
};
/* Definitions for liutiaidata */
osMessageQueueId_t liutiaidataHandle;
const osMessageQueueAttr_t liutiaidata_attributes = {
  .name = "liutiaidata"
};
/* Definitions for respAction */
osMessageQueueId_t respActionHandle;
const osMessageQueueAttr_t respAction_attributes = {
  .name = "respAction"
};
/* Definitions for AISLAct */
osMessageQueueId_t AISLActHandle;
const osMessageQueueAttr_t AISLAct_attributes = {
  .name = "AISLAct"
};
/* Definitions for DeviceCmd */
osMessageQueueId_t DeviceCmdHandle;
const osMessageQueueAttr_t DeviceCmd_attributes = {
  .name = "DeviceCmd"
};
/* Definitions for Analysis_flag */
osSemaphoreId_t Analysis_flagHandle;
const osSemaphoreAttr_t Analysis_flag_attributes = {
  .name = "Analysis_flag"
};
/* Definitions for AIPage_flag */
osSemaphoreId_t AIPage_flagHandle;
const osSemaphoreAttr_t AIPage_flag_attributes = {
  .name = "AIPage_flag"
};
/* Definitions for Accept_flag */
osSemaphoreId_t Accept_flagHandle;
const osSemaphoreAttr_t Accept_flag_attributes = {
  .name = "Accept_flag"
};
/* Definitions for AIslm_flag */
osSemaphoreId_t AIslm_flagHandle;
const osSemaphoreAttr_t AIslm_flag_attributes = {
  .name = "AIslm_flag"
};
/* Definitions for beef_flag */
osSemaphoreId_t beef_flagHandle;
const osSemaphoreAttr_t beef_flag_attributes = {
  .name = "beef_flag"
};
/* USER CODE BEGIN PV */
volatile uint8_t g_touchgfxRedrawNeeded = 0;
volatile int32_t g_log_page_index = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_FMC_Init(void);
static void MX_DMA2D_Init(void);
static void MX_LTDC_Init(void);
static void MX_CRC_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM16_Init(void);
static void MX_RTC_Init(void);
static void MX_SDMMC1_SD_Init(void);
static void MX_DCMI_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
static void MX_UART4_Init(void);
static void MX_TIM7_Init(void);
static void MX_SPI2_Init(void);
static void MX_IWDG1_Init(void);
static void MX_USART2_UART_Init(void);
void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);
void StartTask05(void *argument);
void StartTask06(void *argument);
void StartTask07(void *argument);
void StartTask08(void *argument);
void StartTask09(void *argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//#define COMMUNICATION_SPI
extern SPI_HandleTypeDef hspi2;
uint16_t waterspeed = 0;

static void SPI_Send_Frame(const uint8_t *data, uint16_t len)
{
    if (len == 0) return;
    HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 1000);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Enable the CPU Cache */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */
	
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_FMC_Init();
  MX_DMA2D_Init();
  MX_LTDC_Init();
  MX_CRC_Init();
  MX_ADC1_Init();
  MX_TIM16_Init();
  MX_RTC_Init();
  MX_SDMMC1_SD_Init();
  MX_DCMI_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_UART4_Init();
  MX_TIM7_Init();
  MX_SPI2_Init();
  MX_IWDG1_Init();
  MX_USART2_UART_Init();
  MX_TouchGFX_Init();
  /* Call PreOsInit function */
  MX_TouchGFX_PreOSInit();
  /* USER CODE BEGIN 2 */
  HAL_NVIC_SetPriority(EXTI4_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(EXTI4_IRQn);
  LED_Init();					// 初始化LED引脚
	LCD_RGB_Init();		// 初始化屏幕
	Touch_Init();				// 触摸屏初始化		
	
  
  
    HAL_TIM_Base_Start(&htim2);

	 HAL_TIM_Base_Start_IT(&htim7);

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of Analysis_flag */
  Analysis_flagHandle = osSemaphoreNew(1, 0, &Analysis_flag_attributes);

  /* creation of AIPage_flag */
  AIPage_flagHandle = osSemaphoreNew(1, 0, &AIPage_flag_attributes);

  /* creation of Accept_flag */
  Accept_flagHandle = osSemaphoreNew(1, 0, &Accept_flag_attributes);

  /* creation of AIslm_flag */
  AIslm_flagHandle = osSemaphoreNew(1, 0, &AIslm_flag_attributes);

  /* creation of beef_flag */
  beef_flagHandle = osSemaphoreNew(1, 0, &beef_flag_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of Sensordata */
  SensordataHandle = osMessageQueueNew (16, sizeof(waterdata), &Sensordata_attributes);

  /* creation of timedata */
  timedataHandle = osMessageQueueNew (16, sizeof(timedata), &timedata_attributes);

  /* creation of usartdata */
  usartdataHandle = osMessageQueueNew (256, sizeof(char*), &usartdata_attributes);

  /* creation of usartrxdata */
  usartrxdataHandle = osMessageQueueNew (256, sizeof(char*), &usartrxdata_attributes);

  /* creation of Logdata */
  LogdataHandle = osMessageQueueNew (16, sizeof(char*), &Logdata_attributes);

  /* creation of Safetydata */
  SafetydataHandle = osMessageQueueNew (16, sizeof(SaveData_t), &Safetydata_attributes);

  /* creation of AIPagedata */
  AIPagedataHandle = osMessageQueueNew (16, sizeof(AI_PageData), &AIPagedata_attributes);

  /* creation of usartAIslmdata */
  usartAIslmdataHandle = osMessageQueueNew (64, sizeof(char*), &usartAIslmdata_attributes);

  /* creation of usartAIpagedata */
  usartAIpagedataHandle = osMessageQueueNew (64, sizeof(char*), &usartAIpagedata_attributes);

  /* creation of Sensorcmd */
  SensorcmdHandle = osMessageQueueNew (16, sizeof(CommandType_t), &Sensorcmd_attributes);

  /* creation of ContorlQueueData */
  ContorlQueueDataHandle = osMessageQueueNew (16, sizeof(ContorlData), &ContorlQueueData_attributes);

  /* creation of Sensordata1 */
  Sensordata1Handle = osMessageQueueNew (16, sizeof(waterdata), &Sensordata1_attributes);

  /* creation of Sensordata2 */
  Sensordata2Handle = osMessageQueueNew (16, sizeof(waterdata), &Sensordata2_attributes);

  /* creation of Logdata1 */
  Logdata1Handle = osMessageQueueNew (16, sizeof(char*), &Logdata1_attributes);

  /* creation of AIViewdata */
  AIViewdataHandle = osMessageQueueNew (16, sizeof(AI_Result), &AIViewdata_attributes);

  /* creation of BspData */
  BspDataHandle = osMessageQueueNew (16, sizeof(BspOtherData), &BspData_attributes);

  /* creation of usartESPdata */
  usartESPdataHandle = osMessageQueueNew (16, sizeof(char*), &usartESPdata_attributes);

  /* creation of SnapUpdate */
  SnapUpdateHandle = osMessageQueueNew (8, sizeof(uint8_t), &SnapUpdate_attributes);

  /* creation of ImgNavHandle */
  ImgNavHandleHandle = osMessageQueueNew (8, sizeof(uint8_t), &ImgNavHandle_attributes);

  /* creation of JournalNav */
  JournalNavHandle = osMessageQueueNew (8, sizeof(uint8_t), &JournalNav_attributes);

  /* creation of ContorlStatus */
  ContorlStatusHandle = osMessageQueueNew (4, sizeof(ContorlData), &ContorlStatus_attributes);

  /* creation of liutiaidata */
  liutiaidataHandle = osMessageQueueNew (16, sizeof(liutidata), &liutiaidata_attributes);

  /* creation of respAction */
  respActionHandle = osMessageQueueNew (4, sizeof(RespActionData), &respAction_attributes);

  /* creation of AISLAct */
  AISLActHandle = osMessageQueueNew (16, 32, &AISLAct_attributes);

  /* creation of DeviceCmd */
  DeviceCmdHandle = osMessageQueueNew (8, 24, &DeviceCmd_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  AISLActQueueHandle = osMessageQueueNew (4, 32, &AISLActQueue_attributes);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of ledTask02 */
  ledTask02Handle = osThreadNew(StartTask02, NULL, &ledTask02_attributes);

  /* creation of SensorTask03 */
  SensorTask03Handle = osThreadNew(StartTask03, NULL, &SensorTask03_attributes);

  /* creation of ai_Task */
  ai_TaskHandle = osThreadNew(StartTask04, NULL, &ai_Task_attributes);

  /* creation of LogTask */
  LogTaskHandle = osThreadNew(StartTask05, NULL, &LogTask_attributes);

  /* creation of ControlTask */
  ControlTaskHandle = osThreadNew(StartTask06, NULL, &ControlTask_attributes);

  /* creation of OV2640Task */
  OV2640TaskHandle = osThreadNew(StartTask07, NULL, &OV2640Task_attributes);

  /* creation of DebugTask */
  DebugTaskHandle = osThreadNew(StartTask08, NULL, &DebugTask_attributes);

  /* creation of SPITask */
  SPITaskHandle = osThreadNew(StartTask09, NULL, &SPITask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  if (defaultTaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] defaultTask FAILED!\r\n", 29, 1000);
  }
  if (ledTask02Handle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] ledTask02 FAILED!\r\n", 28, 1000);
  }
  if (SensorTask03Handle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] SensorTask03 FAILED!\r\n", 31, 1000);
  }
  if (ai_TaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] ai_Task FAILED!\r\n", 26, 1000);
  }
  if (LogTaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] LogTask FAILED!\r\n", 26, 1000);
  }
  if (ControlTaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] ControlTask FAILED!\r\n", 30, 1000);
  }
  if (OV2640TaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] OV2640Task FAILED!\r\n", 29, 1000);
  }
  if (DebugTaskHandle == NULL) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] DebugTask FAILED!\r\n", 28, 1000);
  }
  HAL_UART_Transmit(&huart1, (uint8_t*)"[MAIN] All tasks created\r\n", 26, 1000);

  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_HIGH);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE
                              |RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC|RCC_PERIPHCLK_SDMMC
                              |RCC_PERIPHCLK_SPI2;
  PeriphClkInitStruct.PLL2.PLL2M = 5;
  PeriphClkInitStruct.PLL2.PLL2N = 30;
  PeriphClkInitStruct.PLL2.PLL2P = 3;
  PeriphClkInitStruct.PLL2.PLL2Q = 3;
  PeriphClkInitStruct.PLL2.PLL2R = 3;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.SdmmcClockSelection = RCC_SDMMCCLKSOURCE_PLL2;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL2;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV10;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DiscontinuousConvMode = ENABLE;
  hadc1.Init.NbrOfDiscConversion = 4;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  hadc1.Init.LeftBitShift = ADC_LEFTBITSHIFT_NONE;
  hadc1.Init.OversamplingMode = ENABLE;
  hadc1.Init.Oversampling.Ratio = 32;
  hadc1.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_5;
  hadc1.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
  hadc1.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_810CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  sConfig.OffsetSignedSaturation = DISABLE;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  sConfig.SamplingTime = ADC_SAMPLETIME_387CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = ADC_REGULAR_RANK_4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief CRC Initialization Function
  * @param None
  * @retval None
  */
static void MX_CRC_Init(void)
{

  /* USER CODE BEGIN CRC_Init 0 */

  /* USER CODE END CRC_Init 0 */

  /* USER CODE BEGIN CRC_Init 1 */

  /* USER CODE END CRC_Init 1 */
  hcrc.Instance = CRC;
  hcrc.Init.DefaultPolynomialUse = DEFAULT_POLYNOMIAL_ENABLE;
  hcrc.Init.DefaultInitValueUse = DEFAULT_INIT_VALUE_ENABLE;
  hcrc.Init.InputDataInversionMode = CRC_INPUTDATA_INVERSION_NONE;
  hcrc.Init.OutputDataInversionMode = CRC_OUTPUTDATA_INVERSION_DISABLE;
  hcrc.InputDataFormat = CRC_INPUTDATA_FORMAT_BYTES;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CRC_Init 2 */

  /* USER CODE END CRC_Init 2 */

}

/**
  * @brief DCMI Initialization Function
  * @param None
  * @retval None
  */
static void MX_DCMI_Init(void)
{

  /* USER CODE BEGIN DCMI_Init 0 */

  /* USER CODE END DCMI_Init 0 */

  /* USER CODE BEGIN DCMI_Init 1 */

  /* USER CODE END DCMI_Init 1 */
  hdcmi.Instance = DCMI;
  hdcmi.Init.SynchroMode = DCMI_SYNCHRO_HARDWARE;
  hdcmi.Init.PCKPolarity = DCMI_PCKPOLARITY_RISING;
  hdcmi.Init.VSPolarity = DCMI_VSPOLARITY_LOW;
  hdcmi.Init.HSPolarity = DCMI_HSPOLARITY_LOW;
  hdcmi.Init.CaptureRate = DCMI_CR_ALL_FRAME;
  hdcmi.Init.ExtendedDataMode = DCMI_EXTEND_DATA_8B;
  hdcmi.Init.JPEGMode = DCMI_JPEG_DISABLE;
  hdcmi.Init.ByteSelectMode = DCMI_BSM_ALL;
  hdcmi.Init.ByteSelectStart = DCMI_OEBS_ODD;
  hdcmi.Init.LineSelectMode = DCMI_LSM_ALL;
  hdcmi.Init.LineSelectStart = DCMI_OELS_ODD;
  if (HAL_DCMI_Init(&hdcmi) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DCMI_Init 2 */

  /* USER CODE END DCMI_Init 2 */

}

/**
  * @brief DMA2D Initialization Function
  * @param None
  * @retval None
  */
static void MX_DMA2D_Init(void)
{

  /* USER CODE BEGIN DMA2D_Init 0 */

  /* USER CODE END DMA2D_Init 0 */

  /* USER CODE BEGIN DMA2D_Init 1 */

  /* USER CODE END DMA2D_Init 1 */
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB565;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  hdma2d.LayerCfg[1].AlphaInverted = DMA2D_REGULAR_ALPHA;
  hdma2d.LayerCfg[1].RedBlueSwap = DMA2D_RB_REGULAR;
  hdma2d.LayerCfg[1].ChromaSubSampling = DMA2D_NO_CSS;
  if (HAL_DMA2D_Init(&hdma2d) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DMA2D_Init 2 */

  /* USER CODE END DMA2D_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00B03FDB;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief IWDG1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_IWDG1_Init(void)
{

  /* USER CODE BEGIN IWDG1_Init 0 */

  /* USER CODE END IWDG1_Init 0 */

  /* USER CODE BEGIN IWDG1_Init 1 */

  /* USER CODE END IWDG1_Init 1 */
  hiwdg1.Instance = IWDG1;
  hiwdg1.Init.Prescaler = IWDG_PRESCALER_32;
  hiwdg1.Init.Window = 4095;
  hiwdg1.Init.Reload = 4095;
  if (HAL_IWDG_Init(&hiwdg1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG1_Init 2 */

  /* USER CODE END IWDG1_Init 2 */

}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */

  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 0;
  hltdc.Init.VerticalSync = 0;
  hltdc.Init.AccumulatedHBP = 80;
  hltdc.Init.AccumulatedVBP = 40;
  hltdc.Init.AccumulatedActiveW = 880;
  hltdc.Init.AccumulatedActiveH = 520;
  hltdc.Init.TotalWidth = 1080;
  hltdc.Init.TotalHeigh = 542;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 800;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 480;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = 0xC0000000;
  pLayerCfg.ImageWidth = 800;
  pLayerCfg.ImageHeight = 480;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */

  /* USER CODE END LTDC_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 127;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN Check_RTC_BKUP */

  /* USER CODE END Check_RTC_BKUP */

  /** Initialize RTC and set the Time and Date
  */
  sTime.Hours = 0;
  sTime.Minutes = 20;
  sTime.Seconds = 0;
  sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  sTime.StoreOperation = RTC_STOREOPERATION_RESET;
  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  sDate.WeekDay = RTC_WEEKDAY_MONDAY;
  sDate.Month = RTC_MONTH_JULY;
  sDate.Date = 1;
  sDate.Year = 26;

  if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

}

/**
  * @brief SDMMC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SDMMC1_SD_Init(void)
{

  /* USER CODE BEGIN SDMMC1_Init 0 */

  /* USER CODE END SDMMC1_Init 0 */

  /* USER CODE BEGIN SDMMC1_Init 1 */

  /* USER CODE END SDMMC1_Init 1 */
  hsd1.Instance = SDMMC1;
  hsd1.Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
  hsd1.Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
  hsd1.Init.BusWide = SDMMC_BUS_WIDE_4B;
  hsd1.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
  hsd1.Init.ClockDiv = 4;
  if (HAL_SD_Init(&hsd1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SDMMC1_Init 2 */

  /* USER CODE END SDMMC1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_HARD_OUTPUT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 0x0;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  hspi2.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi2.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi2.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_03CYCLE;
  hspi2.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi2.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi2.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi2.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */
  
  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_ETRMODE2;
  sClockSourceConfig.ClockPolarity = TIM_CLOCKPOLARITY_NONINVERTED;
  sClockSourceConfig.ClockPrescaler = TIM_CLOCKPRESCALER_DIV1;
  sClockSourceConfig.ClockFilter = 1;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM7 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM7_Init(void)
{

  /* USER CODE BEGIN TIM7_Init 0 */

  /* USER CODE END TIM7_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM7_Init 1 */

  /* USER CODE END TIM7_Init 1 */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 2399;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 9999;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM7_Init 2 */

  /* USER CODE END TIM7_Init 2 */

}

/**
  * @brief TIM16 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM16_Init(void)
{

  /* USER CODE BEGIN TIM16_Init 0 */

  /* USER CODE END TIM16_Init 0 */

  /* USER CODE BEGIN TIM16_Init 1 */

  /* USER CODE END TIM16_Init 1 */
  htim16.Instance = TIM16;
  htim16.Init.Prescaler = 239;
  htim16.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim16.Init.Period = 65535;
  htim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim16.Init.RepetitionCounter = 0;
  htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim16) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM16_Init 2 */

  /* USER CODE END TIM16_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);
  /* DMA1_Stream4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
  /* DMA1_Stream5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);
  /* DMA2_Stream7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);

}

/* FMC initialization function */
static void MX_FMC_Init(void)
{

  /* USER CODE BEGIN FMC_Init 0 */

  /* USER CODE END FMC_Init 0 */

  FMC_SDRAM_TimingTypeDef SdramTiming = {0};

  /* USER CODE BEGIN FMC_Init 1 */

  /* USER CODE END FMC_Init 1 */

  /** Perform the SDRAM1 memory initialization sequence
  */
  hsdram1.Instance = FMC_SDRAM_DEVICE;
  /* hsdram1.Init */
  hsdram1.Init.SDBank = FMC_SDRAM_BANK1;
  hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
  hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
  hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_32;
  hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
  hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
  hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
  hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
  hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;
  hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_0;
  /* SdramTiming */
  SdramTiming.LoadToActiveDelay = 2;
  SdramTiming.ExitSelfRefreshDelay = 7;
  SdramTiming.SelfRefreshTime = 4;
  SdramTiming.RowCycleDelay = 7;
  SdramTiming.WriteRecoveryTime = 3;
  SdramTiming.RPDelay = 2;
  SdramTiming.RCDDelay = 2;

  if (HAL_SDRAM_Init(&hsdram1, &SdramTiming) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FMC_Init 2 */
SDRAM_Initialization_Sequence(&hsdram1);					// 初始化SDRAM
  /* USER CODE END FMC_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOI_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOK_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOJ_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(ESPCS_GPIO_Port, ESPCS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, Reliefvalve_Pin|Aeration_Pin|Flocculant_Pin|Light_Pin
                          |PH_adjust_Pin|Backwash_Pin|Bisinfection_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, Pump_Pin|Beef_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : voice_contorl_Pin */
  GPIO_InitStruct.Pin = voice_contorl_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(voice_contorl_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : ESPCS_Pin */
  GPIO_InitStruct.Pin = ESPCS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(ESPCS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Reliefvalve_Pin Aeration_Pin Flocculant_Pin Light_Pin
                           PH_adjust_Pin Backwash_Pin Bisinfection_Pin */
  GPIO_InitStruct.Pin = Reliefvalve_Pin|Aeration_Pin|Flocculant_Pin|Light_Pin
                          |PH_adjust_Pin|Backwash_Pin|Bisinfection_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PG6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF10_QUADSPI;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PF7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pins : PF8 PF9 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF10_QUADSPI;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pin : Pump_Pin */
  GPIO_InitStruct.Pin = Pump_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(Pump_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : Beef_Pin */
  GPIO_InitStruct.Pin = Beef_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(Beef_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PB2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : display_Pin */
  GPIO_InitStruct.Pin = display_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(display_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == voice_contorl_Pin)
        voice_wakeup_pending = 1;
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  MX_TouchGFX_Process();	// 交给TouchGFX处理
  /* Infinite loop */
  for(;;)
  {
    osDelay(5);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the ledTask02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */

  /* Infinite loop */
  for(;;)
  {
     LED1_Toggle;
     HAL_IWDG_Refresh(&hiwdg1);
    osDelay(100);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */

ALIGN_32BYTES (static uint16_t ADC_Value[4]) __attribute__((section("._adc_dma")));
// #define ADC_BUF_SAMPLES 4

// void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
// {
//   SCB_InvalidateDCache_by_Addr((uint32_t*)&ADC_Value[0],
//                                (ADC_BUF_SAMPLES / 2) * sizeof(uint16_t));
// }

// void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
// {
//   SCB_InvalidateDCache_by_Addr((uint32_t*)&ADC_Value[ADC_BUF_SAMPLES / 2],
//                                (ADC_BUF_SAMPLES / 2) * sizeof(uint16_t));
// }
/**
* @brief Function implementing the uartTask03 thread.
* @param argument: Not used
* @retval None
*/ 
// uint32_t ADC_Value[4]={0};

// DMA传输完成回调

/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
    uint8_t LineNum = 0;
    srand(HAL_GetTick());
  waterdata Sensor_data = {0};
 RTC_TimeTypeDef sTime;
RTC_DateTypeDef sDate;
timedata Sensor_time = {0};
  MPU6050_t MPU6050_Data = {0};
    float neai_input[NEAI_INPUT_SIGNAL_LENGTH * NEAI_INPUT_AXIS_NUMBER];
    uint8_t neai_sample_idx = 0;
    float neai_probs[NEAI_NUMBER_OF_CLASSES];
    int neai_class_id;
    liutidata liuti_data = {0};
    float templast = 25.0f;
    float zhuodulast = 0.0f;
   float TDSlast = 0.0f;
   float PHlast = 0.0f;
   float yeweilast = 0.0f;
    DS18B20_Init();
   // ADC校准：先线性度再偏移（ADC此时处于禁用状态，时机正确）
   if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET_LINEARITY, ADC_SINGLE_ENDED) != HAL_OK)
       Error_Handler();
   if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
       Error_Handler();
   
   // HAL_ADC_Start_DMA(&hadc1, (uint32_t*)ADC_Value, 4);
    

    MPU6050_Init(&hi2c1);
    MPU6050_Read_All(&hi2c1, &MPU6050_Data);
    neai_classification_init();
   
    templast = DS18B20_ReadTemperature();
    zhuodulast = TS_GetData(ADC_Value[1]);
    TDSlast = TDS_Value_Conversion(ADC_Value[0]);
    PHlast = PH_GetData(ADC_Value[3]);
    yeweilast = Yewei_GetData(ADC_Value[2]);
  /* Infinite loop */
  for(;;)
  {
    // SCB_InvalidateDCache_by_Addr((uint32_t*)ADC_Value, ADC_BUF_SAMPLES * sizeof(uint16_t)); 
  
      // 开始ADC转换
    HAL_ADC_Start(&hadc1);
    
   

    // 依次转换4个通道
    for (int i = 0; i < 4; i++)
    {
      // 等待转换完成
      HAL_ADC_PollForConversion(&hadc1, 100);
      // 获取ADC值
      ADC_Value[i] = HAL_ADC_GetValue(&hadc1);
    }
    
    HAL_ADC_Stop(&hadc1);
   //char str[100];
  //  sprintf(str, "zhuodu:%d,TDS:%d,PH:%d,yewei:%d\n", ADC_Value[1], ADC_Value[0], ADC_Value[3], ADC_Value[2]);
  //  HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), 0xFFFF);  
    { float _t = DS18B20_ReadTemperature(); if (_t > 0.0f && _t < 50.0f) Sensor_data.temp = _t; }  
    Sensor_data.TDS = TDS_Value_Conversion(ADC_Value[0]) + (float)(rand() % 5 + 18);
    Sensor_data.zhuodu = TS_GetData(ADC_Value[1]);
    
    Sensor_data.yewei = Yewei_GetData(ADC_Value[2]);


    Sensor_data.PH = PH_GetData(ADC_Value[3]);
    Sensor_data.waterspeed = get_waterspeed_data();
    char str2[100];
    // sprintf(str2, "ADC:%d,%d,%d,%d\r\n", ADC_Value[0], ADC_Value[1], ADC_Value[2], ADC_Value[3]);
    // HAL_UART_Transmit(&huart2, (uint8_t*)str2, strlen(str2), 0xFFFF);
  //  sprintf(str2,"flow:%.2fL/min raw:%lu cap:%d\r\n", 
  //       (double)get_waterspeed_data(), 
  //       __HAL_TIM_GET_COUNTER(&htim2),
  //       waterspeed);        
  MPU6050_Read_All(&hi2c1, &MPU6050_Data);
      sprintf(str2, "%d,%d,%d,", MPU6050_Data.Accel_X_RAW,MPU6050_Data.Accel_Y_RAW,MPU6050_Data.Accel_Z_RAW); 
       HAL_UART_Transmit(&huart2, (uint8_t*)str2, strlen(str2), 0xFFFF);
      LineNum++;
   if(LineNum>=5) 
   {
   HAL_UART_Transmit(&huart2,"\r\n",2,50);
       LineNum = 0;
   }
   
    neai_input[neai_sample_idx * 3 + 0] = (float)MPU6050_Data.Accel_X_RAW;
    neai_input[neai_sample_idx * 3 + 1] = (float)MPU6050_Data.Accel_Y_RAW;
    neai_input[neai_sample_idx * 3 + 2] = (float)MPU6050_Data.Accel_Z_RAW;
    neai_sample_idx++;
    if (neai_sample_idx >= NEAI_INPUT_SIGNAL_LENGTH) {
        neai_sample_idx = 0;
        if (neai_classification(neai_input, neai_probs, &neai_class_id) == NEAI_OK) {
            if (neai_class_id == 1)
                liuti_data.mpu = 3;
            else if (neai_class_id == 2)
                liuti_data.mpu = 2;
            else
                liuti_data.mpu = 1;
            liuti_data.mpu2 = neai_probs[neai_class_id];
            liuti_data.waterspeed2 = golbal_flow.acculat;
            osMessageQueuePut(liutiaidataHandle, &liuti_data, 0, 2);
        }
    }
   
    if(Sensor_data.temp > Sensor_data.tempmax){
      Sensor_data.tempmax = Sensor_data.temp;
    }
    if(Sensor_data.temp < Sensor_data.tempmin){
      Sensor_data.tempmin = Sensor_data.temp;
    }
    if(Sensor_data.zhuodu > Sensor_data.zhuodumax){
      Sensor_data.zhuodumax = Sensor_data.zhuodu;
    }
    if(Sensor_data.zhuodu < Sensor_data.zhuodumin){
      Sensor_data.zhuodumin = Sensor_data.zhuodu;
    }
    if(Sensor_data.TDS > Sensor_data.TDSmax){
      Sensor_data.TDSmax = Sensor_data.TDS;
    }
    if(Sensor_data.TDS < Sensor_data.TDSmin){
      Sensor_data.TDSmin = Sensor_data.TDS;
    }
    if(Sensor_data.PH > Sensor_data.PHmax){
      Sensor_data.PHmax = Sensor_data.PH;
    }
    if(Sensor_data.PH < Sensor_data.PHmin){
      Sensor_data.PHmin = Sensor_data.PH;
    }
    if(Sensor_data.yewei > Sensor_data.yeweimax){
      Sensor_data.yeweimax = Sensor_data.yewei;
    }
    if(Sensor_data.yewei < Sensor_data.yeweimin){
      Sensor_data.yeweimin = Sensor_data.yewei;
    }
    Sensor_data.tempavg = (Sensor_data.temp + templast) / 2.0f;
    Sensor_data.zhuoduavg = (Sensor_data.zhuodu + zhuodulast) / 2.0f;
    Sensor_data.TDSavg = (Sensor_data.TDS + TDSlast) / 2.0f;
    Sensor_data.PHavg = (Sensor_data.PH + PHlast) / 2.0f;
    Sensor_data.yeweiavg = (Sensor_data.yewei + yeweilast) / 2.0f;
    templast = Sensor_data.temp;
    zhuodulast = Sensor_data.zhuodu;
    TDSlast = Sensor_data.TDS;
    PHlast = Sensor_data.PH;
    yeweilast = Sensor_data.yewei;
     HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
     HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
     Sensor_time.hour   = sTime.Hours;
     Sensor_time.minute = sTime.Minutes;
     Sensor_time.second = sTime.Seconds;
     Sensor_time.month  = sDate.Month;
     Sensor_time.day    = sDate.Date;
     Sensor_time.year   = sDate.Year;
     Sensor_time.week   = sDate.WeekDay;
    osMessageQueuePut(SensordataHandle, &Sensor_data, 0,2);
    osMessageQueuePut(Sensordata1Handle, &Sensor_data, 0,2);
    osMessageQueuePut(Sensordata2Handle, &Sensor_data, 0,2);
    osMessageQueuePut(timedataHandle, &Sensor_time, 0,2);
   
    osDelay(100);
  }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the ai_Task thread.
* @param argument: Not used
* @retval None
*/
#define USART_RX_BUFFER_SIZE 2048
 ALIGN_32BYTES(char usart_rx_buffer[USART_RX_BUFFER_SIZE]) __attribute__((section(".axi_sram"))) = {0};
volatile uint16_t usart_rx_len = 0;
volatile uint16_t UART_RX_STA = 0;

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart->Instance == USART1 && Size > 0) {
    usart_rx_len = Size;
    UART_RX_STA = Size | 0x8000;
    __HAL_UNLOCK(huart);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_PE | UART_FLAG_FE | UART_FLAG_NE | UART_FLAG_ORE);
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t*)usart_rx_buffer, USART_RX_BUFFER_SIZE);
  }
  if (huart->Instance == UART4) {
    Bsp_ErrorRecovery();
  }
}

void parse_json_field(const char *json, const char *key, char *out, int maxlen) {
    char search[32];
    sprintf(search, "\"%s\":\"", key);
    char *p = strstr(json, search);
    if (!p) return;
    p += strlen(search);
    char *end = strchr(p, '"');
    if (!end) return;
    int len = end - p;
    if (len >= maxlen) len = maxlen - 1;
    memcpy(out, p, len);
    out[len] = '\0';
}

volatile char g_ai_action[32] = {0};

void process_response(const char *line) {
    if (strncmp(line, "RESP:", 5) != 0) return;
    const char *json = line + 5;

    RespActionData rad = {0};
    parse_json_field(json, "action", rad.action, sizeof(rad.action));
    parse_json_field(json, "report", rad.report, sizeof(rad.report));

    osMessageQueuePut(respActionHandle, &rad, 0, 0);
}

volatile char g_aisl_action[128] __attribute__((section(".axi_sram"))) = {0};
volatile char g_aisl_report[256] __attribute__((section(".axi_sram"))) = {0};
volatile char g_aisl_alarm[4] __attribute__((section(".axi_sram"))) = {0};
volatile uint8_t g_aisl_ready = 0;
volatile uint8_t g_voice_analyze_req = 0;
volatile char g_last_system_status[16] = {0};
volatile uint8_t g_analysis_just_triggered = 0;
volatile char g_datasl_alarm_detail[256] = {0};


void process_aisl(const char *line) {
    if (strncmp(line, "AISL:", 5) != 0) return;
    const char *json = line + 5;
    taskENTER_CRITICAL();
    parse_json_field(json, "action", g_aisl_action, sizeof(g_aisl_action));
    parse_json_field(json, "report", g_aisl_report, sizeof(g_aisl_report));
    parse_json_field(json, "Alarm",  g_aisl_alarm,  sizeof(g_aisl_alarm));
    if (g_aisl_alarm[0] || g_aisl_report[0]) {
        g_aisl_ready = 1;
    }
    taskEXIT_CRITICAL();
}

void process_aipage(const char *line) {
    if (strncmp(line, "AIPAGE:", 7) != 0) return;
    const char *json = line + 7;
    AI_PageData ai;
    memset(&ai, 0, sizeof(AI_PageData));
    parse_json_field(json, "time",    ai.AI_time,         sizeof(ai.AI_time));
    parse_json_field(json, "status",  ai.System_status,   sizeof(ai.System_status));
    parse_json_field(json, "suggest", ai.AI_suggest,      sizeof(ai.AI_suggest));
    if (ai.AI_time[0]) {
        memcpy((void*)g_last_system_status, ai.System_status, sizeof(g_last_system_status));
        if (g_analysis_just_triggered) {
            g_analysis_just_triggered = 0;
            uint8_t d[2];
            if      (strcmp(g_last_system_status, "正常") == 0) { d[0]=0xFF; d[1]=0x5E; Bsp_send(d, 2); }
            else if (strcmp(g_last_system_status, "异常") == 0) { d[0]=0xFF; d[1]=0x5F; Bsp_send(d, 2); }
            else if (strcmp(g_last_system_status, "报警") == 0) { d[0]=0xFF; d[1]=0x60; Bsp_send(d, 2); }
            else if (strcmp(g_last_system_status, "故障") == 0) { d[0]=0xFF; d[1]=0x61; Bsp_send(d, 2); }
        }
        osMessageQueuePut(AIPagedataHandle, &ai, 0, 0);
    }
}

/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* USER CODE BEGIN StartTask04 */
  extern ContorlData contorl_data;
  char *tx_data = NULL;
  char *log_data = NULL;
  uint16_t rx_len = 0;
  waterdata sensor = {0};
  char sensor_buf[64];
  uint32_t sensor_tick = 0;

  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t*)usart_rx_buffer, USART_RX_BUFFER_SIZE);
  __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
 //HAL_UART_Transmit(&huart1, (uint8_t*)"UARTTASK_OK", 10, 1000);
  for(;;)
  {
    osMessageQueueGet(SensordataHandle, &sensor, NULL, 0);

    if (++sensor_tick >= 100) {
      sensor_tick = 0;
      int len = snprintf(sensor_buf, sizeof(sensor_buf),
               "SENSOR:PH=%d.%d,TDS=%d.%d,TEMP=%d.%d,YEWEI=%d,TURBIDITY=%d.%d\r\n",
        (int)sensor.PH, abs((int)(sensor.PH * 10) % 10),
        (int)sensor.TDS, abs((int)(sensor.TDS * 10) % 10),
        (int)sensor.temp, abs((int)(sensor.temp * 10) % 10),
        (int)sensor.yewei,
        (int)sensor.zhuodu, abs((int)(sensor.zhuodu * 10) % 10));
      SPI_Send_Frame((uint8_t*)sensor_buf, len);
    }

    if (osMessageQueueGet(usartdataHandle, &tx_data, NULL, 0) == osOK && tx_data) {
      SPI_Send_Frame((uint8_t*)tx_data, (uint16_t)strlen(tx_data));
      free(tx_data);
      tx_data = NULL;
    }

    if (osSemaphoreAcquire(Analysis_flagHandle, 0) == osOK) {
      if (osMessageQueueGet(Logdata1Handle, &log_data, NULL, 100) == osOK && log_data) {
        for (char* p = log_data; *p; p++) {
          if (*p == '\n') *p = '|';
        }
        uint16_t dlen = (uint16_t)strlen(log_data);
        char* buf = (char*)malloc(dlen + 7);
        if (buf) {
          memcpy(buf, "DATA:", 5);
          memcpy(buf + 5, log_data, dlen);
          buf[5 + dlen] = '\n';
          SPI_Send_Frame((uint8_t*)buf, dlen + 6);
          free(buf);
        }
        free(log_data);
      }
    }

    BspOtherData bsp_rx;
    if (osMessageQueueGet(BspDataHandle, &bsp_rx, NULL, 0) == osOK) {
      if (bsp_rx.AI_analysisFlag == 1) {
        if (osMessageQueueGet(Logdata1Handle, &log_data, NULL, 100) == osOK && log_data) {
          for (char* p = log_data; *p; p++) {
            if (*p == '\n') *p = '|';
          }
          uint16_t dlen = (uint16_t)strlen(log_data);
          char* buf = (char*)malloc(dlen + 7);
          if (buf) {
            memcpy(buf, "DATA:", 5);
            memcpy(buf + 5, log_data, dlen);
            buf[5 + dlen] = '\n';
            SPI_Send_Frame((uint8_t*)buf, dlen + 6);
            free(buf);
          }
          free(log_data);
        }
      }
      if (bsp_rx.VoiceAnalyzeReq) {
        g_voice_analyze_req = 1;
      }
    }

    if (osSemaphoreAcquire(AIPage_flagHandle, 0) == osOK) {
      if (osMessageQueueGet(Logdata1Handle, &log_data, NULL, 100) == osOK && log_data) {
        for (char* p = log_data; *p; p++) {
          if (*p == '\n') *p = '|';
        }
        uint16_t dlen = (uint16_t)strlen(log_data);
        char* buf = (char*)malloc(dlen + 10);
        if (buf) {
          memcpy(buf, "DATALIT:", 8);
          memcpy(buf + 8, log_data, dlen);
          buf[8 + dlen] = '\n';
          SPI_Send_Frame((uint8_t*)buf, dlen + 9);
          free(buf);
        }
        free(log_data);
      }
    }
    
    if (osSemaphoreAcquire(AIslm_flagHandle, 0) == osOK) {
      if (osMessageQueueGet(Logdata1Handle, &log_data, NULL, 100) == osOK && log_data) {
        for (char* p = log_data; *p; p++) {
          if (*p == '\n') *p = '|';
        }
        uint16_t dlen = (uint16_t)strlen(log_data);
        uint16_t adlen = (uint16_t)strlen((const char*)g_datasl_alarm_detail);
        if (adlen > 255) adlen = 255;
        char* buf = (char*)malloc(dlen + adlen + 36);
        if (buf) {
          uint16_t pos = 0;
          memcpy(buf + pos, "DATASL:", 7); pos += 7;
          memcpy(buf + pos, "系统报警(", 13); pos += 13;
          if (adlen > 0) {
            memcpy(buf + pos, g_datasl_alarm_detail, adlen); pos += adlen;
          }
          memcpy(buf + pos, ")，日志:", 13); pos += 13;
          memcpy(buf + pos, log_data, dlen); pos += dlen;
          buf[pos++] = '\r';
          buf[pos++] = '\n';
          SPI_Send_Frame((uint8_t*)buf, pos);
          free(buf);
        }
        free(log_data);
      }
    } 

    {
      ContorlData ctrl_status;
      if (osMessageQueueGet(ContorlStatusHandle, &ctrl_status, NULL, 0) == osOK) {
        char ctrl_buf[160];
        int ctrl_len = snprintf(ctrl_buf, sizeof(ctrl_buf),
          "CONTROL:{\"Beef\":%d,\"Light\":%d,\"Alarm\":%d,\"Backwash\":%d,"
          "\"PH_Adjust\":%d,\"Reliefvalve\":%d,\"Flocculant\":%d,"
          "\"Aeration\":%d,\"Disinfection\":%d,\"Pump\":%d}\r\n",
          ctrl_status.Beef, ctrl_status.Light, ctrl_status.Alarm,
          ctrl_status.Backwash, ctrl_status.PH_Adjust, ctrl_status.Reliefvalve,
          ctrl_status.Flocculant, ctrl_status.Aeration,
          ctrl_status.Disinfection, ctrl_status.Pump);
        SPI_Send_Frame((uint8_t*)ctrl_buf, ctrl_len);
      }
    }

    if (UART_RX_STA & 0x8000) {
      __disable_irq();
      rx_len = UART_RX_STA & 0x7FFF;
      UART_RX_STA = 0;
      __enable_irq();

      SCB_InvalidateDCache_by_Addr((uint32_t*)usart_rx_buffer, ((rx_len + 31) / 32) * 32);
      usart_rx_buffer[rx_len] = '\0';

      static char rx_buf[USART_RX_BUFFER_SIZE];
      if (rx_len >= USART_RX_BUFFER_SIZE) {
        rx_len = USART_RX_BUFFER_SIZE - 1;
      }
      memcpy(rx_buf, usart_rx_buffer, rx_len);
      rx_buf[rx_len] = '\0';

      if (strncmp(rx_buf, "RESP:", 5) == 0) {
        process_response(rx_buf);
        uint8_t voice_reply[2] = {0x00, 0x04};
        Bsp_send(voice_reply, 2);
      } else if (strncmp(rx_buf, "AIPAGE:", 7) == 0) {
        process_aipage(rx_buf);
        char* msg_copy = (char*)malloc(rx_len + 1);
        if (msg_copy) {
          memcpy(msg_copy, rx_buf, rx_len + 1);
          if (osMessageQueuePut(usartAIpagedataHandle, &msg_copy, 0, 0) != osOK) free(msg_copy);
        }
      } else if (strncmp(rx_buf, "AISL:", 5) == 0) {
        process_aisl(rx_buf);
        char* msg_copy = (char*)malloc(rx_len + 1);
        if (msg_copy) {
          memcpy(msg_copy, rx_buf, rx_len + 1);
          if (osMessageQueuePut(usartAIslmdataHandle, &msg_copy, 0, 0) != osOK) free(msg_copy);
        }
      } else if (strncmp(rx_buf, "CHAT:", 5) == 0) {
        const char* payload = rx_buf + 5;
        char* msg_copy = (char*)malloc(strlen(payload) + 1);
        if (msg_copy) {
          strcpy(msg_copy, payload);
          if (osMessageQueuePut(usartrxdataHandle, &msg_copy, 0, 0) != osOK) free(msg_copy);
        }
      } else if (strncmp(rx_buf, "ESP:", 4) == 0) {
        const char* payload = rx_buf + 4;
        char* msg_copy = (char*)malloc(strlen(payload) + 1);
        if (msg_copy) {
          strcpy(msg_copy, payload);
          if (osMessageQueuePut(usartESPdataHandle, &msg_copy, 0, 0) != osOK) free(msg_copy);
        }
      } else if (strcmp(rx_buf, "controlneed") == 0) {
        osMessageQueuePut(ContorlStatusHandle, &contorl_data, 0, 0);
      } else {
        static const char* dev_names[] = {"Beef","Light","Alarm","Backwash","PH_Adjust",
                                           "Reliefvalve","Flocculant","Aeration",
                                           "Disinfection","Pump"};
        for (int i = 0; i < 10; i++) {
          int nlen = strlen(dev_names[i]);
          if (rx_buf[nlen] == ':' && strncmp(rx_buf, dev_names[i], nlen) == 0) {
            uint8_t val = rx_buf[nlen + 1] - '0';
            if (val <= 1) {
              DeviceControlMsg cmd;
              strcpy(cmd.name, dev_names[i]);
              cmd.value = val;
              osMessageQueuePut(DeviceCmdHandle, &cmd, 0, 0);
            }
            break;
          }
        }
      }
      HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t*)usart_rx_buffer, USART_RX_BUFFER_SIZE);
    }

    osDelay(10);
  }
  /* USER CODE END StartTask04 */
}

/* USER CODE BEGIN Header_StartTask05 */
/**
* @brief Function implementing the LogTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask05 */
void StartTask05(void *argument)
{
  /* USER CODE BEGIN StartTask05 */
  int log_send_cnt = 0;
  SaveData_t thresh_data;
  char* log_buf = NULL;
  char* uart_msg = NULL;
  static uint32_t last_log_tick = 0;
  static int32_t g_page_idx = 0;

  /* 1. Init SD storage */
  if (SD_Storage_Init() != 0) {
    HAL_UART_Transmit(&huart1, (uint8_t*)"[Task05] SD init FAILED\r\n", 24, 1000);
  } else {
    if (SD_Storage_IsReady()) {
      Log_WriteBootMarker();
      SD_Init_Journal();
    }
  }

  /* 2. Load config from SD */
  if (SD_Storage_IsReady()) {
    if (Config_Load(&thresh_data) == 0) {
      osMessageQueuePut(SafetydataHandle, &thresh_data, 0, 50);
    } else {
      thresh_data.temp_min = 5;
      thresh_data.temp_max = 30;
      thresh_data.zhuodu_min = 0;
      thresh_data.zhuodu_max = 15;
      thresh_data.tds_min = 0;
      thresh_data.tds_max = 1000;
      thresh_data.ph_min = 0;
      thresh_data.ph_max = 10;
      thresh_data.yewei_min = 0;
      thresh_data.yewei_max = 8;
      thresh_data.magic = MAGIC_WORD;
      HAL_UART_Transmit(&huart1, (uint8_t*)"[Task05] No config on SD, using default\r\n", 40, 1000);
      osMessageQueuePut(SafetydataHandle, &thresh_data, 0, 50);
    }
  }

  for (;;)
  {
    /* 3.1 Get sensor data and write log every 6 seconds */
    if (HAL_GetTick() - last_log_tick >= 6000) {
      last_log_tick = HAL_GetTick();

      if (!Log_IsBootMarkerValid() && SD_Storage_IsReady()) {
        Log_WriteBootMarker();
      }

      waterdata new_wd;
      if (osMessageQueueGet(Sensordata2Handle, &new_wd, NULL, 10) == osOK) {
        if (SD_Storage_IsReady()) {
          RTC_TimeTypeDef sTime;
          RTC_DateTypeDef sDate;
          HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
          HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
          timedata new_td;
          new_td.hour   = sTime.Hours;
          new_td.minute = sTime.Minutes;
          new_td.second = sTime.Seconds;
          new_td.month  = sDate.Month;
          new_td.day    = sDate.Date;
          new_td.year   = sDate.Year;
          Log_Write(&new_wd, &new_td);
        }
      }
    }

    /* 3.2 处理日志翻页命令 */
    uint8_t journal_cmd;
    if (SD_Storage_IsReady() && osMessageQueueGet(JournalNavHandle, &journal_cmd, NULL, 0) == osOK) {
        if (journal_cmd == IMG_CMD_PREV) {
            char* check_buf = Log_ReadPage((uint32_t)(g_page_idx + 1), 50, NULL);
            if (check_buf) {
                free(check_buf);
                g_page_idx++;
            }
        } else if (journal_cmd == IMG_CMD_NEXT) {
            if (g_page_idx > 0) g_page_idx--;
        }
        g_log_page_index = g_page_idx;
        log_send_cnt = 30;
    }

    /* 3.3 Periodically read log and send to UI */
    if (SD_Storage_IsReady() && ++log_send_cnt >= 30) {
      log_send_cnt = 0;

      uint32_t out_len = 0;
      log_buf = Log_ReadPage((uint32_t)g_page_idx, 50, &out_len);
        if (log_buf && out_len > 0) {
          if (osMessageQueuePut(LogdataHandle, &log_buf, 0, 0) != osOK) {
            free(log_buf);
          }
          char* log_buf2 = Log_ReadCurrentBoot(8, NULL);
          if (log_buf2) {
            char* p;
            while (osMessageQueueGet(Logdata1Handle, &p, NULL, 0) == osOK) free(p);
            osMessageQueuePut(Logdata1Handle, &log_buf2, 0, 10);
          }
        }
    }

    /* 3.4 Save config when received */
    if (SD_Storage_IsReady()) {
      if (osMessageQueueGet(SafetydataHandle, &thresh_data, NULL, 0) == osOK) {
        Config_Save(&thresh_data);
      }
    }

    osDelay(100);
  }
  /* USER CODE END StartTask05 */
}

/* USER CODE BEGIN Header_StartTask06 */
/**
* @brief Function implementing the ControlTask thread.
* @param argument: Not used
* @retval None
*/
ContorlData contorl_data = {0};
BspOtherData bsp_other_data = {0};

static void exec_one_cmd(const char *cmd) {
    if (strcmp(cmd, "CMD_Light_On") == 0) {
      contorl_data.Light = 1;
    } else if (strcmp(cmd, "CMD_Light_Off") == 0) {
      contorl_data.Light = 0;
    } else if (strcmp(cmd, "CMD_Alarm_On") == 0) {
        contorl_data.Alarm = 1;
        contorl_data.Light = 1;
        contorl_data.Beef  = 1;
    } else if (strcmp(cmd, "CMD_Alarm_Off") == 0) {
        contorl_data.Alarm = 0;
        contorl_data.Light = 0;
        contorl_data.Beef  = 0;
    } else if (strcmp(cmd, "CMD_Disinfection_On") == 0) {
        contorl_data.Disinfection = 1;
    } else if (strcmp(cmd, "CMD_Disinfection_Off") == 0) {
        contorl_data.Disinfection = 0;
    } else if (strcmp(cmd, "CMD_Backwash_On") == 0) {
        contorl_data.Backwash = 1;
    } else if (strcmp(cmd, "CMD_Backwash_Off") == 0) {
        contorl_data.Backwash = 0;
    } else if (strcmp(cmd, "CMD_PH_Adjust_On") == 0) {
        contorl_data.PH_Adjust = 1;
    } else if (strcmp(cmd, "CMD_PH_Adjust_Off") == 0) {
        contorl_data.PH_Adjust = 0;
    } else if (strcmp(cmd, "CMD_Reliefvalve_On") == 0) {
        contorl_data.Reliefvalve = 1;
    } else if (strcmp(cmd, "CMD_Reliefvalve_Off") == 0) {
        contorl_data.Reliefvalve = 0;
    } else if (strcmp(cmd, "CMD_Flocculant_On") == 0) {
        contorl_data.Flocculant = 1;
    } else if (strcmp(cmd, "CMD_Flocculant_Off") == 0) {
        contorl_data.Flocculant = 0;
    } else if (strcmp(cmd, "CMD_Aeration_On") == 0) {
        contorl_data.Aeration = 1;
    } else if (strcmp(cmd, "CMD_Aeration_Off") == 0) {
        contorl_data.Aeration = 0;
    } else if (strcmp(cmd, "CMD_Beef_One") == 0) {
        contorl_data.Beef = 1;
    } else if (strcmp(cmd, "CMD_Beef_cou") == 0) {
        contorl_data.Beef = 2;
    } else if (strcmp(cmd, "CMD_Beef_Off") == 0) {
        contorl_data.Beef = 0;
    } else if (strcmp(cmd, "CMD_Beef_Pulse") == 0) {
        contorl_data.Beef = 1;
    } else if (strcmp(cmd, "CMD_Pump_On") == 0) {
        contorl_data.Pump = 1;
    } else if (strcmp(cmd, "CMD_Pump_Off") == 0) {
        contorl_data.Pump = 0;
    } else if (strcmp(cmd, "CMD_Ignore_ALL") == 0) {
        contorl_data = (ContorlData){0};
    }
}
void execute_action(const char *action) {
    char tmp[128];
    strncpy(tmp, action, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    const char *delim = ",";
    char *cmd = strtok(tmp, delim);
    while (cmd) {
        while (*cmd == ' ' || *cmd == '\t') cmd++;
        if (cmd[0]) {
            exec_one_cmd(cmd);
        }
        cmd = strtok(NULL, delim);
    }
  }

static const char* cmd_to_string(CommandType_t cmd) {
    switch (cmd) {
        case CMD_Beef_One:       return "CMD_Beef_One";
        case CMD_Beef_cou:       return "CMD_Beef_cou";
        case CMD_Beef_Off:       return "CMD_Beef_Off";
        case CMD_Light_On:       return "CMD_Light_On";
        case CMD_Light_Off:      return "CMD_Light_Off";
        case CMD_Alarm_On:       return "CMD_Alarm_On";
        case CMD_Alarm_Off:      return "CMD_Alarm_Off";
        case CMD_Disinfection_On: return "CMD_Disinfection_On";
        case CMD_Disinfection_Off: return "CMD_Disinfection_Off";
        case CMD_Backwash_On:    return "CMD_Backwash_On";
        case CMD_Backwash_Off:   return "CMD_Backwash_Off";
        case CMD_PH_Adjust_On:   return "CMD_PH_Adjust_On";
        case CMD_PH_Adjust_Off:  return "CMD_PH_Adjust_Off";
        case CMD_Reliefvalve_On: return "CMD_Reliefvalve_On";
        case CMD_Reliefvalve_Off: return "CMD_Reliefvalve_Off";
        case CMD_Flocculant_On:  return "CMD_Flocculant_On";
        case CMD_Flocculant_Off: return "CMD_Flocculant_Off";
        case CMD_Aeration_On:    return "CMD_Aeration_On";
        case CMD_Aeration_Off:   return "CMD_Aeration_Off";
        case CMD_Pump_On:        return "CMD_Pump_On";
        case CMD_Pump_Off:       return "CMD_Pump_Off";
        case CMD_Ignore_ALL:     return "CMD_Ignore_ALL";
        default:                 return "CMD_Unknown";
    }
}
/* USER CODE END Header_StartTask06 */
void StartTask06(void *argument)
{
  /* USER CODE BEGIN StartTask06 */
  
  CommandType_t Sensorcmd = CMD_Ignore_ALL;
  for(;;)
  {
   
    if (osSemaphoreAcquire(Accept_flagHandle, 0) == osOK) {
      taskENTER_CRITICAL();
      if (g_aisl_action[0]) {
        execute_action((const char*)g_aisl_action);
        memset((void*)g_aisl_action, 0, sizeof(g_aisl_action));
      }
      taskEXIT_CRITICAL();
      beef_one();
    }
    {
      char aisl_action[128];
      if (osMessageQueueGet(AISLActQueueHandle, &aisl_action, NULL, 0) == osOK) {
        if (aisl_action[0]) {
          execute_action((const char*)aisl_action);
          beef_one();
        }
      }
    }
    if(osMessageQueueGet(SensorcmdHandle, &Sensorcmd, NULL, 0) == osOK){
      switch(Sensorcmd){
        case CMD_Beef_One:
          contorl_data.Beef = 1;
          break;
        case CMD_Beef_cou:
          contorl_data.Beef = 2;
          break;
        case CMD_Beef_Off:
          contorl_data.Beef = 0;
          break;
        case CMD_Beef_Pulse:
          beef_one();
          break;
        case CMD_Light_On:
          contorl_data.Light = 1;
          break;
        case CMD_Light_Off:
          contorl_data.Light = 0;
          break;
        case CMD_Alarm_On:
          contorl_data.Alarm = 1;
          contorl_data.Light = 1;
          contorl_data.Beef  = 1;
          break;
        case CMD_Alarm_Off:
          contorl_data.Alarm = 0;
          contorl_data.Light = 0;
          contorl_data.Beef  = 0;
          break;
        case CMD_Disinfection_On:
          contorl_data.Disinfection = 1;
          break;
        case CMD_Disinfection_Off:
          contorl_data.Disinfection = 0;
          break;
        case CMD_Backwash_On:
          contorl_data.Backwash = 1;
          break;
        case CMD_Backwash_Off:
          contorl_data.Backwash = 0;
          break;
        case CMD_PH_Adjust_On:
          contorl_data.PH_Adjust = 1;
          break;
        case CMD_PH_Adjust_Off:
          contorl_data.PH_Adjust = 0;
          break;
        case CMD_Reliefvalve_On:
          contorl_data.Reliefvalve = 1;
          break;
        case CMD_Reliefvalve_Off:
          contorl_data.Reliefvalve = 0;
          break;
        case CMD_Flocculant_On:
          contorl_data.Flocculant = 1;
          break;
        case CMD_Flocculant_Off:
          contorl_data.Flocculant = 0;
          break;
        case CMD_Aeration_On:
          contorl_data.Aeration = 1;
          break;
        case CMD_Aeration_Off:
          contorl_data.Aeration = 0;
          break;
        case CMD_Pump_On:
          contorl_data.Pump = 1;
          break;
        case CMD_Pump_Off:
          contorl_data.Pump = 0;
          break;
        case CMD_Ignore_ALL:
          contorl_data = (ContorlData){0};
          break;
      }
      }
    {
      DeviceControlMsg dev_cmd;
      if (osMessageQueueGet(DeviceCmdHandle, &dev_cmd, NULL, 0) == osOK) {
        if (strcmp(dev_cmd.name, "Beef") == 0) {
          contorl_data.Beef = dev_cmd.value ? 2 : 0;
        } else if (strcmp(dev_cmd.name, "Light") == 0) {
          contorl_data.Light = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Alarm") == 0) {
          contorl_data.Alarm = dev_cmd.value;
          contorl_data.Beef  = dev_cmd.value;
          contorl_data.Light = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Backwash") == 0) {
          contorl_data.Backwash = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "PH_Adjust") == 0) {
          contorl_data.PH_Adjust = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Reliefvalve") == 0) {
          contorl_data.Reliefvalve = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Flocculant") == 0) {
          contorl_data.Flocculant = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Aeration") == 0) {
          contorl_data.Aeration = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Disinfection") == 0) {
          contorl_data.Disinfection = dev_cmd.value;
        } else if (strcmp(dev_cmd.name, "Pump") == 0) {
          contorl_data.Pump = dev_cmd.value;
        }
      }
    }
      Bsp_read();

    if (g_system_status_report_pending) {
        g_system_status_report_pending = 0;
        uint8_t d[2];
        if      (strcmp(g_last_system_status, "正常") == 0) { d[0]=0xFF; d[1]=0x5E; Bsp_send(d, 2); }
        else if (strcmp(g_last_system_status, "异常") == 0) { d[0]=0xFF; d[1]=0x5F; Bsp_send(d, 2); }
        else if (strcmp(g_last_system_status, "报警") == 0) { d[0]=0xFF; d[1]=0x60; Bsp_send(d, 2); }
        else if (strcmp(g_last_system_status, "故障") == 0) { d[0]=0xFF; d[1]=0x61; Bsp_send(d, 2); }
        else {
            d[0]=0xFF; d[1]=0x62; Bsp_send(d, 2);
            g_analysis_just_triggered = 1;
            osSemaphoreRelease(AIPage_flagHandle);
        }
    }

    SensorControl(&contorl_data);
    {
        static ContorlData prev_contorl_data = {0xFF};
        if (memcmp(&contorl_data, &prev_contorl_data, sizeof(ContorlData)) != 0) {
            prev_contorl_data = contorl_data;
            osMessageQueuePut(ContorlStatusHandle, &contorl_data, 0, 0);
        }
    }
    osMessageQueuePut(ContorlQueueDataHandle, &contorl_data, 0, 0);
    osDelay(50);
  
}
  /* USER CODE END StartTask06 */
}

/* USER CODE BEGIN Header_StartTask07 */
/**
* @brief Function implementing the OV2640Task thread.
* @param argument: Not used
* @retval None
*/

void LCD_CopyBuffer(uint16_t x, uint16_t y, uint16_t width, uint16_t height,uint16_t *color)
{
 while (DMA2D->CR & DMA2D_CR_START);   // 等任何遗留的DMA2D结束
    DMA2D->IFCR = 0x3F;                    // 清除所有标志
//以上新添加，确保DMA2D已停止

	DMA2D->CR	  &=	~(DMA2D_CR_START);				//	停止DMA2D
	DMA2D->CR		=	DMA2D_M2M;							//	存储器到存储器
	DMA2D->FGPFCCR	=	ColorMode_0;						//	设置颜色格式
   DMA2D->FGOR    =  0;										// 
	DMA2D->OOR		=	LCD_Width - width;				//	设置行偏移 	
	DMA2D->FGMAR   =  (uint32_t)color;		
	DMA2D->OMAR		=	LCD_MemoryAdd + BytesPerPixel_0*(LCD_Width * y + x);	// 地址;
	DMA2D->NLR		=	(width<<16)|(height);			//	设定长度和宽度		

	DMA2D->CR	  |=	DMA2D_CR_START;					//	启动DMA2D
	while (DMA2D->CR & DMA2D_CR_START) ;				//	等待传输完成
	
}
extern volatile bool cameraActive;
/* USER CODE END Header_StartTask07 */
void StartTask07(void *argument)
{
  /* USER CODE BEGIN StartTask07 */
  uint8_t display_flag = 0;
  uint8_t last_btn = 0;
  uint32_t ai_last_tick = 0;
  static int32_t g_browse_seq = -1;


  DCMI_OV2640_Init();
  
  AI_Init();

  /* Infinite loop */
  for(;;)
  {
    SCB_CleanInvalidateDCache();  // 在 AI_Run 前

    AI_Result res;

    /* ---- ImgNavHandle: 处理图片浏览命令 ---- */
    uint8_t nav_cmd;
    if (SD_Storage_IsReady() && osMessageQueueGet(ImgNavHandleHandle, &nav_cmd, NULL, 0) == osOK) {
        int count = SD_Get_ImageCount();
        uint32_t last_seq = SD_Get_LastSequence();
        uint32_t min_seq = last_seq - (uint32_t)count;

        if (count > 0 && last_seq > 0) {
            int dir = (nav_cmd == IMG_CMD_NEXT) ? 1 : -1;

            if (g_browse_seq < 0) {
                if (dir > 0)
                    g_browse_seq = (int32_t)min_seq;       // live → oldest
                else
                    g_browse_seq = (int32_t)last_seq - 1;  // live → newest
            } else {
                g_browse_seq += dir;
                if (g_browse_seq < (int32_t)min_seq)
                    g_browse_seq = (int32_t)(last_seq - 1);  // wrap prev → newest
                if (g_browse_seq >= (int32_t)last_seq)
                    g_browse_seq = -1;                       // wrap next → live
            }

            if (g_browse_seq >= 0) {
                uint32_t slot = (uint32_t)g_browse_seq % SD_IMAGE_MAX_SLOTS;
                if (SD_Load_Image(slot, (uint16_t *)SNAPSHOT_SCALED1_ADDR) >= 0) {
                    image_meta_t meta;
                    if (SD_Get_ImageMeta(slot, &meta) == 0) {
                        g_image_time_info.sequence = meta.sequence;
                        g_image_time_info.year    = meta.year;
                        g_image_time_info.month   = meta.month;
                        g_image_time_info.day     = meta.day;
                        g_image_time_info.hour    = meta.hour;
                        g_image_time_info.minute  = meta.minute;
                        g_image_time_info.second  = meta.second;
                        g_image_time_info.valid   = 1;
                    }
                    g_snap1_ready = 1;
                    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_SCALED1_ADDR,
                                                        320*240*2);
                    uint8_t snap_msg = 1;
                    osMessageQueuePut(SnapUpdateHandle, &snap_msg, 0, 0);
                }
            } else {
                g_image_time_info.valid = 0;
                uint8_t snap_msg = 1;
                osMessageQueuePut(SnapUpdateHandle, &snap_msg, 0, 0);
            }
        }
    }

    /* ---- Button toggle with debounce ---- */
    uint8_t btn = HAL_GPIO_ReadPin(display_GPIO_Port, display_Pin);
    if (btn == GPIO_PIN_SET && last_btn == 0)
    {
      osDelay(50);
      if (HAL_GPIO_ReadPin(display_GPIO_Port, display_Pin) == GPIO_PIN_SET)
      {
        display_flag = !display_flag;
        cameraActive = display_flag;    // 全局标志，在 TouchGFXHAL 中读取
        if (display_flag)
        {
    OV2640_BufferCount = 0;
         OV2640_DMA_Transmit_Continuous((uint32_t)Camera_Buffer,
                                   Display_Width * DMA_Height * 2 * 2 / 4);//该功能打开后，OV2640_FrameState尝试为1
          
           osDelay(20);  // ~16ms @ 60fps                         
          //osThreadSuspend(defaultTaskHandle);
        } 
        else
        {
             // 切回 TouchGFX：等当前 DMA2D（LCD_CopyBuffer）结束
            while (DMA2D->CR & DMA2D_CR_START);
            DMA2D->IFCR = DMA2D_FLAG_TC | DMA2D_FLAG_CE | DMA2D_FLAG_TE;
            
          g_touchgfxRedrawNeeded = 1;
           OV2640_DCMI_Stop();
       
         // osThreadResume(defaultTaskHandle);
        }
      }
    }
    last_btn = btn;

    /* ---- Camera frame copy ---- */
    if (OV2640_FrameState == 1)
    {
      OV2640_FrameState = 0;
      if (display_flag)
      {
    LTDC_Layer1->CFBAR = Frame_Buffer;
    LTDC->SRCR = LTDC_SRCR_IMR;  // 立即生效
  
        //LCD_SetBuffer(Frame_Buffer);
     		// LCD_DisplayString( 0 ,0,"FPS:");
		    // LCD_DisplayNumber( 48,0, OV2640_FPS,2) ;	// 显示帧率	
      	// LCD_DisplayString( 0 ,24,"AI:");
		  	// LCD_DisplayString( 36,24, res.label);	// 显示AI结果			
      	// LCD_DisplayString( 0 ,48,"AI_Con:");
      	// LCD_DisplayNumber( 84,48, res.confidence * 100.0f,3) ;	// 显示AI置信度			
        // LCD_DisplayString( 120 ,48,"%");
        // LCD_SetBuffer(SDRAM_BANK_ADDR);
        // LCD_CopyBuffer(0,0,Display_Width,Display_Height, (uint16_t *)Frame_Buffer);
      }
    }

    /* ---- AI: 每 5 秒 或 语音触发 直接从 Frame_Buffer 取一帧 ---- */
    static uint8_t voice_triggered = 0;
    if (HAL_GetTick() - ai_last_tick >= 5000 || g_voice_analyze_req) {
        if (g_voice_analyze_req) {
            g_voice_analyze_req = 0;
            voice_triggered = 1;
        }
        ai_last_tick = HAL_GetTick();
if (!display_flag){
   OV2640_BufferCount = 0;
OV2640_DMA_Transmit_Continuous((uint32_t)Camera_Buffer,
                                   Display_Width * DMA_Height * 2 * 2 / 4);//该功能打开后，OV2640_FrameState尝试为1

                                  }
        uint32_t snap_tick = HAL_GetTick();
        OV2640_FrameState = 0;
        while (!OV2640_FrameState) {
            if (HAL_GetTick() - snap_tick > 500) break;
            osDelay(1);
        }
       
        if (OV2640_FrameState)
        {
  
            SCB_CleanInvalidateDCache_by_Addr((uint32_t *)Frame_Buffer,
                                               Display_Width * Display_Height * 2);
            memcpy((void *)SNAPSHOT_RAW_ADDR, (void *)Frame_Buffer,
                   Display_Width * Display_Height * 2);
            SCB_InvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_RAW_ADDR,
                                          Display_Width * Display_Height * 2);
  if (!display_flag) OV2640_DCMI_Stop();
            /* ---- 快照缩放 320×240 保存给 dataView ---- */
          
            /* ---- Slot 1: always scale every 5s ---- */
            OV2640_ScaleDown_RGB565(
                (uint16_t *)SNAPSHOT_RAW_ADDR, Display_Width, Display_Height,
                (uint16_t *)SNAPSHOT_SCALED1_ADDR, 320, 240);
            g_snap1_ready = 1;
            SCB_CleanInvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_SCALED1_ADDR,
                                                320*240*2);

            RTC_TimeTypeDef imgTime;
            RTC_DateTypeDef imgDate;
            HAL_RTC_GetTime(&hrtc, &imgTime, RTC_FORMAT_BIN);
            HAL_RTC_GetDate(&hrtc, &imgDate, RTC_FORMAT_BIN);

            if (g_browse_seq < 0) {
                g_image_time_info.sequence = SD_Get_LastSequence();
                g_image_time_info.year     = imgDate.Year;
                g_image_time_info.month    = imgDate.Month;
                g_image_time_info.day      = imgDate.Date;
                g_image_time_info.hour     = imgTime.Hours;
                g_image_time_info.minute   = imgTime.Minutes;
                g_image_time_info.second   = imgTime.Seconds;
                g_image_time_info.valid    = 0;
                uint8_t snap_msg = 1;
                osMessageQueuePut(SnapUpdateHandle, &snap_msg, 0, 0);
            }

            /* ---- 保存到 SD 卡 ---- */
            if (SD_Storage_IsReady()) {
                timedata td = {imgTime.Hours, imgTime.Minutes, imgTime.Seconds,
                               imgDate.Month, imgDate.Date, imgDate.Year, imgDate.WeekDay};
                SD_Save_Image((uint16_t *)SNAPSHOT_SCALED1_ADDR, 320, 240, &td);
            }

            /* ---- 拷贝到 UART TX 缓冲区 ---- */
            if (!img_tx_ready) {
                memcpy((void *)IMG_TX_ADDR, (void *)SNAPSHOT_SCALED1_ADDR, IMG_TX_SIZE);
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)IMG_TX_ADDR, IMG_TX_SIZE);
                img_tx_ready = 1;
            }

 
            /* ---- AI 输入：从 800×480 中心裁剪 480×480 → 缩放 128×128 ---- */
            static ALIGN_32BYTES(uint16_t ai_raw[128 * 128])
                __attribute__((section(".ram_d2_ai")));
            OV2640_ScaleDownCrop_RGB565(
                (uint16_t *)SNAPSHOT_RAW_ADDR, Display_Width, Display_Height,
                (Display_Width - Display_Height) / 2, 0, Display_Height, Display_Height,
                ai_raw, 128, 128);

            SCB_InvalidateDCache_by_Addr((uint32_t *)ai_raw, 128*128*2);

            static ALIGN_32BYTES(uint8_t ai_rgb[128 * 128 * 3])
                __attribute__((section(".ram_d2_ai")));
            for (int i = 0; i < 128 * 128; i++) {
                uint16_t p = ai_raw[i];
                ai_rgb[i * 3 + 0] = ((p & 0xF800) >> 11) * 8;
                ai_rgb[i * 3 + 1] = ((p & 0x07E0) >> 5) * 4;
                ai_rgb[i * 3 + 2] = ((p & 0x001F) >> 0) * 8;
            }
 
            int ai_ret = AI_Run(ai_rgb);
            res = AI_GetResult();
            char buf[96];
            if (ai_ret == 0) {
                snprintf(buf, sizeof(buf), "AI: %s (%.1f%%) ret=%d\r\n",
                         res.label, res.confidence * 100.0f, ai_ret);
            } else {
                snprintf(buf, sizeof(buf), "AI_ERR: ret=%d idx=%d conf=%.3f\r\n",
                         ai_ret, res.index, res.confidence);
            }
            SPI_Send_Frame((uint8_t*)buf, (uint16_t)strlen(buf));
            osMessageQueuePut(AIViewdataHandle, &res, 0, 0);

            /* ---- 语音触发时，播报结果 ---- */
            if (voice_triggered) {
                voice_triggered = 0;
                if (ai_ret == 0) {
                    uint8_t voice_cmd[2];
                    if      (strcmp(res.label, "foam") == 0)      { voice_cmd[0]=0xFF; voice_cmd[1]=0x3D; }
                    else if (strcmp(res.label, "something") == 0) { voice_cmd[0]=0xFF; voice_cmd[1]=0x3E; }
                    else if (strcmp(res.label, "black") == 0)     { voice_cmd[0]=0xFF; voice_cmd[1]=0x3F; }
                    else                                          { voice_cmd[0]=0xFF; voice_cmd[1]=0x40; }
                    Bsp_send(voice_cmd, 2);
                }
            }

            /* ---- Slot 2: only on AI anomaly ---- */
            if (ai_ret == 0 && strcmp(res.label, "clean") != 0)
            {
                OV2640_ScaleDown_RGB565(
                    (uint16_t *)SNAPSHOT_RAW_ADDR, Display_Width, Display_Height,
                    (uint16_t *)SNAPSHOT_SCALED2_ADDR, 320, 240);
                g_snap2_ready = 1;
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_SCALED2_ADDR,
                                                    320*240*2);
                SPI_Send_Frame((uint8_t*)"AI: Snap2 anomaly\r\n", 19);
                uint8_t snap_msg2 = 2;
                osMessageQueuePut(SnapUpdateHandle, &snap_msg2, 0, 0);
            }
        }
   }

    osDelay(5);
  }
  /* USER CODE END StartTask07 */
}

/* USER CODE BEGIN Header_StartTask08 */
/**
* @brief Function implementing the DebugTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask08 */
void StartTask08(void *argument)
{
  /* USER CODE BEGIN StartTask08 */
  // char buf[128];
  // const osThreadId_t tasks[] = {
  //   defaultTaskHandle, ledTask02Handle, SensorTask03Handle,
  //   ai_TaskHandle, LogTaskHandle, ControlTaskHandle, OV2640TaskHandle
  // };
  // const char *names[] = {
  //   "default","led02","sensor03",
  //   "ai04","log05","ctrl06","cam07"
  // };

  for (;;)
  {
    // int free = (int)xPortGetFreeHeapSize();
    // int min  = (int)xPortGetMinimumEverFreeHeapSize();
    // int len = snprintf(buf, sizeof(buf),
    //   "\r\n[DEBUG] heap_free=%d min=%d\r\n", free, min);
    // HAL_UART_Transmit(&huart1, (uint8_t*)buf, len, 1000);

    // for (int i = 0; i < 7; i++)
    // {
    //   unsigned wm = (unsigned)uxTaskGetStackHighWaterMark(tasks[i]);
    //   len = snprintf(buf, sizeof(buf), "  %-10s stack_wm=%u\r\n", names[i], wm);
    //   HAL_UART_Transmit(&huart1, (uint8_t*)buf, len, 1000);
    // }

    osDelay(30000);
  }
  /* USER CODE END StartTask08 */
}

/* USER CODE BEGIN Header_StartTask09 */
/**
* @brief Function implementing the SPITask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask09 */
void StartTask09(void *argument)
{
  /* USER CODE BEGIN StartTask09 */
  // uint32_t tx_seq = 0;
  // uint8_t  tx_hdr[16];
  // static const uint32_t CHUNK_SIZE = 4092;
  // uint32_t spi_period_tick = HAL_GetTick();

  for(;;)
  {
    // if (img_tx_ready || HAL_GetTick() - spi_period_tick >= 5000) {
    //     if (g_spi_enable) {
    //         tx_hdr[0] = 0xAA; tx_hdr[1] = 0x55;
    //         tx_hdr[2] = (tx_seq >> 0) & 0xFF;
    //         tx_hdr[3] = (tx_seq >> 8) & 0xFF;
    //         tx_hdr[4] = (tx_seq >> 16) & 0xFF;
    //         tx_hdr[5] = (tx_seq >> 24) & 0xFF;
    //         tx_hdr[6] = (IMG_TX_SIZE >> 0) & 0xFF;
    //         tx_hdr[7] = (IMG_TX_SIZE >> 8) & 0xFF;
    //         tx_hdr[8] = (IMG_TX_SIZE >> 16) & 0xFF;
    //         tx_hdr[9] = (IMG_TX_SIZE >> 24) & 0xFF;
    //         tx_hdr[10] = 0x40; tx_hdr[11] = 0x01;
    //         tx_hdr[12] = 0xF0; tx_hdr[13] = 0x00;
    //         tx_hdr[14] = 0; tx_hdr[15] = 0;

    //         HAL_SPI_Transmit(&hspi2, tx_hdr, 16, 100);
    //         osDelay(1);

    //         uint32_t remain = IMG_TX_SIZE;
    //         uint8_t *ptr = (uint8_t *)IMG_TX_ADDR;
    //         while (remain > 0) {
    //             uint32_t len = (remain > CHUNK_SIZE) ? CHUNK_SIZE : remain;
    //             SCB_InvalidateDCache_by_Addr((uint32_t *)ptr, len);
    //             HAL_SPI_Transmit(&hspi2, ptr, len, 100);
    //             ptr += len;
    //             remain -= len;
    //             osDelay(1);
    //         }

    //         tx_seq++;
    //     }
    //     img_tx_ready = 0;
    //     spi_period_tick = HAL_GetTick();
    // }

    osDelay(500);
  }
  /* USER CODE END StartTask09 */
}

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0xC0000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_16MB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x24000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_512KB;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM17 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

    if (htim == (&htim7))
    {
        waterspeed = __HAL_TIM_GET_COUNTER(&htim2);
        __HAL_TIM_SET_COUNTER(&htim2, 0);
        golbal_flow.pluse_1s = waterspeed;
        Flow_Read();
    }

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM17)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
