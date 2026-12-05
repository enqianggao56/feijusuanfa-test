/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file          :  
  * @brief         :  参数设置
  *                   时间:秒 s 
                      长度:米 m
                      速度:米/秒 m/s
  *                  
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __APP_MOTION_H_
#define __APP_MOTION_H_ 

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "datadeal.h"


/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */


/* USER CODE END PD */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
enum
{
    TimerStop,    
    TimerStart,
    TimerReset,
    TimerSet,
};

typedef enum
{
    Ecat_Initial,
    Ecat_Configure,
    Ecat_Using,
    Ecat_Suspend,
    Ecat_Error,
}eEcatStatus;

typedef enum
{
    PHASE_A,
    PHASE_B,
    PHASE_C,
    PHASE_D,
    PHASE_E,
    PHASE_F,
    PHASE_G
}eSubPhase;

typedef enum
{
    SysInit,
    SysEcatInit,
    SysIdle,
    SysStart,
    SysRunning,
    SysQuit,
    SysTimeout,
    SysError,
}eSystemPhase;

typedef enum
{
    TaskRetWait,
    TaskRetFinish,
    TaskRetFail,    
    TaskRetTimeout,
}eResultType;

typedef enum
{
    CmdTest,
    CmdStart,
    CmdStop,
    CmdCutComplete
}eMotionCtrlCommand;

typedef enum
{
    CmdServoReset,    
    CmdServoStart,
    CmdServoStop,
    CmdServoSuspend,
    CmdServoResume,
    CmdServoCutComplete,
}eMotionServoCommand;

typedef struct
{
    float *workpiece_velocity;
    float *workpiece_length;
    int *cutterhead_position;
    int *cutterhead_velocity;
    bool *end_detected;
    bool *zero_detected;
}pCutterInputParams_t;

typedef struct
{
    float workpiece_velocity;
    float workpiece_length;
    int cutterhead_position;
    int cutterhead_velocity;
    bool end_detected;
    bool zero_detected;
}CutterInputParams;

typedef struct
{
    eEcatStatus ecat;
    eSystemPhase main_phase;
    eSubPhase sub_phase;    
    int period;    
    int (*initial)(int);
    int (*execute)(int);
    int (*quit)(int);
    int (*moving_control)(void*,void*);
}MotionSystemParams;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */


/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */


/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern TaskHandle_t MovingControl_Handler;
extern TaskHandle_t MotionSystem_Handler;

int motion_request(eMotionCtrlCommand command);
void motion_set_limit_feedback(bool zero_detected, bool end_detected);
void motion_csp_align(int32_t position);
void motion_csp_stop(void);
int motion_csp_step(int32_t position, int32_t velocity, int32_t *target);
void moving_control_process(void *pvParameters);
void motion_system_process(void *pvParameters);

/* USER CODE END EFP */

#endif 
/************************************* END OF FILE *******************************/

