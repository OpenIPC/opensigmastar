#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_debug.h"
#include "mi_gfx_datatype.h"
#include "mi_gfx.h"
#include "gfx_ioctl.h"
#include "mi_print.h"

extern MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

MI_S32 mi_gfx_PendingDone(MI_GFX_DEV GfxDevId, MI_U16 u16TargetFence);

#define MI_SYSCALL(cmd, arg)                                          \
    ({                                                                \
        MI_S32 _rval;                                                 \
        MI_DEVICE_Context_t _env;                                     \
        MI_DEVICE_WrapperFunction_t _func;                            \
                                                                      \
        memset(&_env, 0, sizeof(_env));                               \
        _env.eFrom = E_MI_COMMON_CALL_FROM_API;                       \
        _func = MI_DEVICE_WrapperFunction(cmd);                       \
        _rval = _func(&_env, arg);                                    \
        if (_env.pstMutex)                                            \
            CamOsMutexUnlock(_env.pstMutex);                          \
        _rval;                                                        \
    })

MI_S32 MI_GFX_Open(MI_GFX_DEV GfxDevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_GFX_OPEN_DEVICE, NULL);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_Open);

MI_S32 MI_GFX_Close(MI_GFX_DEV GfxDevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_GFX_CLOSE_DEVICE, NULL);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_Close);

MI_S32 MI_GFX_WaitAllDone(MI_GFX_DEV GfxDevId, MI_BOOL bWaitAllDone, MI_U16 u16TargetFence)
{
    MI_S32 s32Ret;
    MI_GFX_WaitAllDone_t stWait;

    stWait.bWaitAllDone = bWaitAllDone;
    stWait.u16TargetFence = u16TargetFence;
    s32Ret = MI_SYSCALL(MI_GFX_WAIT_ALL_DONE, &stWait);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_WaitAllDone);

MI_S32 MI_GFX_QuickFill(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret;
    MI_GFX_QuickFill_t stQuickFill;

    if (!pstDst)
    {
        DBG_ERR(117, "[%s][%d]MI_GFX_QuickFill param invaild!\n", __FILE__, 117);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstDstRect)
    {
        memcpy(&stQuickFill.stDstRect, pstDstRect, sizeof(MI_GFX_Rect_t));
    }
    else
    {
        stQuickFill.stDstRect.s32Xpos = 0;
        stQuickFill.stDstRect.s32Ypos = 0;
        stQuickFill.stDstRect.u32Width = pstDst->u32Width;
        stQuickFill.stDstRect.u32Height = pstDst->u32Height;
    }
    memcpy(&stQuickFill.stDst, pstDst, sizeof(MI_GFX_Surface_t));
    stQuickFill.u32ColorVal = u32ColorVal;

    s32Ret = MI_SYSCALL(MI_GFX_QUICK_FILL, &stQuickFill);
    if (s32Ret == MI_SUCCESS && pu16Fence)
        *pu16Fence = stQuickFill.u16Fence;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_QuickFill);

MI_S32 MI_GFX_DrawLine(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret;
    MI_GFX_IOCTL_DrawLine_t stDrawLine;

    if (!pstDst || !pstLine)
    {
        DBG_ERR(154, "[%s][%d][%s] param invaild!\n", __FILE__, 154, __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    memcpy(&stDrawLine.stLine, pstLine, sizeof(MI_GFX_Line_t));
    memcpy(&stDrawLine.stDst, pstDst, sizeof(MI_GFX_Surface_t));

    s32Ret = MI_SYSCALL(MI_GFX_DRAW_LINE, &stDrawLine);
    if (s32Ret == MI_SUCCESS && pu16Fence)
        *pu16Fence = stDrawLine.u16Fence;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_DrawLine);

MI_S32 MI_GFX_GetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 *pu8ThresholdValue)
{
    MI_S32 s32Ret;
    MI_U8 u8ThresholdValue = 1;

    if (!pu8ThresholdValue)
    {
        DBG_ERR(180, "[%s][%d]MI_GFX_GetARGB8888To1555AlphaThreshold param invaild!\n", __FILE__, 180);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_ARGB8888_TO_1555_ALPHA_THRESHOLD, &u8ThresholdValue);
    if (s32Ret == MI_SUCCESS)
        *pu8ThresholdValue = u8ThresholdValue;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_GetARGB8888To1555AlphaThreshold);

MI_S32 MI_GFX_SetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 u8ThresholdValue)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_GFX_SET_ARGB8888_TO_1555_ALPHA_THRESHOLD, &u8ThresholdValue);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_SetARGB8888To1555AlphaThreshold);

