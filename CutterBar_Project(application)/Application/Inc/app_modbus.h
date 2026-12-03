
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
#ifndef __APP_MODBUS_H__
#define __APP_MODBUS_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */
#define MB_MONITOR_TASK_STACKSIZE 512
#define MB_TASK_STACKSIZE         512

/* USER CODE END Private defines */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef enum
{
    MB_XRead,
    MB_YRead,
    MB_XYRead,
    
    MB_ZeroWrite,
    
}eMBopt;

typedef union
{
    uint16_t usVal[2];
    float fVal;
}ustof_Value;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */
extern TaskHandle_t ModbusProcess_Handler;
extern TaskHandle_t MBMasterCmd_Handler;

extern QueueHandle_t MBReadCmdQueue;
extern QueueHandle_t MBWriteCmdQueue;

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern void ModBusProcessTask(void const * argument);
extern void MBMasterCmdTask(void const * argument);


/* USER CODE END EFP */


#ifdef __cplusplus
}
#endif

#endif 

/***************************** END OF FILE ***********************************/

