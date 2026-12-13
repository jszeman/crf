/**
 * @file crf_canopen_functions.c
 *
 * @brief Actions and guards of the CANopen state machine.
 */

#include <stddef.h>
#include <assert.h>
#include "canopen_functions.h"
#include "mod/crf_canopen.h"

CRF_CANOPEN_SIGNALS(CRF_SIGNAL_DEFINE)

/** Length of an NMT frame: command specifier and node id. */
#define CANOPEN_NMT_FRAME_LEN           2u

/** Node id that addresses every node in an NMT frame. */
#define CANOPEN_NMT_ALL_NODES           0u

/** Size of the heartbeat producer time (UNSIGNED16) in bytes. */
#define CANOPEN_HEARTBEAT_TIME_LEN      2u

static const crf_event_tst canopen_reset_node_event_st = {.sig = SIG_CANOPEN_RESET_NODE};
static const crf_event_tst canopen_reset_app_event_st = {.sig = SIG_CANOPEN_RESET_APP};
static const crf_event_tst canopen_reset_comm_event_st = {.sig = SIG_CANOPEN_RESET_COMM};

static const canopen_nmt_state_event_tst canopen_stopped_event_st =
{
    .super.sig = SIG_CANOPEN_NMT_STATE,
    .state_en  = CANOPEN_NMT_STATE_STOPPED
};

static const canopen_nmt_state_event_tst canopen_operational_event_st =
{
    .super.sig = SIG_CANOPEN_NMT_STATE,
    .state_en  = CANOPEN_NMT_STATE_OPERATIONAL
};

static const canopen_nmt_state_event_tst canopen_pre_operational_event_st =
{
    .super.sig = SIG_CANOPEN_NMT_STATE,
    .state_en  = CANOPEN_NMT_STATE_PRE_OPERATIONAL
};

static void canopen_set_state(canopen_tst *self, canopen_nmt_state_ten state_en,
                              const canopen_nmt_state_event_tst *event_pst);
static void canopen_send_heartbeat(canopen_tst *self);
static void canopen_send_frame(canopen_tst *self, uint16_t cob_u16, const can_frame_tst *frame_pst);
static void canopen_check_config(canopen_tst *self);

/**
 * @brief Initial transition and reset node command: reset the application,
 *        then the communication.
 *
 * For the command (any event but the initial one) SIG_CANOPEN_RESET_NODE goes
 * first, so the application can reset the whole device instead. If its send
 * function returns, the soft reset below runs.
 */
void canopen_reset_node(canopen_tst *self, const crf_event_tst *e_pst)
{
    assert(NULL != self);

    if (&crf_hsm_init_event_st != e_pst)
    {
        CRF_EMIT(&canopen_reset_node_event_st);
    }

    self->nmt_state_en = CANOPEN_NMT_STATE_INITIALISING;

    CRF_EMIT(&canopen_reset_app_event_st);

    canopen_reset_comm(self, e_pst);
}

/**
 * @brief Reset communication command: check the configuration, restart the
 *        heartbeat and send the boot-up message.
 */
void canopen_reset_comm(canopen_tst *self, const crf_event_tst *e_pst)
{
    assert(NULL != self);

    self->nmt_state_en      = CANOPEN_NMT_STATE_INITIALISING;
    self->heartbeat_cnt_u16 = 0u;

    canopen_sdo_reset(&self->sdo_st);

    if (!self->config_checked_b)
    {
        canopen_check_config(self);
    }

    CRF_EMIT(&canopen_reset_comm_event_st);

    // The boot-up message is a heartbeat with the initialising state.
    canopen_send_heartbeat(self);

    (void)e_pst;
}

/** @brief Entry action of s_pre_operational. */
void canopen_enter_pre_operational(canopen_tst *self, const crf_event_tst *e_pst)
{
    canopen_set_state(self, CANOPEN_NMT_STATE_PRE_OPERATIONAL, &canopen_pre_operational_event_st);

    (void)e_pst;
}

/** @brief Entry action of s_operational. */
void canopen_enter_operational(canopen_tst *self, const crf_event_tst *e_pst)
{
    canopen_set_state(self, CANOPEN_NMT_STATE_OPERATIONAL, &canopen_operational_event_st);

    (void)e_pst;
}

