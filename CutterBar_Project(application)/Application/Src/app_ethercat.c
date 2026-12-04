#include "app_ethercat.h"
#include "app_csp_test.h"
#include "ctrl_eth.h"
#include "ethercat.h"
#include "tim.h"
#include <string.h>

volatile CspDiagnostics csp;
volatile CspCommand csp_command;
volatile int32_t csp_test_delta_raw;
volatile uint32_t csp_test_duration_ms;
QueueHandle_t qMsgServoReg;

static const uint32_t rx_map[] = {0x60400010, 0x60600008, 0x607a0020};
static const uint32_t tx_map[] = {0x60410010, 0x60640020, 0x606c0020, 0x60770010, 0x60610008};
static uint8_t iomap[sizeof(CspRxPdo) + sizeof(CspTxPdo)];
static CspTarget points[32];
static unsigned head, count;
static uint32_t entry_seq;
static int fresh, op_requested;
static uint32_t session_start;
static int64_t previous_dc, first_sync_ns;
static CspTest test;
static int8_t mode_request;

static uint32_t read_le(const uint8_t *p, unsigned n)
{
    uint32_t value = 0;
    for (unsigned i = 0; i < n; ++i)
        value |= (uint32_t)p[i] << (8*i);
    return value;
}

static void write_le(uint8_t *p, unsigned n, uint32_t value)
{
    for (unsigned i = 0; i < n; ++i)
        p[i] = (uint8_t)(value >> (8*i));
}

static int errors_clear(void)
{
    ec_errort error;
    int ok = 1;
    while (ec_poperror(&error)) {
        csp.sdo_error_type = error.Etype;
        csp.sdo_error_code = (uint32_t)error.AbortCode;
        ok = 0;
    }
    return ok;
}

static int read_object(uint16_t index, uint8_t sub, unsigned bytes, uint32_t *value)
{
    uint8_t data[4] = {0};
    int size = sizeof(data); /* SOEM takes buffer capacity in, actual length out. */
    csp.sdo_index = index;
    csp.sdo_sub = sub;
    csp.sdo_wkc = ec_SDOread(CSP_SLAVE, index, sub, FALSE, &size, data, EC_TIMEOUTRXM);
    csp.sdo_size = size;
    if (!errors_clear() || csp.sdo_wkc != 1 || size != (int)bytes)
        return 0;
    csp.sdo_value = *value = read_le(data, bytes);
    return 1;
}

static int check_object(uint16_t index, uint8_t sub, unsigned bytes, uint32_t expected)
{
    uint32_t actual;
    return read_object(index, sub, bytes, &actual) && actual == expected;
}

static int set_object(uint16_t index, uint8_t sub, unsigned bytes, uint32_t value)
{
    uint8_t data[4];
    csp.sdo_index = index;
    csp.sdo_sub = sub;
    write_le(data, bytes, value);
    csp.sdo_wkc = ec_SDOwrite(CSP_SLAVE, index, sub, FALSE, bytes, data, EC_TIMEOUTRXM);
    return errors_clear() && csp.sdo_wkc == 1 && check_object(index, sub, bytes, value);
}

static int map_pdo(uint16_t assignment, uint16_t index, const uint32_t *map, unsigned n)
{
    if (!set_object(assignment, 0, 1, 0) || !set_object(index, 0, 1, 0))
        return 0;
    for (unsigned i = 0; i < n; ++i)
        if (!set_object(index, i+1, 4, map[i]))
            return 0;
    if (!set_object(index, 0, 1, n) || !set_object(assignment, 1, 2, index) ||
        !set_object(assignment, 0, 1, 1) || !check_object(assignment, 1, 2, index) ||
        !check_object(index, 0, 1, n))
        return 0;
    for (unsigned i = 0; i < n; ++i)
        if (!check_object(index, i+1, 4, map[i]))
            return 0;
    return 1;
}

static int check_sync(void)
{
    uint32_t period, raw_exp;
    if (!check_object(0x1c32, 1, 2, 2) ||
        !check_object(0x1c32, 2, 4, CSP_PERIOD_NS) ||
        !read_object(0x60c2, 1, 1, &period) || !read_object(0x60c2, 2, 1, &raw_exp))
        return 0;
    int exponent = (int8_t)raw_exp;
    if (exponent < -6 || exponent > -3 || period < 1 || period > 250)
        return 0;
    while (exponent++ < -3) {
        if (period % 10)
            return 0;
        period /= 10;
    }
    return period == 1;
}

