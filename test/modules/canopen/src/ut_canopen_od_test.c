/**
 * @file ut_canopen_od_test.c
 *
 * @brief Tests of the CANopen object dictionary.
 */

#include <stdint.h>
#include <string.h>
#include "unity_fixture.h"
#include "mod/crf_canopen_od.h"

TEST_GROUP(canopen_od);

typedef struct test_app_tst
{
    uint32_t                    device_type_u32;
    uint16_t                    heartbeat_ms_u16;
    int16_t                     offset_s16;
    uint8_t                     mode_u8;
    uint8_t                     command_u8;
    char                        name_ac[6];
    char                        label_ac[8];
    char                        code_ac[3];
    uint8_t                     guard_u8;   // Must stay 0: nothing may write past code_ac.
} test_app_tst;

static test_app_tst             app_st;
static const uint32_t           serial_u32 = 0x12345678ul;

static const canopen_od_item_tst od_ast[] =
{
    CANOPEN_OD_DEF(0x100000, app_st.device_type_u32,  CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x101700, app_st.heartbeat_ms_u16, CANOPEN_OD_RW),
    CANOPEN_OD_DEF(0x101804, serial_u32,              CANOPEN_OD_RO),
    CANOPEN_OD_DEF(0x200001, app_st.offset_s16,       CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200002, app_st.mode_u8,    CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200003, app_st.command_u8, CANOPEN_OD_WO),
    CANOPEN_OD_DEF_CHARS(0x200100, app_st.name_ac,    CANOPEN_OD_RO),
    CANOPEN_OD_DEF_CHARS(0x200101, app_st.code_ac,    CANOPEN_OD_RW),
    CANOPEN_OD_DEF_CHARS(0x200102, app_st.label_ac,   CANOPEN_OD_RW),
    CANOPEN_OD_DEF_TERMINATOR
};

/** @brief Find an object that must exist. */
static const canopen_od_item_tst *find(uint32_t mux_u32)
{
    const canopen_od_item_tst *item_pst = NULL;

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_lookup(od_ast, mux_u32, &item_pst));
    TEST_ASSERT_NOT_NULL(item_pst);

    return item_pst;
}

TEST_SETUP(canopen_od)
{
    memset(&app_st, 0, sizeof(app_st));
}

TEST_TEAR_DOWN(canopen_od)
{
}

/* mux:
 *      The multiplexor packs the index above the subindex.
 */
TEST(canopen_od, mux)
{
    TEST_ASSERT_EQUAL_HEX32(0x101804ul, CANOPEN_OD_MUX(0x1018u, 0x04u));
    TEST_ASSERT_EQUAL_HEX16(0x1018u, CANOPEN_OD_INDEX(0x101804ul));
    TEST_ASSERT_EQUAL_HEX16(0x04u, CANOPEN_OD_SUBINDEX(0x101804ul));
}

/* sizes:
 *      A number's size is its variable's size in bytes; a chars object has one
 *      byte per char.
 */
TEST(canopen_od, sizes)
{
    TEST_ASSERT_EQUAL(4, find(0x100000)->len_u16);
    TEST_ASSERT_EQUAL(2, find(0x101700)->len_u16);
    TEST_ASSERT_EQUAL(1, find(0x200002)->len_u16);
    TEST_ASSERT_EQUAL(6, find(0x200100)->len_u16);
    TEST_ASSERT_FALSE(find(0x101700)->chars_b);
    TEST_ASSERT_TRUE(find(0x200100)->chars_b);
}

/* check_valid:
 *      A well formed list passes the check.
 */
TEST(canopen_od, check_valid)
{
    TEST_ASSERT_TRUE(canopen_od_check(od_ast));
}

/* check_invalid:
 *      Duplicates, empty objects, bad multiplexors and bad access values are
 *      rejected.
 */
TEST(canopen_od, check_invalid)
{
    const canopen_od_item_tst duplicate_ast[] =
    {
        CANOPEN_OD_DEF(0x200001, app_st.offset_s16, CANOPEN_OD_RW),
        CANOPEN_OD_DEF(0x200001, app_st.mode_u8,    CANOPEN_OD_RW),
        CANOPEN_OD_DEF_TERMINATOR
    };
    const canopen_od_item_tst empty_ast[] =
    {
        { 0x200001, &app_st.mode_u8, 0u, CANOPEN_OD_RW, true },
        CANOPEN_OD_DEF_TERMINATOR
    };
    const canopen_od_item_tst zero_mux_ast[] =
    {
        CANOPEN_OD_DEF(0x000000, app_st.mode_u8, CANOPEN_OD_RW),
        CANOPEN_OD_DEF_TERMINATOR
    };
    const canopen_od_item_tst big_mux_ast[] =
    {
        CANOPEN_OD_DEF(0x1000000, app_st.mode_u8, CANOPEN_OD_RW),
        CANOPEN_OD_DEF_TERMINATOR
    };
    const canopen_od_item_tst no_access_ast[] =
    {
        CANOPEN_OD_DEF(0x200001, app_st.mode_u8, CANOPEN_OD_NONE),
        CANOPEN_OD_DEF_TERMINATOR
    };

    TEST_ASSERT_FALSE(canopen_od_check(NULL));
    TEST_ASSERT_FALSE(canopen_od_check(duplicate_ast));
    TEST_ASSERT_FALSE(canopen_od_check(empty_ast));
    TEST_ASSERT_FALSE(canopen_od_check(zero_mux_ast));
    TEST_ASSERT_FALSE(canopen_od_check(big_mux_ast));
    TEST_ASSERT_FALSE(canopen_od_check(no_access_ast));
}

