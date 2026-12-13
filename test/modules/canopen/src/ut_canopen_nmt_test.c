/**
 * @file ut_canopen_nmt_test.c
 *
 * @brief Tests of the CANopen state machine: NMT, heartbeat producer, and how
 *        the SDO server is reached (the protocol is in ut_canopen_sdo_test.c).
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "crf.h"
#include "mod/crf_canopen.h"
#include "ut_can_driver_mock.h"

#define NODE_ID             0x22u
#define POOL_EVENT_SIZE     48u
#define POOL_EVENT_CNT      16u
#define APP_Q_SIZE          8u

TEST_GROUP(canopen_nmt);

typedef struct test_app_tst
{
    uint32_t                    device_type_u32;
    uint16_t                    heartbeat_ms_u16;
    uint32_t                    wide_heartbeat_ms_u32;
    char                        name_ac[10];
    uint16_t                    guard_time_ms_u16;
    uint8_t                     life_factor_u8;
} test_app_tst;

static test_app_tst             app_st;

static const canopen_od_item_tst od_ast[] =
{
    CANOPEN_OD_DEF(0x100000, app_st.device_type_u32,    CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x101700, app_st.heartbeat_ms_u16,   CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x100800, app_st.name_ac,      CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x100C00, app_st.guard_time_ms_u16,  CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x100D00, app_st.life_factor_u8, CANOPEN_OD_RW),
    CANOPEN_OD_DEF_TERMINATOR
};

/* The heartbeat time in a 4-byte variable: not usable. */
static const canopen_od_item_tst wide_heartbeat_od_ast[] =
{
    CANOPEN_OD_DEF(0x100000, app_st.device_type_u32,       CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x101700, app_st.wide_heartbeat_ms_u32, CANOPEN_OD_RW),
    CANOPEN_OD_DEF_TERMINATOR
};

/* The same multiplexor twice: the dictionary check fails. */
static const canopen_od_item_tst duplicate_od_ast[] =
{
    CANOPEN_OD_DEF(0x101700, app_st.heartbeat_ms_u16, CANOPEN_OD_RW),
    CANOPEN_OD_DEF(0x101700, app_st.heartbeat_ms_u16, CANOPEN_OD_RW),
    CANOPEN_OD_DEF_TERMINATOR
};

CRF_HSM_DEFINE(canopen_tst, canopen_st, 8, 4);

static crf_hsm_tst              *hsm_apst[] = {&canopen_st.super, NULL};

static uint8_t                  pool_buff_au8[POOL_EVENT_SIZE * POOL_EVENT_CNT];
static crf_pool_tst             pool_ast[1];
crf_tst                         crf;

static ut_can_driver_mock_tst   can_mock_st;
can_driver_tst                  *app_can_driver_pst = &can_mock_st.super;

static const crf_event_tst      *app_q_apst[APP_Q_SIZE];
crf_queue_tst                   app_q_st;

static void send_unhandled_fail(crf_tst *self, crf_hsm_tst *hsm_pst, const crf_event_tst *e_pst)
{
    (void)self;
    (void)hsm_pst;
    (void)e_pst;

    TEST_FAIL_MESSAGE("The module emitted a signal its send example does not handle.");
}

/** @brief Run the main loop until no events are left. */
static void run(void)
{
    for (uint16_t i = 0u; (i < 100u) && CRF_STEP(); i++)
    {
    }
}

/** @brief Deliver a received frame to the module, like the application's rx loop. */
static void receive(uint16_t id_u16, uint16_t len_u16, uint16_t byte0_u16, uint16_t byte1_u16)
{
    can_frame_event_tst *e_pst = CRF_NEW(SIG_CAN_RX);

    TEST_ASSERT_NOT_NULL(e_pst);

    memset(&e_pst->frame_st, 0, sizeof(e_pst->frame_st));
    e_pst->frame_st.header_un.bit_st.id_u11 = id_u16;
    e_pst->frame_st.header_un.bit_st.len_u4 = len_u16;
    can_frame_set_byte(&e_pst->frame_st, 0u, byte0_u16);
    can_frame_set_byte(&e_pst->frame_st, 1u, byte1_u16);

    CRF_POST(e_pst, &canopen_st);
    run();
}