static int configure_dc(uint16_t address)
{
    uint8_t active = 0;
    uint32_t period = 0;
    int64_t start = 0;
    if (!ec_configdc() || !ec_slave[CSP_SLAVE].hasdc || !ec_group[0].hasdc)
        return 0;
    ec_dcsync0(CSP_SLAVE, TRUE, CSP_PERIOD_NS, CSP_SYNC0_SHIFT_NS);
    if (ec_FPRD(address, ECT_REG_DCSYNCACT, 1, &active, EC_TIMEOUTRET) != 1 ||
        ec_FPRD(address, ECT_REG_DCCYCLE0, 4, &period, EC_TIMEOUTRET) != 1 ||
        ec_FPRD(address, ECT_REG_DCSTART0, 8, &start, EC_TIMEOUTRET) != 1)
        return 0;
    first_sync_ns = etohll(start);
    return active == 3 && etohl(period) == CSP_PERIOD_NS && first_sync_ns > 0 &&
           (first_sync_ns - CSP_SYNC0_SHIFT_NS) % CSP_PERIOD_NS == 0;
}

static int configure_bus(void)
{
    uint32_t decel;
    uint16_t type;
    if (!ec_init("eth0") || ec_BRD(0, ECT_REG_TYPE, sizeof(type), &type, EC_TIMEOUTRET) != 1 ||
        ec_config_init(FALSE) != 1 || ec_slavecount != 1)
        return 0;
    ec_slavet *s = &ec_slave[CSP_SLAVE];
    if (ec_statecheck(CSP_SLAVE, EC_STATE_PRE_OP, EC_TIMEOUTSTATE) != EC_STATE_PRE_OP ||
        s->state != EC_STATE_PRE_OP || s->eep_man != 0x539 || s->eep_id != 0x02200901 || !errors_clear())
        return 0;
    if (!map_pdo(0x1c12, 0x1600, rx_map, 3) || !map_pdo(0x1c13, 0x1a00, tx_map, 5) ||
        !set_object(0x605a, 0, 2, 2) || !read_object(0x6085, 0, 4, &decel) || !decel ||
        !set_object(0x10f1, 2, 2, 9))
        return 0;
    csp.quick_stop_decel = decel;
    /* Optional PRE-OP register request. Only the two validated stop settings
       may be re-applied. Runtime writes cannot enter the bus owner. */
    struct ServoRegister reg;
    if (xQueueReceive(qMsgServoReg, &reg, 0) == pdPASS) {
        if (reg.id != 0 || reg.size != 2 ||
            !((reg.main_addr == 0x605a && reg.sub_addr == 0 && reg.value == 2) ||
              (reg.main_addr == 0x10f1 && reg.sub_addr == 2 && reg.value == 9)) ||
            !set_object(reg.main_addr, reg.sub_addr, reg.size, reg.value))
            return 0;
    }
    if (!configure_dc(s->configadr))
        return 0;
    /* The owner checked every assignment and mapping entry. Supply these
       exact SM sizes to SOEM so its generic mailbox discovery cannot fall
       back to the EEPROM default mapping on a failed SDO. */
    if (!check_object(0x1c00, 3, 1, 3) || !check_object(0x1c00, 4, 1, 4) ||
        !s->SM[2].StartAddr || !s->SM[3].StartAddr)
        return 0;
    s->SMtype[2] = 3;
    s->SMtype[3] = 4;
    s->Obits = 8 * sizeof(CspRxPdo);
    s->Ibits = 8 * sizeof(CspTxPdo);
    s->SM[2].SMlength = htoes(sizeof(CspRxPdo));
    s->SM[3].SMlength = htoes(sizeof(CspTxPdo));
    s->fixed_pdo_map = TRUE;
    if (ec_config_map(iomap) != sizeof(iomap) || !errors_clear() ||
        s->Obytes != sizeof(CspRxPdo) || s->Ibytes != sizeof(CspTxPdo) ||
        s->outputs != iomap || s->inputs != iomap + sizeof(CspRxPdo) ||
        s->Ostartbit || s->Istartbit || ec_group[0].nsegments != 1)
        return 0;
    csp.expected_wkc = 2 * ec_group[0].outputsWKC + ec_group[0].inputsWKC;
    uint16_t sm_out = 0, sm_in = 0;
    if (ec_FPRD(s->configadr, ECT_REG_SM0 + 2*sizeof(ec_smt) + 2,
                sizeof(sm_out), &sm_out, EC_TIMEOUTRET) != 1 ||
        ec_FPRD(s->configadr, ECT_REG_SM0 + 3*sizeof(ec_smt) + 2,
                sizeof(sm_in), &sm_in, EC_TIMEOUTRET) != 1 ||
        etohs(sm_out) != sizeof(CspRxPdo) || etohs(sm_in) != sizeof(CspTxPdo))
        return 0;
    return csp.expected_wkc == 3 &&
           ec_statecheck(CSP_SLAVE, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE) == EC_STATE_SAFE_OP &&
           s->state == EC_STATE_SAFE_OP && check_sync();
}

