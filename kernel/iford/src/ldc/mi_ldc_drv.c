#include <linux/string.h>
#include "mi_ldc_common.h"
#include "cam_os_wrapper.h"
#include "common/mi_common_rgnsub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "include/mi_ldc_dbgbin.h"
#include "include/iford/mi_eptz_linux.h"
#include "include/mi_ldc_share_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "hal/dis/hal_common/drv_dis_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_res_mgn.h"
#include "include/iford/mi_ldc_bin_cfg.h"
#include "mi_ldc_log.h"
MI_U8 MI_LDC_DRV_BinId2FrameId(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BIN_Header_t *pstBinHead);



void MI_LDC_DRV_RgnAddRect(MI_COMMON_RgnsubHandle_t *pHandle, PCLIPRGN rgn, int x, int y, int w, int h)
{
    RECT rect;

    rect.right = x + w;
    rect.bottom = y + h;
    rect.left = x;
    rect.top = y;
    mi_common_RgnsubAddClipRect(pHandle,rgn,&rect);
}

static MI_S32 _MI_LDC_DRV_BlitFill(MI_SYS_BufInfo_t *buf, RECT *pRect, MI_U32 u32ColorVal)
{
    MI_S32 MVar1;
    MI_SYS_WindowRect_t rect;
    MI_SYS_FrameData_t stSysFrame;

    CamOsMemcpy(&stSysFrame,&buf->stFrameData,0xa8);
    if (pRect == NULL)
    {
        rect.u16X = 0;
        rect.u16Y = 0;
        rect.u16Width = stSysFrame.u16Width;
        rect.u16Height = stSysFrame.u16Height;
    }
    else
    {
        rect.u16Y = (MI_U16)pRect->top;
        rect.u16Height = (short)pRect->bottom - rect.u16Y;
        rect.u16X = (MI_U16)pRect->left;
        rect.u16Width = (short)pRect->right - rect.u16X;
    }
    DBG_DEBUG(65, "BlitFill rect %d %d %d %d \n", (u32)rect.u16X, (u32)rect.u16Y, (u32)rect.u16Width, (u32)rect.u16Height);
    MVar1 = g_mi_sys_internal_apis.mi_sys_BufFillPa(&stSysFrame,u32ColorVal,&rect);
    return MVar1;
}

MI_S32 MI_LDC_DRV_FillBufNotReady(MI_COMMON_RgnsubHandle_t *pHandle, MI_SYS_BufInfo_t *buf, PCLIPRGN dirtyRGN, MI_U32 u32ColorVal)
{
    MI_S32 MVar1;
    RECT rect;
    CLIPRGN rgnM;
    CLIPRGN rgnD;
    PCLIPRECT pRect;

    rect.left = mi_common_RgnsubIsEmptyClipRgn(dirtyRGN);
    if (rect.left == 0)
    {
        mi_common_RgnsubInitClipRgn(&rgnM,NULL);
        mi_common_RgnsubInitClipRgn(&rgnD,NULL);
        rect.right = (int)buf->stFrameData.u16Width;
        rect.bottom = (int)buf->stFrameData.u16Height;
        rect.top = rect.left;
        mi_common_RgnsubAddClipRect(pHandle,&rgnM,&rect);
        mi_common_RgnsubSubtractRgn(pHandle,&rgnD,&rgnM,dirtyRGN);
        MVar1 = 0;
        for (pRect = rgnD.head; pRect != NULL; pRect = pRect->next)
            MVar1 = _MI_LDC_DRV_BlitFill(buf,&pRect->rc,u32ColorVal);
        mi_common_RgnsubEmptyClipRgn(pHandle,&rgnD);
        mi_common_RgnsubEmptyClipRgn(pHandle,&rgnM);
    }
    else
        MVar1 = _MI_LDC_DRV_BlitFill(buf,NULL,u32ColorVal);
    return MVar1;
}

static MI_U32 _MI_LDC_DRV_GetColorVal(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32Rgb888Color)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        uVar3 = (u32Rgb888Color & 0xffff) >> 8;
        uVar2 = (u32Rgb888Color & 0xffffff) >> 0x10;
        uVar1 = u32Rgb888Color & 0xff;
        uVar1 = ((uVar2 + 0x100) * 0x40 + uVar3 * -0x36 + uVar1 * -10) >> 7 | (((uVar1 + 0x100) * 0x40 - (uVar2 * 0x16 + uVar3 * 0x2a)) >> 7) << 0x10 | ((((uVar1 * 0x1d + uVar3 * 0x96 + (uVar2 * 0x132 >> 2)) >> 7) + 1) >> 1) << 8;
    }
    else
        uVar1 = 0;
    return uVar1;
}

MI_S32 MI_LDC_DRV_InBufClearPadding(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32Rgb888Color)
{
    MI_U32 u32ColorVal;
    MI_S32 MVar1;
    u32 b;
    MI_SYS_BufInfo_t *pMVar2;
    MI_SYS_PixelFormat_e ePixelFormat;
    u32 uVar3;
    RECT stRect;

    memset(&stRect,0,0x10);
    pMVar2 = pstInputTask->pastInputPortBufInfo[0];
    if (pMVar2->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        ePixelFormat = pMVar2->stFrameData.ePixelFormat;
        uVar3 = (u32)pMVar2->stFrameData.u16Width;
        b = 1;
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            b = 4;
        stRect.left = uVar3;
        stRect.right = ((u32)(pMVar2->stFrameData.u32Stride[0]) / (u32)(b));
        stRect.bottom = (int)pMVar2->stFrameData.u16Height;
        if (uVar3 != stRect.right)
        {
            pMVar2->stFrameData.u16Width = (MI_U16)stRect.right;
            u32ColorVal = _MI_LDC_DRV_GetColorVal(ePixelFormat,u32Rgb888Color);
            MVar1 = _MI_LDC_DRV_BlitFill(pstInputTask->pastInputPortBufInfo[0],&stRect,u32ColorVal);
            pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width = (MI_U16)stRect.left;
            return MVar1;
        }
    }
    return 0;
}

