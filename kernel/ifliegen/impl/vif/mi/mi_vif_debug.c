#include <stdarg.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_fs_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_sys_internal.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_debug.h"
#include "debug/mi_vif_debug.h"
#include "drv_vif_api.h"
#include "drv_vif_debug.h"
#include "drv_vif_event.h"
#include "drv_vif_link.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

#define MI_VIF_DEBUG_FPS_US       1000000
#define MI_VIF_DEBUG_PATH_LEN     128
#define MI_VIF_DEBUG_API_LEN      256
#define MI_VIF_DEBUG_CRC_SIZE     16
#define MI_VIF_DEBUG_FFD_LINE     383
#define MI_VIF_DEBUG_VFC_PPS_SIZE 0x60
#define MI_VIF_DEBUG_VFC_HEADER   0xc0

#define MI_VIF_DEBUG_PRINT(fmt, args...) \
    MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", fmt, IS_PRINT_MATCH_vif, "", "", "", ##args)

#define MI_VIF_DEBUG_GET_TIME(u64Us)          \
    do                                        \
    {                                         \
        CamOsTimespec_t stTime1;              \
        CamOsGetMonotonicTime(&stTime1);      \
        u64Us = MI_VIF_TIME_US(stTime1);      \
    } while (0)

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

MI_U32 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr =
        &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(DevId)].stDevCtlAttr[MI_VIF_DEV_OF(DevId)];

    return pstDevCtlAttr->u32DevDebugLevel;
}

void MI_VIF_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd fp;

    if (CamFsOpen(&fp, (char *)pu8Name, CAM_FS_O_CREAT | CAM_FS_O_RDWR, 0777) != CAM_FS_OK)
    {
        DBG_ERR(59, "Open %s Faild\n", pu8Name);
        return;
    }
    CamFsSeek(fp, u32Offset, CAM_FS_SEEK_END);
    if (CamFsWrite(fp, pu8Buf, u32Len) != u32Len)
    {
        DBG_ERR(67, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(71, "dump file(%s) v1 ok len:%d offset %d\n", pu8Name, u32Len, u32Offset);
    }
    CamFsClose(fp);
}

void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus)
{
    MI_U8                    aName[MI_VIF_DEBUG_PATH_LEN * 2];
    MI_U64                   u64Time;
    MI_U8                   *pBuffer;
    MI_U8                    i = 0, u8Buffnum = 0;
    MI_U32                   u32Stride = 0;
    MI_U16                   u16Width = 0;
    MI_U16                   u16Height = 0;
    MI_SYS_PixelFormat_e     ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_U32                   u32BuffSize = 0;
    MI_PHY                   phyaddr = 0;
    MI_VIF_GROUP             groupId     = MI_VIF_GROUP_OF(pDevCtx->u8DevId);
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    MI_U32                   u32PortIndex;
    MI_SYS_BufInfo_t        *pstBufInfo;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pDevCtx->stPortRes[u32PortIndex].stPortDbgInfo;

        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        if (pstBufInfo == NULL || pstPortDebugInfo->u32DumpCnt == 0)
        {
            continue;
        }

        if (pstPortDebugInfo->bOnlyDumpDropFrame == TRUE)
        {
            if (eStatus != E_MI_SYS_TASK_DROP || !pDevCtx->stPortRes[u32PortIndex].bEnable)
            {
                continue;
            }
            MI_VIF_DEBUG_PRINT("devid=%d bDumpDropFrame=%d fbaddr=%llx path=%s DumpCnt=%d\n", pDevCtx->u8DevId, pstPortDebugInfo->bOnlyDumpDropFrame,
                               pstBufInfo->stFrameData.phyAddr[0], pstPortDebugInfo->s8DumpPath, pstPortDebugInfo->u32DumpCnt);
        }
        pstPortDebugInfo->u32DumpCnt--;
        pstPortDebugInfo->u32WriteCnt++;
        if (pstPortDebugInfo->u32DumpCnt == 0)
        {
            pstPortDebugInfo->bOnlyDumpDropFrame = FALSE;
        }

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            u32Stride   = pstBufInfo->stFrameData.u32Stride[0];
            u16Width    = pstBufInfo->stFrameData.u16Width;
            u16Height   = pstBufInfo->stFrameData.u16Height;
            u32BuffSize = pstBufInfo->stFrameData.u32BufSize;
            ePixel      = pstBufInfo->stFrameData.ePixelFormat;
            phyaddr     = pstBufInfo->stFrameData.phyAddr[0];
            u8Buffnum   = 1;
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            u32Stride   = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            u16Width    = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
            u16Height   = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            u32BuffSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            ePixel      = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            phyaddr     = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            u8Buffnum   = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        }

        for (i = 0; i < u8Buffnum; i++)
        {
            MI_VIF_DEBUG_GET_TIME(u64Time);
            if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                phyaddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
            if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
            {
                CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%d_%llu.raw", pstPortDebugInfo->s8DumpPath, pDevCtx->u8DevId,
                             u32PortIndex, u16Width, u16Height, ePixel, u32Stride, pstPortDebugInfo->u32WriteCnt, u64Time);
                pBuffer = g_miSysInternalApis.mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                if (!pBuffer)
                {
                    return;
                }
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32BuffSize, 0);
                g_miSysInternalApis.mi_sys_UnVmap(pBuffer);
            }
            else
            {
                MI_U32 u32Size = u32Stride * pDevCtx->stPortRes[u32PortIndex].stOutputPortAttr.stCapRect.u16Height;

                if (u32Size > u32BuffSize / 2)
                {
                    u32Size = u32BuffSize / 2;
                }
                CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%d_%llu_Hdr1.raw", pstPortDebugInfo->s8DumpPath,
                             pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height / 2, ePixel, u32Stride, pstPortDebugInfo->u32WriteCnt, u64Time);
                pBuffer = g_miSysInternalApis.mi_sys_Vmap(phyaddr, u32Size, FALSE);
                if (!pBuffer)
                {
                    return;
                }
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32Size, 0);
                g_miSysInternalApis.mi_sys_UnVmap(pBuffer);

                CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%d_%llu_Hdr2.raw", pstPortDebugInfo->s8DumpPath,
                             pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height / 2, ePixel, u32Stride, pstPortDebugInfo->u32WriteCnt, u64Time);
                pBuffer = g_miSysInternalApis.mi_sys_Vmap(phyaddr + u32Size, u32Size, FALSE);
                if (!pBuffer)
                {
                    return;
                }
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32Size, 0);
                g_miSysInternalApis.mi_sys_UnVmap(pBuffer);
            }
        }
    }
}

