#ifndef _CHIP_COMMON_ISPSCL_DRV_INC_DRV_ISPSCL_PRIVATE_H_
#define _CHIP_COMMON_ISPSCL_DRV_INC_DRV_ISPSCL_PRIVATE_H_

#include "../../common/drv_ispscl_general.h"
#include "../../hal/mercury6/pub/hal_ispscl.h"

typedef struct
{
    ISPSCL_HAL_HANDLE pHalHnd;
    ISPSCL_CONFIG_t tIspSclDrvCfg[16];
} IspScl_Drv_Handle_t;

#endif