MI_S32 MI_LDC_DRV_OutBufClearPadding(MI_LDC_RES_ViewRes_t *pstLdcViewRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32Rgb888Color)
{
    MI_LDC_RES_ViewInfo_t *pMVar1;
    MI_LDC_IMPL_ModRes_t *pMVar2;
    MI_U32 u32ColorVal;
    MI_S32 MVar3;
    void *pvVar4;
    MI_COMMON_RgnsubHandle_t *pHandle;
    CLIPRGN dirtyRGN;

    pMVar2 = MI_LDC_COMMON_GetLdcModRes();
    if (((pstLdcViewRes == NULL) || (pstOutputTask == NULL)) || (pstOutputTask->pastOutputPortBufInfo[0] == NULL))
        MI_SYS_Proc_BugOn(0xae);
    if (pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u32ColorVal = _MI_LDC_DRV_GetColorVal(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData. ePixelFormat,u32Rgb888Color);
        pMVar1 = pstLdcViewRes->stLdcViewInfo;
        pHandle = &pMVar2->stRgnsubHandle;
        mi_common_RgnsubInitClipRgn(&dirtyRGN,NULL);
        do
        {
            pvVar4 = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
            if (pvVar4 != NULL)
                MI_LDC_DRV_RgnAddRect(pHandle,&dirtyRGN,(u32)*(u16 *)((int)pvVar4 + 0x30), (u32)*(u16 *)((int)pvVar4 + 0x32),(u32)*(u16 *)((int)pvVar4 + 0x34), (u32)*(u16 *)((int)pvVar4 + 0x36));
            pstLdcViewRes = (MI_LDC_RES_ViewRes_t *)(pstLdcViewRes->stLdcViewInfo[0].as32Projection3x3Matrix + 4);
        } while ((MI_LDC_RES_ViewRes_t *)(pMVar1[0xb].as32Projection3x3Matrix + 4) != pstLdcViewRes);
        MVar3 = MI_LDC_DRV_FillBufNotReady(pHandle,pstOutputTask->pastOutputPortBufInfo[0],&dirtyRGN,u32ColorVal);
        mi_common_RgnsubEmptyClipRgn(pHandle,&dirtyRGN);
    }
    else
        MVar3 = 0;
    return MVar3;
}

