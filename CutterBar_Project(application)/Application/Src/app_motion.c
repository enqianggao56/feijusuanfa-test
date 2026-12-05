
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
#include "app_motion.h"

#include "datasave.h"
#include "speedplan.h"
#include "app_encoder.h"
#include <math.h>
#include <limits.h>
#include "ctrl_gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MOTION_CSP_PERIOD_S 0.001f
#ifndef MOTION_CSP_POSITION_UNITS_PER_MM
#define MOTION_CSP_POSITION_UNITS_PER_MM 10.0f
#endif
#ifndef MOTION_CSP_VELOCITY_UNITS_PER_MM_S
#define MOTION_CSP_VELOCITY_UNITS_PER_MM_S 10.0f
#endif

#define SYSTEM_TIMEOUT_ID 100
#define SYSTEM_TIMEOUT_PERIOD 1000
#define MOTION_START_TIMEOUT_MS 60000U

#define MOVING_EXECUTE_ID 101
#define MOVING_EXECUTE_PERIOD 10

#define MOTION_ZERO_POS_TOLERANCE 2 // 驱动器位置单位
#define MOTION_LIMIT_ZERO_BIT  1U
#define MOTION_LIMIT_END_BIT   2U
#define MOTION_LIMIT_VALID_BIT 4U
#define MM_CONVERT_INC(mm) mm*10 //由于设置电子齿轮比时，指令单位是按照0.1mm设定的，所以1个指令单位就等于0.1mm,

/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
TaskHandle_t MovingControl_Handler;
TaskHandle_t MotionSystem_Handler;

TimerHandle_t TimerSystemTimeout;
TimerHandle_t TimerMovingExecute;

QueueHandle_t QueueExtiInput;
QueueHandle_t QueueMotionCmd;
QueueHandle_t QueueMotionMsg;
QueueHandle_t QueueMotionCtrl;
QueueHandle_t QueueMovingCtrl;

SemaphoreHandle_t SemaMovingExecute;
SemaphoreHandle_t SemaTimeout;

CutterInputParams cutterinput = {0};
MotionSystemParams MotionSystem;

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
static struct
{
    // 非实时任务发布参数、启动及停止版本，PDO 读取。
    struct SPParams csp_params[2];
    volatile uint32_t param_version;
    volatile uint32_t params_ready;
    volatile uint32_t start_version;
    volatile uint32_t stop_version;
    // 请求方置位，非实时运动任务读取并清除。
    volatile uint32_t stop_requested;
    // 非实时任务发布限位和切割完成信息，PDO 读取。
    volatile uint32_t limit_feedback;
    volatile uint32_t cut_complete_version;
    // PDO 独占已消费版本、进给原点及运行状态。
    uint32_t applied_cut_complete;
    float feed_origin;
    uint8_t feed_origin_valid;
    uint32_t applied_params;
    uint32_t applied_start;
    uint32_t applied_stop;
    uint8_t active;
} sMotionCtx;



/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
 void task_phase_switch(int next);
 void OvertimeSet(uint8_t opt, int sec);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief:
 * @param:
 * @retval:
 * @note:
 **/
int motion_params_initial(pCutterInputParams_t *input)
{
    input->cutterhead_position = &cutterinput.cutterhead_position;
    input->cutterhead_velocity = &cutterinput.cutterhead_velocity;

    input->workpiece_length = &speedEncoder.actual_length;
    input->workpiece_velocity = &speedEncoder.actual_speed;

    input->end_detected = &cutterbed.end_detected;
    input->zero_detected = &cutterbed.zero_detected;

    return 0;
}

/**
 * @brief:
 * @param:
 * @retval:
 * @note:
 **/
int motion_params_get(pCutterInputParams_t *input, CutterInputParams *data)
{
    if (inputs[SLAVES_ONE] == NULL)
    {
        return -1;
    }
    cutterinput.cutterhead_position = (int)gServoRunning[SLAVES_ONE].gActualPosition;
    cutterinput.cutterhead_velocity = (int)gServoRunning[SLAVES_ONE].gActualVelocity;
    data->cutterhead_position = *input->cutterhead_position;
    data->cutterhead_velocity =  *input->cutterhead_velocity;

    data->workpiece_length =  *input->workpiece_length;
    data->workpiece_velocity =  *input->workpiece_velocity;

    data->end_detected =  *input->end_detected;
    data->zero_detected =  *input->zero_detected;
    
    return 0;
}

