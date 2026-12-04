#include "crf.h"
#include "spi_master_functions.h"
#include "mod/crf_spi_master.h"

static crf_hsm_result_ten s_spi_master_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s_spi_master_busy(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s_spi_master_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_SPI_MASTER_TRANSACTION:
            spi_master_start(self, e_pst);
            return crf_hsm_transition(self, s_spi_master_busy);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s_spi_master_busy(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case SIG_SPI_DRIVER_TRANSFER_FAIL:
            spi_master_send_fail(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_spi_master_idle);

        case SIG_SPI_DRIVER_TRANSFER_SUCCESS:
            spi_master_send_success(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_spi_master_idle);

        case SIG_SPI_MASTER_TRANSACTION:
            crf_hsm_defer(self, e_pst);
            break;
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten spi_master_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            spi_master_init(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s_spi_master_idle);
    }

    return crf_hsm_ignored(self);
}