MI_S32 MI_LDC_DRV_LDCParseTile(mi_ldc_MMaBuf_t *pstLdcViewInfo, mi_ldc_MMaBuf_t *pstLdcTileInfo, MI_U32 u32NumCams)
{
    s8 cVar1;
    u16 uVar2;
    MI_S32 b;
    int iVar4;
    u32 uVar5;
    u8 bVar7;
    u32 uVar9;
    u16 *puVar10;
    u16 *puVar11;
    void *p0;
    u32 v2;
    int iVar12;
    u64 uVar13;
    u32 local_30;
    u8 bVar8;

    p0 = pstLdcTileInfo->pVirAddr;
    puVar11 = pstLdcViewInfo->pVirAddr;
    CamOsMemset(p0,0,pstLdcTileInfo->u32BufSize);
    puVar10 = puVar11;
    v2 = 0;
    do
    {
        if (*(u32 *)(puVar11 + 0x12) <= v2)
            return 0;
        iVar12 = v2 * 0x20;
        DBG_INFO(228, "blkId:%d", v2);
        *(u16 *)((int)p0 + iVar12) = (*(u16 *)((int)p0 + iVar12) & 0xe000) | (puVar10[0x30] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 2) = (*(u16 *)((int)p0 + v2 * 0x20 + 2) & 0xe000) | (puVar10[0x31] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 4) = (*(u16 *)((int)p0 + v2 * 0x20 + 4) & 0xe000) | (puVar10[0x32] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 6) = (*(u16 *)((int)p0 + v2 * 0x20 + 6) & 0xe000) | (puVar10[0x33] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 8) = (*(u16 *)((int)p0 + v2 * 0x20 + 8) & 0xe000) | (puVar10[0x38] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 10) = (*(u16 *)((int)p0 + v2 * 0x20 + 10) & 0xe000) | (puVar10[0x39] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 0xc) = (*(u16 *)((int)p0 + v2 * 0x20 + 0xc) & 0xe000) | (puVar10[0x3a] & 0x1fff);
        *(u16 *)((int)p0 + v2 * 0x20 + 0xe) = (*(u16 *)((int)p0 + v2 * 0x20 + 0xe) & 0xe000) | (puVar10[0x3b] & 0x1fff);
        bVar7 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
        bVar8 = *(s8 *)((int)puVar11 + 9) << 7;
        *(u8 *)((int)p0 + v2 * 0x20 + 0x16) = (bVar7 & 0x7f) | bVar8;
        if ((s8)puVar11[2] == 0)
        {
            uVar9 = (u8)puVar11[1] & 7;
            *(u8 *)((int)p0 + v2 * 0x20 + 0x16) = (bVar7 & 0xf) | bVar8 | (u8)(uVar9 << 4);
            b = _MI_LDC_COMMON_MapTableModeToGridSz(uVar9);
            if (b == 0)
                return MI_ERR_LDC_ILLEGAL_PARAM;
            iVar4 = ((int)((u32)puVar10[0x36]) / (int)(b));
            uVar9 = iVar4 + 0x20;
            if ((int)uVar9 < 0)
                uVar9 = iVar4 + 0x3f;
            uVar9 = uVar9 & 0xffffffe0;
            iVar4 = ((int)((puVar10[0x37] - 1) + b) / (int)(b));
            iVar4 = ((int)(b * iVar4) / (int)(b));
            local_30 = ((iVar4 + 2) - ((iVar4 + 2) >> 0x1f)) & 0xfffffffe;
            cVar1 = (s8)puVar11[3];
            if (cVar1 == 0)
            {
                *(u8 *)((int)p0 + v2 * 0x20 + 0x17) = (*(u8 *)((int)p0 + v2 * 0x20 + 0x17) & 0xfd) | ((u8)puVar10[0x4a] & 1) << 1;
                if (*puVar11 - 0xcU < 2)
                {
                    if ((s8)puVar11[4] == 0)
                    {
                        uVar5 = ((u32)((u32)puVar11[0x17]) / (u32)(u32NumCams));
                        uVar13 = (((u64)((u32)((u32)puVar10[0x31]) % (u32)(uVar5)) << 32) | ((u32)((u32)puVar10[0x31]) / (u32)(uVar5)));
                        *(u16 *)((int)p0 + v2 * 0x20 + 2) = (*(u16 *)((int)p0 + v2 * 0x20 + 2) & 0xe000) | ((u16)(uVar13 >> 0x20) & 0x1fff);
                        DBG_INFO(288, "vertical layout");
                    }
                    else
                    {
                        uVar2 = puVar10[0x30];
                        uVar5 = ((u32)((u32)puVar11[0x16]) / (u32)(u32NumCams));
                        uVar13 = (((u64)((u32)((u32)uVar2) % (u32)(uVar5)) << 32) | ((u32)((u32)uVar2) / (u32)(uVar5)));
                        *(u16 *)((int)p0 + iVar12) = (*(u16 *)((int)p0 + iVar12) & 0xe000) | ((u16)(uVar13 >> 0x20) & 0x1fff);
                        DBG_INFO(281, "horizon layout");
                    }
                }
            }
            else if (cVar1 == 1)
            {
                *(u32 *)((int)p0 + iVar12) = *(u32 *)((int)p0 + iVar12) & 0xe000e000;
                *(u32 *)((int)p0 + v2 * 0x20 + 8) = *(u32 *)((int)p0 + v2 * 0x20 + 8) & 0xe000e000;
                *(u16 *)((int)p0 + v2 * 0x20 + 0xc) = (*(u16 *)((int)p0 + v2 * 0x20 + 0xc) & 0xe000) | ((puVar10[0x36] + puVar10[0x3a]) & 0x1fff);
                *(u16 *)((int)p0 + v2 * 0x20 + 0xe) = (*(u16 *)((int)p0 + v2 * 0x20 + 0xe) & 0xe000) | (puVar10[0x37] & 0x1fff);
                uVar9 = (u32)puVar10[0x36];
                if ((s8)puVar11[0x20] != 0)
                    uVar9 = uVar9 + puVar10[0x3a];
                iVar12 = ((int)(uVar9) / (int)(b));
                uVar9 = iVar12 + 0x20;
                if ((int)uVar9 < 0)
                    uVar9 = iVar12 + 0x3f;
                uVar9 = uVar9 & 0xffffffe0;
            }
            else if (cVar1 == 2)
            {
                *(u16 *)((int)p0 + v2 * 0x20 + 0x1c) = *(u16 *)((int)p0 + v2 * 0x20 + 0x1c) & 0xe000;
                *(short *)((int)p0 + v2 * 0x20 + 0x1e) = (short)*(u32 *)(puVar10 + 0x48);
                *(u8 *)((int)p0 + v2 * 0x20 + 0x1d) = (*(u8 *)((int)p0 + v2 * 0x20 + 0x1d) & 0xdf) | ((u8)puVar10[0x4a] & 1) << 5;
            }
            *(u32 *)((int)p0 + v2 * 0x20 + 0x18) = ((*(int *)(puVar10 + 0x3e) - *(int *)(puVar11 + 0x3e)) & 0x3ffffffU) >> 4 | v2 << 0x16;
        }
        else
        {
            *(u16 *)((int)p0 + v2 * 0x20 + 0x10) = (*(u16 *)((int)p0 + v2 * 0x20 + 0x10) & 0xe000) | (puVar10[0x30] & 0x1fff);
            uVar2 = puVar10[0x31];
            *(u8 *)((int)p0 + v2 * 0x20 + 0x16) = (bVar7 & 0xf) | bVar8;
            *(u16 *)((int)p0 + v2 * 0x20 + 0x12) = (*(u16 *)((int)p0 + v2 * 0x20 + 0x12) & 0xe000) | (uVar2 & 0x1fff);
            uVar9 = ((int)(puVar10[0x36] + 0x1f) >> 5) << 5;
            local_30 = ((int)(puVar10[0x37] + 1) >> 1) << 1;
        }
        if (uVar9 == 0xc0)
        {
            bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
            bVar7 = 5;
        LAB_60005f6c:
            bVar7 = (bVar8 & 0xf0) | bVar7;
        }
        else
        {
            if (0xc0 < (int)uVar9)
            {
                if (uVar9 == 0x120)
                {
                    bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                    bVar7 = 8;
                }
                else if ((int)uVar9 < 0x121)
                {
                    if (uVar9 == 0xe0)
                    {
                        bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                        bVar7 = 6;
                    }
                    else
                    {
                        if (uVar9 != 0x100)
                            goto LAB_60005d68;
                        bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                        bVar7 = 7;
                    }
                }
                else if (uVar9 == 0x140)
                {
                    bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                    bVar7 = 9;
                }
                else
                {
                    if ((int)uVar9 < 0x141)
                        goto LAB_60005d68;
                    bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                    bVar7 = 10;
                }
                goto LAB_60005f6c;
            }
            if (uVar9 == 0x60)
            {
                bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                bVar7 = 2;
                goto LAB_60005f6c;
            }
            if (0x60 < (int)uVar9)
            {
                if (uVar9 == 0x80)
                {
                    bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                    bVar7 = 3;
                }
                else
                {
                    if (uVar9 != 0xa0)
                        goto LAB_60005d68;
                    bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                    bVar7 = 4;
                }
                goto LAB_60005f6c;
            }
            if (uVar9 != 0x20)
            {
                if (uVar9 != 0x40)
                {
                LAB_60005d68:
                    DBG_ERR(370, "Invalid deltatable width:%d \n", uVar9);
                    return MI_ERR_LDC_ILLEGAL_PARAM;
                }
                bVar8 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16);
                bVar7 = 1;
                goto LAB_60005f6c;
            }
            bVar7 = *(u8 *)((int)p0 + v2 * 0x20 + 0x16) & 0xf0;
        }
        *(u8 *)((int)p0 + v2 * 0x20 + 0x16) = bVar7;
        puVar10 = puVar10 + 0x20;
        *(u32 *)((int)p0 + v2 * 0x20 + 0x14) = (*(u32 *)((int)p0 + v2 * 0x20 + 0x14) & 0xfeffe000) | (local_30 & 0x1fff);
        v2 = v2 + 1;
    } while ( 1 );
}