static void enter(CspState state)
{
    csp.state = state;
    entry_seq = csp.cycle_seq;
    csp.motion_permitted = state == CSP_HOLD || state == CSP_STREAM || state == CSP_TEST;
}

static void trip(CspFault reason)
{
    if (csp.fault == F_NONE)
        csp.fault = reason;
    enter(CSP_FAULT);
    csp.controlword = 2; /* Quick Stop, if the link can still carry PDOs. */
    count = 0;
}

int csp_submit_target(unsigned axis, CspTarget point)
{
    int accepted = 0;
    if (axis != 0)
        return 0;
    taskENTER_CRITICAL();
    if ((csp.state == CSP_HOLD || csp.state == CSP_STREAM) && count < 32) {
        points[(head + count) % 32] = point;
        ++count;
        accepted = 1;
    }
    taskEXIT_CRITICAL();
    return accepted;
}

int csp_request_test(int32_t delta_raw, uint32_t duration_ms)
{
    int accepted = 0;
    taskENTER_CRITICAL();
    if (csp.state == CSP_HOLD && csp_command == CMD_NONE && duration_ms) {
        csp_test_delta_raw = delta_raw;
        csp_test_duration_ms = duration_ms;
        csp_command = CMD_TEST;
        accepted = 1;
    }
    taskEXIT_CRITICAL();
    return accepted;
}

static int apply_target(int32_t target)
{
    int64_t step = (int64_t)target - csp.target_raw;
    if (step < -CSP_MAX_STEP_RAW || step > CSP_MAX_STEP_RAW) {
        trip(F_TARGET);
        return 0;
    }
    csp.target_raw = target;
    return 1;
}

static void executor(CspCommand cmd)
{
    uint16_t status = csp.statusword & 0x006f;
    int disabled = (csp.statusword & 0x004f) == 0x0040;
    int ready = fresh && csp.op && csp.link_ok && csp.lock_count >= CSP_LOCK_CYCLES;
    if (cmd == CMD_STOP && csp.state != CSP_FAULT && csp.state != CSP_RESET &&
        csp.state != CSP_STOPPING) {
        count = 0;
        enter(CSP_STOPPING);
    }
    if (csp.state == CSP_FAULT) {
        if (cmd == CMD_RESET && ready &&
            ((csp.statusword & 0x004f) == 8 || disabled)) {
            enter(CSP_RESET);
            csp.controlword = disabled ? 0 : 0x0080;
        }
        return;
    }
    if (csp.state != CSP_IDLE && !csp.motion_permitted &&
        csp.cycle_seq - entry_seq >= CSP_TRANSITION_MS) {
        trip(F_TIMEOUT);
        return;
    }
    switch (csp.state) {
    case CSP_IDLE:
        csp.controlword = 0;
        if (fresh)
            csp.target_raw = csp.actual_raw;
        if (cmd == CMD_ENABLE && ready && disabled) {
            mode_request = 8;
            enter(CSP_MODE);
        }
        break;
    case CSP_MODE:
        if (fresh && csp.mode_display == 8) {
            csp.target_raw = csp.actual_raw;
            csp.controlword = 6;
            enter(CSP_READY);
        }
        break;
    case CSP_READY:
        csp.target_raw = csp.actual_raw;
        if (status == 0x21) {
            csp.controlword = 7;
            enter(CSP_SWITCH);
        }
        break;
    case CSP_SWITCH:
        csp.target_raw = csp.actual_raw;
        if (status == 0x23) {
            csp.controlword = 15;
            enter(CSP_ENABLE);
        }
        break;
    case CSP_ENABLE:
        if (status == 0x27)
            enter(CSP_HOLD);
        break;
    case CSP_HOLD:
    case CSP_STREAM:
    case CSP_TEST:
        if (cmd == CMD_HOLD) {
            count = 0;
            enter(CSP_HOLD);
        } else if (cmd == CMD_STREAM && csp.state == CSP_HOLD) {
            enter(CSP_STREAM);
        } else if (cmd == CMD_TEST && csp.state == CSP_HOLD) {
            count = 0;
            if (!csp_test_begin(&test, csp.actual_raw, csp_test_delta_raw, csp_test_duration_ms)) {
                trip(F_TARGET);
                break;
            }
            enter(CSP_TEST);
        }
        if (csp.state == CSP_STREAM) {
            if (!count || points[head].cycle_seq != csp.cycle_seq) {
                trip(F_TARGET);
                break;
            }
            int32_t next = points[head].target_position_raw;
            head = (head + 1) % 32;
            --count;
            apply_target(next);
        } else if (csp.state == CSP_TEST) {
            int32_t target;
            if (!csp_test_next(&test, &target))
                trip(F_TARGET);
            else if (apply_target(target) && test.elapsed == test.duration)
                enter(CSP_HOLD);
        }
        break;
    case CSP_STOPPING:
        csp.controlword = 2;
        if (fresh && disabled) {
            csp.controlword = 0;
            enter(CSP_IDLE);
        }
        break;
    case CSP_RESET:
        csp.controlword = 0; /* bit 7 pulse is exactly one transmitted cycle */
        if (ready && disabled) {
            csp.fault = F_NONE;
            csp.target_raw = csp.actual_raw;
            enter(CSP_IDLE);
        }
        break;
    default:
        trip(F_STATE);
    }
}

