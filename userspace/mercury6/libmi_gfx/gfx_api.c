#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_gfx version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181532
#define MI_MODULE_NAME "gfx"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_gfx_datatype.h"
#include "mi_print.h"
#include "mi_gfx.h"
#include "gfx_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_GFX_Open(MI_GFX_DEV GfxDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_WRAPPER_DEVICE_Open();
    if (stDeviceAttr.midev_fd < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return s32Ret;
}

inline MI_S32 MI_GFX_Close(MI_GFX_DEV GfxDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}

MI_S32 MI_GFX_WaitAllDone(MI_GFX_DEV GfxDevId, MI_BOOL bWaitAllDone, MI_U16 u16TargetFence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_WaitAllDone_t stWait;

    stWait.bWaitAllDone = bWaitAllDone;
    stWait.u16TargetFence = u16TargetFence;
    s32Ret = MI_SYSCALL(MI_GFX_WAIT_ALL_DONE, &stWait);

    return s32Ret;
}

MI_S32 MI_GFX_QuickFill(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal,
                        MI_U16 *pu16Fence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_QuickFill_t stQuickFill;

    if (pstDst == NULL)
    {
        DBG_ERR(121, "[%s][%d]MI_GFX_QuickFill param invaild!\n", __FILE__, 121);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstDstRect == NULL)
    {
        stQuickFill.stDstRect.s32Xpos = 0;
        stQuickFill.stDstRect.s32Ypos = 0;
        stQuickFill.stDstRect.u32Width = pstDst->u32Width;
        stQuickFill.stDstRect.u32Height = pstDst->u32Height;
    }
    else
    {
        memcpy(&stQuickFill.stDstRect, pstDstRect, sizeof(MI_GFX_Rect_t));
    }

    memcpy(&stQuickFill.stDst, pstDst, sizeof(MI_GFX_Surface_t));
    stQuickFill.u32ColorVal = u32ColorVal;
    s32Ret = MI_SYSCALL(MI_GFX_QUICK_FILL, &stQuickFill);

    if ((s32Ret == MI_SUCCESS) && (pu16Fence != NULL))
    {
        *pu16Fence = stQuickFill.u16Fence;
    }

    return s32Ret;
}

MI_S32 MI_GFX_DrawLine(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_IOCTL_DrawLine_t stDrawLine;

    if ((pstLine == NULL) || (pstDst == NULL))
    {
        DBG_ERR(158, "[%s][%d][%s] param invaild!\n", __FILE__, 158, __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    memcpy(&stDrawLine.stDst, pstDst, sizeof(MI_GFX_Surface_t));
    memcpy(&stDrawLine.stLine, pstLine, sizeof(MI_GFX_Line_t));

    s32Ret = MI_SYSCALL(MI_GFX_DRAW_LINE, &stDrawLine);

    if ((s32Ret == MI_SUCCESS) && (pu16Fence != NULL))
    {
        *pu16Fence = stDrawLine.u16Fence;
    }

    return s32Ret;
}

MI_S32 MI_GFX_GetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 *pu8ThresholdValue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ThresholdValue = 1;

    if (pu8ThresholdValue == NULL)
    {
        DBG_ERR(184, "[%s][%d]MI_GFX_GetARGB8888To1555AlphaThreshold param invaild!\n", __FILE__, 184);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_ARGB8888_TO_1555_ALPHA_THRESHOLD, &u8ThresholdValue);

    if (s32Ret == MI_SUCCESS)
    {
        *pu8ThresholdValue = u8ThresholdValue;
    }

    return s32Ret;
}

MI_S32 MI_GFX_SetARGB8888To1555AlphaThreshold(MI_GFX_DEV GfxDevId, MI_U8 u8ThresholdValue)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_GFX_SET_ARGB8888_TO_1555_ALPHA_THRESHOLD, &u8ThresholdValue);

    return s32Ret;
}

