
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_can.h"

#include "fdcan.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CanDataMaxLen 500

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
FDCAN_RxHeaderTypeDef FDCAN_Rx;
FDCAN_TxHeaderTypeDef FDCAN_Tx;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/******************************************************************************
function:	Configuration filter
parameter:
    hfdcan  :   FDCAN_HandleTypeDef Pointer type
******************************************************************************/
uint8_t FDCAN_Mode_Init(FDCAN_HandleTypeDef *hfdcan)
{
    FDCAN_FilterTypeDef FDCAN1_RXFilter;
	
    FDCAN1_RXFilter.IdType=FDCAN_STANDARD_ID;
    FDCAN1_RXFilter.FilterIndex=0;
    FDCAN1_RXFilter.FilterType=FDCAN_FILTER_MASK;
    FDCAN1_RXFilter.FilterConfig=FDCAN_FILTER_TO_RXFIFO0;
    FDCAN1_RXFilter.FilterID1=0x0000;
    FDCAN1_RXFilter.FilterID2=0x0000;
    if(HAL_FDCAN_ConfigFilter(hfdcan,&FDCAN1_RXFilter)!=HAL_OK) return 1;
    HAL_FDCAN_Start(hfdcan);
    return 0;
}


/******************************************************************************
function:	Send a frame of data
parameter:
		hfdcan  :   DCAN_HandleTypeDef Pointer type
		data		:		Data pointer sent
		len			:		FDCAN_DLC_BYTES_0~FDCAN_DLC_BYTES_8
******************************************************************************/
uint8_t FDCAN_Send_Msg(FDCAN_HandleTypeDef *hfdcan, uint8_t* data, uint32_t len)
{	
    FDCAN_Tx.Identifier=0x12;
    FDCAN_Tx.IdType=FDCAN_STANDARD_ID;
    FDCAN_Tx.TxFrameType=FDCAN_DATA_FRAME;
    FDCAN_Tx.DataLength=len;
    FDCAN_Tx.ErrorStateIndicator=FDCAN_ESI_ACTIVE;
    FDCAN_Tx.BitRateSwitch=FDCAN_BRS_OFF;
    FDCAN_Tx.FDFormat=FDCAN_CLASSIC_CAN;
    FDCAN_Tx.TxEventFifoControl=FDCAN_NO_TX_EVENTS;
    FDCAN_Tx.MessageMarker=0;

    if(HAL_FDCAN_AddMessageToTxFifoQ(hfdcan,&FDCAN_Tx,data)!=HAL_OK) return 1;
    return 0;	
}


/******************************************************************************
function:	Receive one frame of data
parameter:
		hfdcan  :   DCAN_HandleTypeDef Pointer type
		data		:		Store data pointer
******************************************************************************/
uint8_t FDCAN_Receive_Msg(FDCAN_HandleTypeDef *hfdcan, uint8_t *buf)
{
	if(HAL_FDCAN_GetRxMessage(hfdcan,FDCAN_RX_FIFO0,&FDCAN_Rx,buf)!=HAL_OK){
		return 1;
	}
	return 0;
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/*********************************************************
Name: Can_Rec_Deal
Funtion: CAN 总线数据接收处理
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void Can_Recv_Deal(Rec_Data_Type* rec_data)  
{
    
}

/*********************************************************
Name: Can_Send_Deal
Funtion: CAN总线发送指令
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void Can_Send_Deal(CAN_HandleTypeDef *hcan, uint32_t id, Send_Data_Type *CanTxdat)
{
  
}


/* USER CODE END 1 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/