static void feedback(void)
{
    CspTxPdo input;
    memcpy(&input, ec_slave[CSP_SLAVE].inputs, sizeof(input));
    csp.statusword = read_le(input.statusword, 2);
    csp.actual_raw = (int32_t)read_le(input.position, 4);
    csp.velocity_raw = (int32_t)read_le(input.velocity, 4);
    csp.torque_raw = (int16_t)read_le(input.torque, 2);
    csp.mode_display = (int8_t)input.mode;
    if ((csp.statusword & 8) && csp.state != CSP_RESET)
        trip(F_DRIVE);
    else if (csp.state >= CSP_READY && csp.state <= CSP_TEST && csp.mode_display != 8)
        trip(F_MODE);
    else if (csp.motion_permitted && (csp.statusword & 0x006f) != 0x0027)
        trip(F_STATE);
}

static void send_image(void)
{
    CspRxPdo output;
    write_le(output.controlword, 2, csp.controlword);
    output.mode = (uint8_t)mode_request;
    write_le(output.position, 4, (uint32_t)csp.target_raw);
    memcpy(ec_slave[CSP_SLAVE].outputs, &output, sizeof(output));
}

static uint32_t magnitude(int32_t v)
{
    return v < 0 ? (uint32_t)-(int64_t)v : (uint32_t)v;
}

static void update_phase(int valid)
{
    int locked = csp.lock_count >= CSP_LOCK_CYCLES;
    int32_t correction = 0;
    if (valid && ec_DCtime >= first_sync_ns && ec_DCtime > 0) {
        int32_t phase = (int32_t)(ec_DCtime % CSP_PERIOD_NS);
        int32_t error = (phase - CSP_SYNC0_SHIFT_NS + CSP_FRAME_ADVANCE_NS) % CSP_PERIOD_NS;
        if (error >= CSP_PERIOD_NS/2)
            error -= CSP_PERIOD_NS;
        if (error < -CSP_PERIOD_NS/2)
            error += CSP_PERIOD_NS;
        csp.phase_error_ns = error;
        uint32_t abs_error = magnitude(error);
        if (abs_error > csp.max_phase_error_ns)
            csp.max_phase_error_ns = abs_error;
        if (csp.op && abs_error > csp.max_op_phase_error_ns)
            csp.max_op_phase_error_ns = abs_error;
        int64_t interval = ec_DCtime - previous_dc;
        if (previous_dc && interval > CSP_PERIOD_NS/2 && interval < 3*CSP_PERIOD_NS/2 &&
            abs_error <= CSP_PHASE_WINDOW_NS) {
            if (csp.lock_count < CSP_LOCK_CYCLES)
                ++csp.lock_count;
        } else {
            csp.lock_count = 0;
        }
        /* Proportional phase feedback, quantized to 1 us at TIM6. */
        correction = -error / 4000;
        if (correction > 20) correction = 20;
        if (correction < -20) correction = -20;
        previous_dc = ec_DCtime;
    } else {
        csp.lock_count = 0;
        previous_dc = 0;
    }
    if (locked && !csp.lock_count) {
        ++csp.sync_losses;
        if (csp.op)
            trip(F_DC);
    }
    csp.correction_us = correction;
    /* ARR has no preload. Never lower it behind a late task's CNT. */
    if (TIM6->CNT < CSP_EXEC_US)
        TIM6->ARR = 999 + correction;
}

