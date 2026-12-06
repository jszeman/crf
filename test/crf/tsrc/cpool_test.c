/*
 * canopen_test.c
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "unity_fixture.h"
#include "crf.h"


TEST_GROUP(ep);

#define BUFF_SIZE   32

crf_pool_tst                pool;
uint8_t             buff[BUFF_SIZE];

TEST_SETUP(ep)
{

}

TEST_TEAR_DOWN(ep)
{
}

/**
 * Allocate just one event and assert that:
 *  - it is not NULL
 *  - it is within the pool
 */
TEST(ep, new_1)
{
    crf_event_tst  *e;

    crf_pool_init(&pool, buff, 8, 4);
    e = pool.new(&pool);
    TEST_ASSERT(NULL != e);
    TEST_ASSERT((uint8_t *)e >= (uint8_t *)buff);
    TEST_ASSERT((uint8_t *)e <= (uint8_t *)buff + 8*3);
}

/**
 * Allocate just 2 events and assert that:
 *  - they are not NULL
 *  - they are within the pool
 *  - they are not the same
 */
TEST(ep, new_2)
{
    crf_event_tst  *e[2];

    crf_pool_init(&pool, buff, 8, 4);
    e[0] = pool.new(&pool);
    e[1] = pool.new(&pool);
    TEST_ASSERT(NULL != e[0]);
    TEST_ASSERT((uint8_t *)e[0] >= (uint8_t *)buff);
    TEST_ASSERT((uint8_t *)e[0] <= (uint8_t *)buff + 8*3);
    TEST_ASSERT(NULL != e[1]);
    TEST_ASSERT((uint8_t *)e[1] >= (uint8_t *)buff);
    TEST_ASSERT((uint8_t *)e[1] <= (uint8_t *)buff + 8*3);
    TEST_ASSERT_NOT_EQUAL(e[0], e[1]);
}

/**
 * Allocate 5 events from a pool of 4 and assert that
 * the fifth allocation returns NULL
 */
TEST(ep, overallocate)
{
    crf_event_tst  *e;

    crf_pool_init(&pool, buff, 8, 4);

    for (uint16_t i=0; i<5; i++)
    {
        e = pool.new(&pool);
    }

    TEST_ASSERT(NULL == e);
}

/**
 * Allocate all events from the pool, perform garbage collection
 * on one element and check that now crf_pool_new will be successful
 */
TEST(ep, reuse_event)
{
    crf_event_tst  *e[6];
    crf_event_tst  *e3;
    bool gc_result_b;

    crf_pool_init(&pool, buff, 8, 4);

    for (uint16_t i=0; i<5; i++)
    {
        e[i] = pool.new(&pool);
    }

    TEST_ASSERT(NULL == e[4]);
    e3 = e[3];

    //printf("\ngc_info: %x\n", e3->gc_info);

    gc_result_b = pool.gc(&pool, e[3]);

    e[5] = pool.new(&pool);

    TEST_ASSERT_EQUAL(e3, e[5]);
    TEST_ASSERT_TRUE(gc_result_b);
}

/**
 * Call crf_pool_gc on an event with a different id and check
 * that it returns 0;
 */
TEST(ep, ignore_foreign_event)
{
    crf_event_tst  e = {.sig = CRF_SIG_NONE, .gc_info = {.pool_id = 0, .ref_cnt = 10}};
    bool gc_result_b;

    crf_pool_init(&pool, buff, 8, 4);

    gc_result_b = pool.gc(&pool, &e);
    TEST_ASSERT_FALSE(gc_result_b);

    e.gc_info.pool_id = 2;
    e.gc_info.ref_cnt = 5;

    gc_result_b = pool.gc(&pool, &e);
    TEST_ASSERT_FALSE(gc_result_b);
}

extern void (*crf_pool_preempt_hook)(crf_pool_tst *self, int point);

static crf_event_tst *isr_kept_pst;

/* An interrupt that takes two blocks, keeps the second one and frees the
 * first. That puts the block the interrupted crf_pool_new was about to take
 * back at the head of the free list, but with a different next block.
 */
static void aba_isr(crf_pool_tst *self, int point)
{
    crf_event_tst *first_pst;

    (void)point;

    crf_pool_preempt_hook = NULL; // Interrupts do not nest here

    first_pst = self->new(self);
    isr_kept_pst = self->new(self);
    TEST_ASSERT_NOT_NULL(first_pst);
    TEST_ASSERT_NOT_NULL(isr_kept_pst);

    TEST_ASSERT_TRUE(self->gc(self, first_pst));
}

/**
 * An interrupt between reading the next free block and the compare and
 * swap in crf_pool_new frees and reallocates blocks so that the head offset
 * is the same as before (ABA). crf_pool_new must not install the stale next
 * block as the head: every block must still be handed out only once.
 */
TEST(ep, new_vs_isr_aba)
{
    crf_event_tst *e[4] = {NULL};
    int n = 0;

    crf_pool_init(&pool, buff, 8, 4);

    crf_pool_preempt_hook = aba_isr;
    e[n++] = pool.new(&pool);
    crf_pool_preempt_hook = NULL;

    TEST_ASSERT_NOT_NULL(e[0]);
    TEST_ASSERT_NOT_EQUAL(isr_kept_pst, e[0]);

    // The interrupt holds one block, main holds one: two are left.
    while (n < 4 && (e[n] = pool.new(&pool)))
    {
        TEST_ASSERT_NOT_EQUAL_MESSAGE(isr_kept_pst, e[n], "block owned by the interrupt handed out again");

        for (int i = 0; i < n; i++)
        {
            TEST_ASSERT_NOT_EQUAL_MESSAGE(e[i], e[n], "block handed out twice");
        }

        n++;
    }

    TEST_ASSERT_EQUAL(3, n);
}

TEST_GROUP_RUNNER(ep)
{
    RUN_TEST_CASE(ep, new_1);
    RUN_TEST_CASE(ep, new_2);
    RUN_TEST_CASE(ep, overallocate);
    RUN_TEST_CASE(ep, reuse_event);
    RUN_TEST_CASE(ep, ignore_foreign_event);
    RUN_TEST_CASE(ep, new_vs_isr_aba);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
//  RUN_TEST_CASE(ep, new_1);
}