MI_S32 MI_GFX_BitBlit(MI_GFX_DEV GfxDevId, MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst,
                      MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_BitBlit_t stBitBlit;

    memset(&stBitBlit, 0, sizeof(MI_GFX_BitBlit_t));

    if ((pstDst == NULL) || (pstSrc == NULL))
    {
        DBG_ERR(220, "[%s][%d]MI_GFX_BitBlit param invaild!\n", __FILE__, 220);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstSrcRect == NULL)
    {
        stBitBlit.stSrcRect.s32Xpos = 0;
        stBitBlit.stSrcRect.s32Ypos = 0;
        stBitBlit.stSrcRect.u32Width = pstSrc->u32Width;
        stBitBlit.stSrcRect.u32Height = pstSrc->u32Height;
    }
    else
    {
        memcpy(&stBitBlit.stSrcRect, pstSrcRect, sizeof(MI_GFX_Rect_t));
    }

    if (pstDstRect == NULL)
    {
        stBitBlit.stDstRect.s32Xpos = 0;
        stBitBlit.stDstRect.s32Ypos = 0;
        stBitBlit.stDstRect.u32Width = pstDst->u32Width;
        stBitBlit.stDstRect.u32Height = pstDst->u32Height;
    }
    else
    {
        memcpy(&stBitBlit.stDstRect, pstDstRect, sizeof(MI_GFX_Rect_t));
    }

    if (pstOpt == NULL)
    {
        stBitBlit.stOpt.stSrcColorKeyInfo.bEnColorKey = FALSE;
        stBitBlit.stOpt.stDstColorKeyInfo.bEnColorKey = FALSE;
        stBitBlit.stOpt.eMirror = E_MI_GFX_MIRROR_NONE;
        memset(&stBitBlit.stOpt.stClipRect, 0, sizeof(MI_GFX_Rect_t));
    }
    else
    {
        memcpy(&stBitBlit.stOpt, pstOpt, sizeof(MI_GFX_Opt_t));
    }

    memcpy(&stBitBlit.stSrc, pstSrc, sizeof(MI_GFX_Surface_t));
    memcpy(&stBitBlit.stDst, pstDst, sizeof(MI_GFX_Surface_t));

    s32Ret = MI_SYSCALL(MI_GFX_BITBLIT, &stBitBlit);

    if ((s32Ret == MI_SUCCESS) && (pu16Fence != NULL))
    {
        *pu16Fence = stBitBlit.u16Fence;
    }

    return s32Ret;
}

MI_S32 MI_GFX_SetPalette(MI_GFX_DEV GfxDevId, MI_GFX_ColorFmt_e eColorFmt, MI_GFX_Palette_t *pstPalette)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_IOCTL_Palette_t stIOCTLPalatte;

    if ((pstPalette == NULL)
        || (pstPalette->u16PalEnd > 255)
        || (pstPalette->u16PalStart > pstPalette->u16PalEnd)
        || (eColorFmt > E_MI_GFX_FMT_I8))
    {
        return MI_ERR_GFX_INVALID_PARAM;
    }

    memcpy(&stIOCTLPalatte.stPalette, pstPalette, sizeof(MI_GFX_Palette_t));
    stIOCTLPalatte.eColorFmt = eColorFmt;
    s32Ret = MI_SYSCALL(MI_GFX_SET_PALETTE, &stIOCTLPalatte);

    return s32Ret;
}

MI_S32 MI_GFX_GetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 *pu8AlphaValue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8AlphaValue = 1;

    if (pu8AlphaValue == NULL)
    {
        DBG_ERR(305, "[%s][%d]MI_GFX_GetARGB1555To8888AlphaValue param invaild!\n", __FILE__, 305);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_ARGB1555_TO_8888_ALPHA_VALUE, &u8AlphaValue);

    if (s32Ret == MI_SUCCESS)
    {
        *pu8AlphaValue = u8AlphaValue;
    }

    return s32Ret;
}

MI_S32 MI_GFX_SetARGB1555To8888AlphaValue(MI_GFX_DEV GfxDevId, MI_U8 u8AlphaValue)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_GFX_SET_ARGB1555_TO_8888_ALPHA_VALUE, &u8AlphaValue);

    return s32Ret;
}

MI_S32 MI_GFX_GetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 *pu16ScalingCoefficient)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16ScalingCoefficient;

    if (pu16ScalingCoefficient == NULL)
    {
        DBG_ERR(339, "[%s][%d]MI_GFX_GetScalingCoeff param invaild!\n", __FILE__, 339);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_SCALING_COEFFICIENT, &u16ScalingCoefficient);

    if (s32Ret == MI_SUCCESS)
    {
        *pu16ScalingCoefficient = u16ScalingCoefficient;
    }

    return s32Ret;
}

MI_S32 MI_GFX_SetInitialScalingCoeff(MI_GFX_DEV GfxDevId, MI_U16 u16ScalingCoefficient)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if ((u16ScalingCoefficient < 1) || (u16ScalingCoefficient > 999))
    {
        DBG_ERR(361, "[%s][%d]MI_GFX_SetScalingCoeff param invaild!\n", __FILE__, 361);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_SET_SCALING_COEFFICIENT, &u16ScalingCoefficient);

    return s32Ret;
}

MI_S32 mi_gfx_PendingDone(MI_GFX_DEV GfxDevId, MI_U16 u16TargetFence)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_GFX_PENDING_DONE, &u16TargetFence);

    return s32Ret;
}

MI_S32 MI_GFX_CreateDev(MI_GFX_DEV GfxDevId, MI_GFX_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_WRAPPER_DEVICE_Open();
    if (stDeviceAttr.midev_fd < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return s32Ret;
}

MI_S32 MI_GFX_DestroyDev(MI_GFX_DEV GfxDevId)
{
    return MI_GFX_Close(GfxDevId);
}
