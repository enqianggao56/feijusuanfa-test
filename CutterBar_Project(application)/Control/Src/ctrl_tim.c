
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
#include "ctrl_tim.h"
#include "tim.h"
#include <stdbool.h>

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
EncoderValueType encoderValue;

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
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_callback(uint16_t pin)
{
    uint8_t ret = 0;

    ret = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1);
    if (ret == false)
    {
        encoderValue.circle++;
        __HAL_TIM_SET_COUNTER(&htim1, 0);
    }
    else
    {
        encoderValue.circle--;
        __HAL_TIM_SET_COUNTER(&htim1, ENCODER_LINE_MAX-1);
    }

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
void encoder_open(void)
{
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_close(void)
{
    HAL_TIM_Encoder_Stop(&htim1, TIM_CHANNEL_ALL);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
void encoder_init(uint32_t line)
{
    encoderValue.line = line;

    __HAL_TIM_SET_COUNTER(&htim1, 0);
    __HAL_TIM_SET_AUTORELOAD(&htim1, encoderValue.line * 4);
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
uint32_t encoder_get_value(void)
{
    encoderValue.cnt = __HAL_TIM_GET_COUNTER(&htim1);
    return encoderValue.cnt;
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
uint8_t encoder_get_direction(void)
{
    uint8_t ret = false;

    ret = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1);
    if (ret)
    {
        encoderValue.dir = ENC_DIR_DOWN;
    }
    else
    {
        encoderValue.dir = ENC_DIR_UP;
    }

    return encoderValue.dir;
}

/*********************************************************
 Name:
 Funtion:
 Input:
 Output:
 Date:
 Author:  ouyang
Other:
*********************************************************/
int encoder_update_value(void)
{
    encoderValue.cnt = __HAL_TIM_GET_COUNTER(&htim1);

    if (__HAL_TIM_IS_TIM_COUNTING_DOWN(&htim1))
    {
        encoderValue.dir = ENC_DIR_DOWN;
    }
    else
    {
        encoderValue.dir = ENC_DIR_UP;
    }

    return 0;
}


/*********************************************************
Name:    ethercat_timer_start
Funtion: 启动 EtherCAT 周期定时器
Input:   无
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethercat_timer_start(void)
{
    uint32_t apb1_prescaler = RCC->D2CFGR & RCC_D2CFGR_D2PPRE1;
    uint32_t timer_hz = HAL_RCC_GetPCLK1Freq();

    // APB1 不分频时取 PCLK1；分频时取 2 倍，TIMPRE 置位且至少四分频时取 4 倍。
    if (apb1_prescaler >= RCC_D2CFGR_D2PPRE1_DIV4 && (RCC->CFGR & RCC_CFGR_TIMPRE) != 0U)
    {
        timer_hz *= 4U;
    }
    else if (apb1_prescaler >= RCC_D2CFGR_D2PPRE1_DIV2)
    {
        timer_hz *= 2U;
    }

    // 计数周期必须是 100 ns；拒绝不足 10 MHz 或不能整除的时钟，避免锁相基准漂移。
    if ((timer_hz < ETHERCAT_TIM_COUNTER_HZ) || ((timer_hz % ETHERCAT_TIM_COUNTER_HZ) != 0U))
    {
        Error_Handler();
        return;
    }

    __HAL_RCC_TIM2_CLK_ENABLE();
    TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_URS;
    TIM2->PSC = timer_hz / ETHERCAT_TIM_COUNTER_HZ - 1U;
    TIM2->ARR = ETHERCAT_TIM_COUNTER_HZ / 1000U - 1U;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0U;
    HAL_NVIC_ClearPendingIRQ(TIM2_IRQn);
    HAL_NVIC_SetPriority(TIM2_IRQn, ETHERCAT_TIM_IRQ_PRIORITY, 0U);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->DIER = TIM_DIER_UIE;
    TIM2->CR1 |= TIM_CR1_CEN;
}

/*********************************************************
Name:    ethercat_timer_stop
Funtion: 停止 EtherCAT 周期定时器
Input:   无
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethercat_timer_stop(void)
{
    TIM2->DIER = 0U;
    TIM2->CR1 &= ~TIM_CR1_CEN;
    TIM2->SR = 0U;
    HAL_NVIC_DisableIRQ(TIM2_IRQn);
    HAL_NVIC_ClearPendingIRQ(TIM2_IRQn);
}

/*********************************************************
Name:    ethercat_timer_adjust
Funtion: 设置下一次更新装载的周期
Input:   adjust 定时器计数差
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethercat_timer_adjust(int32_t adjust)
{
    TIM2->ARR = (uint32_t)((int32_t)(ETHERCAT_TIM_COUNTER_HZ / 1000U - 1U) + adjust);
}

/* USER CODE END 1 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
