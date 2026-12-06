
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
#include "ctrl_tim.h"
#include "app_motion.h"

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CONTROLWORD_MASK_STATE_COMMAND 0x000FU // 位 0..3 为 CiA 402 状态控制位
#define CONTROLWORD_MASK_ENABLE_HALT 0x010FU // 位 0..3 为状态命令，位 8 为 Halt
#define CONTROLWORD_MASK_PP_OPTIONS 0x0060U // PP 位 5 为立即更新，位 6 为相对定位
#define ETHERCAT_AL_STATE_MASK 0x000FU // 状态在低四位，AL Error 由 EC_STATE_ERROR 单独判定
#define ETHERCAT_NS_PER_SECOND 1000000000LL
#define ETHERCAT_DC_ARR_LIMIT_DIV 50U // 单周期最多调整标称周期的 2%
#define ETHERCAT_DC_KP_DIV 5LL
#define ETHERCAT_DC_KI_DIV 200LL
#define ETHERCAT_DC_INTEGRAL_LIMIT_NS 1000000
#define ETHERCAT_DC_CYCLE_NS      1000000U
#define ETHERCAT_DC_SYNC0_SHIFT_NS 500000U
#define ETHERCAT_DC_SM_SHIFT_NS    500000U
#define ETHERCAT_DC_TX_PHASE_NS   300000
#define ETHERCAT_DC_COPY_TIME_NS  62500U
#define ETHERCAT_DC_RX_MARGIN_NS  50000U
#define ETHERCAT_DC_LOCK_ERROR_NS 10000
#define ETHERCAT_DC_UNLOCK_ERROR_NS 40000
#define ETHERCAT_DC_LOCK_CYCLES   50U
#define ETHERCAT_DC_BAD_CYCLES    5U
#define ETHERCAT_WKC_BAD_CYCLES   3U
#define ETHERCAT_AL_BUDGET_US     75U
#define ETHERCAT_AL_POLL_CYCLES   10U
#define ETHERCAT_FAULT_RETRIES    3U
#define ETHERCAT_FAULT_RESET_WAIT_CYCLES 100U
#define ETHERCAT_DC_WARMUP_CYCLES 2000U
#define ETHERCAT_OP_WAIT_CYCLES   2000U

#if ETHERCAT_PDO_RX_BUDGET_US <= ETHERCAT_AL_BUDGET_US || ETHERCAT_PDO_RX_BUDGET_US >= 1000U
#error Invalid EtherCAT cyclic receive budget
#endif

typedef enum
{
    EthercatBus_Cyclic,
    EthercatBus_StopPending,
    EthercatBus_Recovery,
} eEthercatBus;

/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
    EcatOp_WaitDcLock = 0,
    EcatOp_WaitOpConfirm,
    EcatOp_Running,
} eEthercatOpState;

// 仅 PDO 任务读写，每次重建链路都从第一站重新确认。
struct EthercatOpContext
{
    eEthercatOpState state;
    uint32_t wait_cycles;
    uint32_t poll_cycles;
    int poll_slave;
    int confirmed;
};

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
static const uint32_t RxPdo_config[] = {0x60400010, 0x60600008, 0x607A0020, 0x60810020, 0x60FF0020, 0x60710010};
static const uint32_t TxPdo_config[] = {0x60410010, 0x60640020, 0x606C0020, 0x60770010, 0x60610008, 0x603F0010};

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
/* EtherCat parameter list */
__ALIGNED(32) char IOmap[512] = {0};
int IOmapSize = 0;

PDO_Input *inputs[ALL_OF_SLAVES] = {NULL};
PDO_Output *outputs[ALL_OF_SLAVES] = {NULL};

ServoRunning gServoRunning[ALL_OF_SLAVES] = {0};

/* task parameter list */
TaskHandle_t Ethercat_Control_Handler;
TaskHandle_t Ethercat_Process_Handler;
volatile uint32_t gEthercatTimerSequence;
TaskHandle_t Ethercat_Status_Handler;

QueueHandle_t qMsgEcatState = NULL;
QueueHandle_t qMsgServoReg = NULL;
QueueHandle_t qMsgServoInfo = NULL;

QueueHandle_t qMsgRunningCtrl[ALL_OF_SLAVES] = {NULL};
QueueHandle_t qMsgRunningData[ALL_OF_SLAVES] = {NULL};

static struct
{
    // 控制任务独写发布槽及版本，PDO 任务读取。
    struct ServoEcatCtrl ctrl_slots[2];
    struct ServoRunningTarget target_slots[2];
    uint32_t ctrl_target_version[2];
    volatile uint32_t ctrl_version;
    volatile uint32_t target_version;
    // PDO 任务独占已消费版本与当前指令。
    uint32_t ctrl_seen;
    uint32_t target_seen;
    struct ServoEcatCtrl ctrl_active;
    struct ServoRunningTarget target_active;
    // 仅总线初始化或恢复时配置任务读写。
    uint8_t pdo_configured;
    // PDO 任务独占故障重试和模式握手状态。
    uint8_t fault_latched;
    uint8_t fault_retries;
    uint8_t reset_wait;
    uint8_t csp_aligned;
    uint8_t pp_await_ack;
} sAxisCtx[ALL_OF_SLAVES];

