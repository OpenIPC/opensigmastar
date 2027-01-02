#include <linux/kernel.h>
#include <stdarg.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_fs_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "../drv/inc/drv_vif_debug.h"
#include "../drv/inc/drv_vif_event.h"
#include "../drv/inc/drv_vif_utils.h"
#include "../drv/pub/drv_vif_api.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_DEBUG_AFF_NUM 4
#define MI_VIF_DEBUG_CHN_NUM   8
#define MI_VIF_DEBUG_FPS_US    1000000
#define MI_VIF_DEBUG_PATH_LEN  128
#define MI_VIF_DEBUG_API_LEN   256
#define MI_VIF_DEBUG_CRC_SIZE  16
#define MI_VIF_DEBUG_FFD_EVENT 360

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

#define MI_VIF_DEV_RES(dev) (&gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(dev)].stDevRes[MI_VIF_DEV_OF(dev)])

MI_U8 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId)
{
    return gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(DevId)].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].u32DevDebugLevel;
}

void MI_VIF_DEBUG_WriteFile(char *pszName, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, pszName, CAM_FS_O_CREAT | CAM_FS_O_RDWR, 0777))
    {
        DBG_ERR(55, "Open %s Faild\n", pszName);
        return;
    }

    CamFsSeek(fd, u32Offset, CAM_FS_SEEK_END);
    if (CamFsWrite(fd, pu8Buf, u32Len) != u32Len)
    {
        DBG_ERR(63, "fwrite %s failed\n", pszName);
    }
    else
    {
        DBG_WRN(67, "dump file(%s) v1 ok len:%d offset %d\n", pszName, u32Len, u32Offset);
    }
    CamFsClose(fd);
}

void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pDevCtx->stPortRes[PortId];
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(pDevCtx->u8DevId)];
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[PortId];
    char szName[MI_VIF_DEBUG_PATH_LEN];
    MI_SYS_PixelFormat_e ePixelFormat;
    CamOsTimespec_t stTime;
    MI_U64 u64Time;
    MI_U16 u16PlaneNum;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U32 u32Stride;
    MI_U32 u32BufSize;
    MI_U32 u32Len;
    MI_PHY phyAddr;
    MI_U8 *pu8Buf;
    MI_U16 i;

    if (!pstBufInfo || !pstPortRes->stPortDbgInfo.u32DumpCnt)
    {
        return;
    }

    if (pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame == TRUE)
    {
        if (eStatus != E_MI_SYS_TASK_DROP || !pstPortRes->bEnable)
        {
            return;
        }
        MI_VIF_DBG_MSG("devid=%d bDumpDropFrame=%d fbaddr=%llx path=%s DumpCnt=%d\n", pDevCtx->u8DevId, pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame,
                       pstBufInfo->stFrameData.phyAddr[0], pstPortRes->stPortDbgInfo.s8DumpPath, pstPortRes->stPortDbgInfo.u32DumpCnt);
    }

    pstPortRes->stPortDbgInfo.u32DumpCnt--;
    if (!pstPortRes->stPortDbgInfo.u32DumpCnt)
    {
        pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame = FALSE;
    }

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16Width = pstBufInfo->stFrameData.u16Width;
        u16Height = pstBufInfo->stFrameData.u16Height;
        u32Stride = pstBufInfo->stFrameData.u32Stride[0];
        ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
        u32BufSize = pstBufInfo->stFrameData.u32BufSize;
        phyAddr = pstBufInfo->stFrameData.phyAddr[0];
        u16PlaneNum = 1;
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        u16Width = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
        u32Stride = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
        ePixelFormat = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
        u32BufSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
        phyAddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
        u16PlaneNum = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
    }
    else
    {
        u16Width = 0;
        u16Height = 0;
        u32Stride = 0;
        ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        u32BufSize = 0;
        phyAddr = 0;
        u16PlaneNum = 0;
    }

    for (i = 0; i < u16PlaneNum; i++)
    {
        CamOsGetMonotonicTime(&stTime);
        u64Time = MI_VIF_TIME_US(stTime);
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            phyAddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
        }

        if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
        {
            u32Len = u32BufSize;
            if (pstPortRes->stPortDbgInfo.u32DumpCnt)
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d.raw", pstPortRes->stPortDbgInfo.s8DumpPath, pDevCtx->u8DevId, PortId,
                             u16Width, u16Height, ePixelFormat, u32Stride);
            }
            else
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%llu.raw", pstPortRes->stPortDbgInfo.s8DumpPath, pDevCtx->u8DevId,
                             PortId, u16Width, u16Height, ePixelFormat, u32Stride, u64Time);
            }
            pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
        }
        else
        {
            u16Height /= 2;
            u32Len = u32Stride * pstPortRes->stOutputPortAttr.stCapRect.u16Height;
            if (pstPortRes->stPortDbgInfo.u32DumpCnt)
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1.raw", pstPortRes->stPortDbgInfo.s8DumpPath, pDevCtx->u8DevId,
                             PortId, u16Width, u16Height, ePixelFormat, u32Stride);
            }
            else
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1_%llu.raw", pstPortRes->stPortDbgInfo.s8DumpPath,
                             pDevCtx->u8DevId, PortId, u16Width, u16Height, ePixelFormat, u32Stride, u64Time);
            }
            pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
            MI_VIF_DEBUG_WriteFile(szName, pu8Buf, u32Len, 0);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pu8Buf);

            if (pstPortRes->stPortDbgInfo.u32DumpCnt)
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2.raw", pstPortRes->stPortDbgInfo.s8DumpPath, pDevCtx->u8DevId,
                             PortId, u16Width, u16Height, ePixelFormat, u32Stride);
            }
            else
            {
                CamOsSprintf(szName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2_%llu.raw", pstPortRes->stPortDbgInfo.s8DumpPath,
                             pDevCtx->u8DevId, PortId, u16Width, u16Height, ePixelFormat, u32Stride, u64Time);
            }
            pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr + u32Len, u32Len, FALSE);
        }
        MI_VIF_DEBUG_WriteFile(szName, pu8Buf, u32Len, 0);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pu8Buf);
    }
}

