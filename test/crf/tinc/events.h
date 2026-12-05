/*
 * chsm_test.h
 *
 *  Created on: 2019. febr. 4.
 *      Author: jszeman
 */

#ifndef EVENTS_H_
#define EVENTS_H_

#include <stdint.h>
#include "crf.h"


typedef struct event_bus_data_tst
{
    crf_event_tst      e;
    uint16_t        id;
    uint8_t         dlc;
    uint8_t         rtr;
    uint8_t         data[8];
} event_bus_data_tst;

typedef struct event_small_tst
{
    crf_event_tst      e;
    uint16_t        value;
} event_small_tst;

typedef struct event_large_tst
{
    crf_event_tst      e;
    uint32_t        value[10];
} event_large_tst;



#define TEST_EVENTS_SIGNALS(X) \
    X(TEST_SIG_SEND_DATA, crf_event_tst)     \
    X(TEST_SIG_START_WAIT, crf_event_tst)    \
    X(TEST_SIG_STOP_WAIT, crf_event_tst)     \
    X(TEST_SIG_DATA_RECEIVED, crf_event_tst) \
    X(TEST_SIG_TICK_1MS, crf_event_tst)      \
                                             \
    X(TEST_SIG_READ, event_bus_data_tst)     \
    X(TEST_SIG_WRITE, event_bus_data_tst)    \
    X(TEST_SIG_RECEIVE, event_small_tst)     \
    X(TEST_SIG_CANCEL, crf_event_tst)

TEST_EVENTS_SIGNALS(CRF_SIGNAL_DECLARE)

#endif /* #ifndef EVENTS_H_
 */