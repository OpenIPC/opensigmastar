#include "mi_rgn_drv.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_mff.h"
#include "mi_rgn_osd.h"
#include "mi_rgn_pass.h"
#include "rgn_macros.h"

extern CamOsAtomic_t g_atInitDrvRefCnt;
MI_U32 g_u32ColorKeyMask = 0x23232323;
MI_BOOL g_bSupportOsdBlending;
static MI_RGN_DEBUG_WinInfo_t g_stDebugInfo;
static MI_RGN_COMMON_WindowOps_t g_stOsdOps;
static MI_RGN_COMMON_WindowOps_t g_stMffOps;
static MI_RGN_COMMON_WindowOps_t g_stCiOps;

static MI_S32 _MI_RGN_DRV_GetModTypeCapability(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_DrvModTypeCapability_t *pstModTypeCap)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstCplh = NULL;

    CamOsMemset(pstModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstCplh);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstCplh->gstBlankinglock);
    CamOsMemcpy(pstModTypeCap, &pstCplh->stModCap, sizeof(mi_rgn_DrvModTypeCapability_t));
    CamOsMutexUnlock(&pstCplh->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetCapability(mi_rgn_DrvCapability_t *pstCap)
{
    MI_BUG_ON(75, pstCap == NULL);
    pstCap->u8MaxChannelNum = 64;
    pstCap->u8AttachedOsdCnt = 128;
    pstCap->u16MffMinWidth = 1;
    pstCap->u16MffMinHeight = 1;
    pstCap->u16MffMaxWidth = 8192;
    pstCap->u16MffMaxHeight = 8192;
    pstCap->u16OsdMinWidth = 1;
    pstCap->u16OsdMinHeight = 1;
    pstCap->u16OsdMaxWidth = 16384;
    pstCap->u16OsdMaxHeight = 8192;
    pstCap->u32ColorKeyValue = g_u32ColorKeyMask;
    pstCap->s32LineMinPos = -16383;
    pstCap->s32LineMaxPos = 16383;
    pstCap->u32LineMinWidth = 1;
    pstCap->u32LineMaxWidth = 16383;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetChnportinfo(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstScreenWin, MI_BOOL *pbRealtimeFlip, MI_U32 *pu32EnqueueCnt, MI_U32 *pu32DequeueCnt, MI_U32 *pu32OsdRewindCnt, MI_U32 *pu32MapRewindCnt, MI_BOOL *pabMaskInfo)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_BUG_ON(101, pstChnPort == NULL);
    MI_BUG_ON(102, pstScreenWin == NULL);
    CamOsMemset(pstScreenWin, 0, sizeof(MI_RGN_Size_t));
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo)
    {
        *pbRealtimeFlip = pstChnPortListHead->pstOsdInfo->bFlipOsdBuf;
        *pu32OsdRewindCnt = pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.u32RewindCnt;
    }
    *pu32EnqueueCnt = pstChnPortListHead->stPassBufManager.u32EnqueueCnt;
    *pu32DequeueCnt = pstChnPortListHead->stPassBufManager.u32DequeueCnt;
    if (pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        *pu32MapRewindCnt = pstChnPortListHead->pstMffInfo->pstCoverInfo->stCoverChnPortSwBufInfo.u32RewindCnt;
    }
    CamOsMemcpy(pstScreenWin, &pstChnPortListHead->stScreenWin, sizeof(MI_RGN_Size_t));
    CamOsMemcpy(pabMaskInfo, pstChnPortListHead->abMaskRgn, sizeof(pstChnPortListHead->abMaskRgn));
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_GetChnportTimeCnt(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_TimeCntFifo_t *pstEnqueue, mi_rgn_TimeCntFifo_t *pstDequeue)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    CamOsMemcpy(pstEnqueue, &pstChnPortListHead->stUpdateCnt, sizeof(mi_rgn_TimeCntFifo_t));
    CamOsMemcpy(pstDequeue, &pstChnPortListHead->stDoneCnt, sizeof(mi_rgn_TimeCntFifo_t));
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_BOOL _MI_RGN_DRV_WindowHasAnyRegion(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_U32 u32Val = 0;

    if (MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead))
    {
        return FALSE;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo)
    {
        u32Val |= pstChnPortListHead->pstOsdInfo->u8FbUseCnt;
        u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
    }
    if (pstChnPortListHead->pstMffInfo)
    {
        if (pstChnPortListHead->pstMffInfo->pstCoverInfo)
        {
            u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstCoverInfo->stCoverList.pDevCntData);
            u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstCoverInfo->stMosaicList.pDevCntData);
        }
        if (pstChnPortListHead->pstMffInfo->pstFrameInfo)
        {
            u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstFrameInfo->stFrameList.pDevCntData);
        }
        if (pstChnPortListHead->pstMffInfo->pstLineInfo)
        {
            u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstLineInfo->stFrameLineList.pDevCntData);
            u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstLineInfo->stCoverLineList.pDevCntData);
        }
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return u32Val ? TRUE : FALSE;
}

