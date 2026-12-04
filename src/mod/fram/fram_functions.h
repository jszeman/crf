#ifndef FRAM_FUNCTIONS_H
#define FRAM_FUNCTIONS_H

#include "crf.h"
#include "mod/crf_fram.h"
#include "stdbool.h"

/* The following functions shall be implemented by the user */

void fram_clear_op_info (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Initialize private fields.
*/
void fram_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Prepare and send a transaction to the I2C master to read a chunk of data from the FRAM.
*/
void fram_read_a_chunk (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Send a read fail event to the queue designated by the read event.
*/
void fram_send_read_fail_response (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Send a read success event to the queue designated by the read event.
*/
void fram_send_read_success_response (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Send a write fail event to the queue designated by the read event.
*/
void fram_send_write_fail_response (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Send a write success event to the queue designated by the read event.
*/
void fram_send_write_success_response (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Make a local copy of the operation event so fields can be used later. 
*/
void fram_store_op_info (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
Prepare and send a transaction to the I2C master to write a chunk of data to the FRAM.
*/
void fram_write_a_chunk (crf_hsm_tst *self, const crf_event_tst *e_pst);


bool fram_last_transaction (crf_hsm_tst *self, const crf_event_tst *e_pst);


typedef enum fram_state_id_ten
{
    S_IDLE = 1,
    S_READING = 2,
    S_WRITING = 3,
} fram_state_id_ten;

/*
Signals:
    SIG_I2C_RESULT_ADDR_NACK 
    SIG_I2C_RESULT_DATA_NACK 
    SIG_I2C_RESULT_SUCCESS 
    SIG_MEM_READ 
    SIG_MEM_WRITE 

The following functions shall be declared and implemented by the user:


The following guards shall be declared and implemented by the user:

*/

#endif