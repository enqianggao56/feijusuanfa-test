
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
#ifndef __CTRL_ETH_H
#define __CTRL_ETH_H	 


/* Includes ------------------------------------------------------------------*/
#include "main.h" 
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "dp83848.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/** Main packet buffer struct */
struct pbuffer {
    struct pbuffer *next;
    uint16_t total_len;
    uint16_t len;    
    void *payload;
};

typedef struct
{
  struct pbuffer pbuffer;
  uint8_t buff[1536] __ALIGNED(32);
} RxBuffer_t;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */
extern dp83848_Object_t DP83848;

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern void HAL_ETH_RxAllocateCallback(uint8_t **buff);
extern void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length);

extern void BSP_ETH_Init(void);

extern void EtherCat_Initial(void);
extern int EthWrPacket(void* pBuff, int Len);
extern int EthRdPacket(void* pBuff);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */


#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/