static MI_S32 _MI_LDC_DRV_HalWdmaSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask, DRV_LDC_WDMA_FMT_e eWdmaFmt)
{
    u8 bVar1;
    MI_S32 MVar3;
    MI_SYS_FrameData_t *pMVar4;
    void *pvVar5;
    DRV_LDC_WDMA_CONFIG_T stLdcWdmaCfg;

    pvVar5 = pstTask->pstBinHead;
    memset(&stLdcWdmaCfg.u8PlaneNum,0,0x5c);
    bVar1 = *(u8 *)((int)pvVar5 + 0x40);
    stLdcWdmaCfg.stSplitCfg.u16SplitEn = (MI_U16)bVar1;
    stLdcWdmaCfg.eFmt = eWdmaFmt;
    if ((bVar1 == 1) && (pMVar4 = pstTask->pstOverlapFrame, pMVar4 != NULL))
    {
        stLdcWdmaCfg.tPhyAddr[0] = pMVar4->phyAddr[0];
        stLdcWdmaCfg.u32Pitch[2] = pMVar4->u32Stride[0];
        if (eWdmaFmt == E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR)
        {
            stLdcWdmaCfg.tPhyAddr[1] = pMVar4->phyAddr[1];
        }
        else
        {
            stLdcWdmaCfg.tPhyAddr[1] = 0;
        }
        DBG_DEBUG(401, "wdma OutPut[0]: 0x%llx 0x%llx offset: %lld pitch: %d", stLdcWdmaCfg.tPhyAddr[0], stLdcWdmaCfg.tPhyAddr[1],
                  stLdcWdmaCfg.tPhyAddr[1] - stLdcWdmaCfg.tPhyAddr[0], stLdcWdmaCfg.u32Pitch[2]);
        pMVar4 = pstTask->pstOutputFrame;
        stLdcWdmaCfg.tPhyAddr[3] = pMVar4->phyAddr[0];
        stLdcWdmaCfg.u32Pitch[3] = pMVar4->u32Stride[0];
        if (eWdmaFmt == E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR)
        {
            stLdcWdmaCfg.tPhyAddr[4] = pMVar4->phyAddr[1];
        }
        else
        {
            stLdcWdmaCfg.tPhyAddr[4] = 0;
            stLdcWdmaCfg.u32Pitch[3] = 0;
        }
        DBG_DEBUG(411, "wdma OutPut[1]: 0x%llx 0x%llx offset: %lld pitch: %d", stLdcWdmaCfg.tPhyAddr[3], stLdcWdmaCfg.tPhyAddr[4],
                  stLdcWdmaCfg.tPhyAddr[4] - stLdcWdmaCfg.tPhyAddr[3], stLdcWdmaCfg.u32Pitch[3]);
    }
    else
    {
        pMVar4 = pstTask->pstOutputFrame;
        stLdcWdmaCfg.tPhyAddr[0] = pMVar4->phyAddr[0];
        stLdcWdmaCfg.u32Pitch[2] = pMVar4->u32Stride[0];
        if (eWdmaFmt == E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR)
        {
            stLdcWdmaCfg.tPhyAddr[1] = pMVar4->phyAddr[1];
        }
        else
        {
            stLdcWdmaCfg.tPhyAddr[1] = 0;
        }
        DBG_DEBUG(423, "wdma OutPut[0]: 0x%llx 0x%llx offset: %lld pitch: %d", stLdcWdmaCfg.tPhyAddr[0], stLdcWdmaCfg.tPhyAddr[1],
                  stLdcWdmaCfg.tPhyAddr[1] - stLdcWdmaCfg.tPhyAddr[0], stLdcWdmaCfg.u32Pitch[2]);
    }
    MVar3 = DRV_LDC_SetWDmaAttr(pstChnInfo->hLdcInst,&stLdcWdmaCfg,pstTask->pCmdqIntf);
    return MVar3;
}

static MI_S32 _MI_LDC_DRV_HalFmtSetting(void)
{
    return 0;
}

MI_U8 MI_LDC_DRV_BinId2FrameId(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BIN_Header_t *pstBinHead)
{
    u32 uVar2;
    u8 bVar3;
    mi_ldc_ChnParam_t *pmVar4;

    MI_U32 *pu32RegionNum;
    pmVar4 = pstChnInfo->pstInternalChnParam;
    if (pmVar4->bCustom == 0)
    {
        if (pstBinHead->stPreHeader.connect_type == 1)
        {
            DBG_ERR(512, "realtime mode not support this function\n\n");
            return 0xff;
        }
    }
    else
    {
        uVar2 = pstBinHead->u32Id;
        pu32RegionNum = pmVar4->u32RegionNumArry;
        bVar3 = 0;
        while (bVar3 < pmVar4->u8PlaneNum)
        {
            if (uVar2 < *pu32RegionNum)
                return bVar3;
            uVar2 = uVar2 - *pu32RegionNum;
            pu32RegionNum = pu32RegionNum + 1;
            bVar3 = bVar3 + 1;
        }
        DBG_WRN(505, "cant find a suitable plane id, force set 0\n");
    }
    return pstBinHead->stPreHeader.out_shift_mode != 0;
}

