#include "crf.h"
#include "fram_functions.h"
#include "mod/crf_fram.h"

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_writing(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_MEM_READ:
            fram_store_op_info(self, e_pst);
            fram_read_a_chunk(self, e_pst);
            return crf_hsm_transition(self, s_reading);

        case SIG_MEM_WRITE:
            fram_store_op_info(self, e_pst);
            fram_write_a_chunk(self, e_pst);
            return crf_hsm_transition(self, s_writing);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_ADDR_NACK:
            fram_send_read_fail_response(self, e_pst);
            fram_clear_op_info(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_DATA_NACK:
            fram_send_read_fail_response(self, e_pst);
            fram_clear_op_info(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_SUCCESS:
            fram_read_a_chunk(self, e_pst);
            if (fram_last_transaction(self, e_pst))
            {
                fram_send_read_success_response(self, e_pst);
                fram_clear_op_info(self, e_pst);
                crf_hsm_recall(self, e_pst);
                return crf_hsm_transition(self, s_idle);
            }
            break;

        case SIG_MEM_READ:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_MEM_WRITE:
            crf_hsm_defer(self, e_pst);
            break;
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_writing(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_RESULT_ADDR_NACK:
            fram_send_write_fail_response(self, e_pst);
            fram_clear_op_info(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_DATA_NACK:
            fram_send_write_fail_response(self, e_pst);
            fram_clear_op_info(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_RESULT_SUCCESS:
            fram_write_a_chunk(self, e_pst);
            if (fram_last_transaction(self, e_pst))
            {
                fram_send_write_success_response(self, e_pst);
                fram_clear_op_info(self, e_pst);
                crf_hsm_recall(self, e_pst);
                return crf_hsm_transition(self, s_idle);
            }
            break;

        case SIG_MEM_READ:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_MEM_WRITE:
            crf_hsm_defer(self, e_pst);
            break;
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten fram_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            fram_init(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}