#ifndef LM73_H
#define LM73_H

#include "mod/crf_i2c_master.h"
#include "mod/crf_i2c_driver_if.h"
#include "crf.h"
#include "mod/crf_sys_if.h"

/*
LM73 driver
==========

This module implements a high level driver for the LM73 temperature sensor.

Requirements for the LM73 module:
    * Read out the ID register to test the communication
    * Retry the ID register reading after a timeout if the previous read failed
    * Send an online event, when the link is established
    * Send an offline event if the temperature read operation fails for a number of times
    * Send periodic temperature events
    * Allow triggered temperature reads
    * Add a user defined ID into the events (so the application can differentiate between
      the different LM73 events)
*/

/*
 * LM73 SIGNALS
 */

#define CRF_LM73_SIGNALS(X) \
    X(SIG_LM73_TEMP, lm73_temp_tst)      \
    X(SIG_LM73_ONLINE, lm73_status_tst)  \
    X(SIG_LM73_OFFLINE, lm73_status_tst) \
    X(SIG_LM73_READ, crf_event_tst)



/*
 * EVENT DEFINITIONS
 */

typedef struct lm73_temp_tst
{
    crf_event_tst          super;              // Signal and GC stuff
    int16_t             temp_C_i16;         // Temperature
    uint16_t            id_u16;             // Sensor ID
} lm73_temp_tst;

typedef struct lm73_status_tst
{
    crf_event_tst          super;              // Signal and GC stuff
    uint16_t            id_u16;             // Sensor ID
} lm73_status_tst;

/*
 * ACTIVE OBJECT
 */

typedef struct lm73_cfg_tst
{
    uint16_t            id_u16;             // This ID will be inserted into temperature events
    uint16_t            period_ms_u16;      // Temperature read period in ms
    uint16_t            max_error_cnt_u16;  // Number of times the module is allowed to fail a read operation before going offline
    uint8_t             address_u8;         // I2C slave address of the sensor
} lm73_cfg_tst;

typedef struct lm73_tst lm73_tst;

struct lm73_tst
{
    /* PUBLIC */
    crf_hsm_tst            super;
    lm73_cfg_tst        config_st;
    int16_t             temp_C_i16;
    bool                valid_b;

    /* PRIVATE */
    uint32_t            counter_u32;
    uint16_t            error_counter_u32;

    i2c_transaction_tst t_st;
    uint8_t             tx_buff_au8[4];
    uint8_t             rx_buff_au8[4];
};

void lm73_top(crf_hsm_tst *self, const crf_event_tst  *e_pst);

#ifdef CRF_SEND_EXAMPLES
/* Example send function, see the end of crf_lm73_functions.c. */
void lm73_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst);
#endif

bool lm73_timeout(lm73_tst *self, const crf_event_tst *e_pst, uint32_t timeout_u32);
bool lm73_error_count(lm73_tst *self, const crf_event_tst *e_pst, uint16_t error_cnt_threshold_u16);


#define LM73_READ_PERIOD_VALUE      100
#define LM73_MAX_ERROR_COUNT_VALUE  5

#define LM73_RETRY_TIMEOUT      500
#define LM73_READ_PERIOD        (((lm73_tst *)self)->config_st.period_ms_u16)
#define LM73_MAX_ERROR_COUNT    (((lm73_tst *)self)->config_st.max_error_cnt_u16)
#define LM73_ID_REG_VALUE       0x190

CRF_LM73_SIGNALS(CRF_SIGNAL_DECLARE)

#endif
