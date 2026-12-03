/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          :  base64.c
 * Description        :
 * Base64编码过程：
 * (1). 将原数据每三个字节作为一组，一共是24个二进制位；
 * (2). 将这24个二进制位分为四组，每个组有6个二进制；
 * (3). 在每组前面加两个00扩展成32个二进制位，即四个字节；
 * (4). 根据Base64索引表，得到扩展后的每个字节对应的符号
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>

/* USER CODE BEGIN Includes */
#include "base64.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
static const char *base64_table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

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
 * @brief base64_encode     base64编码
 * @param indata            需编码的数据
 * @param inlen             需编码的数据大小
 * @param outdata           编码后输出的数据
 * @param outlen            编码后输出的数据大小
 * @return  int             0：成功;-1：无效参数
 */
int base64_encode(const unsigned char *indata, int inlen, unsigned char *outdata, int *outlen)
{
    int i, j;
    unsigned char num;

    if ((indata == NULL || inlen <= 0) || (outdata == NULL && outlen == NULL))
    {
        return -1;
    }

    num = inlen % 3;

    // 编码，3个字节一组，若数据总长度不是3的倍数，则跳过最后的 num 个字节数据
    for (i = 0, j = 0; i < inlen - num; i += 3, j += 4)
    {
        outdata[j] = base64_table[indata[i] >> 2];
        outdata[j + 1] = base64_table[((indata[i] & 0x03) << 4) | (indata[i + 1] >> 4)];
        outdata[j + 2] = base64_table[((indata[i + 1] & 0x0F) << 2) | (indata[i + 2] >> 6)];
        outdata[j + 3] = base64_table[indata[i + 2] & 0x3F];
    }

    // 继续处理最后的 num 个字节的数据
    if (num == 1) // 余数为1，需补齐两个字节'='
    {
        outdata[j] = base64_table[indata[inlen - 1] >> 2];
        outdata[j + 1] = base64_table[(indata[inlen - 1] & 0x03) << 4];
        outdata[j + 2] = '=';
        outdata[j + 3] = '=';
    }
    else if (num == 2) // 余数为2，需补齐一个字节'='
    {
        outdata[j] = base64_table[indata[inlen - 2] >> 2];
        outdata[j + 1] = base64_table[((indata[inlen - 2] & 0x03) << 4) | (indata[inlen - 1] >> 4)];
        outdata[j + 2] = base64_table[(indata[inlen - 1] & 0x0F) << 2];
        outdata[j + 3] = '=';
    }

    *outlen = (inlen + (num == 0 ? 0 : 3 - num)) * 4 / 3; // 编码后的长度
    return 0;
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/**
 * @brief base64_decode     base64解码
 * @param indata            需解码的数据
 * @param inlen             需解码的数据大小
 * @param outdata           解码后输出的数据
 * @param outlen            解码后输出的数据大小
 * @return  int             0：成功;-1：无效参数
 * 注意：解码的数据的大小必须大于4，且是4的倍数
 */
int base64_decode(const unsigned char *indata, int inlen, unsigned char *outdata, int *outlen)
{
    int i, j;
    unsigned char base64_decode_table[128] = {0};

    if (indata == NULL || inlen <= 0 || (outdata == NULL && outlen == NULL))
    {
        return -1;
    }

    // 需要解码的数据长度不是4的倍数  //inlen < 4
    if (inlen < 4 || inlen % 4 != 0)
    {
        return -1;
    }

    // 获取解码表
    for (i = 0; i < 64; i++)
    {
        base64_decode_table[base64_table[i]] = i;
    }

    // 计算解码后的字符串长度
    int len = inlen / 4 * 3;
    if (indata[inlen - 1] == '=')
    {
        len--;
    }
    if (indata[inlen - 2] == '=')
    {
        len--;
    }

    for (i = 0, j = 0; i < inlen; i += 4, j += 3)
    {
        outdata[j] = (base64_decode_table[(unsigned char)indata[i]] << 2) | (base64_decode_table[(unsigned char)indata[i + 1]] >> 4);
        outdata[j + 1] = (base64_decode_table[(unsigned char)indata[i + 1]] << 4) | (base64_decode_table[(unsigned char)indata[i + 2]] >> 2);
        outdata[j + 2] = (base64_decode_table[(unsigned char)indata[i + 2]] << 6) | (base64_decode_table[(unsigned char)indata[i + 3]]);
    }

    *outlen = len;

    return 0;
}

/* USER CODE END 1 */

/********************************** END OF FILE ********************/
