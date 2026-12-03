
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
#ifndef __QUEUEBUFFER_H_
#define __QUEUEBUFFER_H_

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ARRAY_MAX 1024
#define QUEUE_MAX 1024

/* USER CODE END PD */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef struct
{
    uint8_t *buffer;
    uint32_t maxlen; //数据长度
    uint32_t length; //数据长度
    uint32_t putpos; //放数据位置    
    uint32_t getpos; //取数据位置
} QueueBuffer;  //循环存储队列

typedef struct
{
    uint8_t *buffer;
    uint32_t maxlen; //数据长度
    uint32_t length; //数据长度
    uint32_t putpos; //放数据位置  
    uint32_t getpos; //取数据位置
} ArrayBuffer;  //存储数组

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
int arraybuffer_init(ArrayBuffer *array, uint32_t length);
int arraybuffer_get(ArrayBuffer *array, uint8_t *msg, uint32_t len);
int arraybuffer_put(ArrayBuffer *array, uint8_t *msg, uint32_t len);
int arraybuffer_clear(ArrayBuffer *array);
    
int queuebuffer_init(QueueBuffer *queue, uint32_t length);
int queuebuffer_get(QueueBuffer *queue, uint8_t *msg, uint32_t len);
int queuebuffer_put(QueueBuffer *queue, uint8_t *msg, uint32_t len);
int queuebuffer_clear(QueueBuffer *queue);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#endif 

/****************************** END OF FILE *********************************/
