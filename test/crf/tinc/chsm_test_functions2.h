#ifndef CHSM_TEST_FUNCTIONS2_H
#define CHSM_TEST_FUNCTIONS2_H

#include "crf.h"
#include "chsm_test_machine.h"
#include "stdbool.h"

/* The following functions shall be implemented by the user */

void d_func (test_hsm_tst *self, const crf_event_tst *e_pst);

/*
S11 entry function comment
*/
void s11_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s11_exit (test_hsm_tst *self, const crf_event_tst *e_pst);

void s11_init (test_hsm_tst *self, const crf_event_tst *e_pst);

/*
S1 entry function comment.
*/
void s1_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s1_exit (test_hsm_tst *self, const crf_event_tst *e_pst);

void s1_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s1_init (test_hsm_tst *self, const crf_event_tst *e_pst);

void s211_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s211_id (test_hsm_tst *self, const crf_event_tst *e_pst);

void s211_init (test_hsm_tst *self, const crf_event_tst *e_pst);

void s21_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s21_exit (test_hsm_tst *self, const crf_event_tst *e_pst);

void s21_init (test_hsm_tst *self, const crf_event_tst *e_pst);

void s2_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s2_exit (test_hsm_tst *self, const crf_event_tst *e_pst);

void s2_init (test_hsm_tst *self, const crf_event_tst *e_pst);

void s3_k_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s3_l_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s4_id (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_c_cfunc2 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_c_func1 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_entry1 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_entry2 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_g1_f1 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_g1_f2 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_k_func2 (test_hsm_tst *self, const crf_event_tst *e_pst);

void s5_l_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s6_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s71_k_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s72_guard_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s72_k_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s7_k_func (test_hsm_tst *self, const crf_event_tst *e_pst);

void s_entry (test_hsm_tst *self, const crf_event_tst *e_pst);

void s_exit (test_hsm_tst *self, const crf_event_tst *e_pst);

void s_init (test_hsm_tst *self, const crf_event_tst *e_pst);

void s_save_history (test_hsm_tst *self, const crf_event_tst *e_pst);


bool cond (test_hsm_tst *self, const crf_event_tst *e_pst);

bool j_guard (test_hsm_tst *self, const crf_event_tst *e_pst);

bool s1_guard (test_hsm_tst *self, const crf_event_tst *e_pst);

bool s5_g1 (test_hsm_tst *self, const crf_event_tst *e_pst);

bool s6_guard (test_hsm_tst *self, const crf_event_tst *e_pst);

bool s72_guard (test_hsm_tst *self, const crf_event_tst *e_pst);


typedef enum chsm_test_machine_state_id_ten
{
    S11 = 2,
    S211 = 5,
    S3 = 6,
    S4 = 7,
    S5 = 8,
    S6 = 10,
    S71 = 12,
    S72 = 13,
} chsm_test_machine_state_id_ten;

/*
Signals:
    A 
    B 
    C 
    D 
    E 
    F     Comment for F
    G     Comment for G
    H 
    ID 
    J 
    K 
    L 
    M 
    N 

The following functions shall be declared and implemented by the user:

    s11_func

    s11_g1

    s11_g2

    s11_id

    s211_exit

    s5_k_func1


The following guards shall be declared and implemented by the user:

    k_guard
        Parametric guard comment.

    s11_g_guard1
        Comment for the s11_g_guard1 func.

        Multiple lines.

    s11_g_guard2

    s11_guard

*/

#endif