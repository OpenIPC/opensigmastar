#include "mi_rgn_cover.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"

static MI_U32 _MI_RGN_COVER_ResetCoverInfo(void *pData)
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo = ((MI_RGN_COMMON_ChnPortHeadData_t *)pData)->pstMffInfo->pstCoverInfo;

    pstCoverInfo->bFlipCoverBuf = FALSE;
    if (!MI_RGN_DEV_MAX_CNT_GET(pstCoverInfo->stCoverList.pDevCntData))
    {
        return 0;
    }
    if (pstCoverInfo->stCoverList.u32PaletteNum)
    {
        CamOsMemset(pstCoverInfo->stCoverList.pPaletteEntry, 0, pstCoverInfo->stCoverList.u32PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
    }
    return MI_RGN_DEV_CNT_GET(pstCoverInfo->stCoverList.pDevCntData) | MI_RGN_DEV_POLY_CNT_GET(pstCoverInfo->stCoverList.pDevCntData);
}

static void _MI_RGN_COVER_DestroyCoverInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;

    MI_RGN_BUFQ_DestroyBufListHead(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo->pstBufLhd);
    CamOsMemRelease(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo);
    CamOsMemRelease(pstChnPortListHead->pstMffInfo->pstCoverInfo);
    pstChnPortListHead->pstMffInfo->pstCoverInfo = NULL;
}

static MI_S32 _MI_RGN_COVER_CreateCoverInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32CoverGroupId;
    MI_U32 u32MosaicGroupId;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    MI_RGN_CONVERT_MODULE_TARGET(0x70, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    u32CoverGroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
    u32MosaicGroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC);
    if (pstChnPortListHead->pstMffInfo->u32HalMffGroupNum <= u32CoverGroupId && pstChnPortListHead->pstMffInfo->u32HalMffGroupNum <= u32MosaicGroupId)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstCoverInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffCoverInfo_t));
    if (!pstChnPortListHead->pstMffInfo->pstCoverInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstCoverInfo, 0, sizeof(MI_RGN_COMMON_MffCoverInfo_t));
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstCoverInfo->stCoverChnPortSwBufInfo.eState = E_MI_RGN_STATE_HW_MODE;
    pstCoverInfo->stCoverChnPortSwBufInfo.u8Num = 1;
    pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    if (!pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo)
    {
        goto EXIT_FREE;
    }
    CamOsMemset(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo, 0, sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo->pstBufLhd = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_COVER_MAP, 1, 0xffff);
    if (!pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo->pstBufLhd)
    {
        goto EXIT_FREE;
    }
    if (u32CoverGroupId < pstChnPortListHead->pstMffInfo->u32HalMffGroupNum)
    {
        pstCoverInfo->stCoverList.u32DevGroupId = u32CoverGroupId;
        pstCoverInfo->stCoverList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u32CoverGroupId];
        pstCoverInfo->bFlipCoverBuf = FALSE;
        pstCoverInfo->eMhalCoverMapBlkSize = E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_1;
        if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32CoverGroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
        {
            pstCoverInfo->stCoverList.u32PaletteNum = g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, u32CoverGroupId);
            pstCoverInfo->stCoverList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u32CoverGroupId];
        }
    }
    CAM_OS_INIT_LIST_HEAD(&pstCoverInfo->stCoverList.stChnPortList);
    CAM_OS_INIT_LIST_HEAD(&pstCoverInfo->stMosaicList.stChnPortList);
    pstCoverInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpReset = _MI_RGN_COVER_ResetCoverInfo;
    pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpDestroy = _MI_RGN_COVER_DestroyCoverInfo;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;

