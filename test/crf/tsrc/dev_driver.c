/*Generated with CHSM v0.0.0 at 2022.11.08 20.45.11*/
#include "crf.h"
#include "dev_driver.h"
#include "dev_driver_functions.h"


static crf_hsm_result_ten wait_response(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten idle(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_READ:
            send_read_request(self, e_pst);
            start_timer(self, e_pst);
            return crf_hsm_transition(self, wait_response);

        case TEST_SIG_WRITE:
            send_write_request(self, e_pst);
            start_timer(self, e_pst);
            return crf_hsm_transition(self, wait_response);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten wait_response(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_RECEIVE:
            insert_data(self, e_pst);
            break;

        case TEST_SIG_TICK_1MS:
            inc_timer(self, e_pst);
            break;

        case TEST_SIG_CANCEL:
            cancel_request(self, e_pst);
            dev_drv_init(self, e_pst);
            return crf_hsm_transition(self, idle);
    }

    if(timeout(self, e_pst))
    {
        dev_drv_init(self, e_pst);
        return crf_hsm_transition(self, idle);
    }

    if(response_complete(self, e_pst))
    {
        dev_drv_init(self, e_pst);
        return crf_hsm_transition(self, idle);
    }

    return crf_hsm_ignored(self);
}

crf_hsm_result_ten dev_driver_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            dev_drv_init(self, e_pst);
            return crf_hsm_transition(self, idle);
    }

    return crf_hsm_ignored(self);
}
