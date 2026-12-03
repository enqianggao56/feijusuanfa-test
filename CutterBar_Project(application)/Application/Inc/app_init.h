
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           :  
  * @brief         :  
  *                  
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __APP_INIT_H
#define __APP_INIT_H

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
 extern uint32_t Global_ID;
 
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/

/* USER CODE BEGIN EFP */
void MY_Board_Config(void);
void MY_Device_Init(void);
void MY_Task_Init(void);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#endif 

/***************************** END OF FILE *****************************************/
