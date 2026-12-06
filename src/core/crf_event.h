#ifndef INC_CEVENT_H_
#define INC_CEVENT_H_

#include <stdint.h>
#include <assert.h>

/** cevent - Base class for events
 *
 * Fields:
 *      sig:        Event signal.
 *      gc_info:    Used internally by CRF to keep track of the reference count
 *                  on the event, and also to identify the event pool that
 *                  handles the physical memory used by the event.
 */

/** Signals
 *
 *      A signal is the address of a small const object, so the linker makes
 *      every signal unique: modules can define their signals independently,
 *      without a central list of signal numbers.
 *
 *      Declare a module's signals in its header with one list, after the
 *      event types they use:
 *
 *          #define LM73_SIGNALS(X) \
 *              X(SIG_LM73_TEMP,    lm73_temp_tst) \
 *              X(SIG_LM73_READ,    crf_event_tst)
 *
 *          LM73_SIGNALS(CRF_SIGNAL_DECLARE)
 *
 *      and define them in exactly one of its source files:
 *
 *          LM73_SIGNALS(CRF_SIGNAL_DEFINE)
 *
 *      Compare signals with == (e_pst->sig == SIG_LM73_TEMP). They are not
 *      integer constants, so they cannot be switch cases, and their values
 *      change from build to build: log them by name (CRF_SIGNAL_NAMES), never
 *      by value.
 *
 * Fields:
 *      self:   Points to the signal itself. This makes the contents of every
 *              signal object unique, so a toolchain that merges identical
 *              read-only data (-fmerge-all-constants, identical data folding)
 *              cannot give two signals the same address.
 *      size:   Size of the event type, used to allocate events (CRF_NEW).
 *      name:   The signal's name, when CRF_SIGNAL_NAMES is defined.
 */
typedef struct crf_signal_tst crf_signal_tst;

struct crf_signal_tst
{
    const crf_signal_tst    *self;
    uint16_t                size;
#ifdef CRF_SIGNAL_NAMES
    const char              *name;
#endif
};

#ifdef CRF_SIGNAL_NAMES
#define CRF_SIGNAL_NAME_INIT(sig) , .name = #sig
#else
#define CRF_SIGNAL_NAME_INIT(sig)
#endif

/* The signal is an array of one, so its name decays to a const crf_signal_tst *. */
#define CRF_SIGNAL_DECLARE(sig, type) \
    extern const crf_signal_tst sig[1]; \
    typedef type sig##_type;

#define CRF_SIGNAL_DEFINE(sig, type) \
    const crf_signal_tst sig[1] = {{ .self = sig, .size = sizeof(type) CRF_SIGNAL_NAME_INIT(sig) }};

/* Event type of a signal */
#define CRF_TYPEOF(sig) sig##_type

typedef struct crf_gc_info_tst
{
    uint16_t        ref_cnt: 12;
    uint16_t        pool_id: 4;
} crf_gc_info_tst;

#define CRF_EVENT_INVALID_POOL 0

/* Largest pool_id: 1..15 fit the 4-bit field, 0 marks an event not from a pool. */
#define CRF_EVENT_POOL_ID_MAX 15

/* ref_cnt of an event that went back to its pool. A real count never gets
 * this high, and new_event resets it when the block is handed out again. */
#define CRF_EVENT_FREED 0xFFFu

typedef struct crf_event_tst
{
    const crf_signal_tst    *sig;
    crf_gc_info_tst         gc_info;
} crf_event_tst;

static inline void crf_event_ref_cnt_inc(const crf_event_tst *e_pst)
{
    if (CRF_EVENT_INVALID_POOL != e_pst->gc_info.pool_id)
    {
        assert(CRF_EVENT_FREED != e_pst->gc_info.ref_cnt); // Sending a freed event.

        ((crf_event_tst *)e_pst)->gc_info.ref_cnt++;
    }
}

/* Never goes below 0: wrapping would make the count look like CRF_EVENT_FREED
 * or a huge number of holders, and the event would never be freed. */
static inline void crf_event_ref_cnt_dec(const crf_event_tst *e_pst)
{
    if (CRF_EVENT_INVALID_POOL != e_pst->gc_info.pool_id)
    {
        assert(0 != e_pst->gc_info.ref_cnt);                // More releases than holders.
        assert(CRF_EVENT_FREED != e_pst->gc_info.ref_cnt);  // Releasing a freed event.

        if ((0 != e_pst->gc_info.ref_cnt) && (CRF_EVENT_FREED != e_pst->gc_info.ref_cnt))
        {
            ((crf_event_tst *)e_pst)->gc_info.ref_cnt--;
        }
    }
}

#endif /* INC_CEVENT_H_ */
