
/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : hexstr.c
* @brief          :
******************************************************************************
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "hexstr.h"
#include <ctype.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define OFFSET 0x07 // 位置偏移(0x07:大写,0x27:小写)
    
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*********************************************************
Name: ByteToHexStr
Funtion: 十六进制数转换为字符串
Input: source:待转换十六进制数据;dest:转换完成字符串数据;sourceLen;待转换数据长度
Output:
Date:
Author: ouyang
Other: 转化为小写
*********************************************************/
int ByteToHexStr(const unsigned char *indata, char *outdata, int inlen)
{
    unsigned short i, j;
    unsigned char highByte, lowByte;

    if (indata == NULL || inlen <= 0 || outdata == NULL)
    {
        return -1;
    }

    for (i = 0, j = 0; i < inlen; i++, j += 2)
    {
        highByte = indata[i] >> 4;  // 取高四位
        lowByte = indata[i] & 0x0f; // 取低四位

        highByte += 0x30;
        if (highByte > 0x39)
            outdata[j] = highByte + OFFSET;
        else
            outdata[j] = highByte;

        lowByte += 0x30;
        if (lowByte > 0x39)
            outdata[j + 1] = lowByte + OFFSET;
        else
            outdata[j + 1] = lowByte;
    }
    
    return j;
}

/*********************************************************
Name: HexStrToByte
Funtion: 字符串转换为十六进制数据
Input: indata:待转换字符串数据;inlen;待转换数据长度;
       outdata:转换完成十六进制数据;outlen;转换完成数据长度;
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int HexStrToByte(const char *indata, unsigned char *outdata, int inlen)
{
    unsigned short i, j;
    unsigned char highByte, lowByte;
    char offsetpos = 0x30 + OFFSET;
    
    if (indata == NULL || inlen <= 0 || outdata == NULL )
    {
        return -1;
    }

    for (i = 0, j = 0; i < inlen; i += 2, j++)
    {
        highByte = toupper(indata[i]);
        lowByte = toupper(indata[i + 1]);

        if (highByte > 0x39)
            highByte -= offsetpos;
        else
            highByte -= 0x30;

        if (lowByte > 0x39)
            lowByte -= offsetpos;
        else
            lowByte -= 0x30;

        outdata[j] = (highByte << 4) | lowByte;
    }
    
    return j;
}

/* USER CODE END 0 */

/************************** END OF FILE ************************************/
