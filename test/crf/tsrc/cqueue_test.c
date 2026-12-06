/*
 * canopen_test.c
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#include "crf.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "unity_fixture.h"

TEST_GROUP(cq);

crf_queue_tst   eq;
crf_event_tst  *events[8];

TEST_SETUP(cq)
{
    for (int i=0; i<8; i++)
    {
        events[i] = (crf_event_tst *)0xcafebabe;
    }
}

TEST_TEAR_DOWN(cq)
{
    // Make sure the no out-of-bounds access happens
    for (int i=4; i<8; i++)
    {
        TEST_ASSERT(events[i] == (crf_event_tst *)0xcafebabe);
    }
}

/**
 * Test that we can get back one event from the queue
 */
TEST(cq, put_1_get_1)
{
    crf_event_tst  e;
    const crf_event_tst  *ep;
    int32_t r;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r = eq.put(&eq, &e);
    ep = eq.get(&eq);

    TEST_ASSERT_EQUAL(0, r);
    TEST_ASSERT(ep == &e);
}

/**
 * Test that we can get back the first event from the queue,
 * when 2 was put in
 */
TEST(cq, put_2_get_1)
{
    crf_event_tst  e1, e2;
    const crf_event_tst  *ep;
    int32_t r1, r2;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r1 = eq.put(&eq, &e1);
    r2 = eq.put(&eq, &e2);
    ep = eq.get(&eq);

    TEST_ASSERT_EQUAL(0, r1);
    TEST_ASSERT_EQUAL(0, r2);
    TEST_ASSERT(ep == &e1);
}

/**
 * Put 2 events in the queue, get 2, then check addresses
 * and order.
 */
TEST(cq, put_2_get_2)
{
    crf_event_tst  e1, e2;
    const crf_event_tst  *ep1, *ep2;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    eq.put(&eq, &e1);
    eq.put(&eq, &e2);
    ep1 = eq.get(&eq);
    ep2 = eq.get(&eq);

    TEST_ASSERT(ep1 == &e1);
    TEST_ASSERT(ep2 == &e2);
}


/**
 * Check that we get NULL when trying to get from empty queue.
 */
TEST(cq, get_from_empty)
{
    const crf_event_tst  *ep1;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    ep1 = eq.get(&eq);

    TEST_ASSERT(NULL == ep1);
}

/**
 * Check that crf_queue_put returns -1 when there are no more slots.
 */
TEST(cq, put_more_than_capacity)
{
    crf_event_tst  e1;
    int32_t r;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    for (uint16_t i=0; i<5; i++)
    {
        r = eq.put(&eq, &e1);
    }

    TEST_ASSERT(-1 == r);
    TEST_ASSERT_EQUAL(1, eq.fault_cnt);
}

/**
 * Check that we can get an element even if the queue is full
 */
TEST(cq, get_all)
{
    crf_event_tst  e[4];
    const crf_event_tst  *ep[4];

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    for (uint16_t i=0; i<4; i++)
    {
        eq.put(&eq, &e[i]);
    }

    for (uint16_t i=0; i<4; i++)
    {
        ep[i] = eq.get(&eq);

        TEST_ASSERT(ep[i] == &e[i]);
    }

    
}

/**
 * Check that put will roll over, when more events were put/get from
 * the queue.
 */
TEST(cq, test_put_roll)
{
    crf_event_tst  e1;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);

    for (uint16_t i=0; i<5; i++)
    {
        eq.put(&eq, &e1);
        eq.get(&eq);
    }

    TEST_ASSERT((crf_event_tst *)0xcafebabe == events[4]);
}

/**
 * Check that put/get will work with many operations. (The implementation
 * uses uint16_t indices so it may fail on rollover.)
 */
TEST(cq, test_put_a_lot)
{
    crf_event_tst  e1;
    crf_event_tst  e2;
    crf_event_tst  e3;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);

    for (uint32_t i=0; i<500000; i++)
    {
        TEST_ASSERT(0 == eq.put(&eq, &e1));
        TEST_ASSERT(0 == eq.put(&eq, &e2));
        TEST_ASSERT(0 == eq.put(&eq, &e3));
        TEST_ASSERT(&e1 == eq.get(&eq));
        TEST_ASSERT(&e2 == eq.get(&eq));
        TEST_ASSERT(&e3 == eq.get(&eq));
    }
}

