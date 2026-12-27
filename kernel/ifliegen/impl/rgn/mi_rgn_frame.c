#include "mi_rgn_frame.h"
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

static MI_S32 _MI_RGN_FRAME_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr);
static MI_S32 _MI_RGN_FRAME_WindowDestroy(MI_RGN_WIN_HANDLER hHandle);
static MI_U32 _MI_RGN_FRAME_ResetFrameInfo(void *pData);
static void _MI_RGN_FRAME_DestroyFrameInfo(void *pData);

static MI_RGN_COMBINE_ChnPortManger_t g_stFrameChnPortManager = {
    .fpSetAttr = _MI_RGN_FRAME_WindowSetAttr,
    .fpDestroy = _MI_RGN_FRAME_WindowDestroy,
};
static MI_RGN_COMMON_ChnPortInfoOps_t g_stFrameChnPortInfoOps = {
    .fpReset = _MI_RGN_FRAME_ResetFrameInfo,
    .fpDestroy = _MI_RGN_FRAME_DestroyFrameInfo,
};

static MI_S32 _MI_RGN_FRAME_CheckFrameAttachPara(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_U8 u8Thickness)
{
    if (!u8Thickness || u8Thickness > pstChnPortListHead->stModCap.u16FrameBorderMax)
    {
        DBG_ERR(52, "Frame thickness must > 0 && <= %d, current setting:%d\n", pstChnPortListHead->stModCap.u16FrameBorderMax, u8Thickness);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_RGN_FRAME_ResetFrameInfo(void *pData)
{
    MI_U32 u32Val = 0;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstFrameInfo)
    {
        MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;

        if (pstFrameInfo->stFrameList.u16PaletteNum)
        {
            CamOsMemset(pstFrameInfo->stFrameList.pPaletteEntry, 0, pstFrameInfo->stFrameList.u16PaletteNum * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
        }
        u32Val |= MI_RGN_DEV_CNT_GET(pstFrameInfo->stFrameList.pDevCntData);
        u32Val |= MI_RGN_DEV_POLY_CNT_GET(pstFrameInfo->stFrameList.pDevCntData);
    }
    return u32Val;
}

static void _MI_RGN_FRAME_DestroyFrameInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo)
    {
        MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

        if (pstMffInfo->pstFrameInfo)
        {
            CamOsMemRelease(pstMffInfo->pstFrameInfo);
            pstMffInfo->pstFrameInfo = NULL;
        }
    }
}

