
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
#include "ctrl_flash.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 /* Base address of the Flash sectors */
#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000) /* Base @ of Sector 0, 16 Kbytes */
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000) /* Base @ of Sector 1, 16 Kbytes */
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000) /* Base @ of Sector 2, 16 Kbytes */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 3, 16 Kbytes */
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000) /* Base @ of Sector 4, 64 Kbytes */
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000) /* Base @ of Sector 5, 128 Kbytes */
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000) /* Base @ of Sector 6, 128 Kbytes */
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000) /* Base @ of Sector 7, 128 Kbytes */
#define ADDR_FLASH_SECTOR_8     ((uint32_t)0x08080000) /* Base @ of Sector 8, 128 Kbytes */
#define ADDR_FLASH_SECTOR_9     ((uint32_t)0x080A0000) /* Base @ of Sector 9, 128 Kbytes */
#define ADDR_FLASH_SECTOR_10    ((uint32_t)0x080C0000) /* Base @ of Sector 10, 128 Kbytes */
#define ADDR_FLASH_SECTOR_11    ((uint32_t)0x080E0000) /* Base @ of Sector 11, 128 Kbytes */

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
  * @param:  
  * @retval:   
  * @note:    
 **/
uint32_t GetSector(uint32_t Address)
{
  uint32_t sector = 0;
  
  if((Address < ADDR_FLASH_SECTOR_1) && (Address >= ADDR_FLASH_SECTOR_0))
  {
    sector = FLASH_SECTOR_0;  
  }
  else if((Address < ADDR_FLASH_SECTOR_2) && (Address >= ADDR_FLASH_SECTOR_1))
  {
    sector = FLASH_SECTOR_1;  
  }
  else if((Address < ADDR_FLASH_SECTOR_3) && (Address >= ADDR_FLASH_SECTOR_2))
  {
    sector = FLASH_SECTOR_2;  
  }
  else if((Address < ADDR_FLASH_SECTOR_4) && (Address >= ADDR_FLASH_SECTOR_3))
  {
    sector = FLASH_SECTOR_3;  
  }
  else if((Address < ADDR_FLASH_SECTOR_5) && (Address >= ADDR_FLASH_SECTOR_4))
  {
    sector = FLASH_SECTOR_4;  
  }
  else if((Address < ADDR_FLASH_SECTOR_6) && (Address >= ADDR_FLASH_SECTOR_5))
  {
    sector = FLASH_SECTOR_5;  
  }
  else if((Address < ADDR_FLASH_SECTOR_7) && (Address >= ADDR_FLASH_SECTOR_6))
  {
    sector = FLASH_SECTOR_6;  
  }
  else if((Address < ADDR_FLASH_SECTOR_8) && (Address >= ADDR_FLASH_SECTOR_7))
  {
    sector = FLASH_SECTOR_7;  
  }
  else if((Address < ADDR_FLASH_SECTOR_9) && (Address >= ADDR_FLASH_SECTOR_8))
  {
    sector = FLASH_SECTOR_8;  
  }
  else if((Address < ADDR_FLASH_SECTOR_10) && (Address >= ADDR_FLASH_SECTOR_9))
  {
    sector = FLASH_SECTOR_9;  
  }
  else if((Address < ADDR_FLASH_SECTOR_11) && (Address >= ADDR_FLASH_SECTOR_10))
  {
    sector = FLASH_SECTOR_10;  
  }
  else/*(Address < FLASH_END_ADDR) && (Address >= ADDR_FLASH_SECTOR_11))*/
  {
    sector = FLASH_SECTOR_11;  
  }

  return sector;
}

/*********************************************************
Name: erase_flash
Funtion: 擦除flash
Input: Addr: 擦除地址；page_size: 擦除页数
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Erase_flash(uint32_t StartAddr, uint8_t page_size)
{
    uint32_t StartSector;
    uint8_t i;
    
    HAL_FLASH_Unlock();
  /* Get the number of the start and end sectors */
  StartSector = GetSector(StartAddr);  //获取FLASH的Sector编号
 
  /* earse FLASH */
  for (i = StartSector; i < page_size; i++)  //每次FLASH编号增加8，可参考上边FLASH Sector的定义。
  {
    /* Device voltage range supposed to be [2.7V to 3.6V], the operation will
       be done by word */ 
    FLASH_Erase_Sector(i, FLASH_VOLTAGE_RANGE_3);
  }
  HAL_FLASH_Lock();
}

/*********************************************************
Name: erase_flash
Funtion: 擦除flash
Input: Addr: 擦除地址；page_size: 擦除页数
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Erase_flash_Save(void)
{
  uint32_t PageError = 0; 
  FLASH_EraseInitTypeDef fdata={0};
    
  /* Clear pending flags (if any) */  
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP    | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |\
                         FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR| FLASH_FLAG_PGSERR); 
  
  HAL_FLASH_Unlock();
  
  fdata.TypeErase = FLASH_TYPEERASE_SECTORS;
  fdata.Banks = FLASH_BANK_1;
  fdata.Sector = FLASH_SECTOR_8;// StartAddr;
  fdata.NbSectors = 3;
  fdata.VoltageRange = FLASH_VOLTAGE_RANGE_3;

  if (HAL_FLASHEx_Erase(&fdata, &PageError) != HAL_OK)  //调用擦除函数
  {
    HAL_Delay(10);
  }
  
  HAL_FLASH_Lock();
}

