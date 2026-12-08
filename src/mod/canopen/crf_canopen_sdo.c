/**
 * @file crf_canopen_sdo.c
 *
 * @brief CANopen SDO server: expedited and segmented transfers.
 *
 * Byte 0 of every SDO frame is the command specifier; bytes 1..3 of initiate
 * and abort frames are the index (little-endian) and the subindex.
 */

#include <stddef.h>
#include <assert.h>
#include "mod/crf_canopen_sdo.h"

/** Client command specifier: bits 7..5 of byte 0 of a request. */
#define CANOPEN_SDO_CCS(cmd)                    ((cmd) >> 5)
#define CANOPEN_SDO_CCS_DOWNLOAD_SEGMENT        0u
#define CANOPEN_SDO_CCS_INITIATE_DOWNLOAD       1u
#define CANOPEN_SDO_CCS_INITIATE_UPLOAD         2u
#define CANOPEN_SDO_CCS_UPLOAD_SEGMENT          3u
#define CANOPEN_SDO_CCS_ABORT                   4u

/** Server command specifiers: byte 0 of a response, before the flags. */
#define CANOPEN_SDO_SCS_UPLOAD_SEGMENT          0x00u
#define CANOPEN_SDO_SCS_DOWNLOAD_SEGMENT        0x20u
#define CANOPEN_SDO_SCS_INITIATE_UPLOAD         0x40u
#define CANOPEN_SDO_SCS_INITIATE_DOWNLOAD       0x60u
#define CANOPEN_SDO_SCS_ABORT                   0x80u

/** Flags of the command byte. */
#define CANOPEN_SDO_EXPEDITED                   0x02u   // e: the data is in this frame.
#define CANOPEN_SDO_SIZE                        0x01u   // s: the size is given.
#define CANOPEN_SDO_LAST                        0x01u   // c: last segment.
#define CANOPEN_SDO_TOGGLE(cmd)                 (((cmd) >> 4) & 1u)

/** n of an expedited initiate frame: bytes 4..7 that hold no data. */
#define CANOPEN_SDO_EXPEDITED_N(cmd)            (((cmd) >> 2) & 3u)

/** n of a segment frame: bytes 1..7 that hold no data. */
#define CANOPEN_SDO_SEGMENT_N(cmd)              (((cmd) >> 1) & 7u)

/** Data bytes of an expedited frame and of a segment. */
#define CANOPEN_SDO_EXPEDITED_LEN               4u
#define CANOPEN_SDO_SEGMENT_LEN                 7u

/* The timer counts in uint16_t, and a timeout of 0 would abort at the first tick. */
typedef char canopen_sdo_timeout_check_ta[((1u <= CANOPEN_SDO_TIMEOUT_MS)
                                           && (0xffffu >= CANOPEN_SDO_TIMEOUT_MS)) ? 1 : -1];

static bool canopen_sdo_initiate_download(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                                          const can_frame_tst *req_pst, can_frame_tst *resp_pst);
static bool canopen_sdo_download_segment(canopen_sdo_tst *self, const can_frame_tst *req_pst,
                                         can_frame_tst *resp_pst);
static bool canopen_sdo_initiate_upload(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                                        const can_frame_tst *req_pst, can_frame_tst *resp_pst);
static bool canopen_sdo_upload_segment(canopen_sdo_tst *self, const can_frame_tst *req_pst,
                                       can_frame_tst *resp_pst);
static bool canopen_sdo_abort(canopen_sdo_tst *self, can_frame_tst *resp_pst, uint32_t mux_u32,
                              uint32_t abort_u32);
static void canopen_sdo_response(can_frame_tst *resp_pst, uint16_t cmd_u16, uint32_t mux_u32);
static void canopen_sdo_clear_tail(const canopen_od_item_tst *item_pst, uint16_t from_u16);
static uint32_t canopen_sdo_get_mux(const can_frame_tst *frame_pst);
static uint32_t canopen_sdo_get_u32(const can_frame_tst *frame_pst);
static void canopen_sdo_set_u32(can_frame_tst *frame_pst, uint32_t value_u32);

