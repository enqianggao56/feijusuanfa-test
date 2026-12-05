#ifndef SPEED_PLAN_H
#define SPEED_PLAN_H

#include <stdbool.h>

enum SPError
{
	SPErrorNone,
	SPErrorTraceDistanceInvalid,
	SPErrorTraceParamsInvalid,
	SPErrorStopParamsInvalid,
	SPErrorStopDistanceInvalid,
	SPErrorBackTimeInvalid,
	SPErrorBackStartParamsInvalid,
	SPErrorBackStopParamsInvalid,
	SPErrorDistanceOutOfRange,
	SPErrorVelOutOfRange,
	SPErrorAccOutOfRange,
	SPErrorControlPeriod,
	SPErrorPipeOutOfRange
};

enum SPStatus
{
	SPStatusIdle,		   // 空闲
	SPStatusTraceStart,	   // 启动追踪
	SPStatusTracing,	   // 追踪中
	SPStatusTracingAdjust, // 追踪调节
	SPStatusTraceComplete, // 追踪完成，可以启动切割
	SPStatusStopStart,	   // 启动停止
	SPStatusStoping,	   // 停止中
	SPStatusStopingAdjust, // 停止到终点时的调节
	SPStatusStopComplete,  // 停止到终点完成
	SPStatusBackStart,	   // 启动返回
	SPStatusBacking,	   // 返回中
	SPStatusBackComplete,  // 返回完成
	SPStatusEmergencyStop  // 紧急停止中
};

enum SPCommand
{
	SPCommandTrace,		   // 启动追踪
	SPCommandStop,		   // 切割完毕，启动停止后返回锯车
	SPCommandEmergencyStop // 紧急停止，暂时未作处理
};

/*
struct SPParams
{
	float S;				// 锯床长度
	float pipe_vel;			// 管速
	float vel_min;			// 锯车最小速度
	float vel_max;			// 锯车最大速度
	float acc_min;			// 锯车最小加速度
	float acc_max;			// 锯车最大加速度
	float S_cut;			// 切割的管长
	float T_hold;			// 锯车到达锯床终点的缓冲时间
	float T_bhold;			// 锯车返回起点的缓冲时间
	float S_off;			// 锯车返回起点与零位的距离
	float period;			// 执行周期
	float cut_time;			// 预估的切割时间（夹紧+切割+松夹）
};

struct SPInput
{
	float car_vel;			// 运行时据车速度
	float car_pos;			// 运行时锯车位置
	float pipe_vel;			// 管速
	float pipe_len;			// 当前检测的管长
	bool zero_sensor_detected;	// 检测锯车零位传感器
	bool end_sensor_detected;	// 检测锯车终端传感器
};

struct SPOutput
{
	enum SPError error;		// 返回错误码
	enum SPStatus status;	// 返回状态
	float expected_vel;		// 输出速度
};
*/

struct SPParams
{
	struct
	{
		float vel_workpiece; // 工件传递速度
		float distance;		 // 锯床长度
	} platform;				 // 锯床参数
	struct
	{
		int shape;	   // 形状 默认圆形
		int high;	   // 高度
		int width;	   // 宽度
		int length;	   // 长度
		int thickness; // 厚度
		int diameter;  // 直径
	} workpiece;	   // 工件参数
	struct
	{
		float vel_min; // 锯车最小速度
		float vel_max; // 锯车最大速度
		float acc_min; // 锯车最小加速度
		float acc_max; // 锯车最大加速度
	} Speed;		   // 锯头速度参数
	struct
	{
		float end_remain;  // 锯车到达锯床终点的缓冲时间
		float zero_remain; // 锯车返回起点的缓冲时间
		float S_off;	   // 锯车返回起点与零位的距离
		float T_cutter;	   // 预估的切割时间
		float T_hold;	   // 预估的夹紧时间
		float T_loose;	   // 预估的松夹时间
	} Cutter;			   // 锯头切割参数
	float period;		   // 执行周期
};

struct SPInput
{
	struct
	{
		float cur_vel; // 运行时据车速度
		float cur_pos; // 运行时锯车位置
	} Cutter;

	float pipe_vel;			   // 工件速度
	float pipe_len;			   // 工件长度，距离顶点长度，切割完成归零，计算工件顶点到切割头位置
	bool zero_sensor_detected; // 检测锯车零位传感器
	bool end_sensor_detected;  // 检测锯车终端传感器
};

struct SPOutput
{
	enum SPError error;	  // 返回错误码
	enum SPStatus status; // 返回当前追踪阶段
	bool CutterStatus;	  // 切割状态

	struct
	{
		float expected_vel; // 输出速度
		float expected_pos; // 输出位置
	} Cutter;				// 锯头参数
};

// 初始化参数
void sp_init_params(const struct SPParams *params);
void sp_sync_position(float position);

/**
 * 判断参数合法性
 * SPErrorTraceDistanceInvalid: 追踪距离
 * SPErrorTraceParamsInvalid: 工件长度/工件传递速度/追踪距离
 * SPErrorStopDistanceInvalid: 切割夹紧松夹时间/追踪距离/工件传递速度
 * SPErrorStopParamsInvalid: 切割夹紧松夹时间/追踪距离/工件传递速度
 * SPErrorBackTimeInvalid：切割夹紧松夹时间/工件长度/工件传递速度/返回距离/end_remain
 * SPErrorVelOutOfRange：S_off/zero_remain/vel_min/vel_max
 * SPErrorBackStartParamsInvalid：SPErrorBackTimeInvalid/SPErrorVelOutOfRange所涉及的参数不合理
 * SPErrorBackStopParamsInvalid：SPErrorBackTimeInvalid/SPErrorVelOutOfRange所涉及的参数不合理
 * SPErrorVelOutOfRange: 输出速度不合理
 * SPErrorDistanceOutOfRange: 输出位置不合理
 */
enum SPError sp_checkout_params(float pipe_len);

// 设置命令
bool sp_set_command(enum SPCommand command);

// 周期处理函数，暂时不知道周期多少合适，需测试
struct SPOutput sp_handle(struct SPInput *input);

#endif // SPEED_PLAN_H
