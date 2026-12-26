#include "mi_rgn_line.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "rgn_macros.h"

static MI_S32 _MI_RGN_LINE_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr);
static MI_S32 _MI_RGN_LINE_WindowDestroy(MI_RGN_WIN_HANDLER hHandle);
static MI_U32 _MI_RGN_LINE_ResetLineInfo(void *pData);
static void _MI_RGN_LINE_DestroyLineInfo(void *pData);

static MI_RGN_COMBINE_ChnPortManger_t g_stLineChnPortManager = {
    .fpSetAttr = _MI_RGN_LINE_WindowSetAttr,
    .fpDestroy = _MI_RGN_LINE_WindowDestroy,
};
static MI_RGN_COMMON_ChnPortInfoOps_t g_stLineChnPortInfoOps = {
    .fpReset = _MI_RGN_LINE_ResetLineInfo,
    .fpDestroy = _MI_RGN_LINE_DestroyLineInfo,
};

static MI_U32 _MI_RGN_LINE_ResetLineInfo(void *pData)
{
    MI_U32 u32Val = 0;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        MI_RGN_COMMON_MffLineInfo_t *pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;

        if (pstLineInfo->stCoverLineList.u16PaletteNum)
        {
            CamOsMemset(pstLineInfo->stCoverLineList.pPaletteEntry, 0, pstLineInfo->stCoverLineList.u16PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
        }
        if (pstLineInfo->stFrameLineList.u16PaletteNum)
        {
            CamOsMemset(pstLineInfo->stFrameLineList.pPaletteEntry, 0, pstLineInfo->stFrameLineList.u16PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
        }
        u32Val |= MI_RGN_DEV_CNT_GET(pstLineInfo->stCoverLineList.pDevCntData);
        u32Val |= MI_RGN_DEV_CNT_GET(pstLineInfo->stFrameLineList.pDevCntData);
    }
    return u32Val;
}

static void _MI_RGN_LINE_DestroyLineInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo)
    {
        MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

        if (pstMffInfo->pstLineInfo)
        {
            CamOsMemRelease(pstMffInfo->pstLineInfo);
            pstMffInfo->pstLineInfo = NULL;
        }
    }
}

static MI_S32 _MI_RGN_LINE_CreateLineInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U8 u8CoverGroupId;
    MI_U8 u8FrameGroupId;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;

    if (pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        return MI_SUCCESS;
    }
    u8CoverGroupId = pstChnPortListHead->stModCap.au8MffGroupId[E_MHAL_RGN_MFF_TYPE_COVER];
    u8FrameGroupId = pstChnPortListHead->stModCap.au8MffGroupId[E_MHAL_RGN_MFF_TYPE_FRAME];
    if (!pstChnPortListHead->stModCap.bSupportSolidLine)
    {
        DBG_EXIT_ERR(99, "Not support solid LINE.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!pstChnPortListHead->stModCap.bSupportHollowLine)
    {
        DBG_EXIT_ERR(104, "Not support hollow LINE.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstLineInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffLineInfo_t));
    if (!pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstLineInfo, 0, sizeof(MI_RGN_COMMON_MffLineInfo_t));
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    if (pstChnPortListHead->stModCap.bSupportSolidLine)
    {
        pstLineInfo->stCoverLineList.u8DevGroupId = u8CoverGroupId;
        pstLineInfo->stCoverLineList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u8CoverGroupId];
        pstLineInfo->stCoverLineList.u16PaletteNum = pstChnPortListHead->pstMffInfo->au16HalMffPaletteNum[u8CoverGroupId];
        if (pstLineInfo->stCoverLineList.u16PaletteNum)
        {
            pstLineInfo->stCoverLineList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u8CoverGroupId];
        }
        pstLineInfo->stCoverLineList.pstConfigListHead = &pstChnPortListHead->pstMffInfo->astConfigListHead[u8CoverGroupId];
    }
    if (pstChnPortListHead->stModCap.bSupportHollowLine)
    {
        pstLineInfo->stFrameLineList.u8DevGroupId = u8FrameGroupId;
        pstLineInfo->stFrameLineList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u8FrameGroupId];
        pstLineInfo->stFrameLineList.u16PaletteNum = pstChnPortListHead->pstMffInfo->au16HalMffPaletteNum[u8FrameGroupId];
        if (pstLineInfo->stFrameLineList.u16PaletteNum)
        {
            pstLineInfo->stFrameLineList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u8FrameGroupId];
        }
        pstLineInfo->stFrameLineList.pstConfigListHead = &pstChnPortListHead->pstMffInfo->astConfigListHead[u8FrameGroupId];
    }
    CAM_OS_INIT_LIST_HEAD(&pstLineInfo->stCoverLineList.stChnPortList);
    CAM_OS_INIT_LIST_HEAD(&pstLineInfo->stFrameLineList.stChnPortList);
    pstLineInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->pstLineInfo->pstOps = &g_stLineChnPortInfoOps;
    return MI_SUCCESS;

