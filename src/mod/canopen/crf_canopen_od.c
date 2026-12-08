/**
 * @file crf_canopen_od.c
 *
 * @brief CANopen object dictionary.
 */

#include <stddef.h>
#include <assert.h>
#include "mod/crf_canopen_od.h"

/** Size of the numbers canopen_od_get_value() and canopen_od_set_value() handle. */
#define CANOPEN_OD_VALUE_LEN_MAX        4u

/* The loops count objects in uint16_t and canopen_od_check() looks at one more
 * than CANOPEN_OD_ITEMS_MAX, so the limit must stay below 0xffff.
 */
typedef char canopen_od_items_max_check_ta[(CANOPEN_OD_ITEMS_MAX < 0xffffu) ? 1 : -1];

static unsigned char *canopen_od_data(const canopen_od_item_tst *item_pst);
static uint16_t canopen_od_read_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16);
static void canopen_od_write_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16,
                                  uint16_t val_u16);
static bool canopen_od_item_is_valid(const canopen_od_item_tst *item_pst);
static bool canopen_od_is_duplicate(const canopen_od_item_tst *od_ast, uint16_t idx_u16);

bool canopen_od_check(const canopen_od_item_tst *od_ast)
{
    if (NULL == od_ast) return false;

    for (uint16_t i = 0u; i <= CANOPEN_OD_ITEMS_MAX; i++)
    {
        if (NULL == od_ast[i].data_pv) return true; // The terminator.

        if (CANOPEN_OD_ITEMS_MAX == i) return false; // Too long, or no terminator.

        if (!canopen_od_item_is_valid(&od_ast[i])) return false;

        if (canopen_od_is_duplicate(od_ast, i)) return false;
    }

    assert(false); // Not reached: the loop returns at i == CANOPEN_OD_ITEMS_MAX.

    return false;
}

uint32_t canopen_od_lookup(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                           const canopen_od_item_tst **item_ppst)
{
    uint32_t abort_u32 = CANOPEN_ABORT_NO_OBJECT;

    assert(NULL != item_ppst);

    *item_ppst = NULL;

    if (NULL == od_ast) return CANOPEN_ABORT_NO_OBJECT;

    if (CANOPEN_OD_MUX_MAX < mux_u32) return CANOPEN_ABORT_NO_OBJECT;

    for (uint16_t i = 0u; i < CANOPEN_OD_ITEMS_MAX; i++)
    {
        if (NULL == od_ast[i].data_pv) break;

        if (mux_u32 == od_ast[i].mux_u32)
        {
            *item_ppst = &od_ast[i];

            return CANOPEN_ABORT_NONE;
        }

        if (CANOPEN_OD_INDEX(mux_u32) == CANOPEN_OD_INDEX(od_ast[i].mux_u32))
        {
            abort_u32 = CANOPEN_ABORT_NO_SUBINDEX;
        }
    }

    return abort_u32;
}

uint32_t canopen_od_check_read(const canopen_od_item_tst *item_pst)
{
    assert(NULL != item_pst);

    // The enum values are 0..3, so the casts keep them unchanged.
    if (0u == ((uint16_t)item_pst->access_en & (uint16_t)CANOPEN_OD_RO))
    {
        return CANOPEN_ABORT_WRITE_ONLY;
    }

    return CANOPEN_ABORT_NONE;
}

uint32_t canopen_od_check_write(const canopen_od_item_tst *item_pst, uint16_t len_u16)
{
    assert(NULL != item_pst);

    // The enum values are 0..3, so the casts keep them unchanged.
    if (0u == ((uint16_t)item_pst->access_en & (uint16_t)CANOPEN_OD_WO))
    {
        return CANOPEN_ABORT_READ_ONLY;
    }

    if (len_u16 > item_pst->len_u16) return CANOPEN_ABORT_LENGTH_HIGH;

    if ((len_u16 < item_pst->len_u16) && (!canopen_od_is_string(item_pst)))
    {
        return CANOPEN_ABORT_LENGTH_LOW;
    }

    return CANOPEN_ABORT_NONE;
}

bool canopen_od_is_string(const canopen_od_item_tst *item_pst)
{
    assert(NULL != item_pst);

    return (item_pst->chars_b && (CANOPEN_OD_VALUE_LEN_MAX < item_pst->len_u16));
}

uint16_t canopen_od_get_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16)
{
    assert(NULL != item_pst);
    assert(idx_u16 < item_pst->len_u16);

    if (NULL == item_pst) return 0u;

    if (idx_u16 >= item_pst->len_u16) return 0u;

    return canopen_od_read_byte(item_pst, idx_u16);
}

void canopen_od_set_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16, uint16_t val_u16)
{
    assert(NULL != item_pst);
    assert(idx_u16 < item_pst->len_u16);

    if (NULL == item_pst) return;

    if (idx_u16 >= item_pst->len_u16) return;

    canopen_od_write_byte(item_pst, idx_u16, val_u16);
}

