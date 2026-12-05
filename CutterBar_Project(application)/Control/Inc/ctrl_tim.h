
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
#ifndef __CTRL_TIM_H_
#define __CTRL_TIM_H_	 


/* Includes ------------------------------------------------------------------*/
#include "main.h" 
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "tim.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef enum
{
    ENC_CH1,
    ENC_CH2,
    ENC_ALL,
}EncoderListType;

typedef enum
{
    ENC_DIR_DOWN,
    ENC_DIR_UP,
}EncoderDirectionType;

typedef struct
{
    uint8_t dir;    // 方向
    int cnt;        // 计数值
    int circle;     // 圈数
    int line;       // 线数
}EncoderValueType;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */


/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
#define ENCODER_LINE_MAX 4000


/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */
extern EncoderValueType encoderValue;

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern void encoder_callback(uint16_t pin);

void encoder_open(void);
void encoder_close(void);
void encoder_init(uint32_t line);
int encoder_update_value(void);

uint32_t encoder_get_value(void);
uint8_t encoder_get_direction(void);


/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */


#define ETHERCAT_TIM_IRQ_PRIORITY 5U
#define ETHERCAT_TIM_COUNTER_HZ   10000000U

void ethercat_timer_start(void);
void ethercat_timer_stop(void);
void ethercat_timer_adjust(int32_t adjust);

#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/
