#include "lm73_functions.h"
#include "mod/crf_lm73.h"
#include <stdio.h>

CRF_LM73_SIGNALS(CRF_SIGNAL_DEFINE)


void lm73_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);

    lm73_tst*   self =          (lm73_tst *)_self;

    self->counter_u32 =         0;
    self->error_counter_u32 =   0;

    self->t_st.super.sig =      SIG_I2C_WR_TRANSACTION;
    self->t_st.slave_addr_u16 = self->config_st.address_u8;
    self->t_st.target_q_pst =   (crf_queue_tst *)self;
    self->t_st.read_data_pu8 =  self->rx_buff_au8;
    self->t_st.write_data_pu8 = self->tx_buff_au8;

    (void)e_pst;
}

/*Increase the timer counter.*/
void lm73_1ms_callback(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    lm73_tst*   self = (lm73_tst *)_self;

    self->counter_u32++;

    (void)e_pst;
}

/*Increase the error counter.*/
void lm73_inc_error_counter(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    lm73_tst*   self = (lm73_tst *)_self;

    self->error_counter_u32++;

    (void)e_pst;
}

/*Try to read the ID register from the LM73 by sending a write-read transaction to the I2C master.*/
void lm73_read_id(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);

    lm73_tst*   self = (lm73_tst *)_self;

    self->t_st.super.sig =      SIG_I2C_WR_TRANSACTION;
    self->t_st.write_cnt_u16 =  1;
    self->t_st.read_cnt_u16 =   2;
    self->tx_buff_au8[0] =      7;
    self->rx_buff_au8[0] =      0;
    self->rx_buff_au8[1] =      0;

    self->super.send(_self, (const crf_event_tst *)(&self->t_st));

    (void)e_pst;
}

void lm73_reset_pointer(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);

    lm73_tst*   self = (lm73_tst *)_self;

    self->t_st.super.sig =      SIG_I2C_W_TRANSACTION;
    self->t_st.write_cnt_u16 =  1;
    self->t_st.read_cnt_u16 =   0;
    self->tx_buff_au8[0] =      0;

    self->super.send(_self, (const crf_event_tst *)(&self->t_st));

    (void)e_pst;
}

/*Send a SIG_LM73_OFFLINE event. This can be used to detect communication errors between the module and the I2C slave.*/
void lm73_send_offline_event(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    lm73_tst*   self = (lm73_tst *)_self;

    self->valid_b = false;

    CRF_TYPEOF(SIG_LM73_OFFLINE)* offline_pst = CRF_NEW(SIG_LM73_OFFLINE);

    offline_pst->id_u16 = self->config_st.id_u16;

    CRF_EMIT(offline_pst);

    (void)e_pst;
}

/*Send a SIG_LM73_ONLINE event. This can be used to detect successful initialization.*/
void lm73_send_online_event(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    lm73_tst*   self = (lm73_tst *)_self;

    CRF_TYPEOF(SIG_LM73_ONLINE)* online_pst = CRF_NEW(SIG_LM73_ONLINE);

    online_pst->id_u16 = self->config_st.id_u16;

    CRF_EMIT(online_pst);

    (void)e_pst;
}

/*Reset the timer counter.*/
void lm73_reset_timer(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s\n", __FUNCTION__);
    
    lm73_tst*   self = (lm73_tst *)_self;

    self->counter_u32 = 0;

    (void)e_pst;
}

/*Send a read transaction to the LM73.*/
void lm73_start_read(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{    
    //printf("\n%s\n", __FUNCTION__);
    
    lm73_tst*   self = (lm73_tst *)_self;

    self->t_st.super.sig =      SIG_I2C_R_TRANSACTION;
    self->t_st.write_cnt_u16 =  0;
    self->t_st.read_cnt_u16 =   2;
    self->rx_buff_au8[0] =      0;
    self->rx_buff_au8[1] =      0;

    self->super.send(_self, (const crf_event_tst *)(&self->t_st));

    (void)e_pst;
}

/*Update the temperature display and send an event with the new value.*/
void lm73_update_temp(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    lm73_tst*   self = (lm73_tst *)_self;

    lm73_temp_tst* temp_pst = CRF_NEW(SIG_LM73_TEMP); //lm73_temp_tst

    if (NULL == temp_pst) return;

    // Compile the value of the Temperature Data Register into a variable
    uint16_t tdr_reg_u16 = self->rx_buff_au8[0];
    tdr_reg_u16 <<= 8;
    tdr_reg_u16 |= self->rx_buff_au8[1];

    // Convert the TDR reg format to Celsius:
    //  1: remove the sign bit
    //  2: shift down 7 bits
    //  3: restore the sign
    int16_t temp_c_i16 = tdr_reg_u16 >> 7;
    temp_c_i16 |= (tdr_reg_u16 & 0x8000) ? 0xfe00 : 0;

    //printf("%x --> %d\n", tdr_reg_u16, temp_c_i16);

    temp_pst->super.sig = SIG_LM73_TEMP;
    temp_pst->temp_C_i16 = temp_c_i16;
    temp_pst->id_u16 = self->config_st.id_u16;

    self->temp_C_i16 = temp_c_i16;
    self->valid_b = true;
    
    CRF_EMIT(temp_pst);

    if (self->error_counter_u32)
    {
        self->error_counter_u32--;
    }

    (void)e_pst;
}

/*True, if the response data is equal to 0x190. See LM73 datasheet section: 7.5.1.7 Identification Register*/
bool lm73_id_match(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    lm73_tst*   self = (lm73_tst *)_self;

    // Compile the value of the Identification Register into a variable
    uint16_t idr_reg_u16 = self->rx_buff_au8[0];
    idr_reg_u16 <<= 8;
    idr_reg_u16 |= self->rx_buff_au8[1];

    //printf("%x\n", idr_reg_u16);

    return LM73_ID_REG_VALUE == idr_reg_u16;

    (void)e_pst;
}

/*Return true, if the error counter is greater or equal then the parameter.*/
bool lm73_error_count(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t error_cnt_threshold_u16)
{   
    lm73_tst*   self = (lm73_tst *)_self;

    return self->error_counter_u32 >= error_cnt_threshold_u16;

    (void)e_pst;
}

bool lm73_timeout(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint32_t timeout_u32)
{  
    lm73_tst*   self = (lm73_tst *)_self;

    return self->counter_u32 >= timeout_u32;

    (void)e_pst;
}
