#include <linux/kernel.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_vdisp_impl.h"
#include "mi_vdisp_blit.h"

static MI_S32 _vdisp_copy_buf_bdma(MI_SYS_FrameData_t *pstSrc, MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_FrameData_t *pstDst, MI_SYS_WindowRect_t *pstDstRect)
{
    return mi_sys_BufBlitPa(pstDst, pstDstRect, pstSrc, pstSrcRect);
}

MI_U16 vdisp_blit_copy(vdisp_copyinfo_t *copyinfo)
{
    int i;
    MI_S32 ret = 0;
    vdisp_copyinfo_plane_t *plane;
    MI_SYS_FrameData_t stSrcFrame, stDstFrame;
    MI_SYS_WindowRect_t stSrcRect, stDstRect;

    for (i = 0; i < copyinfo->plane_num; i++)
    {
        plane = &copyinfo->plane[i];
        stSrcFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_I8;
        stDstFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_I8;
        stSrcFrame.phyAddr[0] = plane->src_paddr;
        stSrcFrame.u16Width = plane->width;
        stSrcFrame.u16Height = plane->height;
        stSrcFrame.u32Stride[0] = plane->src_stride;
        stDstFrame.phyAddr[0] = plane->dst_paddr;
        stDstFrame.u16Width = plane->width;
        stDstFrame.u16Height = plane->height;
        stDstFrame.u32Stride[0] = plane->dst_stride;
        stSrcRect.u16X = 0;
        stSrcRect.u16Y = 0;
        stSrcRect.u16Height = plane->height;
        stSrcRect.u16Width = plane->width;
        stDstRect.u16X = 0;
        stDstRect.u16Y = 0;
        stDstRect.u16Height = plane->height;
        stDstRect.u16Width = plane->width;
        ret |= _vdisp_copy_buf_bdma(&stSrcFrame, &stSrcRect, &stDstFrame, &stDstRect);
    }
    return ret;
}

void vdisp_blit_finish(MI_U16 u16Fence)
{
}

MI_U16 vdisp_blit_fill(MI_SYS_BufInfo_t *buf, RECT *pRect, MI_U32 u32ColorVal)
{
    MI_S32 ret;
    MI_SYS_WindowRect_t rect;
    MI_SYS_FrameData_t stSysFrame;

    memcpy(&stSysFrame, &buf->stFrameData, sizeof(stSysFrame));
    if (pRect)
    {
        rect.u16X = pRect->left;
        rect.u16Y = pRect->top;
        rect.u16Height = pRect->bottom - pRect->top;
        rect.u16Width = pRect->right - pRect->left;
    }
    else
    {
        rect.u16X = 0;
        rect.u16Y = 0;
        rect.u16Height = stSysFrame.u16Height;
        rect.u16Width = stSysFrame.u16Width;
    }
    DBG_INFO(82, "rect %d %d %d %d \n", rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
    ret = mi_sys_BufFillPa(&stSysFrame, u32ColorVal, &rect);
    return ret;
}

MI_S32 vdisp_blit_open(void)
{
    return 0;
}

MI_S32 vdisp_blit_close(void)
{
    return 0;
}
