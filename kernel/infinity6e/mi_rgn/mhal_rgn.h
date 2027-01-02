#ifndef _MHAL_RGN_H_
#define _MHAL_RGN_H_

#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_rgn_datatype.h"

MS_S32 MHAL_RGN_SetupCmdQ(MHAL_CMDQ_CmdqInterface_t *pstCmdInf, MHAL_RGN_CmdqType_e eRgnCmdqId);

MS_S32 MHAL_RGN_CoverInit(void);

MS_S32 MHAL_RGN_CoverDeinit(void);

MS_S32 MHAL_RGN_CoverSetColor(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32Color);

MS_S32 MHAL_RGN_CoverSetWindow(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32X, MS_U32 u32Y, MS_U32 u32Width, MS_U32 u32Height);

MS_S32 MHAL_RGN_CoverEnable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer);

MS_S32 MHAL_RGN_CoverDisable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer);

MS_S32 MHAL_RGN_GopInit(void);

MS_S32 MHAL_RGN_GopDeinit(void);

MS_S32 MHAL_RGN_SetGopBindOsd(MS_U32 eGopNum);

MS_S32 MHAL_RGN_GetGopBindOsd(MS_U32 *eGopNum);

MS_S32 MHAL_RGN_GopSetPalette(MHAL_RGN_GopType_e eGopId, MS_U8 u8Alpha, MS_U8 u8Red, MS_U8 u8Green, MS_U8 u8Blue, MS_U8 u8Idx);

MS_S32 MHAL_RGN_GopSetBaseWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopWindowConfig_t *ptSrcWinCfg, MHAL_RGN_GopWindowConfig_t *ptDstWinCfg);

MS_S32 MHAL_RGN_GopGwinSetPixelFormat(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopPixelFormat_e eFormat);

MS_S32 MHAL_RGN_GopGwinSetWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U32 u32Width, MS_U32 u32Height, MS_U32 u32Stride, MS_U32 u32X, MS_U32 u32Y);

MS_S32 MHAL_RGN_GopGwinSetBufferXoffset(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U16 u16Xoffset);

MS_S32 MHAL_RGN_GopGwinSetBuffer(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_PHYADDR phyAddr);

MS_S32 MHAL_RGN_GopGwinEnable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId);

MS_S32 MHAL_RGN_GopGwinDisable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId);

MS_S32 MHAL_RGN_GopSetColorkey(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn, MS_U8 u8R, MS_U8 u8G, MS_U8 u8B);

MS_S32 MHAL_RGN_GopSetAlphaType(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinAlphaType_e eAlphaType, MS_U8 u8ConstAlphaVal);

MS_S32 MHAL_RGN_GopSetArgb1555AlphaVal(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinArgb1555Def_e eAlphaType, MS_U8 u8AlphaVal);

MS_S32 MHAL_RGN_GopSetAlphaZeroOpaque(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn, MS_BOOL bConstAlpha, MHAL_RGN_GopPixelFormat_e eFormat);

MS_S32 MHAL_RGN_GopSetCscConfig(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopCscConfig_t *pCscCfg);

MS_S32 MHAL_RGN_GetChipCapability(MHAL_RGN_ChipCapType_e eType, MHAL_RGN_GopPixelFormat_e eFormat);

MS_S32 MHAL_RGN_GopInit(void);

MS_S32 MHAL_RGN_GopDeinit(void);

#endif