static MI_S32 _MI_RGN_FRAME_CreateFrameInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U8 u8MffGroupId;
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;

    if (pstChnPortListHead->pstMffInfo->pstFrameInfo)
    {
        return MI_SUCCESS;
    }
    u8MffGroupId = pstChnPortListHead->stModCap.au8MffGroupId[E_MHAL_RGN_MFF_TYPE_FRAME];
    if (!pstChnPortListHead->stModCap.bSupportFrame)
    {
        DBG_EXIT_ERR(107, "Not support FRAME.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo->pstFrameInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffFrameInfo_t));
    if (!pstChnPortListHead->pstMffInfo->pstFrameInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo->pstFrameInfo, 0, sizeof(MI_RGN_COMMON_MffFrameInfo_t));
    pstFrameInfo = pstChnPortListHead->pstMffInfo->pstFrameInfo;
    pstFrameInfo->stFrameList.u8DevGroupId = u8MffGroupId;
    pstFrameInfo->stFrameList.pDevCntData = &pstChnPortListHead->pstMffInfo->astHalMffCntData[u8MffGroupId];
    pstFrameInfo->stFrameList.u16PaletteNum = pstChnPortListHead->pstMffInfo->au16HalMffPaletteNum[u8MffGroupId];
    if (pstFrameInfo->stFrameList.u16PaletteNum)
    {
        pstFrameInfo->stFrameList.pPaletteEntry = pstChnPortListHead->pstMffInfo->pastHalMffPalette[u8MffGroupId];
    }
    CAM_OS_INIT_LIST_HEAD(&pstFrameInfo->stFrameList.stChnPortList);
    pstFrameInfo->stFrameList.pstConfigListHead = &pstChnPortListHead->pstMffInfo->astConfigListHead[u8MffGroupId];
    pstFrameInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstMffInfo->pstFrameInfo->pstOps = &g_stFrameChnPortInfoOps;
    return MI_SUCCESS;

NO_MEM:
    if (pstChnPortListHead->pstMffInfo->pstFrameInfo)
    {
        CamOsMemRelease(pstChnPortListHead->pstMffInfo->pstFrameInfo);
        pstChnPortListHead->pstMffInfo->pstFrameInfo = NULL;
    }
    DBG_ERR(137, "Out-of-memory\n");
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_FRAME_CalMffFrameWin(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MHAL_RGN_MffWindowConfig_t *pstWinInfo, MI_RGN_FrameChnPortParam_t *pstFrameChnPort, MI_U32 u8GroupId, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_Rect_t stRectPos = {0};
    MI_RGN_Rect_t stRectAbs = {0};

    CamOsMemcpy(&stRectPos, &pstFrameChnPort->stRect, sizeof(MI_RGN_Rect_t));
    MI_RGN_SCALE_RECT(&stRectAbs, &stRectPos, &pstCmdInfo->stChnPortAttr.stWindowSize, pstMffInfo->au8HAlign[u8GroupId][E_MI_RGN_BLOCK_SIZE_4], pstMffInfo->au8VAlign[u8GroupId][E_MI_RGN_BLOCK_SIZE_4]);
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

static MI_S32 _MI_RGN_FRAME_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstAttachHead = &pstChnPortListHead->pstMffInfo->pstFrameInfo->stFrameList;
    s32ErrorCode = _MI_RGN_FRAME_CheckFrameAttachPara(pstChnPortListHead, pstChnAttr->stFrameChnPort.u8Thickness);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    if (pstChnAttr->stFrameChnPort.u32Color != pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color)
    {
        MI_RGN_HAL_DecColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
        s32ErrorCode = MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stFrameChnPort.u32Color);
        if (s32ErrorCode)
        {
            DBG_ERR(208, "Frame colors are full\n");
            MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
            s32ErrorCode = MI_ERR_RGN_NOTREADY;
            goto ERROR_CODE;
        }
    }
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_FRAME_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstAttachHead = &pstChnPortListHead->pstMffInfo->pstFrameInfo->stFrameList;
    MI_RGN_HAL_DecColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
    MI_RGN_DEV_CNT_DEC(pstAttachHead->pDevCntData);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CAM_OS_LIST_DEL(&pstChnPortListData->stConfigList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_FRAME_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_FRAME_CreateFrameInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    pstAttachHead = &pstChnPortListHead->pstMffInfo->pstFrameInfo->stFrameList;
    if (MI_RGN_DEV_CNT_IS_FULL(pstAttachHead->pDevCntData))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(285, "Number of FRAME is full.\n");
        goto ERROR_CODE;
    }
    if (_MI_RGN_FRAME_CheckFrameAttachPara(pstChnPortListHead, pstChnAttr->stFrameChnPort.u8Thickness))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    s32ErrorCode = MI_RGN_HAL_IncColorRef(pstAttachHead->pPaletteEntry, pstAttachHead->u16PaletteNum, pstChnAttr->stFrameChnPort.u32Color);
    if (s32ErrorCode)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(298, "FRAME colors are full.\n");
        goto ERROR_CODE;
    }
    MI_RGN_DEV_CNT_INC(pstAttachHead->pDevCntData);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, &pstAttachHead->stChnPortList, stChnPortList);
    MI_RGN_INSERT_BY_LAYER(pstChnPortListData, pstAttachHead->pstConfigListHead, stConfigList);
    pstChnPortListData->pstFpOps = &g_stFrameChnPortManager;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

MI_S32 MI_RGN_FRAME_HalConfigFrame(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U8 u8GroupId, MI_U16 u16WinId, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MHAL_RGN_MffWindowConfig_t stMffWinInfo = {0};

    if (!pstMffInfo || !pstMffInfo->pstFrameInfo)
    {
        DBG_ERR(333, "NULL!\n");
        return MI_ERR_RGN_NULL_PTR;
    }
    stMffWinInfo.bEn = TRUE;
    stMffWinInfo.u16WinId = u16WinId;
    stMffWinInfo.u8GroupId = u8GroupId;
    if (_MI_RGN_FRAME_CalMffFrameWin(pstMffInfo, &stMffWinInfo, &pstChnPortListData->stAttachedChnPortPara.stFrameChnPort, u8GroupId, pstCmdInfo))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstMffInfo->pstFrameInfo->stFrameList.pPaletteEntry)
    {
        stMffWinInfo.u8PaletteIdx = MI_RGN_HAL_GetColorIndex(pstMffInfo->pstFrameInfo->stFrameList.pPaletteEntry, pstMffInfo->pstFrameInfo->stFrameList.u16PaletteNum, pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color);
        stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
    }
    else
    {
        stMffWinInfo.u32Color = pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u32Color;
        stMffWinInfo.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_YUV;
    }
    stMffWinInfo.u16BorderSize = pstChnPortListData->stAttachedChnPortPara.stFrameChnPort.u8Thickness;
    stMffWinInfo.eMffType = E_MHAL_RGN_MFF_TYPE_FRAME;
    MI_RGN_HAL_ConfigMffWin(&stMffWinInfo, pstMffInfo->pMffHalIns);
    return MI_SUCCESS;
}
