#include "mi_rgn_line.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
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

static MI_U32 _MI_RGN_LINE_ResetLineInfo(void *pData)
{
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo = ((MI_RGN_COMMON_ChnPortHeadData_t *)pData)->pstMffInfo->pstLineInfo;

    if (pstLineInfo->stSolidLineList.u32PaletteNum)
    {
        CamOsMemset(pstLineInfo->stSolidLineList.pPaletteEntry, 0, pstLineInfo->stSolidLineList.u32PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
    }
    if (pstLineInfo->stHollowLineList.u32PaletteNum)
    {
        CamOsMemset(pstLineInfo->stHollowLineList.pPaletteEntry, 0, pstLineInfo->stHollowLineList.u32PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
    }
    return MI_RGN_DEV_CNT_GET(pstLineInfo->stSolidLineList.pDevCntData) | MI_RGN_DEV_CNT_GET(pstLineInfo->stHollowLineList.pDevCntData);
}

static void _MI_RGN_LINE_DestroyLineInfo(void *pData)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = ((MI_RGN_COMMON_ChnPortHeadData_t *)pData)->pstMffInfo;

    CamOsMemRelease(pstMffInfo->pstLineInfo);
    pstMffInfo->pstLineInfo = NULL;
}

static MI_S32 _MI_RGN_LINE_CreateLineInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32SolidGroupId;
    MI_U32 u32HollowGroupId;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    MI_RGN_CONVERT_MODULE_TARGET(0x58, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    u32SolidGroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
    u32HollowGroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
    if ((pstChnPortListHead->pstMffInfo->u32HalMffGroupNum <= u32SolidGroupId && pstChnPortListHead->pstMffInfo->u32HalMffGroupNum <= u32HollowGroupId)
        || (!g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32SolidGroupId)
            && !g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32HollowGroupId)))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstLineInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffLineInfo_t));
    if (!pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstLineInfo, 0, sizeof(MI_RGN_COMMON_MffLineInfo_t));
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    if (u32SolidGroupId < pstChnPortListHead->pstMffInfo->u32HalMffGroupNum && g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32SolidGroupId))
    {
        pstLineInfo->stSolidLineList.u32DevGroupId = u32SolidGroupId;
        pstLineInfo->stSolidLineList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u32SolidGroupId];
        if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32SolidGroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
        {
            pstLineInfo->stSolidLineList.u32PaletteNum = g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, u32SolidGroupId);
            pstLineInfo->stSolidLineList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u32SolidGroupId];
        }
    }
    if (u32HollowGroupId < pstChnPortListHead->pstMffInfo->u32HalMffGroupNum && g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u32HollowGroupId))
    {
        pstLineInfo->stHollowLineList.u32DevGroupId = u32HollowGroupId;
        pstLineInfo->stHollowLineList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u32HollowGroupId];
        if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32HollowGroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
        {
            pstLineInfo->stHollowLineList.u32PaletteNum = g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, u32HollowGroupId);
            pstLineInfo->stHollowLineList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u32HollowGroupId];
        }
    }
    CAM_OS_INIT_LIST_HEAD(&pstLineInfo->stSolidLineList.stChnPortList);
    CAM_OS_INIT_LIST_HEAD(&pstLineInfo->stHollowLineList.stChnPortList);
    pstLineInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->stLineInfoOps.fpReset = _MI_RGN_LINE_ResetLineInfo;
    pstChnPortListHead->pstMffInfo->stLineInfoOps.fpDestroy = _MI_RGN_LINE_DestroyLineInfo;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_LINE_CheckLineAttachPara(MI_U8 u8BorderThickness)
{
    MI_U32 u32MaxBorderSize = g_stMhalChipCapOps.fpGetMffFrameMaxBorderSize();

    if (!u8BorderThickness || u32MaxBorderSize < u8BorderThickness)
    {
        DBG_ERR(0xac, "Frame thickness must > 0 && <= %d, current setting:%d\n", u32MaxBorderSize, u8BorderThickness);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_LINE_ConvertLine(MI_RGN_LineChnPortParam_t *pstLinePara, MI_RGN_HAL_MffWinInfo_t *pstWinInfo)
{
    pstWinInfo->eAreaType = E_MHAL_RGN_AREA_TYPE_LINE;
    pstWinInfo->stLine.stPointFrom.u32X = pstLinePara->stPointFrom.u32X;
    pstWinInfo->stLine.stPointFrom.u32Y = pstLinePara->stPointFrom.u32Y;
    pstWinInfo->stLine.stPointTo.u32X = pstLinePara->stPointTo.u32X;
    pstWinInfo->stLine.stPointTo.u32Y = pstLinePara->stPointTo.u32Y;
    pstWinInfo->stLine.u32Width = pstLinePara->u32LineWidth;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_LINE_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstOldList;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstNewList;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0xbf, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    pstOldList = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow ? &pstLineInfo->stHollowLineList : &pstLineInfo->stSolidLineList;
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        s32Ret = _MI_RGN_LINE_CheckLineAttachPara(pstChnAttr->stLineChnPort.u8BorderThickness);
        if (s32Ret)
        {
            goto EXIT;
        }
    }
    pstNewList = pstChnAttr->stLineChnPort.bHollow ? &pstLineInfo->stHollowLineList : &pstLineInfo->stSolidLineList;
    if (pstNewList != pstOldList)
    {
        MI_RGN_DEV_CNT_DEC(pstOldList->pDevCntData);
        if (MI_RGN_DEV_CNT_IS_FULL(pstNewList->pDevCntData))
        {
            MI_RGN_DEV_CNT_INC(pstOldList->pDevCntData);
            DBG_EXIT_ERR(0xe9, "%s Line is full.\n", pstChnAttr->stLineChnPort.bHollow ? "hollow" : "solid");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
            goto EXIT;
        }
        MI_RGN_DEV_CNT_INC(pstOldList->pDevCntData);
    }
    if (pstNewList->pPaletteEntry != pstOldList->pPaletteEntry || pstChnAttr->stLineChnPort.u32Color != pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color)
    {
        MI_RGN_HAL_DecColorRef(pstOldList->pPaletteEntry, pstOldList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
        if (MI_RGN_HAL_IncColorRef(pstNewList->pPaletteEntry, pstNewList->u32PaletteNum, pstChnAttr->stLineChnPort.u32Color))
        {
            DBG_ERR(0xf6, "%s Line color is full\n", pstChnAttr->stLineChnPort.bHollow ? "hollow" : "solid");
            MI_RGN_HAL_IncColorRef(pstOldList->pPaletteEntry, pstOldList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
            s32Ret = MI_ERR_RGN_NOTREADY;
            goto EXIT;
        }
    }
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    MI_RGN_DEV_CNT_DEC(pstOldList->pDevCntData);
    MI_RGN_DEV_CNT_INC(pstNewList->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstNewList->stChnPortList, pstPos);
    s32Ret = MI_SUCCESS;

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_LINE_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstList;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x117, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    pstList = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow ? &pstLineInfo->stHollowLineList : &pstLineInfo->stSolidLineList;
    MI_RGN_HAL_DecColorRef(pstList->pPaletteEntry, pstList->u32PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
    MI_RGN_DEV_CNT_DEC(pstList->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_LINE_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstList;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_LINE_CreateLineInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x135, "Unsupport LINE.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        pstList = &pstChnPortListHead->pstMffInfo->pstLineInfo->stHollowLineList;
    }
    else
    {
        pstList = &pstChnPortListHead->pstMffInfo->pstLineInfo->stSolidLineList;
    }
    if (MI_RGN_DEV_CNT_IS_FULL(pstList->pDevCntData))
    {
        DBG_EXIT_ERR(0x152, "Line is full.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnAttr->stLineChnPort.bHollow && _MI_RGN_LINE_CheckLineAttachPara(pstChnAttr->stLineChnPort.u8BorderThickness))
    {
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    s32Ret = MI_RGN_HAL_IncColorRef(pstList->pPaletteEntry, pstList->u32PaletteNum, pstChnAttr->stLineChnPort.u32Color);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x164, "Line color is full.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    MI_RGN_DEV_CNT_INC(pstList->pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstList->stChnPortList, pstPos);
    pstChnPortListData->stFpOps.fpSetAttr = _MI_RGN_LINE_WindowSetAttr;
    pstChnPortListData->stFpOps.fpDestroy = _MI_RGN_LINE_WindowDestroy;

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

MI_S32 MI_RGN_LINE_HalConfigLine(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U32 u32GroupId, MI_U32 u32WinId, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstList;
    MI_RGN_LineChnPortParam_t *pstLinePara = &pstChnPortListData->stAttachedChnPortPara.stLineChnPort;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_RGN_HAL_MffWinInfo_t stWinInfo = {0};

    if (pstLinePara->bHollow)
    {
        pstList = &pstMffInfo->pstLineInfo->stHollowLineList;
    }
    else
    {
        pstList = &pstMffInfo->pstLineInfo->stSolidLineList;
    }
    MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
    if (_MI_RGN_LINE_ConvertLine(pstLinePara, &stWinInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        stWinInfo.u8ColorIdx = MI_RGN_HAL_GetColorIndex(pstList->pPaletteEntry, pstList->u32PaletteNum, pstLinePara->u32Color);
    }
    else
    {
        stWinInfo.u32Color = pstLinePara->u32Color;
    }
    if (pstLinePara->bHollow)
    {
        stWinInfo.u32Thickness = pstLinePara->u8BorderThickness;
        MI_RGN_HAL_ConfigMffFrameWin(u32WinId, eMhalTargetType, u32GroupId, &stWinInfo, pstMffInfo->pMffHalIns);
    }
    else
    {
        MI_RGN_HAL_ConfigMffCoverWin(u32WinId, eMhalTargetType, u32GroupId, &stWinInfo, pstMffInfo->pMffHalIns);
    }
    return MI_SUCCESS;
}
