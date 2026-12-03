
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
#include "ctrl_spi.h"
#include "spi.h"
#include "gpio.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 #define SPI_CHN hspi1
 
 #define SPI_GPIO_PORT GPIOA
 #define SPI_GPIO_PIN GPIO_PIN_0
 
/* USER CODE END Define */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */

/* USER CODE END Macro */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */

/* USER CODE END ExternalFunctions */

/* USER CODE BEGIN 0 */
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void spi_select(uint8_t dev)
{
    HAL_GPIO_WritePin(SPI_GPIO_PORT,SPI_GPIO_PIN,GPIO_PIN_RESET);
}

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void spi_disselect(uint8_t dev)
{
    HAL_GPIO_WritePin(SPI_GPIO_PORT,SPI_GPIO_PIN,GPIO_PIN_SET);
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
void spi_read(uint8_t ch, uint8_t *cmd, uint16_t c_len, uint8_t *dat, uint16_t d_len)
{
    spi_select(SPI_FLASH);
    HAL_SPI_Transmit(&SPI_CHN, cmd, c_len,100);
    HAL_SPI_Receive(&SPI_CHN, dat, d_len,100);
    spi_disselect(SPI_FLASH);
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
void spi_write(uint8_t ch, uint8_t *cmd, uint16_t c_len)
{
    spi_select(SPI_FLASH);
    HAL_SPI_Transmit(&SPI_CHN, cmd, c_len,100);
    spi_disselect(SPI_FLASH);
}

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/

