/*
 * hsm.c
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */
#include <assert.h>
#include "crf_event.h"
#include "crf_hsm.h"
#include <stdlib.h>


CRF_HSM_SIGNALS(CRF_SIGNAL_DEFINE)

const crf_event_tst crf_hsm_init_event_st = {.sig=CRF_SIG_INIT, .gc_info={0}};
const crf_event_tst crf_hsm_none_event_st = {.sig=CRF_SIG_NONE, .gc_info={0}};

static void send(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    (void)self;
    (void)e_pst;
}

void crf_hsm_ctor(crf_hsm_tst *self, crf_hsm_state_tpft init_state_pft, const crf_event_tst **events, uint16_t event_q_len, uint16_t defer_q_len)
{
    assert(NULL != self);
    assert(NULL != init_state_pft);

    self->send = send;
    self->next = NULL;
    self->state_handler_pft = init_state_pft;
    crf_queue_init(&self->event_q_st, events, event_q_len);
    crf_queue_init(&self->defer_q_st, events+event_q_len, defer_q_len);
}

void crf_hsm_init(crf_hsm_tst *self)
{
    assert(NULL != self);

    crf_hsm_dispatch(self, &crf_hsm_init_event_st);
}


void crf_hsm_defer(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    self->defer_q_st.put(&self->defer_q_st, (crf_event_tst *)e_pst);
}

/* crf_hsm_recall
 *      Move every deferred event to the front of the event queue, keeping
 *      the order they were deferred in.
 *
 *      All or nothing: if the event queue does not have room for all of
 *      them, nothing is moved and they stay deferred until the next recall.
 *      Moving only some of them would put newer events ahead of older ones,
 *      because recall takes them newest first.
 *
 *      The room is checked up front, but an interrupt may still put events
 *      into the event queue while the recall runs. If that makes a put_left
 *      fail, the events already moved are taken back from the front of the
 *      event queue (only this thread uses that end) and returned to the
 *      defer queue in their original order.
 */
void crf_hsm_recall(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    crf_queue_tst           *event_q_pst;
    crf_queue_tst           *defer_q_pst;
    const crf_event_tst *ev_pst;
    uint16_t            deferred_u16;
    uint16_t            free_u16;
    uint16_t            moved_u16 = 0;

    (void)e_pst;

    assert(NULL != self);

    event_q_pst = &self->event_q_st;
    defer_q_pst = &self->defer_q_st;

    deferred_u16 = (uint16_t)(defer_q_pst->head - defer_q_pst->tail);
    free_u16 = (uint16_t)(event_q_pst->max - (uint16_t)(event_q_pst->head - event_q_pst->tail));

    if (free_u16 < deferred_u16) return;

    while ((ev_pst = defer_q_pst->get_right(defer_q_pst)))
    {
        if (0 != event_q_pst->put_left(event_q_pst, ev_pst))
        {
            // An interrupt took the room: undo
            defer_q_pst->put(defer_q_pst, ev_pst);

            while (moved_u16--)
            {
                defer_q_pst->put(defer_q_pst, event_q_pst->get(event_q_pst));
            }

            return;
        }

        moved_u16++;
    }
}

void crf_hsm_dispatch(crf_hsm_tst *self, const crf_event_tst  *e_pst)
{
    assert(NULL != self);
    assert(NULL != e_pst);

    self->state_handler_pft(self, e_pst);
}