/** @brief Deliver a received SDO frame with the 8 bytes in data_au8. */
static void sdo_frame(uint16_t id_u16, uint16_t len_u16, uint16_t rtr_u16, const uint8_t *data_au8)
{
    can_frame_event_tst *e_pst = CRF_NEW(SIG_CAN_RX);

    TEST_ASSERT_NOT_NULL(e_pst);

    memset(&e_pst->frame_st, 0, sizeof(e_pst->frame_st));
    e_pst->frame_st.header_un.bit_st.id_u11 = id_u16;
    e_pst->frame_st.header_un.bit_st.len_u4 = len_u16;
    e_pst->frame_st.header_un.bit_st.rtr_u1 = rtr_u16;

    for (uint16_t i = 0u; i < CANOPEN_SDO_FRAME_LEN; i++)
    {
        can_frame_set_byte(&e_pst->frame_st, i, data_au8[i]);
    }

    CRF_POST(e_pst, &canopen_st);
    run();
}

/** @brief Deliver an SDO request to this node. */
static void sdo(const uint8_t *data_au8)
{
    sdo_frame(CANOPEN_COB_SDO_RX + NODE_ID, CANOPEN_SDO_FRAME_LEN, 0u, data_au8);
}

#define REQ(...)    ((const uint8_t[8]){__VA_ARGS__})

/** @brief Deliver a node guarding request (remote frame) on id_u16. */
static void guard_request(uint16_t id_u16)
{
    sdo_frame(id_u16, 1u, 1u, REQ(0));
}

/** @brief Send an NMT command. */
static void nmt(uint16_t command_u16, uint16_t node_id_u16)
{
    receive(CANOPEN_COB_NMT, 2u, command_u16, node_id_u16);
}

/** @brief Let tick_cnt_u16 milliseconds pass. */
static void tick(uint16_t tick_cnt_u16)
{
    for (uint16_t i = 0u; i < tick_cnt_u16; i++)
    {
        CRF_POST(&sys_event_tick_1ms_st, &canopen_st);
        run();
    }
}

/** @brief Put every frame waiting in the driver on the bus; returns how many went. */
static uint16_t flush_bus(void)
{
    uint16_t cnt_u16 = 0u;

    can_mock_st.bus_cnt_u16 = 0u;

    while ((cnt_u16 < UT_CAN_MOCK_BUS_LOG_SIZE) && ut_can_driver_mock_transmit(&can_mock_st))
    {
        cnt_u16++;
    }

    return cnt_u16;
}

/** @brief Check frame idx_u16 of the last flush: a heartbeat with the given state. */
static void assert_heartbeat(uint16_t idx_u16, uint16_t state_u16)
{
    const can_frame_tst *frame_pst = &can_mock_st.bus_ast[idx_u16];

    TEST_ASSERT_EQUAL_HEX16(CANOPEN_COB_HEARTBEAT + NODE_ID, frame_pst->header_un.bit_st.id_u11);
    TEST_ASSERT_EQUAL(0, frame_pst->header_un.bit_st.rtr_u1);
    TEST_ASSERT_EQUAL(1, frame_pst->header_un.bit_st.len_u4);
    TEST_ASSERT_EQUAL_HEX16(state_u16, can_frame_get_byte(frame_pst, 0u));
}

/** @brief Check frame idx_u16 of the last flush: an SDO response with the bytes in exp_au8. */
static void assert_sdo_response(uint16_t idx_u16, const uint8_t *exp_au8)
{
    const can_frame_tst *frame_pst = &can_mock_st.bus_ast[idx_u16];

    TEST_ASSERT_EQUAL_HEX16(CANOPEN_COB_SDO_TX + NODE_ID, frame_pst->header_un.bit_st.id_u11);
    TEST_ASSERT_EQUAL(0, frame_pst->header_un.bit_st.rtr_u1);
    TEST_ASSERT_EQUAL(CANOPEN_SDO_FRAME_LEN, frame_pst->header_un.bit_st.len_u4);

    for (uint16_t i = 0u; i < CANOPEN_SDO_FRAME_LEN; i++)
    {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(exp_au8[i], can_frame_get_byte(frame_pst, i), "byte");
    }
}

/** @brief Check frame idx_u16 of the last flush: a node guarding answer with byte0_u16. */
static void assert_guard_answer(uint16_t idx_u16, uint16_t byte0_u16)
{
    const can_frame_tst *frame_pst = &can_mock_st.bus_ast[idx_u16];

    TEST_ASSERT_EQUAL_HEX16(CANOPEN_COB_NODE_GUARD + NODE_ID, frame_pst->header_un.bit_st.id_u11);
    TEST_ASSERT_EQUAL(0, frame_pst->header_un.bit_st.rtr_u1);
    TEST_ASSERT_EQUAL(1, frame_pst->header_un.bit_st.len_u4);
    TEST_ASSERT_EQUAL_HEX16(byte0_u16, can_frame_get_byte(frame_pst, 0u));
}

