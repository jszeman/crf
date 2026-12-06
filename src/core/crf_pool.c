/*
 * event_pool.c
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "crf.h"
#include <stdio.h>
#include "crf_atomic_ops.h"

#define CRF_POOL_TERMINATOR 0xffff

/* Preemption points for unit tests.
 *
 * A test build defines CRF_POOL_TEST_HOOKS and sets crf_pool_preempt_hook to
 * simulate an interrupt arriving at a numbered point inside a pool method.
 * In normal builds the points compile to nothing.
 */
#ifdef CRF_POOL_TEST_HOOKS
void (*crf_pool_preempt_hook)(crf_pool_tst *self, int point) = NULL;
#define CRF_POOL_PREEMPT(self, point) do { if (crf_pool_preempt_hook) crf_pool_preempt_hook((self), (point)); } while (0)
#else
#define CRF_POOL_PREEMPT(self, point) ((void)0)
#endif

/* The free list head
 *
 *      head packs two 16-bit fields into one word that is swapped as a whole:
 *      the offset of the first free block (low half) and a tag (high half)
 *      that changes on every successful new and gc.
 *
 *      The tag is what makes the compare and swap in crf_pool_new safe. Between
 *      reading the first free block's next offset and the swap, an interrupt
 *      may take that block, take its successor, and free the first one again.
 *      The offset is then the same as before, but its next block is now in
 *      use (the ABA problem). Without the tag the swap would succeed and
 *      install the stale next offset, handing out a block that is still in
 *      use. With the tag the swap fails and the loop rereads the list.
 *
 *      The tag only has to differ from the value the interrupted call read,
 *      so wrapping is harmless unless exactly 65536 changes happen inside one
 *      such window.
 *
 *      Both loops retry until they succeed: a failed swap means another
 *      context changed head, which is progress, so they cannot spin forever.
 */
#define CRF_POOL_HEAD(offset_u16, tag_u16) (((uint32_t)(tag_u16) << 16) | (uint16_t)(offset_u16))
#define CRF_POOL_HEAD_OFFSET(head_u32)     ((uint16_t)((head_u32) & 0xffffu))
#define CRF_POOL_HEAD_TAG(head_u32)        ((uint16_t)((head_u32) >> 16))

static void *crf_pool_new(crf_pool_tst *self)
{
    uint32_t head_u32;
    uint16_t offset_u16;
    uint16_t next_u16;

    assert(NULL != self);

    head_u32 = self->head;

    for (;;)
    {
        offset_u16 = CRF_POOL_HEAD_OFFSET(head_u32);

        if (CRF_POOL_TERMINATOR == offset_u16) return NULL;

        /* If an interrupt has already taken this block, this reads part of
         * its event instead of a free list link. That is harmless: head has
         * changed, so the swap below fails and the value is not used.
         */
        next_u16 = *((uint16_t *)(self->pool + offset_u16));

        CRF_POOL_PREEMPT(self, 0);

        // On failure the swap loads the current head into head_u32.
        if (atomic_compare_exchange_u32(&self->head, &head_u32,
                CRF_POOL_HEAD(next_u16, CRF_POOL_HEAD_TAG(head_u32) + 1)))
        {
            // The swap succeeded, so we own the block at offset_u16.
            return (crf_event_tst *)(self->pool + offset_u16);
        }
    }
}

static bool crf_pool_gc(crf_pool_tst *self, const crf_event_tst *e_pst)
{
    uint32_t head_u32;
    uint16_t offset_u16;

    assert(NULL != self);
    assert(NULL != e_pst);

    uint8_t *e_pu8 = (uint8_t *)e_pst;

    if ((e_pu8 < self->pool) || (e_pu8 >= (self->pool + self->esize * self->ecnt))) return false; // The event is not from this pool

    uint16_t *link_pu16 = (uint16_t *)e_pst;
    offset_u16 = (uint16_t)(e_pu8 - self->pool);

    head_u32 = self->head;

    for (;;)
    {
        // The block is not on the list yet, so nothing else reads this link.
        *link_pu16 = CRF_POOL_HEAD_OFFSET(head_u32);

        if (atomic_compare_exchange_u32(&self->head, &head_u32,
                CRF_POOL_HEAD(offset_u16, CRF_POOL_HEAD_TAG(head_u32) + 1)))
        {
            return true;
        }
    }
}

void crf_pool_init(crf_pool_tst *self, uint8_t *buff, uint16_t event_size, uint16_t event_count)
{
    assert(NULL != buff);
    assert(NULL != self);

    self->pool = buff;
    self->esize = event_size;
    self->ecnt = event_count;

    self->new = crf_pool_new;
    self->gc = crf_pool_gc;

    memset(self->pool, 0, (size_t)(self->esize * self->ecnt));

    self->head = CRF_POOL_HEAD(0, 0);

    /* Every block starts with the offset of the next free block, like
     * a linked list with indices. Pointers are not used here because
     * C11 is a bit fuzzy about the handling of atomic pointer types.
     * They work with GCC as of now but best not to press it. C17 modified
     * the wording for compare_exchange but let's make sure it works.
     */
    for (int i=0; i<event_count; i++)
    {
        uint16_t *p = (uint16_t *)(buff + event_size * i);
        *p = event_size * (i + 1);
    }

    uint16_t *p = (uint16_t *)(buff + event_size * (event_count - 1));
    *p = CRF_POOL_TERMINATOR;
}
