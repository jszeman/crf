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

#define CRF_HSM_MAX_NESTING_LEVEL	8

/* Framework signals */
#define CRF_HSM_SIGNALS(X) \
	X(CRF_SIG_NONE, crf_event_tst) \
	X(CRF_SIG_INIT, crf_event_tst)

CRF_HSM_SIGNALS(CRF_SIGNAL_DECLARE)

typedef enum
{
	C_RES_HANDLED,
	C_RES_TRANS,
	C_RES_PARENT,
	C_RES_IGNORED,
	C_RES_GUARDS,
} crf_hsm_result_ten;

typedef struct crf_hsm_tst crf_hsm_tst;

/*
 * This is the type for functions the generated state machine will call.
 */
typedef void (*crf_hsm_user_func_tpft)(crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
 * This is the type for functions that implement state behaviour. Used only internally by
 * the CRF library.
 * Return:
 * 		C_RES_HANDLED: The event was handled by the state or one of its ancestors
 *		C_RES_IGNORED: The event was ignored since there was no event hander defined for it
 *					   in the state or any of its ancestors
 *		C_RES_TRANS:   The event was handled and resulted in a state transition
 * 		handler function to its parent state, and return a pointer for its own exit function.
 * Params:
 * 		self: Pointer to the state machine.
 *		e_pst: Pointer to the event to be handled.
 *		ctx_pst: Pointer to a call context that stores some information about the states involved
 *			in the event processing.
 */
typedef crf_hsm_result_ten (*crf_hsm_state_tpft)(crf_hsm_tst *self, const crf_event_tst *e_pst);

/*
 * Call context structure
 * A pointer to such a structure will be passed to state handler functions.
 * In case a state handler wants its parent to handle an event, it should write
 * the pointer to the exit function in *exit_pft, then increase it.
 * If the parent state handler executes a state transition, it should call the functions from
 * the exit_stack_apft array to properly exit the currently active state.
 */
struct crf_hsm_call_ctx_tst
{
	crf_hsm_user_func_tpft		exit_stack_apft[CRF_HSM_MAX_NESTING_LEVEL];
	crf_hsm_user_func_tpft		*exit_ppft;
	crf_hsm_state_tpft			start_pft;
};

/*
 * State machine
 */
struct crf_hsm_tst
{
	crf_queue_tst			event_q_st;
	crf_queue_tst			defer_q_st;

	crf_hsm_state_tpft		state_handler_pft;

	/** send
	 *		This function should be implemented by the application.
	 *
	 *		Params:
	 *			self:	Pointer to the state machine instance
	 *			e_pst:	Pointer to the event to be sent
	 *		Expected operation:
	 *			The function should post the event to all state machines 
	 *			that need it for their operation.
	 *
	 * 		The state machine implementation shall call this function, when an
	 *		event was created and need to be sent to the other parts of the system.
	 *		This function should distribute the event to all queues in the application
	 *		that may need it by calling their put method.
	 */
	void				(*send)(crf_hsm_tst *self, const crf_event_tst *e_pst);

	/** next
	 * 		If a state machine has embedded state machine(s), the next pointers
	 * 		shall be used to link them into list, so the framework can step
	 * 		throgh them.
	 */
	crf_hsm_tst*			next;
};

void crf_hsm_ctor(crf_hsm_tst *self, crf_hsm_state_tpft init_state_pft,
			   const crf_event_tst **events, uint16_t event_q_len, uint16_t defer_q_len);
void crf_hsm_init(crf_hsm_tst *self);
void crf_hsm_dispatch(crf_hsm_tst *self, const crf_event_tst *e_pst);
void crf_hsm_defer(crf_hsm_tst *self, const crf_event_tst *e_pst);
void crf_hsm_recall(crf_hsm_tst *self, const crf_event_tst *e_pst);

extern const crf_event_tst crf_hsm_init_event_st;

/*
 * State machine instances with their event queues
 *
 * CRF_HSM_DEFINE defines a state machine instance together with the storage of
 * its event queue and defer queue, CRF_HSM_CTOR constructs it on that storage:
 *
 *		CRF_HSM_DEFINE(lm73_tst, lm73_st, 8, 0);
 *
 *		CRF_HSM_CTOR(lm73_st, lm73_top);
 *		lm73_st.config_st = ...;
 *
 * The first argument of CRF_HSM_DEFINE is the type of the instance: a struct
 * whose first member is a crf_hsm_tst. The macro ends with the declarator of the
 * instance, so an initializer can follow it:
 *
 *		CRF_HSM_DEFINE(lm73_tst, lm73_st, 8, 0) = {
 *			.config_st = { .address_u8 = 0x48, .period_ms_u16 = 100 }};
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

#define CRF_HSM_IS_POW2(n)	((n) > 0 && ((n) & ((n) - 1)) == 0)

static inline crf_hsm_result_ten crf_hsm_transition(crf_hsm_tst *self, crf_hsm_state_tpft target)
{
	self->state_handler_pft = target;

    return C_RES_TRANS;
}

static inline crf_hsm_result_ten crf_hsm_ignored(crf_hsm_tst *self)
{
    (void)self;
    return C_RES_IGNORED;
}

static inline crf_hsm_result_ten crf_hsm_handled(crf_hsm_tst *self)
{
    (void)self;
    return C_RES_HANDLED;
	
}

static inline crf_hsm_state_tpft crf_hsm_get_state(crf_hsm_tst *self)
{
	return self->state_handler_pft;
}

#endif /* INC_CHSM_H_ */
