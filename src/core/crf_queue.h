/*
 * event_queue.h
 *
 *  Created on: 2019. jan. 26.
 *      Author: jszeman
 */

#ifndef INC_CQUEUE_H
#define INC_CQUEUE_H

#include <stdint.h>
#include <stdlib.h>
#include "crf_event.h"
#include "crf_atomic_ops.h"

/*
 * Thread safe multi-producer single consumer event queue
 * 
 * The application should only ever need to call the put method directly
 * to place events into the queue. Calling this function from interrupts
 * and other threads is safe.
 * All the other methods sould only be called from the main thread.
 */

typedef struct crf_queue_tst crf_queue_tst;

struct crf_queue_tst
{
    int32_t             (*put)(crf_queue_tst *self, const crf_event_tst *e_cpst);
    int32_t             (*put_left)(crf_queue_tst *self, const crf_event_tst *e_cpst);
    const crf_event_tst*    (*get)(crf_queue_tst *self);
    const crf_event_tst*    (*get_right)(crf_queue_tst *self);

    const crf_event_tst **events;
    uint16_t            max;
    atomic_uint16_t     head;
    atomic_uint16_t     tail;
    uint16_t            mask;
    uint32_t            fault_cnt;
};

int32_t                 crf_queue_init(crf_queue_tst *self, const crf_event_tst **events, uint16_t max_event_count);

#endif /* INC_CQUEUE_H */
