#ifndef SYS_IF_H
#define SYS_IF_H

#include "crf.h"

/*
 * SYSTEM SIGNALS
 */

#define CRF_SYS_SIGNALS(X) \
    X(SIG_SYS_TICK_1ms, crf_event_tst)   \
    X(SIG_SYS_TICK_10ms, crf_event_tst)  \
    X(SIG_SYS_TICK_100ms, crf_event_tst) \
    X(SIG_SYS_TICK_1s, crf_event_tst)    \
    X(SIG_SYS_RESET, crf_event_tst)

/*
 * Constant event definitions.
 */
extern const crf_event_tst sys_event_reset_st;
extern const crf_event_tst sys_event_tick_1ms_st;
extern const crf_event_tst sys_event_tick_10ms_st;
extern const crf_event_tst sys_event_tick_100ms_st;
extern const crf_event_tst sys_event_tick_1s_st;

CRF_SYS_SIGNALS(CRF_SIGNAL_DECLARE)

#endif
