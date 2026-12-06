#include "fram_functions.h"
#include "mod/crf_fram.h"
#include <stdio.h>


static const mem_status_tst read_success_event_st = {.super.sig = SIG_MEM_READ_SUCCESS};
static const mem_status_tst write_success_event_st = {.super.sig = SIG_MEM_WRITE_SUCCESS};

void fram_init(fram_tst *self, const crf_event_tst *e_pst)
{
    self->t_st.super.sig =      SIG_I2C_WR_TRANSACTION;
    self->t_st.slave_addr_u16 = self->config_st.address_u8;
    self->t_st.target_q_pst =   (crf_queue_tst *)self;
    self->t_st.read_data_pu8 =  self->rx_buff_au8;
    self->t_st.write_data_pu8 = self->tx_buff_au8;

    (void)e_pst;
}

/*Prepare and send a transaction to the I2C master to write a chunk of data to the FRAM.*/
void fram_write_a_chunk(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);

    self->bytes_remaining_u32 -= self->t_st.write_cnt_u16 > 2 ? self->t_st.write_cnt_u16 - 2 : 0;

    if (0 == self->bytes_remaining_u32) return;

    /* Calculate the transfer length. */
    uint8_t size_u8 = self->op_st.len_u32 < self->config_st.chunk_size_u8
        ?
            self->op_st.len_u32
        :
            self->config_st.chunk_size_u8;

    /*
     * Prepare the transaction structure. Some of the fields are prepared in the init function.
     */

    // The FRAMs use 17 bit address, where the 17th bit is the LSB of the slave address
    self->t_st.slave_addr_u16 = (self->op_st.address_u32 > 0xffff)
        ?
            (self->config_st.address_u8 | 1)
        :
            self->config_st.address_u8;
    
    self->t_st.write_cnt_u16 =  2 + size_u8; // Two address bytes + data length
    self->t_st.super.sig =      SIG_I2C_W_TRANSACTION;

    /*
     * Fill up the write buffer. The first 2 bytes are the address the rest is data.
     */

    self->tx_buff_au8[0] =      (self->op_st.address_u32 >> 8) & 0xff;
    self->tx_buff_au8[1] =      self->op_st.address_u32 & 0xff;

    for (uint32_t i = 0; i < size_u8; i++)
    {
        self->tx_buff_au8[i+2] = *(self->op_st.buff_pu8)++;
    }

    CRF_EMIT(&self->t_st);

    /*
     * Prepare for the next chunk.
     */
    self->op_st.len_u32 -= size_u8;
    self->op_st.address_u32 += size_u8;

    (void)e_pst;
}


/*Prepare and send a transaction to the I2C master to read a chunk of data from the FRAM.*/
void fram_read_a_chunk(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);

    self->bytes_remaining_u32 -= self->t_st.read_cnt_u16;

    //printf("%d %x ", self->bytes_remaining_u32, self->op_st.address_u32);

    if (0 == self->bytes_remaining_u32) return;

    /* Calculate the transfer length. */
    uint8_t size_u8 = self->op_st.len_u32 < self->config_st.chunk_size_u8
        ?
            self->op_st.len_u32
        :
            self->config_st.chunk_size_u8;

    self->t_st.slave_addr_u16 = (self->op_st.address_u32 > 0xffff)
                                ?
                                    (self->config_st.address_u8 | 1)
                                :
                                    self->config_st.address_u8;
    self->t_st.super.sig =      SIG_I2C_WR_TRANSACTION;
    self->t_st.write_cnt_u16 =  2;
    self->t_st.read_cnt_u16 =   size_u8;
    self->t_st.read_data_pu8 =  self->op_st.buff_pu8;
    self->tx_buff_au8[0] =      (self->op_st.address_u32 >> 8) & 0xff;
    self->tx_buff_au8[1] =      self->op_st.address_u32 & 0xff;

    CRF_EMIT(&self->t_st);

    /*
     * Prepare for the next chunk.
     */
    self->op_st.len_u32 -= size_u8;
    self->op_st.address_u32 += size_u8;
    self->op_st.buff_pu8 += size_u8;

    (void)e_pst;
}