void canopen_sdo_reset(canopen_sdo_tst *self)
{
    assert(NULL != self);

    self->state_en   = CANOPEN_SDO_IDLE;
    self->item_pst   = NULL;
    self->mux_u32    = 0ul;
    self->value_u32    = 0ul;
    self->size_u16     = 0u;
    self->size_given_b = false;
    self->offset_u16   = 0u;
    self->toggle_u16 = 0u;
    self->timer_u16  = 0u;
}

bool canopen_sdo_request(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                         const can_frame_tst *req_pst, can_frame_tst *resp_pst)
{
    uint16_t cmd_u16 = 0u;

    assert(NULL != self);
    assert(NULL != req_pst);
    assert(NULL != resp_pst);

    self->timer_u16 = 0u;

    cmd_u16 = can_frame_get_byte(req_pst, 0u);

    switch (CANOPEN_SDO_CCS(cmd_u16))
    {
        case CANOPEN_SDO_CCS_DOWNLOAD_SEGMENT:
            return canopen_sdo_download_segment(self, req_pst, resp_pst);

        case CANOPEN_SDO_CCS_INITIATE_DOWNLOAD:
            return canopen_sdo_initiate_download(self, od_ast, req_pst, resp_pst);

        case CANOPEN_SDO_CCS_INITIATE_UPLOAD:
            return canopen_sdo_initiate_upload(self, od_ast, req_pst, resp_pst);

        case CANOPEN_SDO_CCS_UPLOAD_SEGMENT:
            return canopen_sdo_upload_segment(self, req_pst, resp_pst);

        case CANOPEN_SDO_CCS_ABORT:
            canopen_sdo_reset(self);
            return false;

        default:
            // Block transfers (5, 6) and 7. Block initiate frames carry the multiplexor.
            return canopen_sdo_abort(self, resp_pst, canopen_sdo_get_mux(req_pst),
                                     CANOPEN_ABORT_COMMAND);
    }
}

bool canopen_sdo_tick(canopen_sdo_tst *self, can_frame_tst *resp_pst)
{
    assert(NULL != self);
    assert(NULL != resp_pst);

    if (CANOPEN_SDO_IDLE == self->state_en) return false;

    if (UINT16_MAX > self->timer_u16)
    {
        self->timer_u16++;
    }

    if (CANOPEN_SDO_TIMEOUT_MS > self->timer_u16) return false;

    return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_TIMEOUT);
}

