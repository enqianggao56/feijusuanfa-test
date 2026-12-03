/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : user_init.c
  * Description        : 
  *                      
  ******************************************************************************

  ******************************************************************************
  */
  
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_init.h"
#include "gpio.h"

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
const HeapRegion_t xHeapRegions[] =
{
    { ( uint8_t * ) 0x24000000, 0x80000 },  // 512K AXI ARM 
    { ( uint8_t * ) 0x30000000, 0x48000 },  // 288K D2 ARM
    { NULL, 0 }
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */

/* USER CODE END ExternalFunctions */

/* USER CODE BEGIN 0 */
/*********************************************************
Name: MY_Board_Config
Funtion: 
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void MY_Board_Config(void)
{ 
//    vPortDefineHeapRegions( xHeapRegions );
 
}

/*********************************************************
Name: MY_Task_Init
Funtion: 
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void MY_Task_Init(void)
{
    ;
}

/* USER CODE END 0 */


/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/*****************************  END OF FILE  ******************************/