/**
 * Check that get will roll over, when more events were put/get from
 * the queue.
 */
TEST(cq, test_get_roll)
{
    crf_event_tst  e1;
    const crf_event_tst  *ep1;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);

    for (uint16_t i=0; i<5; i++)
    {
        eq.put(&eq, &e1);
        ep1 = eq.get(&eq);
    }

    TEST_ASSERT(&e1 == ep1);
}

/**
 * Check that put_left will allow getting the pointer back.
 */
TEST(cq, put_left_1_get_1)
{
    crf_event_tst  e;
    const crf_event_tst  *ep;
    int32_t r;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r = eq.put_left(&eq, &e);
    ep = eq.get(&eq);

    TEST_ASSERT_EQUAL(0, r);
    TEST_ASSERT(ep == &e);
}

/**
 * Check that put_left will result in a stack like operation,
 * when the items are read back in reverse order.
 */
TEST(cq, put_left_2_get_2)
{
    crf_event_tst  e1, e2;
    const crf_event_tst  *ep1, *ep2;
    int32_t r1, r2;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r1 = eq.put_left(&eq, &e1);
    r2 = eq.put_left(&eq, &e2);
    ep1 = eq.get(&eq);
    ep2 = eq.get(&eq);

    TEST_ASSERT_EQUAL(0, r1);
    TEST_ASSERT_EQUAL(0, r2);
    TEST_ASSERT(ep1 == &e2);
    TEST_ASSERT(ep2 == &e1);
}

/**
 * Check that put_left is able to insert an element in
 * front of the previously put in items.
 */
TEST(cq, put_left_after_put)
{
    crf_event_tst  e1, e2, e3;
    const crf_event_tst  *ep1;
    int32_t r1, r2, r3;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r1 = eq.put(&eq, &e1);
    r2 = eq.put(&eq, &e2);
    r3 = eq.put_left(&eq, &e3);
    ep1 = eq.get(&eq);

    TEST_ASSERT_EQUAL(0, r1);
    TEST_ASSERT_EQUAL(0, r2);
    TEST_ASSERT_EQUAL(0, r3);
    TEST_ASSERT(ep1 == &e3);
}

/**
 * Check that put_left returns -1 when there are no more slots.
 */
TEST(cq, put_left_more_than_capacity)
{
    crf_event_tst  e1;
    int32_t r;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    for (uint16_t i=0; i<5; i++)
    {
        r = eq.put_left(&eq, &e1);
    }

    TEST_ASSERT(-1 == r);
    TEST_ASSERT_EQUAL(1, eq.fault_cnt);
}

/**
 * Test that we can get back the last event from the queue,
 * when 2 was put in
 */
TEST(cq, put_2_get_right_1)
{
    crf_event_tst  e1, e2;
    const crf_event_tst  *ep;
    int32_t r1, r2;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    r1 = eq.put(&eq, &e1);
    r2 = eq.put(&eq, &e2);
    ep = eq.get_right(&eq);

    TEST_ASSERT_EQUAL(0, r1);
    TEST_ASSERT_EQUAL(0, r2);
    TEST_ASSERT(ep == &e2);
}

/*
 * put_left racing an interrupt that calls put.
 *
 * With one free slot left, put (head end) and put_left (tail end) compete
 * for the same physical slot. The test runs put_left on the "main thread"
 * and simulates an ISR calling put at one of the numbered preemption points
 * inside put_left. Whatever the timing, exactly one of the two may win the
 * slot, and every queued event must come out exactly once.
 *
 * `start` moves head and tail forward before the test. With start == 0 the
 * put_left wraps tail below zero (0 -> 0xffff), which also exercises the
 * full check in put across the 16-bit wrap.
 */
extern void (*crf_queue_preempt_hook)(crf_queue_tst *self, int point);

static int                  isr_point;
static bool                 isr_fired;
static int32_t              isr_result;
static const crf_event_tst      *isr_event;