static void _MI_RGN_DRV_BufSetColorKeyMask(MI_U32 u32ColorKeyMask)
{
    g_u32ColorKeyMask = u32ColorKeyMask;
}

static MI_S32 _MI_RGN_DRV_SetRecorderInfo(MI_BOOL bOpen, MI_BOOL bStart, MI_U32 u32Depth, MI_U32 u32ParaLen)
{
    if (!u32Depth || !u32ParaLen)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetRecorderInfo(MI_U8 **ppu8Data, MI_U32 *pu32Length)
{
    *ppu8Data = NULL;
    *pu32Length = 0;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_MaskChnPortRgn(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Type_e eType, MI_BOOL bMask)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    if (eType >= E_MI_RGN_TYPE_MAX)
    {
        DBG_EXIT_ERR(202, "Illegal rgn type.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->abMaskRgn[eType] = bMask;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowCreate(MI_RGN_WIN_HANDLER *pHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr, MI_RGN_Attr_t *pstRgnAttr, mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHeadData;
    MI_S32 s32ErrorCode;

    *pHandle = 0;
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    pstChnPortListData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_ChnPortListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstChnPortListData, sizeof(MI_RGN_COMBINE_ChnPortListData_t), E_MI_RGN_BUF_TYPE_MAX, 260);
    if (NULL == pstChnPortListData)
    {
        DBG_EXIT_ERR(261, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 261);
        s32ErrorCode = MI_ERR_RGN_NOMEM;
        goto ERROR_CODE;
    }
    pstHashMapHeadData = CAM_OS_CONTAINER_OF(pstChnPortListHead, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData);
    CamOsMemset(pstChnPortListData, 0, sizeof(MI_RGN_COMBINE_ChnPortListData_t));
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPort, &pstHashMapHeadData->stChnPort, sizeof(MI_RGN_ChnPort_t));
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    CamOsMemcpy(&pstChnPortListData->stRgnAttr, pstRgnAttr, sizeof(MI_RGN_Attr_t));
    if (pstRgnAttr->eType >= E_MI_RGN_TYPE_MAX)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(272, "Type error.\n");
        goto ERROR_CODE;
    }
    if (pstRgnAttr->eType == E_MI_RGN_TYPE_OSD)
    {
        MI_RGN_CHECK_POINTER_BUG(277, pstBufLhd);
        s32ErrorCode = MI_RGN_OSD_WindowCreate(pstChnPortListHead, pstChnPortListData, pstBufLhd);
        if (s32ErrorCode)
        {
            goto ERROR_CODE;
        }
    }
    else
    {
        s32ErrorCode = MI_RGN_MFF_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
        if (s32ErrorCode)
        {
            goto ERROR_CODE;
        }
    }
    *pHandle = (MI_RGN_WIN_HANDLER)pstChnPortListData;
    return MI_SUCCESS;

ERROR_CODE:
    *pHandle = 0;
    if (pstChnPortListData)
    {
        mi_rgn_MemFreeCnt((MI_U32)pstChnPortListData, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstChnPortListData);
    }
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_S32 s32ErrorCode;

    MI_RGN_CHECK_POINTER_RET(321, pstChnPortListData, MI_ERR_RGN_NULL_PTR);
    if (pstChnPortListData->pstFpOps && pstChnPortListData->pstFpOps->fpDestroy)
    {
        s32ErrorCode = pstChnPortListData->pstFpOps->fpDestroy(hHandle);
    }
    else
    {
        DBG_EXIT_ERR(329, "fpDestroy null\n");
        s32ErrorCode = MI_ERR_RGN_NOT_SUPPORT;
    }
    mi_rgn_MemFreeCnt((MI_U32)pstChnPortListData, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstChnPortListData);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_S32 s32ErrorCode;

    DBG_ENTER(343, "");
    if (pstChnPortListData->pstFpOps && pstChnPortListData->pstFpOps->fpSetAttr)
    {
        s32ErrorCode = pstChnPortListData->pstFpOps->fpSetAttr(hHandle, pstChnAttr);
    }
    else
    {
        DBG_EXIT_ERR(350, "fpSetAttr null\n");
        s32ErrorCode = MI_ERR_RGN_NOT_SUPPORT;
    }
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowGetChnPort(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPort_t *pstChPort)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    MI_RGN_CHECK_POINTER_BUG(362, pstChnPortListData);
    MI_RGN_CHECK_POINTER_BUG(363, pstChPort);
    CamOsMemcpy(pstChPort, &pstChnPortListData->stAttachedChnPort, sizeof(MI_RGN_ChnPort_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowGetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    DBG_ENTER(374, "");
    CamOsMemcpy(pstChnAttr, &pstChnPortListData->stAttachedChnPortPara, sizeof(MI_RGN_ChnPortParam_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WinCalDebug(MI_RGN_ChnPort_t *pstChnPort, MI_U32 u32Mask, MI_BOOL bSetCnt, MI_U32 u32Cnt)
{
    DBG_WRN(403, "Please open flag MI_RGN_SUPPORT_DEBUG in source code!\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_NotifyVsync(MI_RGN_ChnPort_t *pstChnPort, void *pPrivateData, mi_rgn_fpVSync fpNotifyVsync)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->fpNotifyVsync = fpNotifyVsync;
    pstChnPortListHead->pVsyncCbPrivateData = pPrivateData;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_MiscUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    if (pstChnPortListHead->fpNotifyVsync)
    {
        pstChnPortListHead->fpNotifyVsync(pstChnPortListHead->pVsyncCbPrivateData);
    }
    return MI_SUCCESS;
}

static void _MI_RGN_DRV_GetCmdInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    pstChnPortListHead->stMhalCmdBuf.phyCmdBuf = pstCmdInfo->stCmdBufInfo.phyAddr;
    pstChnPortListHead->stMhalCmdBuf.virtCmdBuf = pstCmdInfo->stCmdBufInfo.virtAddr;
    pstChnPortListHead->stMhalCmdBuf.u32TotalSize = pstCmdInfo->stCmdBufInfo.u32Size;
    pstChnPortListHead->stMhalCmdBuf.u32UsedSize = 0;
    pstChnPortListHead->stScreenWin.u32Width = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width;
    pstChnPortListHead->stScreenWin.u32Height = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height;
    pstChnPortListHead->stWindowWin.u32Width = pstCmdInfo->stChnPortAttr.stWindowSize.u32Width;
    pstChnPortListHead->stWindowWin.u32Height = pstCmdInfo->stChnPortAttr.stWindowSize.u32Height;
    _MI_RGN_HAL_MapGoptypeToMhal(&pstChnPortListHead->eMhalTargetType, pstCmdInfo->stChnPortAttr.enType);
}

static MI_U32 _MI_RGN_DRV_GetCmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    MHAL_RGN_TargetType_e eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;

    _MI_RGN_HAL_MapGoptypeToMhal(&eMhalTargetType, eType);
    return g_stMhalChipCapOps.fpGetMaxCmdqSize(eMhalTargetType);
}

static void _MI_RGN_DRV_UpdateCmdInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    pstCmdInfo->stCmdBufInfo.u32UsedSize = pstChnPortListHead->stMhalCmdBuf.u32UsedSize;
}

static MI_S32 _MI_RGN_DRV_WindowUpdate(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd = NULL;
    CamOsTimespec_t stStart, stEnd;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsGetMonotonicTime(&stStart);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->stPassBufManager.pstBufManagerOps->fpEnqueueRefBuf(&pstChnPortListHead->stPassBufManager, pstCtx, &pstBufToRefCntLd))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(499, "Pass FIFO full");
        goto ERROR_CODE;
    }
    _MI_RGN_DRV_GetCmdInfo(pstChnPortListHead, pstCmdInfo);
    if (g_stMffOps.fpWindowUpdate)
    {
        g_stMffOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt);
    }
    if (g_stOsdOps.fpWindowUpdate)
    {
        g_stOsdOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt);
    }
    if (g_stCiOps.fpWindowUpdate)
    {
        g_stCiOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt);
    }
    _MI_RGN_DRV_MiscUpdate(pstChnPortListHead, pstCmdInfo);
    _MI_RGN_DRV_UpdateCmdInfo(pstChnPortListHead, pstCmdInfo);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    CamOsGetMonotonicTime(&stEnd);

