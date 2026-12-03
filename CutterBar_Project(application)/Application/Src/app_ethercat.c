
/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           :
 * @brief          :
 ******************************************************************************
 * @attention
 *
 * Copyright
 * All rights reserved.
 *
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_ethercat.h"

#include "tim.h"
#include "ctrl_eth.h"

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


/* USER CODE END PTD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
const char servo_ac[] = "SGDXS-xxxxA0x CoE Dr";
const char servo_hc[] = "InoSV660N";

// ethercat states parameters
const struct ServoEcatCtrl Servo_SwitchOff = {
    .stateSwitch = ServoWork_SwitchOnDisabled,
    .stateExecute = ServoPhase_Exec,
};

const struct ServoEcatCtrl Servo_QuickStop = {
    .stateSwitch = ServoWork_QuickStop,
    .stateExecute = ServoPhase_Exec,
};

const struct ServoEcatCtrl Servo_Halt = {
    .stateSwitch = ServoWork_Halt,
    .stateExecute = ServoPhase_Exec,
};

const struct ServoEcatCtrl Servo_SwitchOn = {
    .stateSwitch = ServoWork_SwitchedOn,
    .stateExecute = ServoPhase_Exec,
};

const struct ServoEcatCtrl Servo_PP_OP = {
    .stateSwitch = ServoWork_OperationEnabled,
    .stateExecute = ServoPhase_Exec,
    .runningMode = ProfilePosition,
};

const struct ServoEcatCtrl Servo_PV_OP = {
    .stateSwitch = ServoWork_OperationEnabled,
    .stateExecute = ServoPhase_Exec,
    .runningMode = ProfileVelocity,
};

const struct ServoEcatCtrl Servo_CSP_OP = {
    .stateSwitch = ServoWork_OperationEnabled,
    .stateExecute = ServoPhase_Exec,
    .runningMode = CyclicSyncPosition,
};

const struct ServoEcatCtrl Servo_CSV_OP = {
    .stateSwitch = ServoWork_OperationEnabled,
    .stateExecute = ServoPhase_Exec,
    .runningMode = CyclicSyncVelocity,
};


const struct ServoRunningTarget CSV_CW_CTRL = {
    .profileSpeed = 1000,
    .targetPosi = 1000,
    .targetSpeed = 100,
    .targetTorque = 0,
    .commandPolarity = 0,
};

const struct ServoRunningTarget CSP_INIT_CTRL = {
    .profileSpeed = 0,
    .targetPosi = 0,
    .targetSpeed = 0,
    .targetTorque = 0,
    .commandPolarity = 0,
};

const struct ServoRunningTarget CSP_CW_CTRL = {
    .profileSpeed = 1000,
    .targetPosi = 1000,
    .targetSpeed = 1000,
    .targetTorque = 100,
    .commandPolarity = 0,
};

const struct ServoRunningTarget PV_CCW_CTRL = {
    .profileSpeed = 1000,
    .targetPosi = 5000,
    .targetSpeed = 1000,
    .targetTorque = 100,
    .commandPolarity = SpeedDirection_CCW,
};

const struct ServoRunningTarget PP_CCW_CTRL = {
    .profileSpeed = 1000,
    .targetPosi = 5000,
    .targetSpeed = 500,
    .targetTorque = 100,
    .extraOpt = PP_REL_POSITION_OPT,
    .commandPolarity = PositionDirection_CCW,
};

/* ether cat pdo configure parameters list */
const uint32_t RxPdo_config[] = {0x60400010, 0x60600008, 0x60810020, 0x607A0020, 0x60FF0020, 0x60710010, 0x607E0010};//, 0x60830020, 0x60840020};
const uint32_t TxPdo_config[] = {0x60410010, 0x60640020, 0x606C0020, 0x60770010, 0x60610008};

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
/* EtherCat parameter list */
char IOmap[512] = {0};
int IOmapSize = 0;

PDO_Input *inputs[ALL_OF_SLAVES] = {NULL};
PDO_Output *outputs[ALL_OF_SLAVES] = {NULL};

ServoRunning gServoRunning[ALL_OF_SLAVES] = {0};

/* task parameter list */
TaskHandle_t Ethercat_Control_Handler;
TaskHandle_t Ethercat_Process_Handler;
TaskHandle_t Ethercat_Status_Handler;

QueueHandle_t qMsgEcatState = NULL;
QueueHandle_t qMsgServoReg = NULL;
QueueHandle_t qMsgServoInfo = NULL;