static struct
{
    // PDO 发布结果，控制任务读取。
    struct ServoMessage result;
    volatile uint32_t result_version;
    // 控制、PDO、恢复任务按总线状态移交所有权。
    volatile eEthercatBus bus;
    // 运行期关闭非周期维护，仅供诊断读取。
    volatile uint32_t can_service;
    // 恢复任务交还总线前递增，PDO 读取。
    volatile uint32_t epoch;
    // PDO 更新锁定状态及故障版本，控制任务读取。
    volatile uint32_t dc_locked;
    volatile uint32_t op_ready;
    volatile uint32_t fault_version;
    // 初始化或恢复时配置，周期运行时只读。
    int safeop_wkc;
    int expected_wkc;
    // PDO 任务写，诊断任务和 Watch 读取。
    struct
    {
        volatile int wkc;
        volatile uint32_t wkc_loss;
        volatile uint32_t missed_cycles;
        volatile int32_t dc_phase_min;
        volatile int32_t dc_phase_max;
        volatile int32_t dc_arr_adjust;
        volatile uint32_t dc_arr_clamps;
    } diag;
} sMasterCtx;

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
    int slave;

    if ((ec_slavecount != ALL_OF_SLAVES) ||
        ((size_t)ec_slavecount * (sizeof(PDO_Input) + sizeof(PDO_Output)) > sizeof(IOmap)))
    {
        return false;
    }
    for (slave = 1; slave <= ec_slavecount; slave++)
    {
        if ((strncmp(ec_slave[slave].name, "SGDXS-", 6U) != 0) &&
            (strcmp(ec_slave[slave].name, servo_hc) != 0))
        {
            printf("Unsupported EtherCAT slave %d: %s\n", slave, ec_slave[slave].name);
            return false;
        }
    }
    return true;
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
    uint16_t slave = (uint16_t)reg->id + 1U;
    int size = reg->size;
    uint32_t value = 0U;
    uint32_t mask;

    if ((slave < 1U) || (slave > (uint16_t)ec_slavecount) || (size < 1) || (size > 4) ||
        (reg->main_addr == 0x607EU) ||
        ((reg->main_addr >= 0x1600U) && (reg->main_addr <= 0x1C33U)))
    {
        return false;
    }
    mask = UINT32_MAX >> (32 - size * 8);
    return (ec_SDOwrite(slave, reg->main_addr, reg->sub_addr, FALSE, size, &reg->value, EC_TIMEOUTRXM) > 0) &&
           (ec_SDOread(slave, reg->main_addr, reg->sub_addr, FALSE, &size, &value, EC_TIMEOUTRXM) > 0) &&
           (size == reg->size) && ((value & mask) == (reg->value & mask));
}

