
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
#include "datasave.h"

#include "ctrl_qspi.h"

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
Author: ouyang
Other: 
*********************************************************/
int read_para_data(uint32_t Addr, void *pbuf, uint32_t len)
{
    uint8_t ret = 0;
    
    ret = BSP_QSPI_Read(pbuf,Addr,len);
    if(ret == QSPI_OK)
        return true;
    else
        return false;
}
/*********************************************************
Name: write_para_data
Funtion: 写参数
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
int write_para_data(uint32_t Addr, void *pbuf, uint32_t len)
{
    uint8_t ret = 0;
    
    ret = BSP_QSPI_Write(pbuf,Addr,len);
    if(ret == QSPI_OK)
        return true;
    else
        return false;
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
Name: rewrite_para_data
Funtion: 改写数据到指定位置
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int rewrite_para_data(uint32_t Addr, void *pbuf, uint16_t len)
{
    void *tmpdat;
    uint32_t Page_Start, Page_Diff, Total_Diff;

    tmpdat = pvPortMalloc(FLASH_PAGE_SIZE_MAX);
    Total_Diff = Addr - FLASH_START_ADDR;                
    Page_Diff = Total_Diff % FLASH_PAGE_SIZE_MAX;  
    Page_Start = Total_Diff - Page_Diff + FLASH_START_ADDR; 

    BSP_QSPI_Read( (uint8_t*)tmpdat, Page_Start, FLASH_PAGE_SIZE_MAX);
    if (Page_Diff + len > FLASH_PAGE_SIZE_MAX)
    {
        vPortFree(tmpdat);
        return false;
    }
    memcpy((uint8_t *)tmpdat + Page_Diff, pbuf, len);

    
    /* Erase sector*/
    BSP_QSPI_Erase_Block(Page_Start);

    /* Sequence program. */
    BSP_QSPI_Write( (uint8_t*)tmpdat, Page_Start, FLASH_PAGE_SIZE_MAX);

    vPortFree(tmpdat);
    return true;
}

/*********************************************************
Name: Flash_Set_Byte_Buff
Funtion: 改写数据到指定位置
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int set_para_data(uint32_t Addr, uint8_t pbuf, uint16_t len)
{
    void *tmpdat;
    uint32_t Page_Start, Page_Diff, Total_Diff;

    tmpdat = pvPortMalloc(FLASH_PAGE_SIZE_MAX);
    Total_Diff = Addr - FLASH_START_ADDR;                
    Page_Diff = Total_Diff % FLASH_PAGE_SIZE_MAX;  
    Page_Start = Total_Diff - Page_Diff + FLASH_START_ADDR; 

    BSP_QSPI_Read( (uint8_t*)tmpdat, Page_Start, FLASH_PAGE_SIZE_MAX);
    if (Page_Diff + len > FLASH_PAGE_SIZE_MAX)
    {
        vPortFree(tmpdat);
        return false;
    }
    memset((uint8_t *)tmpdat + Page_Diff, pbuf, len);

    
    /* Erase sector*/
    BSP_QSPI_Erase_Block(Page_Start);

    /* Sequence program. */
    BSP_QSPI_Write( (uint8_t*)tmpdat, Page_Start, FLASH_PAGE_SIZE_MAX);

    vPortFree(tmpdat);
    return true;
}


/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
