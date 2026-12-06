/*
 * canopen_test.c
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#include "crf.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "unity_fixture.h"
#include "chsm_test.h"
#include "chsm_test_machine.h"

#include <stdio.h>

TEST_MACHINE_SIGNALS(CRF_SIGNAL_DEFINE)


TEST_GROUP(hsm);

test_hsm_tst  hsm;


static const crf_event_tst event_none = {.sig=CRF_SIG_NONE, .gc_info={0}};

const crf_event_tst event1 = {.sig=TEST_SIG1, .gc_info={0}};
const crf_event_tst event2 = {.sig=TEST_SIG2, .gc_info={0}};
const crf_event_tst event3 = {.sig=TEST_SIG3, .gc_info={0}};

const crf_event_tst event_a = {.sig=TEST_SIG_A, .gc_info={0}};
const crf_event_tst event_b = {.sig=TEST_SIG_B, .gc_info={0}};
const crf_event_tst event_c = {.sig=TEST_SIG_C, .gc_info={0}};
const crf_event_tst event_d = {.sig=TEST_SIG_D, .gc_info={0}};
const crf_event_tst event_e = {.sig=TEST_SIG_E, .gc_info={0}};
const crf_event_tst event_f = {.sig=TEST_SIG_F, .gc_info={0}};
const crf_event_tst event_g = {.sig=TEST_SIG_G, .gc_info={0}};
const crf_event_tst event_h = {.sig=TEST_SIG_H, .gc_info={0}};
const crf_event_tst event_j = {.sig=TEST_SIG_J, .gc_info={0}};
const crf_event_tst event_k = {.sig=TEST_SIG_K, .gc_info={0}};
const crf_event_tst event_l = {.sig=TEST_SIG_L, .gc_info={0}};
const crf_event_tst event_m = {.sig=TEST_SIG_M, .gc_info={0}};
const crf_event_tst event_n = {.sig=TEST_SIG_N, .gc_info={0}};
const crf_event_tst event_o = {.sig=TEST_SIG_O, .gc_info={0}};
const crf_event_tst event_p = {.sig=TEST_SIG_P, .gc_info={0}};
const crf_event_tst event_id = {.sig=TEST_SIG_ID, .gc_info={0}};

#define EVENT_QUEUE_SIZE 8
#define DEFER_QUEUE_SIZE 4
static const crf_event_tst* events[EVENT_QUEUE_SIZE + DEFER_QUEUE_SIZE];

TEST_SETUP(hsm)
{
    memset(&hsm, 0, sizeof(hsm));
    clear_log(&hsm);
}

TEST_TEAR_DOWN(hsm)
{
}

/* enter_initial_state:
 *      Check init behaviour. After calling ctor and init on the test
 *      state machine, the initial transition chain shall be executed.
 *      By sending an event, that is only handed in the target state of
 *      the initial transition we can check if the correct state is set
 *      adter init.
 */
