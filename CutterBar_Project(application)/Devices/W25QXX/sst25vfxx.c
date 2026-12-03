/* USER CODE BEGIN Header */
/**
	******************************************************************************
	* File Name          :  w25qxx.h flash chip read and write
	* Description        :  w25qxx flash chip read and write
	*                      
	******************************************************************************
	*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sst25vfxx.h" 
#include "spi.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 
/* USER CODE END Define */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */
#define FLASH_SPI hspi3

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
Funtion: 读取芯片ID
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
//0XEF13,表示芯片型号为W25Q80  
//0XEF14,表示芯片型号为W25Q16    
//0XEF15,表示芯片型号为W25Q32  
//0XEF16,表示芯片型号为W25Q64 
//0XEF17,表示芯片型号为W25Q128 	 
*********************************************************/
uint16_t SST25VF_ReadID(uint8_t* tmp_id)
{
	uint8_t tmpdat[4]={0};

	tmpdat[0] = FLASH_DeviceID;

	SST25VF_CS(0);	
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,4,100);  
	HAL_SPI_Receive(&FLASH_SPI,tmp_id,2,100);
	SST25VF_CS(1);

	return true;
} 

/*********************************************************
Name:  
Funtion: 读取芯片制造商ID
Input:  
Output:  
Date:  
Author:  ouyang
Other:  	 
*********************************************************/
void SST25VF_ManufacturerID(uint8_t* tmp_id)
{
	uint8_t tmpdat[4]={0};
	
	tmpdat[0] = FLASH_JedecID;
	tmpdat[3] = 0x01;
    
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,4,100);  
	HAL_SPI_Receive(&FLASH_SPI,tmp_id,2,100);
	SST25VF_CS(1);
} 
/*********************************************************
Name:  
Funtion: 读取芯片ID
Input:  
Output:  
Date:  
Author:  ouyang
Other:  	 
*********************************************************/
void SST25VF_UniqueID(uint8_t* tmp_id)
{
	uint8_t tmpdat[5]={0};
		
	tmpdat[0] = W25X_UniqueNumberID;
	tmpdat[1] = 0x5a;
	tmpdat[2] = 0x5a;
	tmpdat[3] = 0x5a;
	tmpdat[4] = 0x5a;
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,5,100);  
	HAL_SPI_Receive(&FLASH_SPI,tmp_id,8,100);
	SST25VF_CS(1);
	
} 

/*********************************************************
Name:  
Funtion: 读取W25QXX的状态寄存器
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
//BIT7  6   5   4   3   2   1   0
//SPR   RV  TB BP2 BP1 BP0 WEL BUSY
//SPR:默认0,状态寄存器保护位,配合WP使用
//TB,BP2,BP1,BP0:FLASH区域写保护设置
//WEL:写使能锁定
//BUSY:忙标记位(1,忙;0,空闲)
//默认:0x00
*********************************************************/
uint8_t SST25VF_ReadSR(void)   
{  
	uint8_t tmpdat = 0;
	uint8_t tmpcmd = W25X_ReadStatusReg; //0x05 
	
	SST25VF_CS(0);
	HAL_SPI_TransmitReceive(&FLASH_SPI,&tmpcmd,&tmpdat,1,100);
	SST25VF_CS(1);
	return tmpdat;   
} 

/*********************************************************
Name:  
Funtion: 写W25QXX状态寄存器
Input:  
Output:  
Date:  
Author:  ouyang
Other:  只有SPR,TB,BP2,BP1,BP0(bit 7,5,4,3,2)可以写!!!
*********************************************************/
void SST25VF_Write_SR(uint8_t sr)   
{  
	uint8_t tmpdat[2]={0};
	
	tmpdat[0] = FLASH_WriteStatusReg;  
	
    SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,1,100);
	SST25VF_CS(1); 
    
    tmpdat[0] = FLASH_WriteStatusReg;  
	tmpdat[1] = sr;
    
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,2,100);
	SST25VF_CS(1);    
    SST25VF_Wait_Busy();
    
}   
	 
/*********************************************************
Name:  
Funtion: W25QXX写使能
Input:  
Output:  
Date:  
Author:  ouyang
Other:  将WEL置位
*********************************************************/
void SST25VF_Write_Enable(void)   
{
	uint8_t tmpdat=W25X_WriteEnable;

	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,&tmpdat,1,100);  
	SST25VF_CS(1);
} 
 
/*********************************************************
Name:  
Funtion: W25QXX写禁止
Input:  
Output:  
Date:  
Author:  ouyang
Other:  将WEL清零
*********************************************************/
void SST25VF_Write_Disable(void)   
{    
	uint8_t tmpdat = W25X_WriteDisable;

	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,&tmpdat,1,100); 
	SST25VF_CS(1);
}

