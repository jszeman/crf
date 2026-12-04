#ifndef DEV_DRIVER_H
#define DEV_DRIVER_H

#include "crf.h"
#include <stdbool.h>
#include "events.h"

#define DEV_DRV_LOG_SIZE 1024

typedef struct
{
    crf_hsm_tst    sm;
    
    char        log_buff[DEV_DRV_LOG_SIZE];
    char        *log;

    bool        response_complete;
    bool        timeout;

} dev_driver_tst;

void dev_driver_clear_log(dev_driver_tst  *self);

crf_hsm_result_ten dev_driver_top(crf_hsm_tst *self, const crf_event_tst  *e_pst);

#endif