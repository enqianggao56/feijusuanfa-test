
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
#include "app_modbus.h"
#include "mb_app.h"

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 #define SLAVER_ID      0x01
 
 #define XAXIS_REG_ADDR 0x0001
 #define XAXIS_REG_NUMS 0x0002
 
 #define YAXIS_REG_ADDR 0x0002
 #define YAXIS_REG_NUMS 0x0002
 
 #define XYAXIS_REG_ADDR 0x0001
 #define XYAXIS_REG_NUMS 0x0004
 
 #define ZERO_REG_ADDR 0x000B
 #define ZERO_REG_NUMS 0x0001
 
 
/* USER CODE END Define */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */
 uint8_t test_string[]="hello world!\r\n";

/* USER CODE END Macro */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
TaskHandle_t ModbusProcess_Handler;
TaskHandle_t MBMasterCmd_Handler;

QueueHandle_t MBReadCmdQueue;
QueueHandle_t MBWriteCmdQueue;

uint8_t test_flags = false;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
void MBMasterCmdTask(void const * argument);

/* USER CODE END PFP */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */
extern UART_HandleTypeDef huart3;

/* USER CODE END ExternalFunctions */

/* Private functions Code ----------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void ModBusProcessTask(void const * argument)
{
	eMBMasterInit(MB_RTU, 0x01, 9600, MB_PAR_NONE);
	eMBMasterEnable();
	
	for(;;) 
    {
		eMBMasterPoll();
	}
}


/* USER CODE END 0 */


/* USER CODE BEGIN 1 */

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void MBMasterCmdTask(void const * argument)
{
	eMBMasterReqErrCode ret;
    eMBopt MB_cmd;
    uint16_t regaddr,regdata;
    
    MBReadCmdQueue = xQueueCreate(1,sizeof(uint8_t));
    MBWriteCmdQueue = xQueueCreate(1,sizeof(uint8_t));
    
	for(;;) 
    {	
        if(xQueueReceive(MBReadCmdQueue,&MB_cmd,1) == pdTRUE)
        {
            //read holdingregister	0x03
            ret = eMBMasterReqReadHoldingRegister(SLAVER_ID, XYAXIS_REG_ADDR, XYAXIS_REG_NUMS, 500);
            if(ret == MB_MRE_NO_ERR) 
            {
                
//                XVal.usVal[0] = Master_station.usMRegHoldBuf[SLAVER_ID-1][regaddr+0];
//                XVal.usVal[1] = Master_station.usMRegHoldBuf[SLAVER_ID-1][regaddr+1];
//                
//                YVal.usVal[0] = Master_station.usMRegHoldBuf[SLAVER_ID-1][regaddr+2];
//                YVal.usVal[1] = Master_station.usMRegHoldBuf[SLAVER_ID-1][regaddr+3];
            }
        }
            
        if(xQueueReceive(MBWriteCmdQueue,&MB_cmd,1) == pdTRUE)
        {
            switch(MB_cmd)
            {
                case MB_ZeroWrite:
                    regaddr = ZERO_REG_ADDR;
                    regdata = 0x0001;
                    break;
                
                default:
                    break;
            }
            
            //write holdingregister	0x06
            ret = eMBMasterReqWriteHoldingRegister(SLAVER_ID, regaddr, regdata, 500);
            if(ret == MB_MRE_NO_ERR) 
            {
                ;
            }
        }
		vTaskDelay(500);
	}
}

/* USER CODE END 1 */

/***************************** END OF FILE ************************************/

