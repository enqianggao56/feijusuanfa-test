/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : 
* @brief          : 
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_gpio.h"

#include <stdbool.h>
#include "ctrl_tim.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
BaseType_t GPIO_Isr_Flag;
BaseType_t GPIO_Result;
//extern QueueHandle_t qExtiInput;

eInputType CallInfo;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*********************************************************
Name: HAL_GPIO_EXTI_Callback
Funtion: GPIO 中断回调函数
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    eInputType input;
    
    if(GPIO_Pin == INPUT1_Pin)
    {
        if(HAL_GPIO_ReadPin(INPUT1_GPIO_Port,INPUT1_Pin) == GPIO_PIN_SET)
        {
            input = Input1;
//            xQueueOverwriteFromISR(qExtiInput, &input,&GPIO_Result);            
        }	
    }
    else if(GPIO_Pin == INPUT2_Pin)
    {
        if(HAL_GPIO_ReadPin(INPUT2_GPIO_Port,INPUT2_Pin) == GPIO_PIN_SET)
        {
            input = Input2;
//            xQueueOverwriteFromISR(qExtiInput,&input,&GPIO_Result);            
        }	
    }
    else if(GPIO_Pin == ENZ_CH1_Pin)
    {
        if(HAL_GPIO_ReadPin(ENZ_CH1_GPIO_Port,ENZ_CH1_Pin) == GPIO_PIN_SET)
        {
            encoder_callback(ENZ_CH1_Pin);
        }	
    }
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
Name:  device_write
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
uint8_t device_feedback(uint16_t port)
{
    GPIO_PinState sta;
    
    switch(port)
    {
    case DevFB1:
            sta = HAL_GPIO_ReadPin(STATUS_FB1_GPIO_Port,STATUS_FB1_Pin);
        break;
    case DevFB2:
            sta = HAL_GPIO_ReadPin(STATUS_FB2_GPIO_Port,STATUS_FB2_Pin);
        break;
    case DevFB3:
            sta = HAL_GPIO_ReadPin(STATUS_FB3_GPIO_Port,STATUS_FB3_Pin);
        break;
    case DevFB4:
            sta = HAL_GPIO_ReadPin(STATUS_FB4_GPIO_Port,STATUS_FB4_Pin);
        break;
    case DevFB5:
            sta = HAL_GPIO_ReadPin(STATUS_FB5_GPIO_Port,STATUS_FB5_Pin);
        break;
    case DevFB6:
            sta = HAL_GPIO_ReadPin(STATUS_FB6_GPIO_Port,STATUS_FB6_Pin);
        break;
    case DevFB7:
            sta = HAL_GPIO_ReadPin(STATUS_FB7_GPIO_Port,STATUS_FB7_Pin);
        break;
    case DevFB8:
            sta = HAL_GPIO_ReadPin(STATUS_FB8_GPIO_Port,STATUS_FB8_Pin);
        break;
        default:
            break;
    }
    return sta;
}
/*********************************************************
Name:  device_write
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
uint8_t device_ctrl(uint16_t port, GPIO_PinState sta)
{
    switch(port)
    {
        case DevCtrl1:
            HAL_GPIO_WritePin(CTL1_GPIO_Port,CTL1_Pin,sta);
            break;

        case DevCtrl2:
            HAL_GPIO_WritePin(CTL2_GPIO_Port,CTL2_Pin,sta);
            break;
        
        case DevCtrl3:
            HAL_GPIO_WritePin(CTL3_GPIO_Port,CTL3_Pin,sta);
            break;
        
        case DevCtrl4:
            HAL_GPIO_WritePin(CTL4_GPIO_Port,CTL4_Pin,sta);
            break;
        
        case DevCtrl5:
            HAL_GPIO_WritePin(CTL5_GPIO_Port,CTL5_Pin,sta);
            break;
        
        case DevCtrl6:
            HAL_GPIO_WritePin(CTL6_GPIO_Port,CTL6_Pin,sta);
            break;
        
        case DevCtrl7:
            HAL_GPIO_WritePin(CTL7_GPIO_Port,CTL7_Pin,sta);
            break;
        
        case DevCtrl8:
            HAL_GPIO_WritePin(CTL8_GPIO_Port,CTL8_Pin,sta);
            break;
        default:
            break;
    }
    
    return true;
}

/*********************************************************
Name:  gpio_write
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
uint8_t gpio_write(uint16_t port, GPIO_PinState sta)
{
    switch(port)
    {
        case Output1:
            HAL_GPIO_WritePin(OUTPUT1_GPIO_Port, OUTPUT1_Pin, sta);
            break;
        
        case Output2:
            HAL_GPIO_WritePin(OUTPUT2_GPIO_Port, OUTPUT2_Pin, sta);
            break;
        
        case Output3:
            HAL_GPIO_WritePin(OUTPUT3_GPIO_Port, OUTPUT3_Pin, sta);
            break;
        
        case Output4:
            HAL_GPIO_WritePin(OUTPUT4_GPIO_Port, OUTPUT4_Pin, sta);
            break;
        
        case Output5:
            HAL_GPIO_WritePin(OUTPUT5_GPIO_Port, OUTPUT5_Pin, sta);
            break;
        
        case Output6:
            HAL_GPIO_WritePin(OUTPUT6_GPIO_Port, OUTPUT6_Pin, sta);
            break;
        
        case Output7:
            HAL_GPIO_WritePin(OUTPUT7_GPIO_Port, OUTPUT7_Pin, sta);
            break;
        
        case Output8:
            HAL_GPIO_WritePin(OUTPUT8_GPIO_Port, OUTPUT8_Pin, sta);
            break;
        
        default:
            break;
    }
    return true;
}

/*********************************************************
Name: gpio_read
Funtion: GPIO 控制函数
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
uint8_t gpio_read(uint16_t port)
{
    GPIO_PinState sta;
    
    switch(port)
    {
    case Input1:
            sta = HAL_GPIO_ReadPin(INPUT1_GPIO_Port,INPUT1_Pin);
        break;
    case Input2:
            sta = HAL_GPIO_ReadPin(INPUT2_GPIO_Port,INPUT2_Pin);
        break;
    case Input3:
            sta = HAL_GPIO_ReadPin(INPUT3_GPIO_Port,INPUT3_Pin);
        break;
    case Input4:
            sta = HAL_GPIO_ReadPin(INPUT4_GPIO_Port,INPUT4_Pin);
        break;
    case Input5:
            sta = HAL_GPIO_ReadPin(INPUT5_GPIO_Port,INPUT5_Pin);
        break;
    case Input6:
            sta = HAL_GPIO_ReadPin(INPUT6_GPIO_Port,INPUT6_Pin);
        break; 
    case Input7:
            sta = HAL_GPIO_ReadPin(INPUT7_GPIO_Port,INPUT7_Pin);
        break;
    case Input8:
            sta = HAL_GPIO_ReadPin(INPUT8_GPIO_Port,INPUT8_Pin);
        break;
        default:
            break;
    }
    return sta;
}

/*********************************************************
Name:  gpio_toggle
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
uint8_t gpio_toggle(uint16_t port)
{
    switch(port)
        {
    case LED_RUN:
            HAL_GPIO_TogglePin(LEDRUN_GPIO_Port,LEDRUN_Pin);
            break;
        
    case LED_STATUS:
            HAL_GPIO_TogglePin(LEDSTATE_GPIO_Port,LEDSTATE_Pin);
            break;
    
        default:
            break;
    }
    return true;
}

/* USER CODE END 1 */

/*************************** END OF FILE ******************************/
