/**
 * @file ut_canopen_sdo_test.c
 *
 * @brief Tests of the SDO server protocol (crf_canopen_sdo.h), without the
 *        state machine.
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "mod/crf_canopen_sdo.h"

TEST_GROUP(canopen_sdo);

typedef struct test_app_tst
{
    uint32_t                    u32;
    uint16_t                    u16;
    uint8_t                     u8;
    uint8_t                     three_au8[3];
    char                        name_ac[10];        // Read only, 2 segments: 7 + 3.
    char                        buf_ac[14];         // Exactly 2 full segments.
    uint32_t                    ro_u32;
    uint16_t                    wo_u16;
} test_app_tst;

static test_app_tst             app_st;

static const canopen_od_item_tst od_ast[] =
{
    CANOPEN_OD_DEF(0x200000, app_st.u32,                CANOPEN_OD_RW),
    CANOPEN_OD_DEF(0x200100, app_st.u16,                CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200200, app_st.u8,           CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200300, app_st.three_au8,    CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200400, app_st.name_ac,      CANOPEN_OD_RO),
    CANOPEN_OD_DEF_CHARS(0x200500, app_st.buf_ac,       CANOPEN_OD_RW),
    CANOPEN_OD_DEF(0x200600, app_st.ro_u32,             CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x200700, app_st.wo_u16,             CANOPEN_OD_WO),
    CANOPEN_OD_DEF_TERMINATOR
};

static canopen_sdo_tst          sdo_st;
static can_frame_tst            resp_st;

/** @brief Serve the request in req_au8; returns what canopen_sdo_request() returned. */
static bool sdo(const uint8_t *req_au8)
{
    can_frame_tst req_st;

    memset(&req_st, 0, sizeof(req_st));
    req_st.header_un.bit_st.len_u4 = CANOPEN_SDO_FRAME_LEN;

    for (uint16_t i = 0u; i < CANOPEN_SDO_FRAME_LEN; i++)
    {
        can_frame_set_byte(&req_st, i, req_au8[i]);
    }

    memset(&resp_st, 0xa5, sizeof(resp_st));

    return canopen_sdo_request(&sdo_st, od_ast, &req_st, &resp_st);
}

/** @brief The response must be the 8 bytes in exp_au8. */
static void assert_resp(const uint8_t *exp_au8)
{
    TEST_ASSERT_EQUAL(CANOPEN_SDO_FRAME_LEN, resp_st.header_un.bit_st.len_u4);
    TEST_ASSERT_EQUAL(0, resp_st.header_un.bit_st.rtr_u1);

    for (uint16_t i = 0u; i < CANOPEN_SDO_FRAME_LEN; i++)
    {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(exp_au8[i], can_frame_get_byte(&resp_st, i), "byte");
    }
}

/** @brief Serve a request that must get the response exp_au8. */
static void exchange(const uint8_t *req_au8, const uint8_t *exp_au8)
{
    TEST_ASSERT_TRUE(sdo(req_au8));
    assert_resp(exp_au8);
}

