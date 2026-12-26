#include "mi_rgn_cover.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"
#include "rgn_macros.h"

static MI_S32 _MI_RGN_COVER_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr);
static MI_S32 _MI_RGN_COVER_WindowDestroy(MI_RGN_WIN_HANDLER hHandle);
static MI_U32 _MI_RGN_COVER_ResetCoverInfo(void *pData);
static void _MI_RGN_COVER_DestroyCoverInfo(void *pData);

static MI_RGN_COMBINE_ChnPortManger_t g_stCoverChnPortManager = {
    .fpSetAttr = _MI_RGN_COVER_WindowSetAttr,
    .fpDestroy = _MI_RGN_COVER_WindowDestroy,
};
static MI_RGN_COMMON_ChnPortInfoOps_t g_stCoverChnPortInfoOps = {
    .fpReset = _MI_RGN_COVER_ResetCoverInfo,
    .fpDestroy = _MI_RGN_COVER_DestroyCoverInfo,
};

static MI_U32 _MI_RGN_COVER_ResetCoverInfo(void *pData)
{
    MI_U32 u32Val = 0;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;

        pstCoverInfo->bFlipCoverBuf = FALSE;
        if (MI_RGN_DEV_MAX_CNT_GET(pstCoverInfo->stCoverList.pDevCntData))
        {
            if (pstCoverInfo->stCoverList.u16PaletteNum)
            {
                CamOsMemset(pstCoverInfo->stCoverList.pPaletteEntry, 0, pstCoverInfo->stCoverList.u16PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
            }
            u32Val |= MI_RGN_DEV_CNT_GET(pstCoverInfo->stCoverList.pDevCntData);
            u32Val |= MI_RGN_DEV_POLY_CNT_GET(pstCoverInfo->stCoverList.pDevCntData);
        }
    }
    return u32Val;
}

static void _MI_RGN_COVER_DestroyCoverInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;

        if (pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo)
        {
            MI_RGN_BUFQ_DestroyBufListHead(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo->pstBufLhd);
            CamOsMemRelease(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo);
        }
        CamOsMemRelease(pstChnPortListHead->pstMffInfo->pstCoverInfo);
        pstChnPortListHead->pstMffInfo->pstCoverInfo = NULL;
    }
}

static MI_S32 _MI_RGN_COVER_CreateCoverInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U8 u8CoverGroupId;
    MI_U8 u8MosaicGroupId;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;

    if (pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        return MI_SUCCESS;
    }
    u8CoverGroupId = pstChnPortListHead->stModCap.au8MffGroupId[E_MHAL_RGN_MFF_TYPE_COVER];
    u8MosaicGroupId = pstChnPortListHead->stModCap.au8MffGroupId[E_MHAL_RGN_MFF_TYPE_MOSAIC];
    if (u8CoverGroupId >= pstChnPortListHead->stModCap.u8MffGroupNum && u8MosaicGroupId >= pstChnPortListHead->stModCap.u8MffGroupNum)
    {
        DBG_EXIT_ERR(110, "The channel does not support COVER.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstCoverInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffCoverInfo_t));
    if (!pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstCoverInfo, 0, sizeof(MI_RGN_COMMON_MffCoverInfo_t));
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstCoverInfo->stCoverChnPortSwBufInfo.eState = E_MI_RGN_STATE_HW_MODE;
    pstCoverInfo->stCoverChnPortSwBufInfo.pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    if (pstChnPortListHead->stModCap.bSupportCover)
    {
        pstCoverInfo->stCoverList.u8DevGroupId = u8CoverGroupId;
        pstCoverInfo->stCoverList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u8CoverGroupId];
        pstCoverInfo->bFlipCoverBuf = FALSE;
        pstCoverInfo->eMhalCoverMapBlkSize = E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_1;
        pstCoverInfo->stCoverList.u16PaletteNum = pstChnPortListHead->pstMffInfo->au16HalMffPaletteNum[u8CoverGroupId];
        if (pstCoverInfo->stCoverList.u16PaletteNum)
        {
            pstCoverInfo->stCoverList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u8CoverGroupId];
        }
        pstCoverInfo->stCoverList.pstConfigListHead = &pstChnPortListHead->pstMffInfo->astConfigListHead[u8CoverGroupId];
    }
    CAM_OS_INIT_LIST_HEAD(&pstCoverInfo->stCoverList.stChnPortList);
    CAM_OS_INIT_LIST_HEAD(&pstCoverInfo->stMosaicList.stChnPortList);
    pstCoverInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->pstCoverInfo->pstOps = &g_stCoverChnPortInfoOps;
    return MI_SUCCESS;

