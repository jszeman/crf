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

void s_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s2_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig1_handler(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig2_handler(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_sig3_handler(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void d_func(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_func(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s11_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s1_func(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s211_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s211_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load_param(self, param);

    (void)e_pst;
}

void s211_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_exit(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s21_init(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}


void s11_id(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s211_id(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}


void s4_id(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s11_g1(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

void s11_g2(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param;
}

bool cond(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->cond;

    (void)e_pst;
}

bool k_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->k_guard;

    (void)e_pst;
    (void)param;
}

bool j_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->j_guard;

    (void)e_pst;
}

bool s11_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s11_guard;

    (void)e_pst;
    (void)param;
}

bool s1_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s1_guard;

    (void)e_pst;
}

bool s211_i_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s211_i_guard;

    (void)e_pst;
}

bool s21_entry_guard(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s21_entry_guard;

    (void)e_pst;
}

bool s11_g_guard1(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s11_g_guard1;

    (void)e_pst;
    (void)param;
}

bool s11_g_guard2(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s11_g_guard2;

    (void)e_pst;
    (void)param;
}

void s3_k_func(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s3_l_func(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_c_cfunc2(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_c_func1(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_entry1(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_entry2(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_g1_f1(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_g1_f2(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_k_func2(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_l_func(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s5_k_func1(crf_hsm_tst *_self, const crf_event_tst *e_pst, uint16_t param1, uint16_t param2)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
    (void)param1;
    (void)param2;
}


bool s5_g1(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s5_g1;

    (void)e_pst;
}

bool s6_guard (crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");
    return self->s6_g;

    (void)e_pst;
}

void s6_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s7_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s8_entry(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    
    load(self, __func__);
    load(self, " ");

    (void)e_pst;
}

void s_save_history(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    self->history_pft = crf_hsm_get_state(&self->super);

    (void)e_pst;
}

crf_hsm_state_tpft s_history(crf_hsm_tst *_self, const crf_event_tst *e_pst)
{
    test_hsm_tst *self = (test_hsm_tst *)_self;
    (void)e_pst;

    return self->history_pft;
}

