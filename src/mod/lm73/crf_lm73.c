#include "crf.h"
#include "lm73_functions.h"
#include "mod/crf_lm73.h"

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_read_id_reg(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_reset_ptr_reg(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_LM73_READ)
    {
        lm73_start_read((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_reading);
        return;
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        lm73_1ms_callback((lm73_tst *)self, e_pst);
    }

    if (lm73_timeout((lm73_tst *)self, e_pst, LM73_READ_PERIOD))
    {
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_start_read((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_reading);
        return;
    }

    if (lm73_error_count((lm73_tst *)self, e_pst, LM73_MAX_ERROR_COUNT))
    {
        lm73_send_offline_event((lm73_tst *)self, e_pst);
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
        return;
    }
}

static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        lm73_inc_error_counter((lm73_tst *)self, e_pst);
        lm73_reset_timer((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        lm73_update_temp((lm73_tst *)self, e_pst);
        lm73_reset_timer((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        lm73_1ms_callback((lm73_tst *)self, e_pst);
    }

    if (lm73_error_count((lm73_tst *)self, e_pst, LM73_MAX_ERROR_COUNT))
    {
        lm73_send_offline_event((lm73_tst *)self, e_pst);
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
        return;
    }
}

static void s_read_id_reg(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        if (lm73_id_match((lm73_tst *)self, e_pst))
        {
            lm73_reset_pointer((lm73_tst *)self, e_pst);
            crf_hsm_transition(self, s_reset_ptr_reg);
            return;
        }
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        lm73_1ms_callback((lm73_tst *)self, e_pst);
    }

    if (lm73_timeout((lm73_tst *)self, e_pst, LM73_RETRY_TIMEOUT))
    {
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
        return;
    }
}

static void s_reset_ptr_reg(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_DATA_NACK)
    {
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        lm73_send_online_event((lm73_tst *)self, e_pst);
        lm73_start_read((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_reading);
        return;
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        lm73_1ms_callback((lm73_tst *)self, e_pst);
    }
}


void lm73_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        lm73_init((lm73_tst *)self, e_pst);
        lm73_reset_timer((lm73_tst *)self, e_pst);
        lm73_read_id((lm73_tst *)self, e_pst);
        crf_hsm_transition(self, s_read_id_reg);
    }
}