/**
 * @brief:
 * @param:
 * @retval:
 * @note:
 **/
int cutter_params_initial(void)
{
    uint32_t version = sMotionCtx.param_version + 1U;
    struct SPParams *params = &sMotionCtx.csp_params[version & 1U];

    memset(params, 0, sizeof(*params));
    
    if (!read_para_data(WorkpieceOrigin_Addr, &workpiece_init, sizeof(workpiece_init)) ||
        !read_para_data(CutterHeadOrigin_Addr, &cutterhead_init, sizeof(cutterhead_init)) ||
        !read_para_data(CutterBedOrigin_Addr, &cutterbed_init, sizeof(cutterbed_init)) ||
        !read_para_data(CutterLockParams_Addr, &cutterlock, sizeof(cutterlock)))
    {
        return false;
    }

    params->workpiece.length = workpiece_init.length;
    params->platform.distance = cutterbed_init.length;
    params->platform.vel_workpiece = cutterbed_init.speed;
    params->Speed.vel_min = cutterhead_init.limit.speed.mix; // 锯车最小速度
    params->Speed.vel_max = cutterhead_init.limit.speed.max; // 锯车最大速度
    params->Speed.acc_min = cutterhead_init.limit.acc.mix;   // 锯车最小加速度
    params->Speed.acc_max = cutterhead_init.limit.acc.max;   // 锯车最大加速度
    params->Cutter.end_remain = cutterbed_init.end_remain;   // 锯车到达锯床终点的缓冲时间
    params->Cutter.zero_remain = cutterbed_init.zero_remain; // 锯车返回起点的缓冲时间
    params->Cutter.S_off = cutterbed_init.S_off;             // 锯车返回起点与零位的距离
    params->Cutter.T_cutter = cutterlock.cutterTime;         // 预估的切割时间（夹紧+切割+松夹）
    params->Cutter.T_hold = cutterlock.holdTime;             // 预估的切割时间（夹紧+切割+松夹）
    params->Cutter.T_loose = cutterlock.looseTime;           // 预估的切割时间（夹紧+切割+松夹）

    params->period = MOTION_CSP_PERIOD_S;
    if (!(isfinite(params->platform.distance) && params->platform.distance > 0.0f &&
          isfinite(params->platform.vel_workpiece) && params->platform.vel_workpiece > 0.0f &&
          params->workpiece.length > 0 && isfinite(params->Speed.vel_max) &&
          params->Speed.vel_max >= params->platform.vel_workpiece &&
          isfinite(params->Speed.acc_min) && isfinite(params->Speed.acc_max) &&
          params->Speed.acc_max > params->Speed.acc_min && params->Speed.acc_min >= 0.0f &&
          params->Cutter.T_cutter >= 0.0f && params->Cutter.T_hold >= 0.0f && params->Cutter.T_loose >= 0.0f))
    {
        return false;
    }

    // 单核单生产者先填备用槽，再发布版本；高优先级 PDO 每周期最多采纳一次。
    __DMB();
    sMotionCtx.param_version = version;
    sMotionCtx.params_ready = 1U;
    return true;
}


/**
 * @brief:
 * @param:
 * @retval:
 * @note:
 **/
int cutter_params_update(struct SPInput *input)
{
    if ((input == NULL) || (inputs[SLAVES_ONE] == NULL))
    {
        return false;
    }

    memset(input, 0, sizeof(*input));
    input->Cutter.cur_pos = gServoRunning[SLAVES_ONE].gActualPosition / MOTION_CSP_POSITION_UNITS_PER_MM;
    input->Cutter.cur_vel = gServoRunning[SLAVES_ONE].gActualVelocity / MOTION_CSP_VELOCITY_UNITS_PER_MM_S;
    input->pipe_len = speedEncoder.actual_length;
    input->pipe_vel = speedEncoder.actual_speed;
    input->end_sensor_detected = cutterbed.end_detected;
    input->zero_sensor_detected = cutterbed.zero_detected;
    return true;
}