/** @brief Request node guarding and check the one answer. */
static void guard(uint16_t byte0_u16)
{
    guard_request(CANOPEN_COB_NODE_GUARD + NODE_ID);
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_guard_answer(0u, byte0_u16);
}

/** @brief Take the next event the module sent to the application, NULL if none. */
static const crf_event_tst *app_event(void)
{
    return app_q_st.get(&app_q_st);
}

/** @brief The next application event must be an NMT state change to state_en. */
static void assert_state_event(canopen_nmt_state_ten state_en)
{
    const crf_event_tst *e_pst = app_event();

    TEST_ASSERT_NOT_NULL(e_pst);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_NMT_STATE, e_pst->sig);
    TEST_ASSERT_EQUAL(state_en, ((const canopen_nmt_state_event_tst *)e_pst)->state_en);
}

/** @brief Drop every event waiting for the application. */
static void clear_app_events(void)
{
    while (NULL != app_event())
    {
    }
}

/** @brief Start the module with the current configuration. */
static void start(void)
{
    CRF_HSM_CTOR(canopen_st, canopen_top);
    canopen_st.config_st.node_id_u16 = NODE_ID;
    canopen_st.config_st.od_pst      = od_ast;
    canopen_st.super.send            = canopen_send_example;

    TEST_ASSERT_TRUE(crf_init(&crf, hsm_apst, pool_ast, 1u));
    crf.send_unhandled = send_unhandled_fail;
}

TEST_SETUP(canopen_nmt)
{
    memset(&app_st, 0, sizeof(app_st));
    memset(&crf, 0, sizeof(crf));
    memset(pool_buff_au8, 0, sizeof(pool_buff_au8));
    memset(&canopen_st, 0, sizeof(canopen_st));

    crf_pool_init(pool_ast, pool_buff_au8, POOL_EVENT_SIZE, POOL_EVENT_CNT);
    crf_queue_init(&app_q_st, app_q_apst, APP_Q_SIZE);
    ut_can_driver_mock_init(&can_mock_st);

    start();
}

TEST_TEAR_DOWN(canopen_nmt)
{
}

/** @brief Start the state machine, check the boot-up, and clear what it left behind. */
static void boot(void)
{
    crf_hsm_init(&canopen_st.super);
    run();

    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_INITIALISING);
    clear_app_events();
}

/* boot_up:
 *      Starting sends the reset events, the boot-up message, and enters
 *      pre-operational. SIG_CANOPEN_RESET_NODE is not sent: it is only for
 *      the command.
 */
TEST(canopen_nmt, boot_up)
{
    crf_hsm_init(&canopen_st.super);
    run();

    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_APP, app_event()->sig);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_COMM, app_event()->sig);
    assert_state_event(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    TEST_ASSERT_NULL(app_event());

    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_INITIALISING);
}

/* heartbeat_off:
 *      With a producer time of 0 no heartbeat is sent.
 */
TEST(canopen_nmt, heartbeat_off)
{
    boot();

    tick(1000u);

    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* heartbeat_period:
 *      The heartbeat comes every producer time, with the NMT state, and a new
 *      time takes effect at once.
 */
TEST(canopen_nmt, heartbeat_period)
{
    app_st.heartbeat_ms_u16 = 100u;
    boot();

    tick(99u);
    TEST_ASSERT_EQUAL(0, flush_bus());

    tick(1u);
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_START, NODE_ID);
    tick(100u);
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_OPERATIONAL);

    app_st.heartbeat_ms_u16 = 10u;
    tick(10u);
    TEST_ASSERT_EQUAL(1, flush_bus());

    app_st.heartbeat_ms_u16 = 0u;
    tick(100u);
    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* commands:
 *      Start, stop and enter pre-operational move between the states, and
 *      each change is reported once.
 */
TEST(canopen_nmt, commands)
{
    app_st.heartbeat_ms_u16 = 1u;
    boot();

    nmt(CANOPEN_NMT_START, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);

    nmt(CANOPEN_NMT_STOP, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_STOPPED);
    (void)flush_bus();
    tick(1u);
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_STOPPED);

    nmt(CANOPEN_NMT_ENTER_PRE_OPERATIONAL, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_STOP, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_STOPPED);

    nmt(CANOPEN_NMT_START, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);

    TEST_ASSERT_NULL(app_event());
}

