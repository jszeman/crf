#ifndef CHSM_TEST_MACHINE_H
#define CHSM_TEST_MACHINE_H

#include "crf.h"
#include <stdbool.h>

#define TEST_HSM_LOG_SIZE 1024

#define TEST_MACHINE_SIGNALS(X) \
    X(TEST_SIG1, crf_event_tst)   \
    X(TEST_SIG2, crf_event_tst)   \
    X(TEST_SIG3, crf_event_tst)   \
                                  \
    X(TEST_SIG_A, crf_event_tst)  \
    X(TEST_SIG_B, crf_event_tst)  \
    X(TEST_SIG_C, crf_event_tst)  \
    X(TEST_SIG_D, crf_event_tst)  \
    X(TEST_SIG_E, crf_event_tst)  \
    X(TEST_SIG_F, crf_event_tst)  \
    X(TEST_SIG_G, crf_event_tst)  \
    X(TEST_SIG_H, crf_event_tst)  \
    X(TEST_SIG_ID, crf_event_tst) \
    X(TEST_SIG_J, crf_event_tst)  \
    X(TEST_SIG_K, crf_event_tst)  \
    X(TEST_SIG_L, crf_event_tst)  \
    X(TEST_SIG_M, crf_event_tst)  \
    X(TEST_SIG_N, crf_event_tst)  \
    X(TEST_SIG_O, crf_event_tst)  \
    X(TEST_SIG_P, crf_event_tst)

TEST_MACHINE_SIGNALS(CRF_SIGNAL_DECLARE)

typedef struct test_hsm_tst test_hsm_tst;

struct test_hsm_tst
{
    crf_hsm_tst    super;

    char        log_buff[TEST_HSM_LOG_SIZE];
    char        *log;

    bool        cond;
    bool        k_guard;
    bool        j_guard;
    bool        s11_guard;
    bool        s1_guard;
    bool        s211_i_guard;
    bool        s21_entry_guard;
    bool        s11_g_guard1;
    bool        s11_g_guard2;
    bool        s5_g1;
    bool        s6_g;
    bool        s72_guard;

    crf_hsm_state_tpft history_pft;
};

void __top__1(crf_hsm_tst *self, const crf_event_tst  *e_pst);
void __top__4(crf_hsm_tst *self, const crf_event_tst  *e_pst);

void clear_log(test_hsm_tst  *self);


void s11_func(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
void s11_g1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
void s11_g2(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
bool k_guard(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
bool s11_guard(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
bool s11_g_guard1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
bool s11_g_guard2(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
void s11_id(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
void s211_exit(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param);
bool s5_g1(test_hsm_tst *self, const crf_event_tst *e_pst);
void s5_k_func1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param1, uint16_t param2);
crf_hsm_state_tpft s_history(test_hsm_tst *self, const crf_event_tst *e_pst);

#endif
