#ifndef BUS_DRIVER_H
#define BUS_DRIVER_H

#include "crf.h"
#include <stdbool.h>
#include "events.h"

typedef struct
{
    crf_hsm_tst    super;

    uint16_t    tmp_u16;
} bus_driver_tst;

void bus_driver_top(crf_hsm_tst *self, const crf_event_tst  *e_pst);

#endif