/* same_state:
 *      A command for the current state changes nothing and reports nothing.
 */
TEST(canopen_nmt, same_state)
{
    boot();

    nmt(CANOPEN_NMT_ENTER_PRE_OPERATIONAL, NODE_ID);
    TEST_ASSERT_NULL(app_event());

    nmt(CANOPEN_NMT_START, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);

    nmt(CANOPEN_NMT_START, NODE_ID);
    TEST_ASSERT_NULL(app_event());
}

/* addressing:
 *      Commands for another node are ignored; node id 0 addresses all nodes.
 */
TEST(canopen_nmt, addressing)
{
    boot();

    nmt(CANOPEN_NMT_START, NODE_ID + 1u);
    TEST_ASSERT_NULL(app_event());

    nmt(CANOPEN_NMT_START, 0u);
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);
}

/* malformed:
 *      Frames that are not proper NMT commands are ignored: wrong length,
 *      remote request, other identifier, unknown command.
 */
TEST(canopen_nmt, malformed)
{
    can_frame_event_tst *e_pst = NULL;

    boot();

    receive(CANOPEN_COB_NMT, 1u, CANOPEN_NMT_START, NODE_ID);
    receive(CANOPEN_COB_NMT, 3u, CANOPEN_NMT_START, NODE_ID);
    receive(0x001u, 2u, CANOPEN_NMT_START, NODE_ID);
    receive(CANOPEN_COB_NMT, 2u, 0x03u, NODE_ID);

    e_pst = CRF_NEW(SIG_CAN_RX);
    TEST_ASSERT_NOT_NULL(e_pst);
    memset(&e_pst->frame_st, 0, sizeof(e_pst->frame_st));
    e_pst->frame_st.header_un.bit_st.id_u11 = CANOPEN_COB_NMT;
    e_pst->frame_st.header_un.bit_st.rtr_u1 = 1u;
    e_pst->frame_st.header_un.bit_st.len_u4 = 2u;
    can_frame_set_byte(&e_pst->frame_st, 0u, CANOPEN_NMT_START);
    can_frame_set_byte(&e_pst->frame_st, 1u, NODE_ID);
    CRF_POST(e_pst, &canopen_st);
    run();

    TEST_ASSERT_NULL(app_event());
    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* reset_comm:
 *      Reset communication sends the boot-up message again and returns to
 *      pre-operational, without resetting the application.
 */
TEST(canopen_nmt, reset_comm)
{
    boot();
    nmt(CANOPEN_NMT_START, NODE_ID);
    clear_app_events();

    nmt(CANOPEN_NMT_RESET_COMM, NODE_ID);

    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_COMM, app_event()->sig);
    assert_state_event(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    TEST_ASSERT_NULL(app_event());

    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_INITIALISING);
}

/* reset_node:
 *      Reset node first reports the command, then resets the application and
 *      the communication, and sends the boot-up message; also from
 *      pre-operational, where the state stays the same but is reported again.
 */
TEST(canopen_nmt, reset_node)
{
    boot();

    nmt(CANOPEN_NMT_RESET_NODE, NODE_ID);

    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_NODE, app_event()->sig);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_APP, app_event()->sig);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_COMM, app_event()->sig);
    assert_state_event(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    TEST_ASSERT_NULL(app_event());

    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_heartbeat(0u, CANOPEN_NMT_STATE_INITIALISING);
}

/* reset_node_every_state:
 *      Reset node is reported from operational and stopped too, and also
 *      when it addresses all nodes.
 */
TEST(canopen_nmt, reset_node_every_state)
{
    boot();

    nmt(CANOPEN_NMT_START, NODE_ID);
    clear_app_events();
    nmt(CANOPEN_NMT_RESET_NODE, NODE_ID);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_NODE, app_event()->sig);
    clear_app_events();

    nmt(CANOPEN_NMT_STOP, NODE_ID);
    clear_app_events();
    nmt(CANOPEN_NMT_RESET_NODE, 0u);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_NODE, app_event()->sig);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_RESET_APP, app_event()->sig);
}

/* reset_restarts_heartbeat:
 *      After a reset the first heartbeat comes one full period after the
 *      boot-up message.
 */
