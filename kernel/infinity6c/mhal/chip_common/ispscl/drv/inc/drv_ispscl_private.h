#ifndef _MHAL_CHIP_COMMON_ISPSCL_DRV_INC_DRV_ISPSCL_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISPSCL_DRV_INC_DRV_ISPSCL_PRIVATE_H_

#include "../../common/drv_ispscl_general.h"
#include "../../hal/infinity6c/pub/hal_ispscl.h"

typedef struct
{
    ISPSCL_HAL_HANDLE pHalHnd;
    ISPSCL_CONFIG_t tIspSclDrvCfg[4];
} IspScl_Drv_Handle_t;

#endif
