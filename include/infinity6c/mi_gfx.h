#ifndef _MI_GFX_H_
#define _MI_GFX_H_

#include "mi_common.h"
#include "mi_gfx_datatype.h"

#define GFX_MAJOR_VERSION 3
#define GFX_SUB_VERSION 4
#define MACRO_TO_STR(macro) #macro
#define GFX_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_gfx_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_gfx_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_gfx_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_GFX_API_VERSION GFX_VERSION_STR(GFX_MAJOR_VERSION, GFX_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_GFX_Open(MI_GFX_DEV GfxDevId);
MI_S32 MI_GFX_Close(MI_GFX_DEV GfxDevId);
MI_S32 MI_GFX_WaitAllDone(MI_GFX_DEV GfxDevId, MI_BOOL bWaitAllDone, MI_U16 u16TargetFence);
MI_S32 MI_GFX_QuickFill(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal,
                        MI_U16 *pu16Fence);
MI_S32 MI_GFX_DrawLine(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence);
MI_S32 MI_GFX_GetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 *pu8ThresholdValue);
MI_S32 MI_GFX_SetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 u8ThresholdValue);
MI_S32 MI_GFX_BitBlit(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect,
                      MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence);
MI_S32 MI_GFX_SetPalette(MI_GFX_DEV GfxDevId, MI_GFX_ColorFmt_e eColorFmt, MI_GFX_Palette_t *pstPalette);
MI_S32 MI_GFX_GetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 *pu8AlphaValue);
MI_S32 MI_GFX_SetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 u8AlphaValue);
MI_S32 MI_GFX_GetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 *pu16ScalingCoefficient);
MI_S32 MI_GFX_SetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 u16ScalingCoefficient);
MI_S32 MI_GFX_CreateDev(MI_GFX_DEV GfxDevId, MI_GFX_DevAttr_t *pstDevAttr);
MI_S32 MI_GFX_DestroyDev(MI_GFX_DEV GfxDevId);

#ifdef __cplusplus
}
#endif

#endif