TEST(canopen_nmt, reset_restarts_heartbeat)
{
    app_st.heartbeat_ms_u16 = 50u;
    boot();

    tick(30u);
    nmt(CANOPEN_NMT_RESET_COMM, NODE_ID);
    (void)flush_bus();

    tick(49u);
    TEST_ASSERT_EQUAL(0, flush_bus());

    tick(1u);
    TEST_ASSERT_EQUAL(1, flush_bus());
}

/** @brief Boot with the current (invalid) configuration and check that the node is silent. */
static void assert_silent_node(void)
{
    app_st.heartbeat_ms_u16 = 1u;

    crf_hsm_init(&canopen_st.super);
    run();
    clear_app_events();
    tick(10u);

    TEST_ASSERT_FALSE(canopen_st.config_valid_b);
    TEST_ASSERT_EQUAL(0, flush_bus());

    nmt(CANOPEN_NMT_START, 0u);
    nmt(CANOPEN_NMT_START, canopen_st.config_st.node_id_u16);
    nmt(CANOPEN_NMT_RESET_NODE, 0u);
    sdo_frame(CANOPEN_COB_SDO_RX + canopen_st.config_st.node_id_u16, CANOPEN_SDO_FRAME_LEN, 0u,
              REQ(0x40, 0x00, 0x10, 0x00));

    TEST_ASSERT_NULL(app_event());
    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* invalid_node_id:
 *      With a node id outside 1..127 the module stays silent: no boot-up, no
 *      heartbeat, and NMT commands and SDO requests are ignored.
 */
TEST(canopen_nmt, invalid_node_id)
{
    canopen_st.config_st.node_id_u16 = 128u;
    assert_silent_node();
}

/* zero_node_id:
 *      Node id 0 addresses all nodes in NMT, so it is not a valid node id.
 */
TEST(canopen_nmt, zero_node_id)
{
    canopen_st.config_st.node_id_u16 = 0u;
    assert_silent_node();
}

/* invalid_od:
 *      A dictionary that fails the check makes the node silent too.
 */
TEST(canopen_nmt, invalid_od)
{
    canopen_st.config_st.od_pst = duplicate_od_ast;
    assert_silent_node();
}

/* wide_heartbeat_time:
 *      A heartbeat time object that is not 2 bytes is ignored: the node boots
 *      but sends no heartbeat.
 */
TEST(canopen_nmt, wide_heartbeat_time)
{
    canopen_st.config_st.od_pst      = wide_heartbeat_od_ast;
    app_st.wide_heartbeat_ms_u32     = 1ul;

    boot();
    tick(10u);

    TEST_ASSERT_TRUE(canopen_st.config_valid_b);
    TEST_ASSERT_NULL(canopen_st.heartbeat_item_pst);
    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* pool_empty:
 *      A heartbeat that finds the pool empty is counted, not sent.
 */
TEST(canopen_nmt, pool_empty)
{
    void *events_apv[POOL_EVENT_CNT];

    app_st.heartbeat_ms_u16 = 1u;
    boot();

    for (uint16_t i = 0u; i < POOL_EVENT_CNT; i++)
    {
        events_apv[i] = pool_ast[0].new(&pool_ast[0]);
    }

    tick(1u);

    TEST_ASSERT_EQUAL(1, canopen_st.tx_fail_cnt_u16);
    TEST_ASSERT_EQUAL(0, flush_bus());

    (void)events_apv;
}

/* sdo_served:
 *      SDO requests are answered on 0x580 + node id in pre-operational and
 *      operational.
 */
TEST(canopen_nmt, sdo_served)
{
    app_st.device_type_u32 = 0x00020192ul;
    boot();

    sdo(REQ(0x40, 0x00, 0x10, 0x00));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x43, 0x00, 0x10, 0x00, 0x92, 0x01, 0x02, 0x00));

    nmt(CANOPEN_NMT_START, NODE_ID);
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);

    sdo(REQ(0x23, 0x17, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x80, 0x17, 0x10, 0x00, 0x12, 0x00, 0x07, 0x06));

    sdo(REQ(0x2b, 0x17, 0x10, 0x00, 0x2c, 0x01));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x60, 0x17, 0x10, 0x00));
    TEST_ASSERT_EQUAL(300u, app_st.heartbeat_ms_u16);

    TEST_ASSERT_NULL(app_event());
}

/* sdo_stopped:
 *      A stopped node does not answer SDO requests, and stopping ends a
 *      transfer.
 */