/** @brief Serve a request that must be aborted with abort_u32 for index:subindex. */
static void assert_abort(const uint8_t *req_au8, uint16_t index_u16, uint16_t sub_u16,
                         uint32_t abort_u32)
{
    const uint8_t exp_au8[8] =
    {
        0x80u, index_u16 & 0xffu, index_u16 >> 8, sub_u16,
        abort_u32 & 0xffu, (abort_u32 >> 8) & 0xffu, (abort_u32 >> 16) & 0xffu, abort_u32 >> 24
    };

    exchange(req_au8, exp_au8);
    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

#define REQ(...)    ((const uint8_t[8]){__VA_ARGS__})

TEST_SETUP(canopen_sdo)
{
    memset(&app_st, 0, sizeof(app_st));
    memset(&sdo_st, 0x5a, sizeof(sdo_st));
    canopen_sdo_reset(&sdo_st);
}

TEST_TEAR_DOWN(canopen_sdo)
{
}

/* upload_expedited:
 *      Objects of 1..4 bytes are read in the initiate response, with n telling
 *      the unused bytes.
 */
TEST(canopen_sdo, upload_expedited)
{
    app_st.u32          = 0x11223344ul;
    app_st.u16          = 0xbeefu;
    app_st.u8           = 0x7fu;
    app_st.three_au8[0] = 0x01u;
    app_st.three_au8[1] = 0x02u;
    app_st.three_au8[2] = 0x03u;

    exchange(REQ(0x40, 0x00, 0x20, 0x00), REQ(0x43, 0x00, 0x20, 0x00, 0x44, 0x33, 0x22, 0x11));
    exchange(REQ(0x40, 0x01, 0x20, 0x00), REQ(0x4b, 0x01, 0x20, 0x00, 0xef, 0xbe));
    exchange(REQ(0x40, 0x02, 0x20, 0x00), REQ(0x4f, 0x02, 0x20, 0x00, 0x7f));
    exchange(REQ(0x40, 0x03, 0x20, 0x00), REQ(0x47, 0x03, 0x20, 0x00, 0x01, 0x02, 0x03));

    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

/* download_expedited:
 *      Writes of 1..4 bytes with the size given land in the variable.
 */
TEST(canopen_sdo, download_expedited)
{
    exchange(REQ(0x23, 0x00, 0x20, 0x00, 0x44, 0x33, 0x22, 0x11), REQ(0x60, 0x00, 0x20, 0x00));
    exchange(REQ(0x2b, 0x01, 0x20, 0x00, 0xef, 0xbe), REQ(0x60, 0x01, 0x20, 0x00));
    exchange(REQ(0x2f, 0x02, 0x20, 0x00, 0x7f), REQ(0x60, 0x02, 0x20, 0x00));
    exchange(REQ(0x27, 0x03, 0x20, 0x00, 0x01, 0x02, 0x03), REQ(0x60, 0x03, 0x20, 0x00));

    TEST_ASSERT_EQUAL_HEX32(0x11223344ul, app_st.u32);
    TEST_ASSERT_EQUAL_HEX16(0xbeefu, app_st.u16);
    TEST_ASSERT_EQUAL_HEX8(0x7fu, app_st.u8);
    TEST_ASSERT_EQUAL_HEX8(0x01u, app_st.three_au8[0]);
    TEST_ASSERT_EQUAL_HEX8(0x02u, app_st.three_au8[1]);
    TEST_ASSERT_EQUAL_HEX8(0x03u, app_st.three_au8[2]);
    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

/* download_expedited_no_size:
 *      Without a size the object takes as many bytes as it has.
 */
TEST(canopen_sdo, download_expedited_no_size)
{
    exchange(REQ(0x22, 0x01, 0x20, 0x00, 0xef, 0xbe, 0x55, 0x66), REQ(0x60, 0x01, 0x20, 0x00));

    TEST_ASSERT_EQUAL_HEX16(0xbeefu, app_st.u16);
}

/* download_expedited_length:
 *      A size that differs from the object's size is aborted, and the
 *      variable keeps its value.
 */
TEST(canopen_sdo, download_expedited_length)
{
    app_st.u16 = 0x1234u;

    assert_abort(REQ(0x23, 0x01, 0x20, 0x00, 1, 2, 3, 4), 0x2001u, 0u, CANOPEN_ABORT_LENGTH_HIGH);
    assert_abort(REQ(0x2f, 0x01, 0x20, 0x00, 1), 0x2001u, 0u, CANOPEN_ABORT_LENGTH_LOW);

    TEST_ASSERT_EQUAL_HEX16(0x1234u, app_st.u16);
}

/* access:
 *      Missing objects and forbidden accesses are aborted with their codes.
 */
TEST(canopen_sdo, access)
{
    app_st.ro_u32 = 7ul;

    assert_abort(REQ(0x40, 0x00, 0x30, 0x00), 0x3000u, 0u, CANOPEN_ABORT_NO_OBJECT);
    assert_abort(REQ(0x40, 0x00, 0x20, 0x01), 0x2000u, 1u, CANOPEN_ABORT_NO_SUBINDEX);
    assert_abort(REQ(0x23, 0x00, 0x30, 0x00), 0x3000u, 0u, CANOPEN_ABORT_NO_OBJECT);
    assert_abort(REQ(0x40, 0x07, 0x20, 0x00), 0x2007u, 0u, CANOPEN_ABORT_WRITE_ONLY);
    assert_abort(REQ(0x23, 0x06, 0x20, 0x00, 1, 2, 3, 4), 0x2006u, 0u, CANOPEN_ABORT_READ_ONLY);
    assert_abort(REQ(0x21, 0x06, 0x20, 0x00, 4), 0x2006u, 0u, CANOPEN_ABORT_READ_ONLY);

    TEST_ASSERT_EQUAL(7ul, app_st.ro_u32);
}

/* upload_segmented:
 *      Longer objects go in segments of 7 bytes with alternating toggle bits;
 *      the last one says how many bytes it does not use.
 */
TEST(canopen_sdo, upload_segmented)
{
    memcpy(app_st.name_ac, "ABCDEFGHIJ", 10u);

    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));
    exchange(REQ(0x60), REQ(0x00, 'A', 'B', 'C', 'D', 'E', 'F', 'G'));
    exchange(REQ(0x70), REQ(0x19, 'H', 'I', 'J'));

    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);

    // The transfer is over.
    assert_abort(REQ(0x60), 0u, 0u, CANOPEN_ABORT_COMMAND);
}

