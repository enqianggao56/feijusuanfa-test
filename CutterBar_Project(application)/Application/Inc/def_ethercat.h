#ifndef DEF_ETHERCAT_H
#define DEF_ETHERCAT_H
#include <stdint.h>

/* Application axis 0 has just one process image, at SOEM address 1. */
#define CSP_SLAVE              1
#define CSP_PERIOD_NS          1000000
#define CSP_SYNC0_SHIFT_NS     0
#define CSP_FRAME_ADVANCE_NS   250000
#define CSP_EXEC_US            500
#define CSP_RX_US              200
#define CSP_PHASE_WINDOW_NS    30000
#define CSP_LOCK_CYCLES        64
#define CSP_TRANSITION_MS      2000
#define CSP_MAX_STEP_RAW       100  /* commissioning limit, raw units per ms */

typedef struct {
    uint8_t controlword[2], mode, position[4];
} CspRxPdo;
typedef struct {
    uint8_t statusword[2], position[4], velocity[4], torque[2], mode;
} CspTxPdo;
typedef char CspRxSizeCheck[sizeof(CspRxPdo) == 7 ? 1 : -1];
typedef char CspTxSizeCheck[sizeof(CspTxPdo) == 13 ? 1 : -1];

typedef struct {
    uint32_t cycle_seq;
    int32_t target_position_raw;
} CspTarget;
#endif