void MI_VIF_DEBUG_LimitChangeRange(MI_U32 *pu32ChangeSize, MI_U32 *pu32Offset, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32Stride = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];
    MI_U32 u32BufSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;

    if (*pu32ChangeSize < u32Stride * 2)
    {
        *pu32ChangeSize = u32Stride * 2;
    }
    else if (*pu32ChangeSize > u32BufSize / 2)
    {
        *pu32ChangeSize = u32BufSize / 2;
    }

    if (*pu32Offset > u32BufSize - u32Stride * 2)
    {
        *pu32Offset = u32BufSize - u32Stride * 2;
        *pu32ChangeSize = u32Stride * 2;
    }
    else if (*pu32Offset + *pu32ChangeSize > u32BufSize)
    {
        *pu32ChangeSize = u32BufSize - *pu32Offset;
    }

    if (pstOutputTask->pastOutputPortBufInfo[0]->bCrcCheck && *pu32Offset + *pu32ChangeSize > u32BufSize - MI_VIF_DEBUG_CRC_SIZE)
    {
        *pu32ChangeSize = u32BufSize - *pu32Offset - MI_VIF_DEBUG_CRC_SIZE;
    }
}

void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
        &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)].stPortCtlAttr[0];
    CamOsTimespec_t stTime;
    MI_U64 u64Remainder = 0;
    MI_U64 u64Seed;
    MI_U32 u32ChangeSize = 0;
    MI_U32 u32Offset = 0;
    MI_U32 u32BufSize;
    MI_U8 u8Value;
    void *pVirAddr;

    if (!pstOutputTask->pastOutputPortBufInfo[0]
        || (pstPortCtlAttr->u8ChangeBufMode <= E_MI_VIF_MODE_ONCE_VFC_PPS && !pstPortRes->stPortDbgInfo.u32ChangeBufCnt))
    {
        return;
    }

    u32BufSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;
    pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0], u32BufSize, FALSE);
    if (!pVirAddr)
    {
        DBG_ERR(290, "mi_sys_Vmap failed, no memory!!!");
        return;
    }

    CamOsGetMonotonicTime(&stTime);
    u64Seed = stTime.nNanoSec / (stTime.nNanoSec & 0xfff);
    CamOsMathDivU64(u64Seed, u32BufSize, &u64Remainder);
    u32ChangeSize = u64Remainder;
    if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_ONCE_VFC_PPS)
    {
        CamOsMathDivU64(u64Seed, 0x60, &u64Remainder);
    }
    else if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_CONSTANT_VFC)
    {
        CamOsMathDivU64(u64Seed, 0xc0, &u64Remainder);
    }
    else
    {
        CamOsMathDivU64(u64Seed, u32BufSize, &u64Remainder);
        if (pstPortRes->stOutputPortAttr.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0 && u64Remainder < 0x60)
        {
            u64Remainder = 0x60;
        }
    }
    u32Offset = u64Remainder;
    CamOsMathDivU64(u64Seed, 0xff, &u64Remainder);
    u8Value = u64Remainder;
    MI_VIF_DEBUG_LimitChangeRange(&u32ChangeSize, &u32Offset, pstOutputTask);
    CamOsMemset(pVirAddr + u32Offset, u8Value, u32ChangeSize);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirAddr);
    if (pstPortRes->stPortDbgInfo.u32ChangeBufCnt)
    {
        pstPortRes->stPortDbgInfo.u32ChangeBufCnt--;
    }

    MI_VIF_DBG_MSG("Change Buffer dev:%u: u32Offset:%u u32ChangeSize:%u u8value:%u pts:%llu\n", pstDevRes->u8DevId, u32Offset, u32ChangeSize, u8Value,
                   pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);
}