bool canopen_od_get_value(const canopen_od_item_tst *item_pst, uint32_t *value_pu32)
{
    uint32_t value_u32 = 0ul;

    assert(NULL != item_pst);
    assert(NULL != value_pu32);

    if ((NULL == item_pst) || (NULL == value_pu32)) return false;

    if (CANOPEN_OD_VALUE_LEN_MAX < item_pst->len_u16) return false;

    // The variable has the type its size says: CANOPEN_OD_DEF is for numbers.
    if ((!item_pst->chars_b) && (2u == item_pst->len_u16))
    {
        value_u32 = *(const volatile uint16_t *)item_pst->data_pv;
    }
    else if ((!item_pst->chars_b) && (4u == item_pst->len_u16))
    {
        value_u32 = *(const volatile uint32_t *)item_pst->data_pv;
    }
    else
    {
        // 1-byte objects take one access here too; 3-byte and multi-char ones do not.
        for (uint16_t i = 0u; i < item_pst->len_u16; i++)
        {
            // A byte is 0..255, so it fits after the shift (at most 24 bits).
            value_u32 |= ((uint32_t)canopen_od_read_byte(item_pst, i)) << (8u * i);
        }
    }

    *value_pu32 = value_u32;

    return true;
}

bool canopen_od_set_value(const canopen_od_item_tst *item_pst, uint32_t value_u32)
{
    assert(NULL != item_pst);

    if (NULL == item_pst) return false;

    if (CANOPEN_OD_VALUE_LEN_MAX < item_pst->len_u16) return false;

    // The variable has the type its size says: CANOPEN_OD_DEF is for numbers.
    if ((!item_pst->chars_b) && (2u == item_pst->len_u16))
    {
        // The cast drops the bytes a 2-byte object cannot hold.
        *(volatile uint16_t *)canopen_od_data(item_pst) = (uint16_t)value_u32;
    }
    else if ((!item_pst->chars_b) && (4u == item_pst->len_u16))
    {
        *(volatile uint32_t *)canopen_od_data(item_pst) = value_u32;
    }
    else
    {
        // 1-byte objects take one access here too; 3-byte and multi-char ones do not.
        for (uint16_t i = 0u; i < item_pst->len_u16; i++)
        {
            // The shift leaves byte i in the low 8 bits; write_byte drops the rest.
            canopen_od_write_byte(item_pst, i, (uint16_t)(value_u32 >> (8u * i)));
        }
    }

    return true;
}

uint32_t canopen_od_read_u32(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                             uint32_t *value_pu32)
{
    const canopen_od_item_tst   *item_pst  = NULL;
    uint32_t                    abort_u32  = CANOPEN_ABORT_NONE;

    assert(NULL != value_pu32);

    abort_u32 = canopen_od_lookup(od_ast, mux_u32, &item_pst);

    if (CANOPEN_ABORT_NONE != abort_u32) return abort_u32;

    if (!canopen_od_get_value(item_pst, value_pu32)) return CANOPEN_ABORT_LENGTH;

    return CANOPEN_ABORT_NONE;
}

uint32_t canopen_od_write_u32(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                              uint32_t value_u32)
{
    const canopen_od_item_tst   *item_pst  = NULL;
    uint32_t                    abort_u32  = CANOPEN_ABORT_NONE;

    abort_u32 = canopen_od_lookup(od_ast, mux_u32, &item_pst);

    if (CANOPEN_ABORT_NONE != abort_u32) return abort_u32;

    if (!canopen_od_set_value(item_pst, value_u32)) return CANOPEN_ABORT_LENGTH;

    return CANOPEN_ABORT_NONE;
}

/**
 * @brief The variable of an object, as chars.
 *
 * The cast drops const: the variable of a writable object is never const (see
 * the header), and read-only objects are only read through it.
 */
static unsigned char *canopen_od_data(const canopen_od_item_tst *item_pst)
{
    return (unsigned char *)item_pst->data_pv;
}

/** @brief Byte idx_u16 of an object; the caller checks the index. */
static uint16_t canopen_od_read_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16)
{
    if (item_pst->chars_b)
    {
        // One byte per char: the mask drops the upper bits of a 16-bit char.
        return (uint16_t)(canopen_od_data(item_pst)[idx_u16] & 0xffu);
    }

    return CRF_BYTE(*canopen_od_data(item_pst), idx_u16);
}

/** @brief Write byte idx_u16 of an object; the caller checks the index. */
static void canopen_od_write_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16,
                                  uint16_t val_u16)
{
    if (item_pst->chars_b)
    {
        // One byte per char: the mask keeps the value in 0..255.
        canopen_od_data(item_pst)[idx_u16] = (unsigned char)(val_u16 & 0xffu);
    }
    else
    {
        CRF_BYTE(*canopen_od_data(item_pst), idx_u16) = (val_u16 & 0xffu);
    }
}

/** @brief Check the fields of one object (not the terminator). */
static bool canopen_od_item_is_valid(const canopen_od_item_tst *item_pst)
{
    assert(NULL != item_pst);

    if (0ul == item_pst->mux_u32) return false;

    if (CANOPEN_OD_MUX_MAX < item_pst->mux_u32) return false;

    if (0u == item_pst->len_u16) return false;

    if ((CANOPEN_OD_RO != item_pst->access_en)
        && (CANOPEN_OD_WO != item_pst->access_en)
        && (CANOPEN_OD_RW != item_pst->access_en))
    {
        return false;
    }

    return true;
}

/** @brief True if an object before od_ast[idx_u16] has the same multiplexor. */
static bool canopen_od_is_duplicate(const canopen_od_item_tst *od_ast, uint16_t idx_u16)
{
    for (uint16_t i = 0u; i < idx_u16; i++)
    {
        if (od_ast[i].mux_u32 == od_ast[idx_u16].mux_u32) return true;
    }

    return false;
}