/** @brief Initiate download request: write expedited data, or start a segmented download. */
static bool canopen_sdo_initiate_download(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                                          const can_frame_tst *req_pst, can_frame_tst *resp_pst)
{
    const canopen_od_item_tst   *item_pst  = NULL;
    uint16_t                    cmd_u16    = can_frame_get_byte(req_pst, 0u);
    uint32_t                    mux_u32    = canopen_sdo_get_mux(req_pst);
    uint32_t                    size_u32   = 0ul;
    uint32_t                    abort_u32  = CANOPEN_ABORT_NONE;

    assert(NULL != self);

    canopen_sdo_reset(self);

    abort_u32 = canopen_od_lookup(od_ast, mux_u32, &item_pst);

    if (CANOPEN_ABORT_NONE != abort_u32)
    {
        return canopen_sdo_abort(self, resp_pst, mux_u32, abort_u32);
    }

    if (0u != (cmd_u16 & CANOPEN_SDO_EXPEDITED))
    {
        if (0u != (cmd_u16 & CANOPEN_SDO_SIZE))
        {
            size_u32 = CANOPEN_SDO_EXPEDITED_LEN - CANOPEN_SDO_EXPEDITED_N(cmd_u16);
        }
        else
        {
            // No size: the frame holds as much of the object as fits.
            size_u32 = (CANOPEN_SDO_EXPEDITED_LEN < item_pst->len_u16)
                       ? CANOPEN_SDO_EXPEDITED_LEN : item_pst->len_u16;
        }
    }
    else
    {
        // Without a size the length is checked as the segments arrive.
        size_u32 = (0u != (cmd_u16 & CANOPEN_SDO_SIZE))
                   ? canopen_sdo_get_u32(req_pst) : item_pst->len_u16;
    }

    if (UINT16_MAX < size_u32)
    {
        return canopen_sdo_abort(self, resp_pst, mux_u32, CANOPEN_ABORT_LENGTH_HIGH);
    }

    // The check above keeps the size in 0..0xffff.
    abort_u32 = canopen_od_check_write(item_pst, (uint16_t)size_u32);

    if (CANOPEN_ABORT_NONE != abort_u32)
    {
        return canopen_sdo_abort(self, resp_pst, mux_u32, abort_u32);
    }

    if ((0u != (cmd_u16 & CANOPEN_SDO_EXPEDITED)) && canopen_od_is_string(item_pst))
    {
        // A string is longer than 4 bytes, so the check above kept the size in 0..4.
        for (uint16_t i = 0u; i < (uint16_t)size_u32; i++)
        {
            canopen_od_set_byte(item_pst, i, can_frame_get_byte(req_pst, 4u + i));
        }

        canopen_sdo_clear_tail(item_pst, (uint16_t)size_u32);
    }
    else if (0u != (cmd_u16 & CANOPEN_SDO_EXPEDITED))
    {
        // The size is at most 4 here; set_value drops the bytes past it.
        (void)canopen_od_set_value(item_pst, canopen_sdo_get_u32(req_pst));
    }
    else
    {
        self->state_en     = CANOPEN_SDO_DOWNLOAD;
        self->item_pst     = item_pst;
        self->mux_u32      = mux_u32;
        self->size_u16     = (uint16_t)size_u32;    // Checked above: 0..0xffff.
        self->size_given_b = (0u != (cmd_u16 & CANOPEN_SDO_SIZE));
    }

    canopen_sdo_response(resp_pst, CANOPEN_SDO_SCS_INITIATE_DOWNLOAD, mux_u32);

    return true;
}

/** @brief Download segment request: store the data, and write the object after the last one. */
static bool canopen_sdo_download_segment(canopen_sdo_tst *self, const can_frame_tst *req_pst,
                                         can_frame_tst *resp_pst)
{
    uint16_t    cmd_u16      = can_frame_get_byte(req_pst, 0u);
    uint16_t    resp_cmd_u16 = 0u;
    uint16_t    cnt_u16      = CANOPEN_SDO_SEGMENT_LEN - CANOPEN_SDO_SEGMENT_N(cmd_u16);
    uint16_t    byte_u16     = 0u;
    uint16_t    left_u16     = 0u;
    bool        last_b       = (0u != (cmd_u16 & CANOPEN_SDO_LAST));

    if (CANOPEN_SDO_DOWNLOAD != self->state_en)
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_COMMAND);
    }

    assert(NULL != self->item_pst);
    assert(self->size_u16 <= self->item_pst->len_u16);
    assert(self->offset_u16 <= self->size_u16);

    if (self->toggle_u16 != CANOPEN_SDO_TOGGLE(cmd_u16))
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_TOGGLE);
    }

    left_u16 = self->size_u16 - self->offset_u16;

    if (cnt_u16 > left_u16)
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_LENGTH_HIGH);
    }

    // Only a string without a given size may end early.
    if (last_b && (cnt_u16 < left_u16)
        && (self->size_given_b || (!canopen_od_is_string(self->item_pst))))
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_LENGTH_LOW);
    }

    for (uint16_t i = 0u; i < cnt_u16; i++)
    {
        byte_u16 = can_frame_get_byte(req_pst, 1u + i);

        if (CANOPEN_SDO_EXPEDITED_LEN >= self->item_pst->len_u16)
        {
            // offset + i < len <= 4, so the shift stays within 24 bits.
            self->value_u32 |= ((uint32_t)byte_u16) << (8u * (self->offset_u16 + i));
        }
        else
        {
            canopen_od_set_byte(self->item_pst, self->offset_u16 + i, byte_u16);
        }
    }

    self->offset_u16 += cnt_u16;

    // The toggle bit is 0 or 1, so the command is 0x20 or 0x30.
    resp_cmd_u16 = (uint16_t)(CANOPEN_SDO_SCS_DOWNLOAD_SEGMENT | ((uint32_t)self->toggle_u16 << 4u));

    canopen_sdo_response(resp_pst, resp_cmd_u16, 0ul);

    self->toggle_u16 ^= 1u;

    if (last_b)
    {
        if (CANOPEN_SDO_EXPEDITED_LEN >= self->item_pst->len_u16)
        {
            (void)canopen_od_set_value(self->item_pst, self->value_u32);
        }
        else
        {
            canopen_sdo_clear_tail(self->item_pst, self->offset_u16);
        }

        canopen_sdo_reset(self);
    }

    return true;
}

