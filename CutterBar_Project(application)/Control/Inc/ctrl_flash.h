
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
#ifndef __CTRL_FLASH_H
#define __CTRL_FLASH_H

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
//internal flash address
#define Flash_Start_addr 0x08000000 //flash开始地址
#define EXEC_Start_Addr 0x08020000  //执行文件存储开始地址
#define SAVE_Start_Addr 0x08080000  //升级文件存储开始地址
#define SAVE_End_Addr 0x080E0000	//升级文件存储开始地址


/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
void Eeprom_Erase_flash_Save(void);
void Eeprom_Erase_flash(uint32_t StartAddr,uint8_t page_size);
void Eeprom_Read_Buff_Byte(uint32_t Addr, uint8_t *pBuff,uint16_t len);
void Eeprom_Read_Buff_Halfword(uint32_t Addr, uint16_t *pBuff,uint16_t len);
void Eeprom_Read_Buff_Word(uint32_t Addr, uint32_t *pBuff,uint16_t len);

void Eeprom_Write_Buff_Byte(uint32_t Addr,uint8_t *data,uint16_t len);
void Eeprom_Write_Buff_Halfword(uint32_t Addr,uint16_t *data,uint16_t len);
void Eeprom_Write_Buff_Word(uint32_t Addr,uint32_t *data,uint16_t len);
void Eeprom_Rewrite_Data_Halfword(uint32_t Addr,uint16_t *data, uint16_t len);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/