static MI_S32 _MI_LDC_DRV_GetOutBufInfoByBinCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SYS_FrameData_t *pstFrameData)
{
    u8 bVar1;
    int iVar2;
    u32 uVar3;
    u32 v2;

    if (pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        bVar1 = MI_LDC_DRV_BinId2FrameId(pstChnInfo,pstTask->pstBinHead);
        v2 = (u32)bVar1;
        if (pstOutputTask->pastOutputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum <= v2)
            MI_SYS_Proc_BugOn(0x214);
        iVar2 = v2 * 0x48;
        pstFrameData->ePixelFormat = *(MI_SYS_PixelFormat_e *) ((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 8);
        pstFrameData->u16Width = *(MI_U16 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x18);
        pstFrameData->u16Height = *(MI_U16 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x1a);
        pstFrameData->pVirAddr[0] = *(MI_PTR *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x20);
        pstFrameData->pVirAddr[1] = *(MI_PTR *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x24);
        uVar3 = *(u32 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x34);
        *(u32 *)pstFrameData->phyAddr = *(u32 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x30);
        *(u32 *)((int)pstFrameData->phyAddr + 4) = uVar3;
        uVar3 = *(u32 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x3c);
        *(u32 *)(pstFrameData->phyAddr + 1) = *(u32 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x38);
        *(u32 *)((int)pstFrameData->phyAddr + 0xc) = uVar3;
        pstFrameData->u32Stride[0] = (u32)*(u16 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x40);
        pstFrameData->u32Stride[1] = (u32)*(u16 *)((int)&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData + iVar2 + 0x42);
        DBG_TRACE(552, "multiplane FrameIndex:%d, ePixel:%d", v2, pstFrameData->ePixelFormat);
    }
    if (pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        CamOsMemcpy(pstFrameData,&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData,0xa8);
    return 0;
}

static MI_S32 _MI_LDC_DRV_GetInBufInfoByBinCfg(MI_LDC_IMPL_BlkTask_t *pstTask, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SYS_FrameData_t *pstFrameData)
{
    int iVar1;
    u32 uVar2;
    u32 v2;

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        v2 = (u32)*(u8 *)((int)pstTask->pstBinHead + 7);
        if (pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum <= v2)
            MI_SYS_Proc_BugOn(0x246);
        iVar1 = v2 * 0x48;
        pstFrameData->u16Width = *(MI_U16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x18);
        pstFrameData->u16Height = *(MI_U16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x1a);
        pstFrameData->ePixelFormat = *(MI_SYS_PixelFormat_e *) ((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 8);
        pstFrameData->u16Width = *(MI_U16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x18);
        pstFrameData->u16Height = *(MI_U16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x1a);
        pstFrameData->pVirAddr[0] = *(MI_PTR *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x20);
        pstFrameData->pVirAddr[1] = *(MI_PTR *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x24);
        uVar2 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x34);
        *(u32 *)pstFrameData->phyAddr = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x30);
        *(u32 *)((int)pstFrameData->phyAddr + 4) = uVar2;
        uVar2 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x3c);
        *(u32 *)(pstFrameData->phyAddr + 1) = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x38);
        *(u32 *)((int)pstFrameData->phyAddr + 0xc) = uVar2;
        pstFrameData->u32Stride[0] = (u32)*(u16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x40);
        pstFrameData->u32Stride[1] = (u32)*(u16 *)((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + iVar1 + 0x42);
        DBG_TRACE(606, "multiplane FrameIndex:%d, ePixel:%d", v2, pstFrameData->ePixelFormat);
    }
    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        CamOsMemcpy(pstFrameData,&pstInputTask->pastInputPortBufInfo[0]->stFrameData,0xa8);
    return 0;
}

