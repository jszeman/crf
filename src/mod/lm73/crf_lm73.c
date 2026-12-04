#include "crf.h"
#include "lm73_functions.h"
#include "mod/crf_lm73.h"

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_read_id_reg(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_reset_ptr_reg(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_LM73_READ:
            lm73_start_read(self, e_pst);
            return crf_hsm_transition(self, s_reading);

        case SIG_SYS_TICK_1ms:
            lm73_1ms_callback(self, e_pst);
            break;
    }

    if (lm73_timeout(self, e_pst, LM73_READ_PERIOD))
    {
        lm73_reset_timer(self, e_pst);
        lm73_start_read(self, e_pst);
        return crf_hsm_transition(self, s_reading);
    }

    if (lm73_error_count(self, e_pst, LM73_MAX_ERROR_COUNT))
    {
        lm73_send_offline_event(self, e_pst);
        lm73_reset_timer(self, e_pst);
        lm73_read_id(self, e_pst);
        return crf_hsm_transition(self, s_read_id_reg);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_ADDR_NACK:
            lm73_inc_error_counter(self, e_pst);
            lm73_reset_timer(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_SUCCESS:
            lm73_update_temp(self, e_pst);
            lm73_reset_timer(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_SYS_TICK_1ms:
            lm73_1ms_callback(self, e_pst);
            break;
    }

    if (lm73_error_count(self, e_pst, LM73_MAX_ERROR_COUNT))
    {
        lm73_send_offline_event(self, e_pst);
        lm73_reset_timer(self, e_pst);
        lm73_read_id(self, e_pst);
        return crf_hsm_transition(self, s_read_id_reg);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_read_id_reg(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_SUCCESS:
            if (lm73_id_match(self, e_pst))
            {
                lm73_reset_pointer(self, e_pst);
                return crf_hsm_transition(self, s_reset_ptr_reg);
            }
            break;

        case SIG_SYS_TICK_1ms:
            lm73_1ms_callback(self, e_pst);
            break;
    }

    if (lm73_timeout(self, e_pst, LM73_RETRY_TIMEOUT))
    {
        lm73_reset_timer(self, e_pst);
        lm73_read_id(self, e_pst);
        return crf_hsm_transition(self, s_read_id_reg);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_reset_ptr_reg(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_ADDR_NACK:
            lm73_reset_timer(self, e_pst);
            lm73_read_id(self, e_pst);
            return crf_hsm_transition(self, s_read_id_reg);

        case SIG_I2C_RESULT_DATA_NACK:
            lm73_reset_timer(self, e_pst);
            lm73_read_id(self, e_pst);
            return crf_hsm_transition(self, s_read_id_reg);

        case SIG_I2C_RESULT_SUCCESS:
            lm73_send_online_event(self, e_pst);
            lm73_start_read(self, e_pst);
            return crf_hsm_transition(self, s_reading);

        case SIG_SYS_TICK_1ms:
            lm73_1ms_callback(self, e_pst);
            break;
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten lm73_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            lm73_init(self, e_pst);
            lm73_reset_timer(self, e_pst);
            lm73_read_id(self, e_pst);
            return crf_hsm_transition(self, s_read_id_reg);
    }

    return crf_hsm_ignored(self);
}