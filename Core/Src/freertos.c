/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "TLE5012B.h"
#include "OLED.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TLE5012Btask */
osThreadId_t TLE5012BtaskHandle;
const osThreadAttr_t TLE5012Btask_attributes = {
  .name = "TLE5012Btask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myOLEDtask */
osThreadId_t myOLEDtaskHandle;
const osThreadAttr_t myOLEDtask_attributes = {
  .name = "myOLEDtask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for angleQueue */
osMessageQueueId_t angleQueueHandle;
const osMessageQueueAttr_t angleQueue_attributes = {
  .name = "angleQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTLE5012Btask02(void *argument);
void StartOLEDtask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of angleQueue */
  angleQueueHandle = osMessageQueueNew (10, sizeof(float), &angleQueue_attributes);
  
  /* 检查队列创建是否成功 */
  if (angleQueueHandle == NULL) {
    /* 队列创建失败，进入错误处理 */
    Error_Handler();
  }

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TLE5012Btask */
  TLE5012BtaskHandle = osThreadNew(StartTLE5012Btask02, NULL, &TLE5012Btask_attributes);

  /* creation of myOLEDtask */
  myOLEDtaskHandle = osThreadNew(StartOLEDtask, NULL, &myOLEDtask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTLE5012Btask02 */
/**
* @brief Function implementing the TLE5012Btask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTLE5012Btask02 */
void StartTLE5012Btask02(void *argument)
{
  /* USER CODE BEGIN StartTLE5012Btask02 */
  // 等待系统稳定
  osDelay(100);
  
  // 初始化TLE5012B传感器
  TLE5012B_Init();
  
  /* Infinite loop */
  for(;;)
  {
    // 先发送一个测试值来验证队列是否工作
    static uint32_t test_counter = 0;
    float test_angle = 100.0f + (test_counter % 360);
    
    // 读取TLE5012B角度数据
    float sensor_angle = TLE5012B_ReadAngle();
    
    // 使用传感器数据，如果失败则使用测试数据
    float angle_to_send;
    if (sensor_angle >= 0.0f && sensor_angle <= 360.0f) {
      angle_to_send = sensor_angle;  // 使用真实数据
    } else {
      angle_to_send = test_angle;    // 使用测试数据
    }
    
    // 将角度数据发送到队列（非阻塞方式）
    osStatus_t queue_status = osMessageQueuePut(angleQueueHandle, &angle_to_send, 0, 0);
    
    if (queue_status != osOK)
    {
      // 队列操作失败，可能队列已满，尝试重置队列
      osMessageQueueReset(angleQueueHandle);
      osMessageQueuePut(angleQueueHandle, &angle_to_send, 0, 0);
    }
    
    test_counter++;
    
    // 任务延时50ms，保持20Hz采样率
    osDelay(1);
  }
  /* USER CODE END StartTLE5012Btask02 */
}

/* USER CODE BEGIN Header_StartOLEDtask */
/**
* @brief Function implementing the myOLEDtask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartOLEDtask */
void StartOLEDtask(void *argument)
{
  /* USER CODE BEGIN StartOLEDtask */
  // 等待系统稳定
  osDelay(200);

  // 初始化OLED显示
  OLED_Init();
  OLED_Clear();
  
  float received_angle = 0.0f;
  char buf[32];
  uint32_t data_count = 0;
  uint32_t error_count = 0;
  
  /* Infinite loop */
  for(;;)
  {
    // 检查队列状态
    uint32_t queue_count = osMessageQueueGetCount(angleQueueHandle);
    uint32_t queue_space = osMessageQueueGetSpace(angleQueueHandle);
    
    // 从队列接收角度数据（等待100ms）
    osStatus_t queue_status = osMessageQueueGet(angleQueueHandle, &received_angle, NULL, 100);


        uint16_t angle_int = (uint16_t)received_angle;
        OLED_ShowString(1, 1, "Angle:");
        OLED_ShowNum(2, 8, (int32_t)angle_int, 5);

       
     
    
    // OLED刷新延时
    osDelay(10); // 10Hz显示刷新率
  }
  /* USER CODE END StartOLEDtask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