static MI_S32 _MI_LDC_DRV_HalFrmSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask, DRV_LDC_RDMA_FMT_e eBinHalFmt, DRV_LDC_WDMA_FMT_e eWdmaFmt)
{
    u16 uVar1;
    MI_BOOL MVar2;
    MI_S32 MVar4;
    MI_SYS_FrameData_t *pMVar5;
    u32 uVar6;
    int iVar7;
    int iVar8;
    void *pvVar9;
    u32 uVar10;
    u64 uVar11;
    u32 uVar13;
    DRV_LDC_IN_FRM_CONFIG_T stFrmConf;

    pvVar9 = pstTask->pstBinHead;
    memset(&stFrmConf,0,200);
    pMVar5 = pstTask->pstInputFrame;
    if (pMVar5 != NULL)
    {
        uVar11 = (((u64)((u32)((u32)*(u16 *)((int)pvVar9 + 0x28)) % (u32)((u32)pMVar5->u16Width)) << 32) | ((u32)((u32)*(u16 *)((int)pvVar9 + 0x28)) / (u32)((u32)pMVar5->u16Width)));
        uVar6 = (u32)(u16)(uVar11 >> 0x20);
        uVar11 = (((u64)((u32)((u32)*(u16 *)((int)pvVar9 + 0x2a)) % (u32)((u32)pMVar5->u16Height)) << 32) | ((u32)((u32)*(u16 *)((int)pvVar9 + 0x2a)) / (u32)((u32)pMVar5->u16Height)));
        uVar1 = (u16)(uVar11 >> 0x20);
        if (eBinHalFmt == E_DRV_LDC_RDMA_FMT_YUV420_SEMI_PLANAR)
        {
            uVar13 = (u32)pMVar5->phyAddr[0];
            uVar10 = pMVar5->u32Stride[0] * (u32)uVar1 + uVar6;
            uVar6 = pMVar5->u32Stride[0] * (u32)(uVar1 >> 1) + uVar6;
            *(u32 *)&stFrmConf.tPhyImgAddr[0] = uVar13 + uVar10;
            *(u32 *)((char *)&stFrmConf.tPhyImgAddr[0] + 4) = *(int *)((int)pMVar5->phyAddr + 4) + (u32)((u32)(uVar13) + (u32)(uVar10) < (u32)(uVar13));
            uVar13 = (u32)pMVar5->phyAddr[1];
            *(u32 *)&stFrmConf.tPhyImgAddr[1] = uVar13 + uVar6;
            *(u32 *)((char *)&stFrmConf.tPhyImgAddr[1] + 4) = *(int *)((int)pMVar5->phyAddr + 0xc) + (u32)((u32)(uVar13) + (u32)(uVar6) < (u32)(uVar13));
            stFrmConf.u32ImgPitch[0] = pMVar5->u32Stride[0];
        }
        else
        {
            if (eBinHalFmt - E_DRV_LDC_RDMA_FMT_ARGB8888 < 3)
            {
                stFrmConf.u32ImgPitch[0] = pMVar5->u32Stride[0];
                uVar6 = uVar6 << 2;
            }
            else
            {
                if (eBinHalFmt != E_DRV_LDC_RDMA_FMT_GRAY8)
                    return MI_ERR_LDC_ILLEGAL_PARAM;
                stFrmConf.u32ImgPitch[0] = pMVar5->u32Stride[0];
            }
            uVar6 = stFrmConf.u32ImgPitch[0] * uVar1 + uVar6;
            uVar13 = (u32)pMVar5->phyAddr[0];
            *(u32 *)&stFrmConf.tPhyImgAddr[0] = uVar13 + uVar6;
            *(u32 *)((char *)&stFrmConf.tPhyImgAddr[0] + 4) = *(int *)((int)pMVar5->phyAddr + 4) + (u32)((u32)(uVar13) + (u32)(uVar6) < (u32)(uVar13));
        }
    }
    if (eBinHalFmt == E_DRV_LDC_RDMA_FMT_YUV420_SEMI_PLANAR)
    {
        stFrmConf.u8PlaneNum = 2;
    }
    else if (eBinHalFmt == E_DRV_LDC_RDMA_FMT_GRAY8)
    {
        stFrmConf.u8PlaneNum = 1;
    }
    else
        stFrmConf.u8PlaneNum = 3;
    if (eWdmaFmt == E_DRV_LDC_WDMA_FMT_GRAY8)
        stFrmConf.bYOnlyEn = 1;
    stFrmConf.u32FrmInCnt = (MI_U32)pstChnInfo->u64GetInputBufferTodoCnt;
    stFrmConf.u32BlockNum = pstTask->u32NumRuns - 1;
    stFrmConf.eImgFmt = eBinHalFmt;
    iVar8 = (u32)stFrmConf.tPhyImgAddr[1] - (u32)stFrmConf.tPhyImgAddr[0];
    iVar7 = (*(u32 *)((char *)&stFrmConf.tPhyImgAddr[1] + 4) - *(u32 *)((char *)&stFrmConf.tPhyImgAddr[0] + 4)) - (u32)((u32)stFrmConf.tPhyImgAddr[1] < (u32)stFrmConf.tPhyImgAddr[0]);
    uVar6 = (u32)stFrmConf.tPhyImgAddr[1];
    DBG_DEBUG(711, "fmtInput: 0x%llx 0x%llx offset: %lld pitch: %d", stFrmConf.tPhyImgAddr[0], stFrmConf.tPhyImgAddr[1], (((u64)(u32)(iVar7) << 32) | (u32)(iVar8)), stFrmConf.u32ImgPitch[0]);
    stFrmConf.bFrmStart = 1;
    if (*(s8 *)((int)pvVar9 + 6) == 1)
    {
        stFrmConf.eWorkMode = E_DRV_LDC_WORK_MODE_LDC_DIRECT;
        stFrmConf.stSplitCfg.u16SplitEn = (MI_U16)*(u8 *)((int)pvVar9 + 0x40);
        stFrmConf.stSplitCfg.u16SplitPosX = *(MI_U16 *)((int)pvVar9 + 0x42);
        uVar13 = (u32)stFrmConf.stSplitCfg.u16SplitPosX;
        DBG_INFO(720, "splitEn: %d splitPos: %d", (u32)stFrmConf.stSplitCfg.u16SplitEn, (u32)stFrmConf.stSplitCfg.u16SplitPosX);
    }
    else
    {
        if ((*(s8 *)((int)pvVar9 + 6) != 2) || (pstTask->pstInputFrame == NULL))
            goto LAB_60005430;
        stFrmConf.eWorkMode = E_DRV_LDC_WORK_MODE_LDC_LOW_LATENCY;
        stFrmConf.u8FrmIdx = (s8)pstTask->u32BlockIndex + (s8)g_stModParam.u32FrmIdxBase;
        stFrmConf.u32ImgPitch[1] = (MI_U32)pstTask->pstInputFrame->u16Height;
        uVar13 = stFrmConf.u32ImgPitch[1];
        DBG_INFO(727, "frameId: %d frameHeight: %d", (u32)stFrmConf.u8FrmIdx, stFrmConf.u32ImgPitch[1]);
    }
LAB_60005430:
    if (((pstTask->eTaskMode != E_MI_LDC_HW_WORKMODE_EIS) || (pstTask->LutTask.pVirTableWeight == NULL)) || (*(s8 *)((int)pstChnInfo->private_data + 0x10) == 0))
    {
        pvVar9 = pstTask->LutTask.pVirTableX;
        uVar6 = *(u32 *)((int)pstTask->pstBin + 0x7c);
        *(u32 *)&stFrmConf.tPhyDeltaTblAddr = (int)pvVar9 + uVar6;
        *(u32 *)((char *)&stFrmConf.tPhyDeltaTblAddr + 4) = (int)pstTask->LutTask.pVirTableY + (u32)((u32)((u32)pvVar9) + (u32)(uVar6) < (u32)((u32)pvVar9));
        stFrmConf.stDeltaBase.u8DeltaBaseX = *(MI_U8 *)((int)pstTask->pstBlkCfg + 0x18);
        stFrmConf.stDeltaBase.u8DeltaBaseY = *(MI_U8 *)((int)pstTask->pstBlkCfg + 0x19);
    }
    stFrmConf.tPhyTileBufAddr = pstTask->phyTILEBaseAddr;
    pvVar9 = pstTask->LutTask.pVirTableX;
    uVar6 = *(u32 *)((int)pstTask->pstBin + 0x84);
    *(u32 *)&stFrmConf.tPhyMaskTblAddr = (int)pvVar9 + uVar6;
    *(u32 *)((char *)&stFrmConf.tPhyMaskTblAddr + 4) = (int)pstTask->LutTask.pVirTableY + (u32)((u32)((u32)pvVar9) + (u32)(uVar6) < (u32)((u32)pvVar9));
    stFrmConf.stGainsCfg.u16StiGainsShft = pstTask->u16StitchGainShift;
    stFrmConf.stGainsCfg.u16StiGains = pstTask->u16StitchGain;
    DBG_DEBUG(746, "tileBuf: 0x%llx, deltaTbl: 0x%llx, maskTbl: 0x%llx", stFrmConf.tPhyTileBufAddr, stFrmConf.tPhyDeltaTblAddr, stFrmConf.tPhyMaskTblAddr);
    if (g_stModParam.bPatternGenEn == 1)
    {
        DBG_INFO(751, "pattern gen enable");
        stFrmConf.stPatternGen.u8En = 1;
        stFrmConf.stPatternGen.u8Y0 = 18;
        stFrmConf.stPatternGen.u8U0 = '4';
        stFrmConf.stPatternGen.u8V0 = 'V';
    }
    MVar2 = g_stModParam.bOverFrame;
    if (g_stModParam.bOverFrame == 1)
    {
        DBG_INFO(760, "bBoundExtEn enable");
        stFrmConf.bBoundExtEn = MVar2;
    }
    if (pstTask->bHwPadding == 1)
    {
        DBG_INFO(766, "bBoundExtEn enable");
        stFrmConf.bBoundExtEn = 1;
    }
    MVar4 = DRV_LDC_SetFrmAttr(pstChnInfo->hLdcInst,&stFrmConf,pstTask->pCmdqIntf);
    return MVar4;
}