/** @brief Initiate upload request: send expedited data, or start a segmented upload. */
static bool canopen_sdo_initiate_upload(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                                        const can_frame_tst *req_pst, can_frame_tst *resp_pst)
{
    const canopen_od_item_tst   *item_pst  = NULL;
    uint32_t                    mux_u32    = canopen_sdo_get_mux(req_pst);
    uint32_t                    value_u32  = 0ul;
    uint32_t                    abort_u32  = CANOPEN_ABORT_NONE;
    uint16_t                    cmd_u16    = 0u;

    assert(NULL != self);

    canopen_sdo_reset(self);

    abort_u32 = canopen_od_lookup(od_ast, mux_u32, &item_pst);

    if (CANOPEN_ABORT_NONE == abort_u32)
    {
        abort_u32 = canopen_od_check_read(item_pst);
    }

    if (CANOPEN_ABORT_NONE != abort_u32)
    {
        return canopen_sdo_abort(self, resp_pst, mux_u32, abort_u32);
    }

    if (CANOPEN_SDO_EXPEDITED_LEN >= item_pst->len_u16)
    {
        (void)canopen_od_get_value(item_pst, &value_u32); // At most 4 bytes: it fits.

        // The length is 1..4, so n is 0..3 and the command is 0x43..0x4f.
        cmd_u16 = (uint16_t)(CANOPEN_SDO_SCS_INITIATE_UPLOAD | CANOPEN_SDO_EXPEDITED
                             | CANOPEN_SDO_SIZE
                             | ((CANOPEN_SDO_EXPEDITED_LEN - item_pst->len_u16) << 2u));

        canopen_sdo_response(resp_pst, cmd_u16, mux_u32);
        canopen_sdo_set_u32(resp_pst, value_u32);

        return true;
    }

    self->state_en = CANOPEN_SDO_UPLOAD;
    self->item_pst = item_pst;
    self->mux_u32  = mux_u32;

    canopen_sdo_response(resp_pst, CANOPEN_SDO_SCS_INITIATE_UPLOAD | CANOPEN_SDO_SIZE, mux_u32);
    canopen_sdo_set_u32(resp_pst, item_pst->len_u16);

    return true;
}

/** @brief Upload segment request: send the next 7 bytes at most. */
static bool canopen_sdo_upload_segment(canopen_sdo_tst *self, const can_frame_tst *req_pst,
                                       can_frame_tst *resp_pst)
{
    uint16_t    cmd_u16      = can_frame_get_byte(req_pst, 0u);
    uint16_t    resp_cmd_u16 = 0u;
    uint16_t    cnt_u16      = 0u;
    uint16_t    left_u16     = 0u;
    uint16_t    toggle_u16   = self->toggle_u16;
    bool        last_b       = false;

    if (CANOPEN_SDO_UPLOAD != self->state_en)
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_COMMAND);
    }

    assert(NULL != self->item_pst);
    assert(self->offset_u16 < self->item_pst->len_u16);

    if (toggle_u16 != CANOPEN_SDO_TOGGLE(cmd_u16))
    {
        return canopen_sdo_abort(self, resp_pst, self->mux_u32, CANOPEN_ABORT_TOGGLE);
    }

    left_u16 = self->item_pst->len_u16 - self->offset_u16;
    cnt_u16  = (CANOPEN_SDO_SEGMENT_LEN < left_u16) ? CANOPEN_SDO_SEGMENT_LEN : left_u16;
    last_b   = (cnt_u16 == left_u16);

    // toggle is 0..1 and n = 7 - cnt is 0..6, so the command is 0x00..0x1d.
    resp_cmd_u16 = (uint16_t)(CANOPEN_SDO_SCS_UPLOAD_SEGMENT | ((uint32_t)toggle_u16 << 4u)
                              | ((CANOPEN_SDO_SEGMENT_LEN - cnt_u16) << 1u)
                              | (last_b ? CANOPEN_SDO_LAST : 0u));

    canopen_sdo_response(resp_pst, resp_cmd_u16, 0ul);

    for (uint16_t i = 0u; i < cnt_u16; i++)
    {
        can_frame_set_byte(resp_pst, 1u + i,
                           canopen_od_get_byte(self->item_pst, self->offset_u16 + i));
    }

    self->offset_u16 += cnt_u16;
    self->toggle_u16 ^= 1u;

    if (last_b)
    {
        canopen_sdo_reset(self);
    }

    return true;
}