EXIT_FREE:
    CamOsMemRelease(pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo);
    CamOsMemRelease(pstCoverInfo);
    pstChnPortListHead->pstMffInfo->pstCoverInfo = NULL;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_COVER_CalMffCoverWin(MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo, MI_RGN_HAL_MffWinInfo_t *pstWinInfo, MI_RGN_CoverChnPortParam_t *pstCoverChnPort, MI_U32 u32GroupId, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_Rect_t stSrcRect = {0};
    MI_RGN_Rect_t stDstRect = {0};
    MHAL_RGN_TargetType_e eMhalTargetType;
    MHAL_RGN_MffBlockSize_e eMhalBlkSize;
    MI_U32 u32HAlign;
    MI_U32 u32VAlign;

    if (pstCoverChnPort->eAreaType == E_MI_RGN_AREA_TYPE_RECT)
    {
        CamOsMemcpy(&stSrcRect, &pstCoverChnPort->stRect, sizeof(MI_RGN_Rect_t));
    }
    else
    {
        MI_S32 s32MinX, s32MinY, s32MaxX, s32MaxY;
        MI_U8 i;

        if (!pstCoverInfo->stCoverMapInfo.phyAddr)
        {
            return MI_ERR_RGN_NOTREADY;
        }
        s32MinX = pstCoverChnPort->stPoly.astCoord[0].u32X;
        s32MinY = pstCoverChnPort->stPoly.astCoord[0].u32Y;
        s32MaxX = s32MinX;
        s32MaxY = s32MinY;
        for (i = 1; i < pstCoverChnPort->stPoly.u8VertexNum; i++)
        {
            s32MinX = MI_RGN_MIN(s32MinX, (MI_S32)pstCoverChnPort->stPoly.astCoord[i].u32X);
            s32MinY = MI_RGN_MIN(s32MinY, (MI_S32)pstCoverChnPort->stPoly.astCoord[i].u32Y);
            s32MaxX = MI_RGN_MAX(s32MaxX, (MI_S32)pstCoverChnPort->stPoly.astCoord[i].u32X);
            s32MaxY = MI_RGN_MAX(s32MaxY, (MI_S32)pstCoverChnPort->stPoly.astCoord[i].u32Y);
        }
        stSrcRect.s32X = s32MinX;
        stSrcRect.s32Y = s32MinY;
        stSrcRect.u32Width = s32MaxX + 1 - s32MinX;
        stSrcRect.u32Height = s32MaxY + 1 - s32MinY;
    }
    if (pstCoverChnPort->eMode == E_MI_RGN_COVER_MODE_MOSAIC)
    {
        MI_RGN_CONVERT_MODULE_TARGET(0x102, &pstCmdInfo->stChnPort, eMhalTargetType);
        MI_RGN_CONVERT_BLOCK_SIZE(0x102, pstCoverChnPort->stMosaicAttr.eBlkSize, eMhalBlkSize);
        u32HAlign = g_stMhalChipCapOps.fpGetMffHAlign(eMhalTargetType, u32GroupId, eMhalBlkSize);
        u32VAlign = g_stMhalChipCapOps.fpGetMffVAlign(eMhalTargetType, u32GroupId, eMhalBlkSize);
    }
    else
    {
        MI_RGN_CONVERT_MODULE_TARGET(0x110, &pstCmdInfo->stChnPort, eMhalTargetType);
        MI_RGN_CONVERT_BLOCK_SIZE(0x110, pstCoverInfo->eCoverCommonBlkSize, eMhalBlkSize);
        u32HAlign = g_stMhalChipCapOps.fpGetMffHAlign(eMhalTargetType, u32GroupId, eMhalBlkSize);
        u32VAlign = g_stMhalChipCapOps.fpGetMffVAlign(eMhalTargetType, u32GroupId, eMhalBlkSize);
    }
    MI_RGN_SCALE_RECT(&stDstRect, &stSrcRect, &pstCmdInfo->stChnPortAttr.stWindowSize, u32HAlign, u32VAlign);
    MI_RGN_CLIP_RECT(&stDstRect, &pstCmdInfo->stChnPortAttr.stWindowSize);
    if (!stDstRect.u32Width || !stDstRect.u32Height)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstWinInfo->eAreaType = E_MHAL_RGN_AREA_TYPE_RECT;
    CamOsMemcpy(&pstWinInfo->stRect, &stDstRect, sizeof(MI_RGN_Rect_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COVER_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstOldList;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstNewList;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x26a, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstNewList = &pstCoverInfo->stCoverList;
    pstOldList =
        pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR ? &pstCoverInfo->stCoverList : &pstCoverInfo->stMosaicList;
    if (pstChnAttr->stCoverChnPort.eAreaType != E_MI_RGN_AREA_TYPE_RECT)
    {
        DBG_ERR(0x296, "Illegal area type.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        if (pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_MOSAIC)
        {
            MI_RGN_DEV_CNT_DEC(pstOldList->pDevCntData);
            if (MI_RGN_DEV_CNT_IS_FULL(pstNewList->pDevCntData))
            {
                MI_RGN_DEV_CNT_INC(pstOldList->pDevCntData);
                DBG_EXIT_ERR(0x2a9, "Cover color mode is full.\n");
                s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            MI_RGN_DEV_CNT_INC(pstOldList->pDevCntData);
            if (MI_RGN_HAL_IncColorRef(pstNewList->pPaletteEntry, pstNewList->u32PaletteNum, pstChnAttr->stCoverChnPort.stColorAttr.u32Color))
            {
                DBG_ERR(0x2b1, "Cover color is full\n");
                s32Ret = MI_ERR_RGN_NOTREADY;
                goto EXIT;
            }
        }
        else if (pstChnAttr->stCoverChnPort.stColorAttr.u32Color != pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color)
        {
            MI_RGN_HAL_DecColorRef(pstOldList->pPaletteEntry, pstOldList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
            if (MI_RGN_HAL_IncColorRef(pstNewList->pPaletteEntry, pstNewList->u32PaletteNum, pstChnAttr->stCoverChnPort.stColorAttr.u32Color))
            {
                DBG_ERR(0x2c2, "Color is full\n");
                MI_RGN_HAL_IncColorRef(pstOldList->pPaletteEntry, pstOldList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
                s32Ret = MI_ERR_RGN_NOTREADY;
                goto EXIT;
            }
        }
    }
    else
    {
        DBG_ERR(0x2ed, "Illegal cover mode.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    MI_RGN_DEV_CNT_DEC(pstOldList->pDevCntData);
    MI_RGN_DEV_CNT_INC(pstNewList->pDevCntData);
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstNewList->stChnPortList, pstPos);

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_COVER_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstList;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x347, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        pstList = &pstChnPortListHead->pstMffInfo->pstCoverInfo->stCoverList;
        MI_RGN_HAL_DecColorRef(pstList->pPaletteEntry, pstList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stCoverChnPort.stColorAttr.u32Color);
    }
    else
    {
        pstList = &pstChnPortListHead->pstMffInfo->pstCoverInfo->stMosaicList;
    }
    MI_RGN_DEV_CNT_DEC(pstList->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_COVER_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstList;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_COVER_CreateCoverInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x38e, "Unsupport COVER.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstCoverInfo = pstChnPortListHead->pstMffInfo->pstCoverInfo;
    pstList = pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR ? &pstCoverInfo->stCoverList : &pstCoverInfo->stMosaicList;
    if (pstChnAttr->stCoverChnPort.eAreaType != E_MI_RGN_AREA_TYPE_RECT)
    {
        DBG_ERR(0x3b6, "Illegal area type.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32Ret;
    }
    if (MI_RGN_DEV_CNT_IS_FULL(pstList->pDevCntData))
    {
        DBG_EXIT_ERR(0x3be, "Cover is full.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32Ret;
    }
    if (pstChnAttr->stCoverChnPort.eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        s32Ret = MI_RGN_HAL_IncColorRef(pstList->pPaletteEntry, pstList->u32PaletteNum, pstChnAttr->stCoverChnPort.stColorAttr.u32Color);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x3cb, "Cover color is full.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
            CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
            return s32Ret;
        }
    }
    else
    {
        DBG_ERR(0x3e2, "Illegal cover mode.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32Ret;
    }
    MI_RGN_DEV_CNT_INC(pstList->pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstList->stChnPortList, pstPos);
    pstChnPortListData->stFpOps.fpSetAttr = _MI_RGN_COVER_WindowSetAttr;
    pstChnPortListData->stFpOps.fpDestroy = _MI_RGN_COVER_WindowDestroy;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_COVER_BitMapUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_COVER_BitMapDone(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_COVER_HalConfigCover(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U32 u32GroupId, MI_U32 u32WinId, MI_RGN_CoverChnPortParam_t *pstCommonCoverPara, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo = pstMffInfo->pstCoverInfo;
    MI_RGN_CoverChnPortParam_t *pstWinCoverPara = &pstChnPortListData->stAttachedChnPortPara.stCoverChnPort;
    MI_RGN_CoverChnPortParam_t *pstCoverPara = pstCommonCoverPara ? pstCommonCoverPara : pstWinCoverPara;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_RGN_HAL_MffWinInfo_t stWinInfo = {0};

    MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
    if (_MI_RGN_COVER_CalMffCoverWin(pstCoverInfo, &stWinInfo, pstWinCoverPara, u32GroupId, pstCmdInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstCoverPara->eMode != E_MI_RGN_COVER_MODE_COLOR)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        stWinInfo.u8ColorIdx = MI_RGN_HAL_GetColorIndex(pstCoverInfo->stCoverList.pPaletteEntry, pstCoverInfo->stCoverList.u32PaletteNum, pstCoverPara->stColorAttr.u32Color);
    }
    else
    {
        stWinInfo.u32Color = pstCoverPara->stColorAttr.u32Color;
    }
    MI_RGN_HAL_ConfigMffCoverWin(u32WinId, eMhalTargetType, u32GroupId, &stWinInfo, pstMffInfo->pMffHalIns);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COVER_BufDeinit(MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo)
{
    MI_U8 i;

    if (!pstCoverInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    MI_RGN_STATE_CHECKOUT(0x486, pstCoverInfo->stCoverChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    pstCoverInfo->stCoverChnPortSwBufInfo.u32RewindCnt = 0;
    for (i = 0; i < pstCoverInfo->stCoverChnPortSwBufInfo.u8Num; i++)
    {
        MI_RGN_COMBINE_SwBufInfo_t *pastSwBufInfo = pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo;

        pastSwBufInfo[i].pstBufLhd->stBufListOps.fpDestroyUnusedBuf(pastSwBufInfo[i].pstBufLhd);
        pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.bShow = FALSE;
        pstCoverInfo->stCoverChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.bUpdate = FALSE;
    }
    CamOsMemset(&pstCoverInfo->stCoverMapInfo, 0, sizeof(mi_rgn_BufInfo_t));
    return MI_SUCCESS;
}