/* lookup:
 *      An existing object is found; a missing one reports whether its index
 *      exists.
 */
TEST(canopen_od, lookup)
{
    const canopen_od_item_tst *item_pst = od_ast;

    TEST_ASSERT_EQUAL_PTR(&od_ast[2], find(0x101804));

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_SUBINDEX,
                            canopen_od_lookup(od_ast, 0x101801, &item_pst));
    TEST_ASSERT_NULL(item_pst);

    item_pst = od_ast;
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_OBJECT,
                            canopen_od_lookup(od_ast, 0x300000, &item_pst));
    TEST_ASSERT_NULL(item_pst);

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_OBJECT, canopen_od_lookup(NULL, 0x100000, &item_pst));

    // Index 0x2000 exists, but a multiplexor above 24 bits is no object at all.
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_OBJECT,
                            canopen_od_lookup(od_ast, 0x1200001ul, &item_pst));
}

/* access:
 *      Reads need RO or RW, writes need WO or RW and the exact size; only
 *      strings (chars objects over 4 bytes) take fewer bytes.
 */
TEST(canopen_od, access)
{
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_read(find(0x100000)));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_read(find(0x101700)));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_WRITE_ONLY, canopen_od_check_read(find(0x200003)));

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_READ_ONLY, canopen_od_check_write(find(0x100000), 4u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_write(find(0x101700), 2u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_write(find(0x200003), 1u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH_HIGH, canopen_od_check_write(find(0x101700), 3u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH_LOW, canopen_od_check_write(find(0x101700), 1u));

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH_LOW, canopen_od_check_write(find(0x200101), 2u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_write(find(0x200102), 0u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_write(find(0x200102), 3u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_check_write(find(0x200102), 8u));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH_HIGH, canopen_od_check_write(find(0x200102), 9u));

    TEST_ASSERT_FALSE(canopen_od_is_string(find(0x200002)));
    TEST_ASSERT_FALSE(canopen_od_is_string(find(0x200101)));
    TEST_ASSERT_FALSE(canopen_od_is_string(find(0x101804)));
    TEST_ASSERT_TRUE(canopen_od_is_string(find(0x200100)));
    TEST_ASSERT_TRUE(canopen_od_is_string(find(0x200102)));
}

/* bytes:
 *      Bytes are numbered in CANopen (little-endian) order, for numbers and
 *      strings alike, and writing one byte leaves the others alone.
 */
TEST(canopen_od, bytes)
{
    app_st.heartbeat_ms_u16 = 0x1234u;
    app_st.offset_s16       = -2;
    memcpy(app_st.name_ac, "ABC", 4u);

    TEST_ASSERT_EQUAL_HEX16(0x34, canopen_od_get_byte(find(0x101700), 0u));
    TEST_ASSERT_EQUAL_HEX16(0x12, canopen_od_get_byte(find(0x101700), 1u));
    TEST_ASSERT_EQUAL_HEX16(0xfe, canopen_od_get_byte(find(0x200001), 0u));
    TEST_ASSERT_EQUAL_HEX16(0xff, canopen_od_get_byte(find(0x200001), 1u));
    TEST_ASSERT_EQUAL_HEX16('A', canopen_od_get_byte(find(0x200100), 0u));
    TEST_ASSERT_EQUAL_HEX16('C', canopen_od_get_byte(find(0x200100), 2u));
    TEST_ASSERT_EQUAL_HEX16(0x78, canopen_od_get_byte(find(0x101804), 0u));

    canopen_od_set_byte(find(0x101700), 1u, 0x1abu);

    TEST_ASSERT_EQUAL_HEX16(0xab34u, app_st.heartbeat_ms_u16);
}

/* byte_out_of_range:
 *      An index past the object reads 0 and writes nothing.
 */
TEST(canopen_od, byte_out_of_range)
{
    memcpy(app_st.code_ac, "xyz", 3u);

    TEST_ASSERT_EQUAL_HEX16(0, canopen_od_get_byte(find(0x200101), 3u));

    canopen_od_set_byte(find(0x200101), 3u, 0x55u);

    TEST_ASSERT_EQUAL_HEX8(0, app_st.guard_u8);
    TEST_ASSERT_EQUAL_MEMORY("xyz", app_st.code_ac, 3u);
}

/* values:
 *      Objects up to 4 bytes read and write as numbers: zero-extended on read,
 *      truncated on write, multi-char ones in CANopen byte order. Longer
 *      objects are refused.
 */
TEST(canopen_od, values)
{
    uint32_t value_u32 = 0ul;

    app_st.offset_s16 = -2;
    memcpy(app_st.code_ac, "abc", 3u);

    TEST_ASSERT_TRUE(canopen_od_get_value(find(0x200001), &value_u32));
    TEST_ASSERT_EQUAL_HEX32(0x0000fffeul, value_u32);

    TEST_ASSERT_TRUE(canopen_od_get_value(find(0x200101), &value_u32));
    TEST_ASSERT_EQUAL_HEX32(0x00636261ul, value_u32);

    TEST_ASSERT_TRUE(canopen_od_set_value(find(0x200001), 0x00017fffu));
    TEST_ASSERT_EQUAL_INT16(0x7fff, app_st.offset_s16);

    TEST_ASSERT_TRUE(canopen_od_set_value(find(0x200101), 0x44434241ul));
    TEST_ASSERT_EQUAL_MEMORY("ABC", app_st.code_ac, 3u);
    TEST_ASSERT_EQUAL_HEX8(0, app_st.guard_u8);

    TEST_ASSERT_TRUE(canopen_od_set_value(find(0x100000), 0x01020304ul));
    TEST_ASSERT_EQUAL_HEX32(0x01020304ul, app_st.device_type_u32);

    value_u32 = 7ul;
    TEST_ASSERT_FALSE(canopen_od_get_value(find(0x200100), &value_u32));
    TEST_ASSERT_EQUAL(7, value_u32);
    TEST_ASSERT_FALSE(canopen_od_set_value(find(0x200100), 0ul));
}

/* read_u32:
 *      Objects up to 4 bytes read as zero-extended numbers; longer ones and
 *      missing ones are refused without writing the result.
 */
TEST(canopen_od, read_u32)
{
    uint32_t value_u32 = 0ul;

    app_st.heartbeat_ms_u16 = 0xfffeu;

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_read_u32(od_ast, 0x101804, &value_u32));
    TEST_ASSERT_EQUAL_HEX32(0x12345678ul, value_u32);

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_read_u32(od_ast, 0x101700, &value_u32));
    TEST_ASSERT_EQUAL_HEX32(0x0000fffeul, value_u32);

    value_u32 = 7ul;
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH, canopen_od_read_u32(od_ast, 0x200100, &value_u32));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_OBJECT,
                            canopen_od_read_u32(od_ast, 0x300000, &value_u32));
    TEST_ASSERT_EQUAL(7, value_u32);
}

