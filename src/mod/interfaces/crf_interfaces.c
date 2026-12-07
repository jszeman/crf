/* Signals of the interface headers in src/mod */

#include "crf.h"
#include "mod/crf_sys_if.h"
#include "mod/crf_i2c_driver_if.h"
#include "mod/crf_spi_driver_if.h"
#include "mod/crf_mem_driver_if.h"
#include "mod/crf_can_if.h"

CRF_SYS_SIGNALS(CRF_SIGNAL_DEFINE)
CRF_I2C_DRIVER_SIGNALS(CRF_SIGNAL_DEFINE)
CRF_SPI_DRIVER_SIGNALS(CRF_SIGNAL_DEFINE)
CRF_MEM_DRIVER_SIGNALS(CRF_SIGNAL_DEFINE)
CRF_CAN_SIGNALS(CRF_SIGNAL_DEFINE)
