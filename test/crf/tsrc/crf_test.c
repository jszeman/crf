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
#include "bus_driver.h"
#include "bus_driver_functions.h"
#include "dev_driver.h"
#include "events.h"

#include <stdio.h>

TEST_EVENTS_SIGNALS(CRF_SIGNAL_DEFINE)


TEST_GROUP(crf);

/* Pool 0 fits exactly the small test events, pool 1 the bus data events.
 * Sized with sizeof: the signal pointer makes events bigger on 64-bit hosts. */
#define SMALL_SIZE  sizeof(event_small_tst)
#define BUFF1_SIZE  (4 * SMALL_SIZE)
#define BUFF2_SIZE  512

#define POOL_CNT    2

#define EVENT_QUEUE_SIZE    8
CRF_HSM_DEFINE(bus_driver_tst, bus_driver, EVENT_QUEUE_SIZE, 0);
CRF_HSM_DEFINE(dev_driver_tst, dev_driver, EVENT_QUEUE_SIZE, 0);

crf_hsm_tst             *hsm_ap[] = {(crf_hsm_tst *)&bus_driver, (crf_hsm_tst *)&dev_driver, NULL};

uint8_t             buff1[BUFF1_SIZE];
uint8_t             buff2[BUFF2_SIZE];

crf_pool_tst            pool_ast[POOL_CNT];

crf_tst             crf;


/* bus_driver::send_data
 *      Just set a field to as a proof thatthis function was called.
 */
void send_data(bus_driver_tst *self, const crf_event_tst *e_pst)
{
    self->tmp_u16 = 0xcafe;
    
    (void)e_pst;
}

/* bus_driver::emit_event
 *      Emit an event with some arbitrary data 
 */
void emit_event(bus_driver_tst *self, const crf_event_tst *e_pst)
{
    event_bus_data_tst *e;

    e = CRF_NEW(TEST_SIG_READ);

    CRF_EMIT(e);

    (void)e_pst;
}

void bus_send(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)self;
    crf.post(&crf, (crf_event_tst *)e_pst, (crf_queue_tst *)(&dev_driver));
}


TEST_SETUP(crf)
{
    bool res;
    memset(&bus_driver, 0, sizeof(bus_driver));
    memset(&dev_driver, 0, sizeof(dev_driver));

    memset(&pool_ast, 0, sizeof(pool_ast));
    memset(&buff1, 0, sizeof(buff1));
    memset(&buff2, 0, sizeof(buff2));

    crf_pool_init(pool_ast+0, buff1, SMALL_SIZE, 4);
    crf_pool_init(pool_ast+1, buff2, 64, 4);

    CRF_HSM_CTOR(bus_driver, bus_driver_top);
    CRF_HSM_CTOR(dev_driver, dev_driver_top);

    bus_driver.super.send = bus_send;

    crf_hsm_init((crf_hsm_tst *)&bus_driver);
    crf_hsm_init((crf_hsm_tst *)&dev_driver);

    res = crf_init(&crf, hsm_ap, pool_ast, 2);
    TEST_ASSERT_TRUE(res);
}

TEST_TEAR_DOWN(crf)
{
}

/* init: 
 * Check that the init function properly fills out the function pointers.
 */
TEST(crf, init)
{
    bool res;
    res = crf_init(&crf, hsm_ap, pool_ast, 2);

    TEST_ASSERT_TRUE(res);
    TEST_ASSERT_NOT_NULL(crf.new_event);
    TEST_ASSERT_NOT_NULL(crf.post_left);
    TEST_ASSERT_NOT_NULL(crf.send_unhandled);
}

/* init: 
 * Check that the init fails, if any of the passed pointers are NULL.
 */
TEST(crf, init_NULL)
{
    bool res;

    res = crf_init(NULL, hsm_ap, pool_ast, 2);
    TEST_ASSERT_FALSE(res);

    res = crf_init(&crf, NULL, pool_ast, 2);
    TEST_ASSERT_FALSE(res);
}

/* init_too_many_pools:
 * pool_id has 4 bits, so more than 15 pools must be rejected.
 */
TEST(crf, init_too_many_pools)
{
    TEST_ASSERT_FALSE(crf_init(&crf, hsm_ap, pool_ast, CRF_EVENT_POOL_ID_MAX + 1));
    TEST_ASSERT_TRUE(crf_init(&crf, hsm_ap, pool_ast, POOL_CNT));
}


/* one_small_event: 
 * Create a small event, that fits inside the smaller pool, and check
 * that the returned pointer is inside the buffer we provided for the
 * pool.
 */