/*Send a read fail event to the queue designated by the read event.*/
void fram_send_read_fail_response(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);

    CRF_TYPEOF(SIG_MEM_READ_FAIL)* status_pst = CRF_NEW(SIG_MEM_READ_FAIL);

    if (NULL == status_pst) return;

    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        status_pst->error_en = MEM_EC_HW_ACCESS_ERROR;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_DATA_NACK)
    {
        status_pst->error_en = MEM_EC_INVALID_ADDRESS;
    }

    status_pst->address_u32 = self->op_st.address_u32 - self->t_st.read_cnt_u16;
    
    CRF_POST_TO_QUEUE(status_pst, self->op_st.q_pst);
}

/*Send a read success event to the queue designated by the read event.*/
void fram_send_read_success_response(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    CRF_POST_TO_QUEUE(&read_success_event_st, self->op_st.q_pst);

    (void)e_pst;
}

/*Make a local copy of the operation event so fields can be used later. */
void fram_store_op_info(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    const mem_op_tst *op_st = (const mem_op_tst *)e_pst;

    self->op_st = *op_st;

    self->bytes_remaining_u32 = self->op_st.len_u32;
    self->t_st.read_cnt_u16 = 0;
    self->t_st.write_cnt_u16 = 0;

    //printf(" %d ", self->op_st.len_u32);
}

void fram_clear_op_info(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    self->op_st = (mem_op_tst){0};
    self->bytes_remaining_u32 = 0;

    (void)e_pst;
}

/*Send a write fail event to the queue designated by the read event.*/
void fram_send_write_fail_response(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    CRF_TYPEOF(SIG_MEM_WRITE_FAIL)* status_pst = CRF_NEW(SIG_MEM_WRITE_FAIL);

    if (NULL == status_pst) return;

    if (e_pst->sig == SIG_I2C_RESULT_ADDR_NACK)
    {
        status_pst->error_en = MEM_EC_HW_ACCESS_ERROR;
    }
    else if (e_pst->sig == SIG_I2C_RESULT_DATA_NACK)
    {
        status_pst->error_en = MEM_EC_INVALID_ADDRESS;
    }

    status_pst->address_u32 = self->op_st.address_u32 - (self->t_st.write_cnt_u16 - 2);

    CRF_POST_TO_QUEUE(status_pst, self->op_st.q_pst);
}

/*Send a write success event to the queue designated by the read event.*/
void fram_send_write_success_response(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    self->op_st.q_pst->put(self->op_st.q_pst, (const crf_event_tst *)&write_success_event_st);

    (void)e_pst;
}

/*Returns true, if we don't need to read more data from the FRAM.*/
bool fram_all_data_read(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    return 0 == self->bytes_remaining_u32 ? true : false;

    (void)e_pst;
}

/*Returns true, if we don't need to write more data to the FRAM.*/
bool fram_all_data_written(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    return 0 == self->op_st.len_u32 ? true : false;

    (void)e_pst;
}


bool fram_last_transaction(fram_tst *self, const crf_event_tst *e_pst)
{
    //printf("\n%s ", __FUNCTION__);
    
    return 0 == self->bytes_remaining_u32 ? true : false;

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
 *
 * Read and write results are not emitted: they go to the queue given in
 * the request.
 */

extern i2c_master_tst   i2c_master_st;  // The I2C master of the bus the FRAM sits on.

void fram_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if ((SIG_I2C_W_TRANSACTION == e_pst->sig) ||
        (SIG_I2C_WR_TRANSACTION == e_pst->sig))
    {
        CRF_POST(e_pst, &i2c_master_st);
    }
    else
    {
        CRF_SEND_UNHANDLED(self, e_pst);
    }
}
#endif
