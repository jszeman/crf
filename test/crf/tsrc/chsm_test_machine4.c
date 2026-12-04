#include "crf.h"
#include "chsm_test_functions2.h"
#include "chsm_test_machine.h"

static crf_hsm_result_ten s11(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s211(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s3(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s4(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s5(crf_hsm_tst *self, const crf_event_tst *e_pst);
static crf_hsm_result_ten s6(crf_hsm_tst *self, const crf_event_tst *e_pst);

static crf_hsm_result_ten s11(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_A:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            break;

        case TEST_SIG_B:
            s11_exit(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            break;

        case TEST_SIG_C:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s2_entry(self, e_pst);
            s2_init(self, e_pst);
            s21_entry(self, e_pst);
            s21_init(self, e_pst);
            s211_entry(self, e_pst);
            s211_init(self, e_pst);
            return crf_hsm_transition(self, s211);

        case TEST_SIG_D:
            if (cond(self, e_pst))
            {
                d_func(self, e_pst);
                s11_exit(self, e_pst);
                s1_init(self, e_pst);
                s11_entry(self, e_pst);
                s11_init(self, e_pst);
            }
            break;

        case TEST_SIG_E:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            break;

        case TEST_SIG_F:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s2_entry(self, e_pst);
            s21_entry(self, e_pst);
            s211_entry(self, e_pst);
            s211_init(self, e_pst);
            return crf_hsm_transition(self, s211);

        case TEST_SIG_G:
            if (s11_g_guard1(self, e_pst, 1))
            {
                s11_g1(self, e_pst, 2);
            }
            if (s11_g_guard2(self, e_pst, 4))
            {
                s11_g2(self, e_pst, 3);
                s11_exit(self, e_pst);
                s1_exit(self, e_pst);
                s2_entry(self, e_pst);
                s21_entry(self, e_pst);
                s211_entry(self, e_pst);
                s211_init(self, e_pst);
                return crf_hsm_transition(self, s211);
            }
            break;

        case TEST_SIG_H:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s_init(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            break;

        case TEST_SIG_ID:
            s11_id(self, e_pst, 8);
            break;

        case TEST_SIG_J:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s3);

        case TEST_SIG_K:
            crf_hsm_defer(self, e_pst);
            break;

        case TEST_SIG_L:
            crf_hsm_defer(self, e_pst);
            break;

        case TEST_SIG_M:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s5_entry1(self, e_pst);
            s5_entry2(self, e_pst);
            return crf_hsm_transition(self, s5);

        case TEST_SIG_N:
            s11_exit(self, e_pst);
            s1_exit(self, e_pst);
            s_exit(self, e_pst);
            s_save_history(self, e_pst);
            s6_entry(self, e_pst);
            return crf_hsm_transition(self, s6);
    }

    if (s11_guard(self, e_pst, 6))
    {
        s11_func(self, e_pst, 7);
    }

    if (k_guard(self, e_pst, 5))
    {
        s11_exit(self, e_pst);
        s1_exit(self, e_pst);
        s2_entry(self, e_pst);
        s2_init(self, e_pst);
        s21_entry(self, e_pst);
        s21_init(self, e_pst);
        s211_entry(self, e_pst);
        s211_init(self, e_pst);
        return crf_hsm_transition(self, s211);
    }

    if (s1_guard(self, e_pst))
    {
        s1_func(self, e_pst);
    }

    if (j_guard(self, e_pst))
    {
        s11_exit(self, e_pst);
        s1_exit(self, e_pst);
        s2_entry(self, e_pst);
        s2_init(self, e_pst);
        s21_entry(self, e_pst);
        s21_init(self, e_pst);
        s211_entry(self, e_pst);
        s211_init(self, e_pst);
        return crf_hsm_transition(self, s211);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s211(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_A:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s21_entry(self, e_pst);
            s21_init(self, e_pst);
            s211_entry(self, e_pst);
            s211_init(self, e_pst);
            break;

        case TEST_SIG_B:
            s211_exit(self, e_pst, 6);
            s211_entry(self, e_pst);
            s211_init(self, e_pst);
            break;

        case TEST_SIG_C:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_D:
            s211_exit(self, e_pst, 6);
            s21_init(self, e_pst);
            s211_entry(self, e_pst);
            s211_init(self, e_pst);
            break;

        case TEST_SIG_E:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_F:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_G:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_H:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s_init(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_ID:
            s211_id(self, e_pst);
            break;

        case TEST_SIG_J:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s3);

        case TEST_SIG_M:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s5_entry1(self, e_pst);
            s5_entry2(self, e_pst);
            return crf_hsm_transition(self, s5);

        case TEST_SIG_N:
            s211_exit(self, e_pst, 6);
            s21_exit(self, e_pst);
            s2_exit(self, e_pst);
            s_exit(self, e_pst);
            s_save_history(self, e_pst);
            s6_entry(self, e_pst);
            return crf_hsm_transition(self, s6);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s3(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_E:
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_G:
            if (s11_g_guard2(self, e_pst, 4))
            {
                s11_g2(self, e_pst, 3);
                return crf_hsm_transition(self, s4);
            }
            if (s11_g_guard1(self, e_pst, 1))
            {
                s11_g1(self, e_pst, 2);
                return crf_hsm_transition(self, s4);
            }
            break;

        case TEST_SIG_J:
            s_init(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_K:
            s3_k_func(self, e_pst);
            break;

        case TEST_SIG_L:
            s3_l_func(self, e_pst);
            break;

        case TEST_SIG_M:
            s5_entry1(self, e_pst);
            s5_entry2(self, e_pst);
            return crf_hsm_transition(self, s5);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s4(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_E:
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_ID:
            s4_id(self, e_pst);
            break;

        case TEST_SIG_J:
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s3);

        case TEST_SIG_M:
            s5_entry1(self, e_pst);
            s5_entry2(self, e_pst);
            return crf_hsm_transition(self, s5);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s5(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_C:
            s5_c_func1(self, e_pst);
            s5_c_cfunc2(self, e_pst);
            s_init(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_E:
            s1_entry(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);

        case TEST_SIG_J:
            crf_hsm_recall(self, e_pst);
            return crf_hsm_transition(self, s3);

        case TEST_SIG_K:
            s5_k_func1(self, e_pst, 1, 2);
            s5_k_func2(self, e_pst);
            break;

        case TEST_SIG_L:
            s5_l_func(self, e_pst);
            break;

        case TEST_SIG_M:
            s5_entry1(self, e_pst);
            s5_entry2(self, e_pst);
            break;
    }

    if (s5_g1(self, e_pst))
    {
        s5_g1_f1(self, e_pst);
        s5_g1_f2(self, e_pst);
    }

    return crf_hsm_ignored(self);
}

static crf_hsm_result_ten s6(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case TEST_SIG_A:
            s_entry(self, e_pst);
            return crf_hsm_transition(self, s_history(self, e_pst));
    }

    if (s6_guard(self, e_pst))
    {
        s_entry(self, e_pst);
        return crf_hsm_transition(self, s_history(self, e_pst));
    }

    return crf_hsm_ignored(self);
}


crf_hsm_result_ten __top__4(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    switch(e_pst->sig)
    {
        case C_SIG_INIT:
            s_entry(self, e_pst);
            s_init(self, e_pst);
            s1_entry(self, e_pst);
            s1_init(self, e_pst);
            s11_entry(self, e_pst);
            s11_init(self, e_pst);
            return crf_hsm_transition(self, s11);
    }

    return crf_hsm_ignored(self);
}