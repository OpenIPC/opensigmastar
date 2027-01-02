#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/mi_common_rgnsub.h"
#include "../mi_vdisp_impl.h"
#include "../mi_vdisp_log.h"



static MI_S32 _MI_VDISP_BLIT_VdispCopyBufBdma(MI_SYS_FrameData_t *pstSrc, MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_FrameData_t *pstDst, MI_SYS_WindowRect_t *pstDstRect)
{
    MI_S32 MVar1;

    MVar1 = g_mi_sys_internal_apis.mi_sys_BufBlitPa(pstDst,pstDstRect,pstSrc,pstSrcRect);
    return MVar1;
}

MI_U16 MI_VDISP_BLIT_VdispBlitCopy(vdisp_copyinfo_t *copyinfo)
{
    u32 uVar1;
    phys_addr_t *ppVar2;
    u32 uVar3;
    int iVar4;
    MI_SYS_WindowRect_t stSrcRect;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_FrameData_t stSrcFrame;
    MI_SYS_FrameData_t stDstFrame;

    uVar3 = 0;
    ppVar2 = &copyinfo->plane[0].src_paddr;
    for (iVar4 = 0; iVar4 < copyinfo->plane_num; iVar4 = iVar4 + 1)
    {
        stSrcFrame.u32Stride[0] = ppVar2[1];
        *(u32 *)&stSrcFrame.phyAddr[0] = *ppVar2;
        stSrcRect.u16Height = (MI_U16)ppVar2[6];
        *(u32 *)&stDstFrame.phyAddr[0] = ppVar2[3];
        *(u32 *)((char *)&stSrcFrame.phyAddr[0] + 4) = 0;
        stSrcRect.u16Width = (MI_U16)ppVar2[5];
        *(u32 *)((char *)&stDstFrame.phyAddr[0] + 4) = 0;
        stDstFrame.u32Stride[0] = ppVar2[4];
        stSrcFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_I8;
        stDstFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_I8;
        stSrcRect.u16X = 0;
        stSrcRect.u16Y = 0;
        stDstRect.u16X = 0;
        stDstRect.u16Y = 0;
        stDstRect.u16Width = stSrcRect.u16Width;
        stDstRect.u16Height = stSrcRect.u16Height;
        stSrcFrame.u16Width = stSrcRect.u16Width;
        stSrcFrame.u16Height = stSrcRect.u16Height;
        stDstFrame.u16Width = stSrcRect.u16Width;
        stDstFrame.u16Height = stSrcRect.u16Height;
        uVar1 = _MI_VDISP_BLIT_VdispCopyBufBdma(&stSrcFrame,&stSrcRect,&stDstFrame,&stDstRect);
        uVar3 = uVar3 | uVar1;
        ppVar2 = ppVar2 + 8;
    }
    return (MI_U16)uVar3;
}

void MI_VDISP_BLIT_VdispBlitFinish(MI_U16 u16Fence)
{
}

MI_U16 MI_VDISP_BLIT_VdispBlitFill(MI_SYS_BufInfo_t *buf, RECT *pRect, MI_U32 u32ColorVal)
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
    DBG_INFO(87, "rect %d %d %d %d \n", rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
    ret = g_mi_sys_internal_apis.mi_sys_BufFillPa(&stSysFrame, u32ColorVal, &rect);

    return ret;
}

MI_S32 MI_VDISP_BLIT_VdispBlitOpen(void)
{
    return 0;
}

MI_S32 MI_VDISP_BLIT_VdispBlitClose(void)
{
    return MI_VDISP_BLIT_VdispBlitOpen();
}