/*********************************************************
Name:  
Funtion: 擦除整个芯片
Input:  
Output:  
Date:  
Author:  ouyang
Other:  等待时间超长...
*********************************************************/
void SST25VF_Erase_Chip(void)   
{       
	uint8_t tmpdat = W25X_ChipErase;

	SST25VF_Write_Enable();  //SET WEL 
	SST25VF_Wait_Busy();
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,&tmpdat,1,100);
	SST25VF_CS(1);
	
	SST25VF_Wait_Busy(); //等待芯片擦除结束
}   

/*********************************************************
Name:  
Funtion: 擦除一个扇区
Input:  Dst_Addr:扇区首地址 根据实际容量设置
Output:  
Date:  
Author:  ouyang
Other:  擦除一个扇区的最少时间:150ms
*********************************************************/
void SST25VF_Erase_Sector(uint32_t Dest_Addr)   
{  
	uint8_t tmpdat[4]={0};  
	
	tmpdat[0] = W25X_SectorErase;
	tmpdat[1] = Dest_Addr>>16;
	tmpdat[2] = Dest_Addr>>8;
	tmpdat[3] = Dest_Addr;  
	
	SST25VF_Write_Enable();  //SET WEL 	
	SST25VF_Wait_Busy();  
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,4,100);  //send the command 
	SST25VF_CS(1);
	SST25VF_Wait_Busy(); //等待擦除完成   
}  

/*********************************************************
Name:  
Funtion: 等待空闲
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void SST25VF_Wait_Busy(void)   
{   
	while((SST25VF_ReadSR()&0x01) == 0x01)// 等待BUSY位清空
	{
		FLASH_DELAY(1);
	}
}  

/*********************************************************
Name:  
Funtion: 进入掉电模式
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void SST25VF_PowerDown(void)   
{ 
	uint8_t tmpdat = W25X_PowerDown;
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,&tmpdat,1,100); //
	SST25VF_CS(1);
	FLASH_DELAY(3); //wait reset
}   

/*********************************************************
Name:  
Funtion: 唤醒
Input:  
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void SST25VF_Wakeup(void)   
{  
	uint8_t tmpdat = W25X_ReleasePowerDown; //  send W25X_PowerDown command 0xAB  
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,&tmpdat,1,100);
	SST25VF_CS(1); 	      
	FLASH_DELAY(3); //wait reset
}  

/*********************************************************
Name:  
Funtion: 读取SPI FLASH;在指定地址开始读取指定长度的数据
Input:  pBuffer:数据存储区;
				ReadAddr:开始读取的地址(24bit);
				len:要读取的字节数(最大65535)
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void SST25VF_Read(uint32_t ReadAddr,uint8_t* pBuffer,uint16_t len)   
{ 
	uint8_t tmpdat[4]={0};
 
	tmpdat[0] = FLASH_ReadData;
	tmpdat[1] = ReadAddr>>16;
	tmpdat[2] = ReadAddr>>8;
	tmpdat[3] = ReadAddr;
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,4,100);  //send the command
	HAL_SPI_Receive(&FLASH_SPI,pBuffer,len,100);  //recvice the data
	SST25VF_CS(1);
}  

/*********************************************************
Name:  
Funtion: SPI在一页(0~65535)内写入少于256个字节的数据
Input:  pBuffer:数据存储区;
				WriteAddr:开始写入的地址(24bit)
				len:要写入的字节数(最大256),该数不应该超过该页的剩余字节数!!!	
Output:  
Date:  
Author:  ouyang
Other:  
*********************************************************/
void SST25VF_Write_Page(uint32_t WriteAddr, uint8_t* pBuffer, uint16_t len)
{
	uint8_t tmpdat[4]={0};
 
	tmpdat[0] = W25X_PageProgram;
	tmpdat[1] = WriteAddr>>16;
	tmpdat[2] = WriteAddr>>8;
	tmpdat[3] = WriteAddr;
		
	SST25VF_Write_Enable();  //SET WEL  
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,4,100);  //send the command
	HAL_SPI_Transmit(&FLASH_SPI,pBuffer,len,100); //send the data
	SST25VF_CS(1);
	SST25VF_Wait_Busy(); //wait the end 
} 

