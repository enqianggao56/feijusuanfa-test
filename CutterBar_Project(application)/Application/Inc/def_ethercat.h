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
#ifndef __DEF_ETHERCAT_H_
#define __DEF_ETHERCAT_H_

/* Includes ------------------------------------------------------------------*/
// #include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ethercat.h"

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/*---------------------------------------------
-    ControlWord Commands (IEC61800_184e)
-----------------------------------------------*/
#define CONTROLWORD_COMMAND_SHUTDOWN 0x0006                 /**< \brief Shutdown command*/
#define CONTROLWORD_COMMAND_SWITCHON 0x0007                 /**< \brief Switch on command*/
#define CONTROLWORD_COMMAND_SWITCHON_ENABLEOPERATION 0x000F /**< \brief Switch on & Enable command*/
#define CONTROLWORD_COMMAND_DISABLEVOLTAGE 0x0000           /**< \brief Disable voltage command*/
#define CONTROLWORD_COMMAND_QUICKSTOP 0x0002                /**< \brief Quickstop command*/
#define CONTROLWORD_COMMAND_DISABLEOPERATION 0x0007         /**< \brief Disable operation command*/
#define CONTROLWORD_COMMAND_ENABLEOPERATION 0x000F          /**< \brief Enable operation command*/
#define CONTROLWORD_COMMAND_FAULTRESET 0x0080               /**< \brief Fault reset command*/
#define CONTROLWORD_COMMAND_HALT 0x0100                     /**< \brief Halt command*/

/*---------------------------------------------
-    StatusWord Masks and Flags
-----------------------------------------------*/
#define STATUSWORD_MASK_INIT 0x004F                  /**< \brief Initial mask*/
#define STATUSWORD_MASK_FAULT 0x0008                 /**< \brief Fault mask*/
#define STATUSWORD_MASK_STATE 0x006F                 /**< \brief State mask*/
#define STATUSWORD_MASK_VOLTAGE_ENABLED 0x0010       /**< \brief Indicate high voltage enabled*/

#define STATUSWORD_MASK_WARNING 0x0080               /**< \brief Warning active*/
#define STATUSWORD_MASK_REMOTE 0x0200                /**< \brief Set if the control word is processed*/
#define STATUSWORD_MASK_TARGET_REACHED 0x0400        /**< \brief Target reached*/
#define STATUSWORD_MASK_INTERNALLIMITACTIVE 0x0800   /**< \brief Internal limit active*/
#define STATUSWORD_MASK_SET_POINT_ACKNOWLEDGE 0x1000 /**< \brief Set point acknowledge */
#define STATUSWORD_MASK_SPEED 0x1000                 /**< \brief speed */
#define STATUSWORD_MASK_FOLLOWEING_ERROR 0x2000      /**< \brief Following error */

/*---------------------------------------------
-    StatusWord Masks For RunningMode
-----------------------------------------------*/
#define STATUSWORD_MASK_CSP 0xBC80   /**< \brief CyclicSyncPosition state */
#define STATUSWORD_MASK_CSV_CST 0xAE80   /**< \brief CyclicSyncVelocity and CyclicSyncTorque state */
#define STATUSWORD_MASK_PP 0xAE80   /**< \brief ProfilePosition state */
#define STATUSWORD_MASK_PV 0x9E80   /**< \brief ProfileVelocity state */
#define STATUSWORD_MASK_PT 0x8E80   /**< \brief ProfileTorque state */
#define STATUSWORD_MASK_HM 0xB680   /**< \brief Homing state */
  
/*---------------------------------------------
-    StatusWord
-----------------------------------------------*/
#define STATUSWORD_STATE_NOTREADYTOSWITCHON 0x0000  /**< \brief Not ready to switch on*/
#define STATUSWORD_STATE_SWITCHEDONDISABLED 0x0040  /**< \brief Switched on but disabled*/
#define STATUSWORD_STATE_READYTOSWITCHON 0x0021     /**< \brief Ready to switch on*/
#define STATUSWORD_STATE_SWITCHEDON 0x0023          /**< \brief Switched on*/
#define STATUSWORD_STATE_OPERATIONENABLED 0x0027    /**< \brief Operation enabled*/
#define STATUSWORD_STATE_QUICKSTOPACTIVE 0x0007     /**< \brief Quickstop active*/
#define STATUSWORD_STATE_FAULT 0x0008               /**< \brief Fault state*/
#define STATUSWORD_STATE_FAULTREACTIONACTIVE 0x000F /**< \brief Fault reaction active*/
#define STATUSWORD_STATE_WARMING 0x0080             /**< \brief Fault state*/

