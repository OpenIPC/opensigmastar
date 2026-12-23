#ifndef _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_GOP_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_GOP_H_

#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../../../drv/pub/mhal_rgn_datatype.h"
#include <linux/types.h>

u32 HalGopGetRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg);

u32 HalGopGetOsdRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg);

u32 HalGopGetGwinRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg, u8 u8GwinId);

void HalGopWriteDoubleBuffer(DrvRgnCtxConfig_t *pstRgnCtxCfg);

void HalGopOsdInit(DrvRgnCtxConfig_t *pstRgnCtxCfg);

void HalGopOsdEnable(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bEn);

void HalGopSetSlowThdSel(DrvRgnCtxConfig_t *pstRgnCtxCfg);

void HalGopInit(DrvRgnCtxConfig_t *pstRgnCtxCfg);

void HalGopInitGwin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId);

void HalGopSetColorKey(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bColorKeyEn, u8 u8ColorKeyR, u8 u8ColorKeyG, u8 u8ColorKeyB, u8 bVYU);

void HalGopSetEnableGwin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u8 bEn);

void HalGopSetGwinSrcFmt(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopPixelFormat_e enFmt);

void HalGopSetArgb1555Alpha(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopGwinArgb1555AlpahType_e eAlphaType, u8 u8AlphaVal);

void HalGopSetAlphaBlending(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopGwinAlphaType_e eAlphType, u8 u8ConAlphVal);

void HalGopSetStretchWindowSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnWindowConfig_t *pstSrcWinCfg, MhalRgnWindowConfig_t *pstDstWinCfg);

void HalGopSetGwinSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnWindowConfig_t *pstGwinCfg, MhalRgnGopPixelFormat_e enPixelFmt);

void HalGopSetGwinMemPitch(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u32 u32MemPitch);

void HalGopUpdateBase(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u64 u64BaseAddr);

void HalGopUpdateBaseXoffset(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u16 u16Xoffset);

void HalGopGetClkIdx(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 *pu32ClkIdx);

void HalGopSetEncVsTrig(DrvRgnCtxConfig_t *pstRgnCtxCfg);

void HalGopSetEncMode(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnGopEncMode_e enEncMode);

void HalGopSetPaletteTbl(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnGopPaletteTblConfig_t *pstPaletteTblCfg);

void HalGopSetSwReset(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bEn);

void HalGopSetForceNonGate(DrvRgnCtxConfig_t *pstRgnCtxCfg);

#endif
