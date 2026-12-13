/**
 * @file crf_canopen.h
 *
 * @brief CANopen slave (CiA 301): NMT state machine, heartbeat producer and
 *        SDO server.
 *
 * The module is a state machine. The application:
 *
 *   - fills config_st: the node id and the object dictionary list (see
 *     crf_canopen_od.h), which must contain the heartbeat producer time
 *     (0x101700, a 2-byte variable in ms) if a heartbeat is wanted. The
 *     configuration is checked once, on the first reset, and must not change
 *     afterwards. With an invalid configuration the node stays silent and
 *     ignores NMT commands;
 *   - calls crf_init() before crf_hsm_init() on the module: the initial
 *     transition already emits events and allocates the boot-up frame;
 *   - posts SIG_CAN_RX events (received frames) and SIG_SYS_TICK_1ms to it;
 *   - routes what it emits with its send function (see canopen_send_example()
 *     at the end of crf_canopen_functions.c):
 *       - SIG_CAN_TX: frames to send (boot-up, heartbeat, SDO responses);
 *       - SIG_CANOPEN_NMT_STATE: the NMT state changed;
 *       - SIG_CANOPEN_RESET_NODE: reset node command received; not sent at
 *         start-up. The application may reset the whole device here (and
 *         never return from its send function); the boot-up message then
 *         comes from the restarted firmware. If the send function returns,
 *         the module goes on with the soft reset: SIG_CANOPEN_RESET_APP,
 *         SIG_CANOPEN_RESET_COMM and the boot-up message;
 *       - SIG_CANOPEN_RESET_APP: start-up or reset node command; reset the
 *         application objects (0x2000..0x9fff) to their power-on values;
 *       - SIG_CANOPEN_RESET_COMM: reset node or reset communication command;
 *         reset the communication objects (0x1000..0x1fff) to their power-on
 *         values.
 *
 * The boot-up message is sent right after the reset events are emitted, so
 * it does not wait for the application to handle them. The heartbeat reads
 * the variable of 0x101700 on every tick, so a new producer time takes effect
 * at once.
 *
 * The SDO server (see crf_canopen_sdo.h) answers on 0x580 + node id to the
 * requests on 0x600 + node id, in pre-operational and operational. Entering
 * stopped or resetting the communication ends a transfer without an abort.
 * When the event pool is empty a response is lost (tx_fail_cnt_u16 counts
 * it), and the client times out.
 */

#ifndef CRF_CANOPEN_H
#define CRF_CANOPEN_H

#include <stdint.h>
#include <stdbool.h>
#include "crf.h"
#include "mod/crf_can_if.h"
#include "mod/crf_canopen_od.h"
#include "mod/crf_canopen_sdo.h"
#include "mod/crf_sys_if.h"

/** Valid node ids. */
#define CANOPEN_NODE_ID_MIN             1u
#define CANOPEN_NODE_ID_MAX             127u

/** COB-IDs (11-bit identifiers) of the services. */
#define CANOPEN_COB_NMT                 0x000u
#define CANOPEN_COB_HEARTBEAT           0x700u      // Plus the node id.

/** Object dictionary entries the module uses. */
#define CANOPEN_OD_HEARTBEAT_TIME       0x101700ul  // Producer heartbeat time, ms.

/** NMT command specifiers (byte 0 of an NMT frame). */
#define CANOPEN_NMT_START               0x01u
#define CANOPEN_NMT_STOP                0x02u
#define CANOPEN_NMT_ENTER_PRE_OPERATIONAL 0x80u
#define CANOPEN_NMT_RESET_NODE          0x81u
#define CANOPEN_NMT_RESET_COMM          0x82u

/** NMT states, with the values the heartbeat sends. */
typedef enum canopen_nmt_state_ten
{
    CANOPEN_NMT_STATE_INITIALISING      = 0u,   // Sent as the boot-up message.
    CANOPEN_NMT_STATE_STOPPED           = 4u,
    CANOPEN_NMT_STATE_OPERATIONAL       = 5u,
    CANOPEN_NMT_STATE_PRE_OPERATIONAL   = 127u
} canopen_nmt_state_ten;

/*
 * EVENTS
 */

/** SIG_CANOPEN_NMT_STATE: the new NMT state. */
typedef struct canopen_nmt_state_event_tst
{
    crf_event_tst               super;
    canopen_nmt_state_ten       state_en;
} canopen_nmt_state_event_tst;

#define CRF_CANOPEN_SIGNALS(X) \
    X(SIG_CANOPEN_NMT_STATE, canopen_nmt_state_event_tst) \
    X(SIG_CANOPEN_RESET_NODE, crf_event_tst)              \
    X(SIG_CANOPEN_RESET_APP, crf_event_tst)               \
    X(SIG_CANOPEN_RESET_COMM, crf_event_tst)

CRF_CANOPEN_SIGNALS(CRF_SIGNAL_DECLARE)

/*
 * ACTIVE OBJECT
 */

typedef struct canopen_cfg_tst
{
    uint16_t                    node_id_u16;    // CANOPEN_NODE_ID_MIN..CANOPEN_NODE_ID_MAX.
    const canopen_od_item_tst   *od_pst;        // The object dictionary list.
} canopen_cfg_tst;

typedef struct canopen_tst
{
    /* PUBLIC */
    crf_hsm_tst                 super;
    canopen_cfg_tst             config_st;

    /* PRIVATE */
    canopen_nmt_state_ten       nmt_state_en;
    bool                        config_checked_b;   // The configuration has been checked.
    bool                        config_valid_b;     // Node id and dictionary are usable.
    const canopen_od_item_tst   *heartbeat_item_pst; // 0x101700, or NULL if unusable.
    canopen_sdo_tst             sdo_st;             // The SDO server.
    uint16_t                    heartbeat_cnt_u16;  // ms since the last heartbeat.
    uint16_t                    tx_fail_cnt_u16;    // Frames lost: the pool was empty.
} canopen_tst;

/** @brief The state machine's top state, for CRF_HSM_CTOR(). */
void canopen_top(crf_hsm_tst *self, const crf_event_tst *e_pst);

/**
 * @brief Guard: the event is an NMT frame with the given command for this node.
 *
 * @param command_u16   One of the CANOPEN_NMT_* command specifiers.
 */
bool canopen_nmt_command(canopen_tst *self, const crf_event_tst *e_pst, uint16_t command_u16);

/** @brief Guard: the event is a request to this node's SDO server. */
bool canopen_is_sdo_request(canopen_tst *self, const crf_event_tst *e_pst);

#ifdef CRF_SEND_EXAMPLES
/* Example send function, see the end of crf_canopen_functions.c. */
void canopen_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst);
#endif

#endif