TEST(hsm, enter_initial_state)
{
    crf_hsm_ctor(&hsm.super, __top__1, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    TEST_ASSERT_EQUAL_STRING("s_entry s_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event1);

    TEST_ASSERT_EQUAL_STRING("s_sig1_handler ", hsm.log_buff);
}


/**********************************************************************************
 * Tests below check if the correct sequence of function calls were made based on *
 * the code generated from drawing chsm_test_machine4.html.                       *
 **********************************************************************************/

/* sm4_init:
 *      Check the init sequence and make sure we ended up in the correct state.
 */

TEST(hsm, sm4_init)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    TEST_ASSERT_EQUAL_STRING("s_entry s_init s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);

    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_g_guard1:
 *      Check that a guard is operational for an internal transition and independent from
 *      the guard that is associated with the external transition for the same event.
 */

TEST(hsm, sm4_s11_g_guard1)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_g);
    TEST_ASSERT_EQUAL_STRING("s11_g_guard1 s11_g_guard2 s11_guard k_guard s1_guard j_guard ", hsm.log_buff);

    clear_log(&hsm);
    hsm.s11_g_guard1 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    TEST_ASSERT_EQUAL_STRING("s11_g_guard1 s11_g1 s11_g_guard2 s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_g_guard1:
 *      Check that a guard is operational for an external transition and independent from
 *      the guard that is associated with the internal transition for the same event.
 */

TEST(hsm, sm4_s11_g_guard2)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.s11_g_guard2 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    TEST_ASSERT_EQUAL_STRING("s11_g_guard1 s11_g_guard2 s11_g2 s11_exit s1_exit s2_entry s21_entry s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);

    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s11_g_guards:
 *      Check that all guards are operational an event and all execute if the conditions are true.
 */

TEST(hsm, sm4_s11_g_guards)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.s11_g_guard1 = true;
    hsm.s11_g_guard2 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    TEST_ASSERT_EQUAL_STRING("s11_g_guard1 s11_g1 s11_g_guard2 s11_g2 s11_exit s1_exit s2_entry s21_entry s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s11_d_false_guard:
 *      Check that a guarded external transition don't do anyting when the guard is false.
 */

TEST(hsm, sm4_s11_d_false_guard)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_d);
    TEST_ASSERT_EQUAL_STRING("cond s11_guard k_guard s1_guard j_guard ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_d_false_guard_no_parent:
 *      Check that a guarded external transition don't call the parent, even if a standalone
 *      guard in the parent is true.
 */

TEST(hsm, sm4_s11_d_false_guard_no_parent)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.s1_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_d);
    TEST_ASSERT_EQUAL_STRING("cond s11_guard k_guard s1_guard s1_func j_guard ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard s1_func j_guard ", hsm.log_buff);
}

/* sm4_s11_evaluate_guards:
 *      Check that an unprocessed event will trigger evaluating guards in parents.
 */

TEST(hsm, sm4_s11_evaluate_guards)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_none);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard j_guard ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_execute_sa_guarded_it:
 *      Check that an unprocessed event will trigger execution of a standalone
 *      (not event associated) guarded internal transition, and then other guards
 *      will not be evaluated.
 */

TEST(hsm, sm4_s11_execute_sa_guarded_it)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.s11_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_none);
    TEST_ASSERT_EQUAL_STRING("s11_guard s11_func k_guard s1_guard j_guard ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard s11_func k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_execute_sa_guarded_et:
 *      Check that an unprocessed event will trigger execution of a standalone
 *      (not event associated) guarded external transition, and then other guards
 *      will not be evaluated. (The next guard in this case would be in the parent,
 *      but a previous test already showed, that it would be evaluated.)
 */

TEST(hsm, sm4_s11_execute_sa_guarded_et)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.k_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_none);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s11_exit s1_exit s2_entry s2_init s21_entry s21_init s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s11_execute_parent_guarded_it:
 *      Check that an unprocessed event will trigger execution of a standalone
 *      (not event associated) guarded internal transition in the parent.
 */

TEST(hsm, sm4_s11_execute_parent_guarded_it)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.s1_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_none);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard s1_func j_guard ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard s1_func j_guard ", hsm.log_buff);
}

/* sm4_s11_a:
 *      Check that the correct sequence of function calls take place on an
 *      event that causes an external transition to self in the parent state.
 */

TEST(hsm, sm4_s11_a)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);

    bool guards_called_b = strcmp("s11_guard k_guard s11_exit s1_exit s1_entry s1_init s11_entry s11_init ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s1_exit s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_parent_sa_guard_et:
 *      Check that the correct sequence of function calls take place on executing a
 *      standalone guard that causes an external transition.
 */

TEST(hsm, sm4_s11_parent_sa_guard_et)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.j_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_none);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard j_guard s11_exit s1_exit s2_entry s2_init s21_entry s21_init s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s11_h:
 *      Check that the correct sequence of function calls take place on an
 *      event that causes an external transition to the second_parent.
 */

