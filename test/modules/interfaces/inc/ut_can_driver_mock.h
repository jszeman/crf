/**
 * @file ut_can_driver_mock.h
 *
 * @brief CAN driver for host tests, with fake mailboxes.
 *
 * It works like a real driver: send() writes a free mailbox while nothing
 * waits in the tx ring, otherwise it puts the frame into the ring. The test
 * plays the hardware:
 *
 *   - ut_can_driver_mock_transmit() sends the oldest busy mailbox on the bus
 *     (appends it to bus_ast) and runs the tx interrupt, which refills the
 *     mailbox from the tx ring.
 *   - ut_can_driver_mock_receive() runs the rx interrupt with a frame.
 */

#ifndef UT_CAN_DRIVER_MOCK_H
#define UT_CAN_DRIVER_MOCK_H

#include <stdint.h>
#include <stdbool.h>
#include "mod/crf_can_if.h"
#include "mod/crf_can_frame_ring.h"

#define UT_CAN_MOCK_MAILBOX_CNT         3u
#define UT_CAN_MOCK_RING_SIZE           4u
#define UT_CAN_MOCK_BUS_LOG_SIZE        32u

typedef struct ut_can_driver_mock_tst
{
    can_driver_tst              super;

    can_frame_tst               mailbox_ast[UT_CAN_MOCK_MAILBOX_CNT];
    bool                        mailbox_busy_ab[UT_CAN_MOCK_MAILBOX_CNT];
    uint16_t                    mailbox_seq_au16[UT_CAN_MOCK_MAILBOX_CNT]; // Fill order.
    uint16_t                    next_seq_u16;

    can_frame_ring_tst          tx_ring_st;
    can_frame_tst               tx_buffer_ast[UT_CAN_MOCK_RING_SIZE];
    can_frame_ring_tst          rx_ring_st;
    can_frame_tst               rx_buffer_ast[UT_CAN_MOCK_RING_SIZE];

    can_frame_tst               bus_ast[UT_CAN_MOCK_BUS_LOG_SIZE]; // Frames sent, in bus order.
    uint16_t                    bus_cnt_u16;

    uint16_t                    tx_drop_cnt_u16;
    uint16_t                    rx_drop_cnt_u16;
} ut_can_driver_mock_tst;

/** @brief Set up the mock with empty mailboxes and rings. */
void ut_can_driver_mock_init(ut_can_driver_mock_tst *self);

/**
 * @brief Send the oldest busy mailbox on the bus, then run the tx interrupt.
 *
 * @return false if no mailbox was busy.
 */
bool ut_can_driver_mock_transmit(ut_can_driver_mock_tst *self);

/** @brief Run the rx interrupt with a frame from the bus. */
void ut_can_driver_mock_receive(ut_can_driver_mock_tst *self, const can_frame_tst *frame_pst);

#endif
