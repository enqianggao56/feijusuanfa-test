#include <math.h>
#include <stdbool.h>
#include <string.h>
#include "speedplan.h"


struct SPMoveParams
{
	float S;
	float v_0;
	float v_max;
	float a_max;
	float acc_min;
	float acc_max;
	float T[3];
	float time;
	float J;
};

struct {
	enum SPStatus status;
	struct SPParams params;
	struct SPMoveParams trace, backstart;
	struct SPMoveParams stop, backstop;
	unsigned long period_count;
	float T_b4;
	float cur_pos;
} g_sprt;


static bool init_start_move_params(struct SPMoveParams *start, float S, float v_max)
{
	start->S = S;
	start->v_max = v_max;
	start->v_0 = 0;
	float acc_min = pow(start->v_max, 2) / (2 * start->S);
	float acc_max = pow(start->v_max, 2) / start->S;
	start->acc_min = acc_min < g_sprt.params.Speed.acc_min? g_sprt.params.Speed.acc_min : acc_min;
	start->acc_max = acc_max > g_sprt.params.Speed.acc_max? g_sprt.params.Speed.acc_max : acc_max;
	if (start->acc_max <= start->acc_min)
		return false;
	float k = 0.8;
	start->a_max = k * start->acc_max + (1 - k) * start->acc_min;
	start->T[0] = 2 * start->S / start->v_max - start->v_max / start->a_max;
	start->T[1] = 2 * start->v_max / start->a_max - 2 * start->S / start->v_max;
	start->T[2] = start->T[0];
	start->time = start->T[0] + start->T[1] + start->T[2];
	start->J = start->a_max / start->T[0];

	return true;
}

static bool init_stop_move_params(struct SPMoveParams *stop, float S, float v_max)
{
	stop->S = S;
	stop->v_max = v_max;
	stop->v_0 = stop->v_max;
	float acc_min = -pow(stop->v_max, 2) / stop->S;
	float acc_max = -pow(stop->v_max, 2) / (2 * stop->S);
	stop->acc_min = fabs(acc_min) > g_sprt.params.Speed.acc_max? -g_sprt.params.Speed.acc_max : acc_min;
	stop->acc_max = fabs(acc_max) < g_sprt.params.Speed.acc_min? -g_sprt.params.Speed.acc_min : acc_max;
	if (stop->acc_max <= stop->acc_min)
		return false;
	float k = 0.8;
	stop->a_max = k * stop->acc_max + (1 - k) * stop->acc_min;
	stop->T[0] = 2 * stop->S / stop->v_max + stop->v_max / stop->a_max;
	stop->T[1] = -2 * stop->S / stop->v_max - 2 * stop->v_max / stop->a_max;
	stop->T[2] = stop->T[0];
	stop->time = stop->T[0] + stop->T[1] + stop->T[2];
	stop->J = stop->a_max / stop->T[0];

	return true;
}

void sp_init_params(const struct SPParams *params)
{
	memcpy(&g_sprt.params, params, sizeof(struct SPParams));
	memset(&g_sprt.trace, 0, sizeof(struct SPMoveParams));
	memset(&g_sprt.backstart, 0, sizeof(struct SPMoveParams));
	memset(&g_sprt.stop, 0, sizeof(struct SPMoveParams));
	memset(&g_sprt.backstop, 0, sizeof(struct SPMoveParams));
	g_sprt.status = SPStatusIdle;
	g_sprt.period_count = 0;
	g_sprt.cur_pos = 0;
}