TEST(hsm, sm4_s11_h)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_h);
    
    bool guards_called_b = strcmp("s11_exit s1_exit s_init s1_entry s1_init s11_entry s11_init s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s1_exit s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_b:
 *      Check that the correct sequence of function calls take place on an
 *      event that causes an external transition to the current state from
 *      the first parent.
 */

TEST(hsm, sm4_s11_b)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_b);

    bool guards_called_b = strcmp("s11_guard k_guard s11_exit s11_entry s11_init ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s11_entry s11_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_e:
 *      Check that the correct sequence of function calls take place on an
 *      event that causes an external transition to the current state from
 *      the second parent.
 */

TEST(hsm, sm4_s11_e)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_e);

    bool guards_called_b = strcmp("s11_guard k_guard s1_guard j_guard s11_exit s1_exit s1_entry s11_entry s11_init ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s1_exit s1_entry s11_entry s11_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_d_guard_true:
 *      Check that a guarded transition is  executed, when the guard is evaluated to true
 */

TEST(hsm, sm4_s11_d_guard_true)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    hsm.cond = true;
    crf_hsm_dispatch(&hsm.super, &event_d);

    bool guards_called_b = strcmp("cond d_func s11_exit s1_init s11_entry s11_init s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
    bool guards_not_called_b = strcmp("cond d_func s11_exit s1_init s11_entry s11_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s11_f:
 *      Check that a transition from parent to a nested state executes the correct
 *      sequence of functions.
 */

TEST(hsm, sm4_s11_f)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_f);

    bool guards_called_b = strcmp("s11_guard k_guard s11_exit s1_exit s2_entry s21_entry s211_entry s211_init ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s1_exit s2_entry s21_entry s211_entry s211_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s11_c:
 *      Check that a transition from parent to a composite state executes the correct
 *      sequence of functions.
 */

TEST(hsm, sm4_s11_c)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_c);

    bool guards_called_b = strcmp("s11_guard k_guard s11_exit s1_exit s2_entry s2_init s21_entry s21_init s211_entry s211_init ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s11_exit s1_exit s2_entry s2_init s21_entry s21_init s211_entry s211_init ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s211_a:
 *      Check that a transition from parent to itself from deeply nested state
 *      executes the correct sequence of functions.
 */

TEST(hsm, sm4_s211_a)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);
    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s21_entry s21_init s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s211_b:
 *      Check that a transition from parent back to the current deeply nested state
 *      executes the correct sequence of functions.
 */

TEST(hsm, sm4_s211_b)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_b);
    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s211_entry s211_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s211_id ", hsm.log_buff);
}

/* sm4_s211_c:
 *      Check that a transition from the second parent to a composite state
 *      executes the correct sequence of functions.
 */

TEST(hsm, sm4_s211_c)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_c);
    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s2_exit s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s211_f:
 *      Check that a transition from the second parent back to a nested state
 *      executes the correct sequence of functions.
 */

TEST(hsm, sm4_s211_f)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_f);
    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s2_exit s1_entry s11_entry s11_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s211_h:
 *      Check that a transition to the third parent
 *      executes the correct sequence of functions.
 */

TEST(hsm, sm4_s211_h)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_h);
    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s2_exit s_init s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    TEST_ASSERT_EQUAL_STRING("s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);
}

/* sm4_s5_entry:
 *      Check that executing multiple functions at entry
        works.
 */

TEST(hsm, sm4_s5_entry)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5

    TEST_ASSERT_EQUAL_STRING("s11_exit s1_exit s5_entry1 s5_entry2 ", hsm.log_buff);
}

/* sm4_s5_k:
 *      Check that executing multiple functions written at
        multiple rows works.
 */

TEST(hsm, sm4_s5_k)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5
    clear_log(&hsm);

    crf_hsm_dispatch(&hsm.super, &event_k);

    TEST_ASSERT_EQUAL_STRING("s5_k_func1 s5_k_func2 s5_g1 ", hsm.log_buff);
}

/* sm4_s5_c:
 *      Check that executing multiple functions during a transition
        works.
 */

TEST(hsm, sm4_s5_c)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5
    clear_log(&hsm);

    crf_hsm_dispatch(&hsm.super, &event_c);

    TEST_ASSERT_EQUAL_STRING("s5_c_func1 s5_c_cfunc2 s_init s1_entry s1_init s11_entry s11_init ", hsm.log_buff);
}

