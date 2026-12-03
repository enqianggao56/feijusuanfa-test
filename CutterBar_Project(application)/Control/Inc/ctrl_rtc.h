
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file          :   
  * @brief         :   
  *                  
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CTRL_RTC_H
#define __CTRL_RTC_H	 


/* Includes ------------------------------------------------------------------*/
#include "config.h" 
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "rtc.h"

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

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
HAL_StatusTypeDef RTC_Set_Time(RTC_HandleTypeDef *hrtc,uint8_t hour,uint8_t min,uint8_t sec,uint8_t ampm);			//RTC时间设置
HAL_StatusTypeDef RTC_Set_Date(RTC_HandleTypeDef *hrtc,uint8_t year,uint8_t month,uint8_t date,uint8_t week); 		//RTC日期设置

void RTC_Set_AlarmA(RTC_HandleTypeDef *hrtc,uint8_t week,uint8_t hour,uint8_t min,uint8_t sec);		//设置闹钟时间(按星期闹铃,24小时制)

RTC_TimeTypeDef Get_RTC_time(void);
void timestamp_to_time(unsigned int *timestamp);
unsigned int time_to_timestamp(void);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */


#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/
