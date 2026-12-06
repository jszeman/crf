/*
 * hsm.h
 *
 *  Created on: 2019. jan. 25.
 *      Author: jszeman
 */

#ifndef INC_CHSM_H_
#define INC_CHSM_H_

#include <stdint.h>

#include "crf_event.h"
#include "crf_queue.h"


/* Framework signals */
#define CRF_HSM_SIGNALS(X) \
    X(CRF_SIG_NONE, crf_event_tst) \
    X(CRF_SIG_INIT, crf_event_tst)

CRF_HSM_SIGNALS(CRF_SIGNAL_DECLARE)

typedef struct crf_hsm_tst crf_hsm_tst;

/*
 * State function: handles an event in one state of the machine.
 *
 * The code generator flattens the hierarchy, so every state function handles
 * the events of its ancestors too. A transition only stores the next state
 * with crf_hsm_transition; the exit, entry and init actions are generated
 * into the state functions. Nothing needs a result, so they return void.
 *
 * Params:
 *      self: Pointer to the state machine.
 *      e_pst: Pointer to the event to be handled.
 */
typedef void (*crf_hsm_state_tpft)(crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
 * State machine
 */
struct crf_hsm_tst
{
    crf_queue_tst           event_q_st;
    crf_queue_tst           defer_q_st;

    crf_hsm_state_tpft      state_handler_pft;

    /** send
     *      This function should be implemented by the application.
     *
     *      Params:
     *          self:   Pointer to the state machine instance
     *          e_pst:  Pointer to the event to be sent
     *      Expected operation:
     *          The function should post the event to all state machines 
     *          that need it for their operation.
     *
     *      The state machine implementation shall call this function, when an
     *      event was created and need to be sent to the other parts of the system.
     *      This function should distribute the event to all queues in the application
     *      that may need it by calling their put method.
     */
    void                (*send)(crf_hsm_tst *self, const crf_event_tst *e_pst);

    /** next
     *      If a state machine has embedded state machine(s), the next pointers
     *      shall be used to link them into list, so the framework can step
     *      throgh them.
     */
    crf_hsm_tst*            next;
};

void crf_hsm_ctor(crf_hsm_tst *self, crf_hsm_state_tpft init_state_pft,
               const crf_event_tst **events, uint16_t event_q_len, uint16_t defer_q_len);
void crf_hsm_init(crf_hsm_tst *self);
void crf_hsm_dispatch(crf_hsm_tst *self, const crf_event_tst *e_pst);
void crf_hsm_defer(crf_hsm_tst *self, const crf_event_tst *e_pst);
void crf_hsm_recall(crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
 * Defer and recall for state machine code that has the derived type of the
 * machine (a struct whose first member is the crf_hsm_tst super), like the
 * generated state functions and user functions with a typed self. They take
 * the address of super, so the compiler checks that self really is a state
 * machine. Use the functions directly with a crf_hsm_tst pointer.
 */
#define CRF_HSM_DEFER(self, e_pst)      crf_hsm_defer(&(self)->super, (e_pst))
#define CRF_HSM_RECALL(self, e_pst)     crf_hsm_recall(&(self)->super, (e_pst))

extern const crf_event_tst crf_hsm_init_event_st;

/*
 * State machine instances with their event queues
 *
 * CRF_HSM_DEFINE defines a state machine instance together with the storage of
 * its event queue and defer queue, CRF_HSM_CTOR constructs it on that storage:
 *
 *      CRF_HSM_DEFINE(lm73_tst, lm73_st, 8, 0);
 *
 *      CRF_HSM_CTOR(lm73_st, lm73_top);
 *      lm73_st.config_st = ...;
 *
 * The first argument of CRF_HSM_DEFINE is the type of the instance: a struct
 * whose first member is a crf_hsm_tst. The macro ends with the declarator of the
 * instance, so an initializer can follow it:
 *
 *      CRF_HSM_DEFINE(lm73_tst, lm73_st, 8, 0) = {
 *          .config_st = { .address_u8 = 0x48, .period_ms_u16 = 100 }};
 *
 * The event queue length must be a power of 2, the defer queue length a power
 * of 2 or 0 (no deferral). Other lengths do not compile.
 *
 * The queue storage is static: call CRF_HSM_CTOR in the source file that holds
 * CRF_HSM_DEFINE. Other files can reach the instance with an extern declaration
 * (extern lm73_tst lm73_st;). CRF_HSM_CTOR does not touch the rest of the
 * instance, so its initial values stay.
 */
#define CRF_HSM_DEFINE(type, name, event_q_len, defer_q_len) \
    static const crf_event_tst *name##_crf_q_apst[(event_q_len) + (defer_q_len)]; \
    enum { name##_crf_event_q_len = (event_q_len), name##_crf_defer_q_len = (defer_q_len) }; \
    typedef char name##_crf_event_q_len_must_be_a_power_of_2[CRF_HSM_IS_POW2(event_q_len) ? 1 : -1]; \
    typedef char name##_crf_defer_q_len_must_be_a_power_of_2_or_0[ \
        ((defer_q_len) == 0 || CRF_HSM_IS_POW2(defer_q_len)) ? 1 : -1]; \
    type name

#define CRF_HSM_CTOR(name, top_func) \
    crf_hsm_ctor((crf_hsm_tst *)&(name), (top_func), name##_crf_q_apst, \
                 name##_crf_event_q_len, name##_crf_defer_q_len)

#define CRF_HSM_IS_POW2(n)  ((n) > 0 && ((n) & ((n) - 1)) == 0)

static inline void crf_hsm_transition(crf_hsm_tst *self, crf_hsm_state_tpft target)
{
    self->state_handler_pft = target;
}

static inline crf_hsm_state_tpft crf_hsm_get_state(crf_hsm_tst *self)
{
    return self->state_handler_pft;
}

#endif /* INC_CHSM_H_ */
