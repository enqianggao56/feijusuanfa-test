#include "app_csp_test.h"
#include "def_ethercat.h"

int csp_test_begin(CspTest *t, int32_t actual, int32_t delta, uint32_t duration)
{
    int64_t end = (int64_t)actual + delta;
    int64_t distance = delta < 0 ? -(int64_t)delta : delta;
    /* Maximum of ds/du is 15/8. Integer rounding adds less than one unit. */
    if (!duration || end < INT32_MIN || end > INT32_MAX ||
        distance * 15 > (int64_t)8 * duration * CSP_MAX_STEP_RAW)
        return 0;
    t->origin = t->previous = actual;
    t->delta = delta;
    t->duration = duration;
    t->elapsed = 0;
    return 1;
}

int csp_test_next(CspTest *t, int32_t *position)
{
    if (t->elapsed >= t->duration)
        return 0;
    double u = (double)++t->elapsed / t->duration;
    double offset = t->delta * u*u*u * (10.0 + u * (-15.0 + 6.0*u));
    int64_t next = t->origin + (int64_t)(offset + (offset < 0 ? -0.5 : 0.5));
    if (next < INT32_MIN || next > INT32_MAX ||
        next - t->previous > CSP_MAX_STEP_RAW || t->previous - next > CSP_MAX_STEP_RAW)
        return 0;
    *position = t->previous = (int32_t)next;
    return 1;
}
