#ifndef _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_

#include <linux/types.h>

u8 HalRgnIfInit(void);

u8 HalRgnIfQuery(void *pCtx, void *pCfg);

#endif