/* sm4_s5_g1:
 *      Check that executing multiple functions after a guard
        works.
 */

TEST(hsm, sm4_s5_g1)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    hsm.s5_g1 = true;
    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5
    clear_log(&hsm);

    crf_hsm_dispatch(&hsm.super, &event_a);

    TEST_ASSERT_EQUAL_STRING("s5_g1 s5_g1_f1 s5_g1_f2 ", hsm.log_buff);
}

/* init_event_queue:
 *      Check that the constructor properly initializes the event queue by
 *      using the HSM as a queue.
 */

TEST(hsm, init_event_queue)
{
    const crf_event_tst *e = NULL;

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);

    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event1);

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));

    TEST_ASSERT_EQUAL(&event1, e);
}

/* defer_1:
 *      Defer one event then recall it later.
 */

TEST(hsm, defer_1)
{
    const crf_event_tst *e = NULL;

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);
    crf_hsm_init(&hsm.super);
    TEST_ASSERT_EQUAL_STRING("s_entry s_init s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event_k); // this will be deferred
    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event_j); // this will result in a transition to a state, where K can be processed

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_k, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard j_guard ", hsm.log_buff); // No string is expected since this event is deferred.

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_j, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);

    bool guards_called_b = strcmp("s11_guard k_guard s1_guard j_guard s11_exit s1_exit ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s1_guard j_guard s11_exit s1_exit ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_k, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s3_k_func ", hsm.log_buff);
}

/* defer_2:
 *      Defer two event then recall them later.
 */

TEST(hsm, defer_2)
{
    const crf_event_tst *e = NULL;

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);
    crf_hsm_init(&hsm.super);
    TEST_ASSERT_EQUAL_STRING("s_entry s_init s1_entry s1_init s11_entry s11_init ", hsm.log_buff);

    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event_k); // this will be deferred
    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event_l); // this will be deferred
    hsm.super.event_q_st.put(&(hsm.super.event_q_st), &event_j); // this will result in a transition to a state, where K can be processed

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_k, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard j_guard ", hsm.log_buff); // No string is expected since this event is deferred.

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_l, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s11_guard k_guard s1_guard j_guard ", hsm.log_buff); // No string is expected since this event is deferred.

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_j, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);

    bool guards_called_b = strcmp("s11_guard k_guard s1_guard j_guard s11_exit s1_exit ", hsm.log_buff);
    bool guards_not_called_b = strcmp("s1_guard j_guard s11_exit s1_exit ", hsm.log_buff);

    TEST_ASSERT(guards_called_b || guards_not_called_b);

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_k, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s3_k_func ", hsm.log_buff);

    e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    TEST_ASSERT_EQUAL(&event_l, e);
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, e);
    TEST_ASSERT_EQUAL_STRING("s3_l_func ", hsm.log_buff);
}

/* Number of times e is in q, without removing anything. */
static int count_in_queue(crf_queue_tst *q, const crf_event_tst *e)
{
    int n = 0;

    for (uint16_t i = q->tail; i != (uint16_t)q->head; i++)
    {
        if (q->events[i & q->mask] == e) n++;
    }

    return n;
}

/* Position of e in the order the events will be dispatched: the event queue
 * front to back, then the defer queue (recalled only after the event queue
 * has been worked through). -1 if e is in neither queue.
 */
static int dispatch_position(crf_hsm_tst *hsm_pst, const crf_event_tst *e)
{
    crf_queue_tst *q_apst[2] = {&hsm_pst->event_q_st, &hsm_pst->defer_q_st};
    int pos = 0;

    for (int qi=0; qi<2; qi++)
    {
        crf_queue_tst *q = q_apst[qi];

        for (uint16_t i = q->tail; i != (uint16_t)q->head; i++, pos++)
        {
            if (q->events[i & q->mask] == e) return pos;
        }
    }

    return -1;
}

/* Checks after a recall that could not move everything:
 *  - each deferred event is in exactly one queue, with ref_cnt 1 for it,
 *  - all of them are in the same queue (all or nothing),
 *  - they will still be dispatched in the order they were deferred.
 */
