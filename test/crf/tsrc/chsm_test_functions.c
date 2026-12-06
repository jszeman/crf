/*
 * chsm_test_functions.c
 *
 *  Created on: 2019. febr. 4.
 *      Author: jszeman
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "crf.h"
#include "chsm_test_machine.h"
#include "chsm_test_functions.h"
#include "chsm_test_functions2.h"

static void load(test_hsm_tst *self, const char *str)
{
    while (*str)
    {
        *self->log = *str;
        self->log++;
        str++;
    }
}

static void load_param(test_hsm_tst *self, const uint16_t i)
{
    char buff[6];

    *self->log++ = '(';

    sprintf(buff, "%d", i);

    load(self, buff);

    *self->log++ = ')';
    *self->log++ = ' ';
}


void clear_log(test_hsm_tst *self)
{
    memset(&self->log_buff, 0, sizeof(self->log_buff));
    self->log = self->log_buff;
}

void s_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_exit(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_exit(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_exit(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig1_handler(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig2_handler(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig3_handler(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void d_func(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_exit(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_func(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s11_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_func(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s211_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s211_exit(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load_param(self, param);

    (void)e_pst;
}

void s211_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_exit(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_init(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}


void s11_id(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s211_id(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}


void s4_id(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_g1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s11_g2(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

bool cond(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->cond;

    (void)e_pst;
}

bool k_guard(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");
    return self->k_guard;

    (void)e_pst;
    (void)param;
}

bool j_guard(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->j_guard;

    (void)e_pst;
}

bool s11_guard(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");
    return self->s11_guard;

    (void)e_pst;
    (void)param;
}

bool s1_guard(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->s1_guard;

    (void)e_pst;
}

bool s211_i_guard(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->s211_i_guard;

    (void)e_pst;
}

bool s21_entry_guard(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->s21_entry_guard;

    (void)e_pst;
}

bool s11_g_guard1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");
    return self->s11_g_guard1;

    (void)e_pst;
    (void)param;
}

bool s11_g_guard2(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param)
{
    load(self, __func__);
    load(self, " ");
    return self->s11_g_guard2;

    (void)e_pst;
    (void)param;
}

void s3_k_func(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s3_l_func(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_c_cfunc2(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_c_func1(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_entry1(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_entry2(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_g1_f1(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_g1_f2(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_k_func2(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_l_func(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_k_func1(test_hsm_tst *self, const crf_event_tst *e_pst, uint16_t param1, uint16_t param2)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param1;
    (void)param2;
}


bool s5_g1(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->s5_g1;

    (void)e_pst;
}

bool s6_guard (test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    return self->s6_g;

    (void)e_pst;
}

void s6_entry(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}


void s71_k_func (test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s72_k_func (test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s7_k_func (test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

bool s72_guard(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");
    (void)e_pst;
    return self->s72_guard;
}

void s72_guard_func (test_hsm_tst *self, const crf_event_tst *e_pst)
{
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_save_history(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    self->history_pft = crf_hsm_get_state(&self->super);

    (void)e_pst;
}

crf_hsm_state_tpft s_history(test_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)e_pst;

    return self->history_pft;
}