NO_MEM:
    if (pstChnPortListHead->pstMffInfo->pstLineInfo)
    {
        CamOsMemRelease(pstChnPortListHead->pstMffInfo->pstLineInfo);
        pstChnPortListHead->pstMffInfo->pstLineInfo = NULL;
    }
    DBG_ERR(158, "Out-of-memory\n");
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_LINE_CalMffLineWin(MI_RGN_LineChnPortParam_t *pstLineChnPortPara, MHAL_RGN_MffWindowConfig_t *pstWinInfo)
{
    pstWinInfo->eAreaType = E_MHAL_RGN_AREA_TYPE_LINE;
    pstWinInfo->stLine.stPointFrom.s16X = pstLineChnPortPara->stPointFrom.s32X;
    pstWinInfo->stLine.stPointFrom.s16Y = pstLineChnPortPara->stPointFrom.s32Y;
    pstWinInfo->stLine.stPointTo.s16X = pstLineChnPortPara->stPointTo.s32X;
    pstWinInfo->stLine.stPointTo.s16Y = pstLineChnPortPara->stPointTo.s32Y;
    pstWinInfo->stLine.u32Width = pstLineChnPortPara->u32LineWidth;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_LINE_CheckFrameAttachPara(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_U8 u8Thickness)
{
    if (!u8Thickness || u8Thickness > pstChnPortListHead->stModCap.u16FrameBorderMax)
    {
        DBG_ERR(178, "Frame thickness must > 0 && <= %d, current setting:%d\n", pstChnPortListHead->stModCap.u16FrameBorderMax, u8Thickness);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_LINE_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstOldAttachHead;
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    pstOldAttachHead = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow ? &pstLineInfo->stFrameLineList : &pstLineInfo->stCoverLineList;
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        pstAttachHead = &pstLineInfo->stFrameLineList;
    }
    else
    {
        pstAttachHead = &pstLineInfo->stCoverLineList;
    }
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        s32ErrorCode = _MI_RGN_LINE_CheckFrameAttachPara(pstChnPortListHead, pstChnAttr->stLineChnPort.u8BorderThickness);
        if (s32ErrorCode)
        {
            goto ERROR_CODE;
        }
    }
    if (pstAttachHead != pstOldAttachHead)
    {
        MI_RGN_DEV_CNT_DEC(pstOldAttachHead->pDevCntData);
        if (MI_RGN_DEV_CNT_IS_FULL(pstAttachHead->pDevCntData))
        {
            MI_RGN_DEV_CNT_INC(pstOldAttachHead->pDevCntData);
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            DBG_EXIT_ERR(238, "Number of %s LINE is full.\n", pstChnAttr->stLineChnPort.bHollow ? "hollow" : "solid");
            goto ERROR_CODE;
        }
        MI_RGN_DEV_CNT_INC(pstAttachHead->pDevCntData);
    }
    if (pstAttachHead->pPaletteEntry != pstOldAttachHead->pPaletteEntry
        || pstChnAttr->stLineChnPort.u32Color != pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color)
    {
        MI_RGN_HAL_DecColorRef(pstOldAttachHead->pPaletteEntry, pstOldAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
        s32ErrorCode = MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stLineChnPort.u32Color);
        if (s32ErrorCode)
        {
            DBG_ERR(251, "%s LINE colors are full\n", pstChnAttr->stLineChnPort.bHollow ? "hollow" : "solid");
            MI_RGN_HAL_IncColorRef(pstOldAttachHead->pPaletteEntry, pstOldAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
            if (pstAttachHead != pstOldAttachHead)
            {
                MI_RGN_DEV_CNT_DEC(pstAttachHead->pDevCntData);
                MI_RGN_DEV_CNT_INC(pstOldAttachHead->pDevCntData);
            }
            s32ErrorCode = MI_ERR_RGN_NOTREADY;
            goto ERROR_CODE;
        }
    }
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    s32ErrorCode = MI_SUCCESS;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_LINE_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstLineInfo = pstChnPortListHead->pstMffInfo->pstLineInfo;
    if (pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow)
    {
        pstAttachHead = &pstLineInfo->stFrameLineList;
    }
    else
    {
        pstAttachHead = &pstLineInfo->stCoverLineList;
    }
    MI_RGN_HAL_DecColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
    MI_RGN_DEV_CNT_DEC(pstAttachHead->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_LINE_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_LINE_CreateLineInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        pstAttachHead = &pstChnPortListHead->pstMffInfo->pstLineInfo->stFrameLineList;
    }
    else
    {
        pstAttachHead = &pstChnPortListHead->pstMffInfo->pstLineInfo->stCoverLineList;
    }
    if (MI_RGN_DEV_CNT_IS_FULL(pstAttachHead->pDevCntData))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(342, "Number of LINE is full.\n");
        goto ERROR_CODE;
    }
    if (pstChnAttr->stLineChnPort.bHollow)
    {
        if (_MI_RGN_LINE_CheckFrameAttachPara(pstChnPortListHead, pstChnAttr->stLineChnPort.u8BorderThickness))
        {
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            goto ERROR_CODE;
        }
    }
    s32ErrorCode = MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stLineChnPort.u32Color);
    if (s32ErrorCode)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(360, "LINE colors are full.\n");
        goto ERROR_CODE;
    }
    MI_RGN_DEV_CNT_INC(pstAttachHead->pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    pstChnPortListData->pstFpOps = &g_stLineChnPortManager;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_LINE_HalConfigLine(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U8 u8GroupId, MI_U16 u16WinId, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData)
{
    MHAL_RGN_MffWindowConfig_t stMffWinInfo = {0};
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;

    pstAttachHead = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow ? &pstMffInfo->pstLineInfo->stFrameLineList : &pstMffInfo->pstLineInfo->stCoverLineList;
    stMffWinInfo.bEn = TRUE;
    stMffWinInfo.u16WinId = u16WinId;
    stMffWinInfo.u8GroupId = u8GroupId;
    if (_MI_RGN_LINE_CalMffLineWin(&pstChnPortListData->stAttachedChnPortPara.stLineChnPort, &stMffWinInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstAttachHead->pPaletteEntry)
    {
        stMffWinInfo.u8PaletteIdx = MI_RGN_HAL_GetColorIndex(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color);
        stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
    }
    else
    {
        stMffWinInfo.u32Color = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u32Color;
        stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_YUV;
    }
    if (pstChnPortListData->stAttachedChnPortPara.stLineChnPort.bHollow)
    {
        stMffWinInfo.u16BorderSize = pstChnPortListData->stAttachedChnPortPara.stLineChnPort.u8BorderThickness;
        stMffWinInfo.eMffType = E_MHAL_RGN_MFF_TYPE_FRAME;
    }
    else
    {
        stMffWinInfo.eMffType = E_MHAL_RGN_MFF_TYPE_COVER;
    }
    MI_RGN_HAL_ConfigMffWin(&stMffWinInfo, pstMffInfo->pMffHalIns);
    return MI_SUCCESS;
}
