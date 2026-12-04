
#include "chsm_test_machine.h"
#include "crf.h"

#include "chsm_test_functions.h"

#include <stdio.h>

/*
 * State machine 1
 */

static crf_hsm_result_ten s(crf_hsm_tst *self, const crf_event_tst  *e_pst);

crf_hsm_result_ten __top__1(crf_hsm_tst *self, const crf_event_tst  *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            s_entry((test_hsm_tst *)self, e_pst);
            s_init((test_hsm_tst *)self, e_pst);
            return crf_hsm_transition(self, s);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s(crf_hsm_tst *self, const crf_event_tst  *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG1:
            s_sig1_handler((test_hsm_tst *)self, e_pst);
            return crf_hsm_handled(self);

        default:
            break;
    }

    return crf_hsm_ignored(self);
}
