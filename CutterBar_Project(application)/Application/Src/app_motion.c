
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
#include "ctrl_gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define EXECUTE_PERIOD 10

#define SYSTEM_TIMEOUT_ID 100
#define SYSTEM_TIMEOUT_PERIOD 1000

#define MOVING_EXECUTE_ID 101
#define MOVING_EXECUTE_PERIOD 10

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

CutterInputParams cutterinput = {NULL};
MotionSystemParams MotionSystem;

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */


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
    input->cutterhead_position = &outputs[SLAVES_ONE]->TargetPostion;
    input->cutterhead_velocity = &outputs[SLAVES_ONE]->TargetVelocity;

    input->workpiece_length = &speedEncoder.actual_speed;
    input->workpiece_velocity = &speedEncoder.actual_length;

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
    struct SPParams *params;

    params = pvPortMalloc(sizeof(struct SPParams));
    memset(params,0,sizeof(struct SPParams));
    
    read_para_data(WorkpieceOrigin_Addr, &workpiece_init, sizeof(WorkpieceOriginParams));
    read_para_data(CutterHeadOrigin_Addr, &cutterhead_init, sizeof(CutterHeadOriginParams));
    read_para_data(CutterBedOrigin_Addr, &cutterbed_init, sizeof(CutterBedOriginParams));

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

    params->period = EXECUTE_PERIOD; // 执行周期

    sp_init_params(params);
    vPortFree(params);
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
    if(input == NULL)
        return false;
    
    memset(input, 0, sizeof(struct SPInput));
    
    // 工件参数
    workpiece.velocity = speedEncoder.actual_speed;
    workpiece.single_len = speedEncoder.actual_length;

    // 切割头参数
    cutterhead.position = outputs[SLAVES_ONE]->TargetPostion;
    cutterhead.velocity = outputs[SLAVES_ONE]->TargetVelocity;
    
    input->Cutter.cur_pos = cutterhead.position;
    input->Cutter.cur_vel = cutterhead.velocity;

    input->pipe_len = workpiece.single_len;
    input->pipe_vel = workpiece.velocity;

    input->end_sensor_detected = cutterbed.end_detected;
    input->zero_sensor_detected = cutterbed.zero_detected;

    return true;
}

/**
 * @brief:
 * @param:
 * @retval:
 * @note:
 **/