/** @brief Entry action of s_stopped: the SDO server is off, so a transfer ends. */
void canopen_enter_stopped(canopen_tst *self, const crf_event_tst *e_pst)
{
    canopen_sdo_reset(&self->sdo_st);

    canopen_set_state(self, CANOPEN_NMT_STATE_STOPPED, &canopen_stopped_event_st);

    (void)e_pst;
}

/**
 * @brief Count milliseconds and send a heartbeat when the producer time
 *        (0x101700) has passed. A missing or wrong-sized object, or 0, turns
 *        the heartbeat off.
 */
void canopen_heartbeat_tick(canopen_tst *self, const crf_event_tst *e_pst)
{
    uint32_t period_ms_u32 = 0ul;

    assert(NULL != self);

    (void)e_pst;

    if (!self->config_valid_b) return;

    if (NULL != self->heartbeat_item_pst)
    {
        (void)canopen_od_get_value(self->heartbeat_item_pst, &period_ms_u32); // 2 bytes: fits.
    }

    if (0ul == period_ms_u32)
    {
        self->heartbeat_cnt_u16 = 0u;

        return;
    }

    if (UINT16_MAX > self->heartbeat_cnt_u16)
    {
        self->heartbeat_cnt_u16++;
    }

    if (self->heartbeat_cnt_u16 >= period_ms_u32)
    {
        self->heartbeat_cnt_u16 = 0u;

        canopen_send_heartbeat(self);
    }
}

bool canopen_nmt_command(canopen_tst *self, const crf_event_tst *e_pst, uint16_t command_u16)
{
    const can_frame_tst *frame_pst  = NULL;
    uint16_t            node_id_u16 = 0u;

    assert(NULL != self);
    assert(NULL != e_pst);

    if (!self->config_valid_b) return false; // A node that did not boot takes no commands.

    if (SIG_CAN_RX != e_pst->sig) return false;

    // SIG_CAN_RX events are can_frame_event_tst (see crf_can_if.h).
    frame_pst = &((const can_frame_event_tst *)e_pst)->frame_st;

    if (CANOPEN_COB_NMT != frame_pst->header_un.bit_st.id_u11) return false;

    if (0u != frame_pst->header_un.bit_st.rtr_u1) return false;

    if (CANOPEN_NMT_FRAME_LEN != frame_pst->header_un.bit_st.len_u4) return false;

    if (command_u16 != can_frame_get_byte(frame_pst, 0u)) return false;

    node_id_u16 = can_frame_get_byte(frame_pst, 1u);

    return ((CANOPEN_NMT_ALL_NODES == node_id_u16) || (self->config_st.node_id_u16 == node_id_u16));
}

bool canopen_is_sdo_request(canopen_tst *self, const crf_event_tst *e_pst)
{
    const can_frame_tst *frame_pst = NULL;

    assert(NULL != self);
    assert(NULL != e_pst);

    if (!self->config_valid_b) return false;

    if (SIG_CAN_RX != e_pst->sig) return false;

    // SIG_CAN_RX events are can_frame_event_tst (see crf_can_if.h).
    frame_pst = &((const can_frame_event_tst *)e_pst)->frame_st;

    if ((CANOPEN_COB_SDO_RX + self->config_st.node_id_u16) != frame_pst->header_un.bit_st.id_u11)
    {
        return false;
    }

    if (0u != frame_pst->header_un.bit_st.rtr_u1) return false;

    return (CANOPEN_SDO_FRAME_LEN == frame_pst->header_un.bit_st.len_u4);
}

/** @brief Serve an SDO request (see canopen_is_sdo_request()). */
void canopen_serve_sdo(canopen_tst *self, const crf_event_tst *e_pst)
{
    can_frame_tst resp_st = {0};

    assert(NULL != self);
    assert(NULL != e_pst);

    // The guard let only SIG_CAN_RX events through.
    if (canopen_sdo_request(&self->sdo_st, self->config_st.od_pst,
                            &((const can_frame_event_tst *)e_pst)->frame_st, &resp_st))
    {
        canopen_send_frame(self, CANOPEN_COB_SDO_TX, &resp_st);
    }
}

/** @brief Count a millisecond of an SDO transfer; abort it when it timed out. */
void canopen_sdo_timeout_tick(canopen_tst *self, const crf_event_tst *e_pst)
{
    can_frame_tst resp_st = {0};

    assert(NULL != self);

    (void)e_pst;

    if (canopen_sdo_tick(&self->sdo_st, &resp_st))
    {
        canopen_send_frame(self, CANOPEN_COB_SDO_TX, &resp_st);
    }
}