static MI_S32 _MI_LDC_DRV_HalLdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask)
{
    DRV_LDC_WDMA_FMT_e eWdmaFmt;
    DRV_LDC_RDMA_FMT_e eBinHalFmt;
    MI_S32 MVar1;
    void *pvVar2;
    int iVar3;
    u32 p1;
    u64 uVar5;
    u64 uVar6;

    eWdmaFmt = _MI_LDC_COMMON_ConvertSysFmt2WdmaFmt(pstTask->pstOutputFrame->ePixelFormat);
    if (eWdmaFmt == E_DRV_LDC_WDMA_FMT_NUM)
        return MI_ERR_LDC_ILLEGAL_PARAM;
    if (pstTask->pstInputFrame == NULL)
    {
        eBinHalFmt = E_DRV_LDC_RDMA_FMT_NUM;
    }
    else
    {
        eBinHalFmt = _MI_LDC_COMMON_ConvertSysFmt2HalFmt(pstTask->pstInputFrame->ePixelFormat);
        if (eBinHalFmt == E_DRV_LDC_RDMA_FMT_NUM)
            return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    MVar1 = _MI_LDC_DRV_HalFrmSetting(pstChnInfo,pstTask,eBinHalFmt,eWdmaFmt);
    if (MVar1 == 0)
    {
        MVar1 = _MI_LDC_DRV_HalFmtSetting();
        if (MVar1 == 0)
        {
            MVar1 = _MI_LDC_DRV_HalWdmaSetting(pstChnInfo,pstTask,eWdmaFmt);
            if (MVar1 == 0)
            {
                MVar1 = DRV_LDC_Trigger(pstChnInfo->hLdcInst,pstTask->pCmdqIntf);
                if (MVar1 == 0)
                {
                    if (pstTask->pCmdqIntf == NULL)
                    {
                        uVar5 = CamOsGetTimeInMs();
                        p1 = 33000;
                        pvVar2 = _CamOsConditionTokenAlloc(&pstDevInfo->stCompletion);
                        do
                        {
                            if (pstDevInfo->bIsrTrigger != 0)
                                goto LAB_6000599c;
                            iVar3 = _CamOsConditionTokenTimedWait(pvVar2,p1);
                            if (iVar3 != 0)
                                break;
                            uVar6 = CamOsGetTimeInMs();
                            p1 = ((int)uVar5 + 33000) - (int)uVar6;
                        } while (p1 < 0x80e9);
                        p1 = (u32)pstDevInfo->bIsrTrigger;
                    LAB_6000599c:
                        _CamOsConditionTokenFree(&pstDevInfo->stCompletion,pvVar2);
                        MVar1 = 0;
                        if (p1 == 0)
                        {
                            MVar1 = -4;
                            DBG_ERR(831, "wait completion timeout[%d]\n", (int)pstTask->pCmdqIntf);
                            pstDevInfo->u32BlockDoneCnt = pstDevInfo->u32BlockDoneCnt + 1;
                        }
                        pstDevInfo->bIsrTrigger = 0;
                        return MVar1;
                    }
                    if ((pstChnInfo->pstInternalChnParam)->eInputBindType == E_MI_SYS_BIND_TYPE_REALTIME)
                        return 0;
                    MVar1 = DRV_LDC_LdcWaitEvent(pstChnInfo->hLdcInst,pstTask->pCmdqIntf);
                    if (MVar1 == 0)
                        return 0;
                    DBG_ERR(845, "DRV_LDC_LdcWaitEvent Error\n");
                }
                else
                    DBG_ERR(821, "DRV_LDC_Trigger Error\n");
                return MVar1;
            }
            DBG_ERR(814, "_MI_LDC_DRV_HalWdmaSetting Error:%d\n", MVar1);
        }
        else
            DBG_ERR(807, "_MI_LDC_DRV_HalFmtSetting Error:%d\n", MVar1);
    }
    else
        DBG_ERR(800, "_MI_LDC_DRV_HalFrmSetting Error:%d\n", MVar1);
    return MVar1;
}

MI_S32 MI_LDC_DRV_LdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_PASS_ChnParam_t *pstChnParam)
{
    short sVar1;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32 MVar3;
    void *pvVar4;
    int v2;
    int iVar5;
    int iVar6;
    MI_LDC_IMPL_TimeTrace_t *pstTrace;
    MI_BOOL bVar7;
    MI_LDC_IMPL_BlkTask_t stLdcTask;
    MI_SYS_FrameData_t stInFrameData;
    MI_SYS_FrameData_t stOutFrameData;

    v2 = 0;
    pstDevInfo->u32BlockDoneCnt = 0;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(pstDevInfo->u8DevId,pstInputTask->u16ChnId);
    if ((pstChnInfo == NULL) || (iVar6 = *(int *)((int)pstInputTask->pInputTaskDrvPrivData + 4), iVar6 == 0))
    {
        MVar3 = -1;
    }
    else
    {
        MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stProcessTime + 1,0);
        MVar3 = 0;
        iVar5 = iVar6;
        do
        {
            pvVar4 = *(void **)(iVar5 + 0x20);
            if (pvVar4 != NULL)
            {
                memset(&stLdcTask,0,0x50);
                memset(&stInFrameData,0,0xa8);
                memset(&stOutFrameData,0,0xa8);
                if (*(int *)((int)pvVar4 + 0x24) != 0)
                {
                    DBG_INFO(900, "process u8ViewId: %d,in(x:%d,y:%d,w:%d,h:%d),scl(x:%d,y:%d,w:%d,h:%d),out(x:%d,y:%d,w:%d,h:%d)", v2, (u32)*(u16 *)((int)pvVar4 + 0x28), (u32)*(u16 *)((int)pvVar4 + 0x2a), (u32)*(u16 *)((int)pvVar4 + 0x2c), (u32)*(u16 *)((int)pvVar4 + 0x2e), (u32)*(u16 *)((int)pvVar4 + 0x38), (u32)*(u16 *)((int)pvVar4 + 0x3a), (u32)*(u16 *)((int)pvVar4 + 0x3c), (u32)*(u16 *)((int)pvVar4 + 0x3e), (u32)*(u16 *)((int)pvVar4 + 0x30), (u32)*(u16 *)((int)pvVar4 + 0x32), (u32)*(u16 *)((int)pvVar4 + 0x34), (u32)*(u16 *)((int)pvVar4 + 0x36));
                    pstTrace = pstChnInfo->stDebug.stViewTime + v2;
                    MI_LDC_COMMON_TraceTime(pstTrace,0);
                    stLdcTask.u32NumRuns = *(MI_U32 *)((int)pvVar4 + 0x24);
                    stLdcTask.pstBlkCfg = (void *)((int)pvVar4 + 0x60);
                    stLdcTask.u32BlockIndex = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
                    stLdcTask.pCmdqIntf = pstDevInfo->pstLdcCmdQInf;
                    stLdcTask.u16StitchGainShift = (MI_U16)*(u32 *)(iVar5 + 0x88);
                    stLdcTask.u16StitchGain = *(MI_U16 *)(iVar5 + 0x84);
                    if (*(MI_U16 *)(iVar5 + 0x84) == 0)
                    {
                        stLdcTask.u16StitchGain = 1;
                        stLdcTask.u16StitchGainShift = 0;
                    }
                    stLdcTask.pstBin = pvVar4;
                    stLdcTask.pstBinHead = pvVar4;
                    DBG_TRACE(926, "view%d, gain:%d, shift:%d", v2, *(u32 *)((char *)&stLdcTask + 60) & 0xffff, (u32)*(u32 *)((char *)&stLdcTask + 60) >> 0x10);
                    sVar1 = **(short **)(iVar6 + 0x20);
                    if (sVar1 == 9)
                    {
                        bVar7 = (s8)(*(short **)(iVar6 + 0x20))[2] == 1;
                    }
                    else
                        bVar7 = sVar1 == 0xf;
                    if ((bVar7) && (*(s8 *)((int)pstChnInfo->private_data + 0x10) != 0))
                    {
                        stLdcTask.eTaskMode = E_MI_LDC_HW_WORKMODE_EIS;
                        if (*(int *)(iVar5 + 0x80) == 0)
                        {
                            stLdcTask.LutTask.pVirTableWeight = &pstChnInfo->pstInternalChnParam[0x28].stTmpCalibInfo.phyAddr;
                        }
                        else
                            stLdcTask.LutTask.pVirTableWeight = (void *)(iVar5 + 0x60);
                    }
                    else
                    {
                        stLdcTask.eTaskMode = E_MI_LDC_HW_WORKMODE_LDC;
                        if (**(short **)(iVar5 + 0x20) == 6)
                            stLdcTask.bHwPadding = *(MI_BOOL *)(iVar6 + 0x10 + v2);
                    }
                    stLdcTask.LutTask.pVirTableX = (void *)*(u32 *)(iVar5 + 0x28);
                    stLdcTask.LutTask.pVirTableY = (void *)*(u32 *)(iVar5 + 0x2c);
                    *(u32 *)&stLdcTask.phyTILEBaseAddr = *(u32 *)(iVar5 + 0x48);
                    *(u32 *)((char *)&stLdcTask.phyTILEBaseAddr + 4) = *(u32 *)(iVar5 + 0x4c);
                    MVar3 = _MI_LDC_DRV_GetOutBufInfoByBinCfg(pstChnInfo,&stLdcTask,pstOutputTask,&stOutFrameData);
                    if (MVar3 != 0)
                        return MVar3;
                    stLdcTask.pstOutputFrame = &stOutFrameData;
                    MVar3 = _MI_LDC_DRV_GetInBufInfoByBinCfg(&stLdcTask,pstInputTask,&stInFrameData);
                    if (MVar3 != 0)
                        return MVar3;
                    stLdcTask.pstInputFrame = &stInFrameData;
                    MVar3 = _MI_LDC_DRV_HalLdcProcess(pstDevInfo,pstChnInfo,&stLdcTask);
                    if (MVar3 == 0)
                        MI_LDC_COMMON_TraceTime(pstTrace,1);
                }
            }
            v2 = v2 + 1;
            iVar5 = iVar5 + 0x70;
        } while (v2 != 0xc);
    }
    return MVar3;
}

