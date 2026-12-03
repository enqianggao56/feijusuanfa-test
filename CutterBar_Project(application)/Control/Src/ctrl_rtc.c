
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          :  
  * Description        :  
  *                      
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_rtc.h"
#include "time.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 
/* USER CODE END Define */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */

/* USER CODE END Macro */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */

/* USER CODE END ExternalFunctions */

/* USER CODE BEGIN 0 */
/*********************************************************
Name: 
Funtion: RTC时间设置
Input: hour,min,sec:小时,分钟,秒钟,ampm:@RTC_AM_PM_Definitions  :RTC_H12_AM/RTC_H12_PM
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
HAL_StatusTypeDef RTC_Set_Time(RTC_HandleTypeDef *hrtc,uint8_t hour,uint8_t min,uint8_t sec,uint8_t ampm)
{
  RTC_TimeTypeDef RTC_TimeTypeInitStructure={0};
  
  RTC_TimeTypeInitStructure.Hours = hour;
  RTC_TimeTypeInitStructure.Minutes = min;
  RTC_TimeTypeInitStructure.Seconds = sec;
  
  return HAL_RTC_SetTime(hrtc,&RTC_TimeTypeInitStructure,RTC_FORMAT_BIN);
  
}

/*********************************************************
Name: RTC_Set_Date
Funtion: RTC日期设置
Input: year,month,date:年(0~99),月(1~12),日(0~31)
Output: week:星期(1~7,0,非法!)
Date: 
Author: ouyang
Other: 
*********************************************************/
HAL_StatusTypeDef RTC_Set_Date(RTC_HandleTypeDef *hrtc,uint8_t year,uint8_t month,uint8_t date,uint8_t week)
{
  
  RTC_DateTypeDef RTC_DateTypeInitStructure={0};
  
  RTC_DateTypeInitStructure.Date = date;
  RTC_DateTypeInitStructure.Month = month;
//  RTC_DateTypeInitStructure.WeekDay = week;
  RTC_DateTypeInitStructure.Year = year;
  
  return HAL_RTC_SetDate(hrtc,&RTC_DateTypeInitStructure,RTC_FORMAT_BIN);
}

/*********************************************************
Name: RTC_Set_AlarmA
Funtion: 设置闹钟时间(按星期闹铃,24小时制)
Input: week:星期几(1~7) @ref  RTC_Alarm_Definitions；hour,min,sec:小时,分钟,秒钟
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void RTC_Set_AlarmA(RTC_HandleTypeDef *hrtc,uint8_t week,uint8_t hour,uint8_t min,uint8_t sec)
{ 
  RTC_AlarmTypeDef RTC_AlarmTypeInitStructure ={0};
  RTC_TimeTypeDef RTC_TimeTypeInitStructure = {0};

  
  RTC_TimeTypeInitStructure.Hours = hour;//小时
  RTC_TimeTypeInitStructure.Minutes = min;//分钟
  RTC_TimeTypeInitStructure.Seconds = sec;//秒
  
  RTC_AlarmTypeInitStructure.Alarm = RTC_ALARM_A;
  RTC_AlarmTypeInitStructure.AlarmDateWeekDay = week;//星期
  RTC_AlarmTypeInitStructure.AlarmDateWeekDaySel = RTC_ALARMDATEWEEKDAYSEL_WEEKDAY;//按星期闹
  RTC_AlarmTypeInitStructure.AlarmMask = RTC_ALARMMASK_NONE;//精确匹配星期，时分秒
  RTC_AlarmTypeInitStructure.AlarmTime = RTC_TimeTypeInitStructure;
  HAL_RTC_SetAlarm(hrtc,&RTC_AlarmTypeInitStructure,RTC_FORMAT_BIN);
 
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
Name: Get_RTC_time
Funtion: 获取当前时间(单位小时)
Input: 
Output: RTC_Time.Hours
Date: 
Author: ouyang
Other: 
*********************************************************/
RTC_TimeTypeDef Get_RTC_time(void)
{
    RTC_TimeTypeDef	RTC_Time={0};
    RTC_DateTypeDef RTC_Date={0};
                
    HAL_RTC_GetTime(&hrtc,&RTC_Time,RTC_FORMAT_BIN); //读取时间
    HAL_RTC_GetDate(&hrtc,&RTC_Date,RTC_FORMAT_BIN); //读取日期
    
    return RTC_Time;
}

/*********************************************************
Name: time_to_timestamp
Funtion: 标准时间转化为时间戳
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
unsigned int time_to_timestamp(void)
{
  struct tm stm;
    
  RTC_DateTypeDef RTC_DateStruct={0};
  RTC_TimeTypeDef	RTC_TimeStruct={0};
  
  HAL_RTC_GetTime(&hrtc,&RTC_TimeStruct,RTC_FORMAT_BIN); //读取时间
  HAL_RTC_GetDate(&hrtc,&RTC_DateStruct,RTC_FORMAT_BIN); //读取日期

  stm.tm_year = RTC_DateStruct.Year +100; //RTC_Year rang 0-99, but tm_year since 1900
  stm.tm_mon  = RTC_DateStruct.Month -1;  //RTC_Month rang 1-12,but tm_mon rang 0-11
  stm.tm_mday = RTC_DateStruct.Date;      //RTC_Date rang 1-31 and tm_mday rang 1-31
  
  stm.tm_hour = RTC_TimeStruct.Hours;     //RTC_Hours rang 0-23 and tm_hour rang 0-23
  stm.tm_min  = RTC_TimeStruct.Minutes;   //RTC_Minutes rang 0-59 and tm_min rang 0-59
  stm.tm_sec  = RTC_TimeStruct.Seconds; 

  return mktime(&stm);

}

/*********************************************************
Name: timestamp_to_time
Funtion: 时间戳转换为标准时间格式
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void timestamp_to_time(unsigned int *timestamp)
{
  struct tm stm={0};
  
  RTC_DateTypeDef RTC_DateStruct={0};
  RTC_TimeTypeDef RTC_TimeStruct={0};
  
  stm = *localtime(timestamp);

  RTC_DateStruct.Year = stm.tm_year -100;
  RTC_DateStruct.Month = stm.tm_mon +1;
  RTC_DateStruct.Date = stm.tm_mday;
  RTC_DateStruct.WeekDay = stm.tm_wday;
  RTC_TimeStruct.Hours = stm.tm_hour;
  RTC_TimeStruct.Minutes = stm.tm_min;
  RTC_TimeStruct.Seconds = stm.tm_sec;
   
  HAL_RTC_SetDate(&hrtc,&RTC_DateStruct,RTC_FORMAT_BIN);  //设置日期
  HAL_RTC_SetTime(&hrtc,&RTC_TimeStruct,RTC_FORMAT_BIN);  //设置时间
}

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