TEST(canopen_nmt, sdo_stopped)
{
    boot();

    sdo(REQ(0x40, 0x08, 0x10, 0x00));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x41, 0x08, 0x10, 0x00, 10, 0, 0, 0));

    nmt(CANOPEN_NMT_STOP, NODE_ID);
    sdo(REQ(0x60));
    sdo(REQ(0x40, 0x00, 0x10, 0x00));
    TEST_ASSERT_EQUAL(0, flush_bus());

    nmt(CANOPEN_NMT_START, NODE_ID);
    sdo(REQ(0x60));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x80, 0x00, 0x00, 0x00, 0x01, 0x00, 0x04, 0x05));
}

/* sdo_reset_comm:
 *      Reset communication ends a transfer.
 */
TEST(canopen_nmt, sdo_reset_comm)
{
    boot();

    sdo(REQ(0x40, 0x08, 0x10, 0x00));
    nmt(CANOPEN_NMT_RESET_COMM, NODE_ID);
    (void)flush_bus();

    sdo(REQ(0x60));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x80, 0x00, 0x00, 0x00, 0x01, 0x00, 0x04, 0x05));
}

/* sdo_other_frames:
 *      Frames for another node's server, of another length, or remote
 *      requests are not SDO requests.
 */
TEST(canopen_nmt, sdo_other_frames)
{
    boot();

    sdo_frame(CANOPEN_COB_SDO_RX + NODE_ID + 1u, CANOPEN_SDO_FRAME_LEN, 0u, REQ(0x40, 0, 0x10));
    sdo_frame(CANOPEN_COB_SDO_TX + NODE_ID, CANOPEN_SDO_FRAME_LEN, 0u, REQ(0x40, 0, 0x10));
    sdo_frame(CANOPEN_COB_SDO_RX + NODE_ID, 7u, 0u, REQ(0x40, 0, 0x10));
    sdo_frame(CANOPEN_COB_SDO_RX + NODE_ID, CANOPEN_SDO_FRAME_LEN, 1u, REQ(0x40, 0, 0x10));

    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* sdo_timeout:
 *      A segmented transfer the client leaves is aborted after
 *      CANOPEN_SDO_TIMEOUT_MS.
 */
TEST(canopen_nmt, sdo_timeout)
{
    boot();

    sdo(REQ(0x40, 0x08, 0x10, 0x00));
    (void)flush_bus();

    tick(CANOPEN_SDO_TIMEOUT_MS - 1u);
    TEST_ASSERT_EQUAL(0, flush_bus());

    tick(1u);
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_sdo_response(0u, REQ(0x80, 0x08, 0x10, 0x00, 0x00, 0x00, 0x04, 0x05));
}

/* sdo_pool_empty:
 *      A response that finds the pool empty is counted, not sent.
 */
TEST(canopen_nmt, sdo_pool_empty)
{
    can_frame_event_tst *e_pst      = NULL;
    void                *events_apv[POOL_EVENT_CNT];

    boot();

    e_pst = CRF_NEW(SIG_CAN_RX);
    TEST_ASSERT_NOT_NULL(e_pst);
    memset(&e_pst->frame_st, 0, sizeof(e_pst->frame_st));
    e_pst->frame_st.header_un.bit_st.id_u11 = CANOPEN_COB_SDO_RX + NODE_ID;
    e_pst->frame_st.header_un.bit_st.len_u4 = CANOPEN_SDO_FRAME_LEN;
    can_frame_set_byte(&e_pst->frame_st, 0u, 0x40u);
    can_frame_set_byte(&e_pst->frame_st, 2u, 0x10u);

    for (uint16_t i = 0u; i < POOL_EVENT_CNT - 1u; i++)
    {
        events_apv[i] = pool_ast[0].new(&pool_ast[0]);
    }

    CRF_POST(e_pst, &canopen_st);
    run();

    TEST_ASSERT_EQUAL(1, canopen_st.tx_fail_cnt_u16);
    TEST_ASSERT_EQUAL(0, flush_bus());

    (void)events_apv;
}

/** @brief The next application event must be SIG_CANOPEN_LIFE_GUARD with lost_b. */
static void assert_life_event(bool lost_b)
{
    const crf_event_tst *e_pst = app_event();

    TEST_ASSERT_NOT_NULL(e_pst);
    TEST_ASSERT_EQUAL_PTR(SIG_CANOPEN_LIFE_GUARD, e_pst->sig);
    TEST_ASSERT_EQUAL(lost_b, ((const canopen_life_guard_event_tst *)e_pst)->lost_b);
}

/* guard_answer:
 *      A guard request is answered in every NMT state with the state and a
 *      toggle bit that starts at 0 and alternates. The heartbeat does not
 *      change this.
 */
TEST(canopen_nmt, guard_answer)
{
    app_st.heartbeat_ms_u16 = 1000u;
    boot();

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_START, NODE_ID);
    guard(CANOPEN_NMT_STATE_OPERATIONAL);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_OPERATIONAL);

    nmt(CANOPEN_NMT_STOP, NODE_ID);
    guard(CANOPEN_NMT_STATE_STOPPED);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_STOPPED);

    // Only the state changes reach the application.
    assert_state_event(CANOPEN_NMT_STATE_OPERATIONAL);
    assert_state_event(CANOPEN_NMT_STATE_STOPPED);
    TEST_ASSERT_NULL(app_event());
}