static void _MI_VIF_DEBUG_LimitChangeRange(MI_U32 *pu32ChangeSize, MI_U32 *pu32Offset, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32BuffSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;
    MI_U32 u32stride   = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];

    if (*pu32ChangeSize < u32stride * 2)
    {
        *pu32ChangeSize = u32stride * 2;
    }
    else if (*pu32ChangeSize > u32BuffSize / 2)
    {
        *pu32ChangeSize = u32BuffSize / 2;
    }

    if (*pu32Offset > u32BuffSize - u32stride * 2)
    {
        *pu32Offset     = u32BuffSize - u32stride * 2;
        *pu32ChangeSize = u32stride * 2;
    }
    else if (*pu32Offset + *pu32ChangeSize > u32BuffSize)
    {
        *pu32ChangeSize = u32BuffSize - *pu32Offset;
    }

    if (pstOutputTask->pastOutputPortBufInfo[0]->bCrcCheck)
    {
        if (*pu32Offset + *pu32ChangeSize > u32BuffSize - MI_VIF_DEBUG_CRC_SIZE)
        {
            *pu32ChangeSize = u32BuffSize - MI_VIF_DEBUG_CRC_SIZE - *pu32Offset;
        }
    }
}

void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8          *pbuffer;
    MI_U8          *pos;
    MI_PHY          phyaddr;
    MI_U64          u64time;
    MI_U64          u64Random = 0;
    MI_U32          u32PortIndex;
    MI_U32          u32BuffSize;
    MI_U32          u32ChangeSize = 0;
    MI_U32          u32Offset     = 0;
    MI_U8           u8value;
    CamOsTimespec_t stTime;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)]
                                                         .stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)]
                                                         .stPortCtlAttr[u32PortIndex];
        MI_VIF_OutputPortAttr_t   *pstOutputPortAttr = &pstDevRes->stPortRes[u32PortIndex].stOutputPortAttr;
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo  = &pstDevRes->stPortRes[u32PortIndex].stPortDbgInfo;

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] == NULL
            || pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType != E_MI_SYS_BUFDATA_FRAME)
        {
            continue;
        }
        if (pstPortCtlAttr->u8ChangeBufMode <= E_MI_VIF_MODE_ONCE_VFC_PPS && pstPortDebugInfo->u32ChangeBufCnt == 0)
        {
            continue;
        }

        phyaddr     = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0];
        u32BuffSize = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32BufSize;
        pbuffer     = g_miSysInternalApis.mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
        if (pbuffer == NULL)
        {
            DBG_ERR(270, "mi_sys_Vmap failed, no memory!!!");
            return;
        }

        CamOsGetMonotonicTime(&stTime);
        u64time = stTime.nNanoSec / ((stTime.nNanoSec & 0xfff) + 1);
        CamOsMathDivU64(u64time, u32BuffSize, &u64Random);
        u32ChangeSize = u64Random;
        if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_ONCE_VFC_PPS)
        {
            CamOsMathDivU64(u64time, MI_VIF_DEBUG_VFC_PPS_SIZE, &u64Random);
        }
        else if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_CONSTANT_VFC)
        {
            CamOsMathDivU64(u64time, MI_VIF_DEBUG_VFC_HEADER, &u64Random);
        }
        else
        {
            CamOsMathDivU64(u64time, u32BuffSize, &u64Random);
            if (pstOutputPortAttr->eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0 && u64Random < MI_VIF_DEBUG_VFC_PPS_SIZE)
            {
                u64Random = MI_VIF_DEBUG_VFC_PPS_SIZE;
            }
        }
        u32Offset = u64Random;
        CamOsMathDivU64(u64time, 0xff, &u64Random);
        u8value = u64Random;
        _MI_VIF_DEBUG_LimitChangeRange(&u32ChangeSize, &u32Offset, pstOutputTask);
        pos = pbuffer + u32Offset;
        CamOsMemset(pos, u8value, u32ChangeSize);
        g_miSysInternalApis.mi_sys_UnVmap(pbuffer);
        if (pstPortDebugInfo->u32ChangeBufCnt)
        {
            pstPortDebugInfo->u32ChangeBufCnt--;
        }
        MI_VIF_DEBUG_PRINT("Change Buffer dev:%u: u32Offset:%u u32ChangeSize:%u u8value:%u pts:%llu\n", pstDevRes->u8DevId, u32Offset, u32ChangeSize,
                           u8value, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts);
    }
}

