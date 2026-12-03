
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
#ifndef __CTRL_CAN_H
#define __CTRL_CAN_H

/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */


/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */



/* USER CODE END PD */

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
/* USER CODE BEGIN EFP */
void Can_Fifter_Config(CAN_HandleTypeDef *hcan,CanBus_Para_Typ *Can_Para);
void Can_Send_Deal(CAN_HandleTypeDef *hcan, uint32_t id, Send_Data_Type *CanTxdat);
void Can_Rec_Deal(Rec_Data_Type* rec_data);

void HAL_CAN_RxCpltCallback(CAN_HandleTypeDef *hcan);
void HAL_CAN_TxCpltCallback(CAN_HandleTypeDef *hcan);


/* USER CODE END EFP */

#endif 
/************************************* END OF FILE *******************************/


