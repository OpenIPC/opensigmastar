#ifndef _MDRV_GRAPHIC_ADAPTER_H_
#define _MDRV_GRAPHIC_ADAPTER_H_

#include "mhal_common.h"
#include "mdrv_graphic_type.h"

void sstar_FB_InitContext(void);

MS_BOOL sstar_FB_Init(MS_U32 u32GopIdx, MS_U16 timingWidth, MS_U16 timingHeight, MS_U16 hstart);

MS_BOOL sstar_FB_DeInit(void);

void sstar_FB_SetHMirror(MS_U8 u8GOP, MS_BOOL bEnable);

void sstar_FB_SetVMirror(MS_U8 u8GOP, MS_BOOL bEnable);

void sstar_FB_OutputColor_EX(MS_U8 u8GOP, DRV_FB_OutputColorSpace_e type);

void sstar_FB_MIUSel(MS_U8 u8GOP, DRV_FB_GOP_MiuSel_e MiuSel);

void sstar_FB_SetDst(MS_U8 u8GOP, DRV_FB_GOP_DstType_e eDsttype, MS_BOOL bOnlyCheck);

void sstar_FB_EnableTransClr_EX(MS_U8 u8GOP, DRV_FB_GOP_TransClrFmt_e eFmt, MS_BOOL bEnable);

void sstar_FB_SetBlending(MS_U8 u8GOP, MS_U8 u8win, MS_BOOL bEnable, MS_U8 u8coef);

void sstar_FB_SetGwinInfo(MS_U8 u8GOP, MS_U8 u8win, DRV_FB_GwinInfo_t WinInfo);

void sstar_FB_SetStretchWin(MS_U8 u8GOP, MS_U16 u16x, MS_U16 u16y, MS_U16 u16width, MS_U16 u16height);

void sstar_FB_SetHScale(MS_U8 u8GOP, MS_BOOL bEnable, MS_U16 u16src, MS_U16 u16dst);

void sstar_FB_SetVScale(MS_U8 u8GOP, MS_BOOL bEnable, MS_U16 u16src, MS_U16 u16dst);

void sstar_FB_EnableGwin(MS_U8 u8GOP, MS_U8 u8win, MS_BOOL bEnable);

void sstar_FB_BeginTransaction(MS_U8 u8Gop);

void sstar_FB_EndTransaction(MS_U8 u8Gop);

void sstar_FB_WaitForVsync(void);

MS_U16 sstar_FB_GetBpp(DRV_FB_GOP_ColorFmt_e eColorFmt);

void sstar_FB_SetTransClr_8888(MS_U8 u8Gop, MS_U32 clr, MS_U32 mask);

void sstar_FB_SetPalette(MS_U8 u8Gop, MS_U8 u8Alpha, MS_U8 u8Red, MS_U8 u8Green, MS_U8 u8Blue, MS_U8 u8Idx);

void sstar_FB_SetAlphaOpaque(MS_U8 u8Gop, MS_BOOL bEnable);

MS_BOOL sstar_FB_IsSupportMultiAlpha(MS_U8 u8Gop);

void sstar_FB_EnableMultiAlpha(MS_U8 u8Gop, MS_BOOL bEnable);

void sstar_FB_SetAlpha0(MS_U8 u8GopId, MS_U8 u8GwinId, MS_U8 u8Alpha0);

void sstar_FB_SetAlpha1(MS_U8 u8GopId, MS_U8 u8GwinId, MS_U8 u8Alpha1);

void sstar_FB_SetNewAlphaMode(MS_U8 u8Gop, MS_U8 u8win, MS_BOOL bEnable);

int sstar_FB_getCurOPTiming(int *ret_width, int *ret_height, int *ret_hstart);

void sstar_FB_setHstart(MS_U8 u8GOP, MS_U16 u16PanelHStr);

MS_BOOL sstar_FB_CreateFBInfo(MS_U8 gopId, MS_U8 gwinId, MS_U16 width, MS_U16 height, DRV_FB_GOP_ColorFmt_e fmt, MS_U16 pitch, MS_PHY phyAddr);

void sstar_FB_DestroyFBInfo(MS_U8 gwinId);

MS_BOOL sstar_FB_SetOSDBlendingFormula(MS_U8 u8Gop, MS_BOOL bPremul);

void sstar_FB_EnableAlphaInverse(MS_U8 u8Gop, MS_BOOL bEnable);

void sstar_FB_InitLayerSetting(MS_U32 *u32GopIdx, MS_U32 *u32LayerIdx, MS_U8 u8GopCount);

MS_BOOL sstar_FB_SupportSetArgb1555Alpha(MS_U8 u8Gop);

MS_BOOL sstar_FB_SupportScaleUp(MS_U8 u8Gop);

MS_BOOL sstar_FB_GetAlignment(DRV_FB_Align_e eAlignType, DRV_FB_GOP_ColorFmt_e eColorFmt, MS_U8 *u8Value);

MS_BOOL sstar_FB_AutoSyncOPTimingON(MS_U8 u8GOP, DRV_FB_StretchWinInfo_t *pstStrechWin);

MS_BOOL sstar_FB_AutoSyncOPTimingOFF(MS_U8 u8GOP);

#endif
