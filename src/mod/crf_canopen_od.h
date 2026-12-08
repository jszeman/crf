/**
 * @file crf_canopen_od.h
 *
 * @brief CANopen object dictionary.
 *
 * The application lists its objects in a const array that ends with
 * CANOPEN_OD_DEF_TERMINATOR, and passes it to the canopen module:
 *
 *     static const canopen_od_item_tst app_od_ast[] =
 *     {
 *         CANOPEN_OD_DEF(0x100000, app_st.device_type_u32,  CANOPEN_OD_RO),
 *         CANOPEN_OD_DEF(0x101700, app_st.heartbeat_ms_u16, CANOPEN_OD_RW),
 *         CANOPEN_OD_DEF_CHARS(0x200000, app_st.mode_u8,    CANOPEN_OD_RW),
 *         CANOPEN_OD_DEF_CHARS(0x200100, app_st.name_ac,    CANOPEN_OD_RO),
 *         CANOPEN_OD_DEF_TERMINATOR
 *     };
 *
 * The first parameter is the multiplexor: index << 8 | subindex. The variables
 * stay where the application defines them; the list only points to them.
 *
 *   - CANOPEN_OD_DEF is for one number (16, 32 or 64 bits, signed, unsigned or
 *     float). Its size is the size of the variable in 8-bit bytes. Numbers are
 *     stored in the target's byte order and sent in CANopen's little-endian
 *     order, so the target must be little-endian.
 *   - CANOPEN_OD_DEF_CHARS is for anything made of chars: an 8-bit number
 *     (uint8_t, int8_t), a string or an octet string. Each char carries one
 *     byte, also on the C28x, where a char is 16 bits wide and only its low 8
 *     bits are used. Use it for every 8-bit object, because CANOPEN_OD_DEF would
 *     make such an object 2 bytes long on the C28x.
 *
 * A chars object longer than 4 bytes is a string: the bus may write fewer bytes
 * than its size, and the writer (the SDO server) clears the rest. Every other
 * object must be written whole.
 *
 * Objects of 1, 2 and 4 bytes defined with CANOPEN_OD_DEF, and 1-char objects,
 * are read and written with a single access (see canopen_od_get_value()), so
 * an interrupt that uses the variable never sees half of an update. Longer
 * objects are copied byte by byte; protect them yourself if an interrupt uses
 * them.
 *
 * Read-only objects may be const (in flash). Never mark a const variable
 * writable: the write would go to flash.
 */

#ifndef CRF_CANOPEN_OD_H
#define CRF_CANOPEN_OD_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "crf.h"

/** Longest object dictionary list the functions search, terminator excluded. */
#ifndef CANOPEN_OD_ITEMS_MAX
#define CANOPEN_OD_ITEMS_MAX            1024u
#endif

/** Largest valid multiplexor: 16-bit index, 8-bit subindex. */
#define CANOPEN_OD_MUX_MAX              0xfffffful

/** Multiplexor from an index (0..0xffff) and a subindex (0..0xff). */
#define CANOPEN_OD_MUX(index, subindex) \
    ((((uint32_t)(index)) << 8) | ((uint32_t)(subindex) & 0xffu))

/** Index of a multiplexor; the mask keeps the result in 0..0xffff. */
#define CANOPEN_OD_INDEX(mux)           ((uint16_t)(((mux) >> 8) & 0xffffu))

/** Subindex of a multiplexor; the mask keeps the result in 0..0xff. */
#define CANOPEN_OD_SUBINDEX(mux)        ((uint16_t)((mux) & 0xffu))

/*
 * SDO abort codes (CiA 301). They are not an enum because they do not fit
 * into an int on 16-bit targets.
 */
#define CANOPEN_ABORT_NONE              0x00000000ul    // No error.
#define CANOPEN_ABORT_TOGGLE            0x05030000ul    // Toggle bit not alternated.
#define CANOPEN_ABORT_TIMEOUT           0x05040000ul    // SDO protocol timed out.
#define CANOPEN_ABORT_COMMAND           0x05040001ul    // Command specifier not valid or unknown.
#define CANOPEN_ABORT_ACCESS            0x06010000ul    // Unsupported access to an object.
#define CANOPEN_ABORT_WRITE_ONLY        0x06010001ul    // Attempt to read a write only object.
#define CANOPEN_ABORT_READ_ONLY         0x06010002ul    // Attempt to write a read only object.
#define CANOPEN_ABORT_NO_OBJECT         0x06020000ul    // Object does not exist.
#define CANOPEN_ABORT_LENGTH            0x06070010ul    // Data type length does not match.
#define CANOPEN_ABORT_LENGTH_HIGH       0x06070012ul    // Data type length too high.
#define CANOPEN_ABORT_LENGTH_LOW        0x06070013ul    // Data type length too low.
#define CANOPEN_ABORT_NO_SUBINDEX       0x06090011ul    // Subindex does not exist.
#define CANOPEN_ABORT_GENERAL           0x08000000ul    // General error.

/** Access rights of an object, seen from the CAN bus. Bit 0: read, bit 1: write. */
typedef enum canopen_od_access_ten
{
    CANOPEN_OD_NONE = 0u,               // Only for the terminator.
    CANOPEN_OD_RO   = 1u,               // Read only.
    CANOPEN_OD_WO   = 2u,               // Write only.
    CANOPEN_OD_RW   = 3u                // Read and write.
} canopen_od_access_ten;

