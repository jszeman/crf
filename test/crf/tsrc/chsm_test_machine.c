
#include "chsm_test_machine.h"
#include "crf.h"

#include "chsm_test_functions.h"

#include <stdio.h>

/*
 * State machine 1
 */

static void s(crf_hsm_tst *self, const crf_event_tst  *e_pst);

void __top__1(crf_hsm_tst *self, const crf_event_tst  *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        s_entry((test_hsm_tst *)self, e_pst);
        s_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s);
        return;
    }
}

static void s(crf_hsm_tst *self, const crf_event_tst  *e_pst)
{
    if (e_pst->sig == TEST_SIG1)
    {
        s_sig1_handler((test_hsm_tst *)self, e_pst);
        return;
    }
    else
    {
    }
}
