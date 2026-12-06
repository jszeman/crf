#include "crf.h"
#include "mod/crf_spi_master.h"
#include <stdio.h>

CRF_SPI_MASTER_SIGNALS(CRF_SIGNAL_DEFINE)



static const crf_event_tst success_response_st = {.sig = SIG_SPI_MASTER_RESULT_SUCCESS};
static const crf_event_tst fail_response_st = {.sig = SIG_SPI_MASTER_RESULT_FAIL};

void spi_master_init(spi_master_tst *self, const crf_event_tst *e_pst)
{
    self->config_st.driver_pst->q_pst = (crf_queue_tst *)self;

    (void)e_pst;
}

void spi_master_send_fail(spi_master_tst *self, const crf_event_tst *e_pst)
{
    CRF_POST_TO_QUEUE(&fail_response_st, self->cached_tr_st.target_q_pst);

    (void)e_pst;
}

void spi_master_send_success(spi_master_tst *self, const crf_event_tst *e_pst)
{
    CRF_POST_TO_QUEUE(&success_response_st, self->cached_tr_st.target_q_pst);

    (void)e_pst;
}

void spi_master_start(spi_master_tst *self, const crf_event_tst *e_pst)
{
    CRF_SIG_VAR(SIG_SPI_MASTER_TRANSACTION, t_pst, e_pst);

    self->cached_tr_st = *t_pst;

    self->config_st.driver_pst->start(self->config_st.driver_pst,
                                      t_pst->slave_idx_u8,
                                      t_pst->tx_data_pu8,
                                      t_pst->rx_data_pu8,
                                      t_pst->len_u16);
}