TEST(crf, one_small_event)
{
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);

    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_GREATER_OR_EQUAL(buff1, (uint8_t *)e);
    TEST_ASSERT_LESS_OR_EQUAL(buff1 + sizeof(buff1) - sizeof(event_small_tst),
        (uint8_t *)e);
}

/* two_small_event: 
 * Create two small event, that fit inside the smaller pool, and check
 * that the returned pointers are not equal and are inside the buffer
 * we provided for the pool.
 */
TEST(crf, two_small_event)
{
    event_small_tst *e1;
    event_small_tst *e2;

    e1 = CRF_NEW(TEST_SIG_RECEIVE);
    e2 = CRF_NEW(TEST_SIG_RECEIVE);

    TEST_ASSERT_NOT_EQUAL(e1, e2);
    TEST_ASSERT_NOT_NULL(e2);
    TEST_ASSERT_GREATER_OR_EQUAL(buff1, (uint8_t *)e2);
    TEST_ASSERT_LESS_OR_EQUAL(buff1 + sizeof(buff1) - sizeof(event_small_tst),
        (uint8_t *)e2);
}

/* too_many_small_event: 
 * Create so many small events, that the framework is forced to allocate
 * the last one from a different pool; 
 */
TEST(crf, too_many_small_event)
{
    event_small_tst *e[5];

    for (int i=0; i<5; i++)
    {
        e[i] = CRF_NEW(TEST_SIG_RECEIVE);
    }

    for (int i=0; i<4; i++)
    {
        TEST_ASSERT_NOT_EQUAL(e[i], e[i+1]);
        TEST_ASSERT_NOT_NULL(e[i]);
        TEST_ASSERT_GREATER_OR_EQUAL(buff1, (uint8_t *)e[i]);
        TEST_ASSERT_LESS_OR_EQUAL(buff1 + sizeof(buff1) - sizeof(event_small_tst),
            (uint8_t *)e[i]);
    }

    TEST_ASSERT_NOT_NULL(e[4]);
    TEST_ASSERT_GREATER_OR_EQUAL(buff2, (uint8_t *)e[4]);
    TEST_ASSERT_LESS_OR_EQUAL(buff2 + sizeof(buff2) - sizeof(event_small_tst),
        (uint8_t *)e[4]);
}

/* too_many_events: 
 * Create so many events that all the slots are allocated from the pools.
 * Check that any further call to new_event results NULL.
 */
TEST(crf, too_many_events)
{
    event_small_tst *e[9];

    for (int i=0; i<9; i++)
    {
        e[i] = CRF_NEW(TEST_SIG_RECEIVE);
    }

    for (int i=0; i<4; i++)
    {
        TEST_ASSERT_NOT_EQUAL(e[i], e[i+1]);
        TEST_ASSERT_NOT_NULL(e[i]);
        TEST_ASSERT_GREATER_OR_EQUAL(buff1, (uint8_t *)e[i]);
        TEST_ASSERT_LESS_OR_EQUAL(buff1 + sizeof(buff1) - sizeof(event_small_tst),
            (uint8_t *)e[i]);
    }

    for (int i=4; i<8; i++)
    {
        TEST_ASSERT_NOT_EQUAL(e[i], e[i+1]);
        TEST_ASSERT_NOT_NULL(e[i]);
        TEST_ASSERT_GREATER_OR_EQUAL(buff2, (uint8_t *)e[i]);
        TEST_ASSERT_LESS_OR_EQUAL(buff2 + sizeof(buff2) - sizeof(event_small_tst),
            (uint8_t *)e[i]);
    }

    TEST_ASSERT_NULL(e[8]);
}

/* post: 
 * Allocate a small event and send it to a state machine.
 */
TEST(crf, post)
{
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    e->e.sig = TEST_SIG_SEND_DATA;

    CRF_POST(e, &bus_driver);

    CRF_STEP();

    TEST_ASSERT_EQUAL(0xcafe, bus_driver.tmp_u16);
}

/* gc_after_post: 
 * Check that an event that was posted to a HSM is properly
 * garbage collected after the first use
 */
TEST(crf, gc_after_post)
{
    event_small_tst *e[9];

    // Allocate all events from the small pool
    for (int i=0; i<8; i++)
    {
        e[i] = CRF_NEW(TEST_SIG_RECEIVE);
    }

    e[0]->e.sig = TEST_SIG_SEND_DATA;

    CRF_POST(e[0], &bus_driver);

    /* Check, that pools are empty and we can not allocate
     * new events.
     */
    e[8] = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NULL(e[8]);

    CRF_STEP();

    e[8] = CRF_NEW(TEST_SIG_RECEIVE);

    TEST_ASSERT_NOT_NULL(e[8]);
    TEST_ASSERT_GREATER_OR_EQUAL(buff1, (uint8_t *)e[8]);
    TEST_ASSERT_LESS_OR_EQUAL(buff1 + sizeof(buff1) - sizeof(event_small_tst),
        (uint8_t *)e[8]);
}

