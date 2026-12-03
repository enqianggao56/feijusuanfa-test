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
#ifndef _CTRL_GPIO_H
#define _CTRL_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "freertos.h"
#include "queue.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef enum{
    SW_OFF = GPIO_PIN_SET,
    SW_ON = GPIO_PIN_RESET,
}eSwitchType;

typedef enum{
    DevFB1,
    DevFB2,
    DevFB3,
    DevFB4,
    DevFB5,
    DevFB6,
    DevFB7,
    DevFB8,
}eDevFBType;

typedef enum{
    DevCtrl1,
    DevCtrl2,
    DevCtrl3,
    DevCtrl4,
    DevCtrl5,
    DevCtrl6,
    DevCtrl7,
    DevCtrl8,
}eDevCtrlType;

typedef enum{
    Input1,
    Input2,
    Input3,
    Input4,
    Input5,
    Input6,
    Input7,
    Input8,
}eInputType;

typedef enum{
    Output1,
    Output2,
    Output3,
    Output4,
    Output5,
    Output6,
    Output7,
    Output8,
}eOutputType;

typedef enum{
    LED_RUN,
    LED_STATUS,
}ePortType;

typedef enum
{
    DET_Start,
    DET_End,
    
}eExtiInput;
    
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
extern void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

uint8_t device_feedback(uint16_t port);
uint8_t device_ctrl(uint16_t port, GPIO_PinState sta);
uint8_t gpio_write(uint16_t port, GPIO_PinState sta);
uint8_t gpio_read(uint16_t port);
uint8_t gpio_toggle(uint16_t port);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */


/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif 

/******************************* END OF FILE **********************************/