ERROR_CODE:
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_BufDone(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd = NULL;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;
    MI_U8 i;
    MI_RGN_PASS_BufManager_t *pstPassBufManager;
    void *pHalIns = NULL;
    CamOsTimespec_t stStart, stEnd;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsGetMonotonicTime(&stStart);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstCmdInfo->stChnPortAttr.bEnable && pstCmdInfo->stChnPortAttr.bReset)
    {
        for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
        {
            pHalIns = NULL;
            MI_RGN_HAL_GetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, i, &pHalIns);
            if (pHalIns)
            {
                MI_RGN_HAL_Reset(pHalIns);
            }
        }
    }
    pstPassBufManager = &pstChnPortListHead->stPassBufManager;
    if (pstPassBufManager->pstBufManagerOps->fpDequeueRefBuf(pstPassBufManager, pstCtx, &pstBufToRefCntLd) == MI_SUCCESS)
    {
        for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
        {
            MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefCntLd, i, 0);
        }
    }
    if (g_stOsdOps.fpWindowDone)
    {
        g_stOsdOps.fpWindowDone(pstChnPortListHead);
    }
    if (g_stMffOps.fpWindowDone)
    {
        g_stMffOps.fpWindowDone(pstChnPortListHead);
    }
    if (g_stCiOps.fpWindowDone)
    {
        g_stCiOps.fpWindowDone(pstChnPortListHead);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    CamOsGetMonotonicTime(&stEnd);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_EnterChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e eType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    void *pHalIns = NULL;
    MI_S32 s32ErrorCode;
    MI_U32 i;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
    {
        pHalIns = NULL;
        MI_RGN_HAL_GetWeakInstance(eType, s32ProcessSourceId, i, &pHalIns);
        if (pHalIns)
        {
            MI_RGN_HAL_Active(pHalIns);
        }
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_LeaveChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e eType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    void *pHalIns = NULL;
    MI_S32 s32ErrorCode;
    MI_U32 i;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
    {
        pHalIns = NULL;
        MI_RGN_HAL_GetWeakInstance(eType, s32ProcessSourceId, i, &pHalIns);
        if (pHalIns)
        {
            MI_RGN_HAL_Deactive(pHalIns);
        }
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_DoClearWqAndFrontBuffer(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (g_stOsdOps.fpBufDeinit)
    {
        g_stOsdOps.fpBufDeinit(pstChnPortListHead);
    }
    if (g_stMffOps.fpBufDeinit)
    {
        g_stMffOps.fpBufDeinit(pstChnPortListHead);
    }
    if (g_stCiOps.fpBufDeinit)
    {
        g_stCiOps.fpBufDeinit(pstChnPortListHead);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static void _MI_RGN_DRV_DisableHalAll(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (g_stOsdOps.fpDisableHalAll)
    {
        g_stOsdOps.fpDisableHalAll(pstChnPortListHead, pstCmdqInt);
    }
    if (g_stMffOps.fpDisableHalAll)
    {
        g_stMffOps.fpDisableHalAll(pstChnPortListHead, pstCmdqInt);
    }
    if (g_stCiOps.fpDisableHalAll)
    {
        g_stCiOps.fpDisableHalAll(pstChnPortListHead, pstCmdqInt);
    }
}

static MI_S32 _MI_RGN_DRV_PassDeinit(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_DRV_GetCmdInfo(pstChnPortListHead, pstCmdInfo);
    _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, pstCmdqInt);
    if (g_stOsdOps.fpPassDeinit)
    {
        g_stOsdOps.fpPassDeinit(pstChnPortListHead, pstCmdInfo);
    }
    if (g_stMffOps.fpPassDeinit)
    {
        g_stMffOps.fpPassDeinit(pstChnPortListHead, pstCmdInfo);
    }
    if (g_stCiOps.fpPassDeinit)
    {
        g_stCiOps.fpPassDeinit(pstChnPortListHead, pstCmdInfo);
    }
    if (pstChnPortListHead->stUpdateCnt.u32Cnt != pstChnPortListHead->stDoneCnt.u32Cnt)
    {
        DBG_WRN(728, "[%d-%d-%d-%d-%d] enqueue and dequeue count don't match.\n", pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId,
                pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort);
    }
    _MI_RGN_DRV_UpdateCmdInfo(pstChnPortListHead, pstCmdInfo);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_DoClearHashmapNormal(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstHashMapHead->stChnPortHeadData.stPassBufManager.pstBufManagerOps->fpCheckBufRefLdFree(&pstChnPortListHead->stPassBufManager))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_BUSY;
    }
    if (pstHashMapHead->stChnPort.eModId == E_MI_MODULE_ID_DISP || pstChnPortListHead->eMhalTargetType == E_MHAL_RGN_TARGET_TYPE_SCL_DISP)
    {
        _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, NULL);
    }
    MI_RGN_COMMON_ResetChnPortListHead(pstChnPortListHead);
    pstHashMapHead->stChnPortHeadData.stPassBufManager.pstBufManagerOps->fpForceClearBuf(&pstChnPortListHead->stPassBufManager);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_DoClearHashmapTimeout(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstHashMapHead->stChnPort.eModId == E_MI_MODULE_ID_DISP || pstChnPortListHead->eMhalTargetType == E_MHAL_RGN_TARGET_TYPE_SCL_DISP)
    {
        _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, NULL);
    }
    MI_RGN_COMMON_ResetChnPortListHead(pstChnPortListHead);
    pstHashMapHead->stChnPortHeadData.stPassBufManager.pstBufManagerOps->fpForceClearBuf(&pstChnPortListHead->stPassBufManager);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_InitBufWork(void)
{
    return MI_RGN_COMBINE_Init();
}

MI_S32 MI_RGN_DRV_DeinitBufWork(void)
{
    MI_RGN_COMBINE_FlushWork(NULL);
    MI_RGN_COMBINE_Deinit();
    MI_RGN_COMMON_ForEachHashMapHead(_MI_RGN_DRV_DoClearWqAndFrontBuffer, NULL);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_GetInstance(mi_rgn_WindowManger_t *pstWm)
{
    mi_rgn_WindowManger_t stWm;

    MI_BUG_ON(809, pstWm == NULL);
    CamOsMemset(&stWm, 0, sizeof(mi_rgn_WindowManger_t));
    stWm.fpCreate = _MI_RGN_DRV_WindowCreate;
    stWm.fpDestroy = _MI_RGN_DRV_WindowDestroy;
    stWm.fpSetAttr = _MI_RGN_DRV_WindowSetAttr;
    stWm.fpGetAttr = _MI_RGN_DRV_WindowGetAttr;
    stWm.fpGetChPort = _MI_RGN_DRV_WindowGetChnPort;
    stWm.fpUpdate = _MI_RGN_DRV_WindowUpdate;
    stWm.fpDone = _MI_RGN_DRV_BufDone;
    stWm.fpGetCapability = _MI_RGN_DRV_GetCapability;
    stWm.fpGetModTypeCapability = _MI_RGN_DRV_GetModTypeCapability;
    stWm.fpGetChnPortInfo = _MI_RGN_DRV_GetChnportinfo;
    stWm.fpGetChnportTimeCnt = _MI_RGN_DRV_GetChnportTimeCnt;
    stWm.fpDebugRgnWin = _MI_RGN_DRV_WinCalDebug;
    stWm.fpNotifyFbVsync = _MI_RGN_DRV_NotifyVsync;
    stWm.fpOnline = _MI_RGN_DRV_EnterChannelPort;
    stWm.fpOffline = _MI_RGN_DRV_LeaveChannelPort;
    stWm.fpPassDeinit = _MI_RGN_DRV_PassDeinit;
    stWm.fpHasAnyRegion = _MI_RGN_DRV_WindowHasAnyRegion;
    stWm.fpGetCmdqSize = _MI_RGN_DRV_GetCmdqSize;
    stWm.fpBufferSetColorKeyMask = _MI_RGN_DRV_BufSetColorKeyMask;
    stWm.fpMaskChnPortRgn = _MI_RGN_DRV_MaskChnPortRgn;
    stWm.fpSetRecorderInfo = _MI_RGN_DRV_SetRecorderInfo;
    stWm.fpGetRecorderInfo = _MI_RGN_DRV_GetRecorderInfo;
    if (g_stOsdOps.fpGetInstance)
    {
        g_stOsdOps.fpGetInstance(&stWm);
    }
    if (g_stCiOps.fpGetInstance)
    {
        g_stCiOps.fpGetInstance(&stWm);
    }
    CamOsMemcpy(pstWm, &stWm, sizeof(mi_rgn_WindowManger_t));
    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_Init(void)
{
    if (CamOsAtomicIncReturn(&g_atInitDrvRefCnt) > 1)
    {
        return MI_ERR_RGN_BUSY;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_Deinit(void)
{
    if (CamOsAtomicRead(&g_atInitDrvRefCnt) == 0 || CamOsAtomicDecReturn(&g_atInitDrvRefCnt))
    {
        return MI_ERR_RGN_BUSY;
    }
    MI_RGN_COMMON_ForEachHashMapHead(_MI_RGN_DRV_DoClearHashmapNormal, _MI_RGN_DRV_DoClearHashmapTimeout);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_SetEnv(void)
{
    CamOsPrintf("[RGN] osd blending : %s", g_bSupportOsdBlending ? "enable" : "disable");
    MI_RGN_COMMON_SetEnv();
    MI_RGN_COMBINE_SetEnv();
    MI_RGN_BUFQ_SetEnv();
    MI_RGN_HAL_SetEnv();
    CamOsMemset(&g_stDebugInfo, 0, sizeof(MI_RGN_DEBUG_WinInfo_t));
    CamOsMemset(&g_stOsdOps, 0, sizeof(MI_RGN_COMMON_WindowOps_t));
    CamOsMemset(&g_stMffOps, 0, sizeof(MI_RGN_COMMON_WindowOps_t));
    CamOsMemset(&g_stCiOps, 0, sizeof(MI_RGN_COMMON_WindowOps_t));
    MI_RGN_OSD_SetEnv(&g_stOsdOps);
    MI_RGN_MFF_SetEnv(&g_stMffOps);
    return MI_SUCCESS;
}

void MI_RGN_DRV_Rmmod(void)
{
    MI_RGN_COMMON_Rmmod();
    MI_RGN_HAL_Rmmod();
    MI_RGN_BUFQ_Rmmod();
    MI_RGN_COMBINE_Rmmod();
}
