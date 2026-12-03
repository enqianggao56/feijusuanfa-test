
/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file           : queuebuffer.c
* @brief          :
******************************************************************************
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "queuebuffer.h"
#include <string.h>
#include <stdbool.h>

#include "FreeRTOS.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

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
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int arraybuffer_init(ArrayBuffer *array, uint32_t length)
{
    array->length = 0;
    array->getpos = 0;
    array->maxlen = length;
    
    if(array->buffer != NULL)
    {
       vPortFree(array->buffer); 
    }
    
    array->buffer = pvPortMalloc(array->maxlen);
    if(array->buffer != NULL)
    {
        memset(array->buffer,0, array->maxlen);
        return true;
    }
    else
    {
        vPortFree(array->buffer);
        return false;
    }
}

/*********************************************************
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int arraybuffer_get(ArrayBuffer *array, uint8_t *msg, uint32_t len)
{
    uint32_t length;

    if (len > array->length)
    {
        length = array->length;
    }
    else
    {
        length = len;
    }
    
    if(length > 0)
    {
        memcpy(msg, array->buffer + array->getpos, length);
        array->getpos += length;
        array->length -= length; // update the length
    }
    return length;
}

/*********************************************************
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int arraybuffer_put(ArrayBuffer *array, uint8_t *msg, uint32_t len)
{
    uint32_t data_len = 0, length;

    data_len = array->maxlen - array->length;
    
    if (len > data_len)
    {
        length = data_len;
    }
    else
    {
        length = len;
    }
    
    if(length >0)
    {
        memcpy(array->buffer + array->putpos, msg, length);
        array->putpos += length;
        array->length += length; // update the length
    }
    return length;
}

/*********************************************************
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int arraybuffer_clear(ArrayBuffer *array)
{
    array->length = 0;
    array->getpos = 0;
    array->putpos = 0;
    memset(array->buffer,0, array->maxlen);
    return true;
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/*********************************************************
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int queuebuffer_init(QueueBuffer *queue, uint32_t length)
{
    queue->getpos = 0;
    queue->length = 0;
    queue->putpos = 0;
    queue->maxlen = length;
    
    if(queue->buffer != NULL)
    {
        vPortFree(queue->buffer);
    }
    queue->buffer = pvPortMalloc(queue->maxlen);
    if(queue->buffer != NULL)
    {
        memset(queue->buffer,0, queue->maxlen);
        return true;
    }
    else
    {
        vPortFree(queue->buffer);
        return false;
    }
}


/*********************************************************
Name:
Funtion: 从缓存中获取数据
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int queuebuffer_get(QueueBuffer *queue, uint8_t *msg, uint32_t len)
{
    uint32_t data_len, length;

    if (len > queue->length)
    {
        length = queue->length;
    }
    else
    {
        length = len;
    }
    
    if(length > 0)
    {
        data_len = queue->maxlen - queue->getpos; // 剩余长度

        if (length > data_len)
        {
            memcpy(msg, queue->buffer + queue->getpos, data_len);
            memcpy(msg + data_len, queue->buffer, length - data_len);

            queue->getpos = length - data_len;
        }
        else
        {
            memcpy(msg, queue->buffer + queue->getpos, length);
            queue->getpos += length; // update the position
        }
        queue->length -= length; // update the length
    }
    return length;
}

/*********************************************************
Name:
Funtion:
Input:   数据放入缓存区
Output:
Date:
Author:  ouyang
Other:
*********************************************************/
int queuebuffer_put(QueueBuffer *queue, uint8_t *msg, uint32_t len)
{
    uint32_t data_len = 0, length;

    data_len = queue->maxlen - queue->length;
    if (len > data_len)
    {
        length = data_len;
    }
    else
    {
        length = len;
    }
    
    if(length > 0)
    {
        data_len = queue->maxlen - queue->putpos;
        if (length > data_len)
        {
            memcpy(queue->buffer + queue->putpos, msg, data_len);
            memcpy(queue->buffer, msg + data_len, length - data_len);

            queue->putpos = length - data_len;
        }
        else
        {
            memcpy(queue->buffer + queue->putpos, msg, length);
            queue->putpos += length; // update the position
        }
        queue->length += length; // update the length
    }
    return length;
}

/*********************************************************
Name:
Funtion: 
Input:
Output:
Date:
Author: ouyang
Other:
*********************************************************/
int queuebuffer_clear(QueueBuffer *queue)
{
    queue->getpos = 0;
    queue->length = 0;
    queue->putpos = 0;
    memset(queue->buffer,0, queue->maxlen);
    return true;
}

/* USER CODE END 1 */

/*************************** END OF FILE ****************************/
