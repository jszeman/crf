#include "crf.h"
#include "ltc2471_functions.h"
#include "mod/crf_ltc2471.h"

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_SYS_TICK_1ms:
            ltc2471_1ms_callback(self, e_pst);
            break;
    }

    if (ltc2471_timeout(self, e_pst, LTC2471_READ_TIMEOUT))
    {
        ltc2471_start_read(self, e_pst);
        ltc2471_restart_timer(self, e_pst);
        return crf_hsm_transition(self, s_reading);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_ADDR_NACK:
            ltc2471_invalidate_sample(self, e_pst);
            ltc2471_restart_timer(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_SUCCESS:
            ltc2471_update_sample(self, e_pst);
            ltc2471_restart_timer(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_SYS_TICK_1ms:
            ltc2471_1ms_callback(self, e_pst);
            break;
    }

    if (ltc2471_timeout(self, e_pst, LTC2471_READ_TIMEOUT))
    {
        ltc2471_invalidate_sample(self, e_pst);
        ltc2471_restart_timer(self, e_pst);
        return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten ltc2471_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            ltc2471_restart_timer(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}