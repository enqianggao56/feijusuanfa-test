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
    int posi = 0, speed = 0;

    // 读取编码器保存数据
    read_para_data(SpeedEncoderParams_Addr, &posi, 4);

    // 初始化参数
    encoder_init(ENCODER_LINE_MAX);
    speedEncoder.gear  = (3.14*ENCODER_PERIMETER_MAX)/ENCODER_LINE_MAX;
    
    // 打开编码器
    encoder_open();

    while (1)
    {
        encoder_update_value();

        // 位置信息
        speedEncoder.cur_posi = encoderValue.cnt + encoderValue.circle * encoderValue.line;

        speedEncoder.his_posi = speedEncoder.cur_posi;
        speedEncoder.buffer_posi[speedEncoder.buffer_posi_point] = speedEncoder.his_posi;
        speedEncoder.buffer_posi_point = (speedEncoder.buffer_posi_point + 1) % ENCODER_LENGTH_MAX;

        // 速度信息
        speedEncoder.cur_speed = abs(speedEncoder.cur_posi - speedEncoder.his_posi);
        speedEncoder.buffer_speed[speedEncoder.buffer_speed_point] = speedEncoder.cur_speed;
        speedEncoder.buffer_speed_point = (speedEncoder.buffer_speed_point + 1) % ENCODER_LENGTH_MAX;

        // 真实位置信息
        speedEncoder.actual_length = speedEncoder.cur_posi * speedEncoder.gear;
        speedEncoder.actual_speed = (speedEncoder.cur_speed * speedEncoder.gear)*ENCODER_SAMPLE_PERIOD;
        speedEncoder.his_posi = speedEncoder.cur_posi;
        
        printf("actual_length = %f mm,actual_speed = %f mm/s\n",speedEncoder.actual_length,speedEncoder.actual_speed);
        
        vTaskDelay(100);
    }
}

/* USER CODE END 0 */

/*************************** END OF FILE ***********************************/
