#include "crf.h"
#include "mod/crf_spi_master.h"
#include <stdio.h>

CRF_SPI_MASTER_SIGNALS(CRF_SIGNAL_DEFINE)



static const crf_event_tst success_response_st = {.sig = SIG_SPI_MASTER_RESULT_SUCCESS};
static const crf_event_tst fail_response_st = {.sig = SIG_SPI_MASTER_RESULT_FAIL};

void spi_master_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    spi_master_tst* self = (spi_master_tst*)_self;

    self->config_st.driver_pst->q_pst = (crf_queue_tst *)self;

    (void)e_pst;
}

void spi_master_send_fail(crf_hsm_tst* _self, const crf_event_tst *e_pst)
{
    spi_master_tst* self = (spi_master_tst*)_self;

    CRF_POST(&fail_response_st, self->cached_tr_st.target_q_pst);

    (void)e_pst;
}

void spi_master_send_success(crf_hsm_tst* _self, const crf_event_tst *e_pst)
{
    spi_master_tst* self = (spi_master_tst*)_self;

    CRF_POST(&success_response_st, self->cached_tr_st.target_q_pst);

    (void)e_pst;
}

void spi_master_start(crf_hsm_tst* _self, const crf_event_tst *e_pst)
{
    spi_master_tst* self = (spi_master_tst*)_self;
    CRF_SIG_VAR(SIG_SPI_MASTER_TRANSACTION, t_pst, e_pst);

    self->cached_tr_st = *t_pst;

    self->config_st.driver_pst->start(self->config_st.driver_pst,
                                      t_pst->slave_idx_u8,
                                      t_pst->tx_data_pu8,
                                      t_pst->rx_data_pu8,
                                      t_pst->len_u16);
}