/** One object of the dictionary. */
typedef struct canopen_od_item_tst
{
    uint32_t                    mux_u32;        // index << 8 | subindex.
    const void                  *data_pv;       // The variable; NULL ends the list.
    uint16_t                    len_u16;        // Size in 8-bit bytes.
    canopen_od_access_ten       access_en;
    bool                        chars_b;        // One byte per char (CANOPEN_OD_DEF_CHARS).
} canopen_od_item_tst;

/** A number; its size is the size of its variable. */
#define CANOPEN_OD_DEF(mux, var, access) \
    { (mux), &(var), CRF_BYTE_SIZEOF(var), (access), false }

/** An 8-bit number, a string or an octet string: one byte per char. */
#define CANOPEN_OD_DEF_CHARS(mux, var, access) \
    { (mux), &(var), sizeof(var), (access), true }

/** The end of the list. */
#define CANOPEN_OD_DEF_TERMINATOR \
    { 0ul, NULL, 0u, CANOPEN_OD_NONE, false }

/**
 * @brief Check a dictionary list.
 *
 * Every object must have a variable, a size, a valid access value and a
 * multiplexor in 1..CANOPEN_OD_MUX_MAX, no multiplexor may appear twice, and
 * the terminator must come within CANOPEN_OD_ITEMS_MAX objects.
 *
 * @return true if the list is usable.
 */
bool canopen_od_check(const canopen_od_item_tst *od_ast);

/**
 * @brief Find an object.
 *
 * @param od_ast        The dictionary list.
 * @param mux_u32       index << 8 | subindex.
 * @param item_ppst     Receives the object, or NULL if there is none.
 * @return              CANOPEN_ABORT_NONE, CANOPEN_ABORT_NO_SUBINDEX if the index
 *                      exists with other subindexes only, or CANOPEN_ABORT_NO_OBJECT.
 */
uint32_t canopen_od_lookup(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                           const canopen_od_item_tst **item_ppst);

/**
 * @brief Check that the bus may read an object.
 *
 * @return CANOPEN_ABORT_NONE or CANOPEN_ABORT_WRITE_ONLY.
 */
uint32_t canopen_od_check_read(const canopen_od_item_tst *item_pst);

/**
 * @brief Check that the bus may write len_u16 bytes into an object.
 *
 * The length must equal the object's size; a string (see canopen_od_is_string())
 * also takes fewer bytes.
 *
 * @return CANOPEN_ABORT_NONE, CANOPEN_ABORT_READ_ONLY, CANOPEN_ABORT_LENGTH_HIGH
 *         or CANOPEN_ABORT_LENGTH_LOW.
 */
uint32_t canopen_od_check_write(const canopen_od_item_tst *item_pst, uint16_t len_u16);

/**
 * @brief True if the object is a string: a chars object longer than 4 bytes.
 *
 * Shorter chars objects are 8-bit numbers or short byte arrays, written whole.
 */
bool canopen_od_is_string(const canopen_od_item_tst *item_pst);

/**
 * @brief Read byte idx_u16 of an object, in CANopen (little-endian) order.
 *
 * For objects longer than 4 bytes (strings, for example). Numbers should be
 * read with canopen_od_get_value(), which reads them in one access.
 *
 * @return The byte, 0..255, or 0 if idx_u16 is not below the object's size.
 */
uint16_t canopen_od_get_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16);

/**
 * @brief Write byte idx_u16 of an object, in CANopen (little-endian) order.
 *
 * For objects longer than 4 bytes (strings, for example). Numbers should be
 * written with canopen_od_set_value(), which writes them in one access.
 *
 * The access rights are not checked: call canopen_od_check_write() first.
 * Only the low 8 bits of val_u16 are used. Nothing is written if idx_u16 is
 * not below the object's size.
 */
void canopen_od_set_byte(const canopen_od_item_tst *item_pst, uint16_t idx_u16, uint16_t val_u16);

/**
 * @brief Read an object of at most 4 bytes as a number.
 *
 * Objects of 1, 2 or 4 bytes defined with CANOPEN_OD_DEF, and 1-char objects,
 * are read in one access. Shorter objects are zero-extended.
 *
 * @return false if the object is longer than 4 bytes; *value_pu32 is not
 *         written then.
 */
bool canopen_od_get_value(const canopen_od_item_tst *item_pst, uint32_t *value_pu32);

/**
 * @brief Write an object of at most 4 bytes as a number.
 *
 * Objects of 1, 2 or 4 bytes defined with CANOPEN_OD_DEF, and 1-char objects,
 * are written in one access. Bytes that do not fit are dropped. The access
 * rights are not checked.
 *
 * @return false if the object is longer than 4 bytes; nothing is written then.
 */
bool canopen_od_set_value(const canopen_od_item_tst *item_pst, uint32_t value_u32);

/**
 * @brief Find and read an object of at most 4 bytes, for the module's own use.
 *
 * The access rights are not checked.
 *
 * @return CANOPEN_ABORT_NONE, the lookup's abort code, or CANOPEN_ABORT_LENGTH
 *         if the object is longer than 4 bytes; *value_pu32 is not written then.
 */
uint32_t canopen_od_read_u32(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                             uint32_t *value_pu32);

/**
 * @brief Find and write an object of at most 4 bytes, for the module's own use.
 *
 * The access rights are not checked, so the module can update read-only
 * objects like the error register. The variable must not be const.
 *
 * @return CANOPEN_ABORT_NONE, the lookup's abort code, or CANOPEN_ABORT_LENGTH
 *         if the object is longer than 4 bytes.
 */
uint32_t canopen_od_write_u32(const canopen_od_item_tst *od_ast, uint32_t mux_u32,
                              uint32_t value_u32);

#endif
