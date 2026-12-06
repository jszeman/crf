#include "crf.h"
#include "spi_master_functions.h"
#include "mod/crf_spi_master.h"

static void s_spi_master_idle(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_spi_master_busy(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_spi_master_idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_SPI_MASTER_TRANSACTION)
    {
        spi_master_start((spi_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_spi_master_busy);
        return;
    }
}

static void s_spi_master_busy(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_SPI_DRIVER_TRANSFER_FAIL)
    {
        spi_master_send_fail((spi_master_tst *)self, e_pst);
        CRF_HSM_RECALL((spi_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_spi_master_idle);
        return;
    }
    else if (e_pst->sig == SIG_SPI_DRIVER_TRANSFER_SUCCESS)
    {
        spi_master_send_success((spi_master_tst *)self, e_pst);
        CRF_HSM_RECALL((spi_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_spi_master_idle);
        return;
    }
    else if (e_pst->sig == SIG_SPI_MASTER_TRANSACTION)
    {
        CRF_HSM_DEFER((spi_master_tst *)self, e_pst);
    }
}


void spi_master_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        spi_master_init((spi_master_tst *)self, e_pst);
        CRF_HSM_RECALL((spi_master_tst *)self, e_pst);
        crf_hsm_transition(self, s_spi_master_idle);
    }
}