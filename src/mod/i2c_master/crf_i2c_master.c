#include "crf.h"
#include "i2c_master_functions.h"
#include "mod/crf_i2c_master.h"

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_write(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_read(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_wr_write(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_wr_read(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_R_TRANSACTION)
    {
        i2c_master_store_transaction_info((i2c_master_tst *)self, e_pst);
        i2c_master_start_rx((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_read);
        return;
    }
    else if (e_pst->sig == SIG_I2C_W_TRANSACTION)
    {
        i2c_master_store_transaction_info((i2c_master_tst *)self, e_pst);
        i2c_master_start_tx((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_write);
        return;
    }
    else if (e_pst->sig == SIG_I2C_WR_TRANSACTION)
    {
        i2c_master_store_transaction_info((i2c_master_tst *)self, e_pst);
        i2c_master_start_tx((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_wr_write);
        return;
    }
}

static void s_write(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_R_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_READ_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_W_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WR_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WRITE_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_WRITE_SUCCESS)
    {
        i2c_master_send_success_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
}

static void s_read(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_R_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_READ_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_READ_SUCCESS)
    {
        i2c_master_send_success_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_W_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WR_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WRITE_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
}

static void s_wr_write(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_R_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_READ_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_W_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WR_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WRITE_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_WRITE_SUCCESS)
    {
        i2c_master_start_rx((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_wr_read);
        return;
    }
}

static void s_wr_read(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_R_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_READ_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_READ_SUCCESS)
    {
        i2c_master_send_success_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_W_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WR_TRANSACTION)
    {
        CRF_HSM_DEFER((i2c_master_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_I2C_WRITE_FAIL)
    {
        i2c_master_send_fail_response((i2c_master_tst *)self, e_pst);
        i2c_master_stop((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
}


void i2c_master_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        i2c_master_init((i2c_master_tst *)self, e_pst);
        CRF_HSM_RECALL((i2c_master_tst *)self, e_pst);
        i2c_master_clear_transaction_info((i2c_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
    }
}