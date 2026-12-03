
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
#ifndef __SST25VFXX_H__
#define __SST25VFXX_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "config.h"  
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */
#define FLASH_PAGE_MAX 256
#define FLASH_SECTOR_MAX  4096

//W25X系列/Q系列芯片型号列表
#define SST25VF020  0XBF$#  


//Command List
#define FLASH_WriteEnable      0x06 
#define FLASH_WriteDisable     0x04 

#define FLASH_ReadStatusReg    0x05 
#define FLASH_WriteStatusRegEnable   0x50
#define FLASH_WriteStatusReg   0x01

#define FLASH_ReadData         0x03 
#define FLASH_FastReadData     0x0B 
#define FLASH_FastReadDual     0x3B 

#define FLASH_ByteProgram      0x02 
#define FLASH_PageProgram      0x02 
#define FLASH_AutoAddressInc   0xAF

#define FLASH_BlockErase       0x52 
#define FLASH_SectorErase      0x20 
#define FLASH_ChipErase        0x60

#define FLASH_PowerDown        0xB9 
#define FLASH_ReleasePowerDown 0xAB 

#define FLASH_PowerDeviceID    0xAB 
#define FLASH_DeviceID         0x90 

#define FLASH_DELAY(x)  vTaskDelay(x)

#define SST25VF_CS_H HAL_GPIO_WritePin(FLASH_CS_GPIO_Port,FLASH_CS_Pin,GPIO_PIN_SET)
#define SST25VF_CS_L HAL_GPIO_WritePin(FLASH_CS_GPIO_Port,FLASH_CS_Pin,GPIO_PIN_RESET)
#define SST25VF_CS(X)  X ? SST25VF_CS_H : SST25VF_CS_L

/* USER CODE END Private defines */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
uint8_t W25QXX_Init(void);

uint16_t W25QXX_ReadID(uint8_t* tmp_id);  //读取FLASH ID
void W25QXX_UniqueID(uint8_t* tmp_id);
void W25QXX_ManufacturerID(uint8_t* tmp_id);
  
uint8_t W25QXX_ReadSR(void); //读取状态寄存器 
void SST25VF_Write_SR(uint8_t sr); //写状态寄存器

void W25QXX_Write_Enable(void); //写使能 
void W25QXX_Write_Disable(void);  //写保护

void W25QXX_Erase_Chip(void); //整片擦除
void W25QXX_Erase_Sector(uint32_t Dst_Addr); //扇区擦除
void SST25VF_Wait_Busy(void);  //等待空闲

void W25QXX_PowerDown(void);  //进入掉电模式
void W25QXX_Wakeup(void); //唤醒

void W25QXX_Write(uint32_t WriteAddr, uint8_t* pBuffer,uint16_t len);
void W25QXX_Read(uint32_t ReadAddr, uint8_t* pBuffer,uint16_t len);
void W25QXX_Rewrite(uint32_t WriteAddr, uint8_t* pBuffer,uint16_t len);

/* USER CODE END EFP */


#ifdef __cplusplus
}
#endif

#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/