/* upload_segmented_full:
 *      A last segment of 7 bytes has n = 0.
 */
TEST(canopen_sdo, upload_segmented_full)
{
    memcpy(app_st.buf_ac, "abcdefghijklmn", 14u);

    exchange(REQ(0x40, 0x05, 0x20, 0x00), REQ(0x41, 0x05, 0x20, 0x00, 14, 0, 0, 0));
    exchange(REQ(0x60), REQ(0x00, 'a', 'b', 'c', 'd', 'e', 'f', 'g'));
    exchange(REQ(0x70), REQ(0x11, 'h', 'i', 'j', 'k', 'l', 'm', 'n'));

    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

/* upload_toggle:
 *      A segment request with the wrong toggle bit is aborted.
 */
TEST(canopen_sdo, upload_toggle)
{
    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));
    assert_abort(REQ(0x70), 0x2004u, 0u, CANOPEN_ABORT_TOGGLE);

    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));
    exchange(REQ(0x60), REQ(0x00));
    assert_abort(REQ(0x60), 0x2004u, 0u, CANOPEN_ABORT_TOGGLE);
}

/* download_segmented:
 *      A segmented download with the size given fills the object.
 */
TEST(canopen_sdo, download_segmented)
{
    exchange(REQ(0x21, 0x05, 0x20, 0x00, 14, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 'a', 'b', 'c', 'd', 'e', 'f', 'g'), REQ(0x20));
    exchange(REQ(0x11, 'h', 'i', 'j', 'k', 'l', 'm', 'n'), REQ(0x30));

    TEST_ASSERT_EQUAL_MEMORY("abcdefghijklmn", app_st.buf_ac, 14u);
    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

/* download_segmented_no_size:
 *      Without a size the length is checked at the last segment.
 */
TEST(canopen_sdo, download_segmented_no_size)
{
    exchange(REQ(0x20, 0x05, 0x20, 0x00), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 'a', 'b', 'c', 'd', 'e', 'f', 'g'), REQ(0x20));
    exchange(REQ(0x11, 'h', 'i', 'j', 'k', 'l', 'm', 'n'), REQ(0x30));

    TEST_ASSERT_EQUAL_MEMORY("abcdefghijklmn", app_st.buf_ac, 14u);
}

/* download_segmented_number:
 *      A number sent in segments is written in one go, after the last one.
 */