/* emmit: 
 * Make one state machine send an event to another
 */
TEST(crf, emmit)
{
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    e->e.sig = TEST_SIG_TICK_1MS;

    CRF_POST(e, &bus_driver);

    CRF_STEP();

    TEST_ASSERT_EQUAL_STRING("send_read_request start_timer ", dev_driver.log_buff);
}

/* Allocate small events until the pools run dry, and return how many
 * there were. Fails the test if the same block is handed out twice,
 * which is what a double free looks like from the outside.
 */
static int drain_pools(void)
{
    event_small_tst *e[POOL_CNT * 4 + 1];
    int n = 0;

    while (n < (int)(sizeof(e) / sizeof(e[0])) && (e[n] = CRF_NEW(TEST_SIG_RECEIVE)))
    {
        for (int i = 0; i < n; i++)
        {
            TEST_ASSERT_NOT_EQUAL_MESSAGE(e[i], e[n], "a pool block was handed out twice");
        }

        n++;
    }

    return n;
}

static void fill_queue(crf_hsm_tst *hsm_pst)
{
    static const crf_event_tst filler_st = {.sig = CRF_SIG_NONE, .gc_info = {0}};
    crf_queue_tst *q_pst = &hsm_pst->event_q_st;

    while (0 == q_pst->put(q_pst, &filler_st));
}

/* post_to_full_queue_frees_event:
 * A new event that no queue accepts must go back to its pool.
 */