/*********************************************************
Name:    motion_csp_align
Funtion: 将规划器基准对齐到实际位置
Input:   position 驱动器位置单位
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void motion_csp_align(int32_t position)
{
    sMotionCtx.active = 0U;
    sMotionCtx.feed_origin_valid = 0U;
    sMotionCtx.applied_cut_complete = sMotionCtx.cut_complete_version;
    sp_sync_position(position / MOTION_CSP_POSITION_UNITS_PER_MM);
}

/*********************************************************
Name:    motion_csp_stop
Funtion: 停止轨迹并消费已经发布的启动指令
Input:   无
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void motion_csp_stop(void)
{
    sMotionCtx.active = 0U;
    sMotionCtx.applied_start = sMotionCtx.start_version;
    sMotionCtx.applied_stop = sMotionCtx.stop_version;
    sp_sync_position(0.0f);
}

/*********************************************************
Name:    motion_csp_step
Funtion: 执行一个 CSP 轨迹周期
Input:   position 实际位置，velocity 实际速度，target 目标位置
Output:  1 有目标，0 空闲，-1 停止或异常
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int motion_csp_step(int32_t position, int32_t velocity, int32_t *target)
{
    uint32_t version = sMotionCtx.param_version;
    uint32_t limit_feedback = sMotionCtx.limit_feedback;
    struct SPInput input;
    struct SPOutput output;
    double target_units;

    // 停止版本优先，冻结当前轨迹后再处理后续启动。
    if (sMotionCtx.applied_stop != sMotionCtx.stop_version)
    {
        uint8_t was_active = sMotionCtx.active;
        motion_csp_stop();
        return was_active ? -1 : 0;
    }
    if (sMotionCtx.applied_start != sMotionCtx.start_version)
    {
        sMotionCtx.applied_start = sMotionCtx.start_version;
        if ((sMotionCtx.params_ready == 0U) || ((limit_feedback & MOTION_LIMIT_VALID_BIT) == 0U) ||
            (MOTION_CSP_POSITION_UNITS_PER_MM <= 0.0f) ||
            (MOTION_CSP_VELOCITY_UNITS_PER_MM_S <= 0.0f))
        {
            return -1;
        }
        if (sMotionCtx.applied_params != version)
        {
            // 高优先级消费者读取已发布槽期间，低优先级生产者无法抢占。
            __DMB();
            sp_init_params(&sMotionCtx.csp_params[version & 1U]);
            sMotionCtx.applied_params = version;
        }
        // 从驱动器实际位置启动规划，避免使能时目标跳变。
        motion_csp_align(position);
        sMotionCtx.active = sp_set_command(SPCommandTrace);
        if (sMotionCtx.active == 0U)
        {
            return -1;
        }
    }
    if (sMotionCtx.active == 0U)
    {
        return 0;
    }

    memset(&input, 0, sizeof(input));
    input.Cutter.cur_pos = position / MOTION_CSP_POSITION_UNITS_PER_MM;
    input.Cutter.cur_vel = velocity / MOTION_CSP_VELOCITY_UNITS_PER_MM_S;
    if (!encoder_read_feedback(&input.pipe_len, &input.pipe_vel))
    {
        motion_csp_stop();
        return -1;
    }
    input.end_sensor_detected = (limit_feedback & MOTION_LIMIT_END_BIT) != 0U;
    input.zero_sensor_detected = (limit_feedback & MOTION_LIMIT_ZERO_BIT) != 0U;
    if (sMotionCtx.feed_origin_valid == 0U)
    {
        sMotionCtx.feed_origin = input.pipe_len;
        sMotionCtx.feed_origin_valid = 1U;
    }
    input.pipe_len -= sMotionCtx.feed_origin;
    if (sMotionCtx.applied_cut_complete != sMotionCtx.cut_complete_version)
    {
        if (sp_set_command(SPCommandStop))
        {
            sMotionCtx.applied_cut_complete = sMotionCtx.cut_complete_version;
        }
    }
    output = sp_handle(&input);
    if ((output.error != SPErrorNone) || (output.status == SPStatusEmergencyStop))
    {
        motion_csp_stop();
        return -1;
    }
    if (output.status == SPStatusIdle)
    {
        sMotionCtx.active = 0U;
        return 0;
    }
    target_units = (double)output.Cutter.expected_pos * MOTION_CSP_POSITION_UNITS_PER_MM;
    if (!(target_units >= INT32_MIN && target_units <= INT32_MAX))
    {
        motion_csp_stop();
        return -1;
    }
    *target = (int32_t)target_units;
    return 1;
}

/* USER CODE END 0 */


