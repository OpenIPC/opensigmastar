#include "mi_rgn_frame.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "sys/mi_sys_internal.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"

static MI_S32 _MI_RGN_FRAME_CheckFrameAttachPara(MI_RGN_ChnPort_t *pstChnPort, MI_U8 u8Thickness)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32MaxBorderSize;

    MI_RGN_CONVERT_MODULE_TARGET(43, pstChnPort, eMhalTargetType);
    u32MaxBorderSize = g_stMhalChipCapOps.fpGetMffFrameMaxBorderSize(eMhalTargetType);
    if (!u8Thickness || u32MaxBorderSize < u8Thickness)
    {
        DBG_ERR(47, "Frame thickness must > 0 && <= %d, current setting:%d\n", u32MaxBorderSize, u8Thickness);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_RGN_FRAME_ResetFrameInfo(void *pData)
{
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo = ((MI_RGN_COMMON_ChnPortHeadData_t *)pData)->pstMffInfo->pstFrameInfo;

    if (pstFrameInfo->stFrameList.u32PaletteNum)
    {
        CamOsMemset(pstFrameInfo->stFrameList.pPaletteEntry, 0, pstFrameInfo->stFrameList.u32PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
    }
    return MI_RGN_DEV_CNT_GET(pstFrameInfo->stFrameList.pDevCntData) | MI_RGN_DEV_POLY_CNT_GET(pstFrameInfo->stFrameList.pDevCntData);
}

static void _MI_RGN_FRAME_DestroyFrameInfo(void *pData)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = ((MI_RGN_COMMON_ChnPortHeadData_t *)pData)->pstMffInfo;

    CamOsMemRelease(pstMffInfo->pstFrameInfo);
    pstMffInfo->pstFrameInfo = NULL;
}

static MI_S32 _MI_RGN_FRAME_CreateFrameInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32GroupId;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstMffInfo->pstFrameInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    MI_RGN_CONVERT_MODULE_TARGET(95, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    u32GroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
    if (pstChnPortListHead->pstMffInfo->u32HalMffGroupNum <= u32GroupId)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstFrameInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffFrameInfo_t));
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstFrameInfo, 0, sizeof(MI_RGN_COMMON_MffFrameInfo_t));
    pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;
    pstFrameInfo->stFrameList.u32DevGroupId = u32GroupId;
    pstFrameInfo->stFrameList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u32GroupId];
    if (u32GroupId < pstChnPortListHead->pstMffInfo->u32HalMffGroupNum
        && g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        pstFrameInfo->stFrameList.u32PaletteNum = g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, u32GroupId);
        pstFrameInfo->stFrameList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u32GroupId];
    }
    CAM_OS_INIT_LIST_HEAD(&pstFrameInfo->stFrameList.stChnPortList);
    pstFrameInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpReset = _MI_RGN_FRAME_ResetFrameInfo;
    pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpDestroy = _MI_RGN_FRAME_DestroyFrameInfo;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_FRAME_CalMffFrameWin(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_RGN_HAL_MffWinInfo_t *pstWinInfo, MI_RGN_FrameChnPortParam_t *pstFrameChnPort, MI_U32 u32GroupId, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_Rect_t stSrcRect = {0};
    MI_RGN_Rect_t stDstRect = {0};
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32HAlign;
    MI_U32 u32VAlign;

    CamOsMemcpy(&stSrcRect, &pstFrameChnPort->stRect, sizeof(MI_RGN_Rect_t));
    MI_RGN_CONVERT_MODULE_TARGET(138, &pstCmdInfo->stChnPort, eMhalTargetType);
    u32HAlign = g_stMhalChipCapOps.fpGetMffHAlign(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_BLOCK_SIZE_4);
    u32VAlign = g_stMhalChipCapOps.fpGetMffVAlign(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_BLOCK_SIZE_4);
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

static MI_S32 _MI_RGN_FRAME_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(169, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;
    s32Ret = _MI_RGN_FRAME_CheckFrameAttachPara(&pstChnPortListData->stAttachedChnPort, pstChnAttr->stFrameChnPort.u8Thickness);
    if (s32Ret)
    {
        goto EXIT;
    }
    if (pstChnAttr->stFrameChnPort.u32Color != pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color)
    {
        MI_RGN_HAL_DecColorRef(pstFrameInfo->stFrameList.pPaletteEntry, pstFrameInfo->stFrameList.u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
        if (MI_RGN_HAL_IncColorRef(pstFrameInfo->stFrameList.pPaletteEntry, pstFrameInfo->stFrameList.u32PaletteNum, pstChnAttr->stFrameChnPort.u32Color))
        {
            DBG_ERR(194, "Frame color is full\n");
            MI_RGN_HAL_IncColorRef(pstFrameInfo->stFrameList.pPaletteEntry, pstFrameInfo->stFrameList.u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
            s32Ret = MI_ERR_RGN_NOTREADY;
            goto EXIT;
        }
    }
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstFrameInfo->stFrameList.stChnPortList, pstPos);

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_FRAME_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(226, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;
    MI_RGN_HAL_DecColorRef(pstFrameInfo->stFrameList.pPaletteEntry, pstFrameInfo->stFrameList.u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
    MI_RGN_DEV_CNT_DEC(pstFrameInfo->stFrameList.pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_FRAME_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_FRAME_CreateFrameInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(254, "Unsupport FRAME.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;
    if (MI_RGN_DEV_CNT_IS_FULL(pstFrameInfo->stFrameList.pDevCntData))
    {
        DBG_EXIT_ERR(270, "Frame is full.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (_MI_RGN_FRAME_CheckFrameAttachPara(&pstChnPortListData->stAttachedChnPort, pstChnAttr->stFrameChnPort.u8Thickness))
    {
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    s32Ret = MI_RGN_HAL_IncColorRef(pstFrameInfo->stFrameList.pPaletteEntry, pstFrameInfo->stFrameList.u32PaletteNum, pstChnAttr->stFrameChnPort.u32Color);
    if (s32Ret)
    {
        DBG_EXIT_ERR(285, "Frame color is full.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    MI_RGN_DEV_CNT_INC(pstFrameInfo->stFrameList.pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstFrameInfo->stFrameList.stChnPortList, pstPos);
    pstChnPortListData->stFpOps.fpSetAttr = _MI_RGN_FRAME_WindowSetAttr;
    pstChnPortListData->stFpOps.fpDestroy = _MI_RGN_FRAME_WindowDestroy;

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_FRAME_HalConfigFrame(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U32 u32GroupId, MI_U32 u32WinId, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_FrameChnPortParam_t *pstFramePara = &pstChnPortListData->stAttachedChnPortPara.stFrameChnPort;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_RGN_HAL_MffWinInfo_t stWinInfo = {0};

    MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
    if (_MI_RGN_FRAME_CalMffFrameWin(pstMffInfo, &stWinInfo, pstFramePara, u32GroupId, pstCmdInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        stWinInfo.u8ColorIdx =
            MI_RGN_HAL_GetColorIndex(pstMffInfo->pstFrameInfo->stFrameList.pPaletteEntry, pstMffInfo->pstFrameInfo->stFrameList.u32PaletteNum, pstFramePara->u32Color);
    }
    else
    {
        stWinInfo.u32Color = pstFramePara->u32Color;
    }
    stWinInfo.u32Thickness = pstFramePara->u8Thickness;
    MI_RGN_HAL_ConfigMffFrameWin(u32WinId, eMhalTargetType, u32GroupId, &stWinInfo, pstMffInfo->pMffHalIns);
    return MI_SUCCESS;
}