/**
 * @brief Check the configuration and find the heartbeat object.
 *
 * Runs once: the duplicate check of the dictionary is quadratic, and the
 * configuration does not change after the first reset.
 */
static void canopen_check_config(canopen_tst *self)
{
    const canopen_od_item_tst *item_pst = NULL;

    assert(NULL != self);

    self->config_checked_b   = true;
    self->heartbeat_item_pst = NULL;
    self->config_valid_b     = (CANOPEN_NODE_ID_MIN <= self->config_st.node_id_u16)
                               && (CANOPEN_NODE_ID_MAX >= self->config_st.node_id_u16)
                               && (canopen_od_check(self->config_st.od_pst));

    if (!self->config_valid_b) return;

    if (CANOPEN_ABORT_NONE != canopen_od_lookup(self->config_st.od_pst,
                                                CANOPEN_OD_HEARTBEAT_TIME, &item_pst))
    {
        return;
    }

    // A wider variable could hold periods the 16-bit counter never reaches.
    if (CANOPEN_HEARTBEAT_TIME_LEN == item_pst->len_u16)
    {
        self->heartbeat_item_pst = item_pst;
    }
}

/** @brief Enter an NMT state; tell the application only if it changed. */
static void canopen_set_state(canopen_tst *self, canopen_nmt_state_ten state_en,
                              const canopen_nmt_state_event_tst *event_pst)
{
    assert(NULL != self);

    if (state_en == self->nmt_state_en) return;

    self->nmt_state_en = state_en;

    CRF_EMIT(event_pst);
}

/** @brief Send the current NMT state on the heartbeat COB-ID. */
static void canopen_send_heartbeat(canopen_tst *self)
{
    can_frame_tst frame_st = {0};

    if (!self->config_valid_b) return;

    frame_st.header_un.bit_st.len_u4 = 1u;

    // The state values are 0..127, so they fit the byte unchanged.
    can_frame_set_byte(&frame_st, 0u, (uint16_t)self->nmt_state_en);

    canopen_send_frame(self, CANOPEN_COB_HEARTBEAT, &frame_st);
}

/** @brief Emit a frame as a SIG_CAN_TX event, with the identifier cob_u16 + node id. */
static void canopen_send_frame(canopen_tst *self, uint16_t cob_u16, const can_frame_tst *frame_pst)
{
    can_frame_event_tst *e_pst = CRF_NEW(SIG_CAN_TX);

    if (NULL == e_pst)
    {
        self->tx_fail_cnt_u16++;

        return;
    }

    e_pst->frame_st = *frame_pst;

    // cob_u16 is 0x580 or 0x700 and the node id is 1..127: the sum fits 11 bits.
    e_pst->frame_st.header_un.bit_st.id_u11 = cob_u16 + self->config_st.node_id_u16;

    CRF_EMIT(e_pst);
}

#ifdef CRF_SEND_EXAMPLES
/*
 * Example send function, compiled only with CRF_SEND_EXAMPLES.
 *
 * It has a branch for every signal this module emits. Copy it into your
 * application, and replace the targets with your own. The module tests use
 * it as their send function, and fail when the module emits a signal that
 * has no branch here, so it stays up to date.
 */

extern can_driver_tst   *app_can_driver_pst;    // The CAN driver of the bus.
extern crf_queue_tst    app_q_st;               // The application's queue.

void canopen_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst)
{
    if (SIG_CAN_TX == e_pst->sig)
    {
        // SIG_CAN_TX events are can_frame_event_tst (see crf_can_if.h).
        const can_frame_event_tst *frame_pst = (const can_frame_event_tst *)e_pst;

        // A full tx ring drops the frame; the driver counts it.
        (void)app_can_driver_pst->send(app_can_driver_pst, &frame_pst->frame_st);
    }
    else if (SIG_CANOPEN_RESET_NODE == e_pst->sig)
    {
        // A real application resets the MCU here and never returns. This
        // example lets the module go on with the soft reset.
        CRF_POST_TO_QUEUE(e_pst, &app_q_st);
    }
    else if ((SIG_CANOPEN_NMT_STATE == e_pst->sig)
             || (SIG_CANOPEN_RESET_APP == e_pst->sig)
             || (SIG_CANOPEN_RESET_COMM == e_pst->sig))
    {
        CRF_POST_TO_QUEUE(e_pst, &app_q_st);
    }
    else
    {
        CRF_SEND_UNHANDLED(self, e_pst);
    }
}
#endif
