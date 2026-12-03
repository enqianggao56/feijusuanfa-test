/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : 
* @brief          : 
******************************************************************************
*
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_usart.h"
#include "usart.h"

#include <stdbool.h>
#include <string.h>

/* USER CODE END Includes */
/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MaxLen_3072     3072
#define MaxLen_2048     2048
#define MaxLen_1024     1024
#define MaxLen_512      512
#define MaxLen_256      256
#define MaxLen_128      128

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

UartFrame_Type Comm1,Comm3,Comm6;

BaseType_t Isr_Flag;
BaseType_t Comm_Result;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*********************************************************
Name: HAL_UART_ErrorCallback
Funtion: 串口错误回调函数
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
	{
         uart_recv_cfg_dma(huart);
    }
}

/*********************************************************
Name: HAL_UART_TxCpltCallback
Funtion: 串口传输完成回调函数
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
	{
         uart_recv_cfg_dma(huart);
    }
    else if(huart->Instance == USART3)
    {
        
    }
    else if(huart->Instance == USART6)
	{
        
	}
}

/*********************************************************
Name:  HAL_UART_RxCpltCallback
Funtion: 接收中断回调函数
Input:  
Output:  
Date:  
Author:  ouyang
Other: 
*********************************************************/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    uartframe_t comm = NULL;
    
	if(huart->Instance == USART1)
	{
        comm = &Comm1;
        if(comm != NULL)
        {
            if (HAL_UART_Receive_DMA(huart,comm->recv.buffer,comm->recv.size) != HAL_OK)
            {
                Error_Handler();
            }            
        }
	}
	else if(huart->Instance == USART3)
	{
	}
    else if(huart->Instance == USART6)
	{
	}
}

/*********************************************************
Name:  HAL_UARTEx_RxEventCallback
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    uartframe_t comm = NULL;
    
	if(huart->Instance == USART1)
	{
        comm = &Comm1;
    }
    
    if(comm != NULL)
    {
        comm->recv.length += Size;
        Comm_Result = xSemaphoreGiveFromISR(comm->msg_recv, &Isr_Flag);
        if(Comm_Result == errQUEUE_FULL )
        {
            Error_Handler();
        }
    }
}

/*********************************************************
Name: HAL_UARTEx_RxIdleCallback
Funtion: 空闲中断处理函数
Input: 串口号
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void HAL_UARTEx_RxIdleCallback(UART_HandleTypeDef *huart)
{
    uartframe_t comm = NULL;
    
	if((__HAL_UART_GET_FLAG(huart,UART_FLAG_IDLE) != RESET)) 
	{
		__HAL_UART_CLEAR_IDLEFLAG(huart); 
		
        if(huart->Instance == USART1)
        {
            comm = &Comm1;
        }
        
        if(comm != NULL)
        {
            Comm_Result = xSemaphoreGiveFromISR(comm->msg_recv, &Isr_Flag);
            if(Comm_Result == errQUEUE_FULL )
            {
                Error_Handler();
            }
        }
    }
}
/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
Name: uart_recv_cfg_dma
Funtion: 串口DMA配置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void uart_recv_cfg_dma(UART_HandleTypeDef *huart)
{
    uartframe_t comm = NULL;
    
    if(huart->Instance == USART1)
    {
        comm = &Comm1;
    }
    
    if(comm != NULL)
    {
        memset(comm->recv.buffer, 0, comm->recv.size);
        comm->recv.length = 0;
        
        if(HAL_UARTEx_ReceiveToIdle_DMA(huart,comm->recv.buffer,comm->recv.size) != HAL_OK)
        {
            Error_Handler();
        }
    }
}

/*********************************************************
Name: uart_recv_cfg_it
Funtion: 接收中断配置
Input: 
Output: 
Date: 
Author:  ouyang
Other: 
*********************************************************/
void uart_recv_cfg_it(UART_HandleTypeDef *huart)
{
    uartframe_t comm = NULL;
    
    if(huart->Instance == USART1)
    {
        comm = &Comm1;
    }
    else if(huart->Instance == USART3)
    {
        comm = &Comm3;
    }
    else if(huart->Instance == USART6)
    {
        comm = &Comm6;
    }
    
    if(comm != NULL)
    {
        memset(comm->recv.buffer, 0, comm->recv.size);
        comm->recv.length = 0;
        
        if(HAL_UART_Receive_IT(huart,comm->recv.buffer,comm->recv.size) != HAL_OK)
        {
            Error_Handler();
        }
    } 
}