/* USER CODE START 1 */
#if 1
/**
 * @brief: 启动任务
 * @param:
 * @retval:
 * @note:
 **/
int cutter_home_task(int phase)
{
    
    return  0;
}

/**
 * @brief: 运动复位任务
 * @param:
 * @retval:
 * @note:
 **/
int cutter_start_task(int phase)
{
    struct ServoRunningTarget target = {0};
    struct ServoEcatCtrl disable = Servo_SwitchOff;
    struct ServoMessage msg;
    eResultType ret = TaskRetWait;
    uint8_t ctrl = 0U;
    
    disable.stateExecute = ServoPhase_Hold;
    switch (phase)
    {
        case PHASE_A:
            if (sMotionCtx.params_ready == 0U)
            {
                return TaskRetFail;
            }
            ctrl = CmdServoReset;
            if (xQueueSend(QueueMovingCtrl, &ctrl, 0U) == pdTRUE)
            {
                task_phase_switch(PHASE_B);
            }
            break;

        case PHASE_B:
            if (xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &disable, 0U) == pdTRUE)
            {
                task_phase_switch(PHASE_C);
            }
            break;

        case PHASE_C:
            if (xQueueReceive(qMsgServoInfo, &msg, 0U) == pdTRUE)
            {
                if (msg.ret != InsRetSucc)
                {
                    return TaskRetFail;
                }
                if (xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_PP_OP, 0U) == pdTRUE)
                {
                    task_phase_switch(PHASE_D);
                }
            }
            break;

        case PHASE_D:
            if (xQueueReceive(qMsgServoInfo, &msg, 0U) == pdTRUE)
            {
                if (msg.ret != InsRetSucc)
                {
                    return TaskRetFail;
                }
                target.profileSpeed = MM_CONVERT_INC(240);
                if (xQueueSend(qMsgRunningData[SLAVES_ONE], &target, 0U) == pdTRUE)
                {
                    task_phase_switch(PHASE_E);
                }
            }
            break;

        case PHASE_E:
        {
            int32_t position = gServoRunning[SLAVES_ONE].gActualPosition;
            if ((gServoRunning[SLAVES_ONE].gExtraStatus == ServoExtraState_TargetReach) &&
                (position >= -MOTION_ZERO_POS_TOLERANCE) && (position <= MOTION_ZERO_POS_TOLERANCE) &&
                (xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_CSP_OP, 0U) == pdTRUE))
            {
                task_phase_switch(PHASE_F);
            }
            break;
        }

        case PHASE_F:
            if (xQueueReceive(qMsgServoInfo, &msg, 0U) == pdTRUE)
            {
                ret = (msg.ret == InsRetSucc) ? TaskRetFinish : TaskRetFail;
            }
            break;

        default:
            break;
    }
    return  ret;
}

/**
 * @brief: 运动控制任务
 * @param:
 * @retval:
 * @note:
 **/
int cutter_motion_control_task(int phase)
{
    switch(phase)
    {
        case PHASE_A:
        {
        {
            uint8_t command = CmdServoStart;
            if (xQueueSend(QueueMovingCtrl, &command, 0U) == pdTRUE)
            {
                task_phase_switch(PHASE_B);
            }
        }
        
        }break;
        
        case PHASE_B:{
        
        }break;
        
        default:
            break;
                    
    }
    return  0;
}

/**
 * @brief: 运动控制任务
 * @param:
 * @retval:
 * @note: PP模式 运行十次
 **/
