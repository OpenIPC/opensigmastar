#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_OS_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_OS_H_

#include <linux/types.h>

void *DrvRgnOsMemAlloc(u32 u32Size);

void DrvRgnOsMemRelease(void *pPtr);

u8 DrvRgnOsSetGopClkEnable(void *pCtx);

u8 DrvRgnOsSetGopClkDisable(void *pCtx, u8 bEn);

#endif
