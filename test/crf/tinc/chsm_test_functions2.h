#ifndef CHSM_TEST_FUNCTIONS2_H
#define CHSM_TEST_FUNCTIONS2_H

#include "crf.h"
#include "chsm_test_machine.h"
#include "stdbool.h"

/* The following functions shall be implemented by the user */

void d_func (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
S11 entry function comment
*/
void s11_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s11_exit (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s11_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
S1 entry function comment.
*/
void s1_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s1_exit (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s1_func (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s1_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s211_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s211_id (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s211_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s21_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s21_exit (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s21_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s2_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s2_exit (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s2_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s3_k_func (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s3_l_func (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s4_id (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_c_cfunc2 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_c_func1 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_entry1 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_entry2 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_g1_f1 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_g1_f2 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_k_func2 (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s5_l_func (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s6_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s_entry (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s_exit (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s_init (crf_hsm_tst *self, const crf_event_tst *e_pst);

void s_save_history (crf_hsm_tst *self, const crf_event_tst *e_pst);


bool cond (crf_hsm_tst *self, const crf_event_tst *e_pst);

bool j_guard (crf_hsm_tst *self, const crf_event_tst *e_pst);

bool s1_guard (crf_hsm_tst *self, const crf_event_tst *e_pst);

bool s5_g1 (crf_hsm_tst *self, const crf_event_tst *e_pst);

bool s6_guard (crf_hsm_tst *self, const crf_event_tst *e_pst);


typedef enum chsm_test_machine_state_id_ten
{
    S11 = 2,
    S211 = 5,
    S3 = 6,
    S4 = 7,
    S5 = 8,
    S6 = 10,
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