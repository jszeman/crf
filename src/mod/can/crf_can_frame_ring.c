/**
 * @file crf_can_frame_ring.c
 *
 * @brief Ring buffer of CAN frames, for one producer and one consumer.
 */

#include <stddef.h>
#include <assert.h>
#include "mod/crf_can_frame_ring.h"

/* Test builds define CRF_CAN_FRAME_RING_TEST_HOOKS and set the hook to
 * simulate an interrupt between storing a frame and moving the index.
 */
#ifdef CRF_CAN_FRAME_RING_TEST_HOOKS
void (*can_frame_ring_preempt_hook)(can_frame_ring_tst *self) = NULL;
#define CAN_FRAME_RING_PREEMPT(self) \
    do { if (NULL != can_frame_ring_preempt_hook) { can_frame_ring_preempt_hook(self); } } while (0)
#else
#define CAN_FRAME_RING_PREEMPT(self) ((void)0)
#endif

static uint16_t can_frame_ring_count(const can_frame_ring_tst *self);

bool can_frame_ring_init(can_frame_ring_tst *self, can_frame_tst *buffer_ast, uint16_t size_u16)
{
    if (NULL == self) return false;

    self->buffer_pvst = NULL;
    self->mask_u16    = 0u;
    self->head_vu16   = 0u;
    self->tail_vu16   = 0u;

    if (NULL == buffer_ast) return false;

    if ((0u == size_u16) || (CAN_FRAME_RING_SIZE_MAX < size_u16)) return false;

    if (0u != (size_u16 & (size_u16 - 1u))) return false; // Not a power of 2.

    self->buffer_pvst = buffer_ast;
    self->mask_u16    = (uint16_t)(size_u16 - 1u); // 0..0x7fff: size_u16 is 1..0x8000.

    return true;
}

bool can_frame_ring_put(can_frame_ring_tst *self, const can_frame_tst *frame_pst)
{
    uint16_t head_u16;

    assert(NULL != self);
    assert(NULL != frame_pst);

    if (can_frame_ring_is_full(self)) return false;

    head_u16 = self->head_vu16;

    // The frame must be complete before the consumer can see the new head.
    self->buffer_pvst[head_u16 & self->mask_u16] = *frame_pst;

    CAN_FRAME_RING_PREEMPT(self);

    self->head_vu16 = (uint16_t)(head_u16 + 1u); // Wraps at 0x10000 on purpose.

    return true;
}

bool can_frame_ring_get(can_frame_ring_tst *self, can_frame_tst *frame_pst)
{
    uint16_t tail_u16;

    assert(NULL != self);
    assert(NULL != frame_pst);

    if (can_frame_ring_is_empty(self)) return false;

    tail_u16 = self->tail_vu16;

    // Copy the frame out before the producer can reuse its slot.
    *frame_pst = self->buffer_pvst[tail_u16 & self->mask_u16];

    CAN_FRAME_RING_PREEMPT(self);

    self->tail_vu16 = (uint16_t)(tail_u16 + 1u); // Wraps at 0x10000 on purpose.

    return true;
}

bool can_frame_ring_is_empty(const can_frame_ring_tst *self)
{
    assert(NULL != self);

    return (0u == can_frame_ring_count(self));
}

bool can_frame_ring_is_full(const can_frame_ring_tst *self)
{
    assert(NULL != self);

    // An uninitialized ring (mask 0, no buffer) reports full, so put fails.
    if (NULL == self->buffer_pvst) return true;

    return (can_frame_ring_count(self) > self->mask_u16);
}

/**
 * @brief Number of frames in the ring.
 *
 * head and tail run freely and wrap at 0x10000. The difference is taken in
 * 16 bits, so it stays correct across the wrap.
 */
static uint16_t can_frame_ring_count(const can_frame_ring_tst *self)
{
    return (uint16_t)(self->head_vu16 - self->tail_vu16); // 0..size: the ring never holds more.
}
