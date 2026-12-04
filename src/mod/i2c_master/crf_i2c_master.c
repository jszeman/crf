#include "crf.h"
#include "i2c_master_functions.h"
#include "mod/crf_i2c_master.h"

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_write(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_read(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_wr_write(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_wr_read(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_R_TRANSACTION:
            i2c_master_store_transaction_info(self, e_pst);
            i2c_master_start_rx(self, e_pst);
            return crf_hsm_transition(self, s_read);

        case SIG_I2C_W_TRANSACTION:
            i2c_master_store_transaction_info(self, e_pst);
            i2c_master_start_tx(self, e_pst);
            return crf_hsm_transition(self, s_write);

        case SIG_I2C_WR_TRANSACTION:
            i2c_master_store_transaction_info(self, e_pst);
            i2c_master_start_tx(self, e_pst);
            return crf_hsm_transition(self, s_wr_write);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_write(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_R_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_READ_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_W_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WR_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WRITE_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_WRITE_SUCCESS:
            i2c_master_send_success_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_read(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_R_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_READ_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_READ_SUCCESS:
            i2c_master_send_success_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_W_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WR_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WRITE_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_wr_write(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_R_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_READ_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_W_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WR_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WRITE_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_WRITE_SUCCESS:
            i2c_master_start_rx(self, e_pst);
            return crf_hsm_transition(self, s_wr_read);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_wr_read(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_I2C_R_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_READ_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_READ_SUCCESS:
            i2c_master_send_success_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);

        case SIG_I2C_W_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WR_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;

        case SIG_I2C_WRITE_FAIL:
            i2c_master_send_fail_response(self, e_pst);
            i2c_master_stop(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten i2c_master_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            i2c_master_init(self, e_pst);
            crf_hsm_recall(self, e_pst);
            i2c_master_clear_transaction_info(self, e_pst);
            return crf_hsm_transition(self, s_idle);
    }

    return crf_hsm_ignored(self);
}