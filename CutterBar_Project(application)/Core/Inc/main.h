/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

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

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define REL_CTL1_Pin GPIO_PIN_3
#define REL_CTL1_GPIO_Port GPIOE
#define OUTPUT8_Pin GPIO_PIN_4
#define OUTPUT8_GPIO_Port GPIOE
#define OUTPUT7_Pin GPIO_PIN_5
#define OUTPUT7_GPIO_Port GPIOE
#define STATUS_FB1_Pin GPIO_PIN_6
#define STATUS_FB1_GPIO_Port GPIOE
#define STATUS_FB2_Pin GPIO_PIN_8
#define STATUS_FB2_GPIO_Port GPIOI
#define STATUS_FB3_Pin GPIO_PIN_13
#define STATUS_FB3_GPIO_Port GPIOC
#define STATUS_FB4_Pin GPIO_PIN_9
#define STATUS_FB4_GPIO_Port GPIOI
#define STATUS_FB5_Pin GPIO_PIN_10
#define STATUS_FB5_GPIO_Port GPIOI
#define STATUS_FB6_Pin GPIO_PIN_11
#define STATUS_FB6_GPIO_Port GPIOI
#define LEDRUN_Pin GPIO_PIN_4
#define LEDRUN_GPIO_Port GPIOH
#define LEDSTATE_Pin GPIO_PIN_5
#define LEDSTATE_GPIO_Port GPIOH
#define CTL8_Pin GPIO_PIN_4
#define CTL8_GPIO_Port GPIOA
#define CTL7_Pin GPIO_PIN_5
#define CTL7_GPIO_Port GPIOA
#define CTL6_Pin GPIO_PIN_6
#define CTL6_GPIO_Port GPIOA
#define CTL1_Pin GPIO_PIN_6
#define CTL1_GPIO_Port GPIOH
#define CTL2_Pin GPIO_PIN_7
#define CTL2_GPIO_Port GPIOH
#define CTL3_Pin GPIO_PIN_8
#define CTL3_GPIO_Port GPIOH
#define CTL4_Pin GPIO_PIN_9
#define CTL4_GPIO_Port GPIOH
#define CTL5_Pin GPIO_PIN_10
#define CTL5_GPIO_Port GPIOH
#define ADC_SCL_Pin GPIO_PIN_11
#define ADC_SCL_GPIO_Port GPIOH
#define ADC_SDA_Pin GPIO_PIN_12
#define ADC_SDA_GPIO_Port GPIOH
#define USB_EN_Pin GPIO_PIN_11
#define USB_EN_GPIO_Port GPIOD
#define USB_OC_Pin GPIO_PIN_12
#define USB_OC_GPIO_Port GPIOD
#define ETH_NRST_Pin GPIO_PIN_13
#define ETH_NRST_GPIO_Port GPIOD
#define STATUS_FB8_Pin GPIO_PIN_3
#define STATUS_FB8_GPIO_Port GPIOG
#define STATUS_FB7_Pin GPIO_PIN_7
#define STATUS_FB7_GPIO_Port GPIOG
#define ENZ_CH2_Pin GPIO_PIN_8
#define ENZ_CH2_GPIO_Port GPIOC
#define ENZ_CH3_Pin GPIO_PIN_9
#define ENZ_CH3_GPIO_Port GPIOC
#define ENA_CH1_Pin GPIO_PIN_8
#define ENA_CH1_GPIO_Port GPIOA
#define ENB_CH1_Pin GPIO_PIN_9
#define ENB_CH1_GPIO_Port GPIOA
#define ENZ_CH1_Pin GPIO_PIN_10
#define ENZ_CH1_GPIO_Port GPIOA
#define ENZ_CH1_EXTI_IRQn EXTI15_10_IRQn
#define INPUT1_Pin GPIO_PIN_15
#define INPUT1_GPIO_Port GPIOH
#define INPUT2_Pin GPIO_PIN_0
#define INPUT2_GPIO_Port GPIOI
#define INPUT3_Pin GPIO_PIN_1
#define INPUT3_GPIO_Port GPIOI
#define INPUT4_Pin GPIO_PIN_2
#define INPUT4_GPIO_Port GPIOI
#define INPUT5_Pin GPIO_PIN_3
#define INPUT5_GPIO_Port GPIOI
#define INPUT6_Pin GPIO_PIN_12
#define INPUT6_GPIO_Port GPIOC
#define INPUT7_Pin GPIO_PIN_2
#define INPUT7_GPIO_Port GPIOD
#define INPUT8_Pin GPIO_PIN_3
#define INPUT8_GPIO_Port GPIOD
#define OUTPUT1_Pin GPIO_PIN_4
#define OUTPUT1_GPIO_Port GPIOD
#define OUTPUT2_Pin GPIO_PIN_5
#define OUTPUT2_GPIO_Port GPIOD
#define DAC_REF_Pin GPIO_PIN_6
#define DAC_REF_GPIO_Port GPIOD
#define DAC_LDAC_Pin GPIO_PIN_12
#define DAC_LDAC_GPIO_Port GPIOG
#define OUTPUT3_Pin GPIO_PIN_13
#define OUTPUT3_GPIO_Port GPIOG
#define OUTPUT4_Pin GPIO_PIN_14
#define OUTPUT4_GPIO_Port GPIOG
#define ENA_CH2_Pin GPIO_PIN_4
#define ENA_CH2_GPIO_Port GPIOB
#define ENB_CH2_Pin GPIO_PIN_5
#define ENB_CH2_GPIO_Port GPIOB
#define ENA_CH4_Pin GPIO_PIN_6
#define ENA_CH4_GPIO_Port GPIOB
#define ENB_CH4_Pin GPIO_PIN_7
#define ENB_CH4_GPIO_Port GPIOB
#define ENZ_CH4_Pin GPIO_PIN_8
#define ENZ_CH4_GPIO_Port GPIOB
#define OUTPUT5_Pin GPIO_PIN_9
#define OUTPUT5_GPIO_Port GPIOB
#define OUTPUT6_Pin GPIO_PIN_4
#define OUTPUT6_GPIO_Port GPIOI
#define ENZ_CH5_Pin GPIO_PIN_7
#define ENZ_CH5_GPIO_Port GPIOI

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