TEST(canopen_sdo, download_segmented_number)
{
    app_st.u32 = 0x55555555ul;

    exchange(REQ(0x21, 0x00, 0x20, 0x00, 4, 0, 0, 0), REQ(0x60, 0x00, 0x20, 0x00));
    exchange(REQ(0x0a, 0x44, 0x33), REQ(0x20));          // 2 bytes.

    TEST_ASSERT_EQUAL_HEX32(0x55555555ul, app_st.u32);

    exchange(REQ(0x1b, 0x22, 0x11), REQ(0x30));          // 2 bytes, last.

    TEST_ASSERT_EQUAL_HEX32(0x11223344ul, app_st.u32);
}

/* download_segmented_length:
 *      A size that differs from the object's, or segments that bring too
 *      much or too little, are aborted.
 */
TEST(canopen_sdo, download_segmented_length)
{
    assert_abort(REQ(0x21, 0x05, 0x20, 0x00, 15, 0, 0, 0), 0x2005u, 0u, CANOPEN_ABORT_LENGTH_HIGH);
    assert_abort(REQ(0x21, 0x00, 0x20, 0x00, 3, 0, 0, 0), 0x2000u, 0u, CANOPEN_ABORT_LENGTH_LOW);
    assert_abort(REQ(0x21, 0x05, 0x20, 0x00, 14, 0, 1, 0), 0x2005u, 0u, CANOPEN_ABORT_LENGTH_HIGH);

    exchange(REQ(0x20, 0x05, 0x20, 0x00), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 1, 2, 3, 4, 5, 6, 7), REQ(0x20));
    exchange(REQ(0x10, 1, 2, 3, 4, 5, 6, 7), REQ(0x30));
    assert_abort(REQ(0x0d, 1), 0x2005u, 0u, CANOPEN_ABORT_LENGTH_HIGH);

    // A number without a given size must still come whole.
    exchange(REQ(0x20, 0x00, 0x20, 0x00), REQ(0x60, 0x00, 0x20, 0x00));
    assert_abort(REQ(0x0b, 1, 2), 0x2000u, 0u, CANOPEN_ABORT_LENGTH_LOW);
}

/* download_segmented_small:
 *      Segmented writes of a number without a size, and of a 3-byte object,
 *      are collected and written after the last segment.
 */
TEST(canopen_sdo, download_segmented_small)
{
    exchange(REQ(0x20, 0x01, 0x20, 0x00), REQ(0x60, 0x01, 0x20, 0x00));
    exchange(REQ(0x0b, 0xef, 0xbe), REQ(0x20));

    TEST_ASSERT_EQUAL_HEX16(0xbeefu, app_st.u16);

    exchange(REQ(0x21, 0x03, 0x20, 0x00, 3, 0, 0, 0), REQ(0x60, 0x03, 0x20, 0x00));
    exchange(REQ(0x09, 0x01, 0x02, 0x03), REQ(0x20));

    TEST_ASSERT_EQUAL_HEX8(0x01u, app_st.three_au8[0]);
    TEST_ASSERT_EQUAL_HEX8(0x02u, app_st.three_au8[1]);
    TEST_ASSERT_EQUAL_HEX8(0x03u, app_st.three_au8[2]);
}

/* string_expedited:
 *      A string takes fewer bytes than its size; the rest is cleared.
 */
TEST(canopen_sdo, string_expedited)
{
    memset(app_st.buf_ac, 'x', sizeof(app_st.buf_ac));

    exchange(REQ(0x2b, 0x05, 0x20, 0x00, 'a', 'b'), REQ(0x60, 0x05, 0x20, 0x00));
    TEST_ASSERT_EQUAL_MEMORY("ab\0\0\0\0\0\0\0\0\0\0\0\0", app_st.buf_ac, 14u);

    exchange(REQ(0x22, 0x05, 0x20, 0x00, 'w', 'x', 'y', 'z'), REQ(0x60, 0x05, 0x20, 0x00));
    TEST_ASSERT_EQUAL_MEMORY("wxyz\0\0\0\0\0\0\0\0\0\0", app_st.buf_ac, 14u);
}

