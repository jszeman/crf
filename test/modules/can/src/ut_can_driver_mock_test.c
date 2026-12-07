/**
 * @file ut_can_driver_mock_test.c
 *
 * @brief Tests of the CAN driver mock: mailboxes first, then the tx ring.
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "ut_can_driver_mock.h"

TEST_GROUP(can_driver_mock);

static ut_can_driver_mock_tst   mock_st;
static can_driver_tst           *drv_pst = &mock_st.super;

/** @brief A frame whose identifier is n. */
static can_frame_tst make_frame(uint16_t n_u16)
{
    can_frame_tst frame_st;

    memset(&frame_st, 0, sizeof(frame_st));
    frame_st.header_un.bit_st.id_u11 = n_u16;

    return frame_st;
}

/** @brief Send frames with identifiers first..last. */
static void send_frames(uint16_t first_u16, uint16_t last_u16)
{
    for (uint16_t i = first_u16; i <= last_u16; i++)
    {
        can_frame_tst frame_st = make_frame(i);

        TEST_ASSERT_TRUE(drv_pst->send(drv_pst, &frame_st));
    }
}

TEST_SETUP(can_driver_mock)
{
    ut_can_driver_mock_init(&mock_st);
}

TEST_TEAR_DOWN(can_driver_mock)
{
}

/* send_to_mailbox:
 *      With free mailboxes a frame goes straight to one, not to the ring.
 */
TEST(can_driver_mock, send_to_mailbox)
{
    send_frames(1u, 1u);

    TEST_ASSERT_TRUE(mock_st.mailbox_busy_ab[0]);
    TEST_ASSERT_TRUE(can_frame_ring_is_empty(&mock_st.tx_ring_st));

    TEST_ASSERT_TRUE(ut_can_driver_mock_transmit(&mock_st));
    TEST_ASSERT_EQUAL(1, mock_st.bus_cnt_u16);
    TEST_ASSERT_EQUAL(1, mock_st.bus_ast[0].header_un.bit_st.id_u11);
    TEST_ASSERT_FALSE(ut_can_driver_mock_transmit(&mock_st));
}

/* send_to_ring_in_order:
 *      With all mailboxes busy frames wait in the ring, and every frame
 *      reaches the bus in the order it was sent.
 */
TEST(can_driver_mock, send_to_ring_in_order)
{
    send_frames(1u, UT_CAN_MOCK_MAILBOX_CNT + UT_CAN_MOCK_RING_SIZE);

    TEST_ASSERT_TRUE(can_frame_ring_is_full(&mock_st.tx_ring_st));

    while (ut_can_driver_mock_transmit(&mock_st))
    {
    }

    TEST_ASSERT_EQUAL(UT_CAN_MOCK_MAILBOX_CNT + UT_CAN_MOCK_RING_SIZE, mock_st.bus_cnt_u16);

    for (uint16_t i = 0u; i < mock_st.bus_cnt_u16; i++)
    {
        TEST_ASSERT_EQUAL(i + 1u, mock_st.bus_ast[i].header_un.bit_st.id_u11);
    }
}

/* send_keeps_order_with_backlog:
 *      A frame sent while older ones wait in the ring goes behind them, even
 *      when a mailbox is free at that moment.
 */
TEST(can_driver_mock, send_keeps_order_with_backlog)
{
    send_frames(1u, UT_CAN_MOCK_MAILBOX_CNT + 1u); // One frame waits in the ring.

    // Free a mailbox without running the tx interrupt, as if it were late.
    mock_st.mailbox_busy_ab[0] = false;

    send_frames(UT_CAN_MOCK_MAILBOX_CNT + 2u, UT_CAN_MOCK_MAILBOX_CNT + 2u);

    TEST_ASSERT_FALSE(mock_st.mailbox_busy_ab[0]);
    TEST_ASSERT_FALSE(can_frame_ring_is_empty(&mock_st.tx_ring_st));
}

/* send_ring_full:
 *      With mailboxes and ring full, send fails and counts the drop.
 */
TEST(can_driver_mock, send_ring_full)
{
    can_frame_tst frame_st = make_frame(100u);

    send_frames(1u, UT_CAN_MOCK_MAILBOX_CNT + UT_CAN_MOCK_RING_SIZE);

    TEST_ASSERT_FALSE(drv_pst->send(drv_pst, &frame_st));
    TEST_ASSERT_EQUAL(1, mock_st.tx_drop_cnt_u16);
}

/* receive_and_read:
 *      Received frames are read in order, and is_empty tells when there are
 *      none left.
 */
TEST(can_driver_mock, receive_and_read)
{
    can_frame_tst frame_st;

    TEST_ASSERT_TRUE(drv_pst->is_empty(drv_pst));

    frame_st = make_frame(10u);
    ut_can_driver_mock_receive(&mock_st, &frame_st);
    frame_st = make_frame(11u);
    ut_can_driver_mock_receive(&mock_st, &frame_st);

    TEST_ASSERT_FALSE(drv_pst->is_empty(drv_pst));
    TEST_ASSERT_TRUE(drv_pst->read(drv_pst, &frame_st));
    TEST_ASSERT_EQUAL(10, frame_st.header_un.bit_st.id_u11);
    TEST_ASSERT_TRUE(drv_pst->read(drv_pst, &frame_st));
    TEST_ASSERT_EQUAL(11, frame_st.header_un.bit_st.id_u11);

    TEST_ASSERT_TRUE(drv_pst->is_empty(drv_pst));
    TEST_ASSERT_FALSE(drv_pst->read(drv_pst, &frame_st));
}

/* receive_overflow:
 *      A full rx ring drops new frames and counts them; the old ones stay.
 */
TEST(can_driver_mock, receive_overflow)
{
    can_frame_tst frame_st;

    for (uint16_t i = 0u; i <= UT_CAN_MOCK_RING_SIZE; i++)
    {
        frame_st = make_frame(i);
        ut_can_driver_mock_receive(&mock_st, &frame_st);
    }

    TEST_ASSERT_EQUAL(1, mock_st.rx_drop_cnt_u16);

    TEST_ASSERT_TRUE(drv_pst->read(drv_pst, &frame_st));
    TEST_ASSERT_EQUAL(0, frame_st.header_un.bit_st.id_u11);
}

TEST_GROUP_RUNNER(can_driver_mock)
{
    RUN_TEST_CASE(can_driver_mock, send_to_mailbox);
    RUN_TEST_CASE(can_driver_mock, send_to_ring_in_order);
    RUN_TEST_CASE(can_driver_mock, send_keeps_order_with_backlog);
    RUN_TEST_CASE(can_driver_mock, send_ring_full);
    RUN_TEST_CASE(can_driver_mock, receive_and_read);
    RUN_TEST_CASE(can_driver_mock, receive_overflow);
}