MI_S32 MI_VIF_DEBUG_HWReset(MI_VIF_DEV DevId)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    u32                       u32PortIndex;
    MI_VIF_IMPL_DevRes_t     *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo;

    if (gp_stVifModRes && DevId < MI_VIF_DEV_NUM_MAX && pstDevRes->bEnable)
    {
        s32Ret = DRV_VIF_LinkResetByChn(DevId);
        for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
        {
            pstDevPortRes = &pstDevRes->stPortRes[u32PortIndex];
            if (CAM_OS_LIST_EMPTY(&pstDevPortRes->stBufferListHead))
            {
                continue;
            }
            CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstDevPortRes->stBufferListHead, stBufferListNode)
                {
                    pstVifBufferInfo->bFramedone = TRUE;
                    pstVifBufferInfo->bNeedDrop  = TRUE;
                }
        }
    }
    return s32Ret;
}

void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex;
    MI_U64 u64PtsInterVal;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pstDevRes->stPortRes[u32PortIndex].stPortDbgInfo;

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            pstPortDebugInfo->u32FinishCnt++;
            if (pstPortDebugInfo->u32FinishCnt == 1)
            {
                g_miSysInternalApis.mi_sys_RecodeTimeStamp(MI_VIF_DEBUG_FFD_LINE, "VIF_FirstFrameDone");
            }
            pstPortDebugInfo->u32FrameCntpers++;
            MI_VIF_DEBUG_GET_TIME(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > MI_VIF_DEBUG_FPS_US)
            {
                u64PtsInterVal                    = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts  = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u16PortFps      = (MI_U64)(pstPortDebugInfo->u32FrameCntpers * MI_VIF_DEBUG_FPS_US) / u64PtsInterVal;
                pstPortDebugInfo->u16FloatFps     = ((MI_U64)(pstPortDebugInfo->u32FrameCntpers * MI_VIF_DEBUG_FPS_US)
                                                     - pstPortDebugInfo->u16PortFps * u64PtsInterVal)
                                                    * 100 / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;
                if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps
                    < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(405, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u16ChnId, u32PortIndex,
                            pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bPortHaveFrameMode,
                                             mi_sys_TaskStatus_e eStatus)
{
    MI_U32 u32PortIndex;
    MI_U64 u64PtsInterval;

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

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && eStatus == E_MI_SYS_TASK_DONE)
        {
            u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts - pstSubDevPortRes->stPortDbgInfo.u64LastPts;
            if ((pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs && u64PtsInterval > pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs)
                || u64PtsInterval < pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs)
            {
                DBG_WRN(490, "Dev %d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->u8DevId, u32PortIndex,
                        pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs, pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs, u64PtsInterval);
            }
            pstSubDevPortRes->stPortDbgInfo.u64LastPts = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_SetClk(MI_U32 u32ClkIdx, MI_U32 u32ClkRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DRV_VIF_ClkSetPreRate(0, E_VIF_CLK_TYPE_ISP, u32ClkRate);
    s32Ret = DRV_VIF_ClkSetRate(0, E_VIF_CLK_TYPE_ISP, u32ClkRate);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(511, "Set Clk Fail, clk_%d, rate:%d\n", u32ClkIdx, u32ClkRate);
        return 0x140;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_GetClk(MI_U32 u32ClkIdx, MI_U32 *pu32ClkRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = DRV_VIF_ClkGetNodeRate(0, E_VIF_CLK_TYPE_ISP, pu32ClkRate);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(524, "Get Clk Fail, clk_%d\n", u32ClkIdx);
        return 0x140;
    }
    return MI_SUCCESS;
}

MI_U32 MI_VIF_DEBUG_GetClkRateByIdx(MI_U32 u32Id, MI_U32 idx)
{
    return DRV_VIF_ClkGetRateByIdx(u32Id, E_VIF_CLK_TYPE_ISP, idx);
}

MI_U32 MI_VIF_DEBUG_GetClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator)
{
    return DRV_VIF_ClkGetClkDfs(u32Id, E_VIF_CLK_TYPE_ISP, u8ExtClkNumerator, u8ExtClkDenominator);
}

MI_S32 MI_VIF_DEBUG_GetInts(void *m, MI_U8 u8CoreId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId;
    MI_U64 u64Time;

    MI_VIF_DEBUG_GET_TIME(u64Time);
    CamProcSeqPrintf(m, "== VIF%hhd INTS @:%llu ==\n", u8CoreId, u64Time);
    for (u32ChnId = 0; u32ChnId < VIF_PHY_CHN_MAX; u32ChnId++)
    {
        DRV_VIF_ShowIsrStat(u32ChnId, m);
    }
    for (u32ChnId = 0; u32ChnId < 3; u32ChnId++)
    {
        DRV_VIF_ShowWdmaIsrStat(u32ChnId, m);
    }
    for (u32ChnId = 0; u32ChnId < 4; u32ChnId++)
    {
        DRV_VIF_ShowAffIsrStat(u32ChnId, m);
    }
    for (u32ChnId = 0; u32ChnId < 4; u32ChnId++)
    {
        DRV_VIF_ShowStaIsrStat(u32ChnId, m);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_GetInfo(void *m, MI_U8 u8CoreId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId;
    MI_U64 u64Time;

    MI_VIF_DEBUG_GET_TIME(u64Time);
    CamProcSeqPrintf(m, "== VIF%hhd INFO @:%llu ==\n", u8CoreId, u64Time);
    for (u32ChnId = 0; u32ChnId < VIF_PHY_CHN_MAX; u32ChnId++)
    {
        DRV_VIF_ShowInfo(u32ChnId, m);
    }
    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_GetHwTimer(void *m, MI_U8 u8CoreId)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_U32                       devId;

    CamProcSeqPrintf(m, "== TIMER:%s %u ==\n", pstModuleCtlAttr->bUseHWTimer ? "enable" : "disable", pstModuleCtlAttr->u32TimeoutMs);
    CamProcSeqPrintf(m, "== FS to Dequeue ==\n");
    for (devId = 0; devId < VIF_PHY_CHN_MAX; devId++)
    {
        MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);

        if (pstDevRes && pstDevRes->bEnable)
        {
            CamProcSeqPrintf(m, "== dev %d cost = %llu ==\n", devId, pstDevRes->stFrameInfo.u64OutputTaskDonePts);
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_GetWdmaInt(void *m, MI_U8 u8CoreId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_API(const char *func, MI_U16 Line, ...)
{
    static MI_U64 s_u64Time                  = 0;
    char          buff[MI_VIF_DEBUG_API_LEN] = {0};
    va_list       args;
    const char   *fmt;

    va_start(args, Line);
    if (IS_PRINT_MATCH_vif(3, __FILE__, MI_SYS_PROC_FuncName()))
    {
        fmt = va_arg(args, const char *);
        CamOsVsnprintf(buff, sizeof(buff), fmt, args);
        if (s_u64Time == 0)
        {
            MI_VIF_DEBUG_GET_TIME(s_u64Time);
            CamOsPrintf("\x1b[1;36m[%s]:%d %s \n", func, Line, buff);
        }
        else
        {
            MI_U64 u64Time1;

            MI_VIF_DEBUG_GET_TIME(u64Time1);
            CamOsPrintf("\x1b[1;36m[%s]:%d %s time %llu \n", func, Line, buff, u64Time1 - s_u64Time);
            s_u64Time = 0;
        }
    }
    va_end(args);
    return MI_SUCCESS;
}
