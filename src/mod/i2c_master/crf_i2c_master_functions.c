#include "crf.h"
#include "mod/crf_i2c_master.h"
#include <stdio.h>

CRF_I2C_MASTER_SIGNALS(CRF_SIGNAL_DEFINE)



static const crf_event_tst success_response_st = {.sig = SIG_I2C_RESULT_SUCCESS};
static const crf_event_tst addr_nack_response_st = {.sig = SIG_I2C_RESULT_ADDR_NACK};
static const crf_event_tst data_nack_response_st = {.sig = SIG_I2C_RESULT_DATA_NACK};

void i2c_master_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    i2c_master_tst *self = (i2c_master_tst *)_self;

    self->config_st.driver_pst->q_pst = (crf_queue_tst *)self;

    (void)e_pst;    
}


void i2c_master_store_transaction_info(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    i2c_master_tst *self = (i2c_master_tst *)_self;

    self->cached_tr_st = *((i2c_transaction_tst *)e_pst);
}

void i2c_master_clear_transaction_info(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)self;

    (void)e_pst;
}

void i2c_master_send_success_response(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    i2c_master_tst *self = (i2c_master_tst *)_self;

    self->cached_tr_st.target_q_pst->put(self->cached_tr_st.target_q_pst, &success_response_st);

    (void)e_pst;
}

void i2c_master_send_fail_response(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    i2c_master_tst *self = (i2c_master_tst *)_self;

    if (self->config_st.driver_pst->status_un.bit_st.addr_nack_u16)
    {
        self->cached_tr_st.target_q_pst->put(self->cached_tr_st.target_q_pst, &addr_nack_response_st);
    }
    else if (self->config_st.driver_pst->status_un.bit_st.data_nack_u16)
    {
        self->cached_tr_st.target_q_pst->put(self->cached_tr_st.target_q_pst, &data_nack_response_st);
    }

    (void)e_pst;

}

void i2c_master_start_rx(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);

    i2c_master_tst *self = (i2c_master_tst *)_self;

    i2c_transaction_tst *t_pst = &self->cached_tr_st;

    self->config_st.driver_pst->start_rx(self->config_st.driver_pst, t_pst->slave_addr_u16, t_pst->read_data_pu8, t_pst->read_cnt_u16);

    (void)e_pst;
}

void i2c_master_start_tx(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);

    i2c_master_tst *self = (i2c_master_tst *)_self;

    i2c_transaction_tst *t_pst = &self->cached_tr_st;

    self->config_st.driver_pst->start_tx(self->config_st.driver_pst, t_pst->slave_addr_u16, t_pst->write_data_pu8, t_pst->write_cnt_u16);

    (void)e_pst;
}

void i2c_master_stop(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);
    
    i2c_master_tst *self = (i2c_master_tst *)_self;

    self->config_st.driver_pst->stop(self->config_st.driver_pst);

    (void)e_pst;
}