void MI_LDC_DRV_LdcIsr(MI_U32 nIrq, void *data)
{
    MI_S32 MVar1;
    DRV_LDC_DEV_HANDLE pDevHandle;

    pDevHandle = *(DRV_LDC_DEV_HANDLE *)((int)data + 0x18);
    if (*(MI_U32 *)((int)data + 0x14) != nIrq)
        MI_SYS_Proc_BugOn(0x700);
    MVar1 = DRV_LDC_IsrProc(pDevHandle);
    if (MVar1 == 0)
    {
        *(int *)((int)data + 0x28) = *(int *)((int)data + 0x28) + 1;
        *(int *)((int)data + 0x2c) = *(int *)((int)data + 0x2c) + 1;
        CamOsGetMonotonicTime((void *)((int)data + 0x40));
        if (*(int *)((int)data + 0x1c) == 0)
        {
            *(u8 *)((int)data + 0x34) = 1;
            CamOsConditionWakeUpAll((void *)((int)data + 0x38));
        }
        if (*(u32 *)((int)data + 0x24) <= *(u32 *)((int)data + 0x2c))
        {
            *(u32 *)((int)data + 0x2c) = 0;
            *(int *)((int)data + 0x30) = *(int *)((int)data + 0x30) + 1;
            if (*(MI_SYS_DRV_HANDLE *)((int)data + 8) != (MI_SYS_DRV_HANDLE)0x0)
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (*(MI_SYS_DRV_HANDLE *)((int)data + 8),1,-1,0);
        }
        DBG_TRACE(1822, "devId :%d ret %d, syshandle 0x%px, isrCnt:%d, FrameCnt:%d, doneCnt:%d, totalblkCnt:%d", (u32)*(u8 *)((int)data + 1), 0, *(u32 *)((int)data + 8), *(u32 *)((int)data + 0x28), *(u32 *)((int)data + 0x30), *(u32 *)((int)data + 0x2c), *(u32 *)((int)data + 0x24));
    }
    else
        DBG_ERR(1797, "Drv Isr Trigger Failed, ret:%d\n", MVar1);
}
