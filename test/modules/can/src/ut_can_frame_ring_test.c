/**
 * @file ut_can_frame_ring_test.c
 *
 * @brief Tests of the CAN frame ring buffer.
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "mod/crf_can_frame_ring.h"

#define RING_SIZE   4u

TEST_GROUP(can_frame_ring);

extern void (*can_frame_ring_preempt_hook)(can_frame_ring_tst *self);

static can_frame_ring_tst   ring_st;
static can_frame_tst        buffer_ast[RING_SIZE];
static bool                 hook_result_b;

/** @brief A frame whose identifier and first data byte are both n. */
static can_frame_tst make_frame(uint16_t n_u16)
{
    can_frame_tst frame_st;

    memset(&frame_st, 0, sizeof(frame_st));
    frame_st.header_un.bit_st.id_u11 = n_u16;
    frame_st.header_un.bit_st.len_u4 = 1u;
    can_frame_set_byte(&frame_st, 0u, n_u16);

    return frame_st;
}

/** @brief An interrupt that tries to take a frame while put is storing one. */
static void get_during_put(can_frame_ring_tst *self)
{
    can_frame_tst frame_st;

    hook_result_b = can_frame_ring_get(self, &frame_st);
}

/** @brief An interrupt that tries to store a frame while get is copying one out. */
static void put_during_get(can_frame_ring_tst *self)
{
    can_frame_tst frame_st = make_frame(99u);

    hook_result_b = can_frame_ring_put(self, &frame_st);
}

TEST_SETUP(can_frame_ring)
{
    memset(buffer_ast, 0, sizeof(buffer_ast));
    can_frame_ring_preempt_hook = NULL;
    hook_result_b = false;

    TEST_ASSERT_TRUE(can_frame_ring_init(&ring_st, buffer_ast, RING_SIZE));
}

TEST_TEAR_DOWN(can_frame_ring)
{
    can_frame_ring_preempt_hook = NULL;
}

/* init_invalid:
 *      NULL pointers, 0 and sizes that are not powers of 2 are rejected, and a
 *      rejected ring refuses frames.
 */
TEST(can_frame_ring, init_invalid)
{
    can_frame_tst frame_st = make_frame(1u);

    TEST_ASSERT_FALSE(can_frame_ring_init(NULL, buffer_ast, RING_SIZE));
    TEST_ASSERT_FALSE(can_frame_ring_init(&ring_st, NULL, RING_SIZE));
    TEST_ASSERT_FALSE(can_frame_ring_init(&ring_st, buffer_ast, 0u));
    TEST_ASSERT_FALSE(can_frame_ring_init(&ring_st, buffer_ast, 3u));

    TEST_ASSERT_TRUE(can_frame_ring_is_empty(&ring_st));
    TEST_ASSERT_TRUE(can_frame_ring_is_full(&ring_st));
    TEST_ASSERT_FALSE(can_frame_ring_put(&ring_st, &frame_st));
    TEST_ASSERT_FALSE(can_frame_ring_get(&ring_st, &frame_st));

    TEST_ASSERT_TRUE(can_frame_ring_init(&ring_st, buffer_ast, 1u));
}

/* empty:
 *      A new ring is empty, and get does not write the frame.
 */
TEST(can_frame_ring, empty)
{
    can_frame_tst frame_st = make_frame(7u);

    TEST_ASSERT_TRUE(can_frame_ring_is_empty(&ring_st));
    TEST_ASSERT_FALSE(can_frame_ring_is_full(&ring_st));
    TEST_ASSERT_FALSE(can_frame_ring_get(&ring_st, &frame_st));
    TEST_ASSERT_EQUAL(7, frame_st.header_un.bit_st.id_u11);
}

/* fifo_order:
 *      Frames come out in the order they went in, with their content.
 */