MI_S32 MI_GFX_BitBlit(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst,
                      MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret;
    MI_GFX_BitBlit_t stBitBlit;

    memset(&stBitBlit, 0, sizeof(stBitBlit));
    if (!pstSrc || !pstDst)
    {
        DBG_ERR(216, "[%s][%d]MI_GFX_BitBlit param invaild!\n", __FILE__, 216);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstSrcRect)
    {
        memcpy(&stBitBlit.stSrcRect, pstSrcRect, sizeof(MI_GFX_Rect_t));
    }
    else
    {
        stBitBlit.stSrcRect.s32Xpos = 0;
        stBitBlit.stSrcRect.s32Ypos = 0;
        stBitBlit.stSrcRect.u32Width = pstSrc->u32Width;
        stBitBlit.stSrcRect.u32Height = pstSrc->u32Height;
    }

    if (pstDstRect)
    {
        memcpy(&stBitBlit.stDstRect, pstDstRect, sizeof(MI_GFX_Rect_t));
    }
    else
    {
        stBitBlit.stDstRect.s32Xpos = 0;
        stBitBlit.stDstRect.s32Ypos = 0;
        stBitBlit.stDstRect.u32Width = pstDst->u32Width;
        stBitBlit.stDstRect.u32Height = pstDst->u32Height;
    }

    if (pstOpt)
    {
        memcpy(&stBitBlit.stOpt, pstOpt, sizeof(MI_GFX_Opt_t));
    }
    else
    {
        stBitBlit.stOpt.stSrcColorKeyInfo.bEnColorKey = FALSE;
        stBitBlit.stOpt.stDstColorKeyInfo.bEnColorKey = FALSE;
        stBitBlit.stOpt.eMirror = E_MI_GFX_MIRROR_NONE;
        stBitBlit.stOpt.stClipRect.s32Xpos = 0;
        stBitBlit.stOpt.stClipRect.s32Ypos = 0;
        stBitBlit.stOpt.stClipRect.u32Width = 0;
        stBitBlit.stOpt.stClipRect.u32Height = 0;
    }
    memcpy(&stBitBlit.stSrc, pstSrc, sizeof(MI_GFX_Surface_t));
    memcpy(&stBitBlit.stDst, pstDst, sizeof(MI_GFX_Surface_t));

    s32Ret = MI_SYSCALL(MI_GFX_BITBLIT, &stBitBlit);
    if (s32Ret == MI_SUCCESS && pu16Fence)
        *pu16Fence = stBitBlit.u16Fence;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_BitBlit);

MI_S32 MI_GFX_SetPalette(MI_GFX_DEV GfxDevId, MI_GFX_ColorFmt_e eColorFmt, MI_GFX_Palette_t *pstPalette)
{
    MI_S32 s32Ret;
    MI_GFX_IOCTL_Palette_t stIOCTLPalatte;

    if (!pstPalette)
        return MI_ERR_GFX_INVALID_PARAM;
    if (eColorFmt > E_MI_GFX_FMT_I8 || pstPalette->u16PalStart > 255 || pstPalette->u16PalEnd > 255
        || pstPalette->u16PalStart > pstPalette->u16PalEnd)
        return MI_ERR_GFX_INVALID_PARAM;

    memcpy(&stIOCTLPalatte.stPalette, pstPalette, sizeof(MI_GFX_Palette_t));
    stIOCTLPalatte.eColorFmt = eColorFmt;

    s32Ret = MI_SYSCALL(MI_GFX_SET_PALETTE, &stIOCTLPalatte);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_SetPalette);

MI_S32 MI_GFX_GetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 *pu8AlphaValue)
{
    MI_S32 s32Ret;
    MI_U8 u8AlphaValue = 1;

    if (!pu8AlphaValue)
    {
        DBG_ERR(301, "[%s][%d]MI_GFX_GetARGB1555To8888AlphaValue param invaild!\n", __FILE__, 301);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_ARGB1555_TO_8888_ALPHA_VALUE, &u8AlphaValue);
    if (s32Ret == MI_SUCCESS)
        *pu8AlphaValue = u8AlphaValue;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_GetARGB1555To8888AlphaValue);

MI_S32 MI_GFX_SetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 u8AlphaValue)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_GFX_SET_ARGB1555_TO_8888_ALPHA_VALUE, &u8AlphaValue);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_SetARGB1555To8888AlphaValue);

MI_S32 MI_GFX_GetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 *pu16ScalingCoefficient)
{
    MI_S32 s32Ret;
    MI_U16 u16ScalingCoefficient;

    if (!pu16ScalingCoefficient)
    {
        DBG_ERR(335, "[%s][%d]MI_GFX_GetScalingCoeff param invaild!\n", __FILE__, 335);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_SCALING_COEFFICIENT, &u16ScalingCoefficient);
    if (s32Ret == MI_SUCCESS)
        *pu16ScalingCoefficient = u16ScalingCoefficient;
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_GetInitialScalingCoeff);

MI_S32 MI_GFX_SetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 u16ScalingCoefficient)
{
    MI_S32 s32Ret;

    if (u16ScalingCoefficient == 0 || u16ScalingCoefficient >= 1000)
    {
        DBG_ERR(357, "[%s][%d]MI_GFX_SetScalingCoeff param invaild!\n", __FILE__, 357);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_SET_SCALING_COEFFICIENT, &u16ScalingCoefficient);
    return s32Ret;
}
EXPORT_SYMBOL(MI_GFX_SetInitialScalingCoeff);

MI_S32 mi_gfx_PendingDone(MI_GFX_DEV GfxDevId, MI_U16 u16TargetFence)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_GFX_PENDING_DONE, &u16TargetFence);
    return s32Ret;
}
EXPORT_SYMBOL(mi_gfx_PendingDone);

MI_S32 MI_GFX_CreateDev(MI_GFX_DEV GfxDevId, MI_GFX_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_GFX_DestroyDev(MI_GFX_DEV GfxDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}
