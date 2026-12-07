/**
 * @file ut_can_driver_mock.c
 *
 * @brief CAN driver for host tests, with fake mailboxes.
 */

#include <stddef.h>
#include <string.h>
#include <assert.h>
#include "ut_can_driver_mock.h"

static bool ut_can_driver_mock_send(can_driver_tst *self, const can_frame_tst *frame_pst);
static bool ut_can_driver_mock_is_empty(can_driver_tst *self);
static bool ut_can_driver_mock_read(can_driver_tst *self, can_frame_tst *frame_pst);
static bool ut_can_driver_mock_fill_mailbox(ut_can_driver_mock_tst *self,
                                             const can_frame_tst *frame_pst);
static void ut_can_driver_mock_tx_isr(ut_can_driver_mock_tst *self, uint16_t mailbox_u16);

void ut_can_driver_mock_init(ut_can_driver_mock_tst *self)
{
    bool ok_b = false;

    assert(NULL != self);

    memset(self, 0, sizeof(*self));

    self->super.send     = ut_can_driver_mock_send;
    self->super.is_empty = ut_can_driver_mock_is_empty;
    self->super.read     = ut_can_driver_mock_read;

    ok_b = can_frame_ring_init(&self->tx_ring_st, self->tx_buffer_ast, UT_CAN_MOCK_RING_SIZE);
    assert(ok_b);

    ok_b = can_frame_ring_init(&self->rx_ring_st, self->rx_buffer_ast, UT_CAN_MOCK_RING_SIZE);
    assert(ok_b);

    (void)ok_b;
}

bool ut_can_driver_mock_transmit(ut_can_driver_mock_tst *self)
{
    uint16_t    oldest_u16 = UT_CAN_MOCK_MAILBOX_CNT;

    assert(NULL != self);

    for (uint16_t i = 0u; i < UT_CAN_MOCK_MAILBOX_CNT; i++)
    {
        if (!self->mailbox_busy_ab[i]) continue;

        if ((UT_CAN_MOCK_MAILBOX_CNT == oldest_u16)
            || ((int16_t)(self->mailbox_seq_au16[i] - self->mailbox_seq_au16[oldest_u16]) < 0))
        {
            oldest_u16 = i;
        }
    }

    if (UT_CAN_MOCK_MAILBOX_CNT == oldest_u16) return false;

    if (UT_CAN_MOCK_BUS_LOG_SIZE > self->bus_cnt_u16)
    {
        self->bus_ast[self->bus_cnt_u16] = self->mailbox_ast[oldest_u16];
        self->bus_cnt_u16++;
    }

    self->mailbox_busy_ab[oldest_u16] = false;

    ut_can_driver_mock_tx_isr(self, oldest_u16);

    return true;
}

void ut_can_driver_mock_receive(ut_can_driver_mock_tst *self, const can_frame_tst *frame_pst)
{
    assert(NULL != self);
    assert(NULL != frame_pst);

    // This is the rx interrupt.
    if (!can_frame_ring_put(&self->rx_ring_st, frame_pst))
    {
        self->rx_drop_cnt_u16++;
    }
}

static bool ut_can_driver_mock_send(can_driver_tst *self, const can_frame_tst *frame_pst)
{
    // super is the first member, so self points to the whole mock.
    ut_can_driver_mock_tst *mock_pst = (ut_can_driver_mock_tst *)self;
    bool                    sent_b   = false;

    assert(NULL != self);
    assert(NULL != frame_pst);

    // A real driver disables the tx interrupt here.

    if (can_frame_ring_is_empty(&mock_pst->tx_ring_st))
    {
        sent_b = ut_can_driver_mock_fill_mailbox(mock_pst, frame_pst);
    }

    if (!sent_b)
    {
        sent_b = can_frame_ring_put(&mock_pst->tx_ring_st, frame_pst);
    }

    // A real driver enables the tx interrupt here.

    if (!sent_b)
    {
        mock_pst->tx_drop_cnt_u16++;
    }

    return sent_b;
}

static bool ut_can_driver_mock_is_empty(can_driver_tst *self)
{
    // super is the first member, so self points to the whole mock.
    ut_can_driver_mock_tst *mock_pst = (ut_can_driver_mock_tst *)self;

    assert(NULL != self);

    return can_frame_ring_is_empty(&mock_pst->rx_ring_st);
}

static bool ut_can_driver_mock_read(can_driver_tst *self, can_frame_tst *frame_pst)
{
    // super is the first member, so self points to the whole mock.
    ut_can_driver_mock_tst *mock_pst = (ut_can_driver_mock_tst *)self;

    assert(NULL != self);
    assert(NULL != frame_pst);

    return can_frame_ring_get(&mock_pst->rx_ring_st, frame_pst);
}

/** @brief Copy a frame into a free mailbox. Returns false if all are busy. */
static bool ut_can_driver_mock_fill_mailbox(ut_can_driver_mock_tst *self,
                                             const can_frame_tst *frame_pst)
{
    for (uint16_t i = 0u; i < UT_CAN_MOCK_MAILBOX_CNT; i++)
    {
        if (self->mailbox_busy_ab[i]) continue;

        self->mailbox_ast[i]      = *frame_pst;
        self->mailbox_seq_au16[i] = self->next_seq_u16;
        self->mailbox_busy_ab[i]  = true;
        self->next_seq_u16++;

        return true;
    }

    return false;
}

/** @brief The tx interrupt: a mailbox became free, refill it from the tx ring. */
static void ut_can_driver_mock_tx_isr(ut_can_driver_mock_tst *self, uint16_t mailbox_u16)
{
    can_frame_tst frame_st;

    assert(UT_CAN_MOCK_MAILBOX_CNT > mailbox_u16);

    (void)mailbox_u16;

    if (can_frame_ring_get(&self->tx_ring_st, &frame_st))
    {
        bool filled_b = ut_can_driver_mock_fill_mailbox(self, &frame_st);

        assert(filled_b); // A mailbox has just become free.

        (void)filled_b;
    }
}
