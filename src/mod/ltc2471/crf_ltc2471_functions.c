#include "ltc2471_functions.h"
#include "mod/crf_ltc2471.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

CRF_LTC2471_SIGNALS(CRF_SIGNAL_DEFINE)


static const crf_event_tst ltc2471_error_event_st = {.sig = SIG_LTC2471_ERROR};

void ltc2471_1ms_callback(ltc2471_tst *self, const crf_event_tst *e_pst)
{
    self->timer_cnt_u32++;

    (void)e_pst;
}

void ltc2471_invalidate_sample(ltc2471_tst *self, const crf_event_tst *e_pst)
{
    self->sample_valid_b = false;

    CRF_EMIT(&ltc2471_error_event_st);

    (void)e_pst;
}

void ltc2471_restart_timer(ltc2471_tst *self, const crf_event_tst *e_pst)
{
    self->timer_cnt_u32 = 0;

    (void)e_pst;
}

void ltc2471_start_read(ltc2471_tst *self, const crf_event_tst *e_pst)
{
    self->t_st.super.sig =      SIG_I2C_R_TRANSACTION;
    self->t_st.write_cnt_u16 =  0;
    self->t_st.read_cnt_u16 =   2;
    self->rx_buff_au8[0] =      0;
    self->rx_buff_au8[1] =      0;
    self->t_st.slave_addr_u16 = self->config_st.address_u8;
    self->t_st.target_q_pst =   (crf_queue_tst *)self;
    self->t_st.read_data_pu8 =  self->rx_buff_au8;

    CRF_EMIT(&self->t_st);

    (void)e_pst;
}

void ltc2471_update_sample(ltc2471_tst *self, const crf_event_tst *e_pst)
{
    ltc2471_sample_tst* sample_pst = CRF_NEW(SIG_LTC2471_SAMPLE);

    if (NULL == sample_pst) return;

    // Compile the value of the Temperature Data Register into a variable
    uint16_t t_u16 =            self->rx_buff_au8[0];
    t_u16 <<= 8;
    t_u16 |=                    self->rx_buff_au8[1];

    sample_pst->sample_u16 =    t_u16;
    sample_pst->id_u16 =        self->config_st.address_u8;

    self->last_sample_u16 =     t_u16;
    self->sample_valid_b =      true;
    
    CRF_EMIT(sample_pst);

    (void)e_pst;
}

bool ltc2471_timeout(ltc2471_tst *self, const crf_event_tst *e_pst, uint32_t timeout_u32)
{
    return self->timer_cnt_u32 > timeout_u32;

    (void)e_pst;
}

#ifdef CRF_SEND_EXAMPLES
/*
 * Example send function, compiled only with CRF_SEND_EXAMPLES.
 *
 * It has a branch for every signal this module emits. Copy it into your
 * application, and replace the targets with your own. The module tests use
 * it as their send function, and fail when the module emits a signal that
 * has no branch here, so it stays up to date.
 */

extern i2c_master_tst   i2c_master_st;  // The I2C master of the bus the LTC2471 sits on.
extern crf_queue_tst    app_q_st;       // The queue of whoever wants the samples.

void ltc2471_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (SIG_I2C_R_TRANSACTION == e_pst->sig)
    {
        CRF_POST(e_pst, &i2c_master_st);
    }
    else if (SIG_LTC2471_SAMPLE == e_pst->sig)
    {
        CRF_POST_TO_QUEUE(e_pst, &app_q_st);
    }
    else if (SIG_LTC2471_ERROR == e_pst->sig)
    {
        CRF_POST_TO_QUEUE(e_pst, &app_q_st);
    }
    else
    {
        CRF_SEND_UNHANDLED(self, e_pst);
    }
}
#endif
