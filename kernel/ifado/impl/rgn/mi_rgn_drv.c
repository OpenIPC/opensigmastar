#include "mi_rgn_drv.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_ci.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_mff.h"
#include "mi_rgn_osd.h"
#include "mi_rgn_pass.h"

extern CamOsAtomic_t g_atInitDrvRefCnt;
MI_U32 g_u32ColorKeyMask = 0x23232323;
MI_BOOL g_bSupportOsdBlending;
static MI_RGN_DEBUG_WinInfo_t g_stDebugInfo;
static MI_RGN_OSD_Ops_t g_stOsdOps;
static MI_RGN_MFF_Ops_t g_stMffOps;
static MI_RGN_CI_Ops_t g_stCiOps;

static MI_S32 _MI_RGN_DRV_GetModTypeCapability(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_DrvModTypeCapability_t *pstModTypeCap)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MHAL_RGN_GopPixelFormat_e eMhalFmt;
    MI_U32 u32GroupNum;
    MI_U32 u32GroupId;
    MI_U32 i;

    MI_RGN_CONVERT_MODULE_TARGET(0x43, pstChnPort, eMhalTargetType);
    CamOsMemset(pstModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    if (eMhalTargetType == E_MHAL_RGN_TARGET_TYPE_MAX)
    {
        return MI_SUCCESS;
    }
    if (g_stMhalChipCapOps.fpGetGopGwinCnt)
    {
        pstModTypeCap->u8OsdHwLayerCnt = g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType);
        pstModTypeCap->bSupportOverlap = g_stMhalChipCapOps.fpIsSupportGopOverlap(eMhalTargetType);
        pstModTypeCap->bSupportXPosOverlap = g_stMhalChipCapOps.fpIsSupportGopXOverlap(eMhalTargetType);
        for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
        {
            switch (i)
            {
                case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
                    break;
                case E_MI_RGN_PIXEL_FORMAT_I2:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_I2;
                    break;
                case E_MI_RGN_PIXEL_FORMAT_I4:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_I4;
                    break;
                case E_MI_RGN_PIXEL_FORMAT_I8:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_I8;
                    break;
                case E_MI_RGN_PIXEL_FORMAT_RGB565:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_RGB565;
                    break;
                case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
                    break;
                default:
                    eMhalFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
                    break;
            }
            pstModTypeCap->baSupportOsdFmt[i] = g_stMhalChipCapOps.fpIsSupportGopFmt(eMhalTargetType, eMhalFmt);
        }
        if (pstModTypeCap->u8OsdHwLayerCnt)
        {
            pstModTypeCap->bSupportOsd = TRUE;
            for (i = 0; i < E_MI_RGN_BLOCK_SIZE_MAX; i++)
            {
                if (!g_stMhalChipCapOps.fpIsSupportColorInvertBlockSize)
                {
                    break;
                }
                if (g_stMhalChipCapOps.fpIsSupportColorInvertBlockSize(eMhalTargetType, i))
                {
                    pstModTypeCap->baSupportColorInvertBlkSize[i] = TRUE;
                    pstModTypeCap->bSupportColorInvert = TRUE;
                }
            }
        }
    }
    if (g_stMhalChipCapOps.fpGetMffWinCnt)
    {
        u32GroupNum = g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType);
        if (g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_COVER) < u32GroupNum)
        {
            u32GroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
            pstModTypeCap->u8CoverHwLayerCnt = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, u32GroupId);
            if (pstModTypeCap->u8CoverHwLayerCnt)
            {
                pstModTypeCap->bSupportCover = TRUE;
            }
            if (g_stMhalChipCapOps.fpIsSupportMffMap(eMhalTargetType, u32GroupId))
            {
                pstModTypeCap->bSupportCoverPoly = TRUE;
            }
            if (g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32GroupId))
            {
                pstModTypeCap->bSupportSolidLine = TRUE;
                pstModTypeCap->u8SolidLineHwLayerCnt = pstModTypeCap->u8CoverHwLayerCnt;
            }
        }
        if (g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC) < u32GroupNum)
        {
            u32GroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC);
            pstModTypeCap->u8MosaicHwLayerCnt = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, u32GroupId);
            if (pstModTypeCap->u8MosaicHwLayerCnt)
            {
                pstModTypeCap->bSupportMosaic = TRUE;
                for (i = 0; i < E_MI_RGN_BLOCK_SIZE_MAX; i++)
                {
                    if (g_stMhalChipCapOps.fpIsSupportMffMosaicBlockSize(eMhalTargetType, i))
                    {
                        pstModTypeCap->baSupportMosaicBlkSize[i] = TRUE;
                    }
                }
                if (g_stMhalChipCapOps.fpIsSupportMffMap(eMhalTargetType, u32GroupId))
                {
                    pstModTypeCap->bSupportMosaicPoly = TRUE;
                }
            }
        }
        if (g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_FRAME) < u32GroupNum)
        {
            u32GroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
            pstModTypeCap->u8FrameHwLayerCnt = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, u32GroupId);
            if (pstModTypeCap->u8FrameHwLayerCnt)
            {
                pstModTypeCap->bSupportFrame = TRUE;
            }
            if (g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32GroupId))
            {
                pstModTypeCap->bSupportHollowLine = TRUE;
                pstModTypeCap->u8HollowLineHwLayerCnt = pstModTypeCap->u8FrameHwLayerCnt;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetCapability(mi_rgn_DrvCapability_t *pstCap)
{
    MI_BUG_ON(0xa4, pstCap == NULL);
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
    MI_S32 s32Ret;

    MI_BUG_ON(0xbe, pstChnPort == NULL);
    MI_BUG_ON(0xbf, pstScreenWin == NULL);
    CamOsMemset(pstScreenWin, 0, sizeof(MI_RGN_Size_t));
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0xc5, "Get ch port List fail.\n");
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
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_GetChnportTimeCnt(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_TimeCntFifo_t *pstEnqueue, mi_rgn_TimeCntFifo_t *pstDequeue)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0xe5, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    CamOsMemcpy(pstEnqueue, &pstChnPortListHead->stUpdateCnt, sizeof(mi_rgn_TimeCntFifo_t));
    CamOsMemcpy(pstDequeue, &pstChnPortListHead->stDoneCnt, sizeof(mi_rgn_TimeCntFifo_t));
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_BOOL _MI_RGN_DRV_WindowHasAnyRegion(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_U32 u32Cnt = 0;

    if (MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead))
    {
        DBG_EXIT_ERR(0xf6, "Get ch port List fail.\n");
        return FALSE;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo)
    {
        u32Cnt = MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData) | pstChnPortListHead->pstOsdInfo->u16FbUseCnt;
    }
    if (pstChnPortListHead->pstMffInfo)
    {
        if (pstChnPortListHead->pstMffInfo->pstCoverInfo)
        {
            u32Cnt |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstCoverInfo->stCoverList.pDevCntData);
            u32Cnt |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstCoverInfo->stMosaicList.pDevCntData);
        }
        if (pstChnPortListHead->pstMffInfo->pstFrameInfo)
        {
            u32Cnt |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstFrameInfo->stFrameList.pDevCntData);
        }
        if (pstChnPortListHead->pstMffInfo->pstLineInfo)
        {
            u32Cnt |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstLineInfo->stHollowLineList.pDevCntData);
            u32Cnt |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstMffInfo->pstLineInfo->stSolidLineList.pDevCntData);
        }
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return u32Cnt ? TRUE : FALSE;
}