static void simulated_isr(crf_queue_tst *q, int point)
{
    if ((point != isr_point) || isr_fired) return;

    isr_fired = true;
    isr_result = q->put(q, isr_event);
}

static void check_put_left_vs_isr_put(int point, int start)
{
    crf_event_tst           old_ast[3], e_self, e_isr;
    const crf_event_tst *out_apst[6];
    int32_t             self_result;
    int                 n = 0;

    crf_queue_init(&eq, (const crf_event_tst  **)events, 4);
    for (int i=0; i<start; i++)
    {
        eq.put(&eq, &e_self);
        eq.get(&eq);
    }
    for (int i=0; i<3; i++)
    {
        TEST_ASSERT_EQUAL(0, eq.put(&eq, &old_ast[i]));
    }

    isr_point = point;
    isr_fired = false;
    isr_result = 1;
    isr_event = &e_isr;

    crf_queue_preempt_hook = simulated_isr;
    self_result = eq.put_left(&eq, &e_self);
    crf_queue_preempt_hook = NULL;

    TEST_ASSERT_TRUE_MESSAGE(isr_fired, "preemption point not reached");

    // Exactly one of them gets the last slot
    TEST_ASSERT_TRUE((0 == self_result) != (0 == isr_result));
    TEST_ASSERT_EQUAL_UINT16(4, (uint16_t)(eq.head - eq.tail));

    while ((n < 6) && (NULL != (out_apst[n] = eq.get(&eq)))) n++;

    TEST_ASSERT_EQUAL(4, n);

    if (0 == self_result)
    {
        TEST_ASSERT(out_apst[0] == &e_self);
        TEST_ASSERT(out_apst[1] == &old_ast[0]);
        TEST_ASSERT(out_apst[2] == &old_ast[1]);
        TEST_ASSERT(out_apst[3] == &old_ast[2]);
    }
    else
    {
        TEST_ASSERT(out_apst[0] == &old_ast[0]);
        TEST_ASSERT(out_apst[1] == &old_ast[1]);
        TEST_ASSERT(out_apst[2] == &old_ast[2]);
        TEST_ASSERT(out_apst[3] == &e_isr);
    }
}

TEST(cq, put_left_vs_isr_put_point_0)
{
    check_put_left_vs_isr_put(0, 10);
}

TEST(cq, put_left_vs_isr_put_point_0_wrap)
{
    check_put_left_vs_isr_put(0, 0);
}

TEST(cq, put_left_vs_isr_put_point_1)
{
    check_put_left_vs_isr_put(1, 10);
}

TEST(cq, put_left_vs_isr_put_point_1_wrap)
{
    check_put_left_vs_isr_put(1, 0);
}

TEST(cq, put_left_vs_isr_put_point_2)
{
    check_put_left_vs_isr_put(2, 10);
}

TEST(cq, put_left_vs_isr_put_point_2_wrap)
{
    check_put_left_vs_isr_put(2, 0);
}

TEST_GROUP_RUNNER(cq)
{
    RUN_TEST_CASE(cq, put_1_get_1);
    RUN_TEST_CASE(cq, put_2_get_1);
    RUN_TEST_CASE(cq, put_2_get_2);
    RUN_TEST_CASE(cq, get_from_empty);
    RUN_TEST_CASE(cq, put_more_than_capacity);
    RUN_TEST_CASE(cq, test_put_roll);
    RUN_TEST_CASE(cq, test_get_roll);
    RUN_TEST_CASE(cq, put_left_1_get_1);
    RUN_TEST_CASE(cq, put_left_2_get_2);
    RUN_TEST_CASE(cq, put_left_after_put);
    RUN_TEST_CASE(cq, put_left_more_than_capacity);
    RUN_TEST_CASE(cq, get_all);
    RUN_TEST_CASE(cq, put_2_get_right_1);
    RUN_TEST_CASE(cq, test_put_a_lot);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_0);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_0_wrap);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_1);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_1_wrap);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_2);
    RUN_TEST_CASE(cq, put_left_vs_isr_put_point_2_wrap);
//  RUN_TEST_CASE(cq, new_1);
//  RUN_TEST_CASE(cq, new_1);
//  RUN_TEST_CASE(cq, new_1);
}
