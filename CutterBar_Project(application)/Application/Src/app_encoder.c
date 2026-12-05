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
#include "app_encoder.h"

#include "ctrl_tim.h"
#include "datasave.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ENCODER_PERIMETER_MAX   111.4   // 编码器齿轮比系数
#define ENCODER_SAMPLE_PERIOD   10      // 每秒采样周期


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
EncoderParams speedEncoder;

typedef struct
{
    float length;
    float velocity;
    uint32_t timestamp;
} EncoderFeedback;

static EncoderFeedback gEncoderFeedback[2];
static volatile uint32_t gEncoderVersion;
static volatile uint32_t gEncoderReady;

TaskHandle_t Speed_Encoder_Handler;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
 * @brief:工件运行追踪系统线程(编码器)
 * @param[in]:
 * @param[out]:
 * @retval:
 * @note:
 **/
void speed_encoder_process(void *pvParameters)
{
    int position, previous_position;
    uint32_t now, previous_time, elapsed, version;

    (void)pvParameters;
    encoder_init(ENCODER_LINE_MAX);
    speedEncoder.gear = (3.14f * ENCODER_PERIMETER_MAX) / ENCODER_LINE_MAX;
    encoder_open();
    previous_position = 0;
    previous_time = HAL_GetTick();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(ENCODER_SAMPLE_PERIOD));
        now = HAL_GetTick();
        elapsed = now - previous_time;
        if (elapsed == 0U)
        {
            continue;
        }

        taskENTER_CRITICAL();
        position = (int)encoder_get_value() + encoderValue.circle * (int)encoderValue.line;
        taskEXIT_CRITICAL();
        speedEncoder.his_posi = previous_position;
        speedEncoder.cur_posi = position;
        speedEncoder.cur_speed = position - previous_position;
        speedEncoder.actual_length = position * speedEncoder.gear;
        speedEncoder.actual_speed = speedEncoder.cur_speed * speedEncoder.gear * 1000.0f / elapsed;
        previous_position = position;
        previous_time = now;

        version = gEncoderVersion + 1U;
        gEncoderFeedback[version & 1U].length = speedEncoder.actual_length;
        gEncoderFeedback[version & 1U].velocity = speedEncoder.actual_speed;
        gEncoderFeedback[version & 1U].timestamp = now;
        __DMB();
        gEncoderVersion = version;
        gEncoderReady = 1U;
    }
}

/*********************************************************
Name:    encoder_read_feedback
Funtion: 读取完整编码器反馈快照
Input:   length 长度，velocity 速度
Output:  快照存在且未超时
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int encoder_read_feedback(float *length, float *velocity)
{
    uint32_t version = gEncoderVersion;
    const EncoderFeedback *feedback = &gEncoderFeedback[version & 1U];

    __DMB();
    if ((gEncoderReady == 0U) || ((HAL_GetTick() - feedback->timestamp) > ENCODER_SAMPLE_PERIOD * 3U))
    {
        return false;
    }
    *length = feedback->length;
    *velocity = feedback->velocity;
    return true;
}

/* USER CODE END 0 */

/*************************** END OF FILE ***********************************/