void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortDbgInfo_t *pstDbgInfo = &pstDevRes->stPortRes[PortId].stPortDbgInfo;
    CamOsTimespec_t stTime;
    MI_U64 u64Interval;

    if (!pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        return;
    }

    pstDbgInfo->u32FinishCnt++;
    if (pstDbgInfo->u32FinishCnt == 1)
    {
        g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(MI_VIF_DEBUG_FFD_EVENT, "VIF_FirstFrameDone");
    }
    pstDbgInfo->u32FrameCntpers++;
    CamOsGetMonotonicTime(&stTime);
    pstDbgInfo->u64DoneFramePts = MI_VIF_TIME_US(stTime);
    if (CamOsJiffiesDiff(pstDbgInfo->u64PerFramePts, pstDbgInfo->u64DoneFramePts) > MI_VIF_DEBUG_FPS_US)
    {
        u64Interval = pstDbgInfo->u64DoneFramePts - pstDbgInfo->u64PerFramePts;
        pstDbgInfo->u64PerFramePts = pstDbgInfo->u64DoneFramePts;
        pstDbgInfo->u16PortFps = (MI_U64)(pstDbgInfo->u32FrameCntpers * MI_VIF_DEBUG_FPS_US) / u64Interval;
        pstDbgInfo->u16FloatFps = ((MI_U64)(pstDbgInfo->u32FrameCntpers * MI_VIF_DEBUG_FPS_US) - pstDbgInfo->u16PortFps * u64Interval) * 100 / u64Interval;
        pstDbgInfo->u32FrameCntpers = 0;
        if (pstDbgInfo->u16PortFps * 1000 + pstDbgInfo->u16FloatFps < pstDbgInfo->u16FpsTh * 1000 + pstDbgInfo->u16FpsFloatTh)
        {
            DBG_WRN(382, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u16ChnId, PortId, pstDbgInfo->u16PortFps,
                    pstDbgInfo->u16FloatFps, pstDbgInfo->u16FpsTh, pstDbgInfo->u16FpsFloatTh);
        }
    }
}

MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bPortHaveFrameMode, mi_sys_TaskStatus_e eStatus)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortDbgInfo_t *pstDbgInfo = &pstDevRes->stPortRes[PortId].stPortDbgInfo;
    MI_U64 u64Interval;

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (bPortHaveFrameMode == TRUE)
        {
            MI_VIF_DEBUG_ChangeBuf(pstDevRes, pstOutputTask);
        }
        MI_VIF_DEBUG_GetBufCnt(pstDevRes, pstOutputTask);
    }
    else if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstDevRes->u32DropTaskCnt++;
    }

    if ((eStatus == E_MI_SYS_TASK_DONE || eStatus == E_MI_SYS_TASK_DROP) && bPortHaveFrameMode == TRUE)
    {
        MI_VIF_DEBUG_DumpFrame(pstDevRes, pstOutputTask, eStatus);
    }

    if (pstOutputTask->pastOutputPortBufInfo[PortId] && eStatus == E_MI_SYS_TASK_DONE)
    {
        u64Interval = pstOutputTask->pastOutputPortBufInfo[PortId]->u64Pts - pstDbgInfo->u64LastPts;
        if ((pstDbgInfo->u64PtsIntervalMaxUs && u64Interval > pstDbgInfo->u64PtsIntervalMaxUs) || u64Interval < pstDbgInfo->u64PtsIntervalMinUs)
        {
            DBG_WRN(464, "Dev %d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->u8DevId, PortId,
                    pstDbgInfo->u64PtsIntervalMaxUs, pstDbgInfo->u64PtsIntervalMinUs, u64Interval);
        }
        pstDbgInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[PortId]->u64Pts;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_SetClk(MI_U32 u32ClkIdx, MI_U32 u32ClkRate)
{
    DRV_VIF_ClkSetPreRate(0, E_VIF_CLK_TYPE_ISP, u32ClkRate);
    if (DRV_VIF_ClkSetRate(0, E_VIF_CLK_TYPE_ISP, u32ClkRate))
    {
        DBG_ERR(485, "Set Clk Fail, clk_%d, rate:%d\n", u32ClkIdx, u32ClkRate);
        return 0x140;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_GetClk(MI_U32 u32ClkIdx, MI_U32 *pu32ClkRate)
{
    if (DRV_VIF_ClkGetNodeRate(0, E_VIF_CLK_TYPE_ISP, pu32ClkRate))
    {
        DBG_ERR(498, "Get Clk Fail, clk_%d\n", u32ClkIdx);
        return 0x140;
    }

    return MI_SUCCESS;
}

MI_U32 MI_VIF_DEBUG_GetClkRateByIdx(MI_U32 u32Id, MI_U32 idx)
{
    return DRV_VIF_CLK_GetRateByIdx(u32Id, E_VIF_CLK_TYPE_ISP, idx);
}

MI_U32 MI_VIF_DEBUG_GetClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator)
{
    return DRV_VIF_CLK_GetClkDfs(u32Id, E_VIF_CLK_TYPE_ISP, u8ExtClkNumerator, u8ExtClkDenominator);
}

MI_S32 MI_VIF_DEBUG_GetInts(void *m, MI_U8 u8CoreId)
{
    CamOsTimespec_t stTime;
    MI_U32 i;

    CamOsGetMonotonicTime(&stTime);
    CamProcSeqPrintf(m, "== VIF%hhd INTS @:%llu ==\n", u8CoreId, MI_VIF_TIME_US(stTime));
    for (i = 0; i < MI_VIF_DEBUG_CHN_NUM; i++)
    {
        DRV_VIF_ShowIsrStat(i, m);
    }
    DRV_VIF_ShowWdmaIsrStat(0, m);
    DRV_VIF_ShowWdmaIsrStat(1, m);
    DRV_VIF_ShowWdmaIsrStat(2, m);
    for (i = 0; i < MI_VIF_DEBUG_AFF_NUM; i++)
    {
        DRV_VIF_ShowAffIsrStat(i, m);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_GetInfo(void *m, MI_U8 u8CoreId)
{
    CamOsTimespec_t stTime;
    MI_U32 i;

    CamOsGetMonotonicTime(&stTime);
    CamProcSeqPrintf(m, "== VIF%hhd INFO @:%llu ==\n", u8CoreId, MI_VIF_TIME_US(stTime));
    for (i = 0; i < MI_VIF_DEBUG_CHN_NUM; i++)
    {
        DRV_VIF_ShowInfo(i, m);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_GetWdmaInt(void *m, MI_U8 u8CoreId)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_API(const char *func, MI_U16 Line, ...)
{
    static MI_U64 s_u64Time;
    char szInfo[MI_VIF_DEBUG_API_LEN] = {0};
    CamOsTimespec_t stTime;
    va_list args;
    char *pszFmt;

    va_start(args, Line);
    if (IS_PRINT_MATCH_vif(3, __FILE__, MI_SYS_Proc_FuncName()))
    {
        pszFmt = va_arg(args, char *);
        CamOsVsnprintf(szInfo, sizeof(szInfo), pszFmt, args);
        if (!s_u64Time)
        {
            CamOsGetMonotonicTime(&stTime);
            s_u64Time = MI_VIF_TIME_US(stTime);
            CamOsPrintf("\x1b[1;36m[%s]:%d %s \n", func, Line, szInfo);
        }
        else
        {
            CamOsGetMonotonicTime(&stTime);
            CamOsPrintf("\x1b[1;36m[%s]:%d %s time %llu \n", func, Line, szInfo, MI_VIF_TIME_US(stTime) - s_u64Time);
            s_u64Time = 0;
        }
    }
    va_end(args);

    return MI_SUCCESS;
}