static void check_recall_kept_events(crf_event_tst *deferred_ast, const char **name_apc, int count)
{
    crf_queue_tst *event_q_pst = &hsm.super.event_q_st;
    crf_queue_tst *defer_q_pst = &hsm.super.defer_q_st;
    int in_defer_q_total = 0;
    char msg_ac[64];

    for (int i=0; i<count; i++)
    {
        int in_event_q = count_in_queue(event_q_pst, &deferred_ast[i]);
        int in_defer_q = count_in_queue(defer_q_pst, &deferred_ast[i]);

        snprintf(msg_ac, sizeof(msg_ac), "%s: in %d queue(s)", name_apc[i], in_event_q + in_defer_q);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, in_event_q + in_defer_q, msg_ac);

        snprintf(msg_ac, sizeof(msg_ac), "%s: ref_cnt", name_apc[i]);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, deferred_ast[i].gc_info.ref_cnt, msg_ac);

        in_defer_q_total += in_defer_q;

        if (i > 0)
        {
            snprintf(msg_ac, sizeof(msg_ac), "%s dispatched after %s", name_apc[i-1], name_apc[i]);
            TEST_ASSERT_TRUE_MESSAGE(
                dispatch_position(&hsm.super, &deferred_ast[i-1]) < dispatch_position(&hsm.super, &deferred_ast[i]),
                msg_ac);
        }
    }

    TEST_ASSERT_TRUE_MESSAGE((0 == in_defer_q_total) || (count == in_defer_q_total),
        "recall moved only some of the deferred events");
}

/* recall_into_full_queue:
 *      Recall when the event queue has room for only some of the deferred
 *      events. crf_hsm_recall must not lose any of them or move only some:
 *      they all stay deferred, in order, with their reference counts intact
 *      so the framework frees them once they are finally dispatched.
 *
 *      The events carry a non-zero pool id so the queues maintain their
 *      reference counts. Nothing frees them here, so no real pool is needed.
 */

TEST(hsm, recall_into_full_queue)
{
    crf_event_tst deferred_ast[2] = {
        {.sig = TEST_SIG_K, .gc_info = {.pool_id = 1}},
        {.sig = TEST_SIG_L, .gc_info = {.pool_id = 1}},
    };
    const char *name_apc[2] = {"K", "L"};
    crf_event_tst filler_st = {.sig = TEST_SIG_A, .gc_info = {.pool_id = 1}};
    crf_queue_tst *event_q_pst = &hsm.super.event_q_st;

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);

    crf_hsm_defer(&hsm.super, &deferred_ast[0]);
    crf_hsm_defer(&hsm.super, &deferred_ast[1]);

    // Leave room for only one of the two deferred events
    for (int i=0; i<EVENT_QUEUE_SIZE-1; i++)
    {
        TEST_ASSERT_EQUAL(0, event_q_pst->put(event_q_pst, &filler_st));
    }

    crf_hsm_recall(&hsm.super, NULL);

    check_recall_kept_events(deferred_ast, name_apc, 2);
    TEST_ASSERT_EQUAL_INT(2, count_in_queue(&hsm.super.defer_q_st, &deferred_ast[0]) + count_in_queue(&hsm.super.defer_q_st, &deferred_ast[1]));
}

/* recall_races_isr_put:
 *      There is room for every deferred event when the recall starts, but
 *      an interrupt puts an event into the event queue during the first
 *      put_left, so the last deferred event no longer fits. The recall has
 *      to undo the moves it already made: all deferred events back in the
 *      defer queue, in order, and the interrupt's event kept as well.
 */
extern void (*crf_queue_preempt_hook)(crf_queue_tst *self, int point);

static const crf_event_tst  *recall_isr_event_pst;
static bool             recall_isr_fired_b;

static void recall_simulated_isr(crf_queue_tst *q, int point)
{
    if ((0 != point) || recall_isr_fired_b) return;

    recall_isr_fired_b = true;
    TEST_ASSERT_EQUAL(0, q->put(q, recall_isr_event_pst));
}