static void _MI_RGN_DRV_BufSetColorKeyMask(MI_U32 u32ColorKeyMask)
{
    g_u32ColorKeyMask = u32ColorKeyMask;
}

static MI_S32 _MI_RGN_DRV_SetRecorderInfo(void *pReserved0, void *pReserved1, void *pRecorder, void *pRecorderInfo)
{
    if (!pRecorder || !pRecorderInfo)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetRecorderInfo(MI_U32 *pu32Recorder, MI_U32 *pu32RecorderInfo)
{
    *pu32Recorder = 0;
    *pu32RecorderInfo = 0;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_MaskChnPortRgn(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Type_e eType, MI_BOOL bMask)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x122, "Get ch port List fail.\n");
        return s32Ret;
    }
    if (eType >= E_MI_RGN_TYPE_MAX)
    {
        DBG_EXIT_ERR(0x127, "Illegal rgn type.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->abMaskRgn[eType] = bMask;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_WindowCreate(MI_RGN_WIN_HANDLER *pHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr, MI_RGN_Attr_t *pstRgnAttr, mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData;
    MI_S32 s32Ret;

    *pHandle = 0;
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x15f, "Get ch port List fail.\n");
        return s32Ret;
    }
    pstChnPortListData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_ChnPortListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstChnPortListData, sizeof(MI_RGN_COMBINE_ChnPortListData_t), E_MI_RGN_BUF_TYPE_MAX, 0x162);
    if (NULL == pstChnPortListData)
    {
        DBG_EXIT_ERR(0x163, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), 0x163);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT_FREE;
    }
    CamOsMemset(pstChnPortListData, 0, sizeof(MI_RGN_COMBINE_ChnPortListData_t));
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPort, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), sizeof(MI_RGN_ChnPort_t));
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    CamOsMemcpy(&pstChnPortListData->stRgnAttr, pstRgnAttr, sizeof(MI_RGN_Attr_t));
    if (pstRgnAttr->eType >= E_MI_RGN_TYPE_MAX)
    {
        DBG_EXIT_ERR(0x16e, "Type error.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT_FREE;
    }
    if (pstRgnAttr->eType == E_MI_RGN_TYPE_OSD)
    {
        MI_RGN_CHECK_POINTER_BUG(0x173, pstBufLhd);
        if (!g_stOsdOps.fpWindowCreate)
        {
            DBG_ERR(0x176, "OSD not enable\n");
            s32Ret = MI_ERR_RGN_NOT_SUPPORT;
            goto EXIT_FREE;
        }
        s32Ret = g_stOsdOps.fpWindowCreate(pstChnPortListHead, pstChnPortListData, pstBufLhd);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x17d, "OSD Create Windows error.\n");
            goto EXIT_FREE;
        }
    }
    else
    {
        if (!g_stMffOps.fpWindowCreate)
        {
            DBG_ERR(0x185, "MFF not enable\n");
            s32Ret = MI_ERR_RGN_NOT_SUPPORT;
            goto EXIT_FREE;
        }
        s32Ret = g_stMffOps.fpWindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x18c, "Drv MFF Create Windows error.\n");
            goto EXIT_FREE;
        }
    }
    *pHandle = (MI_RGN_WIN_HANDLER)pstChnPortListData;
    return MI_SUCCESS;