static int remaining_us(uint64_t deadline)
{
    uint64_t now = osal_monotonic_us();
    return now >= deadline ? 0 : (int)(deadline - now);
}

/* Perform one bounded AL transaction after the PDO exchange. Keep sending
   outputs while the slave processes the SAFE-OP -> OP request. */
static void service_al(uint64_t deadline)
{
    uint16_t state = 0;
    int budget = remaining_us(deadline);
    if (!budget)
        return;
    if (!op_requested && csp.lock_count >= CSP_LOCK_CYCLES) {
        state = htoes(EC_STATE_OPERATIONAL);
        if (ec_FPWR(ec_slave[CSP_SLAVE].configadr, ECT_REG_ALCTL,
                    sizeof(state), &state, budget) == 1)
            op_requested = 1;
        else
            trip(F_AL);
    } else {
        ec_alstatust al = {0};
        int rc = ec_FPRD(ec_slave[CSP_SLAVE].configadr, ECT_REG_ALSTAT,
                         sizeof(al), &al, budget);
        csp.al_state = etohs(al.alstatus);
        csp.al_status_code = etohs(al.alstatuscode);
        if (rc != 1 || (csp.al_state != EC_STATE_OPERATIONAL &&
                       (csp.op || csp.al_state != EC_STATE_SAFE_OP))) {
            csp.op = 0;
            trip(F_AL);
        } else {
            csp.op = op_requested && csp.al_state == EC_STATE_OPERATIONAL;
        }
    }
    if (!csp.op && csp.cycle_seq - session_start >= CSP_TRANSITION_MS)
        trip(F_AL);
}

static int cycle(uint32_t seq, uint64_t release, uint64_t start, int late)
{
    uint64_t deadline = release + CSP_EXEC_US;
    CspCommand cmd = csp_command;
    csp_command = CMD_NONE;
    csp.cycle_seq = seq;
    csp.link_ok = eth_link_sample();
    if (!csp.link_ok)
        trip(F_LINK);
    if (late)
        trip(F_TIMING);
    /* Reconfigure only on explicit reset after the link has returned and
       the preceding exchange could not deliver operational feedback. */
    if (cmd == CMD_RESET && csp.state == CSP_FAULT && !late && csp.link_ok &&
        (!csp.op || !fresh))
        return 0;
    /* A detected fault supersedes user commands from this release. */
    executor(late || !csp.link_ok ? CMD_NONE : cmd);
    send_image();
    int sent = 0;
    int wkc = EC_NOFRAME;
    fresh = 0;
    /* Keep a late enabled frame out of the next Sync0 slot even if the
       general execution budget still has time left. */
    eth_deadline_us = deadline;
    if (csp.controlword == 15) {
        uint64_t tx_limit = release + (CSP_FRAME_ADVANCE_NS - CSP_PHASE_WINDOW_NS) / 1000;
        if (tx_limit < eth_deadline_us)
            eth_deadline_us = tx_limit;
    }
    if (remaining_us(eth_deadline_us)) {
        ec_DCtime = 0;
        sent = ec_send_processdata();
        uint64_t rx_start = osal_monotonic_us();
        uint64_t rx_end = rx_start + CSP_RX_US;
        eth_deadline_us = rx_end < deadline ? rx_end : deadline;
        /* Drain any successfully submitted indices even on a partial TX. */
        wkc = ec_receive_processdata(remaining_us(eth_deadline_us));
        uint64_t received = osal_monotonic_us();
        uint32_t elapsed = (uint32_t)(received - rx_start);
        if (elapsed > csp.max_rx_us)
            csp.max_rx_us = elapsed;
        if (received >= eth_deadline_us)
            wkc = EC_NOFRAME;
    }
    eth_deadline_us = deadline;
    if (sent && wkc == EC_NOFRAME)
        ++eth_rx_errors;
    csp.wkc = wkc;
    if (!sent)
        trip(F_TX);
    if (csp.op && wkc != csp.expected_wkc) {
        ++csp.wkc_errors;
        trip(F_WKC);
    }
    fresh = csp.op && sent && wkc == csp.expected_wkc && !late;
    if (fresh)
        feedback();
    update_phase(sent && wkc > 0 && !late && (!csp.op || fresh));
    service_al(deadline);
    eth_deadline_us = 0;
    csp.tx_errors = eth_tx_errors;
    csp.rx_errors = eth_rx_errors;
    if (csp.op)
        ++csp.op_cycles;
    uint64_t end = osal_monotonic_us();
    uint32_t exec = (uint32_t)(end - start);
    if (exec > csp.max_exec_us)
        csp.max_exec_us = exec;
    uint32_t response = (uint32_t)(end - release);
    if (response > csp.max_response_us)
        csp.max_response_us = response;
    if (end >= deadline || late || seq != csp_release_seq) {
        ++csp.overruns;
        trip(F_TIMING);
    }
    if (csp.op && fresh && csp.lock_count >= CSP_LOCK_CYCLES && csp.fault == F_NONE) {
        if (csp.op_good_run < UINT32_MAX)
            ++csp.op_good_run;
    } else {
        csp.op_good_run = 0;
    }
    return 1;
}