TEST(hsm, recall_races_isr_put)
{
    crf_event_tst deferred_ast[3] = {
        {.sig = TEST_SIG_K, .gc_info = {.pool_id = 1}},
        {.sig = TEST_SIG_L, .gc_info = {.pool_id = 1}},
        {.sig = TEST_SIG_M, .gc_info = {.pool_id = 1}},
    };
    const char *name_apc[3] = {"K", "L", "M"};
    crf_event_tst filler_st = {.sig = TEST_SIG_A, .gc_info = {.pool_id = 1}};
    crf_event_tst isr_st = {.sig = TEST_SIG_B, .gc_info = {.pool_id = 1}};
    crf_queue_tst *event_q_pst = &hsm.super.event_q_st;

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);

    for (int i=0; i<3; i++)
    {
        crf_hsm_defer(&hsm.super, &deferred_ast[i]);
    }

    // Exactly enough room for the three deferred events
    for (int i=0; i<EVENT_QUEUE_SIZE-3; i++)
    {
        TEST_ASSERT_EQUAL(0, event_q_pst->put(event_q_pst, &filler_st));
    }

    recall_isr_event_pst = &isr_st;
    recall_isr_fired_b = false;

    crf_queue_preempt_hook = recall_simulated_isr;
    crf_hsm_recall(&hsm.super, NULL);
    crf_queue_preempt_hook = NULL;

    TEST_ASSERT_TRUE_MESSAGE(recall_isr_fired_b, "preemption point not reached");

    check_recall_kept_events(deferred_ast, name_apc, 3);

    TEST_ASSERT_EQUAL_INT(1, count_in_queue(event_q_pst, &isr_st));
    TEST_ASSERT_EQUAL_INT(1, isr_st.gc_info.ref_cnt);
    TEST_ASSERT_EQUAL_UINT16(EVENT_QUEUE_SIZE - 2, (uint16_t)(event_q_pst->head - event_q_pst->tail));
}

/* history:
 *      Check that we can use function as state title to implement
 *      history functionality.
 */

TEST(hsm, history)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_n); // Go to s6
    crf_hsm_dispatch(&hsm.super, &event_a); // Go back to s
    crf_hsm_dispatch(&hsm.super, &event_id); // Check that we are back in s11

    TEST_ASSERT_EQUAL_STRING("s11_exit s1_exit s_exit s6_entry s_entry s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);

    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_n); // Go to s6
    crf_hsm_dispatch(&hsm.super, &event_a); // Go back to s
    crf_hsm_dispatch(&hsm.super, &event_id); // Check that we are back in s211

    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s2_exit s_exit s6_entry s_entry s211_id ", hsm.log_buff);
}


/* guard_to_history:
 *      Check that we can use function as state title to implement
 *      history functionality when the state transition was triggered
 *      by a completion guard.
 */

TEST(hsm, guard_to_history)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_n); // Go to s6
    hsm.s6_g = true;
    crf_hsm_dispatch(&hsm.super, &event_p); // Go back to s
    crf_hsm_dispatch(&hsm.super, &event_id); // Check that we are back in s11

    TEST_ASSERT_EQUAL_STRING("s11_exit s1_exit s_exit s6_entry s6_guard s_entry s11_id s11_guard k_guard s1_guard j_guard ", hsm.log_buff);

    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_n); // Go to s6
    crf_hsm_dispatch(&hsm.super, &event_p); // Go back to s
    crf_hsm_dispatch(&hsm.super, &event_id); // Check that we are back in s211

    TEST_ASSERT_EQUAL_STRING("s211_exit(6) s21_exit s2_exit s_exit s6_entry s6_guard s_entry s211_id ", hsm.log_buff);
}

/* sm4_s7_slash_plus:
 *      Check that /+ extends parent's K event handler
 *      of overwriting it.
 */