QueueHandle_t qMsgRunningCtrl[ALL_OF_SLAVES] = {NULL};
QueueHandle_t qMsgRunningData[ALL_OF_SLAVES] = {NULL};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
void ethrecat_status_process(void *pvParameters);
void ethercat_pdo_process(void *pvParameters);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*********************************************************
Name: ethercat_network_verify
Funtion: 网络配置确认
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int ethercat_network_verify(void)
{
    uint8_t i;

    /* Do we got expected number of slaves from config */
    if (ec_slavecount < ALL_OF_SLAVES)
        return false;

    for (i = 0; i < ALL_OF_SLAVES; i++)
    {
        if (strcmp(ec_slave[SLAVES_ONE].name, servo_hc)) // gServoRunning[i].pSalverName))
            return false;
    }
    return 1;
}

/*********************************************************
Name:   object_dirctionary_write
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_write(struct ServoRegister *reg)
{
    int size = 0;
    uint32_t value = 0;

    ec_SDOwrite(reg->id, reg->main_addr, reg->sub_addr, FALSE, reg->size, &reg->value, EC_TIMEOUTRXM);
    ec_SDOread(reg->id, reg->main_addr, reg->sub_addr, FALSE, &size, &value, EC_TIMEOUTRXM);
    if ((size == reg->size) && (value == reg->value))
    {
        return true;
    }
    else
    {
        return false;
    }
}

/*********************************************************
Name:   ethercat_pdo_configuration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_pdo_configuration(uint16_t slave)
{
    uint8_t i, u8val = 0x00;
    uint16_t u16val = 0x00;
    uint32_t u32val = 0x00;

    /* RxPDO configurate 0x1600 */
    u8val = 0;
    ec_SDOwrite(slave, 0x1c12, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 清除0x1c12数据

    u8val = 0;
    ec_SDOwrite(slave, 0x1600, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 设定为PDO映射中的映射数

    for (i = 0; i < (sizeof(RxPdo_config) / sizeof(uint32_t)); i++)
    {
        u32val = RxPdo_config[i];
        ec_SDOwrite(slave, 0x1600, i + 1, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM); // 增加0x1600子索引
    }

    u8val = sizeof(RxPdo_config) / sizeof(uint32_t);
    ec_SDOwrite(slave, 0x1600, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 设定为PDO映射中的映射数

    u16val = 0x1600;
    ec_SDOwrite(slave, 0x1c12, 0x01, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM); // 设定为所选的PDO映像配置
    u8val = 0x01;
    ec_SDOwrite(slave, 0x1c12, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 启用PDO配置

    /* TxPDO configurate 0x1A00 */
    u8val = 0;
    ec_SDOwrite(slave, 0x1c13, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 清除0x1c13数据
    u8val = 0;
    ec_SDOwrite(slave, 0x1A00, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 设定为PDO映射中的映射数

    for (i = 0; i < (sizeof(TxPdo_config) / sizeof(uint32_t)); i++)
    {
        u32val = TxPdo_config[i];
        ec_SDOwrite(slave, 0x1A00, i + 1, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM); // 增加0x1600子索引
    }
    u8val = sizeof(TxPdo_config) / sizeof(uint32_t);
    ec_SDOwrite(slave, 0x1A00, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 设定为PDO映射中的映射数

    u16val = 0x1A00;
    ec_SDOwrite(slave, 0x1c13, 0x01, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM); // 设定为所选的PDO映像配置

    u8val = 1;
    ec_SDOwrite(slave, 0x1c13, 0x00, FALSE, sizeof(u8val), &u8val, EC_TIMEOUTRXM); // 启用PDO配置

    return true;
}

/*********************************************************
Name:   object_dirctionary_option_codeconfiguration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_option_codeconfiguration(uint16_t slave)
{
    uint16_t u16val = 0x00;

    // quick_stop_option_code(605Ah) 2：以快速停止时的减速度进行减速，迁移到Switch On Disabled状态。
    u16val = 2;
    ec_SDOwrite(slave, 0x605A, 0x00, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM);

    // shutdown_option_code（605Bh) 0：使伺服驱动器无效（迁移到Switch On Disabled状态）
    u16val = 0;
    ec_SDOwrite(slave, 0x605B, 0x00, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM);

    // disable_operation_option_code(605Ch) 1：以减速停止时的减速度进行减速，迁移到Switch On Disabled状态
    u16val = 1;
    ec_SDOwrite(slave, 0x605C, 0x00, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM);

    // halt_option_code（605Dh）1：以减速停止时的减速度进行减速，并保持Operation Enabled状态。
    u16val = 1;
    ec_SDOwrite(slave, 0x605D, 0x00, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM);

    // Fault Reaction Option Code (605Eh) 0：使伺服驱动器无效。（进入伺服OFF状态）
    u16val = 0;
    ec_SDOwrite(slave, 0x605E, 0x00, FALSE, sizeof(u16val), &u16val, EC_TIMEOUTRXM);

    return true;
}

/*********************************************************
Name:   object_dirctionary_speed_configuration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_speed_configuration(uint16_t slave)
{
    uint32_t u32val = 0x00;

    // Max Profile Velocity (607Fh)
    u32val = 2147483647;
	ec_SDOwrite(slave, 0x6081, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // profile_velocity(6081h)
    u32val = 500;
    ec_SDOwrite(slave, 0x6081, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // end_velocity(6082h)
    u32val = 0;
    ec_SDOwrite(slave, 0x6082, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // profile_acceleration(6083h)
    u32val = 1000;
    ec_SDOwrite(slave, 0x6083, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // profile_deceleration(6084h)
    u32val = 1000;
    ec_SDOwrite(slave, 0x6084, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // quick_stop_deceleration(6085h)
    u32val = 1000;
    ec_SDOwrite(slave, 0x6085, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // motion_profile_type(6086h)
    u32val = 1000;
    ec_SDOwrite(slave, 0x6086, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    return true;
}

/*********************************************************
Name:   object_dirctionary_gear_ratio_configuration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_gear_ratio_configuration(uint16_t slave)
{
    uint32_t u32val = 0x00;
    int vallen = 0;

    vallen = 4;
    ec_SDOread(slave, 0x6091, 0x01, FALSE, &vallen, &u32val, EC_TIMEOUTRXM);
    if (u32val != 67108864)
    {
        u32val = 67108864;
        ec_SDOwrite(slave, 0x6091, 0x01, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);
    }

    vallen = 4;
    ec_SDOread(slave, 0x6091, 0x02, FALSE, &vallen, &u32val, EC_TIMEOUTRXM);
    if (u32val != 10000)
    {
        u32val = 10000;
        ec_SDOwrite(slave, 0x6091, 0x02, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);
    }

    return true;
}

/*********************************************************
Name:   object_dirctionary_user_unit_configuration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int object_dirctionary_user_unit_configuration(uint16_t slave)
{
    uint32_t u32val = 0x00;

    // Position User Unit (2701h)
    u32val = 67108864;
    ec_SDOwrite(slave, 0x2701, 0x01, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);
    u32val = 10000; // 10K
    ec_SDOwrite(slave, 0x2701, 0x02, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // Velocity User Unit (2702h)
    u32val = 67108864;
    ec_SDOwrite(slave, 0x2702, 0x01, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);
    u32val = 10000; // 10K
    ec_SDOwrite(slave, 0x2702, 0x02, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // Acceleration User Unit (2703h)
    u32val = 67108864;
    ec_SDOwrite(slave, 0x2703, 0x01, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);
    u32val = 10000; // 10K
    ec_SDOwrite(slave, 0x2703, 0x02, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    // User Parameter Configuration (2700h)
    u32val = 1;
    ec_SDOwrite(slave, 0x2700, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

    return true;
}

/*********************************************************
Name:   ethercat_user_parameter_configuration
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int ethercat_user_parameter_configuration(uint16_t slave)
{
//    object_dirctionary_option_codeconfiguration(slave);
//    object_dirctionary_speed_configuration(slave);
//    object_dirctionary_gear_ratio_configuration(slave);
//    object_dirctionary_user_unit_configuration(slave);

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
 Author:  ouyang
Other: 
*********************************************************/
int servomotor_statusword(int running_mode, uint16_t status_word)
{
    eServoExtraStates ret = ServoExtraState_OK;
    
    switch(running_mode)
    {
        case ProfilePosition:
        {
            if(status_word&STATUSWORD_MASK_PP)
            {
                if(status_word&STATUSWORD_MASK_WARNING)
                {
                    ret = ServoExtraState_Warning;
                }
                else if(status_word&STATUSWORD_MASK_TARGET_REACHED)
                {
                    ret = ServoExtraState_TargetReach;
                }
                else if(status_word&STATUSWORD_MASK_INTERNALLIMITACTIVE)
                {
                    ret = ServoExtraState_InternalLimit;
                }
                else if(status_word&STATUSWORD_MASK_FOLLOWEING_ERROR)
                {
                    ret = ServoExtraState_FollowingError;
                }
            }
            
        }break;
        
        case ProfileVelocity:
        {
            if(status_word&STATUSWORD_MASK_PV)
            {
                if(status_word&STATUSWORD_MASK_WARNING)
                {
                    ret = ServoExtraState_Warning;
                }
                else if(status_word&STATUSWORD_MASK_TARGET_REACHED)
                {
                    ret = ServoExtraState_TargetReach;
                }
                else if(status_word&STATUSWORD_MASK_INTERNALLIMITACTIVE)
                {
                    ret = ServoExtraState_InternalLimit;
                }
                else if(status_word&STATUSWORD_MASK_SPEED)
                {
                    ret = ServoExtraState_Speed;
                }
            }
        }break;
        
        case ProfileTorque:
        {
            if(status_word&STATUSWORD_MASK_PT)
            {
                if(status_word&STATUSWORD_MASK_WARNING)
                {
                    ret = ServoExtraState_Warning;
                }
                else if(status_word&STATUSWORD_MASK_TARGET_REACHED)
                {
                    ret = ServoExtraState_TargetReach;
                }
                else if(status_word&STATUSWORD_MASK_INTERNALLIMITACTIVE)
                {
                    ret = ServoExtraState_InternalLimit;
                }
            }
        }break;
        
        case CyclicSyncPosition:
        {
            if(status_word&STATUSWORD_MASK_CSP)
            {
                if(status_word&STATUSWORD_MASK_WARNING)
                {
                    ret = ServoExtraState_Warning;
                }
                else if(status_word&STATUSWORD_MASK_INTERNALLIMITACTIVE)
                {
                    ret = ServoExtraState_InternalLimit;
                }
                else if(status_word&STATUSWORD_MASK_FOLLOWEING_ERROR)
                {
                    ret = ServoExtraState_FollowingError;
                }
            }
        }break;
        
        case CyclicSyncVelocity:
        case CyclicSyncTorque:
        {
            if(status_word&STATUSWORD_MASK_CSV_CST)
            {
                if(status_word&STATUSWORD_MASK_WARNING)
                {
                    ret = ServoExtraState_Warning;
                }
                else if(status_word&STATUSWORD_MASK_INTERNALLIMITACTIVE)
                {
                    ret = ServoExtraState_InternalLimit;
                }
            }
        }
        break;
        
        default:
            break;
    }
    
    return ret;
}

/*********************************************************
Name:	servomotor_control
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
uint8_t servomotor_control(int slave, ServoRunning *servoParams)
{
    uint16_t status_word = 0, control_word = 0;
    uint8_t running_mode;
    eInstructResult ret = InsRetPending;
    
    struct ServoEcatCtrl *gEcat;
    struct ServoRunningTarget *gCtrl;
        
    gEcat = servoParams->gEcatCtrl;
    gCtrl = servoParams->gControl;
    
    // get the original control_word word
    status_word = inputs[slave]->StatusWord;
    control_word = outputs[slave]->ControlWord;    
    running_mode = inputs[slave]->ModeOfOperationDisplay;

    EC_PRINT("the slave %d status is 0x%04x\r\n", slave, status_word);
    
    // status and parameters deal
    if ((status_word & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_FAULTREACTIONACTIVE) // Fault reaction active
    {
        gServoRunning[slave].gCurStatus = ServoState_Fault;
        control_word = CONTROLWORD_COMMAND_FAULTRESET;
        
        if(gEcat != NULL) 
            gEcat->stateExecute = ServoPhase_Exec;
    }
    else if ((status_word & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_FAULT) // Fault
    {
        gServoRunning[slave].gCurStatus = ServoState_Fault;
        control_word = CONTROLWORD_COMMAND_FAULTRESET;
        
        if(gEcat != NULL) 
            gEcat->stateExecute = ServoPhase_Exec;
    }
    else if ((status_word & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_NOTREADYTOSWITCHON)
    {
        gServoRunning[slave].gCurStatus = ServoState_Init; // No Ready to switch On
    }
    else if ((status_word & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_SWITCHEDONDISABLED)
    {
        gServoRunning[slave].gCurStatus = ServoState_SwitchOnDisabled; // Switch on disabled
        
        if(gEcat != NULL) 
        {
            if (gEcat->stateExecute == ServoPhase_Exec) // 状态切换
            {
                if (gEcat->stateSwitch == ServoWork_ReadyToSwitchOn)
                {
                    control_word = CONTROLWORD_COMMAND_SHUTDOWN;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchedOn)
                {
                    control_word = CONTROLWORD_COMMAND_SHUTDOWN;
                }
                else if (gEcat->stateSwitch == ServoWork_OperationEnabled)
                {
                    control_word = CONTROLWORD_COMMAND_SHUTDOWN;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchOnDisabled)
                {
                    gEcat->stateExecute = ServoPhase_Hold;
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetSucc;
                }
                else
                {
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetFail;
                }
            }
        }
    }
    else if ((status_word & STATUSWORD_MASK_STATE) == STATUSWORD_STATE_READYTOSWITCHON)
    {
        gServoRunning[slave].gCurStatus = ServoState_ReadyToSwitchOn; // Ready to switch On
        
        if(gEcat != NULL) 
        {
            if (gEcat->stateExecute == ServoPhase_Exec) // 状态切换
            {
                if (gEcat->stateSwitch == ServoWork_SwitchOnDisabled)
                {
                    control_word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchedOn)
                {
                    control_word = CONTROLWORD_COMMAND_SWITCHON;
                }
                else if (gEcat->stateSwitch == ServoWork_OperationEnabled)
                {
                    control_word = CONTROLWORD_COMMAND_SWITCHON;
                }
                else if (gEcat->stateSwitch == ServoWork_ReadyToSwitchOn)
                {
                    gEcat->stateExecute = ServoPhase_Hold;
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetSucc;
                }
                else
                {
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetFail;
                }
            }
        }
    }
    else if ((status_word & STATUSWORD_MASK_STATE) == STATUSWORD_STATE_SWITCHEDON)
    {
        gServoRunning[slave].gCurStatus = ServoState_SwitchedOn; // Switched On
        if (gEcat != NULL)
        {
            if (gEcat->stateExecute == ServoPhase_Exec)
            {
                if (gEcat->stateSwitch == ServoWork_ReadyToSwitchOn)
                {
                    control_word = CONTROLWORD_COMMAND_SHUTDOWN;
                }
                else if (gEcat->stateSwitch == ServoWork_OperationEnabled)
                {
                    control_word = CONTROLWORD_COMMAND_SWITCHON_ENABLEOPERATION;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchOnDisabled)
                {
                    control_word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchedOn)
                {
                    if(running_mode != gEcat->runningMode)
                    {
                        outputs[slave]->ModeofOperation = gEcat->runningMode; 
                    }
                    gEcat->stateExecute = ServoPhase_Hold;
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetSucc;
                }
                else
                {
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetFail;
                }
            }
        }
    }
    else if ((status_word & STATUSWORD_MASK_STATE) == STATUSWORD_STATE_OPERATIONENABLED)
    {
        gServoRunning[slave].gCurStatus = ServoState_OperationEnabled; // operation enabled
        if (gEcat != NULL)
        {
            if(gEcat->stateExecute == ServoPhase_Exec)
            {
                if (gEcat->stateSwitch == ServoWork_SwitchOnDisabled)
                {
                    control_word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                }
                else if (gEcat->stateSwitch == ServoWork_ReadyToSwitchOn)
                {
                    control_word = CONTROLWORD_COMMAND_SHUTDOWN;
                }
                else if (gEcat->stateSwitch == ServoWork_SwitchedOn)
                {
                    control_word = CONTROLWORD_COMMAND_DISABLEOPERATION;
                }
                else if (gEcat->stateSwitch == ServoWork_QuickStop)
                {
                    control_word = CONTROLWORD_COMMAND_QUICKSTOP;
                }
                else if (gEcat->stateSwitch == ServoWork_Halt)
                {
                    control_word = CONTROLWORD_COMMAND_HALT;
                }
                else if (gEcat->stateSwitch == ServoWork_OperationEnabled)
                {
                    if(running_mode != gEcat->runningMode)
                    {
                        outputs[slave]->ModeofOperation = gEcat->runningMode; 
                    }
                    gEcat->stateExecute = ServoPhase_Hold;
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetSucc;
                }
                else
                {
                    vPortFree(servoParams->gEcatCtrl);
                    servoParams->gEcatCtrl = NULL;
                    ret = InsRetFail;
                }
            }
        }
    
        
        // Synchronization Running Parameters    
        if(gCtrl != NULL)
        {
            outputs[slave]->ProfileVelocity = gCtrl->profileSpeed;
            outputs[slave]->TargetPostion = gCtrl->targetPosi;
            outputs[slave]->TargetVelocity = gCtrl->targetSpeed;
            outputs[slave]->TargetTorque = gCtrl->targetTorque;
            outputs[slave]->CommandPolarity = gCtrl->commandPolarity;
            
            control_word =  control_word|(gCtrl->extraOpt&0xFFF0);
            if(running_mode == ProfilePosition)
            {
                if ((status_word&STATUSWORD_MASK_SET_POINT_ACKNOWLEDGE) == 0x0000)  //可以更新目标信息
                {
                    control_word =  control_word|(1<< Bit_PP_NewSetPoint);
                }
            }
            vPortFree(servoParams->gControl);
            servoParams->gControl = NULL;
        } 
           
        // ProfilePosition Clear Bit12 Set point acknowledge
        if(running_mode == ProfilePosition)
        {
            if ((status_word&STATUSWORD_MASK_SET_POINT_ACKNOWLEDGE) == 0x1000)
            {
                control_word &= (~(1<<Bit_PP_NewSetPoint));
            }
        }  
    }   
    
    // Analyze servo motor status word
    servoParams->gExtraStatus = servomotor_statusword(running_mode,status_word);
    
    // Synchronization Control Command
    EC_PRINT("the slave %d control word is 0x%02x\r\n", slave, control_word);
    outputs[slave]->ControlWord = control_word;
    
    return ret;
}

/*********************************************************
Name:	ethercat_communication
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int ethercat_salve_communication(void)
{
    int ret, cnt, j, i;

    /* initialise SOEM, bind socket to ifname */
    ret = ec_init("ethercat0");
    if (ret == 0)
    {
        EC_PRINT("ec_init failed");
        return errECAT_Init;
    }

    /* find and auto-config slaves */
    ret = ec_config_init(FALSE);
    if (ret == 0)
    {
        EC_PRINT("No slaves found!\n");

        /* stop SOEM, close socket */
        ec_close();
        return errECAT_CFG;
    }
    EC_PRINT("%d slaves found and configured.\n", ec_slavecount);

    /* Check network setup */
//    ret = ethercat_network_verify();
//    if (ret == 0)
//    {
//        EC_PRINT("Mismatch of network units!\n");
//        return errECAT_Network;
//    }

    /* configure the DC parameter */
    //ec_configdc();

    /* configure the pdo map */
    for (i = 1; i <= ec_slavecount; i++)
    {
        ec_slave[i].PO2SOconfig = object_dirctionary_pdo_configuration;
    }

//    /* synchronization the salver clock */
//    for (i = 1; i <= ec_slavecount; i++)
//    {
//        ec_dcsync0(i, TRUE, 25000000, 0); // SYNC0 on slave 25ms
//    }    
    
    /* IO mapping configuration */
    IOmapSize = ec_config_map(&IOmap);
    EC_PRINT("the io map size is %d!\n", IOmapSize);

    /* wait for all slaves to reach SAFE_OP state */
    ec_statecheck(0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE);
    for (i = 0; i <= ec_slavecount; i++)
    {
        cnt = 210;
        do
        {
            ec_statecheck(i, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE);
        } while (cnt-- && (ec_slave[i].state != EC_STATE_SAFE_OP));
    }
    if (cnt == 0)
    {
        EC_PRINT("Not all slaves reached safe operational state.\n");
        return errECAT_SPState;
    }

#ifdef EC_DEBUG
    /* Print soem information on the mapped network */
    for (cnt = 1; cnt <= ec_slavecount; cnt++)
    {
        EC_PRINT("Slave: %d\t Name: %s\n Output_size: %d bits\n Input_size: %d bits\n State: %d\n Delay: %d[ns]\n Has DC: %d\n",
                 cnt,
                 ec_slave[cnt].name,
                 ec_slave[cnt].Obits,
                 ec_slave[cnt].Ibits,
                 ec_slave[cnt].state,
                 ec_slave[cnt].pdelay,
                 ec_slave[cnt].hasdc);

        EC_PRINT(" Configured address: %x\n", (uint32_t)ec_slave[cnt].configadr);
        EC_PRINT(" Outputs address: %x\n", (uint32_t)ec_slave[cnt].outputs);
        EC_PRINT(" Inputs address: %x\n", (uint32_t)ec_slave[cnt].inputs);

        for (j = 0; j < ec_slave[cnt].FMMUunused; j++)
        {
            EC_PRINT(" FMMU %1d\n Ls:%x\t Ll:%4d\t Lsb:%d\t Leb:%d \t Ps:%x \t Psb:%d \t Ty:%x\t Act:%x\n", j,
                     ec_slave[cnt].FMMU[j].LogStart,
                     ec_slave[cnt].FMMU[j].LogLength,
                     ec_slave[cnt].FMMU[j].LogStartbit,
                     ec_slave[cnt].FMMU[j].LogEndbit,
                     ec_slave[cnt].FMMU[j].PhysStart,
                     ec_slave[cnt].FMMU[j].PhysStartBit,
                     ec_slave[cnt].FMMU[j].FMMUtype,
                     ec_slave[cnt].FMMU[j].FMMUactive);
        }
        EC_PRINT(" FMMUfunc 0:%d 1:%d 2:%d 3:%d\n",
                 ec_slave[cnt].FMMU0func,
                 ec_slave[cnt].FMMU1func,
                 ec_slave[cnt].FMMU2func,
                 ec_slave[cnt].FMMU3func);
    }
#endif

    EC_PRINT("Request operational state for all slaves\n");

    /* request OP state for all slaves */
    for (i = 0; i <= ec_slavecount; i++)
    {
        ec_slave[i].state = EC_STATE_OPERATIONAL;
    }
    
    /* send one valid process data to make outputs in slaves happy */
    ec_send_processdata();
    ec_receive_processdata(EC_TIMEOUTRET);
        
    /* request OP state for all slaves */
    for (i = 1; i <= ec_slavecount; i++)
    {
        ec_writestate(i);
    }
    
    /* wait for all slaves to reach OP state */
    for (i = 1; i <= ec_slavecount; i++)
    {
        cnt = 210;
        do
        {
            ec_send_processdata();
            ec_receive_processdata(EC_TIMEOUTRET);
            ec_statecheck(i, EC_STATE_OPERATIONAL, EC_TIMEOUTRET);
        } while (cnt-- && (ec_slave[i].state != EC_STATE_OPERATIONAL));
    }

    if (cnt > 0)
    {
        EC_PRINT("Operational state reached for all slaves.\n");
        return errECAT_Succ;
    }
    else
    {
        EC_PRINT("Not all slaves reached operational state.\n");
        return errECAT_OPState;
    }
}

/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
/*********************************************************
Name:	ethercat_control_process
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
int ethercat_control_process(void *pvParameters)
{
    int ret, i;    
    uint16_t opt;   
    eEcatMsg ecat_msg;
    struct ServoRegister reg;
    struct ServoEcatCtrl *ctrl;
    struct ServoRunningTarget *run;

    qMsgEcatState = xQueueCreate(3, sizeof(uint8_t));
    
    qMsgServoReg = xQueueCreate(1, sizeof(struct ServoRegister *));
    qMsgServoInfo = xQueueCreate(3, sizeof(struct ServoMessage ));

    ctrl = pvPortMalloc(sizeof(struct ServoEcatCtrl));
    memset(ctrl,0,sizeof(struct ServoEcatCtrl));
    run = pvPortMalloc(sizeof(struct ServoRunningTarget));
    memset(run,0,sizeof(struct ServoRunningTarget));

    for (i = 0; i < ALL_OF_SLAVES; i++)
    {
        qMsgRunningCtrl[i] = xQueueCreate(1, sizeof(struct ServoEcatCtrl));
        qMsgRunningData[i] = xQueueCreate(1, sizeof(struct ServoRunningTarget));
    }

    ecat_msg = EcatInit; // 启动运行
    xQueueSend(qMsgEcatState, &ecat_msg, 1);

    // ethercat hardware configure
    HAL_TIM_Base_Start(&htim12);
    HAL_TIM_Base_Start(&htim5);
    EtherCat_Initial();

    ret = ethercat_salve_communication();
    if (ret != errECAT_Succ)
    {
        ec_readstate();
        for (i = 1; i <= ec_slavecount; i++)
        {
            if (ec_slave[i].state != EC_STATE_OPERATIONAL)
            {
                printf("Slave : %d\n State = 0x%04x\n StatusCode = 0x%04x\n Code = %s\n", i,
                            ec_slave[i].state,
                            ec_slave[i].ALstatuscode,
                            ec_ALstatuscode2string(ec_slave[i].ALstatuscode));
            }
        }

        ecat_msg = EcatNetFail; // ecat 启动失败
        xQueueSend(qMsgEcatState, &ecat_msg, 1);
        while (1)
            ; // 待处理通讯问题
    }
    else
    {
        ecat_msg = EcatNetSucc; // ecat 启动成功
        xQueueSend(qMsgEcatState, &ecat_msg, 1);
    }

    for (i = 0; i < ec_slavecount; i++)
    {
        outputs[i] = (PDO_Output *)ec_slave[i + 1].outputs;
        inputs[i] = (PDO_Input *)ec_slave[i + 1].inputs;

        gServoRunning[i].gCurStatus = ServoState_Init;
    }

    /* servo motor control parameter congfigure */
    for (i = 1; i <= ec_slavecount; i++)
    {
        ethercat_user_parameter_configuration(i);
    }
    
    ecat_msg = EcatParamsCfgSucc;
    xQueueSend(qMsgEcatState, &ecat_msg, 1);
    
    /* create ethercat status check task  */
//    xTaskCreate((TaskFunction_t)ethrecat_status_process,(char *)"ecat_status",(uint16_t)High_STK_SIZE,
//                (void *)NULL,(UBaseType_t)Low_PRIO,(TaskHandle_t *)&Ethercat_Status_Handler);

    ret = xTaskCreate((TaskFunction_t)ethercat_pdo_process, (char *)"ecat_pdo", (uint16_t)High_STK_SIZE,
                (void *)NULL, (UBaseType_t)Highest_PRIO, (TaskHandle_t *)&Ethercat_Status_Handler);
    if(ret == pdPASS)
    {
        ecat_msg = EcatStartSucc;
        xQueueSend(qMsgEcatState, &ecat_msg, 1);        
    }
    else
    {
        ecat_msg = EcatStartFail;
        xQueueSend(qMsgEcatState, &ecat_msg, 1);  
    }
    
    while (1)
    {
        /* 参数设置项 */
        if (xQueueReceive(qMsgServoReg, &reg, 1) == pdTRUE)
        {
            ret = object_dirctionary_write(&reg);
            if (ret > 0)
            {
                ecat_msg = EcatParamsCfgSucc;
                xQueueSend(qMsgEcatState, &ecat_msg, 1);
            }
            else
            {
                ecat_msg = EcatParamsCfgFail;
                xQueueSend(qMsgEcatState, &ecat_msg, 1);
            }
            memset(&reg, 0 , sizeof(struct ServoRegister));
        }

        /* 状态控制项 */
        for (i = 0; i < ALL_OF_SLAVES; i++)
        {
            /* echercat state switch configure */
            if (xQueueReceive(qMsgRunningCtrl[i], ctrl, 0) == pdTRUE)
            {
                if (gServoRunning[i].gEcatCtrl != NULL)
                {
                    vPortFree(gServoRunning[i].gEcatCtrl);
                }
                gServoRunning[i].gEcatCtrl = ctrl;  // 替换新的控制字code

                ctrl = pvPortMalloc(sizeof(struct ServoEcatCtrl));
                memset(ctrl,0,sizeof(struct ServoEcatCtrl));
            }
            
            /* servo motion parameter update */
            if (xQueueReceive(qMsgRunningData[i], run, 0) == pdTRUE)
            {
                if (gServoRunning[i].gControl != NULL)
                {
                    if (gServoRunning[i].gNext != NULL)
                    {
                        vPortFree(gServoRunning[i].gNext);
                    }
                    gServoRunning[i].gNext = run;
                }
                else
                {
                    gServoRunning[i].gControl = run;
                }
                
                run = pvPortMalloc(sizeof(struct ServoRunningTarget));
                memset(run, 0, sizeof(struct ServoRunningTarget));
            }
        }

        vTaskDelay(10);
    }
}

/*********************************************************
Name:	ethercat_pdo_process
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
void ethercat_pdo_process(void *pvParameters)
{
    int ret, i;
    struct ServoMessage msg = {0};  
    eServoExtraStates result;
    
    while (1)
    {
        /* ethercat process */
        ec_send_processdata();
        ec_receive_processdata(EC_TIMEOUTRET3);
        for (i = 0; i < ALL_OF_SLAVES; i++)
        {
            vTaskSuspendAll();
            ret = servomotor_control(i, &gServoRunning[i]);
            xTaskResumeAll();
            if(ret != InsRetPending)
            {
                msg.ins = InsServoCtrl;
                msg.ret = ret;
                msg.id = i;
                msg.type = MsgServo;
                msg.state = gServoRunning[i].gCurStatus;
                xQueueSend(qMsgServoInfo, &msg, 1); 
            }
        }
        vTaskDelay(20);
    }
}

/*********************************************************
Name:	ethrecat_status_process
Funtion:
Input:
Output:
Date:
Author:	ouyang
Other:
*********************************************************/
void ethrecat_status_process(void *pvParameters)
{
    int slave;
    uint8_t currentgroup = 0;
    uint8_t wkc, expectedWKC;
    int inOP;

    inOP = true;

    while (1)
    {
        if (inOP && ((wkc < expectedWKC) || ec_group[currentgroup].docheckstate))
        {
            /* one ore more slaves are not responding */
            ec_group[currentgroup].docheckstate = false;
            ec_readstate();
            for (slave = 1; slave <= ec_slavecount; slave++)
            {
                if ((ec_slave[slave].group == currentgroup) && (ec_slave[slave].state != EC_STATE_OPERATIONAL))
                {
                    ec_group[currentgroup].docheckstate = true;
                    if (ec_slave[slave].state == (EC_STATE_SAFE_OP + EC_STATE_ERROR))
                    {
                        printf("slave %d is in SAFE_OP + ERROR, attempting ack.\n", slave);

                        ec_slave[slave].state = (EC_STATE_SAFE_OP + EC_STATE_ACK);
                        
                        ec_writestate(slave);
                    }
                    else if (ec_slave[slave].state == EC_STATE_SAFE_OP)
                    {
                        printf("slave %d is in SAFE_OP, change to OPERATIONAL.\n", slave);

                        ec_slave[slave].state = EC_STATE_OPERATIONAL;
                        
                        ec_writestate(slave);
                    }
                    else if (ec_slave[slave].state > EC_STATE_NONE)
                    {
                        if (ec_reconfig_slave(slave, EC_TIMEOUTRET))
                        {
                            ec_slave[slave].islost = false;
                            printf("slave %d reconfigured\n", slave);
                        }
                    }
                    else if (!ec_slave[slave].islost)
                    {
                        /* re-check state */
                        ec_statecheck(slave, EC_STATE_OPERATIONAL, EC_TIMEOUTRET);
                        
                        if (ec_slave[slave].state == EC_STATE_NONE)
                        {
                            ec_slave[slave].islost = true;
                            printf("slave %d lost\n", slave);
                        }
                    }
                }

                /* slave lost measure */
                if (ec_slave[slave].islost)
                {
                    if (ec_slave[slave].state == EC_STATE_NONE)
                    {
                        if (ec_recover_slave(slave, EC_TIMEOUTRET))
                        {
                            ec_slave[slave].islost = false;
                            printf("slave %d recovered\n", slave);
                        }
                    }
                    else
                    {
                        ec_slave[slave].islost = false;
                        printf("slave %d found\n", slave);
                    }
                }
            }

            if (!ec_group[currentgroup].docheckstate)
            {
                printf("all slaves resumed OPERATIONAL.\n");
            }
        }
        vTaskDelay(10000);
    }
}

/* USER CODE END 2 */

/******************************** END THE FILE *******************************/
