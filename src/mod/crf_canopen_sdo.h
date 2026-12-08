/**
 * @file crf_canopen_sdo.h
 *
 * @brief CANopen SDO server (CiA 301): expedited and segmented transfers.
 *
 * The protocol only: it turns a request frame into a response frame and keeps
 * the state of a segmented transfer. The canopen module (crf_canopen.h) picks
 * the requests from the bus, sends the responses, and runs the timeout.
 *
 *   - Upload (the client reads): objects of at most 4 bytes go expedited and
 *     are read in one access (canopen_od_get_value()); longer ones go in
 *     segments of 7 bytes, read byte by byte as the segments are sent. So a
 *     long object is not a snapshot: if the application changes it during
 *     the transfer, the client may get a mix of the old and the new value.
 *   - Download (the client writes): the size must equal the object's size,
 *     except for strings (see canopen_od_is_string()), which take fewer bytes
 *     and have the rest of their chars cleared to 0.
 *     Objects of at most 4 bytes are written in one access when the last byte
 *     has arrived, so an interrupt never sees half of a number, and an aborted
 *     transfer leaves them unchanged. Longer objects are written byte by byte
 *     as the segments arrive, so an aborted transfer leaves them partly written.
 *   - Block transfers are refused with CANOPEN_ABORT_COMMAND.
 *   - An initiate request ends the transfer in progress, without an abort.
 *   - A segmented transfer is aborted with CANOPEN_ABORT_TIMEOUT when no
 *     request has come for CANOPEN_SDO_TIMEOUT_MS.
 */

#ifndef CRF_CANOPEN_SDO_H
#define CRF_CANOPEN_SDO_H

#include <stdint.h>
#include <stdbool.h>
#include "mod/crf_can_if.h"
#include "mod/crf_canopen_od.h"

/** COB-IDs of the default SDO server, plus the node id. */
#define CANOPEN_COB_SDO_RX              0x600u      // Requests, client to server.
#define CANOPEN_COB_SDO_TX              0x580u      // Responses, server to client.

/** Length of every SDO frame. */
#define CANOPEN_SDO_FRAME_LEN           8u

/** Time a segmented transfer waits for the client's next request, ms (1..65535). */
#ifndef CANOPEN_SDO_TIMEOUT_MS
#define CANOPEN_SDO_TIMEOUT_MS          1000u
#endif

/** What the server is doing. */
typedef enum canopen_sdo_state_ten
{
    CANOPEN_SDO_IDLE        = 0u,
    CANOPEN_SDO_DOWNLOAD    = 1u,       // Segmented download: waits for a segment.
    CANOPEN_SDO_UPLOAD      = 2u        // Segmented upload: waits for a segment request.
} canopen_sdo_state_ten;

/** State of the SDO server; only canopen_sdo_* functions touch the fields. */
typedef struct canopen_sdo_tst
{
    canopen_sdo_state_ten       state_en;
    const canopen_od_item_tst   *item_pst;      // The object being transferred.
    uint32_t                    mux_u32;        // Its multiplexor, for aborts.
    uint32_t                    value_u32;      // Download of at most 4 bytes collects here.
    uint16_t                    size_u16;       // Bytes the download brings at most.
    bool                        size_given_b;   // The client gave the download's size.
    uint16_t                    offset_u16;     // Bytes transferred so far.
    uint16_t                    toggle_u16;     // The toggle bit the next segment must have.
    uint16_t                    timer_u16;      // ms since the last request.
} canopen_sdo_tst;

/** @brief End any transfer, without a response. */
void canopen_sdo_reset(canopen_sdo_tst *self);

/**
 * @brief Serve one request.
 *
 * @param od_ast        The object dictionary list.
 * @param req_pst       The request: an 8-byte frame from CANOPEN_COB_SDO_RX + node id.
 * @param resp_pst      Receives the response: data and length; the caller sets
 *                      the identifier.
 * @return              true if the response must be sent; false for a client's
 *                      abort, which has no response.
 */
bool canopen_sdo_request(canopen_sdo_tst *self, const canopen_od_item_tst *od_ast,
                         const can_frame_tst *req_pst, can_frame_tst *resp_pst);

/**
 * @brief Count one millisecond of a segmented transfer.
 *
 * @param resp_pst      Receives the abort frame if the transfer timed out.
 * @return              true if the transfer timed out and the abort must be sent.
 */
bool canopen_sdo_tick(canopen_sdo_tst *self, can_frame_tst *resp_pst);

#endif