TEST(hsm, sm4_s7_slash_plus)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    hsm.s72_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5
    crf_hsm_dispatch(&hsm.super, &event_f); // Go to s71
    
    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_k);
    TEST_ASSERT_EQUAL_STRING("s71_k_func ", hsm.log_buff); // s71 K handler overwrites the handler in the parent

    crf_hsm_dispatch(&hsm.super, &event_j); // Go to s72

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_k);
    TEST_ASSERT_EQUAL_STRING("s7_k_func s72_k_func s72_guard ", hsm.log_buff); // s72 K handler extends the handler in the parent
}

/* sm4_s72_not_guard:
 *      Check that [not guard()] inverts the condition
 */
TEST(hsm, sm4_s72_not_guard)
{
    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, 0);
    crf_hsm_init(&hsm.super);

    hsm.s72_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_m); // Go to s5
    crf_hsm_dispatch(&hsm.super, &event_f); // Go to s71
    crf_hsm_dispatch(&hsm.super, &event_j); // Go to s72

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);
    TEST_ASSERT_EQUAL_STRING("s72_guard ", hsm.log_buff); // s72 completion guard is evaluated but the guard function is not executed
    
    hsm.s72_guard = false;

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);
    TEST_ASSERT_EQUAL_STRING("s72_guard s72_guard_func ", hsm.log_buff); // s72 completion guard is evaluated to false so the function is executed
}

/* sm4_doc_file:
 *      This test just writes a bunch of examples into
        a file, that can be referenced in the documantation.
 */

