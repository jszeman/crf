/**
 * @file crf_canopen.h
 *
 * @brief CANopen slave (CiA 301): NMT state machine, heartbeat producer,
 *        node guarding with life guarding, and SDO server.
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
 *       - SIG_CAN_TX: frames to send (boot-up, heartbeat, node guarding and
 *         SDO responses);
 *       - SIG_CANOPEN_NMT_STATE: the NMT state changed;
 *       - SIG_CANOPEN_LIFE_GUARD: the master stopped guarding the node
 *         (lost_b true), or guards it again (lost_b false);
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
 * Node guarding: a remote frame on 0x700 + node id is answered with one
 * byte, the NMT state with a toggle bit (bit 7) that alternates on every
 * answer, starting with 0 after a communication reset. The node answers in
 * every NMT state, whether or not the heartbeat is on. The CAN driver must
 * deliver remote frames (rtr_u1 set) for this.
 *
 * Life guarding starts with the first guard request, if the dictionary has
 * the guard time (0x100C00, a 2-byte variable in ms) and the life time factor
 * (0x100D00, a 1-char variable). If no request comes within guard time * life
 * time factor ms, SIG_CANOPEN_LIFE_GUARD reports it lost; the next request
 * reports it resumed. Both objects are read on every tick, so new values take
 * effect at once; a product of 0, or a missing object, turns life guarding
 * off. A communication reset stops it until the next request.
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
#define CANOPEN_COB_NODE_GUARD          0x700u      // Plus the node id. Same as the heartbeat.

/** Object dictionary entries the module uses. */
#define CANOPEN_OD_HEARTBEAT_TIME       0x101700ul  // Producer heartbeat time, ms.
#define CANOPEN_OD_GUARD_TIME           0x100C00ul  // Guard time, ms.
#define CANOPEN_OD_LIFE_TIME_FACTOR     0x100D00ul  // Life time factor.

/** Toggle bit of a node guarding answer (byte 0, bit 7). */
#define CANOPEN_GUARD_TOGGLE            0x80u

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

/** SIG_CANOPEN_LIFE_GUARD: life guarding lost or resumed. */
typedef struct canopen_life_guard_event_tst
{
    crf_event_tst               super;
    bool                        lost_b;     // true: no guard request within the life time.
} canopen_life_guard_event_tst;

#define CRF_CANOPEN_SIGNALS(X) \
    X(SIG_CANOPEN_NMT_STATE, canopen_nmt_state_event_tst) \
    X(SIG_CANOPEN_LIFE_GUARD, canopen_life_guard_event_tst) \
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
    const canopen_od_item_tst   *guard_time_item_pst;   // 0x100C00, or NULL if unusable.
    const canopen_od_item_tst   *life_factor_item_pst;  // 0x100D00, or NULL if unusable.
    canopen_sdo_tst             sdo_st;             // The SDO server.
    uint16_t                    heartbeat_cnt_u16;  // ms since the last heartbeat.
    bool                        guard_toggle_b;     // Toggle bit of the next guarding answer.
    bool                        life_guard_on_b;    // A guard request came since the reset.
    bool                        life_lost_b;        // SIG_CANOPEN_LIFE_GUARD reported lost.
    uint32_t                    life_cnt_u32;       // ms since the last guard request.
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

/** @brief Guard: the event is a node guarding request (remote frame) for this node. */
bool canopen_is_guard_request(canopen_tst *self, const crf_event_tst *e_pst);

#ifdef CRF_SEND_EXAMPLES
/* Example send function, see the end of crf_canopen_functions.c. */
void canopen_send_example(crf_hsm_tst *self, const crf_event_tst *e_pst);
#endif

#endif
