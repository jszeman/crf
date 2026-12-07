/**
 * @file crf_can_if.h
 *
 * @brief CAN frame types, CAN signals and the CAN driver interface.
 *
 * The CAN driver is plain C: it knows only can_frame_tst, not events. The
 * application connects it to CRF in the main loop:
 *
 *   - Received frames: while the driver's is_empty() returns false, the
 *     application allocates a SIG_CAN_RX event, reads the frame into it with
 *     read(), and posts the event to the modules that need it.
 *   - Frames to send: modules emit SIG_CAN_TX events. The application's send
 *     function passes the embedded frame to the driver's send(), and may post
 *     the same event to other queues too (a USB mirror or a logger, for
 *     example).
 *
 * Only standard (11-bit) identifiers are supported.
 */

#ifndef CRF_CAN_IF_H
#define CRF_CAN_IF_H

#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include "crf.h"

/** Number of data bytes a CAN frame can carry. */
#define CAN_FRAME_DATA_MAX              8u

/** Largest standard identifier. */
#define CAN_FRAME_ID_MAX                0x7ffu

/** Frame header: identifier, remote request flag and data length. */
typedef struct can_frame_header_bits_tst
{
    uint32_t                    id_u11: 11;         // Standard identifier.
    uint32_t                    rtr_u1: 1;          // Remote transmission request.
    uint32_t                    len_u4: 4;          // Number of data bytes, 0..8.
    uint32_t                    reserved_u16: 16;   // Keep 0.
} can_frame_header_bits_tst;

typedef union can_frame_header_tun
{
    uint32_t                    all_u32;
    can_frame_header_bits_tst   bit_st;
} can_frame_header_tun;

/** Data bytes 0..3. */
typedef struct can_mdl_bits_tst
{
    uint32_t                    d0_u8: 8;
    uint32_t                    d1_u8: 8;
    uint32_t                    d2_u8: 8;
    uint32_t                    d3_u8: 8;
} can_mdl_bits_tst;

typedef union can_mdl_tun
{
    uint32_t                    all_u32;
    can_mdl_bits_tst            bit_st;
} can_mdl_tun;

/** Data bytes 4..7. */
typedef struct can_mdh_bits_tst
{
    uint32_t                    d4_u8: 8;
    uint32_t                    d5_u8: 8;
    uint32_t                    d6_u8: 8;
    uint32_t                    d7_u8: 8;
} can_mdh_bits_tst;

typedef union can_mdh_tun
{
    uint32_t                    all_u32;
    can_mdh_bits_tst            bit_st;
} can_mdh_tun;

/**
 * @brief One CAN frame.
 *
 * The data is kept in two 32-bit words instead of a byte array: on the C28x a
 * byte array would take one 16-bit word per byte. Byte n of the data is bits
 * 8n+7..8n of mdl (n < 4) or of mdh (n >= 4). Portable code reads and writes
 * the data with can_frame_get_byte() and can_frame_set_byte(); only drivers
 * should use all_u32 directly.
 */
typedef struct can_frame_tst
{
    can_frame_header_tun        header_un;
    can_mdl_tun                 mdl_un;
    can_mdh_tun                 mdh_un;
} can_frame_tst;

/** Event that carries a CAN frame. */
typedef struct can_frame_event_tst
{
    crf_event_tst               super;
    can_frame_tst               frame_st;
} can_frame_event_tst;

/**
 * SIG_CAN_RX: a frame received from the bus.
 * SIG_CAN_TX: a frame to send on the bus.
 */
#define CRF_CAN_SIGNALS(X) \
    X(SIG_CAN_RX, can_frame_event_tst) \
    X(SIG_CAN_TX, can_frame_event_tst)

CRF_CAN_SIGNALS(CRF_SIGNAL_DECLARE)

/**
 * @brief Read data byte idx_u16 (0..7) of a frame.
 *
 * @param frame_pst Frame to read.
 * @param idx_u16   Byte index, 0..7.
 * @return          The byte, 0..255.
 */
static inline uint16_t can_frame_get_byte(const can_frame_tst *frame_pst, uint16_t idx_u16)
{
    assert(NULL != frame_pst);
    assert(CAN_FRAME_DATA_MAX > idx_u16);

    if (4u > idx_u16)
    {
        return CRF_BYTE(frame_pst->mdl_un.all_u32, idx_u16);
    }

    return CRF_BYTE(frame_pst->mdh_un.all_u32, idx_u16 - 4u);
}

/**
 * @brief Write data byte idx_u16 (0..7) of a frame.
 *
 * @param frame_pst Frame to write.
 * @param idx_u16   Byte index, 0..7.
 * @param val_u16   New value; only the low 8 bits are used.
 */
static inline void can_frame_set_byte(can_frame_tst *frame_pst, uint16_t idx_u16, uint16_t val_u16)
{
    assert(NULL != frame_pst);
    assert(CAN_FRAME_DATA_MAX > idx_u16);

    if (4u > idx_u16)
    {
        CRF_BYTE(frame_pst->mdl_un.all_u32, idx_u16) = (val_u16 & 0xffu);
    }
    else
    {
        CRF_BYTE(frame_pst->mdh_un.all_u32, idx_u16 - 4u) = (val_u16 & 0xffu);
    }
}

/**
 * @brief CAN driver interface.
 *
 * A driver has a tx and an rx ring buffer (see crf_can_frame_ring.h).
 *
 * send() is called from the main loop. It writes the frame to a free tx
 * mailbox if there is one and the tx ring is empty, otherwise it puts the
 * frame into the tx ring; the tx interrupt moves frames from the ring to the
 * mailboxes as they become free. The check and the write must be done with
 * the tx interrupt disabled, so that frames leave in the order they were sent.
 *
 * The rx interrupt puts received frames into the rx ring, and counts the
 * frames it has to drop because the ring is full. is_empty() and read() are
 * called from the main loop.
 */
typedef struct can_driver_tst can_driver_tst;

struct can_driver_tst
{
    /** Send a frame. Returns false if the tx ring is full and the frame was dropped. */
    bool                        (*send)(can_driver_tst *self, const can_frame_tst *frame_pst);

    /** Returns true if no received frame is waiting. */
    bool                        (*is_empty)(can_driver_tst *self);

    /** Take the oldest received frame. Returns false if there was none. */
    bool                        (*read)(can_driver_tst *self, can_frame_tst *frame_pst);
};

#endif