EXIT_FREE:
    *pHandle = 0;
    mi_rgn_MemFreeCnt((MI_U32)pstChnPortListData, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstChnPortListData);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_S32 s32Ret;

    MI_RGN_CHECK_POINTER_RET(0x1a1, pstChnPortListData, MI_ERR_RGN_NULL_PTR);
    if (pstChnPortListData->stFpOps.fpDestroy)
    {
        s32Ret = pstChnPortListData->stFpOps.fpDestroy(hHandle);
    }
    else
    {
        DBG_EXIT_ERR(0x1a9, "fpDestroy null\n");
        s32Ret = MI_ERR_RGN_NOT_SUPPORT;
    }
    mi_rgn_MemFreeCnt((MI_U32)pstChnPortListData, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstChnPortListData);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    DBG_ENTER(0x1b7, "");
    if (pstChnPortListData->stFpOps.fpSetAttr)
    {
        return pstChnPortListData->stFpOps.fpSetAttr(hHandle, pstChnAttr);
    }
    DBG_EXIT_ERR(0x1be, "fpSetAttr null\n");
    return MI_ERR_RGN_NOT_SUPPORT;
}

static MI_S32 _MI_RGN_DRV_WindowGetChnPort(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPort_t *pstChPort)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    MI_RGN_CHECK_POINTER_BUG(0x1ca, pstChnPortListData);
    MI_RGN_CHECK_POINTER_BUG(0x1cb, pstChPort);
    CamOsMemcpy(pstChPort, &pstChnPortListData->stAttachedChnPort, sizeof(MI_RGN_ChnPort_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowGetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    DBG_ENTER(0x1d6, "");
    CamOsMemcpy(pstChnAttr, &pstChnPortListData->stAttachedChnPortPara, sizeof(MI_RGN_ChnPortParam_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WinCalDebug(MI_RGN_ChnPort_t *pstChnPort, MI_U32 u32Mask, MI_BOOL bSetCnt, MI_U32 u32Cnt)
{
    DBG_WRN(0x1f4, "Please open flag MI_RGN_SUPPORT_DEBUG in source code!\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_NotifyVsync(MI_RGN_ChnPort_t *pstChnPort, void *pPrivateData, mi_rgn_fpVSync fpNotifyVsync)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x201, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->fpNotifyVsync = fpNotifyVsync;
    pstChnPortListHead->pVsyncCbPrivateData = pPrivateData;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_MiscUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    if (pstChnPortListHead->fpNotifyVsync)
    {
        pstChnPortListHead->fpNotifyVsync(pstChnPortListHead->pVsyncCbPrivateData);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowUpdate(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd = NULL;
    MI_BOOL bUpdateOsd = FALSE;
    CamOsTimespec_t stStartTime;
    CamOsTimespec_t stEndTime;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x226, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsGetMonotonicTime(&stStartTime);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->stPassBufManager.stBufManagerOps.fpEnqueueRefBuf(&pstChnPortListHead->stPassBufManager, pstCtx, &pstBufToRefCntLd))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(0x231, "Pass FIFO full");
        return s32Ret;
    }
    pstChnPortListHead->stScreenWin.u32Width = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width;
    pstChnPortListHead->stScreenWin.u32Height = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height;
    pstChnPortListHead->stWindowWin.u32Width = pstCmdInfo->stChnPortAttr.stWindowSize.u32Width;
    pstChnPortListHead->stWindowWin.u32Height = pstCmdInfo->stChnPortAttr.stWindowSize.u32Height;
    if (g_stMffOps.fpWindowUpdate)
    {
        g_stMffOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt);
    }
    if (g_stOsdOps.fpWindowUpdate)
    {
        g_stOsdOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt, &bUpdateOsd);
    }
    if (g_stCiOps.fpWindowUpdate)
    {
        g_stCiOps.fpWindowUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt, bUpdateOsd);
    }
    _MI_RGN_DRV_MiscUpdate(pstChnPortListHead, pstCmdInfo);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    CamOsGetMonotonicTime(&stEndTime);
    MI_RGN_TIME_CNT_UPDATE(&pstChnPortListHead->stUpdateCnt, stStartTime, stEndTime);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_BufDone(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd = NULL;
    void *pHalIns = NULL;
    CamOsTimespec_t stStartTime;
    CamOsTimespec_t stEndTime;
    MI_S32 s32DequeueRet;
    MI_S32 s32Ret;
    MI_U32 i;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x265, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsGetMonotonicTime(&stStartTime);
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
    s32DequeueRet = pstChnPortListHead->stPassBufManager.stBufManagerOps.fpDequeueRefBuf(&pstChnPortListHead->stPassBufManager, pstCtx, &pstBufToRefCntLd);
    if (g_stOsdOps.fpWindowDone)
    {
        g_stOsdOps.fpWindowDone(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, s32DequeueRet == MI_SUCCESS);
    }
    if (g_stMffOps.fpWindowDone)
    {
        g_stMffOps.fpWindowDone(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo);
    }
    if (g_stCiOps.fpWindowDone)
    {
        g_stCiOps.fpWindowDone(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo);
    }
    MI_RGN_COMBINE_QueueWork();
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    CamOsGetMonotonicTime(&stEndTime);
    MI_RGN_TIME_CNT_UPDATE(&pstChnPortListHead->stDoneCnt, stStartTime, stEndTime);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_EnterChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e eType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    void *pHalIns = NULL;
    MI_S32 s32Ret;
    MI_U32 i;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2a0, "Get ch port List fail.\n");
        return s32Ret;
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
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_LeaveChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e eType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    void *pHalIns = NULL;
    MI_S32 s32Ret;
    MI_U32 i;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2bf, "Get ch port List fail.\n");
        return s32Ret;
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
    return s32Ret;
}

static MI_U32 _MI_RGN_DRV_GetCmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    MHAL_RGN_TargetType_e eMhalTargetType;

    MI_RGN_CONVERT_TARGET_TYPE(eType, eMhalTargetType);
    return g_stMhalChipCapOps.fpGetMaxCmdqNum(eMhalTargetType) * 8;
}

