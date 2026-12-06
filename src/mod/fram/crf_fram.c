#include "crf.h"
#include "fram_functions.h"
#include "mod/crf_fram.h"

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_writing(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_MEM_READ)
    {
        fram_store_op_info((fram_tst *)self, e_pst);
        fram_read_a_chunk((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_reading);
        return;
    }
    else if (e_pst->sig == SIG_MEM_WRITE)
    {
        fram_store_op_info((fram_tst *)self, e_pst);
        fram_write_a_chunk((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_writing);
        return;
    }
}

static void s_reading(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        fram_send_read_fail_response((fram_tst *)self, e_pst);
        fram_clear_op_info((fram_tst *)self, e_pst);
        CRF_HSM_RECALL((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_DATA_NACK)
    {
        fram_send_read_fail_response((fram_tst *)self, e_pst);
        fram_clear_op_info((fram_tst *)self, e_pst);
        CRF_HSM_RECALL((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        fram_read_a_chunk((fram_tst *)self, e_pst);
        if (fram_last_transaction((fram_tst *)self, e_pst))
        {
            fram_send_read_success_response((fram_tst *)self, e_pst);
            fram_clear_op_info((fram_tst *)self, e_pst);
            CRF_HSM_RECALL((fram_tst *)self, e_pst);
            crf_hsm_transition(self, s_idle);
            return;
        }
    }
    else if (e_pst->sig == SIG_MEM_READ)
    {
        CRF_HSM_DEFER((fram_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_MEM_WRITE)
    {
        CRF_HSM_DEFER((fram_tst *)self, e_pst);
    }
}

static void s_writing(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        fram_send_write_fail_response((fram_tst *)self, e_pst);
        fram_clear_op_info((fram_tst *)self, e_pst);
        CRF_HSM_RECALL((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_DATA_NACK)
    {
        fram_send_write_fail_response((fram_tst *)self, e_pst);
        fram_clear_op_info((fram_tst *)self, e_pst);
        CRF_HSM_RECALL((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
        return;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_SUCCESS)
    {
        fram_write_a_chunk((fram_tst *)self, e_pst);
        if (fram_last_transaction((fram_tst *)self, e_pst))
        {
            fram_send_write_success_response((fram_tst *)self, e_pst);
            fram_clear_op_info((fram_tst *)self, e_pst);
            CRF_HSM_RECALL((fram_tst *)self, e_pst);
            crf_hsm_transition(self, s_idle);
            return;
        }
    }
    else if (e_pst->sig == SIG_MEM_READ)
    {
        CRF_HSM_DEFER((fram_tst *)self, e_pst);
    }
    else if (e_pst->sig == SIG_MEM_WRITE)
    {
        CRF_HSM_DEFER((fram_tst *)self, e_pst);
    }
}


void fram_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        fram_init((fram_tst *)self, e_pst);
        CRF_HSM_RECALL((fram_tst *)self, e_pst);
        crf_hsm_transition(self, s_idle);
    }
}