/* string_segmented:
 *      A string takes a shorter segmented write, with or without a size, and
 *      the rest is cleared; with a size the segments must match it.
 */
TEST(canopen_sdo, string_segmented)
{
    memset(app_st.buf_ac, 'x', sizeof(app_st.buf_ac));

    exchange(REQ(0x21, 0x05, 0x20, 0x00, 9, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 'a', 'b', 'c', 'd', 'e', 'f', 'g'), REQ(0x20));
    exchange(REQ(0x1b, 'h', 'i'), REQ(0x30));
    TEST_ASSERT_EQUAL_MEMORY("abcdefghi\0\0\0\0\0", app_st.buf_ac, 14u);

    memset(app_st.buf_ac, 'x', sizeof(app_st.buf_ac));

    exchange(REQ(0x20, 0x05, 0x20, 0x00), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x09, 'a', 'b', 'c'), REQ(0x20));
    TEST_ASSERT_EQUAL_MEMORY("abc\0\0\0\0\0\0\0\0\0\0\0", app_st.buf_ac, 14u);

    exchange(REQ(0x21, 0x05, 0x20, 0x00, 0, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x0f), REQ(0x20));
    TEST_ASSERT_EACH_EQUAL_HEX8(0u, app_st.buf_ac, 14u);

    exchange(REQ(0x21, 0x05, 0x20, 0x00, 9, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 1, 2, 3, 4, 5, 6, 7), REQ(0x20));
    assert_abort(REQ(0x11, 1, 2, 3, 4, 5, 6, 7), 0x2005u, 0u, CANOPEN_ABORT_LENGTH_HIGH);

    exchange(REQ(0x21, 0x05, 0x20, 0x00, 9, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    exchange(REQ(0x00, 1, 2, 3, 4, 5, 6, 7), REQ(0x20));
    assert_abort(REQ(0x1d, 1), 0x2005u, 0u, CANOPEN_ABORT_LENGTH_LOW);
}

/* download_toggle:
 *      A segment with the wrong toggle bit is aborted.
 */
TEST(canopen_sdo, download_toggle)
{
    exchange(REQ(0x21, 0x05, 0x20, 0x00, 14, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    assert_abort(REQ(0x10, 1, 2, 3, 4, 5, 6, 7), 0x2005u, 0u, CANOPEN_ABORT_TOGGLE);
}

/* wrong_segment:
 *      A segment request without a transfer, or for the other direction, is
 *      aborted.
 */
TEST(canopen_sdo, wrong_segment)
{
    assert_abort(REQ(0x00, 1, 2, 3, 4, 5, 6, 7), 0u, 0u, CANOPEN_ABORT_COMMAND);
    assert_abort(REQ(0x60), 0u, 0u, CANOPEN_ABORT_COMMAND);

    exchange(REQ(0x21, 0x05, 0x20, 0x00, 14, 0, 0, 0), REQ(0x60, 0x05, 0x20, 0x00));
    assert_abort(REQ(0x60), 0x2005u, 0u, CANOPEN_ABORT_COMMAND);

    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));
    assert_abort(REQ(0x00, 1, 2, 3, 4, 5, 6, 7), 0x2004u, 0u, CANOPEN_ABORT_COMMAND);
}

/* client_abort:
 *      An abort from the client ends the transfer and gets no response.
 */
TEST(canopen_sdo, client_abort)
{
    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));

    TEST_ASSERT_FALSE(sdo(REQ(0x80, 0x04, 0x20, 0x00, 0x00, 0x00, 0x04, 0x05)));
    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);
}

/* block_transfer:
 *      Block transfers and the unknown command specifier are refused.
 */