/* guard_toggle_reset:
 *      A communication reset restarts the toggle bit at 0; other NMT
 *      commands do not.
 */
TEST(canopen_nmt, guard_toggle_reset)
{
    boot();

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_START, NODE_ID);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_OPERATIONAL);
    guard(CANOPEN_NMT_STATE_OPERATIONAL);

    nmt(CANOPEN_NMT_RESET_COMM, NODE_ID);
    (void)flush_bus();
    clear_app_events();
    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_RESET_NODE, NODE_ID);
    (void)flush_bus();
    clear_app_events();
    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
}

/* guard_other_frames:
 *      Data frames on the guarding COB-ID and remote frames for other nodes
 *      are not guard requests; the request's length does not matter.
 */
TEST(canopen_nmt, guard_other_frames)
{
    boot();

    sdo_frame(CANOPEN_COB_NODE_GUARD + NODE_ID, 1u, 0u, REQ(0));
    guard_request(CANOPEN_COB_NODE_GUARD + NODE_ID + 1u);
    guard_request(CANOPEN_COB_SDO_RX + NODE_ID);
    TEST_ASSERT_EQUAL(0, flush_bus());

    sdo_frame(CANOPEN_COB_NODE_GUARD + NODE_ID, 0u, 1u, REQ(0));
    TEST_ASSERT_EQUAL(1, flush_bus());
    assert_guard_answer(0u, CANOPEN_NMT_STATE_PRE_OPERATIONAL);
}

/* guard_invalid_config:
 *      A node with an invalid configuration does not answer.
 */
TEST(canopen_nmt, guard_invalid_config)
{
    canopen_st.config_st.node_id_u16 = 0u;
    crf_hsm_init(&canopen_st.super);
    run();
    (void)flush_bus();

    guard_request(CANOPEN_COB_NODE_GUARD);
    TEST_ASSERT_EQUAL(0, flush_bus());
}

/* life_guard:
 *      After the first request, no request within guard time * life time
 *      factor reports life guarding lost, once; the next request answers and
 *      reports it resumed.
 */
TEST(canopen_nmt, life_guard)
{
    app_st.guard_time_ms_u16 = 100u;
    app_st.life_factor_u8    = 3u;
    boot();

    // Not started before the first request.
    tick(1000u);
    TEST_ASSERT_NULL(app_event());

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    // Each request restarts the life time.
    tick(299u);
    guard(CANOPEN_GUARD_TOGGLE | CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    tick(299u);
    TEST_ASSERT_NULL(app_event());

    tick(1u);
    assert_life_event(true);

    tick(1000u);
    TEST_ASSERT_NULL(app_event());

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    assert_life_event(false);
    TEST_ASSERT_NULL(app_event());

    tick(300u);
    assert_life_event(true);
}

/* life_guard_off:
 *      A guard time or life time factor of 0 turns life guarding off, and a
 *      new value takes effect at once.
 */
TEST(canopen_nmt, life_guard_off)
{
    app_st.guard_time_ms_u16 = 100u;
    boot();

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    tick(1000u);
    TEST_ASSERT_NULL(app_event());

    app_st.life_factor_u8    = 2u;
    app_st.guard_time_ms_u16 = 0u;
    tick(1000u);
    TEST_ASSERT_NULL(app_event());

    app_st.guard_time_ms_u16 = 10u;
    tick(19u);
    TEST_ASSERT_NULL(app_event());
    tick(1u);
    assert_life_event(true);
}

/* life_guard_reset_comm:
 *      A communication reset stops life guarding until the next request.
 */
TEST(canopen_nmt, life_guard_reset_comm)
{
    app_st.guard_time_ms_u16 = 10u;
    app_st.life_factor_u8    = 1u;
    boot();

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);

    nmt(CANOPEN_NMT_RESET_COMM, NODE_ID);
    clear_app_events();
    tick(100u);
    TEST_ASSERT_NULL(app_event());

    (void)flush_bus();
    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
    tick(10u);
    assert_life_event(true);
}