/*********************************************************
Name:  SST25VF_Write_Byte
Funtion: 写SPI FLASH 
Input:  pBuffer:数据存储区; WriteAddr:开始写入的地址(24bit);
Output:  
Date:  
Author:  ouyang
Other:  必须确保所写的地址范围内的数据全部为0XFF,否则在非0XFF处写入的数据将失败!
				在指定地址开始写入指定长度的数据,但是要确保地址不越界!
				具有自动换页功能; 
*********************************************************/
void SST25VF_Write_Byte(uint32_t WriteAddr, uint8_t pBuffer)   
{
    uint8_t tmpdat[5]={0};
 
	tmpdat[0] = FLASH_ByteProgram;
	tmpdat[1] = WriteAddr>>16;
	tmpdat[2] = WriteAddr>>8;
	tmpdat[3] = WriteAddr;
    tmpdat[4] = pBuffer;
		
	SST25VF_Write_Enable();  //SET WEL  
	
	SST25VF_CS(0);
	HAL_SPI_Transmit(&FLASH_SPI,tmpdat,5,100);  //send the data
	SST25VF_CS(1);
    
	SST25VF_Wait_Busy(); //wait the end  
} 

/*********************************************************
Name:  
Funtion: 写SPI FLASH 
Input:  pBuffer:数据存储区;
				WriteAddr:开始写入的地址(24bit);
				len:要写入的字节数(最大65535)
Output:  
Date:  
Author:  ouyang
Other:  必须确保所写的地址范围内的数据全部为0XFF,否则在非0XFF处写入的数据将失败!
				在指定地址开始写入指定长度的数据,但是要确保地址不越界!
				具有自动换页功能; 
*********************************************************/
void SST25VF_Write(uint32_t WriteAddr, uint8_t* pBuffer,uint16_t len)   
{
	uint16_t pageremain;	 
	
	pageremain = FLASH_PAGE_MAX - WriteAddr%FLASH_PAGE_MAX; //单页剩余的字节数	
	
	if(len <= pageremain)
	{
		pageremain = len;//不大于256个字节
	}
	
	while(1)
	{
		SST25VF_Write_Page(WriteAddr,pBuffer,pageremain);  //write the data 
		if(len == pageremain)
		{
			break;//写入结束了
		}
		else
		{
			pBuffer += pageremain;
			WriteAddr += pageremain;	
			len -= pageremain; //减去已经写入了的字节数
			
			if(len > FLASH_PAGE_MAX)
			{
				pageremain = FLASH_PAGE_MAX; //一次可以写入256个字节
			}
			else
			{
				pageremain = len; 	  //不够256个字节了
			}
		}
	}   
} 

/*********************************************************
Name:  
Funtion: 重写SPI FLASH
Input:  pBuffer:数据存储区
				WriteAddr:开始写入的地址(24bit)						
				NumByteToWrite:要写入的字节数(最大65535) 
Output:  
Date:  
Author:  ouyang
Other:  在指定地址开始写入指定长度的数据
*********************************************************/
void SST25VF_Rewrite(uint32_t WriteAddr, uint8_t* pBuffer,uint16_t len)   
{ 
	uint32_t sec_pos;
	uint16_t sec_offest,sec_remain,i;  
	
	sec_pos = (WriteAddr/FLASH_SECTOR_MAX)*FLASH_SECTOR_MAX;	//扇区首地址  
	sec_offest = WriteAddr%FLASH_SECTOR_MAX;	//扇区内偏移地址
	
	sec_remain = FLASH_SECTOR_MAX - sec_offest;//扇区剩余空间大小  
	
	if(len <= sec_remain)	//不大于4096个字节
	{
		sec_remain = len;  
	}
	
	while(1) 
	{	
		SST25VF_Read(sec_pos, SST25VF_Buff, FLASH_SECTOR_MAX);//读出整个扇区的内容
		
		for(i=0;i<sec_remain;i++)//校验数据(是否需要擦除)
		{
			if(SST25VF_Buff[sec_offest+i] != 0XFF)
			{
				break;//需要擦除  	  
			}
		}
		
		if(i<sec_remain)//需要擦除
		{
			SST25VF_Erase_Sector(sec_pos);//擦除这个扇区
			for(i=0;i<sec_remain;i++)  //复制
			{
				SST25VF_Buff[sec_offest+i] = pBuffer[i];	  
			}
			SST25VF_Write(sec_pos, SST25VF_Buff, FLASH_SECTOR_MAX);  //写入整个扇区  
			
		}
		else  //不需要擦除扇区
		{
			SST25VF_Write(WriteAddr, pBuffer, sec_remain);  //直接写入扇区剩余区间.
		}
		
		if(len == sec_remain)
		{
			break;//写入完成
		}
		else  //未结束
		{
			sec_pos+=FLASH_SECTOR_MAX;//扇区首地址移动到下一个扇区
			sec_offest =0;//偏移位置为0 	 

			pBuffer+=sec_remain;  //指针偏移
			WriteAddr+=sec_remain;//写地址偏移	   
			len-=sec_remain;		//字节数递减
			
			if(len > FLASH_SECTOR_MAX)
			{
				sec_remain = FLASH_SECTOR_MAX;	//下一个扇区还是写不完
			}
			else
			{
				sec_remain = len;  //下一个扇区可以写完了
			}
		}	 
	}	 
}
 
/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