int cutter_motion_test_task(int phase)
{
    struct ServoMessage msg = {0};
    static uint8_t count;
    eResultType ret = TaskRetWait;
    
    switch(phase)
    {
        case PHASE_A:{
            // 使能伺服电机
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_PP_OP, 0);
            OvertimeSet(TimerStart, 60);
        }break;
        
        case PHASE_B:{
            if(xQueueReceive(qMsgServoInfo, &msg,0) == pdTRUE)
            {
                if((msg.id == SLAVES_ONE) &&(msg.ins == InsServoCtrl))
                {
                    if(msg.ret == InsRetSucc)
                    {
                        count = 10;
                        OvertimeSet(TimerReset, 60);
                        task_phase_switch(PHASE_C);
                    }
                }
            }
            else if (xSemaphoreTake(SemaTimeout, 0) == pdTRUE)
            {
                ret = TaskRetTimeout;
            }
        }break;
        
        case PHASE_C:{
            //发送测试位置参数
            if(gServoRunning[SLAVES_ONE].gExtraStatus == ServoExtraState_TargetReach)
            {
                xQueueSend(qMsgRunningData[SLAVES_ONE], &PP_CCW_CTRL, 0);
                count--;
                if(count == 0)
                {
                    task_phase_switch(PHASE_D);
                }
            }
            else if (xSemaphoreTake(SemaTimeout, 0) == pdTRUE)
            {
                ret = TaskRetTimeout;
            }
        }break;
        
        case PHASE_D:{
            // 发送参数清理数据
            xQueueSend(qMsgRunningData[SLAVES_ONE], &CSP_INIT_CTRL, 0);
            
            //失能伺服电机
            xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_SwitchOff, 0);
            ret = TaskRetFinish;
        }break;
        
        default:
            break;
                    
    }
    
    return ret;
}

/**
 * @brief: 运动控制退出任务
 * @param:
 * @retval:
 * @note:
 **/
int cutter_motion_quit_task(int phase)
{
    uint8_t command = CmdServoStop;
    struct ServoEcatCtrl disable = Servo_SwitchOff;

    (void)phase;
    disable.stateExecute = ServoPhase_Hold;
    xQueueSendToFront(QueueMovingCtrl, &command, 0U);
    xQueueOverwrite(qMsgRunningCtrl[SLAVES_ONE], &disable);
    return TaskRetFinish;
}
#endif

/* USER CODE END 1 */

/* USER CODE START 2 */
/*********************************************************
Name:  OvertimeSet
Funtion: 超时处理
Input:
Output:
Date:
Author:  ouyang
Other: time : sec
*********************************************************/
void OvertimeSet(uint8_t opt, int sec)
{
    if(opt == TimerStop)
    {
        xTimerStop(TimerSystemTimeout,0);
    }
    else if(opt == TimerSet)
    {
        xTimerChangePeriod(TimerSystemTimeout,sec*1000,0);
    }
    else if(opt == TimerReset)
    {
        if(xTimerGetPeriod(TimerSystemTimeout) != (TickType_t)sec * 1000U)
        {
             xTimerChangePeriod(TimerSystemTimeout,sec*1000,0);
        }
        else
        {
            xTimerReset(TimerSystemTimeout,0);
        }
    }
    else
    {
        xTimerStart(TimerSystemTimeout,0);
    }
}

/*********************************************************
Name:  SystemTimerCallBack
Funtion: 上线命令超时回调
Input:
Output:
Date:
Author:  ouyang
Other:
*********************************************************/
void TimerTask_CallBack(TimerHandle_t xTimer)
{
    int timeid = 0;
    
    timeid = (int)pvTimerGetTimerID(xTimer);
    switch (timeid)
    {
        case SYSTEM_TIMEOUT_ID:
        {
            xSemaphoreGive(SemaTimeout);
        }
        break;
        
        case MOVING_EXECUTE_ID:
        {
           xSemaphoreGive(SemaMovingExecute);
        }
        break;

    default:
        break;
    }
}

/**
 * @brief: 
 * @param:
 * @retval:
 * @note:
 **/
void task_phase_switch(int next)
{
    taskENTER_CRITICAL();
    MotionSystem.sub_phase = next;
    taskEXIT_CRITICAL();
}
/**
 * @brief: 
 * @param:
 * @retval:
 * @note:
 **/
void system_phase_switch(int next)
{
    taskENTER_CRITICAL();
    MotionSystem.main_phase = next;
    MotionSystem.sub_phase = PHASE_A;
    taskEXIT_CRITICAL();
}