/*********************************************************
Name:  uart_recv_dma
Funtion: 串口接收空闲中断处理 DMA
Input:  huart：串口号；hdma_usart：DMA号；Rec_Buf：接收数据位置
Output: tmp_len:接收数据长度
Date:  
Author:  ouyang
Other: 
*********************************************************/
int uart_recv_dma(UART_HandleTypeDef *huart, void *buff,int *length)  
{
    uartframe_t comm = NULL;
	uint16_t len_count = 0;

    if(huart->Instance == USART1)
    {
        comm = &Comm1;
    }
    
    if(comm != NULL)
    {
        len_count = __HAL_DMA_GET_COUNTER(huart->hdmarx);   //获取接收数据计数
        comm->recv.length = comm->recv.size - len_count;    //计算已获取数据量
        
        if(comm->recv.length > 0)
        {
            taskENTER_CRITICAL();
            memcpy(buff,comm->recv.buffer,comm->recv.length);
            *length = comm->recv.length;
            taskEXIT_CRITICAL();
            return true;
        }
    } 
    return false;
}  

/*********************************************************
Name:  uart_recv_it
Funtion: 串口接收空闲中断处理 IT
Input:  huart：串口号；hdma_usart：DMA号；Rec_Buf：接收数据位置
Output: tmp_len:接收数据长度
Date:  
Author:  ouyang
Other: 
*********************************************************/
int uart_recv_it(UART_HandleTypeDef *huart, void *buff, int *length)  
{
    uartframe_t comm = NULL;
	uint16_t len_count;

    if(huart->Instance == USART1)
    {
        comm = &Comm1;
    }
    
    if(comm != NULL)
    {
        len_count = huart->RxXferCount;;        //获取接收数据计数
        comm->recv.length = comm->recv.size - len_count;  //计算已获取数据量
        
        if(comm->recv.length > 0)
        {
            taskENTER_CRITICAL();
            memcpy(buff,comm->recv.buffer,comm->recv.length);
            *length = comm->recv.length;
            taskEXIT_CRITICAL();
            return true;
        }
    }
    return false;
}

/*********************************************************
Name:  uart_send_dma
Funtion: 串口DMA发送处理
Input:  huart:串口号；Send_Buf：发送数据位置
Output:  TRUE: 发送成功;FALSE:发送失败 ;
Date:  
Author:  ouyang
Other: 
*********************************************************/
int uart_send_dma(UART_HandleTypeDef *huart, void *buff, int length)
{   
    uartframe_t comm = NULL;
    
	if((length > 0) &&(buff != NULL))
	{
        if(huart->Instance == USART1)
        {
            comm = &Comm1;
        }
        
        if(comm != NULL)
        {
            taskENTER_CRITICAL();
            memcpy(comm->send.buffer,buff,length);
            comm->send.length = length;
            taskEXIT_CRITICAL();
                    
            if(HAL_UART_Transmit_DMA(huart, comm->send.buffer, comm->send.length) == HAL_OK)
            {
                return true;
            }
        }
	}
    
	return false;
}
/*********************************************************
Name:  uart_send_it
Funtion: 串口IT发送处理
Input:  huart:串口号；Send_Buf：发送数据位置
Output:  TRUE: 发送成功;FALSE:发送失败 ;
Date:  
Author:  ouyang
Other: 
*********************************************************/
int uart_send_it(UART_HandleTypeDef *huart, void *buff, int length)
{
    uartframe_t comm = NULL;
        
    if((length > 0) &&(buff != NULL))
	{
        if(huart->Instance == USART1)
        {
            comm = &Comm1;
        }
        
        if(comm != NULL)
        {
            taskENTER_CRITICAL();
            memcpy(comm->send.buffer,buff,length);
            comm->send.length = length;
            taskEXIT_CRITICAL();
                    
            if(HAL_UART_Transmit_IT(huart, comm->send.buffer, comm->send.length) == HAL_OK)
            {
                return true;
            }
        }
	}
    
	return false;
}

/*********************************************************
Name:  uart_init
Funtion: 
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
********************************************************/
int uart_parameter_init(void)
{
    uartframe_t comm = NULL;
    
    /*Uart0 parameter*/
    comm = &Comm1;
    memset(&Comm1,0,sizeof(UartFrame_Type));
    comm->recv.size = MaxLen_1024;
    comm->send.size = MaxLen_1024;
	
    comm->msg_recv = xSemaphoreCreateCounting(3,0);
    comm->msg_send = xSemaphoreCreateCounting(3,0);
    
    comm->recv.buffer = pvPortMalloc(comm->recv.size);
    comm->send.buffer = pvPortMalloc(comm->send.size);
    comm->huart = &huart1;
    
    uart_recv_cfg_dma(&huart1);

    return true;
}

/* USER CODE END 0 */

/*************************** END OF FILE *********************************/

