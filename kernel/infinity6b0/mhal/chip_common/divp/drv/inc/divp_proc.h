#ifndef _MHAL_CHIP_COMMON_DIVP_DRV_INC_DIVP_PROC_H_
#define _MHAL_CHIP_COMMON_DIVP_DRV_INC_DIVP_PROC_H_

#include "cam_os_wrapper.h"
#include "mdrv_divp.h"

extern DivpPrivateDevData g_stDipRes[1];

extern unsigned char MST_SRAM2_Main_DIP[640];

extern long unsigned int gDipDevReport;

extern CamOsTsem_t gstTsem;

#endif
