#ifndef APP_CSP_TEST_H
#define APP_CSP_TEST_H
#include <stdint.h>
typedef struct {
    int32_t origin, delta, previous;
    uint32_t duration, elapsed;
} CspTest;
/* Task API. Acceptance schedules validation against fresh feedback at the next release. */
int csp_request_test(int32_t delta_raw, uint32_t duration_ms);
int csp_test_begin(CspTest *test, int32_t actual, int32_t delta_raw, uint32_t duration_ms);
int csp_test_next(CspTest *test, int32_t *position);
#endif
