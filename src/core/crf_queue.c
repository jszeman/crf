/*
 * event_queue.c
 *
 *  Created on: 2019. jan. 26.
 *      Author: jszeman
 */

#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include "crf_event.h"
#include "crf_queue.h"
#include "crf_atomic_ops.h"

/* Preemption points for unit tests.
 *
 * A test build defines CRF_QUEUE_TEST_HOOKS and sets crf_queue_preempt_hook to
 * simulate an interrupt arriving at a numbered point inside a queue method.
 * In normal builds the points compile to nothing.
 */
#ifdef CRF_QUEUE_TEST_HOOKS
void (*crf_queue_preempt_hook)(crf_queue_tst *self, int point) = NULL;
#define CRF_QUEUE_PREEMPT(self, point) do { if (crf_queue_preempt_hook) crf_queue_preempt_hook((self), (point)); } while (0)
#else
#define CRF_QUEUE_PREEMPT(self, point) ((void)0)
#endif


/* Thread safety analysis:
 *
 * 1.
 * Interrupt here will not cause any problem. If no space left, it will
 * simply restore the state the previous line left. If there is more space
 * left then self->head will be increased by one, but this won't affect the
 * rest of the code in this function.
 *
 * 2.
 * Only crf_queue_put should be called from interrupt and this function will
 * not modify self->tail and self->max so this line only depends on the result
 * of the fetch operation.
 *
 * 3.
 * If an interrupt happens here it will fail since at this point we know that
 * there is no more space in the queue. This means self->head will not be
 * changed.
 *
 * 4.
 * The function is about to return, so an interrupt here will not cause any
 * problem.
 *
 * 5.
 * Same as 1.
 */

static int32_t crf_queue_put(crf_queue_tst *self, const crf_event_tst *e)
{
    uint16_t head;

    assert(NULL != self);

    if (0 == self->max) return -1;

    head = atomic_fetch_add_u16(&self->head, 1);

    // 1.

    /* The cast matters: without it both operands are promoted to int on
     * 32-bit targets, and the difference goes negative whenever tail is
     * numerically above head (after head wraps forward, or put_left wraps
     * tail backward), so a full queue would look like it has room.
     */
    if ((uint16_t)(head - self->tail) >= self->max)  // 2.
    {
        // 3.
        self->head = head;
        // 4.

        self->fault_cnt++;

        return -1;
    }

    crf_event_ref_cnt_inc(e);

    // 5.
    self->events[head & self->mask] = e;

    return 0;
}

static int32_t crf_queue_put_left(crf_queue_tst *self, const crf_event_tst *e_pst)
{
    assert(NULL != self);

    if (0 == self->max) return -1;

    /* Main thread only, but an interrupt may call put at any point.
     *
     * When one slot is free, it is both the next slot at the head end and
     * the one in front of tail, so put and put_left compete for it. Claim it
     * first by moving tail, then check for space: an interrupt that comes
     * after the claim sees the queue as full, and one that came before it
     * has already advanced head, so the check below fails and the claim is
     * undone. Only tail is written here and put only reads it, so even a
     * non-atomic tail-- is safe: an interrupt between its read and write
     * sees the old tail, the same as interrupting before the claim.
     */

    CRF_QUEUE_PREEMPT(self, 0);

    self->tail--;

    CRF_QUEUE_PREEMPT(self, 1);

    if ((uint16_t)(self->head - self->tail) > self->max)
    {
        self->tail++;
        self->fault_cnt++;

        return -1;
    }

    CRF_QUEUE_PREEMPT(self, 2);

    crf_event_ref_cnt_inc(e_pst);

    self->events[self->tail & self->mask] = e_pst;

    return 0;
}

static const crf_event_tst *crf_queue_get(crf_queue_tst *self)
{
    const crf_event_tst *e;

    assert(NULL != self);

    if (0 == self->max) return NULL;

    if (self->head == self->tail)
    {
        return NULL;
    }

    e = self->events[self->tail & self->mask];
    self->tail++;

    crf_event_ref_cnt_dec(e);
    return e;
}

static const crf_event_tst *crf_queue_get_right(crf_queue_tst *self)
{
    const crf_event_tst *e;

    assert(NULL != self);

    if (0 == self->max) return NULL;

    if (self->head == self->tail)
    {
        return NULL;
    }

    self->head--;
    e = self->events[self->head & self->mask];

    crf_event_ref_cnt_dec(e);
    return e;
}

int32_t crf_queue_init(crf_queue_tst *self, const crf_event_tst **events, uint16_t max_event_count)
{
    assert(NULL != self);
    assert(NULL != events);

    self->events = events;
    self->max = max_event_count;
    self->head = 0;
    self->tail = 0;
    self->mask = max_event_count-1;

    self->fault_cnt = 0;

    self->put = crf_queue_put;
    self->put_left = crf_queue_put_left;
    self->get = crf_queue_get;
    self->get_right = crf_queue_get_right;

#if 0 // just to test orthogonality
    self->put_left = crf_queue_put;
    self->put = crf_queue_put_left;
    self->get_right = crf_queue_get;
    self->get = crf_queue_get_right;
#endif

    return 0;
}