int cutter_params_calculate(void *d_in, void *d_out)
{
    struct SPInput *input = d_in;
    struct SPOutput output;
    
    output = sp_handle(input);

    if (output.status != SPStatusIdle)
    {
        if (output.error == SPErrorNone)
        {
            memcpy(d_out, &output, sizeof(struct SPOutput));
            return true;
        }
    }
    return false;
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
    struct ServoMessage msg;
    MotionSystemParams *system;
    eExtiInput input;
    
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
    struct ServoRunningTarget *target;
    struct ServoMessage msg;
    eExtiInput input;
    eResultType ret = 0;
    int ctrl = 0;
    
    target = pvPortMalloc(sizeof(struct ServoRunningTarget));
    
    switch(phase)
    {
        case PHASE_A:
        {
            // 传感器无异常
//            if(gpio_read(Input2) == GPIO_PIN_SET)
//            {
//                ret = 0;
//                break;
//            }
            
            // 读取零点位置
            
            
            // 是否报错
            
               
            // 初始化参数
            ctrl = CmdServoReset;
            xQueueSend(QueueMovingCtrl, &ctrl,0);
            
            task_phase_switch(PHASE_B);//状态切换
        }break;
        
        case PHASE_B:
        {
            // 判断是否在零点位置 不在则先运行到零点位置
            if(1)
            {
                xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_PP_OP, 0);
                task_phase_switch(PHASE_D);
            }
            else //在零点位置
            {
                // 启动伺服电机
                xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_CSV_OP, 0);
                task_phase_switch(PHASE_C);//状态切换
            }

            
            
        }break;
        
        case PHASE_C:{
            if(xQueueReceive(qMsgServoInfo, &msg,0) == pdTRUE)
            {
                if((msg.id == SLAVES_ONE) &&(msg.ins == InsServoCtrl))
                {
                    if(msg.ret == 1)
                    {
                        ctrl = CmdServoStart;
                        xQueueSend(QueueMovingCtrl, &ctrl,0);
                        
                        task_phase_switch(PHASE_E);
                        
                    }
                }
            }
        }break;
        
        case PHASE_D:{
            // 启动送件机构
            
            if(xQueueReceive(qMsgServoInfo, &msg, 0) == pdTRUE)  // 接收伺服启动成功信息
            {
                if((msg.id == SLAVES_ONE) &&(msg.ins == InsServoCtrl))
                {
                    if(msg.ret == 1)
                    {
                        // 发送零点位置数据
                        vTaskDelay(300);//使能以后需要等待300ms才可以发送运动数据
                        target->profileSpeed = MM_CONVERT_INC(240);//240mm/s的速度
                        target->targetPosi = 0;//零点位置数据
                        target->extraOpt = 0;//以绝对位置的方式运行
                        
                        xQueueSend(qMsgRunningData[SLAVES_ONE], target, 0);
                        task_phase_switch(PHASE_E);
                    }
                }
            }
        }break;
        
        case PHASE_E:{
            if(gServoRunning[SLAVES_ONE].gExtraStatus == ServoExtraState_TargetReach)// 到达零点位置
            {
                ret = TaskRetFinish;    //启动完成
                
            }
            
        }break;
        
        case PHASE_F:{
            
        }break;
        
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
        case 1:{
        
        sp_set_command(SPCommandTrace);  
        
        }break;
        
        case 2:{
        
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
    int cmd;
    eResultType ret = TaskRetWait;
    
    // 停止控制算法运行
    cmd = CmdServoStop;
    xQueueSend(QueueMovingCtrl, &cmd,0);
    
    // 发送参数清理数据
    xQueueSend(qMsgRunningData[SLAVES_ONE], &CSP_INIT_CTRL, 0);
    
    //失能伺服电机
    xQueueSend(qMsgRunningCtrl[SLAVES_ONE], &Servo_SwitchOff, 0);
    
    //保存当前位置信息
    ret = TaskRetFinish;
    
    return ret;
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
        if(xTimerGetPeriod(TimerSystemTimeout) != sec*1000)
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
    int msg;
    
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
    int ret = 0, ctrl = 0;
    
    struct SPInput *input;
    struct SPOutput *output;
    
    struct ServoRunningTarget *target;
    
    QueueMovingCtrl = xQueueCreate(2, sizeof(uint8_t)); // 运动控制命令队列
    SemaMovingExecute = xSemaphoreCreateBinary();   // 运动控制执行信号
    
    input = pvPortMalloc(sizeof(struct SPInput));
    output = pvPortMalloc(sizeof(struct SPOutput));
    target = pvPortMalloc(sizeof(struct ServoRunningTarget));
    
    // 运行控制定时器
//    TimerMovingExecute = xTimerCreate((const char *)"execute", (TickType_t)MOVING_EXECUTE_PERIOD,
//                                  (UBaseType_t)pdTRUE, (void *)MOVING_EXECUTE_ID, TimerTask_CallBack);
    // 参数初始化
    cutter_params_initial();    
    
    while (1)
    {
        // 接收控制指令
        if (xQueueReceive(QueueMovingCtrl, &ctrl, 1) == pdTRUE)
        {
            switch(ctrl)
            {
                case CmdServoReset:
                    xSemaphoreTake(SemaMovingExecute,0);
                    cutter_params_initial();
                    break;
                
                case CmdServoStart:
                    sp_set_command(SPCommandTrace);
                    xSemaphoreGive(SemaMovingExecute);
                    break;
                
                case CmdServoStop:
                    sp_set_command(SPCommandStop);
                    xSemaphoreTake(SemaMovingExecute,0);
                    break;
                
                case CmdServoSuspend:   // 暂停
                    xSemaphoreTake(SemaMovingExecute,0);
                    vTaskSuspend(NULL);
                    break;
                
                case CmdServoResume:    // 恢复
                    xSemaphoreTake(SemaMovingExecute,0);
                    vTaskResume(NULL);
                    break;
                
                default:
                    break;
            }
        }
          
        // 更新位置数据 并 运行控制算法并发送相关控制数据
        if(xSemaphoreTake(SemaMovingExecute, 0) == pdTRUE)
        {
            // 更新位置数据
            cutter_params_update(input);
            
            // 运行控制算法并发送相关控制数据
            ret = MotionSystem.moving_control(input, output);
            if(ret)
            {
                // 发送实时位置数据
                target->profileSpeed = output->Cutter.expected_vel;
                target->targetPosi = output->Cutter.expected_pos;
                
                xQueueSend(qMsgRunningData[SLAVES_ONE], target, 0);
                
                xSemaphoreGive(SemaMovingExecute);
            }
            else
            {
                    // 发送运算错误消息
            }
        }
        
        vTaskDelay(10);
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
    int msg, cmd;
    
    QueueMotionMsg = xQueueCreate(3, sizeof(uint8_t));
    QueueMotionCmd = xQueueCreate(3, sizeof(uint8_t));
    
    SemaTimeout = xSemaphoreCreateBinary();
    
    TimerSystemTimeout = xTimerCreate((const char *)"Timeout", (TickType_t)SYSTEM_TIMEOUT_PERIOD,
                                  (UBaseType_t)pdFALSE, (void *)SYSTEM_TIMEOUT_ID, TimerTask_CallBack);
        
    /* create moving control task  */
    xTaskCreate((TaskFunction_t)moving_control_process, (char *)"moving", (uint16_t)High_STK_SIZE,
                    (void *)NULL, (UBaseType_t)Low_PRIO, (TaskHandle_t *)&MovingControl_Handler);
        
    MotionSystem.main_phase = SysInit;
    
    while (1)
    {
        // ECAT 网络检测
        if (xQueueReceive(qMsgEcatState, &msg, 1) == pdTRUE)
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
            
        switch (MotionSystem.main_phase)
        {
        case SysInit:   
        {
            // 读取所有设备信息
            
            
            // 等待其他信号
            if(MotionSystem.ecat == Ecat_Using)
            {
                system_phase_switch(SysIdle);
                //ethercat网络完成后，就开始寻零
                cmd = CmdStart;
                xQueueSend(QueueMotionCmd, &cmd,0);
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
            else if (xQueueReceive(QueueMotionCmd, &cmd, 1) == pdTRUE)
            {
                if (cmd == CmdStart)
                {
                    MotionSystem.initial = cutter_start_task;
                    MotionSystem.execute = cutter_motion_control_task;
                    MotionSystem.quit =  cutter_motion_quit_task;
                    MotionSystem.moving_control = cutter_params_calculate;
                    
                    system_phase_switch(SysStart);
                }
                else if (cmd == CmdTest)
                {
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
        {
            // 查看网络状态
            if (MotionSystem.ecat == Ecat_Suspend)
            {
                system_phase_switch(SysError);
            }
            
            // 监控 运行过程
            ret = MotionSystem.initial(MotionSystem.sub_phase);
            if(ret == TaskRetFinish)
            {
                // 发送执行完成消息
                printf("ok\n");
                //system_phase_switch(SysRunning);
            }
            else if(ret == TaskRetFail)
            {
                // 发送执行异常消息
                system_phase_switch(SysError);
            }
            else if(ret == TaskRetTimeout)
            {
                // 发送执行超时消息
                system_phase_switch(SysError);
            }
        }break;
        
        case SysRunning:
        {
            // 查看网络状态
            if (MotionSystem.ecat == Ecat_Suspend)
            {
                system_phase_switch(SysError);
                continue;
            }
            
            // 接收 操作指令
            if (xQueueReceive(QueueMotionCmd, &cmd, 1) == pdTRUE)
            {
                if (cmd == CmdStop)
                {
                    OvertimeSet(TimerStop, 10);
                    system_phase_switch(SysQuit);
                    continue;
                }
                else
                {
                    // 发送异常指令消息
                    
                    system_phase_switch(SysQuit);
                    continue;
                }
            }
            
            // 监控 运行过程
            ret = MotionSystem.execute(MotionSystem.sub_phase);
            if(ret == TaskRetFinish)
            {
                // 发送执行完成消息
                system_phase_switch(SysQuit);
            }
            else if(ret == TaskRetFail)
            {
                // 发送执行异常消息
                system_phase_switch(SysError);
            }
            else if(ret == TaskRetTimeout)
            {
                // 发送执行超时消息
                system_phase_switch(SysError);
            }
            
            // 执行完处理
            system_phase_switch(SysIdle);
        }
        break;
        
        case SysQuit:
        {
            
            system_phase_switch(SysIdle);
        }
        
        case SysError:
        {
            // 确认并处理异常
            
            // 返回正常状态
            system_phase_switch(SysIdle);
        }
        break;

        default:
            break;
        }

        vTaskDelay(10);
    }
}

/* USER CODE END 2 */
/******************************** END THE FILE *******************************/