/* write_u32:
 *      The module can write read-only objects; bytes beyond the object's size
 *      are dropped, also for 1-char objects.
 */
TEST(canopen_od, write_u32)
{
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE,
                            canopen_od_write_u32(od_ast, 0x100000, 0xa1b2c3d4ul));
    TEST_ASSERT_EQUAL_HEX32(0xa1b2c3d4ul, app_st.device_type_u32);

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE,
                            canopen_od_write_u32(od_ast, 0x101700, 0x00051234ul));
    TEST_ASSERT_EQUAL_HEX16(0x1234u, app_st.heartbeat_ms_u16);

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NONE, canopen_od_write_u32(od_ast, 0x200002, 0x1ffu));
    TEST_ASSERT_EQUAL_HEX8(0xffu, app_st.mode_u8);
    TEST_ASSERT_EQUAL_HEX8(0x00u, app_st.command_u8);

    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_LENGTH, canopen_od_write_u32(od_ast, 0x200100, 0ul));
    TEST_ASSERT_EQUAL_HEX32(CANOPEN_ABORT_NO_SUBINDEX, canopen_od_write_u32(od_ast, 0x200004, 0ul));
}

TEST_GROUP_RUNNER(canopen_od)
{
    RUN_TEST_CASE(canopen_od, mux);
    RUN_TEST_CASE(canopen_od, sizes);
    RUN_TEST_CASE(canopen_od, check_valid);
    RUN_TEST_CASE(canopen_od, check_invalid);
    RUN_TEST_CASE(canopen_od, lookup);
    RUN_TEST_CASE(canopen_od, access);
    RUN_TEST_CASE(canopen_od, bytes);
    RUN_TEST_CASE(canopen_od, byte_out_of_range);
    RUN_TEST_CASE(canopen_od, values);
    RUN_TEST_CASE(canopen_od, read_u32);
    RUN_TEST_CASE(canopen_od, write_u32);
}
