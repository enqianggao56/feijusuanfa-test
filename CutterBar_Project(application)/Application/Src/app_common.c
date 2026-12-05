
/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : app_common.h
* @brief          : 工程公共文件,包含工程需要的一些公共进程
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_common.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_motion.h"
#include "app_encoder.h"
#include "ctrl_gpio.h"
#include "app_ethercat.h"
#include "tim.h"
#include "ctrl_eth.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
//#define _REPORT_
//#define _TEST_

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
TaskHandle_t StartTask_Handle;

#ifdef _REPORT_
TaskHandle_t reports_process_Handler;
#endif

#ifdef _TEST_
TaskHandle_t test_process_Handler;
#endif

const char string[]=" the version 2024-1-15_V002!\n";
    
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
void test_process(void *pvParameters);
void reports_process(void *pvParameters);
 
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief:
 * @param[in]:
 * @param[out]:
 * @retval:
 * @note:
 **/
void StartTask(void *argument)
{
    xTaskCreate((TaskFunction_t)ethercat_control_process, (char *)"ethercat", (uint16_t)Highest_STK_SIZE,
                (void *)NULL, (UBaseType_t)Low_PRIO, (TaskHandle_t *)&Ethercat_Control_Handler);

   
#ifdef _REPORT_
    xTaskCreate((TaskFunction_t)reports_process, (char *)"Reports", (uint16_t)Lowest_STK_SIZE,
      (void *)NULL, (UBaseType_t)Low_PRIO, (TaskHandle_t *)&reports_process_Handler);
#endif
        
#ifdef _TEST_
    xTaskCreate((TaskFunction_t)test_process, (char *)"test", (uint16_t)Lowest_STK_SIZE,
      (void *)NULL, (UBaseType_t)Low_PRIO, (TaskHandle_t *)&test_process_Handler);
#endif  
    
#ifndef _TEST_
    BaseType_t encoder_created = xTaskCreate(speed_encoder_process, "encoder", Low_STK_SIZE, NULL,
                                             Medium_PRIO, &Speed_Encoder_Handler);
    BaseType_t motion_created = xTaskCreate(motion_system_process, "motion", High_STK_SIZE, NULL,
                                            Low_PRIO, &MotionSystem_Handler);
    configASSERT(encoder_created == pdPASS && motion_created == pdPASS);
#endif

    /* Infinite loop */
    for (;;)
    {
        gpio_toggle(LED_RUN);
        vTaskDelay(1000);
    }
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
#ifdef _TEST_
/*********************************************************
Name:	ethercat_control_process
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
void test_process(void *pvParameters)
{
    uint8_t test_opt = 0;

    struct ServoRunningTarget CSP_CW_CTRL_TEST;
    struct ServoRunningTarget CSV_CW_CTRL_TEST;
    
    memcpy(&CSP_CW_CTRL_TEST,&CSP_CW_CTRL,sizeof(struct ServoRunningTarget));
    memcpy(&CSV_CW_CTRL_TEST,&CSV_CW_CTRL,sizeof(struct ServoRunningTarget));
    
    for (;;)
    {
        /* echercat state switch configure */
        if (test_opt == 1)
        {
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_SwitchOff, 0);
            test_opt = 0;
        }
        else if (test_opt == 2)
        {
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_QuickStop, 0);
            test_opt = 0;
        }
        else if (test_opt == 3)
        {
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_PP_OP, 0);
            test_opt = 0;
        }
        else if (test_opt == 4)
        {
            xQueueSend(qMsgRunningData[SLAVES_ONE], &PP_CCW_CTRL, 0);
            test_opt = 0;
        }
        else if (test_opt == 5)
        {
            xQueueSend(qMsgRunningData[SLAVES_ONE], &PV_CCW_CTRL, 0);
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_PV_OP, 0);
            test_opt = 0;
        }
        else if (test_opt == 6)
        {
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_CSV_OP, 0);
            test_opt = 7;
        }
        else if (test_opt == 7)
        {
            xQueueSend(qMsgRunningData[SLAVES_ONE], &CSV_CW_CTRL_TEST, 0);
            CSV_CW_CTRL_TEST.targetSpeed += 100;
        }
        else if (test_opt == 8)
        {
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_CSP_OP, 0);
            test_opt = 9;
        }
        else if (test_opt == 9)
        {
            xQueueSend(qMsgRunningData[SLAVES_ONE], &CSP_CW_CTRL_TEST, 0);
            CSP_CW_CTRL_TEST.targetPosi += 500;
        }
        else if(test_opt == 10)
        {
            test_opt = 0;
        }
        vTaskDelay(100);
    }
}
#endif
/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
#ifdef _REPORT_
/*********************************************************
Name: reports_process
Funtion: 报告任务进程数据
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
void reports_process(void *pvParameters)
{
  uint32_t heapsize, heapsizemin;

  char *pstr = pvPortMalloc(128);
  char *pstring = pvPortMalloc(1024);

  for (;;)
  {
    /* The list of tasks and their status */
    memset(pstring, 0, 1024);
    heapsize = xPortGetFreeHeapSize();
    heapsizemin = xPortGetMinimumEverFreeHeapSize();
    sprintf((char *)pstring, "\r\nHeapSize :%d\tHeapSizeMin:%d\r\n", heapsize, heapsizemin);

    /* The list of tasks and their status name */
    // strcat((char *)pstring, "任务名称\t运行状态\t优先级\t剩余堆栈\t任务序号\r\n" );
    strcat((char *)pstring, "name\t\tstatus\tPRIO\tstack\tnub\r\n");
    strcat((char *)pstring, "---------------------------------------------\r\n");

    /* The list of tasks and their status */
    vTaskList((char *)(pstring + strlen(pstring)));
    strcat((char *)pstring, "\r\n---------------------------------------------\r\n");

    strcat((char *)pstring, "B : Blocked, R : Ready, D : Deleted, S : Suspended\r\n");
    // strcat((char *)pstring, "B : 阻塞, R : 就绪, D : 删除, S : 暂停\r\n");

    // HAL_UART_Transmit_DMA(&huart1,(uint8_t*)pstring,strlen(pstring));
    printf("%s", pstring);
    printf("the deal is: %d \r\n", (int32_t)uxTaskGetStackHighWaterMark(Ethercat_Control_Handler));
    
    vTaskDelay(2000);
  }
}

#endif

/* USER CODE END 2 */

/********************** (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
