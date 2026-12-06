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
#ifndef __APP_ETHERCAT_H_
#define __APP_ETHERCAT_H_

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ethercat.h"
#include "def_ethercat.h"

#include "app_process.h"

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#ifndef ETHERCAT_PDO_RX_BUDGET_US
#define ETHERCAT_PDO_RX_BUDGET_US 300U
#endif

// MM_CONVERT_INC 在电子齿轮生效时为 10 单位/mm；1 ms 步长上限应覆盖
// 最大速度(mm/s) × 实际单位/mm × 0.001 s，向上取整。齿轮未生效时按实际比例配置。
#ifndef ETHERCAT_MISSED_CYCLE_LIMIT
#define ETHERCAT_MISSED_CYCLE_LIMIT 2U
#endif
#if ETHERCAT_MISSED_CYCLE_LIMIT < 1U
#error ETHERCAT_MISSED_CYCLE_LIMIT must be positive
#endif
#ifndef ETHERCAT_CSP_MAX_STEP
#define ETHERCAT_CSP_MAX_STEP 1000000U // TODO: 待现场电子齿轮比与最高转速核定后收紧
#endif

#define PP_SetImmediately_OPT   1<<Bit_PP_SetImmediately
#define PP_REL_POSITION_OPT     1<<Bit_PP_AbsOrRel

#define PositionDirection_CCW   1<<Bit_PositionIns
#define SpeedDirection_CCW      1<<Bit_SpeedIns
#define TorqueDirection_CCW     1<<Bit_TorqueIns


// #define HM_EnableHome_OPT       1<<Bit_HM_EnableHoming

/* USER CODE END PD */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef enum
{
    SLAVES_ONE = 0,
//    SLAVES_TWO = 1,
    ALL_OF_SLAVES,
} eServoMotor_Name;

typedef enum
{
    ServoState_Init,
    ServoState_SwitchOnDisabled,
    ServoState_ReadyToSwitchOn,
    ServoState_SwitchedOn,
    ServoState_OperationEnabled,
    ServoState_Fault,
    ServoState_Halt,
} eServoStates;

typedef enum
{
    ServoExtraState_OK,
    ServoExtraState_Warning,         // 警告
    ServoExtraState_Remote,          // 远端控制
    ServoExtraState_TargetReach,     // 目标达成
    ServoExtraState_InternalLimit,   // 内部限制触发
    ServoExtraState_Speed,           // 速度为零
    ServoExtraState_FollowingError,  // 跟随错误
    ServoExtraState_HomeFind,       
} eServoExtraStates;

typedef enum
{
    ServoWork_SwitchOnDisabled,
    ServoWork_ReadyToSwitchOn,
    ServoWork_SwitchedOn,
    ServoWork_OperationEnabled,
    ServoWork_QuickStop,
    ServoWork_Halt,
} eServoWorkingStates;

typedef enum
{
    ServoPhase_Exec = 0,
    ServoPhase_Hold,
} eServoExecutePhase;

typedef enum
{
    MsgServoStartSucc,
    MsgServoStartFail,
    MsgServoCfgSucc,
    MsgServoRunning,
    MsgServoStop,
    MsgServoError,
}eServoMessage;

typedef enum
{
    MsgServo,
    MsgEcat,
    MsgSystem,
}eMessageType;

typedef enum
{
    InsServoCtrl,
    InsServoData,    
    InsServoExtra,
}eInstructType;

typedef enum
{
    InsRetPending = 0,
    InsRetSucc,
    InsRetFail,
    InsRetExecute,    
    InsRetDataUpdate,
}eInstructResult;

typedef enum
{
    EcatInit,
    EcatNetSucc,
    EcatNetFail,
    EcatParamsCfgSucc,
    EcatParamsCfgFail,
    EcatStartSucc,
    EcatStartFail,
    EcatRunningFail
}eEcatMsg;

/* servo control reginers configure */
struct ServoRegister
{
    eServoMotor_Name id;
    uint16_t main_addr;
    uint8_t sub_addr;
    uint8_t size;
    uint32_t value;
};

struct ServoMessage
{
    eServoMotor_Name id;    // 编号
    eMessageType type;      // 类型
    uint16_t state;         // 状态
    uint8_t error;          // 错误
    eInstructType ins;    
    int32_t ret;
};

/* servo typedef struct */
struct ServoRunningTarget
{
    uint16_t extraOpt;
    uint16_t commandPolarity; // 当前 RxPDO 未映射 0x607E，此字段不下发
    int32_t profileSpeed;
    int32_t targetPosi;
    int32_t targetSpeed;
    int32_t targetTorque;
};

struct ServoEcatCtrl
{
    eModesofOperation runningMode;       
    eServoWorkingStates stateSwitch;
    eServoExecutePhase stateExecute;
};

typedef struct
{
    char *pSalverName;
    eServoStates gCurStatus;
    eServoExtraStates gExtraStatus;
    volatile int32_t gActualPosition;
    volatile int32_t gActualVelocity;
    
    struct ServoEcatCtrl *gEcatCtrl;
    struct ServoRunningTarget *gControl;
    struct ServoRunningTarget *gNext;
} ServoRunning;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
extern const char servo_ac[];
extern const char servo_hc[];

extern const struct ServoEcatCtrl Servo_SwitchOff;
extern const struct ServoEcatCtrl Servo_QuickStop;
extern const struct ServoEcatCtrl Servo_Halt;
extern const struct ServoEcatCtrl Servo_SwitchOn;

extern const struct ServoEcatCtrl Servo_PP_OP;
extern const struct ServoEcatCtrl Servo_PV_OP;
extern const struct ServoEcatCtrl Servo_CSP_OP;
extern const struct ServoEcatCtrl Servo_CSV_OP;

extern const struct ServoRunningTarget CSP_INIT_CTRL;
extern const struct ServoRunningTarget CSV_CW_CTRL;
extern const struct ServoRunningTarget CSP_CW_CTRL;
extern const struct ServoRunningTarget PV_CCW_CTRL;
extern const struct ServoRunningTarget PP_CCW_CTRL;

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
extern TaskHandle_t Ethercat_Control_Handler;
extern TaskHandle_t Ethercat_Process_Handler;
extern volatile uint32_t gEthercatTimerSequence;

extern QueueHandle_t qMsgEcatState;
extern QueueHandle_t qMsgServoInfo;
extern QueueHandle_t qMsgServoReg;
extern QueueHandle_t qMsgRunningCtrl[ALL_OF_SLAVES];
extern QueueHandle_t qMsgRunningData[ALL_OF_SLAVES];

extern PDO_Input *inputs[ALL_OF_SLAVES];
extern PDO_Output *outputs[ALL_OF_SLAVES];

extern ServoRunning gServoRunning[ALL_OF_SLAVES];

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern void ethercat_control_process(void *pvParameters);

/* USER CODE END EFP */

#endif
/************************************* END OF FILE *******************************/