/**
 * @brief:运动算法控制线程
 * @param[in]:
 * @param[out]:
 * @retval:
 * @note: 初始化配置，算法启动，算法停止，算法重置等功能
 **/
void moving_control_process(void *pvParameters)
{
    uint8_t command;

    cutter_params_initial();
    while (1)
    {
        if (xQueueReceive(QueueMovingCtrl, &command, portMAX_DELAY) == pdTRUE)
        {
            switch (command)
            {
                case CmdServoReset:
                    sMotionCtx.stop_version++;
                    sMotionCtx.params_ready = 0U;
                    cutter_params_initial();
                    break;
                case CmdServoStart:
                    __DMB();
                    sMotionCtx.start_version++;
                    break;
                case CmdServoCutComplete:
                    sMotionCtx.cut_complete_version++;
                    break;
                case CmdServoStop:
                case CmdServoSuspend:
                    sMotionCtx.stop_version++;
                    break;
                default:
                    break;
            }
        }
    }
}

/**
 * @brief: 运动系统控制线程
 * @param[in]:
 * @param[out]:
 * @retval:
 * @note: 
 **/
void motion_system_process(void *pvParameters)
{
    eResultType ret;
    uint8_t msg, cmd;
    uint32_t start_time = 0U;

    QueueMovingCtrl = xQueueCreate(2, sizeof(uint8_t));
    QueueMotionMsg = xQueueCreate(3, sizeof(uint8_t));
    QueueMotionCmd = xQueueCreate(3, sizeof(uint8_t));
    configASSERT(QueueMovingCtrl && QueueMotionMsg && QueueMotionCmd);
    
    SemaTimeout = xSemaphoreCreateBinary();
    
    TimerSystemTimeout = xTimerCreate((const char *)"Timeout", (TickType_t)SYSTEM_TIMEOUT_PERIOD,
                                  (UBaseType_t)pdFALSE, (void *)SYSTEM_TIMEOUT_ID, TimerTask_CallBack);
        
    /* create moving control task  */
    BaseType_t moving_created = xTaskCreate(moving_control_process, "moving", High_STK_SIZE, NULL,
                                             Low_PRIO, &MovingControl_Handler);
    configASSERT(moving_created == pdPASS);
        
    MotionSystem.main_phase = SysInit;
    
    while (1)
    {
        // ECAT 网络检测
        if ((qMsgEcatState != NULL) && (xQueueReceive(qMsgEcatState, &msg, 1) == pdTRUE))
        {
            switch(msg)
            {
                case EcatInit:
                case EcatNetSucc:
                    MotionSystem.ecat = Ecat_Initial;
                    break;
                
                case EcatParamsCfgSucc:
                    MotionSystem.ecat = Ecat_Configure;
                    break;
                
                case EcatStartSucc:
                    MotionSystem.ecat = Ecat_Using;
                    break;
                
                case EcatNetFail:
                case EcatStartFail:
                    MotionSystem.ecat = Ecat_Error;
                    break;
                
                case EcatRunningFail:
                    MotionSystem.ecat = Ecat_Suspend;
                    break;
                
                default:
                break;
            }
        }
            
        if (sMotionCtx.stop_requested != 0U)
        {
            sMotionCtx.stop_requested = 0U;
            xQueueReset(QueueMotionCmd);
            if ((MotionSystem.main_phase == SysStart) || (MotionSystem.main_phase == SysRunning))
            {
                system_phase_switch(SysQuit);
            }
        }

        switch (MotionSystem.main_phase)
        {
        case SysInit:   
        {
            // 读取所有设备信息
            
            
            // 等待其他信号
            if(MotionSystem.ecat == Ecat_Using)
            {
                system_phase_switch(SysIdle);
            }
            
            //切换到下一个状态
//            system_phase_switch(SysEcatInit);
        }break;

        case SysIdle:   // 设备空闲模式
        {
            if (MotionSystem.ecat == Ecat_Suspend)
            {
                system_phase_switch(SysError);
            }
            else if ((MotionSystem.ecat == Ecat_Using) &&
                     (xQueueReceive(QueueMotionCmd, &cmd, 1) == pdTRUE))
            {
                if (cmd == CmdStart)
                {
                    MotionSystem.initial = cutter_start_task;
                    MotionSystem.execute = cutter_motion_control_task;
                    MotionSystem.quit = cutter_motion_quit_task;
                    start_time = HAL_GetTick();
                    system_phase_switch(SysStart);
                }
                else if (cmd == CmdTest)
                {
                    MotionSystem.initial = cutter_motion_test_task;
                    MotionSystem.execute = NULL;
                    MotionSystem.quit = cutter_motion_quit_task;
                    start_time = HAL_GetTick();
                    system_phase_switch(SysStart);
                }
                else
                {
//                    MotionSystem.initial = NULL;
//                    MotionSystem.execute = NULL;
//                    MotionSystem.quit =  cutter_motion_quit_task;
//                    MotionSystem.moving_control = NULL;
                    
                    cmd = CmdServoStop;
                    xQueueSend(QueueMovingCtrl, &cmd,0);
                    
                    system_phase_switch(SysQuit);
                }
            }
        }
        break;
        
        case SysStart:
            if (MotionSystem.ecat != Ecat_Using)
            {
                system_phase_switch(SysError);
                break;
            }

            if ((HAL_GetTick() - start_time) >= MOTION_START_TIMEOUT_MS)
            {
                system_phase_switch(SysQuit);
                break;
            }
            ret = MotionSystem.initial(MotionSystem.sub_phase);
            if (ret == TaskRetFinish)
            {
                system_phase_switch((MotionSystem.execute != NULL) ? SysRunning : SysIdle);
            }
            else if ((ret == TaskRetFail) || (ret == TaskRetTimeout))
            {
                system_phase_switch(SysQuit);
            }
            break;

        case SysRunning:
            if (MotionSystem.ecat != Ecat_Using)
            {
                system_phase_switch(SysError);
                break;
            }
            if (xQueueReceive(QueueMotionCmd, &cmd, 0U) == pdTRUE)
            {
                if (cmd == CmdCutComplete)
                {
                    cmd = CmdServoCutComplete;
                    (void)xQueueSend(QueueMovingCtrl, &cmd, 0U);
                }
                break;
            }

            ret = MotionSystem.execute(MotionSystem.sub_phase);
            if ((ret == TaskRetFinish) || (ret == TaskRetFail) || (ret == TaskRetTimeout))
            {
                system_phase_switch(SysQuit);
            }
            break;

        case SysQuit:
            if (MotionSystem.quit != NULL)
            {
                MotionSystem.quit(MotionSystem.sub_phase);
            }
            system_phase_switch(SysIdle);
            break;

        case SysError:
            if (MotionSystem.ecat == Ecat_Using)
            {
                system_phase_switch(SysIdle);
            }
            break;

        default:
            break;
        }

        vTaskDelay(10);
    }
}