TEST(can_frame_ring, fifo_order)
{
    can_frame_tst frame_st;

    for (uint16_t i = 1u; i <= 3u; i++)
    {
        frame_st = make_frame(i);
        TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    }

    for (uint16_t i = 1u; i <= 3u; i++)
    {
        TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
        TEST_ASSERT_EQUAL(i, frame_st.header_un.bit_st.id_u11);
        TEST_ASSERT_EQUAL(i, can_frame_get_byte(&frame_st, 0u));
    }

    TEST_ASSERT_TRUE(can_frame_ring_is_empty(&ring_st));
}

/* full:
 *      The ring holds RING_SIZE frames, refuses the next one, and accepts
 *      again after a get.
 */
TEST(can_frame_ring, full)
{
    can_frame_tst frame_st;

    for (uint16_t i = 0u; i < RING_SIZE; i++)
    {
        frame_st = make_frame(i);
        TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    }

    TEST_ASSERT_TRUE(can_frame_ring_is_full(&ring_st));

    frame_st = make_frame(100u);
    TEST_ASSERT_FALSE(can_frame_ring_put(&ring_st, &frame_st));

    TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
    TEST_ASSERT_EQUAL(0, frame_st.header_un.bit_st.id_u11);

    frame_st = make_frame(100u);
    TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    TEST_ASSERT_TRUE(can_frame_ring_is_full(&ring_st));
}

/* index_wrap:
 *      The free running indexes wrap at 0x10000 without losing frames or
 *      miscounting.
 */
TEST(can_frame_ring, index_wrap)
{
    can_frame_tst frame_st;

    ring_st.head_vu16 = 0xfffeu;
    ring_st.tail_vu16 = 0xfffeu;

    for (uint16_t i = 0u; i < RING_SIZE; i++)
    {
        frame_st = make_frame(i);
        TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    }

    TEST_ASSERT_TRUE(can_frame_ring_is_full(&ring_st));

    for (uint16_t i = 0u; i < RING_SIZE; i++)
    {
        TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
        TEST_ASSERT_EQUAL(i, frame_st.header_un.bit_st.id_u11);
    }

    TEST_ASSERT_TRUE(can_frame_ring_is_empty(&ring_st));
}

/* consumer_during_put:
 *      An interrupt that reads the ring while put is storing a frame sees
 *      nothing: the frame is published only once it is complete.
 */
TEST(can_frame_ring, consumer_during_put)
{
    can_frame_tst frame_st = make_frame(5u);

    can_frame_ring_preempt_hook = get_during_put;
    hook_result_b = true;

    TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    TEST_ASSERT_FALSE(hook_result_b);

    can_frame_ring_preempt_hook = NULL;

    TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
    TEST_ASSERT_EQUAL(5, frame_st.header_un.bit_st.id_u11);
}

/* producer_during_get:
 *      An interrupt that writes a full ring while get is copying a frame out
 *      is refused: the slot is freed only after the copy.
 */
TEST(can_frame_ring, producer_during_get)
{
    can_frame_tst frame_st;

    for (uint16_t i = 0u; i < RING_SIZE; i++)
    {
        frame_st = make_frame(i);
        TEST_ASSERT_TRUE(can_frame_ring_put(&ring_st, &frame_st));
    }

    can_frame_ring_preempt_hook = put_during_get;
    hook_result_b = true;

    TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
    TEST_ASSERT_FALSE(hook_result_b);
    TEST_ASSERT_EQUAL(0, frame_st.header_un.bit_st.id_u11);

    can_frame_ring_preempt_hook = NULL;

    TEST_ASSERT_TRUE(can_frame_ring_get(&ring_st, &frame_st));
    TEST_ASSERT_EQUAL(1, frame_st.header_un.bit_st.id_u11);
}

TEST_GROUP_RUNNER(can_frame_ring)
{
    RUN_TEST_CASE(can_frame_ring, init_invalid);
    RUN_TEST_CASE(can_frame_ring, empty);
    RUN_TEST_CASE(can_frame_ring, fifo_order);
    RUN_TEST_CASE(can_frame_ring, full);
    RUN_TEST_CASE(can_frame_ring, index_wrap);
    RUN_TEST_CASE(can_frame_ring, consumer_during_put);
    RUN_TEST_CASE(can_frame_ring, producer_during_get);
}
