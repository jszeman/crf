#ifndef CANOPEN_FUNCTIONS_H
#define CANOPEN_FUNCTIONS_H

#include "crf.h"
#include "mod/crf_canopen.h"
#include "stdbool.h"

/* The following functions shall be implemented by the user */

void canopen_enter_operational (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_enter_pre_operational (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_enter_stopped (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_heartbeat_tick (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_life_guard_tick (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_reset_comm (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_reset_node (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_sdo_timeout_tick (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_serve_guard (canopen_tst *self, const crf_event_tst *e_pst);

void canopen_serve_sdo (canopen_tst *self, const crf_event_tst *e_pst);


bool canopen_is_guard_request (canopen_tst *self, const crf_event_tst *e_pst);

bool canopen_is_sdo_request (canopen_tst *self, const crf_event_tst *e_pst);


typedef enum canopen_state_id_ten
{
    S_PRE_OPERATIONAL = 1,
    S_OPERATIONAL = 2,
    S_STOPPED = 3,
} canopen_state_id_ten;

/*
Signals:
    SIG_CAN_RX 
    SIG_SYS_TICK_1ms 

The following functions shall be declared and implemented by the user:


The following guards shall be declared and implemented by the user:

    canopen_nmt_command

*/

#endif