TEST(canopen_sdo, block_transfer)
{
    assert_abort(REQ(0xc2, 0x05, 0x20, 0x00, 14, 0, 0, 0), 0x2005u, 0u, CANOPEN_ABORT_COMMAND);
    assert_abort(REQ(0xa0, 0x04, 0x20, 0x00, 0x7f), 0x2004u, 0u, CANOPEN_ABORT_COMMAND);
    assert_abort(REQ(0xe0, 0x04, 0x20, 0x00), 0x2004u, 0u, CANOPEN_ABORT_COMMAND);
}

/* new_initiate:
 *      An initiate request ends the transfer in progress.
 */
TEST(canopen_sdo, new_initiate)
{
    app_st.u16 = 0xbeefu;

    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));
    exchange(REQ(0x40, 0x01, 0x20, 0x00), REQ(0x4b, 0x01, 0x20, 0x00, 0xef, 0xbe));

    assert_abort(REQ(0x60), 0u, 0u, CANOPEN_ABORT_COMMAND);
}

/* timeout:
 *      A segmented transfer without requests for CANOPEN_SDO_TIMEOUT_MS is
 *      aborted; each request restarts the time. Idle, nothing times out.
 */
TEST(canopen_sdo, timeout)
{
    for (uint16_t i = 0u; i < 2u * CANOPEN_SDO_TIMEOUT_MS; i++)
    {
        TEST_ASSERT_FALSE(canopen_sdo_tick(&sdo_st, &resp_st));
    }

    exchange(REQ(0x40, 0x04, 0x20, 0x00), REQ(0x41, 0x04, 0x20, 0x00, 10, 0, 0, 0));

    for (uint16_t i = 1u; i < CANOPEN_SDO_TIMEOUT_MS; i++)
    {
        TEST_ASSERT_FALSE(canopen_sdo_tick(&sdo_st, &resp_st));
    }

    exchange(REQ(0x60), REQ(0x00));

    for (uint16_t i = 1u; i < CANOPEN_SDO_TIMEOUT_MS; i++)
    {
        TEST_ASSERT_FALSE(canopen_sdo_tick(&sdo_st, &resp_st));
    }

    TEST_ASSERT_TRUE(canopen_sdo_tick(&sdo_st, &resp_st));
    assert_resp(REQ(0x80, 0x04, 0x20, 0x00, 0x00, 0x00, 0x04, 0x05));
    TEST_ASSERT_EQUAL(CANOPEN_SDO_IDLE, sdo_st.state_en);

    TEST_ASSERT_FALSE(canopen_sdo_tick(&sdo_st, &resp_st));
}

TEST_GROUP_RUNNER(canopen_sdo)
{
    RUN_TEST_CASE(canopen_sdo, upload_expedited);
    RUN_TEST_CASE(canopen_sdo, download_expedited);
    RUN_TEST_CASE(canopen_sdo, download_expedited_no_size);
    RUN_TEST_CASE(canopen_sdo, download_expedited_length);
    RUN_TEST_CASE(canopen_sdo, access);
    RUN_TEST_CASE(canopen_sdo, upload_segmented);
    RUN_TEST_CASE(canopen_sdo, upload_segmented_full);
    RUN_TEST_CASE(canopen_sdo, upload_toggle);
    RUN_TEST_CASE(canopen_sdo, download_segmented);
    RUN_TEST_CASE(canopen_sdo, download_segmented_no_size);
    RUN_TEST_CASE(canopen_sdo, download_segmented_number);
    RUN_TEST_CASE(canopen_sdo, download_segmented_length);
    RUN_TEST_CASE(canopen_sdo, download_segmented_small);
    RUN_TEST_CASE(canopen_sdo, string_expedited);
    RUN_TEST_CASE(canopen_sdo, string_segmented);
    RUN_TEST_CASE(canopen_sdo, download_toggle);
    RUN_TEST_CASE(canopen_sdo, wrong_segment);
    RUN_TEST_CASE(canopen_sdo, client_abort);
    RUN_TEST_CASE(canopen_sdo, block_transfer);
    RUN_TEST_CASE(canopen_sdo, new_initiate);
    RUN_TEST_CASE(canopen_sdo, timeout);
}
