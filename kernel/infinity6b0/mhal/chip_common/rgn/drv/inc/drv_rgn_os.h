#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_OS_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_OS_H_

#include "drv_gop.h"

unsigned char DrvRgnOsSetGopClkEnable(DrvGopIdType_e eGopId);

unsigned char DrvRgnOsSetGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn);

#endif
