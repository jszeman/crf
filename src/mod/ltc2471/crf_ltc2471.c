#include "crf.h"
#include "ltc2471_functions.h"
#include "mod/crf_ltc2471.h"

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        ltc2471_1ms_callback((ltc2471_tst *)self, e_pst);
    }

    if (ltc2471_timeout((ltc2471_tst *)self, e_pst, LTC2471_READ_TIMEOUT))
    {
        ltc2471_start_read((ltc2471_tst *)self, e_pst);
        ltc2471_restart_timer((ltc2471_tst *)self, e_pst);
        crf_hsm_transition(self, s_reading);
        return;
    }
}

static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        ltc2471_invalidate_sample((ltc2471_tst *)self, e_pst);
        ltc2471_restart_timer((ltc2471_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        ltc2471_update_sample((ltc2471_tst *)self, e_pst);
        ltc2471_restart_timer((ltc2471_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        ltc2471_1ms_callback((ltc2471_tst *)self, e_pst);
    }

    if (ltc2471_timeout((ltc2471_tst *)self, e_pst, LTC2471_READ_TIMEOUT))
    {
        ltc2471_invalidate_sample((ltc2471_tst *)self, e_pst);
        ltc2471_restart_timer((ltc2471_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
}


void ltc2471_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        ltc2471_restart_timer((ltc2471_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
    }
}