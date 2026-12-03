/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          :  MD5.c
  * Description        :  md5加密文件，标准：md5 32
  *
	NAME：参数模型名称。
	WIDTH：宽度，即CRC比特数。
	POLY：生成项的简写，以16进制表示。例如：CRC-32即是0x04C11DB7，忽略了最高位的"1"，即完整的生    成  项是0x104C11DB7。
	INIT：这是算法开始时寄存器（crc）的初始化预置值，十六进制表示。
	REFIN：待测数据的每个字节是否按位反转，True或False。
	REFOUT：在计算后之后，异或输出之前，整个数据是否按位反转，True或False。
	XOROUT：计算结果与此参数异或后得到最终的CRC值。
	Alias：别名及其应用范围。
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>

#include "crc.h"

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
/*******************************************************************************
* 函数名称:     InvertUint8
* 函数功能:     将uint8类型的数字进行bit全部反转
* 函数入口:     dBuf    [out]   待反转的值
				srcBuf  [in]    反转后的值
* 函数返回:     计算CRC的结果
********************************************************************************/
static void InvertUint8(unsigned char *dBuf, unsigned char *srcBuf)
{
	int i;
	unsigned char tmp[4] = {0};
	tmp[0] = 0;
	for (i = 0; i < 8; i++)
	{
		if (srcBuf[0] & (1 << i))
			tmp[0] |= 1 << (7 - i);
	}
	dBuf[0] = tmp[0];
}

/*
*********************************************************************************
* 函数名称:     InvertUint16
* 函数功能:     将uint16类型的数字进行bit全部反转
* 函数入口:     dBuf    [out]   待反转的值
				srcBuf  [in]    反转后的值
* 函数返回:        计算CRC的结果
**********************************************************************************/
static void InvertUint16(unsigned short *dBuf, unsigned short *srcBuf)
{
	int i;
	unsigned short tmp[4];
	tmp[0] = 0;
	for (i = 0; i < 16; i++)
	{
		if (srcBuf[0] & (1 << i))
			tmp[0] |= 1 << (15 - i);
	}
	dBuf[0] = tmp[0];
}

/**************************************************************************
 * Name:    CRC-16/CCITT        x16+x12+x5+1
 * Width:	16
 * Poly:    0x1021
 * Init:    0x0000
 * Refin:   True
 * Refout:  True
 * Xorout:  0x0000
 * Alias:   CRC-CCITT,CRC-16/CCITT-TRUE,CRC-16/KERMIT
//这里为了效率，我们不需要将所有Refin和refout为true的输入输出数据移位转换
//只需要将poly二项式转换后，运算时将左移变为右移
 *****************************************************************************/
unsigned short CRC16_CCITT(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x1021;
	unsigned char wChar = 0;

#if 0	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);

#else

	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin);
}

/****************************Info**********************************************
 * Name:    CRC-16/CCITT-FALSE   x16+x12+x5+1
 * Width:	16
 * Poly:    0x1021
 * Init:    0xFFFF
 * Refin:   False
 * Refout:  False
 * Xorout:  0x0000
 * Note:
 *****************************************************************************/
unsigned short CRC16_CCITT_FALSE(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0xFFFF;
	unsigned short wCPoly = 0x1021;

	while (datalen--)
	{
		wCRCin ^= *(data++) << 8;
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	return (wCRCin);
}

/**************************************************************************
 * Name:    CRC-16/XMODEM       x16+x12+x5+1
 * Width:	16
 * Poly:    0x1021
 * Init:    0x0000
 * Refin:   False
 * Refout:  False
 * Xorout:  0x0000
 * Alias:   CRC-16/ZMODEM,CRC-16/ACORN
 *****************************************************************************/
unsigned short CRC16_XMODEM(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x1021;

	while (datalen--)
	{
		wCRCin ^= (*(data++) << 8);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	return (wCRCin);
}

/**************************************************************************
 * Name:    CRC-16/X25          x16+x12+x5+1
 * Width:	16
 * Poly:    0x1021
 * Init:    0xFFFF
 * Refin:   True
 * Refout:  True
 * Xorout:  0XFFFF
 * Note:
 *****************************************************************************/
unsigned short CRC16_X25(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0xFFFF;
	unsigned short wCPoly = 0x1021;

#if 0 
	unsigned char wChar = 0;
 
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);

#else
	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin ^ 0xFFFF);
}