/* ethercat dat packge struct */
PACKED_BEGIN
typedef struct PACKED
{
    uint16_t ControlWord;    // 6040 0x60400010
    int8_t ModeofOperation;  // 6060 0x60600008
    int32_t TargetPostion;   // 607A 0x607A0020
    uint32_t ProfileVelocity; // 6081 0x60810020
    int32_t TargetVelocity;  // 60FF 0x60FF0020
    int16_t TargetTorque;    // 6071 0x60710010
} PDO_Output;                // RxPDO

typedef struct PACKED
{
    uint16_t StatusWord;           // 6041 0x60410010
    int32_t PositionActualValue;   // 6064 0x60640020  需要修改绝对值系统模式 改为3 2002.02h(H02.01) 选择绝对位置模式。
    int32_t VelocityActualValue;   // 606C 0x606C0020
    int16_t TorqueActualValue;     // 6077 0x60770010
    int8_t ModeOfOperationDisplay; // 6061 0x60610008
    uint16_t ErrorCode;            // 603F 0x603F0010
} PDO_Input;                       // TxPDO
PACKED_END

typedef char PDO_Output_size_check[(sizeof(PDO_Output) == 17U) ? 1 : -1];
typedef char PDO_Input_size_check[(sizeof(PDO_Input) == 15U) ? 1 : -1];

/* USER CODE END PD */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
typedef enum
{
    errECAT_Succ = 0,
    errECAT_Init,
    errECAT_CFG,
    errECAT_Network,
    errECAT_SPState,
    errECAT_OPState,
} eEcatError_Type;

typedef enum
{
    ProfilePosition = 1,      // PP 轮廓位置模式
    ProfileVelocity = 3,      // PM 轮廓速度模式
    ProfileTorque = 4,        // PT 轮廓转矩模式
    Homing = 6,               // HM 原点回归模式
    InterpolatedPosition = 7, // INP 插补位置模式
    CyclicSyncPosition = 8,   // CSP 循环同步位置模式
    CyclicSyncVelocity = 9,   // CSV 循环同步速度模式
    CyclicSyncTorque = 10,    // CST 循环同步转矩模式
} eModesofOperation;


typedef enum
{
    Bit_PositionIns = 7,   // bit7=1，表示标准位置模式、插补模式下，将位置指令×(-1)，电机转向反向。
    Bit_SpeedIns = 6,      // bit6=1，表示速度模式下，将速度指令（60FFh）×(-1)，电机转向反向。
    Bit_TorqueIns = 5,     // bit5=1，表示转矩模式下，将转矩指令（6071h）×（-1），电机转向反向
} eCommandPolarity;

typedef enum
{
    Bit_SwitchOn = 0,          // 1:有效
    Bit_EnableVoltage = 1,     // 1:有效
    Bit_QuickStop = 2,         // 0:有效
    Bit_Operation = 3,         // 1:有效
    Bit_PP_NewSetPoint = 4,    // 0->1:触发新位置,1->0:清理状态bit12;
    Bit_PP_SetImmediately = 5, // 0:非立即更新类型, 1:立即更新类型
    Bit_PP_AbsOrRel = 6,       // 0:绝对位置,1:相对位置;
    Bit_HM_EnableHoming = 4,   // 0->1：启动回零，1->0：中断回零
    Bit_Halt = 8,              // 0:保持当前运行状态,1:暂停
} eServoOptionBit;

typedef enum
{
    ServoBit_Warning = 7,                // 1：有效,0：无效
    ServoBit_Remote = 9,                 // 1：有效，控制字生效 0：无效
    ServoBit_TargetReach = 10,           // 1：目标位置到达,0：目标位置未到达; 只支持非周期模式，其他始终为1
    ServoBit_InternalLimitActice = 11,   // 1：位置指令超限,0：位置指令未超限
    ServoBit_PP_SetPointAck = 12,        // 1：不可更新目标位置, 0：可更新目标位置
    ServoBit_PV_Speed = 12,              // 1：速度为0, 0：速度不为0
    ServoBit_HM_HomingAttained = 12,     // 1：找到原点信号,0：未找到原点信号
    ServoBit_CSP_PP_FollowingError = 13, // 1：发生位置偏差过大故障,0：没有位置偏差过大故障
    ServoBit_HM_HomingError = 13,        // 1：回零过程发生错误,0：回零没发生错误
    ServoBit_HomeFind = 15,              // 1：原点回零完成,0：原点回零未完成
} eServoStatusBit;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

#endif
/************************************* END OF FILE *******************************/
