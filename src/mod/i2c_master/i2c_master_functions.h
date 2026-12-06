#ifndef I2c_MASTER_FUNCTIONS_H
#define I2c_MASTER_FUNCTIONS_H

#include "crf.h"
#include "mod/crf_i2c_master.h"
#include "stdbool.h"

/* The following functions shall be implemented by the user */

void i2c_master_clear_transaction_info (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_init (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_send_fail_response (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_send_success_response (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_start_rx (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_start_tx (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_stop (i2c_master_tst *self, const crf_event_tst *e_pst);

void i2c_master_store_transaction_info (i2c_master_tst *self, const crf_event_tst *e_pst);



typedef enum i2c_master_state_id_ten
{
    S_IDLE = 0,
    S_WRITE = 2,
    S_READ = 3,
    S_WR_WRITE = 5,
    S_WR_READ = 6,
} i2c_master_state_id_ten;

/*
Signals:
    SIG_I2C_R_TRANSACTION 
    SIG_I2C_READ_FAIL 
    SIG_I2C_READ_SUCCESS 
    SIG_I2C_W_TRANSACTION 
    SIG_I2C_WR_TRANSACTION 
    SIG_I2C_WRITE_FAIL 
    SIG_I2C_WRITE_SUCCESS 

The following functions shall be declared and implemented by the user:


The following guards shall be declared and implemented by the user:

*/

#endif