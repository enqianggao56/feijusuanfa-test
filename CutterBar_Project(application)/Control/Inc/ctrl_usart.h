
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file   :  
  * @brief  :  
  *                  
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CTRL_USART_H_
#define __CTRL_USART_H_

/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "semphr.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef struct{
  int size;
  int length;
  uint8_t *buffer;
}CommBufferType,*commbuffer_t;

typedef struct{
    UART_HandleTypeDef *huart;
    SemaphoreHandle_t msg_recv;
    SemaphoreHandle_t msg_send;
    CommBufferType recv;
    CommBufferType send;
}UartFrame_Type,*uartframe_t;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
extern UartFrame_Type Comm1,Comm3,Comm6;

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported variables ---------------------------------------------------------*/
/* USER CODE BEGIN EV */


/* USER CODE END EV */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */


/* USER CODE END Private defines */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);
extern void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart);
extern void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
extern void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size);
extern void HAL_UARTEx_RxIdleCallback(UART_HandleTypeDef *huart);

void uart_recv_cfg_dma(UART_HandleTypeDef *huart);
void uart_recv_cfg_it(UART_HandleTypeDef *huart);

int uart_recv_dma(UART_HandleTypeDef *huart, void *buff,int *length);
int uart_recv_it(UART_HandleTypeDef *huart, void *buff,int *length);

int uart_send_dma(UART_HandleTypeDef *huart, void *buff, int length);
int uart_send_it(UART_HandleTypeDef *huart, void *buff, int length);

int uart_parameter_init(void);

/* USER CODE END EFP */

#endif 

/**************************** END OF FILE *******************************/

