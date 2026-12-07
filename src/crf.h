/*
 * cr.h
 *
 *  Created on: 2019. jan. 31.
 *      Author: jszeman
 *
 * C Active Object System
 */

#ifndef INC_CRF_H_
#define INC_CRF_H_

#include <stdint.h>
#include <stdbool.h>

#include "core/crf_event.h"
#include "core/crf_pool.h"
#include "core/crf_queue.h"
#include "core/crf_hsm.h"
#include <limits.h>

/**
 * @brief Byte idx of the object obj, as an lvalue.
 *
 * A byte here is always 8 bits, also on targets where a char is wider. Byte 0
 * is the lowest address; on little-endian targets it is the least significant
 * byte of a number. Use CRF_BYTE_SIZEOF() for the number of bytes in obj.
 */
#if defined(__TMS320C28XX__)
    // The C28x has no 8-bit type. The cast only changes the pointer type for the intrinsic,
    // which addresses the object as an array of 16-bit words.
    #define CRF_BYTE(obj, idx)          (__byte((int *)&(obj), (idx)))
#else
    // The cast views the object as an array of its bytes, which C allows for any object.
    #define CRF_BYTE(obj, idx)          (((uint8_t *)&(obj))[(idx)])
#endif

/**
 * @brief Size of the object obj in 8-bit bytes.
 *
 * sizeof counts chars, which are 16 bits wide on the C28x.
 */
#define CRF_BYTE_SIZEOF(obj)            ((sizeof(obj) * CHAR_BIT) / 8u)

typedef struct crf_tst crf_tst;

struct crf_tst
{
    void*               (*new_event)(crf_tst *self, const crf_signal_tst *sig);
    void                (*publish)(crf_tst *self, const crf_event_tst* e);
    void                (*post)(crf_tst *self, crf_event_tst* e, crf_queue_tst *q);
    void                (*post_left)(crf_tst *self, crf_event_tst* e, crf_queue_tst *q);
    void                (*emit)(crf_tst *self, crf_hsm_tst *hsm, const crf_event_tst* e);
    bool                (*step)(crf_tst *self);
    void                (*gc)(crf_tst *self, const crf_event_tst* e);
    void                (*send_unhandled)(crf_tst *self, crf_hsm_tst *hsm, const crf_event_tst* e);


    crf_hsm_tst         **chsm_ap;      //< Pointer to the array of objects in the application
    crf_pool_tst            *pool_ast;          //< Pointer to an array of memory pools.
    uint16_t            pool_cnt_u16;
};

bool crf_init(crf_tst *self , crf_hsm_tst **chsm_ap, crf_pool_tst *pool_ast, uint16_t pool_cnt);

#define CRF_NEW(SIGNAL)                 ((CRF_TYPEOF(SIGNAL) *)crf.new_event(&crf, (SIGNAL)))
#define CRF_POST(event_ptr, hsm_ptr)    crf.post(&crf, (crf_event_tst *)(event_ptr), &(hsm_ptr)->super.event_q_st)
#define CRF_POST_TO_QUEUE(event_ptr, queue_ptr) crf.post(&crf, (crf_event_tst *)(event_ptr), (queue_ptr))
#define CRF_POST_TO_SELF(event_ptr)     crf.post_left(&crf, (crf_event_tst *)(event_ptr), &(self)->super.event_q_st)
#define CRF_STEP()                      crf.step(&crf)
#define CRF_EMIT(event_ptr)             crf.emit(&crf, &(self)->super, (const crf_event_tst *)(event_ptr))
#define CRF_GC(event_ptr)               crf.gc(&crf, (const crf_event_tst *)(event_ptr))
#define CRF_SEND_UNHANDLED(hsm_ptr, event_ptr) crf.send_unhandled(&crf, (hsm_ptr), (const crf_event_tst *)(event_ptr))
#define CRF_SEND_FUNC(hsm_pst)          ((crf_hsm_tst *)hsm_pst)->send
#define CRF_SIG_VAR(SIGNAL, VAR, E_PST) CRF_TYPEOF(SIGNAL)* VAR = (CRF_TYPEOF(SIGNAL)*)E_PST
#define CRF_SET_SEND_FUNC(hsm_pst, func) CRF_SEND_FUNC(hsm_pst) = (void (*)(crf_hsm_tst *, const crf_event_tst *))func

extern crf_tst crf;

#endif /* INC_CRF_H_ */
