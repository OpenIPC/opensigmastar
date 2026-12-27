#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_rgnsub.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vdisp_blit.h"
#include "mi_module_define.h"

MI_S32 MI_VDISP_BLIT_Fill(MI_SYS_BufInfo_t *pstOutBufInfo, MI_SYS_WindowRect_t *pWinRect, MI_U32 u32ColorVal)
{
    MI_SYS_WindowRect_t rect;

    if (!pWinRect)
    {
        rect.u16X      = 0;
        rect.u16Y      = 0;
        rect.u16Width  = pstOutBufInfo->stFrameData.u16Width;
        rect.u16Height = pstOutBufInfo->stFrameData.u16Height;
    }
    else
    {
        rect.u16X      = pWinRect->u16X;
        rect.u16Y      = pWinRect->u16Y;
        rect.u16Width  = pWinRect->u16Width;
        rect.u16Height = pWinRect->u16Height;
    }
    DBG_INFO(41, "fill (%d %d %d %d) with background color! \n", rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);

    return g_miSysInternalApis.mi_sys_BufFillPa(&pstOutBufInfo->stFrameData, u32ColorVal, &rect);
}

MI_U16 MI_VDISP_BLIT_VdispBlitFill(MI_SYS_BufInfo_t *buf, MI_COMMON_RGNSUB_Rect_t *pRect, MI_U32 u32ColorVal)
{
    MI_S32              ret;
    MI_SYS_WindowRect_t rect;
    MI_SYS_FrameData_t  stSysFrame;

    CamOsMemcpy(&stSysFrame, &buf->stFrameData, sizeof(stSysFrame));
    if (!pRect)
    {
        rect.u16X      = 0;
        rect.u16Y      = 0;
        rect.u16Width  = stSysFrame.u16Width;
        rect.u16Height = stSysFrame.u16Height;
    }
    else
    {
        rect.u16X      = pRect->left;
        rect.u16Y      = pRect->top;
        rect.u16Width  = pRect->right - pRect->left;
        rect.u16Height = pRect->bottom - pRect->top;
    }
    DBG_INFO(67, "rect %d %d %d %d \n", rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
    ret = g_miSysInternalApis.mi_sys_BufFillPa(&stSysFrame, u32ColorVal, &rect);

    return ret;
}

MI_S32 MI_VDISP_BLIT_VdispBlitOpen(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_VDISP_BLIT_VdispBlitClose(void)
{
    return MI_SUCCESS;
}