NO_MEM:
    if (pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        CamOsMemRelease(pstChnPortListHead->pstMffInfo->pstCoverInfo);
        pstChnPortListHead->pstMffInfo->pstCoverInfo = NULL;
    }
    DBG_ERR(191, "Out-of-memory\n");
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_COVER_CalMffCoverWin(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MHAL_RGN_MffWindowConfig_t *pstWinInfo, MI_RGN_CoverChnPortParam_t *pstCoverChnPort, MI_U32 u8GroupId, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_Rect_t stRectPos = {0};
    MI_RGN_Rect_t stRectAbs = {0};
    MI_RGN_BlockSize_e eBlkSize = pstMffInfo->pstCoverInfo->eCoverCommonBlkSize;

    if (pstCoverChnPort->eAreaType == E_MI_RGN_AREA_TYPE_RECT)
    {
        CamOsMemcpy(&stRectPos, &pstCoverChnPort->stRect, sizeof(MI_RGN_Rect_t));
    }
    else
    {
        MI_U8 i;
        MI_S32 xmin;
        MI_S32 ymin;
        MI_S32 xmax;
        MI_S32 ymax;

        if (!pstMffInfo->pstCoverInfo || !pstMffInfo->pstCoverInfo->stCoverMapInfo.phyAddr)
        {
            return MI_ERR_RGN_NOTREADY;
        }
        xmin = pstCoverChnPort->stPoly.astCoord[0].s32X;
        ymin = pstCoverChnPort->stPoly.astCoord[0].s32Y;
        xmax = xmin;
        ymax = ymin;
        for (i = 1; i < pstCoverChnPort->stPoly.u8VertexNum; i++)
        {
            xmin = MI_RGN_MIN(xmin, pstCoverChnPort->stPoly.astCoord[i].s32X);
            ymin = MI_RGN_MIN(ymin, pstCoverChnPort->stPoly.astCoord[i].s32Y);
            xmax = MI_RGN_MAX(xmax, pstCoverChnPort->stPoly.astCoord[i].s32X);
            ymax = MI_RGN_MAX(ymax, pstCoverChnPort->stPoly.astCoord[i].s32Y);
        }
        stRectPos.s32X = xmin;
        stRectPos.s32Y = ymin;
        stRectPos.u32Width = xmax + 1 - xmin;
        stRectPos.u32Height = ymax + 1 - ymin;
    }
    if (pstCoverChnPort->eMode == E_MI_RGN_COVER_MODE_MOSAIC)
    {
        eBlkSize = pstCoverChnPort->stMosaicAttr.eBlkSize;
    }
    MI_RGN_SCALE_RECT(&stRectAbs, &stRectPos, &pstCmdInfo->stChnPortAttr.stWindowSize, pstMffInfo->au8HAlign[u8GroupId][eBlkSize], pstMffInfo->au8VAlign[u8GroupId][eBlkSize]);
    MI_RGN_CLIP_RECT(&stRectAbs, &pstCmdInfo->stChnPortAttr.stWindowSize);
    if (!stRectAbs.u32Width || !stRectAbs.u32Height)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstWinInfo->stRect.u32X = stRectAbs.s32X;
    pstWinInfo->stRect.u32Y = stRectAbs.s32Y;
    pstWinInfo->stRect.u32Width = stRectAbs.u32Width;
    pstWinInfo->stRect.u32Height = stRectAbs.u32Height;
    pstWinInfo->eAreaType = E_MHAL_RGN_AREA_TYPE_RECT;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COVER_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstOldAttachHead;
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstAttachHead = &pstCoverInfo->stCoverList;
    if (pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        pstOldAttachHead = &pstCoverInfo->stCoverList;
    }
    else
    {
        pstOldAttachHead = &pstCoverInfo->stMosaicList;
    }
    if (pstChnAttr->stCoverChnPort.eAreaType != E_MI_RGN_AREA_TYPE_RECT)
    {
        DBG_ERR(646, "Illegal area type.\n");
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    if (pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        if (pstChnAttr->stCoverChnPort.stColorAttr.u32Color != pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color)
        {
            MI_RGN_HAL_DecColorRef(pstOldAttachHead->pPaletteEntry, pstOldAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
            if (MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stCoverChnPort.stColorAttr.u32Color))
            {
                DBG_ERR(691, "COVER colors are full\n");
                MI_RGN_HAL_IncColorRef(pstOldAttachHead->pPaletteEntry, pstOldAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
                s32ErrorCode = MI_ERR_RGN_NOTREADY;
                goto ERROR_CODE;
            }
        }
    }
    else
    {
        DBG_ERR(731, "Illegal cover mode.\n");
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    MI_RGN_DEV_CNT_DEC(pstOldAttachHead->pDevCntData);
    MI_RGN_DEV_CNT_INC(pstAttachHead->pDevCntData);
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    s32ErrorCode = MI_SUCCESS;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_COVER_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    if (pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        pstAttachHead = &pstCoverInfo->stCoverList;
        MI_RGN_HAL_DecColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
    }
    else
    {
        pstAttachHead = &pstCoverInfo->stMosaicList;
    }
    MI_RGN_DEV_CNT_DEC(pstAttachHead->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_COVER_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_COVER_CreateCoverInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstAttachHead = pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR ? &pstCoverInfo->stCoverList : &pstCoverInfo->stMosaicList;
    if (pstChnAttr->stCoverChnPort.eAreaType != E_MI_RGN_AREA_TYPE_RECT)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_ERR(935, "Illegal area type.\n");
        goto ERROR_CODE;
    }
    if (MI_RGN_DEV_CNT_GET(pstAttachHead->pDevCntData) == MI_RGN_DEV_MAX_CNT_GET(pstAttachHead->pDevCntData))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(943, "Number of COVER is full.\n");
        goto ERROR_CODE;
    }
    if (pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        s32ErrorCode = MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stCoverChnPort.stColorAttr.u32Color);
        if (s32ErrorCode)
        {
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            DBG_EXIT_ERR(955, "Cover colors are full\n");
            goto ERROR_CODE;
        }
    }
    else
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_ERR(974, "Illegal cover mode.\n");
        goto ERROR_CODE;
    }
    MI_RGN_DEV_CNT_INC(pstAttachHead->pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    pstChnPortListData->pstFpOps = &g_stCoverChnPortManager;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_COVER_BitMapUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_COVER_HalConfigCover(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U8 u8GroupId, MI_U16 u16WinId, MI_RGN_CoverChnPortParam_t *pstCommonCoverPara, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MHAL_RGN_MffWindowConfig_t stMffWinInfo = {0};
    MI_RGN_CoverChnPortParam_t *pstTargetPara = pstCommonCoverPara ? pstCommonCoverPara : &pstChnPortListData->stAttachedChnPortPara.stCoverChnPort;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;

    if (!pstMffInfo)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    pstCoverInfo = pstMffInfo->pstCoverInfo;
    stMffWinInfo.bEn = TRUE;
    stMffWinInfo.u16WinId = u16WinId;
    stMffWinInfo.u8GroupId = u8GroupId;
    if (_MI_RGN_COVER_CalMffCoverWin(pstMffInfo, &stMffWinInfo, &pstChnPortListData->stAttachedChnPortPara.stCoverChnPort, u8GroupId, pstCmdInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstTargetPara->eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        if (pstMffInfo->pstCoverInfo->stCoverList.pPaletteEntry)
        {
            stMffWinInfo.u8PaletteIdx = MI_RGN_HAL_GetColorIndex(pstCoverInfo->stCoverList.pPaletteEntry, pstCoverInfo->stCoverList.u16PaletteNum, pstTargetPara->stColorAttr.u32Color);
            stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
        }
        else
        {
            stMffWinInfo.u32Color = pstTargetPara->stColorAttr.u32Color;
            stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_YUV;
        }
        stMffWinInfo.eMffType = E_MHAL_RGN_MFF_TYPE_COVER;
    }
    else
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_HAL_ConfigMffWin(&stMffWinInfo, pstMffInfo->pMffHalIns);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COVER_BufDeinit(MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo)
{
    if (!pstCoverInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    MI_RGN_STATE_CHECKOUT(1114, pstCoverInfo->stCoverChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    pstCoverInfo->stCoverChnPortSwBufInfo.u32RewindCnt = 0;
    CamOsMemset(&pstCoverInfo->stCoverMapInfo, 0, sizeof(mi_rgn_BufInfo_t));
    return MI_SUCCESS;
}