/** @brief End the transfer and fill an abort frame; returns true (send it). */
static bool canopen_sdo_abort(canopen_sdo_tst *self, can_frame_tst *resp_pst, uint32_t mux_u32,
                              uint32_t abort_u32)
{
    canopen_sdo_reset(self);

    canopen_sdo_response(resp_pst, CANOPEN_SDO_SCS_ABORT, mux_u32);
    canopen_sdo_set_u32(resp_pst, abort_u32);

    return true;
}

/** @brief Clear a response frame and set its length, command and multiplexor. */
static void canopen_sdo_response(can_frame_tst *resp_pst, uint16_t cmd_u16, uint32_t mux_u32)
{
    resp_pst->header_un.bit_st.rtr_u1 = 0u;
    resp_pst->header_un.bit_st.len_u4 = CANOPEN_SDO_FRAME_LEN;
    resp_pst->mdl_un.all_u32          = 0ul;
    resp_pst->mdh_un.all_u32          = 0ul;

    can_frame_set_byte(resp_pst, 0u, cmd_u16);
    can_frame_set_byte(resp_pst, 1u, CANOPEN_OD_INDEX(mux_u32) & 0xffu);
    can_frame_set_byte(resp_pst, 2u, CANOPEN_OD_INDEX(mux_u32) >> 8);
    can_frame_set_byte(resp_pst, 3u, CANOPEN_OD_SUBINDEX(mux_u32));
}

/** @brief Clear the bytes of an object from from_u16 to its end. */
static void canopen_sdo_clear_tail(const canopen_od_item_tst *item_pst, uint16_t from_u16)
{
    for (uint16_t i = from_u16; i < item_pst->len_u16; i++)
    {
        canopen_od_set_byte(item_pst, i, 0u);
    }
}

/** @brief The multiplexor in bytes 1..3 of a frame. */
static uint32_t canopen_sdo_get_mux(const can_frame_tst *frame_pst)
{
    // Each byte is 0..255, so the index is 0..0xffff.
    uint16_t index_u16 = (uint16_t)(can_frame_get_byte(frame_pst, 1u)
                                    | ((uint16_t)can_frame_get_byte(frame_pst, 2u) << 8u));

    return CANOPEN_OD_MUX(index_u16, can_frame_get_byte(frame_pst, 3u));
}

/** @brief The little-endian number in bytes 4..7 of a frame. */
static uint32_t canopen_sdo_get_u32(const can_frame_tst *frame_pst)
{
    uint32_t value_u32 = 0ul;

    for (uint16_t i = 0u; i < 4u; i++)
    {
        // A byte is 0..255, so it fits after the shift (at most 24 bits).
        value_u32 |= ((uint32_t)can_frame_get_byte(frame_pst, 4u + i)) << (8u * i);
    }

    return value_u32;
}

/** @brief Put a number into bytes 4..7 of a frame, little-endian. */
static void canopen_sdo_set_u32(can_frame_tst *frame_pst, uint32_t value_u32)
{
    for (uint16_t i = 0u; i < 4u; i++)
    {
        // The mask keeps byte i in 0..255.
        can_frame_set_byte(frame_pst, 4u + i, (uint16_t)((value_u32 >> (8u * i)) & 0xffu));
    }
}
