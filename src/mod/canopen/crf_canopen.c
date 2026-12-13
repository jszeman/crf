#include "crf.h"
#include "canopen_functions.h"
#include "mod/crf_canopen.h"

static void s_pre_operational(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_operational(crf_hsm_tst *self, const crf_event_tst *e_pst);
static void s_stopped(crf_hsm_tst *self, const crf_event_tst *e_pst);

static void s_pre_operational(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_CAN_RX)
    {
        if (canopen_is_sdo_request((canopen_tst *)self, e_pst))
        {
            canopen_serve_sdo((canopen_tst *)self, e_pst);
        }
        if (canopen_is_guard_request((canopen_tst *)self, e_pst))
        {
            canopen_serve_guard((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_NODE))
        {
            canopen_reset_node((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_COMM))
        {
            canopen_reset_comm((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_ENTER_PRE_OPERATIONAL))
        {
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_START))
        {
            canopen_enter_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_STOP))
        {
            canopen_enter_stopped((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_stopped);
            return;
        }
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        canopen_heartbeat_tick((canopen_tst *)self, e_pst);
        canopen_sdo_timeout_tick((canopen_tst *)self, e_pst);
        canopen_life_guard_tick((canopen_tst *)self, e_pst);
    }
}

static void s_operational(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_CAN_RX)
    {
        if (canopen_is_sdo_request((canopen_tst *)self, e_pst))
        {
            canopen_serve_sdo((canopen_tst *)self, e_pst);
        }
        if (canopen_is_guard_request((canopen_tst *)self, e_pst))
        {
            canopen_serve_guard((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_NODE))
        {
            canopen_reset_node((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_COMM))
        {
            canopen_reset_comm((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_ENTER_PRE_OPERATIONAL))
        {
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_START))
        {
            canopen_enter_operational((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_STOP))
        {
            canopen_enter_stopped((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_stopped);
            return;
        }
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        canopen_heartbeat_tick((canopen_tst *)self, e_pst);
        canopen_sdo_timeout_tick((canopen_tst *)self, e_pst);
        canopen_life_guard_tick((canopen_tst *)self, e_pst);
    }
}

static void s_stopped(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == SIG_CAN_RX)
    {
        if (canopen_is_guard_request((canopen_tst *)self, e_pst))
        {
            canopen_serve_guard((canopen_tst *)self, e_pst);
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_NODE))
        {
            canopen_reset_node((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_RESET_COMM))
        {
            canopen_reset_comm((canopen_tst *)self, e_pst);
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_ENTER_PRE_OPERATIONAL))
        {
            canopen_enter_pre_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_pre_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_START))
        {
            canopen_enter_operational((canopen_tst *)self, e_pst);
            crf_hsm_transition(self, s_operational);
            return;
        }
        if (canopen_nmt_command((canopen_tst *)self, e_pst, CANOPEN_NMT_STOP))
        {
            canopen_enter_stopped((canopen_tst *)self, e_pst);
        }
    }
    else if (e_pst->sig == SIG_SYS_TICK_1ms)
    {
        canopen_heartbeat_tick((canopen_tst *)self, e_pst);
        canopen_sdo_timeout_tick((canopen_tst *)self, e_pst);
        canopen_life_guard_tick((canopen_tst *)self, e_pst);
    }
}


void canopen_top(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (e_pst->sig == CRF_SIG_INIT)
    {
        canopen_reset_node((canopen_tst *)self, e_pst);
        canopen_enter_pre_operational((canopen_tst *)self, e_pst);
        crf_hsm_transition(self, s_pre_operational);
    }
}