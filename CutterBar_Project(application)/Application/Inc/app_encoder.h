/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           :
 * @brief         :
 *
 ******************************************************************************
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef _APP_ENCODER_H_
#define _APP_ENCODER_H_

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */
#define ENCODER_LENGTH_MAX 8

/* USER CODE END Private defines */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef struct
{
    float gear;
    int cur_posi;
    int his_posi;
    int cur_speed;
    int his_speed;
    float actual_length;
    float actual_speed;
    int buffer_posi_point;
    int buffer_speed_point;
    int buffer_posi[ENCODER_LENGTH_MAX];
    float buffer_speed[ENCODER_LENGTH_MAX];
} EncoderParams;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
extern EncoderParams speedEncoder;

extern TaskHandle_t Speed_Encoder_Handler;

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */


/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
int encoder_read_feedback(float *length, float *velocity);
void speed_encoder_process(void *pvParameters);

/* USER CODE END EFP */

#endif

/***************************** END OF FILE ***********************************************/
