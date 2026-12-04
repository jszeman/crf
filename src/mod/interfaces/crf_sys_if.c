#include "mod/crf_signals.h"
#include "mod/crf_sys_if.h"
#include "crf.h"

const crf_event_tst sys_event_reset_st = {.sig = SIG_SYS_RESET};
const crf_event_tst sys_event_tick_1ms_st = {.sig = SIG_SYS_TICK_1ms};
const crf_event_tst sys_event_tick_10ms_st = {.sig = SIG_SYS_TICK_10ms};
const crf_event_tst sys_event_tick_100ms_st = {.sig = SIG_SYS_TICK_100ms};
const crf_event_tst sys_event_tick_1s_st = {.sig = SIG_SYS_TICK_1s};
