#include <stdint.h>
#include <stdbool.h>

#include "crf_event.h"
#include "crf_pool.h"
#include "crf_queue.h"
#include "crf_hsm.h"
#include "crf.h"
#include <assert.h>
#include <stdio.h>

static void* new_event(crf_tst *self, const crf_signal_tst *sig)
{
    uint32_t size = sig->size;

    if (NULL == self->pool_ast) return NULL;

    for(uint32_t i=0; i<self->pool_cnt_u16; i++)
    {
        crf_pool_tst *pool = self->pool_ast+i;

        if (NULL == pool) return NULL;

        if (pool->esize >= size)
        {
            crf_event_tst* e = pool->new(pool);
            if (NULL != e)
            {
                e->gc_info = (crf_gc_info_tst){.pool_id = i+1, .ref_cnt = 0};
                e->sig = sig;
                return e;
            }
        }
    }

    return NULL;
}

/* Reference counting
 *
 *      ref_cnt counts the holders of an event: every queue it sits in, plus
 *      step while the event is being dispatched. A new event starts at 0, so
 *      the code that created it is its only holder, without being counted.
 *
 *      gc frees an event only when nothing holds it. post and emit call it
 *      after sending, so a new event that no queue accepted (all receivers
 *      full, or no receivers at all) goes back to its pool instead of
 *      leaking. emit holds the event while the send function posts it, and
 *      step holds it while it is dispatched, so a failed post inside them
 *      does not free it under the caller: only the outermost gc decides.
 *
 *      A new event posted more than once outside a send function is not
 *      protected: if the first CRF_POST fails, it frees the event. Send it
 *      with CRF_EMIT instead, from a send function that does the posting.
 *
 *      This relies on a sender not touching an event after sending it, and
 *      on step being the only consumer (bare metal: one main loop, with
 *      interrupts that only post).
 */
static void gc(crf_tst *self, const crf_event_tst* e_pst)
{
    if (NULL == self->pool_ast) return;

    if (0 == e_pst->gc_info.pool_id) return; // Constant (not dinamycally allocated) event.

    assert(CRF_EVENT_FREED != e_pst->gc_info.ref_cnt); // Freed twice.

    if (CRF_EVENT_FREED == e_pst->gc_info.ref_cnt) return; // Already back in its pool.

    if (0 != e_pst->gc_info.ref_cnt) return; // Still queued somewhere, or being dispatched.

    // Mark it before it goes on the free list: once it is there, an
    // interrupt may take it, and new_event resets the mark.
    ((crf_event_tst *)e_pst)->gc_info.ref_cnt = CRF_EVENT_FREED;

    if (!self->pool_ast[e_pst->gc_info.pool_id - 1].gc(self->pool_ast+(e_pst->gc_info.pool_id - 1), e_pst))
    {
        // Not a block of that pool (a copy of a pool event): nothing freed.
        ((crf_event_tst *)e_pst)->gc_info.ref_cnt = 0;
    }

    return;
}

/*
 * TODO: implement publish/subscribe method as a fallback, when the application
 * does'n provide a send function for a state macine
 */
static void publish(crf_tst *self, const crf_event_tst* e)
{
    (void)self;
    (void)e;
}

static void post(crf_tst *self, crf_event_tst* e, crf_queue_tst *q)
{
    q->put(q, e);

    gc(self, e); // Frees a new event the queue did not accept.
}

/* post_left
 *      Put the event in front of the queue, so it is the next one the
 *      state machine gets. Main thread only, like put_left.
 */
static void post_left(crf_tst *self, crf_event_tst* e, crf_queue_tst *q)
{
    q->put_left(q, e);

    gc(self, e); // Frees a new event the queue did not accept.
}

static void emit(crf_tst *self, crf_hsm_tst *hsm_pst, const crf_event_tst* e)
{
    // Hold the event while send distributes it. A send function posts it
    // with CRF_POST, and post runs gc: without the hold, a failed post
    // would free a new event while send still uses it (posting it to the
    // next queue), and the gc below would free it a second time.
    crf_event_ref_cnt_inc(e);

    hsm_pst->send(hsm_pst, e);

    crf_event_ref_cnt_dec(e);

    gc(self, e); // Frees a new event no receiver accepted.
}

/* send_unhandled
 *      Called by a send function for a signal it has no branch for: the
 *      module emits something the application does not route yet. Does
 *      nothing by default; point it at a log or a breakpoint while
 *      debugging. The module tests make it fail the test.
 */
static void send_unhandled(crf_tst *self, crf_hsm_tst *hsm_pst, const crf_event_tst* e)
{
    (void)self;
    (void)hsm_pst;
    (void)e;
}

static bool step(crf_tst *self)
{
    crf_event_tst *e_pst = NULL;
    crf_hsm_tst **hsm_ppst;
    crf_hsm_tst *hsm_pst;
    bool event_found_b = false;

    for (hsm_ppst = self->chsm_ap; *hsm_ppst; hsm_ppst++)
    {
        for(hsm_pst = *hsm_ppst; hsm_pst; hsm_pst = hsm_pst->next)
        {     
            e_pst = (crf_event_tst *)hsm_pst->event_q_st.get(&hsm_pst->event_q_st);
            if (e_pst)
            {
                event_found_b = true;

                // Hold the event while it is dispatched, so a handler that
                // forwards it and fails cannot free it.
                crf_event_ref_cnt_inc(e_pst);

                hsm_pst->state_handler_pft(hsm_pst, e_pst);

                crf_event_ref_cnt_dec(e_pst);

                gc(self, e_pst);
            }
        }
    }

    return event_found_b;
}

bool crf_init(crf_tst *self , crf_hsm_tst **chsm_ap, crf_pool_tst *pool_ast, uint16_t pool_cnt)
{
    if (NULL == self) return false;

    self->new_event = new_event;
    self->publish = publish;
    self->post = post;
    self->post_left = post_left;
    self->emit = emit;
    self->step = step;
    self->gc = gc;
    self->send_unhandled = send_unhandled;

    if (NULL == chsm_ap) return false;

    if (pool_cnt > CRF_EVENT_POOL_ID_MAX) return false; // pool_id would not fit gc_info.

    self->chsm_ap = chsm_ap;
    self->pool_ast = pool_ast;
    self->pool_cnt_u16 = pool_cnt;

    return true;
}
