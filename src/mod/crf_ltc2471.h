#ifndef LTC2471_H
#define LTC2471_H

#include "mod/crf_i2c_master.h"
#include "mod/crf_i2c_driver_if.h"
#include "crf.h"
#include "mod/crf_sys_if.h"

#define CRF_LTC2471_SIGNALS(X) \
    X(SIG_LTC2471_SAMPLE, ltc2471_sample_tst) \
    X(SIG_LTC2471_ERROR, crf_event_tst)


/*
 * EVENT DEFINITIONS
 */

typedef struct ltc2471_sample_tst
{
    crf_event_tst          super;              // Signal and GC stuff
    uint16_t            sample_u16;         // Sample
    uint16_t            id_u16;             // ADC ID
} ltc2471_sample_tst;

/*
 * ACTIVE OBJECT
 */

typedef struct ltc2471_cfg_tst
{
    uint8_t             address_u8;     // Device slave address.
    uint16_t            read_timeout_ms_u16;
} ltc2471_cfg_tst;

typedef struct ltc2471_tst
{
    /* PUBLIC */
    crf_hsm_tst            super;
    ltc2471_cfg_tst     config_st;

    /* PRIVATE */

    i2c_transaction_tst t_st;

    uint8_t             rx_buff_au8[4];

    uint16_t            last_sample_u16;
    bool                sample_valid_b;

    uint32_t            timer_cnt_u32;
} ltc2471_tst;

#define LTC2471_READ_TIMEOUT (((ltc2471_tst *)self)->config_st.read_timeout_ms_u16)

void ltc2471_top(crf_hsm_tst *self, const crf_event_tst  *e_pst);

#ifdef CRF_SEND_EXAMPLES
/* Example send function, see the end of crf_ltc2471_functions.c. */
void ltc2471_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst);
#endif

bool ltc2471_timeout(ltc2471_tst *self, const crf_event_tst *e_pst, uint32_t timeout_u32);

CRF_LTC2471_SIGNALS(CRF_SIGNAL_DECLARE)

#endif