/*********************************************************
Name:    ethercat_sdo_verify
Funtion: 写入并回读配置对象
Input:   slave 从站，index 和 subindex 对象地址，size 字节数，value 写入值
Output:  对象配置是否成功
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static int ethercat_sdo_verify(uint16_t slave, uint16_t index, uint8_t subindex,
                               int size, uint32_t value)
{
    int read_size = size;
    uint32_t read_value = 0U;
    int write_wkc = ec_SDOwrite(slave, index, subindex, FALSE, size, &value, EC_TIMEOUTRXM);
    int read_wkc = ec_SDOread(slave, index, subindex, FALSE, &read_size, &read_value, EC_TIMEOUTRXM);

    if ((write_wkc <= 0) || (read_wkc <= 0) || (read_size != size) || (read_value != value))
    {
        printf("EtherCAT %s slave %u %04x:%02x write=%d read=%d value=%lu expected=%lu\n",
               ec_slave[slave].name, (unsigned)slave, (unsigned)index, (unsigned)subindex,
               write_wkc, read_wkc, (unsigned long)read_value, (unsigned long)value);
        while (ec_iserror())
        {
            printf("%s", ec_elist2string());
        }
        return false;
    }
    return true;
}

/*********************************************************
Name:    ethercat_pdo_map_verify
Funtion: 配置并回读一个 PDO 及其 SM 分配
Input:   slave 从站，assignment SM 分配，mapping PDO，entries 条目，count 数量
Output:  映射是否成功
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static int ethercat_pdo_map_verify(uint16_t slave, uint16_t assignment, uint16_t mapping,
                                   const uint32_t *entries, uint8_t count)
{
    uint8_t i, zero = 0U;

    if ((ec_SDOwrite(slave, assignment, 0U, FALSE, 1, &zero, EC_TIMEOUTRXM) <= 0) ||
        (ec_SDOwrite(slave, mapping, 0U, FALSE, 1, &zero, EC_TIMEOUTRXM) <= 0))
    {
        return false;
    }
    for (i = 0U; i < count; i++)
    {
        if (!ethercat_sdo_verify(slave, mapping, i + 1U, 4, entries[i]))
        {
            return false;
        }
    }
    return ethercat_sdo_verify(slave, mapping, 0U, 1, count) &&
           ethercat_sdo_verify(slave, assignment, 1U, 2, mapping) &&
           ethercat_sdo_verify(slave, assignment, 0U, 1, 1U);
}

/*********************************************************
Name:    object_dirctionary_pdo_configuration
Funtion: 设置 PDO 和 PreOP 同步对象
Input:   slave SOEM 从站地址
Output:  配置是否成功
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int object_dirctionary_pdo_configuration(uint16_t slave)
{
    sAxisCtx[slave - 1U].pdo_configured = 0U;
    if (!ethercat_pdo_map_verify(slave, 0x1C12U, 0x1600U, RxPdo_config,
                                 sizeof(RxPdo_config) / sizeof(RxPdo_config[0])) ||
        !ethercat_pdo_map_verify(slave, 0x1C13U, 0x1A00U, TxPdo_config,
                                 sizeof(TxPdo_config) / sizeof(TxPdo_config[0])))
    {
        printf("EtherCAT slave %u PDO mapping failed\n", (unsigned)slave);
        return false;
    }
    if (strncmp(ec_slave[slave].name, "SGDXS-", 6U) == 0)
    {
        if (!ethercat_sdo_verify(slave, 0x60C2U, 2U, 1, (uint8_t)-3) ||
            !ethercat_sdo_verify(slave, 0x60C2U, 1U, 1, 1U))
        {
            return false;
        }
        // 写移相失败时保留固件值，记录写入和回读结果
        (void)ethercat_sdo_verify(slave, 0x1C32U, 3U, 4, ETHERCAT_DC_SM_SHIFT_NS);
        (void)ethercat_sdo_verify(slave, 0x1C33U, 3U, 4, ETHERCAT_DC_SM_SHIFT_NS);
    }
    if (!ec_slave[slave].hasdc)
    {
        return false;
    }
    ec_dcsync0(slave, TRUE, ETHERCAT_DC_CYCLE_NS, ETHERCAT_DC_SYNC0_SHIFT_NS);
    sAxisCtx[slave - 1U].pdo_configured = 1U;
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
	ec_SDOwrite(slave, 0x607F, 0x00, FALSE, sizeof(u32val), &u32val, EC_TIMEOUTRXM);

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
    PDO_Input *input = inputs[slave];
    PDO_Output *output = outputs[slave];
    struct ServoEcatCtrl *command = servoParams->gEcatCtrl;
    struct ServoRunningTarget *target = servoParams->gControl;
    uint16_t status = input->StatusWord;
    // SwitchOnDisabled 忽略位 5，统一解码后供状态上报及控制字分支使用。
    uint16_t state = ((status & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_SWITCHEDONDISABLED) ?
                     STATUSWORD_STATE_SWITCHEDONDISABLED : (status & STATUSWORD_MASK_STATE);
    uint16_t word = output->ControlWord;
    int mode = input->ModeOfOperationDisplay;
    eServoStates previous_state = servoParams->gCurStatus;
    uint8_t result = InsRetPending;
    int32_t position;
    int64_t step;
    int motion_result;

    servoParams->gActualPosition = input->PositionActualValue;
    servoParams->gActualVelocity = input->VelocityActualValue;
    servoParams->gExtraStatus = (eServoExtraStates)servomotor_statusword(mode, status);
    // 锁存故障，仅在明确复位请求后进行有限次边沿重试。
    if (((status & STATUSWORD_MASK_FAULT) != 0U) ||
        ((mode == CyclicSyncPosition) && ((status & STATUSWORD_MASK_FOLLOWEING_ERROR) != 0U)))
    {
        servoParams->gCurStatus = ServoState_Fault;
        if (sAxisCtx[slave].fault_latched == 0U)
        {
            sMasterCtx.fault_version++;
        }
        sAxisCtx[slave].fault_latched = 1U;
        word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
        if ((command != NULL) && (command->stateSwitch == ServoWork_SwitchOnDisabled) &&
            (command->stateExecute == ServoPhase_Exec) &&
            ((status & STATUSWORD_MASK_INIT) == STATUSWORD_STATE_FAULT))
        {
            if (sAxisCtx[slave].reset_wait != 0U)
            {
                if (--sAxisCtx[slave].reset_wait == 0U)
                {
                    result = InsRetFail;
                }
            }
            else if (sAxisCtx[slave].fault_retries < ETHERCAT_FAULT_RETRIES)
            {
                word = CONTROLWORD_COMMAND_FAULTRESET;
                sAxisCtx[slave].fault_retries++;
                sAxisCtx[slave].reset_wait = ETHERCAT_FAULT_RESET_WAIT_CYCLES;
            }
            else
            {
                result = InsRetFail;
            }
        }
        else if ((command != NULL) &&
                 ((command->stateSwitch != ServoWork_SwitchOnDisabled) || (command->stateExecute == ServoPhase_Hold)))
        {
            result = InsRetFail;
        }
    }
    else
    {
        switch (state)
        {
            case STATUSWORD_STATE_SWITCHEDONDISABLED:
                servoParams->gCurStatus = ServoState_SwitchOnDisabled;
                sAxisCtx[slave].fault_retries = 0U;
                sAxisCtx[slave].reset_wait = 0U;
                break;
            case STATUSWORD_STATE_READYTOSWITCHON:
                servoParams->gCurStatus = ServoState_ReadyToSwitchOn;
                break;
            case STATUSWORD_STATE_SWITCHEDON:
                servoParams->gCurStatus = ServoState_SwitchedOn;
                break;
            case STATUSWORD_STATE_OPERATIONENABLED:
                servoParams->gCurStatus = ServoState_OperationEnabled;
                break;
            case STATUSWORD_STATE_QUICKSTOPACTIVE:
                servoParams->gCurStatus = ServoState_Halt;
                break;
            default:
                servoParams->gCurStatus = ServoState_Init;
                break;
        }

        if ((command == NULL) && (previous_state == ServoState_OperationEnabled) &&
            ((state != STATUSWORD_STATE_OPERATIONENABLED) || (mode != output->ModeofOperation)))
        {
            sAxisCtx[slave].fault_latched = 1U;
            sMasterCtx.fault_version++;
        }

        if ((command != NULL) && (command->stateSwitch == ServoWork_SwitchOnDisabled))
        {
            word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
            if (state == STATUSWORD_STATE_SWITCHEDONDISABLED)
            {
                sAxisCtx[slave].fault_latched = 0U;
                result = InsRetSucc;
            }
        }
        else if (sAxisCtx[slave].fault_latched != 0U)
        {
            word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
            result = InsRetFail;
        }
        else if (command != NULL)
        {
            // 按反馈状态推进 CiA 402 使能序列。
            switch (command->stateSwitch)
            {
                case ServoWork_ReadyToSwitchOn:
                    word = CONTROLWORD_COMMAND_SHUTDOWN;
                    if (state == STATUSWORD_STATE_READYTOSWITCHON)
                    {
                        result = InsRetSucc;
                    }
                    break;
                case ServoWork_SwitchedOn:
                case ServoWork_OperationEnabled:
                    if (state == STATUSWORD_STATE_SWITCHEDONDISABLED)
                    {
                        word = CONTROLWORD_COMMAND_SHUTDOWN;
                    }
                    else if (state == STATUSWORD_STATE_READYTOSWITCHON)
                    {
                        word = CONTROLWORD_COMMAND_SWITCHON;
                    }
                    else if (state == STATUSWORD_STATE_SWITCHEDON)
                    {
                        word = CONTROLWORD_COMMAND_SWITCHON;
                        if (command->runningMode == CyclicSyncPosition)
                        {
                            // 写模式和写使能控制字之前都使用本周期实际位置
                            output->TargetPostion = input->PositionActualValue;
                            motion_csp_align(input->PositionActualValue);
                            sAxisCtx[slave].csp_aligned = (mode == CyclicSyncPosition);
                        }
                        if (command->runningMode != 0)
                        {
                            if (output->ModeofOperation != (int8_t)command->runningMode)
                            {
                                output->ProfileVelocity = 0U;
                                output->TargetVelocity = 0;
                                output->TargetTorque = 0;
                                output->TargetPostion = input->PositionActualValue;
                            }
                            output->ModeofOperation = (int8_t)command->runningMode;
                        }
                        if (command->stateSwitch == ServoWork_SwitchedOn)
                        {
                            result = InsRetSucc;
                        }
                        else if ((mode == (int)command->runningMode) &&
                                 (sMasterCtx.dc_locked != 0U) && (sMasterCtx.op_ready != 0U))
                        {
                            word = CONTROLWORD_COMMAND_ENABLEOPERATION;
                        }
                    }
                    else if (state == STATUSWORD_STATE_OPERATIONENABLED)
                    {
                        if ((command->stateSwitch == ServoWork_SwitchedOn) ||
                            (mode != (int)command->runningMode))
                        {
                            word = CONTROLWORD_COMMAND_DISABLEOPERATION;
                        }
                        else
                        {
                            word &= (uint16_t)~CONTROLWORD_COMMAND_HALT;
                            result = InsRetSucc;
                        }
                    }
                    break;
                case ServoWork_QuickStop:
                    word = CONTROLWORD_COMMAND_QUICKSTOP;
                    if (state == STATUSWORD_STATE_QUICKSTOPACTIVE)
                    {
                        result = InsRetSucc;
                    }
                    break;
                case ServoWork_Halt:
                    word |= CONTROLWORD_COMMAND_HALT;
                    result = InsRetSucc;
                    break;
                default:
                    word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                    result = InsRetFail;
                    break;
            }
        }
    }

    // 使能且未暂停时检查 CSP 对齐，限制单周期位置增量。
    if ((state == STATUSWORD_STATE_OPERATIONENABLED) && ((word & CONTROLWORD_MASK_ENABLE_HALT) == CONTROLWORD_COMMAND_ENABLEOPERATION) &&
        (sAxisCtx[slave].fault_latched == 0U))
    {
        if ((mode == CyclicSyncPosition) && (output->ModeofOperation == CyclicSyncPosition) &&
            (sMasterCtx.dc_locked != 0U) && (sMasterCtx.op_ready != 0U) && (sAxisCtx[slave].csp_aligned != 0U))
        {
            position = output->TargetPostion;
            motion_result = motion_csp_step(input->PositionActualValue, input->VelocityActualValue, &position);
            if ((motion_result == 0) && (target != NULL))
            {
                position = target->targetPosi;
            }
            servoParams->gControl = NULL;
            step = (int64_t)position - output->TargetPostion;
            if ((motion_result < 0) || (step > (int64_t)ETHERCAT_CSP_MAX_STEP) ||
                (step < -(int64_t)ETHERCAT_CSP_MAX_STEP))
            {
                sAxisCtx[slave].fault_latched = 1U;
                sMasterCtx.fault_version++;
                word = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                result = InsRetFail;
            }
            else
            {
                output->TargetPostion = position;
            }
        }
        else if ((mode != CyclicSyncPosition) && (mode == output->ModeofOperation))
        {
            if ((mode == ProfilePosition) && (sAxisCtx[slave].pp_await_ack != 0U))
            {
                if ((status & STATUSWORD_MASK_SET_POINT_ACKNOWLEDGE) != 0U)
                {
                    word &= (uint16_t)~(1U << Bit_PP_NewSetPoint);
                    sAxisCtx[slave].pp_await_ack = 0U;
                }
            }
            else if ((target != NULL) && ((mode != ProfilePosition) ||
                     ((status & STATUSWORD_MASK_SET_POINT_ACKNOWLEDGE) == 0U)))
            {
                output->ProfileVelocity = (target->profileSpeed > 0) ? (uint32_t)target->profileSpeed : 0U;
                output->TargetPostion = target->targetPosi;
                output->TargetVelocity = target->targetSpeed;
                output->TargetTorque = (int16_t)target->targetTorque;
                if (mode == ProfilePosition)
                {
                    word = (uint16_t)((word & CONTROLWORD_MASK_STATE_COMMAND) | (target->extraOpt & CONTROLWORD_MASK_PP_OPTIONS) |
                                      (1U << Bit_PP_NewSetPoint));
                    sAxisCtx[slave].pp_await_ack = 1U;
                }
                servoParams->gControl = NULL;
            }
        }
    }

    if ((sAxisCtx[slave].fault_latched != 0U) ||
        ((state == STATUSWORD_STATE_OPERATIONENABLED) && ((word & CONTROLWORD_MASK_ENABLE_HALT) != CONTROLWORD_COMMAND_ENABLEOPERATION)))
    {
        motion_csp_stop();
        sAxisCtx[slave].csp_aligned = 0U;
        sAxisCtx[slave].pp_await_ack = 0U;
        if ((sAxisCtx[slave].fault_latched != 0U) || (command == NULL) ||
            (command->stateSwitch != ServoWork_OperationEnabled))
        {
            servoParams->gControl = NULL;
        }
    }
    if (result != InsRetPending)
    {
        servoParams->gEcatCtrl = NULL;
    }
    output->ControlWord = word;
    return result;
}

/*********************************************************
Name:    ethercat_dc_readback
Funtion: 核对同步类型、周期及安川插补周期
Input:   slave 从站地址
Output:  配置是否有效
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static int ethercat_dc_readback(uint16_t slave)
{
    uint16_t index, sync_type;
    uint32_t period, shift;
    uint8_t time_units;
    int8_t exponent;
    int size;

    for (index = 0x1C32U; index <= 0x1C33U; index++)
    {
        size = sizeof(sync_type);
        if ((ec_SDOread(slave, index, 1U, FALSE, &size, &sync_type, EC_TIMEOUTRXM) <= 0) ||
            (size != (int)sizeof(sync_type)) ||
            ((sync_type != 2U) && !((index == 0x1C33U) && (sync_type == 0x0022U))))
        {
            printf("EtherCAT slave %u %04x:01 is not DC Sync0\n", (unsigned)slave, (unsigned)index);
            return false;
        }
        size = sizeof(period);
        if ((ec_SDOread(slave, index, 2U, FALSE, &size, &period, EC_TIMEOUTRXM) <= 0) ||
            (size != (int)sizeof(period)) || (period != ETHERCAT_DC_CYCLE_NS))
        {
            printf("EtherCAT slave %u %04x:02 is not 1 ms\n", (unsigned)slave, (unsigned)index);
            return false;
        }
    }

    if (strncmp(ec_slave[slave].name, "SGDXS-", 6U) == 0)
    {
        size = sizeof(time_units);
        if ((ec_SDOread(slave, 0x60C2U, 1U, FALSE, &size, &time_units, EC_TIMEOUTRXM) <= 0) ||
            (size != (int)sizeof(time_units)))
        {
            return false;
        }
        size = sizeof(exponent);
        if ((ec_SDOread(slave, 0x60C2U, 2U, FALSE, &size, &exponent, EC_TIMEOUTRXM) <= 0) ||
            (size != (int)sizeof(exponent)) ||
            !(((time_units == 1U) && (exponent == -3)) || ((time_units == 10U) && (exponent == -4)) ||
              ((time_units == 100U) && (exponent == -5))))
        {
            printf("EtherCAT slave %u 60C2 effective period is not 1 ms\n", (unsigned)slave);
            return false;
        }

        for (index = 0x1C32U; index <= 0x1C33U; index++)
        {
            size = sizeof(shift);
            if ((ec_SDOread(slave, index, 3U, FALSE, &size, &shift, EC_TIMEOUTRXM) <= 0) ||
                (size != (int)sizeof(shift)))
            {
                printf("EtherCAT slave %u cannot verify %04x:03\n", (unsigned)slave, (unsigned)index);
                return false;
            }
            if (shift != ETHERCAT_DC_SM_SHIFT_NS)
            {
                printf("EtherCAT slave %u %04x:03 using drive shift %lu ns\n", (unsigned)slave,
                       (unsigned)index, (unsigned long)shift);
            }
            // 发包相位在前一个 SYNC0 后 800us，确认输入锁存和复制完成
            if ((index == 0x1C33U) &&
                (shift > ETHERCAT_DC_CYCLE_NS + ETHERCAT_DC_TX_PHASE_NS - ETHERCAT_DC_SYNC0_SHIFT_NS -
                         ETHERCAT_DC_COPY_TIME_NS - ETHERCAT_DC_RX_MARGIN_NS))
            {
                printf("EtherCAT slave %u input shift exceeds receive phase margin\n", (unsigned)slave);
                return false;
            }
        }
    }
    return true;
}

/*********************************************************
Name:    ethercat_salve_communication
Funtion: 配置分布时钟和过程映射，在 SAFE_OP 向周期任务移交总线
Input:   无
Output:  EtherCAT 初始化结果
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int ethercat_salve_communication(void)
{
    int slave;

    if (ec_init("ethercat0") == 0)
    {
        return errECAT_Init;
    }
    if (ec_config_init(FALSE) <= 0)
    {
        return errECAT_CFG;
    }
    if (!ethercat_network_verify())
    {
        return errECAT_Network;
    }

    if (!ec_configdc())
    {
        return errECAT_CFG;
    }
    for (slave = 1; slave <= ec_slavecount; slave++)
    {
        sAxisCtx[slave - 1].pdo_configured = 0U;
        ec_slave[slave].PO2SOconfig = object_dirctionary_pdo_configuration;
    }
    IOmapSize = ec_config_map(IOmap);
    for (slave = 1; slave <= ec_slavecount; slave++)
    {
        if ((IOmapSize <= 0) || ((size_t)IOmapSize > sizeof(IOmap)) ||
            (sAxisCtx[slave - 1].pdo_configured == 0U) ||
            (ec_slave[slave].Obits != sizeof(PDO_Output) * 8U) ||
            (ec_slave[slave].Ibits != sizeof(PDO_Input) * 8U) ||
            (ec_slave[slave].Ostartbit != 0U) || (ec_slave[slave].Istartbit != 0U))
        {
            printf("EtherCAT slave %d invalid PDO layout (%u/%u bits)\n", slave,
                   (unsigned)ec_slave[slave].Obits, (unsigned)ec_slave[slave].Ibits);
            return errECAT_CFG;
        }
    }

    if (ec_statecheck(0U, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE) != EC_STATE_SAFE_OP)
    {
        return errECAT_SPState;
    }
    for (slave = 1; slave <= ec_slavecount; slave++)
    {
        if (!ethercat_dc_readback((uint16_t)slave))
        {
            return errECAT_CFG;
        }
        outputs[slave - 1] = (PDO_Output *)ec_slave[slave].outputs;
        inputs[slave - 1] = (PDO_Input *)ec_slave[slave].inputs;
        memset(outputs[slave - 1], 0, sizeof(PDO_Output));
    }

    sMasterCtx.can_service = 0U;
    sMasterCtx.safeop_wkc = ec_group[0].inputsWKC;
    sMasterCtx.expected_wkc = ec_group[0].outputsWKC * 2 + ec_group[0].inputsWKC;
    return errECAT_Succ;
}

/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
/*********************************************************
Name:    ethercat_publish_state
Funtion: 向运动任务发布网络状态
Input:   state 网络状态
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static BaseType_t ethercat_publish_state(eEcatMsg state)
{
    uint8_t message = (uint8_t)state;

    return xQueueSend(qMsgEcatState, &message, 0U);
}

/*********************************************************
Name:    ethercat_control_process
Funtion: 初始化主站并桥接非实时命令
Input:   pvParameters FreeRTOS 任务参数
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethercat_control_process(void *pvParameters)
{
    struct ServoMessage result = {0};
    uint32_t result_seen = 0U, fault_seen = 0U, version;
    uint8_t started = 0U, result_pending = 0U;
    int slave, init_result;

    (void)pvParameters;
    qMsgEcatState = xQueueCreate(4, sizeof(uint8_t));
    qMsgServoReg = xQueueCreate(1, sizeof(struct ServoRegister));
    qMsgServoInfo = xQueueCreate(3, sizeof(struct ServoMessage));
    configASSERT(qMsgEcatState && qMsgServoReg && qMsgServoInfo);
    for (slave = 0; slave < ALL_OF_SLAVES; slave++)
    {
        qMsgRunningCtrl[slave] = xQueueCreate(1, sizeof(struct ServoEcatCtrl));
        qMsgRunningData[slave] = xQueueCreate(1, sizeof(struct ServoRunningTarget));
        configASSERT(qMsgRunningCtrl[slave] && qMsgRunningData[slave]);
    }

    ethercat_publish_state(EcatInit);
    HAL_TIM_Base_Start(&htim12);
    HAL_TIM_Base_Start(&htim5);
    EtherCat_Initial();
    init_result = ethercat_salve_communication();
    if (init_result != errECAT_Succ)
    {
        printf("EtherCAT initialization failed: %d\n", init_result);
        ethercat_publish_state(EcatNetFail);
        vTaskDelete(NULL);
        return;
    }
    ethercat_publish_state(EcatNetSucc);
    ethercat_publish_state(EcatParamsCfgSucc);
    if ((xTaskCreate(ethrecat_status_process, "ecat_status", High_STK_SIZE, NULL,
                     Low_PRIO, &Ethercat_Status_Handler) != pdPASS) ||
        (xTaskCreate(ethercat_pdo_process, "ecat_pdo", High_STK_SIZE, NULL,
                     Highest_PRIO, &Ethercat_Process_Handler) != pdPASS))
    {
        if (Ethercat_Status_Handler != NULL)
        {
            vTaskDelete(Ethercat_Status_Handler);
        }
        ethercat_publish_state(EcatStartFail);
        vTaskDelete(NULL);
        return;
    }
    ethercat_timer_start();

    while (1)
    {
        if ((started == 0U) && (sMasterCtx.dc_locked != 0U) && (sMasterCtx.op_ready != 0U))
        {
            started = (ethercat_publish_state(EcatStartSucc) == pdTRUE);
        }
        if (fault_seen != sMasterCtx.fault_version)
        {
            if (sMasterCtx.dc_locked == 0U)
            {
                started = 0U;
            }
            version = sMasterCtx.fault_version;
            if (ethercat_publish_state(EcatRunningFail) == pdTRUE)
            {
                fault_seen = version;
            }
        }
        if ((result_pending == 0U) && (result_seen != sMasterCtx.result_version))
        {
            taskENTER_CRITICAL();
            result = sMasterCtx.result;
            result_seen = sMasterCtx.result_version;
            taskEXIT_CRITICAL();
            result_pending = 1U;
        }
        if ((result_pending != 0U) && (xQueueSend(qMsgServoInfo, &result, 0U) == pdTRUE))
        {
            result_pending = 0U;
        }
        for (slave = 0; slave < ALL_OF_SLAVES; slave++)
        {
            version = sAxisCtx[slave].ctrl_version + 1U;
            if (xQueueReceive(qMsgRunningCtrl[slave], &sAxisCtx[slave].ctrl_slots[version & 1U], 0U) == pdTRUE)
            {
                sAxisCtx[slave].ctrl_target_version[version & 1U] = sAxisCtx[slave].target_version;
                // 单核单生产者先写备用槽；高优先级 PDO 每周期最多采纳一次。
                __DMB();
                sAxisCtx[slave].ctrl_version = version;
            }
            version = sAxisCtx[slave].target_version + 1U;
            if (xQueueReceive(qMsgRunningData[slave], &sAxisCtx[slave].target_slots[version & 1U], 0U) == pdTRUE)
            {
                // 单核单生产者先写备用槽；高优先级 PDO 每周期最多采纳一次。
                __DMB();
                sAxisCtx[slave].target_version = version;
            }
        }
        vTaskDelay(1U);
    }
}

/*********************************************************
Name:    ethercat_dc_adjust
Funtion: 根据参考时钟更新主站周期
Input:   dc_time 参考时钟，integral 积分项
Output:  折返后的相位误差
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static int32_t ethercat_dc_adjust(int64_t dc_time, int32_t *integral)
{
    const int32_t cycle = (int32_t)ETHERCAT_DC_CYCLE_NS;
    const int32_t limit = (int32_t)(ETHERCAT_TIM_COUNTER_HZ / 1000U / ETHERCAT_DC_ARR_LIMIT_DIV);
    int32_t phase = (int32_t)(dc_time % cycle) - ETHERCAT_DC_TX_PHASE_NS;
    int32_t adjust;

    if (phase > cycle / 2)
    {
        phase -= cycle;
    }
    else if (phase < -cycle / 2)
    {
        phase += cycle;
    }
    // 每 1 ms 采样一次：比例取相差的 1/5，积分取累计相差的 1/200。
    // 两项独立由 ns 换算为 tick，先以有符号 64 位相乘，再截断。
    adjust = (int32_t)(-(int64_t)phase * ETHERCAT_TIM_COUNTER_HZ /
                       (ETHERCAT_NS_PER_SECOND * ETHERCAT_DC_KP_DIV) -
                       (int64_t)*integral * ETHERCAT_TIM_COUNTER_HZ /
                       (ETHERCAT_NS_PER_SECOND * ETHERCAT_DC_KI_DIV));
    if ((adjust > limit) || (adjust < -limit))
    {
        sMasterCtx.diag.dc_arr_clamps++;
        adjust = (adjust > 0) ? limit : -limit;
    }
    else
    {
        *integral += phase;
        if (*integral > ETHERCAT_DC_INTEGRAL_LIMIT_NS)
        {
            *integral = ETHERCAT_DC_INTEGRAL_LIMIT_NS;
        }
        else if (*integral < -ETHERCAT_DC_INTEGRAL_LIMIT_NS)
        {
            *integral = -ETHERCAT_DC_INTEGRAL_LIMIT_NS;
        }
    }
    sMasterCtx.diag.dc_arr_adjust = adjust;
    ethercat_timer_adjust(adjust);
    return phase;
}

/*********************************************************
Name:    ethercat_pdo_stop
Funtion: 冻结位置并锁存停机，等待总线恢复
Input:   无
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static void ethercat_pdo_stop(void)
{
    int slave;

    motion_csp_stop();
    for (slave = 0; slave < ALL_OF_SLAVES; slave++)
    {
        outputs[slave]->ControlWord = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
        gServoRunning[slave].gCurStatus = ServoState_Init;
        gServoRunning[slave].gEcatCtrl = NULL;
        gServoRunning[slave].gControl = NULL;
        sAxisCtx[slave].ctrl_seen = sAxisCtx[slave].ctrl_version;
        sAxisCtx[slave].target_seen = sAxisCtx[slave].target_version;
        sAxisCtx[slave].fault_latched = 1U;
        sAxisCtx[slave].csp_aligned = 0U;
        sAxisCtx[slave].pp_await_ack = 0U;
    }
    sMasterCtx.op_ready = 0U;
    sMasterCtx.dc_locked = 0U;
    sMasterCtx.can_service = 0U;
    sMasterCtx.fault_version++;
    sMasterCtx.bus = EthercatBus_StopPending;
}

/*********************************************************
Name:    ethercat_pdo_axis
Funtion: 读取轴指令快照并发布状态机结果
Input:   slave 应用层从站索引
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
static void ethercat_pdo_axis(int slave)
{
    uint32_t version = sAxisCtx[slave].ctrl_version;
    ServoRunning *servo = &gServoRunning[slave];
    uint8_t result;

    if (sAxisCtx[slave].ctrl_seen != version)
    {
        sAxisCtx[slave].ctrl_seen = version;
        // 单核单生产者先写备用槽；高优先级 PDO 每周期最多采纳一次。
        __DMB();
        sAxisCtx[slave].ctrl_active = sAxisCtx[slave].ctrl_slots[version & 1U];
        servo->gEcatCtrl = &sAxisCtx[slave].ctrl_active;
        if ((sAxisCtx[slave].ctrl_active.stateSwitch != ServoWork_OperationEnabled) ||
            ((int)sAxisCtx[slave].ctrl_active.runningMode != inputs[slave]->ModeOfOperationDisplay))
        {
            servo->gControl = NULL;
            sAxisCtx[slave].target_seen = sAxisCtx[slave].ctrl_target_version[version & 1U];
        }
    }
    version = sAxisCtx[slave].target_version;
    if (sAxisCtx[slave].target_seen != version)
    {
        sAxisCtx[slave].target_seen = version;
        // 单核单生产者先写备用槽；高优先级 PDO 每周期最多采纳一次。
        __DMB();
        sAxisCtx[slave].target_active = sAxisCtx[slave].target_slots[version & 1U];
        servo->gControl = &sAxisCtx[slave].target_active;
    }

    result = servomotor_control(slave, servo);
    if (result != InsRetPending)
    {
        sMasterCtx.result.id = (eServoMotor_Name)slave;
        sMasterCtx.result.ins = InsServoCtrl;
        sMasterCtx.result.type = MsgServo;
        sMasterCtx.result.state = servo->gCurStatus;
        sMasterCtx.result.error = (uint8_t)(inputs[slave]->ErrorCode != 0U);
        sMasterCtx.result.ret = result;
        __DMB();
        sMasterCtx.result_version++;
    }
}

/*********************************************************
Name:    ethercat_op_step
Funtion: 在周期 PDO 之后请求、确认或监视全站 OP 状态
Input:   op 周期任务私有状态，poll_state 本拍是否预留 AL 读预算
Output:  正常返回 true，需要停机恢复时返回 false
Date:    2026-12-06
Author:  Codex
Other:   每拍最多一次 AL 访问，等待确认时仍连续发送失能 PDO
*********************************************************/
static int ethercat_op_step(struct EthercatOpContext *op, uint8_t poll_state)
{
    uint16_t al_state = 0U;
    uint16_t al_ctrl = htoes(EC_STATE_OPERATIONAL);
    int al_wkc;

    if (op->state == EcatOp_WaitDcLock)
    {
        if (sMasterCtx.dc_locked != 0U)
        {
            // 仅在初锁边沿广播一次；是否已切 OP 以各站 AL 回读和过程 WKC 为准。
            (void)ec_BWR(0x0000U, ECT_REG_ALCTL, sizeof(al_ctrl), &al_ctrl, ETHERCAT_AL_BUDGET_US);
            op->state = EcatOp_WaitOpConfirm;
        }
        return true;
    }

    if (poll_state)
    {
        op->poll_cycles = 0U;
        al_wkc = ec_FPRD(ec_slave[op->poll_slave].configadr, ECT_REG_ALSTAT, sizeof(al_state),
                         &al_state, ETHERCAT_AL_BUDGET_US);
        op->poll_slave = (op->poll_slave < ec_slavecount) ? op->poll_slave + 1 : 1;
        al_state = etohs(al_state);
        if ((al_wkc > 0) && ((al_state & EC_STATE_ERROR) != 0U))
        {
            return false;
        }
        if (op->state == EcatOp_Running)
        {
            return (al_wkc <= 0) || ((al_state & ETHERCAT_AL_STATE_MASK) == EC_STATE_OPERATIONAL);
        }

        // 轮询一圈均为有效 OP 才确认全站；漏回包或仍在 SAFE_OP 时重新累计。
        if ((al_wkc <= 0) || ((al_state & ETHERCAT_AL_STATE_MASK) != EC_STATE_OPERATIONAL))
        {
            op->confirmed = 0;
        }
        else if (op->confirmed < ec_slavecount)
        {
            op->confirmed++;
        }
    }

    if (op->state == EcatOp_WaitOpConfirm)
    {
        if ((op->confirmed == ec_slavecount) && (sMasterCtx.diag.wkc >= sMasterCtx.expected_wkc))
        {
            op->state = EcatOp_Running;
            sMasterCtx.op_ready = 1U;
        }
        else if (++op->wait_cycles >= ETHERCAT_OP_WAIT_CYCLES)
        {
            return false;
        }
    }
    return true;
}