/**************************************************************************
 * Name:    CRC-16/MODBUS       x16+x15+x2+1
 * Width:	16
 * Poly:    0x8005
 * Init:    0xFFFF
 * Refin:   True
 * Refout:  True
 * Xorout:  0x0000
 * Note:
 *****************************************************************************/
unsigned short CRC16_MODBUS(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0xFFFF;
	unsigned short wCPoly = 0x8005;
#if 0 
	unsigned char wChar = 0;
	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);

#else
	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin);
}

/****************************Info**********************************************
 * Name:    CRC-16/IBM          x16+x15+x2+1
 * Width:	16
 * Poly:    0x8005
 * Init:    0x0000
 * Refin:   True
 * Refout:  True
 * Xorout:  0x0000
 * Alias:   CRC-16,CRC-16/ARC,CRC-16/LHA
 *****************************************************************************/
unsigned short CRC16_IBM(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x8005;
#if 0
	unsigned char wChar = 0;
	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);

#else

	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin);
}

/****************************Info**********************************************
 * Name:    CRC-16/MAXIM        x16+x15+x2+1
 * Width:	16
 * Poly:    0x8005
 * Init:    0x0000
 * Refin:   True
 * Refout:  True
 * Xorout:  0xFFFF
 * Note:
 *****************************************************************************/
unsigned short CRC16_MAXIM(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x8005;
#if 0
	unsigned char wChar = 0;
	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);

#else

	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin ^ 0xFFFF);
}

/****************************Info**********************************************
 * Name:    CRC-16/USB          x16+x15+x2+1
 * Width:	16
 * Poly:    0x8005
 * Init:    0xFFFF
 * Refin:   True
 * Refout:  True
 * Xorout:  0xFFFF
 * Note:
 *****************************************************************************/
unsigned short CRC16_USB(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0xFFFF;
	unsigned short wCPoly = 0x8005;
#if 0
	unsigned char wChar = 0;
	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin,&wCRCin);
#else
	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = wCRCin >> 1;
		}
	}
#endif
	return (wCRCin ^ 0xFFFF);
}

/****************************Info**********************************************
 * Name:    CRC-16/DNP          x16+x13+x12+x11+x10+x8+x6+x5+x2+1
 * Width:	16
 * Poly:    0x3D65
 * Init:    0x0000
 * Refin:   True
 * Refout:  True
 * Xorout:  0xFFFF
 * Use:     M-Bus,ect.
 *****************************************************************************/
unsigned short CRC16_DNP(unsigned char *data, unsigned int datalen)
{
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x3D65;
#if 0
	unsigned char wChar = 0;
	
	while (datalen--) 	
	{
		wChar = *(data++);
		InvertUint8(&wChar,&wChar);
		wCRCin ^= (wChar << 8);
		for(int i = 0;i < 8;i++)
		{
			if(wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
    
	InvertUint16(&wCRCin,&wCRCin);

#else

	InvertUint16(&wCPoly, &wCPoly);
	while (datalen--)
	{
		wCRCin ^= *(data++);
		for (int i = 0; i < 8; i++)
		{
			if (wCRCin & 0x01)
				wCRCin = (wCRCin >> 1) ^ wCPoly;
			else
				wCRCin = (wCRCin >> 1);
		}
	}
#endif
	return (wCRCin ^ 0xFFFF);
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
unsigned short calculate_crc16(unsigned short wCRCin, unsigned short wCPoly, unsigned short wResultXOR, bool input_invert, bool ouput_invert, const char *puchMsg, int usDataLen)
{
    unsigned short temp_short;
	unsigned char wChar = 0;
    unsigned char temp_char;
    int i;
    
	while (usDataLen--)
	{
		wChar = *(puchMsg++);
		if (input_invert)
		{
			temp_char = wChar;
			wChar = 0;
			for (i = 0; i < 8; ++i)
			{
				if (temp_char & 0x01)
					wChar |= 0x01 << (7 - i);
				temp_char >>= 1;
			}
		}
		wCRCin ^= (wChar << 8);
		for (i = 0; i < 8; i++)
		{
			if (wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}

	if (ouput_invert)
	{
	    temp_short = wCRCin;
		wCRCin = 0;
		for (i = 0; i < 16; ++i)
		{
			if (temp_short & 0x01)
				wCRCin |= 0x01 << (15 - i);
			temp_short >>= 1;
		}
	}
	return (wCRCin ^ wResultXOR);
}

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
