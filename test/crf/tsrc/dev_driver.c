/*Generated with CHSM v0.0.0 at 2022.11.08 20.45.11*/
#include "crf.h"
#include "dev_driver.h"
#include "dev_driver_functions.h"


static void wait_response(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void idle(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void idle(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_READ)
    {
        send_read_request((dev_driver_tst *)self, e_pst);
        start_timer((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, wait_response);
        return;
    }
    else if (e_pst->sig == TEST_SIG_WRITE)
    {
        send_write_request((dev_driver_tst *)self, e_pst);
        start_timer((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, wait_response);
        return;
    }
}

static void wait_response(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_RECEIVE)
    {
        insert_data((dev_driver_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_TICK_1MS)
    {
        inc_timer((dev_driver_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_CANCEL)
    {
        cancel_request((dev_driver_tst *)self, e_pst);
        dev_drv_init((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, idle);
        return;
    }

    if(timeout((dev_driver_tst *)self, e_pst))
    {
        dev_drv_init((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, idle);
        return;
    }

    if(response_complete((dev_driver_tst *)self, e_pst))
    {
        dev_drv_init((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, idle);
        return;
    }
}

void dev_driver_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        dev_drv_init((dev_driver_tst *)self, e_pst);
        crf_hsm_transition(self, idle);
        return;
    }
}
