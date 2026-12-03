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
#ifndef __CRC_H_
#define __CRC_H_

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdbool.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef struct
{
  unsigned int count[2];
  unsigned int state[4];
  unsigned char buffer[64];   
}MD5_CTX;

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
unsigned short CRC16_CCITT(unsigned char *data, unsigned int datalen);
unsigned short CRC16_CCITT_FALSE(unsigned char *data, unsigned int datalen);
unsigned short CRC16_XMODEM(unsigned char *data, unsigned int datalen);
unsigned short CRC16_X25(unsigned char *data, unsigned int datalen);
unsigned short CRC16_MODBUS(unsigned char *data, unsigned int datalen);
unsigned short CRC16_IBM(unsigned char *data, unsigned int datalen);
unsigned short CRC16_MAXIM(unsigned char *data, unsigned int datalen);
unsigned short CRC16_USB(unsigned char *data, unsigned int datalen);
unsigned short CRC16_DNP(unsigned char *data, unsigned int datalen);

unsigned short calculate_crc16(unsigned short wCRCin, unsigned short wCPoly, unsigned short wResultXOR, bool input_invert, bool ouput_invert, const char *puchMsg, int usDataLen);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */
                     
#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/
