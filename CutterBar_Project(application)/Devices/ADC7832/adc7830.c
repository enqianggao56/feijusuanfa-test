
/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           :
 * @brief          :
 ******************************************************************************
 * @attention
 *
 * Copyright
 * All rights reserved.
 *
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "adc7830.h"
#include "i2c.h"

#include <stdbool.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */


/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ADS7830_ADDRESS 0x48

#define ADC_CH0 0x80
#define ADC_CH1 0xC0
#define ADC_CH2 0x90
#define ADC_CH3 0xD0
#define ADC_CH4 0xA0
#define ADC_CH5 0xE0
#define ADC_CH6 0xB0
#define ADC_CH7 0xF0


/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
const uint8_t READ_CMD[8]={ADC_CH0,ADC_CH1,ADC_CH2,ADC_CH3,ADC_CH4,ADC_CH5,ADC_CH6,ADC_CH7};


/* USER CODE END PTD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */


/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
  * @brief:     
  * @param[in]: 
  * @param[out]:  
  * @retval: 
  * @note: 
 **/
int adc7830_get(uint8_t ch, uint8_t *value)
{
    uint8_t txData, rxData[8] = {0};

    txData = READ_CMD[ch];

    HAL_I2C_Master_Transmit(&hi2c4, ADS7830_ADDRESS, &txData, 1, HAL_MAX_DELAY);
    HAL_I2C_Master_Receive(&hi2c4, ADS7830_ADDRESS, value, 1, HAL_MAX_DELAY);
    
    return true;
}

/* USER CODE END 0 */

/******************************** END THE FILE *******************************/