/*********************************************************
Name:    ethercat_pdo_process
Funtion: 执行硬件定时的 PDO 和 CSP 周期
Input:   pvParameters FreeRTOS 任务参数
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethercat_pdo_process(void *pvParameters)
{
    uint32_t frames, rx_budget, notifications, cycle_sequence;
    const struct EthercatOpContext initial_op = {.state = EcatOp_WaitDcLock, .poll_slave = 1};
    struct EthercatOpContext op = initial_op;
    uint32_t epoch = 0U, warmup_cycles = 0U;
    uint32_t dc_good = 0U, dc_bad = 0U;
    int32_t phase, phase_limit, integral = 0;
    int64_t last_dc_time = 0;
    int slave, receive_ok, required_wkc;
    uint32_t late_cycles = 0U;
    uint8_t poll_state, was_ready, phase_seen = 0U;

    (void)pvParameters;
    while (1)
    {
        notifications = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (sMasterCtx.bus == EthercatBus_Recovery)
        {
            continue;
        }

        // 先发送上一周期目标，再按剩余预算接收反馈。
        cycle_sequence = gEthercatTimerSequence;
        ec_send_processdata();
        if (epoch != sMasterCtx.epoch)
        {
            epoch = sMasterCtx.epoch;
            last_dc_time = 0;
            warmup_cycles = 0U;
            late_cycles = 0U;
            op = initial_op;
            notifications = 1U; // 恢复期间积压的通知不属于新一轮 PDO 周期。
            sMasterCtx.op_ready = 0U;
            dc_good = 0U;
            dc_bad = 0U;
            integral = 0;
            sMasterCtx.dc_locked = 0U;
            sMasterCtx.diag.wkc_loss = 0U;
            phase_seen = 0U;
            sMasterCtx.diag.dc_phase_min = 0;
            sMasterCtx.diag.dc_phase_max = 0;
            for (slave = 0; slave < ALL_OF_SLAVES; slave++)
            {
                sAxisCtx[slave].ctrl_seen = sAxisCtx[slave].ctrl_version;
                sAxisCtx[slave].target_seen = sAxisCtx[slave].target_version;
            }
        }

        poll_state = (op.state != EcatOp_WaitDcLock) && (++op.poll_cycles >= ETHERCAT_AL_POLL_CYCLES);
        frames = ecx_context.idxstack->pushed;
        rx_budget = ETHERCAT_PDO_RX_BUDGET_US;
        // 满足第 50 个锁相样本时本拍需发 BWR；它和轮询 FPRD 共用 75 us 预算。
        if (poll_state || ((op.state == EcatOp_WaitDcLock) && (dc_good == ETHERCAT_DC_LOCK_CYCLES - 1U)))
        {
            rx_budget -= ETHERCAT_AL_BUDGET_US;
        }
        sMasterCtx.diag.wkc = ec_receive_processdata((int)(rx_budget / ((frames > 0U) ? frames : 1U)));
        if (sMasterCtx.bus == EthercatBus_StopPending)
        {
            // 停机 PDO 已尝试发送，将 SOEM 所有权移交给状态任务。
            __DMB();
            sMasterCtx.bus = EthercatBus_Recovery;
            continue;
        }

        required_wkc = (op.state == EcatOp_Running) ? sMasterCtx.expected_wkc : sMasterCtx.safeop_wkc;
        receive_ok = sMasterCtx.diag.wkc >= required_wkc;
        if (receive_ok)
        {
            sMasterCtx.diag.wkc_loss = 0U;
        }
        else
        {
            sMasterCtx.diag.wkc_loss++;
        }
        // 只用新鲜 DC 样本更新锁相环。
        phase_limit = (sMasterCtx.dc_locked != 0U) ? ETHERCAT_DC_UNLOCK_ERROR_NS : ETHERCAT_DC_LOCK_ERROR_NS;
        phase = phase_limit + 1; // 丢帧或重复时间戳也按一次无效样本计。
        if (receive_ok && (ec_DCtime != last_dc_time))
        {
            last_dc_time = ec_DCtime;
            phase = ethercat_dc_adjust(last_dc_time, &integral);
            if ((phase_seen == 0U) || (phase < sMasterCtx.diag.dc_phase_min))
            {
                sMasterCtx.diag.dc_phase_min = phase;
            }
            if ((phase_seen == 0U) || (phase > sMasterCtx.diag.dc_phase_max))
            {
                sMasterCtx.diag.dc_phase_max = phase;
            }
            phase_seen = 1U;
        }
        if ((phase >= -phase_limit) && (phase <= phase_limit) &&
            (notifications == 1U))
        {
            dc_bad = 0U;
            if ((sMasterCtx.dc_locked == 0U) && (++dc_good == ETHERCAT_DC_LOCK_CYCLES))
            {
                sMasterCtx.dc_locked = 1U;
            }
        }
        else
        {
            dc_good = 0U;
            if (dc_bad < ETHERCAT_DC_BAD_CYCLES)
            {
                dc_bad++;
            }
        }

        if (notifications > 1U)
        {
            late_cycles++;
            sMasterCtx.diag.missed_cycles += notifications - 1U;
        }
        if (sMasterCtx.dc_locked == 0U)
        {
            warmup_cycles++;
        }
        // 总线、锁相或实时期限失效时冻结运动。
        if ((warmup_cycles >= ETHERCAT_DC_WARMUP_CYCLES) || (sMasterCtx.diag.wkc_loss >= ETHERCAT_WKC_BAD_CYCLES) ||
            ((sMasterCtx.dc_locked != 0U) && (dc_bad >= ETHERCAT_DC_BAD_CYCLES)) ||
            (late_cycles >= ETHERCAT_MISSED_CYCLE_LIMIT))
        {
            ethercat_pdo_stop();
            continue;
        }
        was_ready = (sMasterCtx.op_ready != 0U);
        if (!ethercat_op_step(&op, poll_state))
        {
            ethercat_pdo_stop();
            continue;
        }
        if (!was_ready && (sMasterCtx.op_ready != 0U))
        {
            // Watch 的稳态相差极值及 ARR 限幅从进入 OP 后的首个 DC 样本起统计。
            phase_seen = 0U;
            sMasterCtx.diag.dc_phase_min = 0;
            sMasterCtx.diag.dc_phase_max = 0;
            sMasterCtx.diag.dc_arr_clamps = 0U;
        }
        if (receive_ok)
        {
            for (slave = 0; slave < ALL_OF_SLAVES; slave++)
            {
                if (op.state == EcatOp_Running)
                {
                    ethercat_pdo_axis(slave);
                }
                else
                {
                    // 锁相和等待全站 OP 期间持续发送失能指令，目标跟随最近有效反馈。
                    outputs[slave]->ControlWord = CONTROLWORD_COMMAND_DISABLEVOLTAGE;
                    outputs[slave]->TargetPostion = inputs[slave]->PositionActualValue;
                }
            }
        }
        if (cycle_sequence != gEthercatTimerSequence)
        {
            sMasterCtx.diag.missed_cycles++;
            // 同一轮既有积压又越期时，连续异常计数只增加一次。
            if (notifications == 1U)
            {
                late_cycles++;
            }
            if (late_cycles >= ETHERCAT_MISSED_CYCLE_LIMIT)
            {
                ethercat_pdo_stop();
                continue;
            }
        }
        else if (notifications == 1U)
        {
            late_cycles = 0U;
        }
    }
}

/*********************************************************
Name:    ethrecat_status_process
Funtion: 在周期任务交出总线后诊断并恢复
Input:   pvParameters FreeRTOS 任务参数
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void ethrecat_status_process(void *pvParameters)
{
    int slave, result;

    (void)pvParameters;
    while (1)
    {
        if (sMasterCtx.bus == EthercatBus_Recovery)
        {
            ethercat_timer_stop();
            ec_readstate();
            for (slave = 1; slave <= ec_slavecount; slave++)
            {
                printf("EtherCAT slave %d state=%04x AL=%04x %s WKC=%d/%d\n", slave,
                       (unsigned)ec_slave[slave].state, (unsigned)ec_slave[slave].ALstatuscode,
                       ec_ALstatuscode2string(ec_slave[slave].ALstatuscode),
                       sMasterCtx.diag.wkc, sMasterCtx.expected_wkc);
            }
            ec_close();
            EtherCat_Initial();
            result = ethercat_salve_communication();
            if (result == errECAT_Succ)
            {
                sMasterCtx.epoch++;
                __DMB();
                sMasterCtx.bus = EthercatBus_Cyclic;
                ethercat_timer_start();
            }
            else
            {
                printf("EtherCAT recovery failed: %d\n", result);
                vTaskDelay(500U);
            }
        }
        vTaskDelay(10U);
    }
}

/* USER CODE END 2 */

/******************************** END THE FILE *******************************/
