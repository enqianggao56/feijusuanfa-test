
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
#ifndef _DATASAVE_H_
#define _DATASAVE_H_

#ifdef __cplusplus
extern "C" {
#endif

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


/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
#define FLASH_START_ADDR                0x0
#define FLASH_PAGE_SIZE_MAX             2048

#define WorkpieceOrigin_Addr            0X800
#define CutterLockParams_Addr           0X2000
#define CutterHeadOrigin_Addr           0X2000
#define CutterBedOrigin_Addr            0X2000
#define SpeedEncoderParams_Addr         0X2100

/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
int read_para_data(uint32_t Addr, void *pbuf, uint32_t len);
int write_para_data(uint32_t Addr, void *pbuf, uint32_t len);
int rewrite_para_data(uint32_t Addr, void *pbuf, uint16_t len);
int set_para_data(uint32_t Addr, uint8_t pbuf, uint16_t len);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/