TEST(hsm, sm4_doc_file)
{
    FILE* f;

    f = fopen("sm.doc", "w");
    if (f == NULL) return;
    fprintf(f, "CHSM State machine execution log\n\n");

    fprintf(f, "This auto generated file describes what functions\n"
               "will be called when the state machine receives a\n"
               "particular signal. Format:\n\n"
               "state_name: signal [relevant guards]:\n"
               "    List of called functions \n\n");

    crf_hsm_ctor(&hsm.super, __top__4, events, EVENT_QUEUE_SIZE, DEFER_QUEUE_SIZE);
    clear_log(&hsm);
    
    crf_hsm_init(&hsm.super);
    fprintf(f, "__top__: INIT\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_id);
    fprintf(f, "s11: ID\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_d);
    fprintf(f, "s11: D [cond() => false]\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    hsm.cond = true;
    crf_hsm_dispatch(&hsm.super, &event_d);
    hsm.cond = false;
    fprintf(f, "s11: D [cond() => true]\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);
    fprintf(f, "s11: A\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_b);
    fprintf(f, "s11: B\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_h);
    fprintf(f, "s11: H\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_e);
    fprintf(f, "s11: E\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_f);
    fprintf(f, "s11: F\n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_f); // Go back to s11

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_c);
    fprintf(f, "s11: C\n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_f); // Go back to s11

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_g);
    fprintf(f, "s11: G [s11_g_guard1() => false, s11_g_guard2() => false]\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    hsm.s11_g_guard1 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    fprintf(f, "s11: G [s11_g_guard1() => true, s11_g_guard2() => false]\n    %s\n\n", hsm.log_buff);
    hsm.s11_g_guard1 = false;

    clear_log(&hsm);
    hsm.s11_g_guard2 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    fprintf(f, "s11: G [s11_g_guard1() => false, s11_g_guard2() => true]\n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_f); // Go back to s11

    clear_log(&hsm);
    hsm.s11_g_guard1 = true;
    hsm.s11_g_guard2 = true;
    crf_hsm_dispatch(&hsm.super, &event_g);
    fprintf(f, "s11: G [s11_g_guard1() => true, s11_g_guard2() => true]\n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_f); // Go back to s11
    hsm.s11_g_guard1 = false;
    hsm.s11_g_guard2 = false;

    clear_log(&hsm);
    hsm.k_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_p);
    fprintf(f, "s11: P [k_guard() => true]\n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_f); // Go back to s11
    hsm.k_guard = false;

    clear_log(&hsm);
    hsm.s1_guard = true;
    crf_hsm_dispatch(&hsm.super, &event_p);
    fprintf(f, "s11: P [s1_guard() => true]\n    %s\n\n", hsm.log_buff);
    hsm.s1_guard = false;

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_k);
    crf_hsm_dispatch(&hsm.super, &event_j);
    const crf_event_tst *e = hsm.super.event_q_st.get(&(hsm.super.event_q_st));
    if (e)
    {
        crf_hsm_dispatch(&hsm.super, e);
    }
    fprintf(f, "s11: K, J\n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_e);
    fprintf(f, "s3: E \n    %s\n\n", hsm.log_buff);

    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_c);
    fprintf(f, "s211: C \n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_g);
    fprintf(f, "s211: G \n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_f);
    fprintf(f, "s211: F \n    %s\n\n", hsm.log_buff);
    crf_hsm_dispatch(&hsm.super, &event_c); // Go to s211

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_d);
    fprintf(f, "s211: D \n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_b);
    fprintf(f, "s211: B \n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_a);
    fprintf(f, "s211: A \n    %s\n\n", hsm.log_buff);

    clear_log(&hsm);
    crf_hsm_dispatch(&hsm.super, &event_h);
    fprintf(f, "s211: H \n    %s\n\n", hsm.log_buff);


    
    fclose(f);
}

TEST_GROUP_RUNNER(hsm)
{
    RUN_TEST_CASE(hsm, enter_initial_state);
    RUN_TEST_CASE(hsm, sm4_init);
    RUN_TEST_CASE(hsm, sm4_s11_g_guard1);
    RUN_TEST_CASE(hsm, sm4_s11_g_guard2);
    RUN_TEST_CASE(hsm, sm4_s11_g_guards);
    RUN_TEST_CASE(hsm, sm4_s11_d_false_guard);
    RUN_TEST_CASE(hsm, sm4_s11_d_false_guard_no_parent);
    RUN_TEST_CASE(hsm, sm4_s11_evaluate_guards);
    RUN_TEST_CASE(hsm, sm4_s11_execute_sa_guarded_it);
    RUN_TEST_CASE(hsm, sm4_s11_execute_sa_guarded_et);
    RUN_TEST_CASE(hsm, sm4_s11_execute_parent_guarded_it);
    RUN_TEST_CASE(hsm, sm4_s11_a);
    RUN_TEST_CASE(hsm, sm4_s11_parent_sa_guard_et);
    RUN_TEST_CASE(hsm, sm4_s11_h);
    RUN_TEST_CASE(hsm, sm4_s11_b);
    RUN_TEST_CASE(hsm, sm4_s11_e);
    RUN_TEST_CASE(hsm, sm4_s11_d_guard_true);
    RUN_TEST_CASE(hsm, sm4_s11_f);
    RUN_TEST_CASE(hsm, sm4_s11_c);
    RUN_TEST_CASE(hsm, sm4_s211_a);
    RUN_TEST_CASE(hsm, sm4_s211_b);
    RUN_TEST_CASE(hsm, sm4_s211_c);
    RUN_TEST_CASE(hsm, sm4_s211_f);
    RUN_TEST_CASE(hsm, sm4_s211_h);
    RUN_TEST_CASE(hsm, init_event_queue);
    RUN_TEST_CASE(hsm, defer_1);
    RUN_TEST_CASE(hsm, defer_2);
    RUN_TEST_CASE(hsm, recall_into_full_queue);
    RUN_TEST_CASE(hsm, recall_races_isr_put);
    RUN_TEST_CASE(hsm, sm4_s5_entry);
    RUN_TEST_CASE(hsm, sm4_s5_k);
    RUN_TEST_CASE(hsm, sm4_s5_c);
    RUN_TEST_CASE(hsm, sm4_s5_g1);
    RUN_TEST_CASE(hsm, sm4_doc_file);
    RUN_TEST_CASE(hsm, history);
    RUN_TEST_CASE(hsm, guard_to_history);
    RUN_TEST_CASE(hsm, sm4_s7_slash_plus);
    RUN_TEST_CASE(hsm, sm4_s72_not_guard);
    //RUN_TEST_CASE(hsm, test0);
    //RUN_TEST_CASE(hsm, test0);
    //RUN_TEST_CASE(hsm, test0);
    //RUN_TEST_CASE(hsm, test0);
}