TEST(crf, post_to_full_queue_frees_event)
{
    event_small_tst *e;

    fill_queue((crf_hsm_tst *)&dev_driver);

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_POST(e, &dev_driver);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* post_to_self_full_queue_frees_event:
 * A new event posted to the own, full queue must go back to its pool.
 */
TEST(crf, post_to_self_full_queue_frees_event)
{
    dev_driver_tst *self = &dev_driver;
    event_small_tst *e;

    fill_queue(&dev_driver.super);

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_POST_TO_SELF(e);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* post_to_self_goes_first:
 * An event posted to self is queued in front of the events already
 * waiting, and stays allocated until it is dispatched.
 */
TEST(crf, post_to_self_goes_first)
{
    dev_driver_tst *self = &dev_driver;
    crf_queue_tst *q_pst = &dev_driver.super.event_q_st;
    event_small_tst *waiting, *e;

    waiting = CRF_NEW(TEST_SIG_RECEIVE);
    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(waiting);
    TEST_ASSERT_NOT_NULL(e);

    CRF_POST(waiting, &dev_driver);
    CRF_POST_TO_SELF(e);

    TEST_ASSERT_EQUAL(1, e->e.gc_info.ref_cnt);
    TEST_ASSERT_EQUAL_PTR(e, q_pst->get(q_pst));
    TEST_ASSERT_EQUAL_PTR(waiting, q_pst->get(q_pst));
}

static void post_to_both_drivers(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)self;

    CRF_POST(e_pst, &dev_driver);
    CRF_POST(e_pst, &bus_driver);
}

/* emit_failed_post_frees_once:
 * The send function posts a new event to a full queue. The event must go
 * back to its pool exactly once.
 */
TEST(crf, emit_failed_post_frees_once)
{
    bus_driver_tst *self = &bus_driver;
    event_small_tst *e;

    fill_queue(&dev_driver.super);

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_EMIT(e);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* emit_failed_post_then_accepted:
 * The send function posts a new event to two queues, and the first one is
 * full. The event must stay allocated for the second queue.
 */
TEST(crf, emit_failed_post_then_accepted)
{
    bus_driver_tst *self = &bus_driver;
    event_small_tst *e;

    fill_queue(&dev_driver.super);
    bus_driver.super.send = post_to_both_drivers;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_EMIT(e);

    TEST_ASSERT_EQUAL(1, e->e.gc_info.ref_cnt);
    TEST_ASSERT_EQUAL(POOL_CNT * 4 - 1, drain_pools());
}

/* gc_twice_frees_once:
 * A second gc of the same event must not put its block on the free list
 * again, or the pool would hand it out twice.
 */
TEST(crf, gc_twice_frees_once)
{
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_GC(e);
    CRF_GC(e);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* ref_cnt_dec_stops_at_zero:
 * A release without a holder must not wrap the count, or the event would
 * never be freed.
 */
TEST(crf, ref_cnt_dec_stops_at_zero)
{
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    crf_event_ref_cnt_dec(&e->e);
    TEST_ASSERT_EQUAL(0, e->e.gc_info.ref_cnt);

    CRF_GC(e);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* emit_to_nobody_frees_event:
 * The default send function delivers to nobody. A new event emitted
 * through it must go back to its pool.
 */
TEST(crf, emit_to_nobody_frees_event)
{
    dev_driver_tst *self = &dev_driver;
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_EMIT(e);

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* emit_to_receiver_keeps_event:
 * An event that was queued must stay allocated until it is dispatched.
 */
TEST(crf, emit_to_receiver_keeps_event)
{
    bus_driver_tst *self = &bus_driver;
    event_small_tst *e;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_EMIT(e);

    TEST_ASSERT_EQUAL(1, e->e.gc_info.ref_cnt);
    TEST_ASSERT_EQUAL(POOL_CNT * 4 - 1, drain_pools());
}

static void forward_to_dev_driver(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)self;

    CRF_POST(e_pst, &dev_driver);

    return;
}

/* forward_to_full_queue_frees_once:
 * A handler forwards the event it is handling, and the forward fails.
 * The event must be freed exactly once, after the handler returns.
 */
TEST(crf, forward_to_full_queue_frees_once)
{
    event_small_tst *e;

    fill_queue((crf_hsm_tst *)&dev_driver);
    bus_driver.super.state_handler_pft = forward_to_dev_driver;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_POST(e, &bus_driver);
    CRF_STEP();

    TEST_ASSERT_EQUAL(POOL_CNT * 4, drain_pools());
}

/* forward_keeps_event:
 * A handler forwards the event it is handling, and the forward succeeds.
 * The event must stay allocated until the receiver handles it.
 */
TEST(crf, forward_keeps_event)
{
    static const crf_event_tst filler_st = {.sig = CRF_SIG_NONE, .gc_info = {0}};
    event_small_tst *e;

    // The same step dispatches dev_driver too: give it something else to eat.
    CRF_POST(&filler_st, &dev_driver);

    bus_driver.super.state_handler_pft = forward_to_dev_driver;

    e = CRF_NEW(TEST_SIG_RECEIVE);
    TEST_ASSERT_NOT_NULL(e);

    CRF_POST(e, &bus_driver);
    CRF_STEP();

    TEST_ASSERT_EQUAL(1, e->e.gc_info.ref_cnt);
    TEST_ASSERT_EQUAL(POOL_CNT * 4 - 1, drain_pools());
}

/* sratchpad
 */
/*TEST(crf, sandbox)
{
    CRF_HSM_CTOR(bus_driver, bus_driver_top);
    crf_hsm_init((crf_hsm_tst *)&bus_driver);

    crf_hsm_dispatch((crf_hsm_tst *)&bus_driver, &event_send_data);
}*/

TEST_GROUP_RUNNER(crf)
{
    RUN_TEST_CASE(crf, init);
    RUN_TEST_CASE(crf, init_NULL);
    RUN_TEST_CASE(crf, init_too_many_pools);
    RUN_TEST_CASE(crf, one_small_event);
    RUN_TEST_CASE(crf, two_small_event);
    RUN_TEST_CASE(crf, too_many_small_event);
    RUN_TEST_CASE(crf, too_many_events);
    RUN_TEST_CASE(crf, post);
    RUN_TEST_CASE(crf, gc_after_post);
    RUN_TEST_CASE(crf, emmit);
    RUN_TEST_CASE(crf, post_to_full_queue_frees_event);
    RUN_TEST_CASE(crf, post_to_self_full_queue_frees_event);
    RUN_TEST_CASE(crf, post_to_self_goes_first);
    RUN_TEST_CASE(crf, emit_to_nobody_frees_event);
    RUN_TEST_CASE(crf, gc_twice_frees_once);
    RUN_TEST_CASE(crf, ref_cnt_dec_stops_at_zero);
    RUN_TEST_CASE(crf, emit_failed_post_frees_once);
    RUN_TEST_CASE(crf, emit_failed_post_then_accepted);
    RUN_TEST_CASE(crf, emit_to_receiver_keeps_event);
    RUN_TEST_CASE(crf, forward_to_full_queue_frees_once);
    RUN_TEST_CASE(crf, forward_keeps_event);

    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
    //RUN_TEST_CASE(crf, test0);
}