/*********************************************************
Name: Eeprom_Read_Byte
Funtion: from flash get the byte data
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
uint8_t Eeprom_Read_Byte(uint32_t Addr)
{
  uint8_t *PointAttr;
  
  PointAttr = (uint8_t *)(Addr);
  return(* PointAttr);
}
/*********************************************************
Name: Eeprom_Read_Buff_Byte
Funtion: from flash get the byte data
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Read_Buff_Byte(uint32_t Addr, uint8_t *pBuff, uint16_t len)
{
  uint16_t i;

  for(i=0;i<len;i++)
  {
    pBuff[i] = *((uint8_t*)(Addr));
    Addr++;
  }
}
/*********************************************************
Name: Eeprom_Read_Word
Funtion: from flash get word data
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
uint16_t Eeprom_Read_Halfword(uint32_t Addr)
{
  uint16_t *PointAttr;
  
  PointAttr = (uint16_t *)(Addr);
  return(* PointAttr);    
}
/*********************************************************
Name: Eeprom_Read_Buff_Halfword
Funtion: from flash get data
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Read_Buff_Halfword(uint32_t Addr, uint16_t *pBuff,uint16_t len)
{
  uint16_t i;
  
  for(i=0;i<len;i++)
  {
    pBuff[i] = *((uint16_t*)(Addr));
    Addr+=2;
  }
}
/*********************************************************
Name: Eeprom_Read_Buff_Word
Funtion: from flash get data
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Read_Buff_Word(uint32_t Addr, uint32_t *pBuff,uint16_t len)
{
  uint16_t i;
  
  for(i=0;i<len;i++)
  {
    pBuff[i] = *((uint32_t*)(Addr));
    Addr+=4;
  }
}
/*********************************************************
Name: Eeprom_Write_Buff_Halfword
Funtion: 写数据到指定位置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Write_Buff_Byte(uint32_t Addr,uint8_t *data,uint16_t len)
{
  uint16_t i;

  HAL_FLASH_Unlock();

  for(i = 0; i < len; i++)
  {
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, Addr+i, data[i]);
  }
  HAL_FLASH_Lock();
}
/*********************************************************
Name: Eeprom_Write_Buff_Halfword
Funtion: 写数据到指定位置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Write_Buff_Halfword(uint32_t Addr,uint16_t *data,uint16_t len)
{
  uint16_t i;

  HAL_FLASH_Unlock();

  for(i = 0; i < len; i++)
  {
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, Addr+2*i, data[i]);
  }
  HAL_FLASH_Lock();
}
/*********************************************************
Name: Eeprom_Write_Buff_Word
Funtion: 写数据到指定位置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Write_Buff_Word(uint32_t Addr,uint32_t *data,uint16_t len)
{
  uint16_t i;

  HAL_FLASH_Unlock();

  for(i = 0; i < len; i++)
  {
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, Addr+4*i, data[i]);
  }
  HAL_FLASH_Lock();
}

/*********************************************************
Name: Eeprom_Rewrite_Data_Byte
Funtion: 改写数据到指定位置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Rewrite_Data_Byte(uint32_t Addr,uint8_t *data, uint16_t len)
{
  uint16_t i,*tmpdat;
  uint32_t  startwriteaddr=0,startwritepos=0,tmpaddr=0;
  
  tmpdat = pvPortMalloc(FLASH_PAGE_SIZE_MAX);  //申请内存
  
  tmpaddr = Addr-Flash_Start_addr; 
  startwriteaddr = tmpaddr/FLASH_PAGE_SIZE_MAX*FLASH_PAGE_SIZE_MAX+Flash_Start_addr;  //数据页开始地址
  startwritepos = Addr-startwriteaddr; //数据页写入地址
  
  Eeprom_Read_Buff_Halfword(startwriteaddr,tmpdat, FLASH_PAGE_SIZE_MAX/2);  //get the data 1024byte

  memcpy(&tmpdat[startwritepos],data,len);  //重写数据

  HAL_FLASH_Unlock();   //unlock 
  
  taskENTER_CRITICAL();
  Eeprom_Erase_flash(startwriteaddr,1); //擦除数据区
  taskEXIT_CRITICAL();  
  
  vTaskDelay(35);
  
  for(i = 0; i < FLASH_PAGE_SIZE_MAX/2; i++)
  {
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, startwriteaddr+2*i, tmpdat[i]);
  }
  HAL_FLASH_Lock();
  vPortFree(tmpdat);  //释放内存
}
/*********************************************************
Name: Eeprom_Rewrite_Data_Halfword
Funtion: 改写数据到指定位置
Input: 
Output: 
Date: 
Author: ouyang
Other: 
*********************************************************/
void Eeprom_Rewrite_Data_Halfword(uint32_t Addr,uint16_t *data, uint16_t len)
{
  uint16_t i,*tmpdat;
  uint32_t  startwriteaddr=0,startwritepos=0,tmpaddr=0;
  
  tmpdat = pvPortMalloc(FLASH_PAGE_SIZE_MAX);  //申请内存
  
  tmpaddr = Addr-Flash_Start_addr; 
  startwriteaddr = tmpaddr/FLASH_PAGE_SIZE_MAX*FLASH_PAGE_SIZE_MAX+Flash_Start_addr;  //数据页开始地址
  startwritepos = Addr-startwriteaddr; //数据页写入地址
  
  Eeprom_Read_Buff_Halfword(startwriteaddr,tmpdat, FLASH_PAGE_SIZE_MAX/2);  //get the data 1024byte

  memcpy(&tmpdat[startwritepos],data,len*2);  //重写数据

  HAL_FLASH_Unlock();   //unlock 
  
  taskENTER_CRITICAL();
  Eeprom_Erase_flash(startwriteaddr,1); //擦除数据区
  taskEXIT_CRITICAL();  
  
  vTaskDelay(35);
  
  for(i = 0; i < FLASH_PAGE_SIZE_MAX/2; i++)
  {
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, startwriteaddr+2*i, tmpdat[i]);
  }
  HAL_FLASH_Lock();
  vPortFree(tmpdat);  //释放内存
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
