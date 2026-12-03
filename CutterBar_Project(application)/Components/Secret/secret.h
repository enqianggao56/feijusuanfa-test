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
#ifndef __SECRET_H
#define __SECRET_H

/* Includes ------------------------------------------------------------------*/
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_config.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef struct
{
	int time;
	char base[20];
	uint8_t key1_data[20];
	uint8_t key2_data[20];
  uint32_t key1[6];
  uint32_t key2[6];
}Secret_TYPE;
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */
extern Secret_TYPE secret_key;
/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/

/* USER CODE BEGIN EFP */
void generateCode(uint32_t seed, uint32_t adder, uint16_t size, uint8_t *result);
void generateKey(uint8_t useBaseOnly, Secret_TYPE* secret_data);
uint16_t crc16(uint8_t *data, uint16_t len) ;

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */


#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/

