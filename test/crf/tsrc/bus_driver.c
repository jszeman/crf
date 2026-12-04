/*Generated with CHSM v0.0.0 at 2022.11.08 20.45.19*/
#include "crf.h"
#include "bus_driver.h"
#include "bus_driver_functions.h"


static crf_hsm_result_ten waiting(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten idle(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_SEND_DATA:
            send_data(self, e_pst);
            break;

        case TEST_SIG_TICK_1MS:
            emit_event(self, e_pst);
            break;

        case TEST_SIG_START_WAIT:
            return crf_hsm_transition(self, waiting);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten waiting(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_STOP_WAIT:
            return crf_hsm_transition(self, idle);
    }

    return crf_hsm_ignored(self);
}

crf_hsm_result_ten bus_driver_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            return crf_hsm_transition(self, idle);
    }

    return crf_hsm_ignored(self);
}