static void run_cycles(void)
{
    uint32_t previous_seq = csp_release_seq;
    uint64_t previous_start = 0;
    session_start = previous_seq;
    op_requested = 0;
    previous_dc = 0;
    fresh = 0;
    csp.op = csp.lock_count = 0;
    csp_command = CMD_NONE;
    TIM6->CNT = 0;
    TIM6->ARR = 999;
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK) {
        trip(F_TIMING);
        vTaskSuspend(NULL);
        return;
    }
    for (;;) {
        if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(3))) {
            ++csp.overruns;
            csp.op_good_run = 0;
            fresh = 0;
            update_phase(0);
            trip(F_TIMING);
            continue;
        }
        /* Read sequence, timestamp and timer age coherently. A notification
           racing a wakeup can only select the newest release, never replay it. */
        uint32_t seq, age;
        uint64_t start;
        do {
            seq = csp_release_seq;
            start = osal_monotonic_us();
            age = TIM6->CNT;
        } while (seq != csp_release_seq || (TIM6->SR & TIM_SR_UIF));
        if (seq == previous_seq)
            continue;
        uint32_t gap = seq - previous_seq;
        csp.missed_cycles += gap - 1;
        if (age > csp.max_release_latency_us)
            csp.max_release_latency_us = age;
        uint64_t interval = start - previous_start;
        if (previous_start) {
            uint64_t jitter = interval > 1000 ? interval - 1000 : 1000 - interval;
            if (jitter > csp.max_jitter_us)
                csp.max_jitter_us = jitter > UINT32_MAX ? UINT32_MAX : (uint32_t)jitter;
        }
        /* Elapsed time also detects lost timer flags during a long interrupt mask. */
        int late = gap != 1 || age >= CSP_EXEC_US || (previous_start && interval >= 1500);
        previous_seq = seq;
        previous_start = start;
        if (!cycle(seq, start - age, start, late))
            break;
    }
    HAL_TIM_Base_Stop_IT(&htim6);
    ulTaskNotifyTake(pdTRUE, 0);
    csp.op = 0;
    csp.op_good_run = 0;
    fresh = 0;
}

void ethercat_pdo_process(void *arg)
{
    (void)arg;
    qMsgServoReg = xQueueCreate(1, sizeof(struct ServoRegister));
    if (!qMsgServoReg || HAL_TIM_Base_Start(&htim12) != HAL_OK ||
        HAL_TIM_Base_Start(&htim5) != HAL_OK) {
        trip(F_CONFIG);
        vTaskSuspend(NULL);
        return;
    }
    int mac_ready = 0;
    for (;;) {
        if (!mac_ready)
            mac_ready = EtherCat_Initial();
        if (mac_ready && configure_bus()) {
            /* A rebuilt bus remains fault-latched. A fresh RESET in OP
               acknowledges the drive and then a separate ENABLE is needed. */
            run_cycles();
            continue;
        }
        trip(F_CONFIG);
        csp_command = CMD_NONE;
        do {
            vTaskDelay(pdMS_TO_TICKS(20));
            (void)osal_monotonic_us();
        } while (csp_command != CMD_RESET);
        csp_command = CMD_NONE;
    }
}
