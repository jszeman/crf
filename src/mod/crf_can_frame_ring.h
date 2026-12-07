/**
 * @file crf_can_frame_ring.h
 *
 * @brief Ring buffer of CAN frames, for one producer and one consumer.
 *
 * CAN drivers use one ring for received frames (filled by the rx interrupt,
 * emptied by the main loop) and one for frames waiting for a free mailbox
 * (filled by the main loop, emptied by the tx interrupt).
 *
 * The producer only writes head, the consumer only writes tail, and each
 * stores the frame before it moves its index, through volatile accesses. So
 * the two sides need no lock, as long as each side is a single context: one
 * interrupt, or the main loop. On a multi-core target this is not enough.
 *
 * The ring stores frames by value, so it never holds events: an interrupt
 * that uses it never touches reference counts.
 */

#ifndef CRF_CAN_FRAME_RING_H
#define CRF_CAN_FRAME_RING_H

#include <stdint.h>
#include <stdbool.h>
#include "mod/crf_can_if.h"

/** Largest supported number of frames in a ring. */
#define CAN_FRAME_RING_SIZE_MAX         0x8000u

typedef struct can_frame_ring_tst
{
    volatile can_frame_tst      *buffer_pvst;   // Frame storage, size_u16 elements.
    uint16_t                    mask_u16;       // size_u16 - 1.
    volatile uint16_t           head_vu16;      // Next slot to write. Producer only.
    volatile uint16_t           tail_vu16;      // Next slot to read. Consumer only.
} can_frame_ring_tst;

/**
 * @brief Set up an empty ring on a buffer.
 *
 * @param self          The ring.
 * @param buffer_ast    Storage for the frames. It must live as long as the ring.
 * @param size_u16      Number of frames in the buffer: a power of 2, at most
 *                      CAN_FRAME_RING_SIZE_MAX.
 * @return              false if a parameter is invalid; the ring is unusable then.
 */
bool can_frame_ring_init(can_frame_ring_tst *self, can_frame_tst *buffer_ast, uint16_t size_u16);

/**
 * @brief Copy a frame into the ring. Producer side.
 *
 * @return false if the ring is full; the frame is not stored then.
 */
bool can_frame_ring_put(can_frame_ring_tst *self, const can_frame_tst *frame_pst);

/**
 * @brief Copy the oldest frame out of the ring and remove it. Consumer side.
 *
 * @return false if the ring is empty; frame_pst is not written then.
 */
bool can_frame_ring_get(can_frame_ring_tst *self, can_frame_tst *frame_pst);

/** @brief Returns true if the ring holds no frame. */
bool can_frame_ring_is_empty(const can_frame_ring_tst *self);

/** @brief Returns true if the ring has no free slot. */
bool can_frame_ring_is_full(const can_frame_ring_tst *self);

#endif
