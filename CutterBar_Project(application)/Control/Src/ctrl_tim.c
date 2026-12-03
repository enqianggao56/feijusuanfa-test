
/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          :
 * Description        :
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_tim.h"
#include "tim.h"
#include <stdbool.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */

/* USER CODE END Define */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */

/* USER CODE END Macro */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
EncoderValueType encoderValue;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */


/* USER CODE END ExternalFunctions */

/* USER CODE BEGIN 0 */
/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_callback(uint16_t pin)
{
    uint8_t ret = 0;

    ret = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1);
    if (ret == false)
    {
        encoderValue.circle++;
        __HAL_TIM_SET_COUNTER(&htim1, 0);
    }
    else
    {
        encoderValue.circle--;
        __HAL_TIM_SET_COUNTER(&htim1, ENCODER_LINE_MAX-1);
    }

}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_open(void)
{
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_close(void)
{
    HAL_TIM_Encoder_Stop(&htim1, TIM_CHANNEL_ALL);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_init(uint32_t line)
{
    encoderValue.line = line;

    __HAL_TIM_SET_COUNTER(&htim1, 0);
    __HAL_TIM_SET_AUTORELOAD(&htim1, encoderValue.line * 4);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
uint32_t encoder_get_value(void)
{
    encoderValue.cnt = __HAL_TIM_GET_COUNTER(&htim1);
    return encoderValue.cnt;
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
uint8_t encoder_get_direction(void)
{
    uint8_t ret = false;

    ret = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1);
    if (ret)
    {
        encoderValue.dir = ENC_DIR_DOWN;
    }
    else
    {
        encoderValue.dir = ENC_DIR_UP;
    }

    return encoderValue.dir;
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
int encoder_update_value(void)
{
    encoderValue.cnt = __HAL_TIM_GET_COUNTER(&htim1);

    if (__HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1))
    {
        encoderValue.dir = ENC_DIR_DOWN;
    }
    else
    {
        encoderValue.dir = ENC_DIR_UP;
    }

    return 0;
}

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
