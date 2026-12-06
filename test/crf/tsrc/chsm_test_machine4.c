#include "crf.h"
#include "chsm_test_functions2.h"
#include "chsm_test_machine.h"

static void s11(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s211(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s3(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s4(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s5(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s6(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s71(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s72(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s11(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_A)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_B)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_C)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s2_entry((test_hsm_tst *)self, e_pst);
        s2_init((test_hsm_tst *)self, e_pst);
        s21_entry((test_hsm_tst *)self, e_pst);
        s21_init((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s211);
        return;
    }
    else if (e_pst->sig == TEST_SIG_D)
    {
        if (cond((test_hsm_tst *)self, e_pst))
        {
            d_func((test_hsm_tst *)self, e_pst);
            s11_exit((test_hsm_tst *)self, e_pst);
            s1_init((test_hsm_tst *)self, e_pst);
            s11_entry((test_hsm_tst *)self, e_pst);
            s11_init((test_hsm_tst *)self, e_pst);
        }
    }
    else if (e_pst->sig == TEST_SIG_E)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_F)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s2_entry((test_hsm_tst *)self, e_pst);
        s21_entry((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s211);
        return;
    }
    else if (e_pst->sig == TEST_SIG_G)
    {
        if (s11_g_guard1((test_hsm_tst *)self, e_pst, 1))
        {
            s11_g1((test_hsm_tst *)self, e_pst, 2);
        }
        if (s11_g_guard2((test_hsm_tst *)self, e_pst, 4))
        {
            s11_g2((test_hsm_tst *)self, e_pst, 3);
            s11_exit((test_hsm_tst *)self, e_pst);
            s1_exit((test_hsm_tst *)self, e_pst);
            s2_entry((test_hsm_tst *)self, e_pst);
            s21_entry((test_hsm_tst *)self, e_pst);
            s211_entry((test_hsm_tst *)self, e_pst);
            s211_init((test_hsm_tst *)self, e_pst);
            crf_hsm_transition(self, s211);
            return;
        }
    }
    else if (e_pst->sig == TEST_SIG_H)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s_init((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_ID)
    {
        s11_id((test_hsm_tst *)self, e_pst, 8);
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        CRF_HSM_RECALL((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s3);
        return;
    }
    else if (e_pst->sig == TEST_SIG_K)
    {
        CRF_HSM_DEFER((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_L)
    {
        CRF_HSM_DEFER((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }
    else if (e_pst->sig == TEST_SIG_N)
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s_exit((test_hsm_tst *)self, e_pst);
        s_save_history((test_hsm_tst *)self, e_pst);
        s6_entry((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s6);
        return;
    }

    if (s11_guard((test_hsm_tst *)self, e_pst, 6))
    {
        s11_func((test_hsm_tst *)self, e_pst, 7);
    }

    if (k_guard((test_hsm_tst *)self, e_pst, 5))
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s2_entry((test_hsm_tst *)self, e_pst);
        s2_init((test_hsm_tst *)self, e_pst);
        s21_entry((test_hsm_tst *)self, e_pst);
        s21_init((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s211);
        return;
    }

    if (s1_guard((test_hsm_tst *)self, e_pst))
    {
        s1_func((test_hsm_tst *)self, e_pst);
    }

    if (j_guard((test_hsm_tst *)self, e_pst))
    {
        s11_exit((test_hsm_tst *)self, e_pst);
        s1_exit((test_hsm_tst *)self, e_pst);
        s2_entry((test_hsm_tst *)self, e_pst);
        s2_init((test_hsm_tst *)self, e_pst);
        s21_entry((test_hsm_tst *)self, e_pst);
        s21_init((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s211);
        return;
    }
}

static void s211(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_A)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s21_entry((test_hsm_tst *)self, e_pst);
        s21_init((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_B)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_C)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_D)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_init((test_hsm_tst *)self, e_pst);
        s211_entry((test_hsm_tst *)self, e_pst);
        s211_init((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_E)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_F)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_G)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_H)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s_init((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_ID)
    {
        s211_id((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        CRF_HSM_RECALL((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s3);
        return;
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }
    else if (e_pst->sig == TEST_SIG_N)
    {
        s211_exit((test_hsm_tst *)self, e_pst, 6);
        s21_exit((test_hsm_tst *)self, e_pst);
        s2_exit((test_hsm_tst *)self, e_pst);
        s_exit((test_hsm_tst *)self, e_pst);
        s_save_history((test_hsm_tst *)self, e_pst);
        s6_entry((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s6);
        return;
    }
}

static void s3(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_E)
    {
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_G)
    {
        if (s11_g_guard2((test_hsm_tst *)self, e_pst, 4))
        {
            s11_g2((test_hsm_tst *)self, e_pst, 3);
            crf_hsm_transition(self, s4);
            return;
        }
        if (s11_g_guard1((test_hsm_tst *)self, e_pst, 1))
        {
            s11_g1((test_hsm_tst *)self, e_pst, 2);
            crf_hsm_transition(self, s4);
            return;
        }
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        s_init((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_K)
    {
        s3_k_func((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_L)
    {
        s3_l_func((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }
}

static void s4(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_E)
    {
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_ID)
    {
        s4_id((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        CRF_HSM_RECALL((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s3);
        return;
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }
}

static void s5(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_C)
    {
        s5_c_func1((test_hsm_tst *)self, e_pst);
        s5_c_cfunc2((test_hsm_tst *)self, e_pst);
        s_init((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_E)
    {
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_F)
    {
        crf_hsm_transition(self, s71);
        return;
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        CRF_HSM_RECALL((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s3);
        return;
    }
    else if (e_pst->sig == TEST_SIG_K)
    {
        s5_k_func1((test_hsm_tst *)self, e_pst, 1, 2);
        s5_k_func2((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_L)
    {
        s5_l_func((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
    }

    if (s5_g1((test_hsm_tst *)self, e_pst))
    {
        s5_g1_f1((test_hsm_tst *)self, e_pst);
        s5_g1_f2((test_hsm_tst *)self, e_pst);
    }
}

static void s6(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_A)
    {
        s_entry((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s_history((test_hsm_tst *)self, e_pst));
        return;
    }

    if (s6_guard((test_hsm_tst *)self, e_pst))
    {
        s_entry((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s_history((test_hsm_tst *)self, e_pst));
        return;
    }
}

static void s71(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_E)
    {
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        crf_hsm_transition(self, s72);
        return;
    }
    else if (e_pst->sig == TEST_SIG_K)
    {
        s71_k_func((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }
}

static void s72(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == TEST_SIG_E)
    {
        s1_entry((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
        return;
    }
    else if (e_pst->sig == TEST_SIG_J)
    {
        CRF_HSM_RECALL((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s3);
        return;
    }
    else if (e_pst->sig == TEST_SIG_K)
    {
        s7_k_func((test_hsm_tst *)self, e_pst);
        s72_k_func((test_hsm_tst *)self, e_pst);
    }
    else if (e_pst->sig == TEST_SIG_M)
    {
        s5_entry1((test_hsm_tst *)self, e_pst);
        s5_entry2((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s5);
        return;
    }

    if (!s72_guard((test_hsm_tst *)self, e_pst))
    {
        s72_guard_func((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s71);
        return;
    }
}


void __top__4(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        s_entry((test_hsm_tst *)self, e_pst);
        s_init((test_hsm_tst *)self, e_pst);
        s1_entry((test_hsm_tst *)self, e_pst);
        s1_init((test_hsm_tst *)self, e_pst);
        s11_entry((test_hsm_tst *)self, e_pst);
        s11_init((test_hsm_tst *)self, e_pst);
        crf_hsm_transition(self, s11);
    }
}