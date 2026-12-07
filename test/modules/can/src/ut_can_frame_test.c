/**
 * @file ut_can_frame_test.c
 *
 * @brief Tests of the CAN frame layout, the byte helpers and CRF_BYTE.
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "crf.h"
#include "mod/crf_can_if.h"

TEST_GROUP(can_frame);

static can_frame_tst frame_st;

TEST_SETUP(can_frame)
{
    memset(&frame_st, 0, sizeof(frame_st));
}

TEST_TEAR_DOWN(can_frame)
{
}

/* byte_size:
 *      CRF_BYTE_SIZEOF counts 8-bit bytes.
 */
TEST(can_frame, byte_size)
{
    uint16_t    value_u16 = 0u;
    uint32_t    value_u32 = 0u;

    TEST_ASSERT_EQUAL(2, CRF_BYTE_SIZEOF(value_u16));
    TEST_ASSERT_EQUAL(4, CRF_BYTE_SIZEOF(value_u32));
    TEST_ASSERT_EQUAL(12, CRF_BYTE_SIZEOF(frame_st));
}

/* byte_order:
 *      CRF_BYTE indexes the bytes of an object from the least significant one
 *      on little-endian targets, and it can be written.
 */
TEST(can_frame, byte_order)
{
    uint32_t value_u32 = 0x44332211ul;

    TEST_ASSERT_EQUAL_HEX8(0x11, CRF_BYTE(value_u32, 0));
    TEST_ASSERT_EQUAL_HEX8(0x44, CRF_BYTE(value_u32, 3));

    CRF_BYTE(value_u32, 1) = 0xaau;

    TEST_ASSERT_EQUAL_HEX32(0x4433aa11ul, value_u32);
}

/* set_get_bytes:
 *      Every data byte can be written and read back, without touching the
 *      others.
 */
TEST(can_frame, set_get_bytes)
{
    for (uint16_t i = 0u; i < CAN_FRAME_DATA_MAX; i++)
    {
        can_frame_set_byte(&frame_st, i, (uint16_t)(0x10u + i)); // 0x10..0x17.
    }

    for (uint16_t i = 0u; i < CAN_FRAME_DATA_MAX; i++)
    {
        TEST_ASSERT_EQUAL_HEX16(0x10u + i, can_frame_get_byte(&frame_st, i));
    }

    can_frame_set_byte(&frame_st, 5u, 0x1ffu);

    TEST_ASSERT_EQUAL_HEX16(0xff, can_frame_get_byte(&frame_st, 5u));
    TEST_ASSERT_EQUAL_HEX16(0x14, can_frame_get_byte(&frame_st, 4u));
    TEST_ASSERT_EQUAL_HEX16(0x16, can_frame_get_byte(&frame_st, 6u));
}

/* data_layout:
 *      Byte n is bits 8n+7..8n of mdl (n < 4) or mdh (n >= 4), and the named
 *      bit-fields agree with the byte helpers.
 */
TEST(can_frame, data_layout)
{
    for (uint16_t i = 0u; i < CAN_FRAME_DATA_MAX; i++)
    {
        can_frame_set_byte(&frame_st, i, (uint16_t)(0x10u + i)); // 0x10..0x17.
    }

    TEST_ASSERT_EQUAL_HEX32(0x13121110ul, frame_st.mdl_un.all_u32);
    TEST_ASSERT_EQUAL_HEX32(0x17161514ul, frame_st.mdh_un.all_u32);

    TEST_ASSERT_EQUAL_HEX8(0x10, frame_st.mdl_un.bit_st.d0_u8);
    TEST_ASSERT_EQUAL_HEX8(0x13, frame_st.mdl_un.bit_st.d3_u8);
    TEST_ASSERT_EQUAL_HEX8(0x14, frame_st.mdh_un.bit_st.d4_u8);
    TEST_ASSERT_EQUAL_HEX8(0x17, frame_st.mdh_un.bit_st.d7_u8);
}

/* header_fields:
 *      The header fields hold their full ranges independently.
 */
TEST(can_frame, header_fields)
{
    frame_st.header_un.bit_st.id_u11 = CAN_FRAME_ID_MAX;
    frame_st.header_un.bit_st.rtr_u1 = 1u;
    frame_st.header_un.bit_st.len_u4 = CAN_FRAME_DATA_MAX;

    TEST_ASSERT_EQUAL_HEX16(0x7ff, frame_st.header_un.bit_st.id_u11);
    TEST_ASSERT_EQUAL(1, frame_st.header_un.bit_st.rtr_u1);
    TEST_ASSERT_EQUAL(8, frame_st.header_un.bit_st.len_u4);
    TEST_ASSERT_EQUAL(0, frame_st.header_un.bit_st.reserved_u16);

    frame_st.header_un.bit_st.rtr_u1 = 0u;

    TEST_ASSERT_EQUAL_HEX16(0x7ff, frame_st.header_un.bit_st.id_u11);
    TEST_ASSERT_EQUAL(8, frame_st.header_un.bit_st.len_u4);
}

TEST_GROUP_RUNNER(can_frame)
{
    RUN_TEST_CASE(can_frame, byte_size);
    RUN_TEST_CASE(can_frame, byte_order);
    RUN_TEST_CASE(can_frame, set_get_bytes);
    RUN_TEST_CASE(can_frame, data_layout);
    RUN_TEST_CASE(can_frame, header_fields);
}
