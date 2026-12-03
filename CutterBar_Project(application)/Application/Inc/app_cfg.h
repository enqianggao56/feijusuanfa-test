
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
#ifndef __APP_CFG_H__
#define __APP_CFG_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#define FREERTOS_RTOS_USE 1
#if FREERTOS_RTOS_USE
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "event_groups.h"
#endif

// #include "app_type.h"

/* application process file */
#include "app_init.h"
#include "app_common.h"

//#include "app_process.h"
//#include "datadeal.h"
//#include "datasave.h"

#include "app_ethercat.h"
#include "def_ethercat.h"



/* USER CODE END Includes */

/* Exported defines -----------------------------------------------------------*/
/* USER CODE BEGIN defines */
// #if _DEBUG_
//#define  SystemMessage(...) do {\
//        printf("Message: ");\
//        printf(__VA_ARGS__);\
//        printf("\n");\
//} while (0)

//#define  SystemLog(...) do {\
//        printf("Log: ");\
//        printf(__VA_ARGS__);\
//        printf("\n");\
//} while (0)

//#define  SystemError(...) do {\
//        printf("Error: ");\
//        printf(__VA_ARGS__);\
//        printf("\n");\
//} while (0)

//#endif

#if defined ( __CC_ARM )  /* MDK ARM Compiler */
#define QUICKACCESS_SECTION_CODE(func) __attribute__((section(".ITCM"), __noinline__)) func
#define QUICKACCESS_SECTION_DATA(var)  __attribute__((section(".DTCM"))) var
#define QUICKACCESS_SECTION_DATA_ALIGN(var, alignbytes) __attribute__((section(".DTCM"))) __attribute__((aligned(alignbytes))) var

#define AXISRAM_SECTION_DATA(var)  __attribute__((section(".AXI_SRAM"))) var
#define D2SRAM12_SECTION_DATA(var)  __attribute__((section(".D2_SRAM1_2"))) var
#define D2SRAM3_SECTION_DATA(var)  __attribute__((section(".D2_SRAM3"))) var
#define D3SRAM4_SECTION_DATA(var)  __attribute__((section(".D3_SRAM4"))) var

#elif defined ( __GNUC__ ) /* GNU Compiler */
#define QUICKACCESS_SECTION_CODE(func) func __attribute__((section(".ITCM"), __noinline__))
#define QUICKACCESS_SECTION_DATA(var) var __attribute__((section(".DTCM")))
#define QUICKACCESS_SECTION_DATA_ALIGN(var, alignbytes) var __attribute__((section(".DTCM"))) __attribute__((aligned(alignbytes)))

#define AXISRAM_SECTION_DATA(var) var __attribute__((section(".AXI_SRAM")))
#define D2SRAM12_SECTION_DATA(var) var __attribute__((section(".D2_SRAM1_2")))
#define D2SRAM3_SECTION_DATA(var) var __attribute__((section(".D2_SRAM3")))
#define D3SRAM4_SECTION_DATA(var) var __attribute__((section(".D3_SRAM4")))

#endif


/* USER CODE END defines */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */


/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */


/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */


/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */


/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */


/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */


/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif 

/******************************* END OF FILE **********************************/
