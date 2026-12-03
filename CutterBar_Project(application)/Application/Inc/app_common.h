
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           :  
  * @brief         :  
  *                  
  ******************************************************************************
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __APP_COMMON_H_
#define __APP_COMMON_H_

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define Highest_PRIO      7
#define High_PRIO         6
#define Medium_PRIO       5
#define Low_PRIO          4
#define Lowest_PRIO       3

#define Highest_STK_SIZE  5120  // 20K byte
#define High_STK_SIZE     2048  // 8K byte
#define Medium_STK_SIZE   1024  // 4K byte
#define Low_STK_SIZE      512   // 2K byte
#define Lowest_STK_SIZE   128   // 512 byte

/* USER CODE END PD */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
extern void StartTask(void *argument);
void reports_process(void * pvParameters);

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */


#endif 

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
