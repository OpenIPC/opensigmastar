#define MI_MODULE_NAME "gfx"

#include "mi_common_datatype.h"
#include "mi_gfx_datatype.h"
#include "mi_gfx.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "gfx_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_GFX_Open(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_GFX_OPEN);
    return s32Ret;
}

MI_S32 MI_GFX_Close(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_GFX_CLOSE);
    return s32Ret;
}

MI_S32 MI_GFX_WaitAllDone(MI_BOOL bWaitAllDone, MI_U16 u16TargetFence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_WaitAllDone_t stWait;

    stWait.bWaitAllDone = bWaitAllDone;
    stWait.u16TargetFence = u16TargetFence;
    s32Ret = MI_SYSCALL(MI_GFX_WAIT_ALL_DONE, &stWait);
    return s32Ret;
}

MI_S32 MI_GFX_QuickFill(MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_QuickFill_t stQuickFill;

    if (pstDst == NULL)
    {
        DBG_ERR(93, "[%s][%d]MI_GFX_QuickFill param invaild!\n", __FILE__, 93);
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
    if (s32Ret == MI_SUCCESS && pu16Fence != NULL)
    {
        *pu16Fence = stQuickFill.u16Fence;
    }
    return s32Ret;
}

MI_S32 MI_GFX_GetAlphaThresholdValue(MI_U8 *pu8ThresholdValue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ThresholdValue = 1;

    if (pu8ThresholdValue == NULL)
    {
        DBG_ERR(125, "[%s][%d]MI_GFX_GetAlphaThresholdValue param invaild!\n", __FILE__, 125);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    s32Ret = MI_SYSCALL(MI_GFX_GET_ALPHA_THRESHOLD_VALUE, &u8ThresholdValue);
    if (s32Ret == MI_SUCCESS)
    {
        *pu8ThresholdValue = u8ThresholdValue;
    }
    return s32Ret;
}

MI_S32 MI_GFX_SetAlphaThresholdValue(MI_U8 u8ThresholdValue)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_GFX_SET_ALPHA_THRESHOLD_VALUE, &u8ThresholdValue);
    return s32Ret;
}

MI_S32 MI_GFX_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst,
                      MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_GFX_BitBlit_t stBitBlit;

    memset(&stBitBlit, 0, sizeof(MI_GFX_BitBlit_t));
    if (pstSrc == NULL || pstDst == NULL)
    {
        DBG_ERR(153, "[%s][%d]MI_GFX_BitBlit param invaild!\n", __FILE__, 153);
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
        stBitBlit.stOpt.stSrcColorKeyInfo.bEnColorKey = 0;
        stBitBlit.stOpt.stDstColorKeyInfo.bEnColorKey = 0;
        stBitBlit.stOpt.eMirror = E_MI_GFX_MIRROR_NONE;
        memset(&stBitBlit.stOpt.stClipRect, 0, sizeof(MI_GFX_Rect_t));
    }
    else
    {
        memcpy(&stBitBlit.stOpt, pstOpt, sizeof(MI_GFX_Opt_t));
    }
    memcpy(&stBitBlit.stSrc, pstSrc, sizeof(MI_GFX_Surface_t));
    memcpy(&stBitBlit.stDst, pstDst, sizeof(MI_GFX_Surface_t));
    s32Ret = MI_SYSCALL(MI_GFX_BIT_BLIT, &stBitBlit);
    if (s32Ret == MI_SUCCESS && pu16Fence != NULL)
    {
        *pu16Fence = stBitBlit.u16Fence;
    }
    return s32Ret;
}

MI_S32 MI_GFX_DrawLine(MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret;
    MI_GFX_DrawLine_t stDrawLine;

    if (!pstDst || !pstLine)
    {
        DBG_ERR(__LINE__, "MI_GFX_DrawLine param invaild!\n");
        return MI_ERR_GFX_INVALID_PARAM;
    }

    memset(&stDrawLine, 0, sizeof(stDrawLine));
    stDrawLine.stDst = *pstDst;
    stDrawLine.stLine = *pstLine;
    s32Ret = MI_SYSCALL(MI_GFX_DRAW_LINE, &stDrawLine);
    if (s32Ret == MI_SUCCESS && pu16Fence)
        *pu16Fence = stDrawLine.u16Fence;
    return s32Ret;
}

MI_S32 MI_GFX_SetPalette(MI_GFX_ColorFmt_e eColorFmt, MI_GFX_Palette_t *pstPalette)
{
    MI_GFX_SetPalette_t stSetPalette;

    if (!pstPalette || pstPalette->u16PalStart > pstPalette->u16PalEnd || pstPalette->u16PalEnd > 255
        || eColorFmt > E_MI_GFX_FMT_I8)
        return MI_ERR_GFX_INVALID_PARAM;

    stSetPalette.stPalette = *pstPalette;
    stSetPalette.eColorFmt = eColorFmt;
    return MI_SYSCALL(MI_GFX_SET_PALETTE, &stSetPalette);
}

MI_S32 MI_GFX_GetARGB1555AlphaValue(MI_U8 *pu8Value)
{
    MI_S32 s32Ret;
    MI_U8 u8Value = 1;

    if (!pu8Value)
    {
        DBG_ERR(__LINE__, "MI_GFX_GetARGB1555AlphaValue param invaild!\n");
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_ARGB1555_ALPHA_VALUE, &u8Value);
    if (s32Ret == MI_SUCCESS)
        *pu8Value = u8Value;
    return s32Ret;
}

MI_S32 MI_GFX_SetARGB1555AlphaValue(MI_U8 u8Value)
{
    return MI_SYSCALL(MI_GFX_SET_ARGB1555_ALPHA_VALUE, &u8Value);
}

MI_S32 MI_GFX_GetInitialScalingCoeff(MI_U16 *pu16Coeff)
{
    MI_S32 s32Ret;
    MI_U16 u16Coeff = 500;

    if (!pu16Coeff)
    {
        DBG_ERR(__LINE__, "MI_GFX_GetInitialScalingCoeff param invaild!\n");
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_GFX_GET_SCALING_COEFFICIENT, &u16Coeff);
    if (s32Ret == MI_SUCCESS)
        *pu16Coeff = u16Coeff;
    return s32Ret;
}

MI_S32 MI_GFX_SetInitialScalingCoeff(MI_U16 u16Coeff)
{
    return MI_SYSCALL(MI_GFX_SET_SCALING_COEFFICIENT, &u16Coeff);
}

MI_S32 MI_GFX_InitDev(MI_GFX_InitParam_t *pstInitParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_GFX_DeInitDev(void)
{
    return MI_SUCCESS;
}

MI_S32 mi_gfx_PendingDone(MI_U16 u16TargetFence)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_GFX_PENDING_DONE, &u16TargetFence);
    return s32Ret;
}