/* guard_pool_empty:
 *      An answer that finds the pool empty is counted, not sent, and the
 *      toggle bit stays: the next answer has the toggle bit the lost one had.
 */
TEST(canopen_nmt, guard_pool_empty)
{
    can_frame_event_tst *e_pst      = NULL;
    void                *events_apv[POOL_EVENT_CNT];
    uint16_t            i;

    boot();

    e_pst = CRF_NEW(SIG_CAN_RX);
    TEST_ASSERT_NOT_NULL(e_pst);
    memset(&e_pst->frame_st, 0, sizeof(e_pst->frame_st));
    e_pst->frame_st.header_un.bit_st.id_u11 = CANOPEN_COB_NODE_GUARD + NODE_ID;
    e_pst->frame_st.header_un.bit_st.rtr_u1 = 1u;

    for (i = 0u; i < POOL_EVENT_CNT - 1u; i++)
    {
        events_apv[i] = pool_ast[0].new(&pool_ast[0]);
    }

    CRF_POST(e_pst, &canopen_st);
    run();

    TEST_ASSERT_EQUAL(1, canopen_st.tx_fail_cnt_u16);
    TEST_ASSERT_EQUAL(0, flush_bus());

    for (i = 0u; i < POOL_EVENT_CNT - 1u; i++)
    {
        TEST_ASSERT_TRUE(pool_ast[0].gc(&pool_ast[0], events_apv[i]));
    }

    guard(CANOPEN_NMT_STATE_PRE_OPERATIONAL);
}

TEST_GROUP_RUNNER(canopen_nmt)
{
    RUN_TEST_CASE(canopen_nmt, boot_up);
    RUN_TEST_CASE(canopen_nmt, heartbeat_off);
    RUN_TEST_CASE(canopen_nmt, heartbeat_period);
    RUN_TEST_CASE(canopen_nmt, commands);
    RUN_TEST_CASE(canopen_nmt, same_state);
    RUN_TEST_CASE(canopen_nmt, addressing);
    RUN_TEST_CASE(canopen_nmt, malformed);
    RUN_TEST_CASE(canopen_nmt, reset_comm);
    RUN_TEST_CASE(canopen_nmt, reset_node);
    RUN_TEST_CASE(canopen_nmt, reset_node_every_state);
    RUN_TEST_CASE(canopen_nmt, reset_restarts_heartbeat);
    RUN_TEST_CASE(canopen_nmt, invalid_node_id);
    RUN_TEST_CASE(canopen_nmt, zero_node_id);
    RUN_TEST_CASE(canopen_nmt, invalid_od);
    RUN_TEST_CASE(canopen_nmt, wide_heartbeat_time);
    RUN_TEST_CASE(canopen_nmt, pool_empty);
    RUN_TEST_CASE(canopen_nmt, sdo_served);
    RUN_TEST_CASE(canopen_nmt, sdo_stopped);
    RUN_TEST_CASE(canopen_nmt, sdo_reset_comm);
    RUN_TEST_CASE(canopen_nmt, sdo_other_frames);
    RUN_TEST_CASE(canopen_nmt, sdo_timeout);
    RUN_TEST_CASE(canopen_nmt, sdo_pool_empty);
    RUN_TEST_CASE(canopen_nmt, guard_answer);
    RUN_TEST_CASE(canopen_nmt, guard_toggle_reset);
    RUN_TEST_CASE(canopen_nmt, guard_other_frames);
    RUN_TEST_CASE(canopen_nmt, guard_invalid_config);
    RUN_TEST_CASE(canopen_nmt, life_guard);
    RUN_TEST_CASE(canopen_nmt, life_guard_off);
    RUN_TEST_CASE(canopen_nmt, life_guard_reset_comm);
    RUN_TEST_CASE(canopen_nmt, guard_pool_empty);
}