/*********************************************************
Name:    sp_sync_position
Funtion: 停止旧轨迹并同步规划器位置
Input:   position 实际位置
Output:  无
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
void sp_sync_position(float position)
{
    g_sprt.status = SPStatusIdle;
    g_sprt.period_count = 0;
    g_sprt.cur_pos = position;
}

bool sp_set_command(enum SPCommand command)
{
	switch (command) {
	case SPCommandTrace:
		if (g_sprt.status != SPStatusIdle)
			return false;
		g_sprt.status = SPStatusTraceStart;
		break;
	case SPCommandStop:
		if (g_sprt.status != SPStatusTraceComplete)
			return false;
		g_sprt.status = SPStatusStopStart;
		break;
	case SPCommandEmergencyStop:
		if (g_sprt.status == SPStatusIdle)
			return false;
		g_sprt.status = SPStatusEmergencyStop;
		break;
	default:
		break;
	}
	return true;
}

static float v_func(float v_0, float J, float T[3], float t)
{
	float T_1 = T[0];
	float T_2 = T[1];
	float T_3 = T[2];
	float t1 = T_1;
	float t2 = T_1 + T_2;
	float t3 = T_1 + T_2 + T_3;

	float dt;
	float v = 0;

	if (t > 0 && t <= t1) {
		v = v_0 + J * pow(t, 2) / 2;
	} else if (t1 < t && t <= t2) {
		dt = t - t1;
		v = v_func(v_0, J, T, t1) + J * T_1 * dt;
	} else if (t2 < t && t <= t3) {
		dt = t - t2;
		v = v_func(v_0, J, T, t2) + J * T_1 * dt - J * pow(dt, 2) / 2;
	}

	return v;
}

static float S_func(float v_0, float J, float T[3], float t)
{
	float T_1 = T[0];
	float T_2 = T[1];
	float T_3 = T[2];
	float t1 = T_1;
	float t2 = T_1 + T_2;
	float t3 = T_1 + T_2 + T_3;

	float dt;
	float s = 0;

	if (t > 0 && t <= t1) {
		s = v_0 * t + J * pow(t, 3) / 6;
	} else if (t1 < t && t <= t2) {
		dt = t - t1;
		s = S_func(v_0, J, T, t1) + v_func(v_0, J, T, t1) * dt + J * T_1 * pow(dt, 2) / 2;
	} else if (t2 < t && t <= t3) {
		dt = t - t2;
		s = S_func(v_0, J, T, t2) + v_func(v_0, J, T, t2) * dt + J * T_1 * pow(dt, 2) / 2 - J * pow(dt, 3) / 6;
	}

	return s;
}

static enum SPError check_back_move()
{
	float S_trace_next = g_sprt.trace.S;
	float cut_time = g_sprt.params.Cutter.T_cutter + g_sprt.params.Cutter.T_hold + g_sprt.params.Cutter.T_loose;
	float T_back = (g_sprt.params.workpiece.length - g_sprt.trace.S - 2 * g_sprt.stop.S - S_trace_next) / g_sprt.params.platform.vel_workpiece
					- cut_time - g_sprt.params.Cutter.end_remain;
	if (T_back <= 0) {
		return SPErrorBackTimeInvalid;
	}
	float S_back = g_sprt.params.platform.distance - g_sprt.params.Cutter.S_off;
	float v_bmax_min = S_back / (T_back - g_sprt.params.Cutter.zero_remain);
	float v_bmax_max = 2 * v_bmax_min;
	v_bmax_min = v_bmax_min < g_sprt.params.Speed.vel_min? g_sprt.params.Speed.vel_min : v_bmax_min;
	v_bmax_max = v_bmax_max > g_sprt.params.Speed.vel_max? g_sprt.params.Speed.vel_max : v_bmax_max;
	if (v_bmax_max <= v_bmax_min) {
		return SPErrorVelOutOfRange;
	}
	struct SPMoveParams mp;
	float S_bstart, S_bstop;
	S_bstart = S_bstop = S_back / 4;
	bool ok = init_start_move_params(&mp, S_bstart, v_bmax_max);
	if (!ok) {
		return SPErrorBackStartParamsInvalid;
	}
	ok = init_stop_move_params(&mp, S_bstop, v_bmax_max);
	if (!ok) {
		return SPErrorBackStopParamsInvalid;
	}	

	return SPErrorNone;
}

enum SPError sp_checkout_params(float pipe_len)
{
	if (pipe_len >= g_sprt.params.workpiece.length) {
		return SPErrorTraceDistanceInvalid;
	}
	bool ok = init_start_move_params(&g_sprt.trace, g_sprt.params.workpiece.length - pipe_len, g_sprt.params.platform.vel_workpiece);
	if (!ok) {
		return SPErrorTraceParamsInvalid;
	}
	float cut_time = g_sprt.params.Cutter.T_cutter + g_sprt.params.Cutter.T_hold + g_sprt.params.Cutter.T_loose;
	float S_stop = g_sprt.params.platform.distance - g_sprt.trace.S - g_sprt.params.platform.vel_workpiece * cut_time;
	if (S_stop < 0) {
		return SPErrorStopDistanceInvalid;
	}
	ok = init_stop_move_params(&g_sprt.stop, S_stop, g_sprt.params.platform.vel_workpiece);
	if (!ok) {
		return SPErrorStopParamsInvalid;
	}
	enum SPError error = check_back_move();
	if (error != SPErrorNone)
		return error;
	// unsigned long count = g_sprt.trace.time / g_sprt.params.period;
	// if (count < 100) {
	// 	return SPErrorControlPeriod;
	// }
	float expected_vel = v_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, g_sprt.params.period);
	if (expected_vel > g_sprt.params.Speed.vel_max) {
		return SPErrorVelOutOfRange;
	}
	float expected_pos = S_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, g_sprt.params.period);
	if (expected_pos >= g_sprt.params.platform.distance) {
		return SPErrorDistanceOutOfRange;
	}
	return SPErrorNone;
}

struct SPOutput sp_handle(struct SPInput *input)
{
	struct SPOutput output = {.error = SPErrorNone};

	output.status = g_sprt.status;

	switch (g_sprt.status) {
	case SPStatusIdle:
		output.Cutter.expected_vel = 0;
		break;
	case SPStatusTraceStart: {
		output.Cutter.expected_vel = 0;
		if (input->pipe_len >= g_sprt.params.workpiece.length) {
			output.error = SPErrorTraceDistanceInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		bool ok = init_start_move_params(&g_sprt.trace, g_sprt.params.workpiece.length - input->pipe_len, g_sprt.params.platform.vel_workpiece);
		if (!ok) {
			output.error = SPErrorTraceParamsInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		float cut_time = g_sprt.params.Cutter.T_cutter + g_sprt.params.Cutter.T_hold + g_sprt.params.Cutter.T_loose;
		float S_stop = g_sprt.params.platform.distance - g_sprt.trace.S - g_sprt.params.platform.vel_workpiece * cut_time;
		if (S_stop < 0) {
			output.error = SPErrorStopDistanceInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		ok = init_stop_move_params(&g_sprt.stop, S_stop, g_sprt.params.platform.vel_workpiece);
		if (!ok) {
			output.error = SPErrorStopParamsInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		output.error = check_back_move();
		if (output.error != SPErrorNone) {
			g_sprt.status = SPStatusIdle;
			break;
		}
		// if (count < 100) {
		// 	output.error = SPErrorControlPeriod;
		// 	g_sprt.status = SPStatusIdle;
		// 	break;
		// }
		g_sprt.period_count = 1;
		output.Cutter.expected_vel = v_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, g_sprt.params.period);
		if (output.Cutter.expected_vel > g_sprt.params.Speed.vel_max) {
			output.error = SPErrorVelOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		output.Cutter.expected_pos = S_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, g_sprt.params.period);
		output.Cutter.expected_pos += g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		g_sprt.status = SPStatusTracing;
		break;
	}
	case SPStatusTracing: {
		++g_sprt.period_count;
		float t = g_sprt.period_count * g_sprt.params.period;
		if (t >= g_sprt.trace.time) {
			g_sprt.cur_pos += g_sprt.trace.S;
			output.Cutter.expected_pos = g_sprt.cur_pos;
			output.Cutter.expected_vel = g_sprt.trace.v_max;
			g_sprt.status = SPStatusTracingAdjust;
			break;
		}
		output.Cutter.expected_vel = v_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, t);
		if (output.Cutter.expected_vel > g_sprt.params.Speed.vel_max) {
			output.error = SPErrorVelOutOfRange;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		output.Cutter.expected_pos = S_func(g_sprt.trace.v_0, g_sprt.trace.J, g_sprt.trace.T, t);
		output.Cutter.expected_pos += g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		break;
	}
	case SPStatusTracingAdjust:
		output.Cutter.expected_vel = g_sprt.params.platform.vel_workpiece;
		g_sprt.cur_pos += g_sprt.params.platform.vel_workpiece * g_sprt.params.period;
		output.Cutter.expected_pos = g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		g_sprt.status = SPStatusTraceComplete;
		break;
	case SPStatusTraceComplete: {
		float S_stop = g_sprt.params.platform.distance - input->Cutter.cur_pos;
		bool ok = init_stop_move_params(&g_sprt.stop, S_stop, input->Cutter.cur_vel);
		if (!ok) {
			output.error = SPErrorStopParamsInvalid;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		output.error = check_back_move();
		if (output.error != SPErrorNone) {
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		// unsigned long count = g_sprt.stop.time / g_sprt.params.period;
		// if (count < 100) {
		// 	output.error = SPErrorControlPeriod;
		// 	g_sprt.status = SPStatusEmergencyStop;
		// 	break;
		// }

		output.Cutter.expected_vel = g_sprt.params.platform.vel_workpiece;
		g_sprt.cur_pos += g_sprt.params.platform.vel_workpiece * g_sprt.params.period;
		output.Cutter.expected_pos = g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		break;
	}
	case SPStatusStopStart: {
		float S_stop = g_sprt.params.platform.distance - input->Cutter.cur_pos;
		bool ok = init_stop_move_params(&g_sprt.stop, S_stop, input->Cutter.cur_vel);
		if (!ok) {
			output.error = SPErrorStopParamsInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		output.error = check_back_move();
		if (output.error != SPErrorNone) {
			g_sprt.status = SPStatusIdle;
			break;
		}
		// unsigned long count = g_sprt.stop.time / g_sprt.params.period;
		// if (count < 100) {
		// 	output.error = SPErrorControlPeriod;
		// 	g_sprt.status = SPStatusIdle;
		// 	break;
		// }
		g_sprt.period_count = 1;
		output.Cutter.expected_vel = v_func(g_sprt.stop.v_0, g_sprt.stop.J, g_sprt.stop.T, g_sprt.params.period);
		if (output.Cutter.expected_vel > g_sprt.params.Speed.vel_max) {
			output.error = SPErrorVelOutOfRange;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		output.Cutter.expected_pos = S_func(g_sprt.stop.v_0, g_sprt.stop.J, g_sprt.stop.T, g_sprt.params.period);
		output.Cutter.expected_pos += g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		g_sprt.status = SPStatusStoping;
		break;
	}
	case SPStatusStoping: {
		++g_sprt.period_count;
		float t = g_sprt.period_count * g_sprt.params.period;
		if (t >= g_sprt.stop.time) {
			g_sprt.cur_pos += g_sprt.stop.S;
			output.Cutter.expected_pos = g_sprt.cur_pos;
			g_sprt.status = SPStatusStopingAdjust;
			break;
		}
		output.Cutter.expected_vel = v_func(g_sprt.stop.v_0, g_sprt.stop.J, g_sprt.stop.T, t);
		if (output.Cutter.expected_vel > g_sprt.params.Speed.vel_max) {
			output.error = SPErrorVelOutOfRange;
			g_sprt.status = SPStatusEmergencyStop;
			break;
		}
		output.Cutter.expected_pos = S_func(g_sprt.stop.v_0, g_sprt.stop.J, g_sprt.stop.T, t);
		output.Cutter.expected_pos += g_sprt.cur_pos;
		if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		break;
	}
	case SPStatusStopingAdjust:
		if (input->end_sensor_detected) {
			g_sprt.period_count = 0;
			output.Cutter.expected_vel = 0;
			output.Cutter.expected_pos = g_sprt.params.platform.distance;
			g_sprt.cur_pos = g_sprt.params.platform.distance;
			g_sprt.status = SPStatusStopComplete;
		} else {
			output.Cutter.expected_vel = 0.1;
			g_sprt.cur_pos += output.Cutter.expected_vel * g_sprt.params.period;
			output.Cutter.expected_pos = g_sprt.cur_pos;
			if (output.Cutter.expected_pos >= g_sprt.params.platform.distance) {
				output.error = SPErrorDistanceOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
		}
		break;
	case SPStatusStopComplete: {
		output.Cutter.expected_vel = 0;
		output.Cutter.expected_pos = g_sprt.params.platform.distance;
		++g_sprt.period_count;
		if (g_sprt.period_count * g_sprt.params.period >= g_sprt.params.Cutter.end_remain) {
			g_sprt.status = SPStatusBackStart;
			break;
		}
		break;
	}
	case SPStatusBackStart: {
		if (input->pipe_len >= g_sprt.params.workpiece.length) {
			output.error = SPErrorPipeOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		float T_back = (g_sprt.params.workpiece.length - g_sprt.trace.S - input->pipe_len) / g_sprt.params.platform.vel_workpiece - g_sprt.params.Cutter.zero_remain;
		if (T_back <= 0) {
			output.error = SPErrorBackTimeInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		float S_bstart, S_bstop;
		S_bstart = S_bstop = (T_back * g_sprt.params.Speed.vel_max + g_sprt.params.Cutter.S_off - g_sprt.params.platform.distance) / 2;
		if (S_bstart <= 0) {
			output.error = SPErrorBackTimeInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		float v_bmax_min = (g_sprt.params.platform.distance - g_sprt.params.Cutter.S_off) / T_back;
		v_bmax_min = v_bmax_min < g_sprt.params.Speed.vel_min? g_sprt.params.Speed.vel_min : v_bmax_min;
		float v_bmax = (g_sprt.params.Speed.vel_max + v_bmax_min) / 2;
		S_bstart = S_bstop = (T_back * v_bmax + g_sprt.params.Cutter.S_off - g_sprt.params.platform.distance) / 2;
		bool ok = init_start_move_params(&g_sprt.backstart, S_bstart, v_bmax);
		if (!ok) {
			output.error = SPErrorBackStartParamsInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		ok = init_stop_move_params(&g_sprt.backstop, S_bstop, v_bmax);
		if (!ok) {
			output.error = SPErrorBackStartParamsInvalid;
			g_sprt.status = SPStatusIdle;
			break;
		}
		g_sprt.T_b4 = (g_sprt.params.platform.distance - g_sprt.params.Cutter.S_off - S_bstart - S_bstop) / v_bmax;
		g_sprt.period_count = 1;
		output.Cutter.expected_vel = -v_func(g_sprt.backstart.v_0, g_sprt.backstart.J, g_sprt.backstart.T, g_sprt.params.period);
		if (fabs(output.Cutter.expected_vel) > g_sprt.params.Speed.vel_max) {
			output.error = SPErrorVelOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		output.Cutter.expected_pos = -S_func(g_sprt.backstart.v_0, g_sprt.backstart.J, g_sprt.backstart.T, g_sprt.params.period);
		output.Cutter.expected_pos += g_sprt.cur_pos;
		if (output.Cutter.expected_pos < 0) {
			output.error = SPErrorDistanceOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		g_sprt.status = SPStatusBacking;
		break;
	}
	case SPStatusBacking:
		++g_sprt.period_count;
		float t = g_sprt.period_count * g_sprt.params.period;
		if (t <= g_sprt.backstart.time) {
			output.Cutter.expected_vel = -v_func(g_sprt.backstart.v_0, g_sprt.backstart.J, g_sprt.backstart.T, t);
			if (fabs(output.Cutter.expected_vel) > g_sprt.params.Speed.vel_max) {
				output.error = SPErrorVelOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
			output.Cutter.expected_pos = -S_func(g_sprt.backstart.v_0, g_sprt.backstart.J, g_sprt.backstart.T, t);
			output.Cutter.expected_pos += g_sprt.cur_pos;
			if (output.Cutter.expected_pos < 0) {
				output.error = SPErrorDistanceOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
			break;
		} else if (t <= (g_sprt.backstart.time + g_sprt.T_b4)) {
			output.Cutter.expected_vel = -g_sprt.backstart.v_max;
			output.Cutter.expected_pos = g_sprt.cur_pos - g_sprt.backstart.S - (t - g_sprt.backstart.time) * g_sprt.backstart.v_max;
			if (output.Cutter.expected_pos < 0) {
				output.error = SPErrorDistanceOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
		} else if (t <= (g_sprt.backstart.time + g_sprt.T_b4 + g_sprt.backstop.time)) {
			output.Cutter.expected_vel = -v_func(g_sprt.backstop.v_0, g_sprt.backstop.J, g_sprt.backstop.T, t - g_sprt.backstart.time - g_sprt.T_b4);
			if (fabs(output.Cutter.expected_vel) > g_sprt.params.Speed.vel_max) {
				output.error = SPErrorVelOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
			output.Cutter.expected_pos = -S_func(g_sprt.backstop.v_0, g_sprt.backstop.J, g_sprt.backstop.T, t - g_sprt.backstart.time - g_sprt.T_b4);
			output.Cutter.expected_pos += (g_sprt.cur_pos - g_sprt.backstart.S - g_sprt.T_b4 * g_sprt.backstart.v_max);
			if (output.Cutter.expected_pos < 0) {
				output.error = SPErrorDistanceOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
		} else {
			output.Cutter.expected_vel = 0;
			g_sprt.cur_pos -= (g_sprt.backstart.S + g_sprt.T_b4 * g_sprt.backstart.v_max + g_sprt.backstop.S);
			output.Cutter.expected_pos = g_sprt.cur_pos;
			if (output.Cutter.expected_pos < 0) {
				output.error = SPErrorDistanceOutOfRange;
				g_sprt.status = SPStatusEmergencyStop;
				break;
			}
			g_sprt.period_count = 0;
			g_sprt.status = SPStatusBackComplete;
		}
		break;
	case SPStatusBackComplete: {
		output.Cutter.expected_vel = 0;
		output.Cutter.expected_pos = g_sprt.cur_pos;
		if (input->pipe_len >= g_sprt.params.workpiece.length) {
			output.error = SPErrorPipeOutOfRange;
			g_sprt.status = SPStatusIdle;
			break;
		}
		++g_sprt.period_count;
		float trace_diff = g_sprt.params.workpiece.length - input->pipe_len - g_sprt.trace.S;
		if (g_sprt.period_count * g_sprt.params.period > g_sprt.params.Cutter.zero_remain || trace_diff <= 0) {
			g_sprt.status = SPStatusTraceStart;
			break;
		}
		break;
	}
	case SPStatusEmergencyStop:
		if (input->Cutter.cur_vel == 0)
			break;
		g_sprt.status = SPStatusIdle;
		break;
	default:
		break;
	}

	return output;
}

