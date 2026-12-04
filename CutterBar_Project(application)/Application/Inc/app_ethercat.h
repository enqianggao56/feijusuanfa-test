#ifndef APP_ETHERCAT_H
#define APP_ETHERCAT_H
#include "def_ethercat.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

typedef enum { CSP_IDLE, CSP_MODE, CSP_READY, CSP_SWITCH, CSP_ENABLE,
               CSP_HOLD, CSP_STREAM, CSP_TEST, CSP_STOPPING, CSP_FAULT,
               CSP_RESET } CspState;
typedef enum { CMD_NONE, CMD_ENABLE, CMD_STOP, CMD_RESET, CMD_STREAM,
               CMD_HOLD, CMD_TEST } CspCommand;
typedef enum { F_NONE, F_CONFIG, F_LINK, F_TIMING, F_TX, F_WKC, F_DC,
               F_DRIVE, F_MODE, F_STATE, F_TIMEOUT, F_TARGET, F_AL } CspFault;

typedef struct {
    uint32_t cycle_seq, op_cycles, missed_cycles, overruns, max_jitter_us;
    uint32_t max_exec_us, max_response_us, max_rx_us, max_release_latency_us, tx_errors, rx_errors, wkc_errors;
    uint32_t sync_losses, lock_count, max_phase_error_ns, max_op_phase_error_ns, op_good_run;
    int32_t phase_error_ns, correction_us, actual_raw, velocity_raw, target_raw;
    int16_t torque_raw;
    int8_t mode_display;
    uint8_t link_ok, op, motion_permitted;
    int wkc, expected_wkc, sdo_wkc, sdo_size, sdo_error_type;
    uint32_t sdo_error_code, sdo_value, quick_stop_decel;
    uint16_t sdo_index, al_state, al_status_code, statusword, controlword;
    uint8_t sdo_sub;
    CspState state;
    CspFault fault;
} CspDiagnostics;

struct ServoRegister {
    uint8_t id; /* application axis */
    uint16_t main_addr;
    uint8_t sub_addr, size;
    uint32_t value;
};
extern QueueHandle_t qMsgServoReg;
extern volatile CspDiagnostics csp;
extern volatile CspCommand csp_command;
extern volatile int32_t csp_test_delta_raw;
extern volatile uint32_t csp_test_duration_ms;
extern TaskHandle_t Ethercat_Process_Handler;
extern volatile uint32_t csp_release_seq;
void ethercat_pdo_process(void *arg);
/* Task callers only. Prefill in HOLD, then issue CMD_STREAM. */
int csp_submit_target(unsigned axis, CspTarget point);
#endif