/*********************************************************
Name:    motion_request
Funtion: 从应用任务提交显式工艺命令
Input:   command 启动、停止或测试命令
Output:  队列是否接受命令
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int motion_request(eMotionCtrlCommand command)
{
    uint8_t value = (uint8_t)command;

    if ((QueueMotionCmd == NULL) || (MotionSystem.ecat != Ecat_Using) ||
        ((command == CmdStart) && ((sMotionCtx.limit_feedback & MOTION_LIMIT_VALID_BIT) == 0U)))
    {
        return false;
    }
    if (command == CmdStop)
    {
        sMotionCtx.stop_requested = 1U;
        return true;
    }
    return xQueueSend(QueueMotionCmd, &value, 0U) == pdTRUE;
}

/*********************************************************
Name:    motion_set_limit_feedback
Funtion: 发布已确认极性的零位和终点输入
Input:   zero_detected 零位有效，end_detected 终点有效
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void motion_set_limit_feedback(bool zero_detected, bool end_detected)
{
    sMotionCtx.limit_feedback = MOTION_LIMIT_VALID_BIT | (zero_detected ? MOTION_LIMIT_ZERO_BIT : 0U) |
                                 (end_detected ? MOTION_LIMIT_END_BIT : 0U);
}

/* USER CODE END 2 */
/******************************** END THE FILE *******************************/
