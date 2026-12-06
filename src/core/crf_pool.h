/*
 * event_pool.h
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#ifndef INC_CPOOL_H_
#define INC_CPOOL_H_

#include <stdint.h>
#include <stdbool.h>
#include "crf_event.h"
#include "crf_atomic_ops.h"
#include <limits.h>

#if (CHAR_BIT == 16)
    #ifndef COMMON_TYPES_H_
        typedef unsigned char       uint8_t;
        typedef char                int8_t;
    #endif
#endif
#if (CHAR_BIT == 8)
typedef unsigned char               uint8;
#endif

typedef struct crf_pool_tst crf_pool_tst;

struct crf_pool_tst
{
    uint8_t             *pool;  // Pointer to a user allocated buffer
    uint16_t            esize;  // Unit size of events in the pool
    uint16_t            ecnt;   // Max number of events in the pool
    atomic_uint32_t     head;   // Offset of the first free block (low 16 bits) and an ABA tag (high 16 bits), see cpool.c

    void*               (*new)(crf_pool_tst *self);
    bool                (*gc)(crf_pool_tst *self, const crf_event_tst *e);
};

void        crf_pool_init(crf_pool_tst *self, uint8_t *buff, uint16_t event_size, uint16_t event_count);

#endif /* INC_CPOOL_H_ */
