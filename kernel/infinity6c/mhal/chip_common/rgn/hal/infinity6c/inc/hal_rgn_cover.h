#ifndef _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_COVER_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_COVER_H_

#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../../../drv/pub/mhal_rgn_datatype.h"
#include <linux/types.h>

u32 HalCoverGetBaseAddr(u32 u32CoverId);

u32 HalCoverGetWinBaseAddr(u32 u32CoverId, u32 u32LayerId);

void HalCoverSetWindowSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, MhalRgnWindowConfig_t *ptWinCfg);

void HalCoverSetColor(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, u8 u8R, u8 u8G, u8 u8B);

void HalCoverSetEnableWin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, u8 bEn);

#endif