static MI_S32 _MI_RGN_DRV_DoClearWqAndFrontBuffer(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    CamOsMutexLock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    if (g_stOsdOps.fpBufDeinit)
    {
        g_stOsdOps.fpBufDeinit(pstHashMapHead->stChnPortHeadData.pstOsdInfo);
    }
    if (g_stMffOps.fpBufDeinit)
    {
        g_stMffOps.fpBufDeinit(pstHashMapHead->stChnPortHeadData.pstMffInfo);
    }
    if (g_stCiOps.fpBufDeinit)
    {
        g_stCiOps.fpBufDeinit(pstHashMapHead->stChnPortHeadData.pstColorInvertInfo);
    }
    CamOsMutexUnlock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    return MI_SUCCESS;
}

static void _MI_RGN_DRV_DisableHalAll(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MHAL_RGN_TargetType_e eMhalTargetType;

    MI_RGN_CONVERT_MODULE_TARGET(0x2fa, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    if (g_stOsdOps.fpDisableHalAll)
    {
        g_stOsdOps.fpDisableHalAll(pstChnPortListHead->pstOsdInfo, pstCmdqInt);
    }
    if (g_stMffOps.fpDisableHalAll)
    {
        g_stMffOps.fpDisableHalAll(pstChnPortListHead->pstMffInfo, eMhalTargetType, pstCmdqInt);
    }
    if (g_stCiOps.fpDisableHalAll)
    {
        g_stCiOps.fpDisableHalAll(pstChnPortListHead->pstColorInvertInfo, pstCmdqInt);
    }
}

static MI_S32 _MI_RGN_DRV_PassDeinit(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x314, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, pstCmdqInt);
    if (g_stOsdOps.fpPassDeinit)
    {
        g_stOsdOps.fpPassDeinit(pstChnPortListHead->pstOsdInfo, pstCmdInfo);
    }
    if (g_stMffOps.fpPassDeinit)
    {
        g_stMffOps.fpPassDeinit(pstChnPortListHead->pstMffInfo, pstCmdInfo);
    }
    if (g_stCiOps.fpPassDeinit)
    {
        g_stCiOps.fpPassDeinit(pstChnPortListHead->pstColorInvertInfo, pstCmdInfo);
    }
    if (pstChnPortListHead->stUpdateCnt.u64Cnt != pstChnPortListHead->stDoneCnt.u64Cnt)
    {
        DBG_WRN(0x328, "[%d-%d-%d-%d-%d] enqueue and dequeue count don't match.\n", pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId,
                pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_DoClearHashmapNormal(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstHashMapHead->stChnPortHeadData.stPassBufManager.stBufManagerOps.fpCheckBufRefLdFree(&pstChnPortListHead->stPassBufManager))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_BUSY;
    }
    if (pstHashMapHead->stChnPort.eModId == E_MI_MODULE_ID_DISP)
    {
        _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, NULL);
    }
    MI_RGN_COMMON_ResetChnPortListHead(pstChnPortListHead);
    pstHashMapHead->stChnPortHeadData.stPassBufManager.stBufManagerOps.fpForceClearBuf(&pstChnPortListHead->stPassBufManager);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_DoClearHashmapTimeout(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstHashMapHead->stChnPort.eModId == E_MI_MODULE_ID_DISP)
    {
        _MI_RGN_DRV_DisableHalAll(pstChnPortListHead, NULL);
    }
    MI_RGN_COMMON_ResetChnPortListHead(pstChnPortListHead);
    pstHashMapHead->stChnPortHeadData.stPassBufManager.stBufManagerOps.fpForceClearBuf(&pstChnPortListHead->stPassBufManager);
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

    MI_BUG_ON(0x376, pstWm == NULL);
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
    CamOsMemset(&g_stOsdOps, 0, sizeof(MI_RGN_OSD_Ops_t));
    CamOsMemset(&g_stMffOps, 0, sizeof(MI_RGN_MFF_Ops_t));
    CamOsMemset(&g_stCiOps, 0, sizeof(MI_RGN_CI_Ops_t));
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
