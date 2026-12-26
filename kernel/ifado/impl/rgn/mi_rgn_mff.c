#include "mi_rgn_mff.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_cover.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_frame.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_line.h"
#include "mi_rgn_local.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_sys.h"

struct MI_RGN_MFF_ConfigListData_s
{
    struct CamOsListHead_t stConfigList;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
};

typedef struct MI_RGN_MFF_ConfigListData_s MI_RGN_MFF_ConfigListData_t;

#define MI_RGN_MFF_ADD_CONFIG(pstChnPortList, pstConfigLd, u32Cnt, pstConfigList)                                 \
    do                                                                                                            \
    {                                                                                                             \
        MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;                                                           \
        MI_RGN_MFF_ConfigListData_t *pstPos;                                                                      \
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &(pstChnPortList)->stChnPortList, stChnPortList)                 \
        {                                                                                                         \
            if (pstChnPortLd->stAttachedChnPortPara.bShow)                                                        \
            {                                                                                                     \
                pstConfigLd[u32Cnt].pstChnPortLd = pstChnPortLd;                                                  \
                CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, pstConfigList, stConfigList)                                   \
                {                                                                                                 \
                    if (pstPos->pstChnPortLd->stAttachedChnPortPara.u32Layer                                      \
                        > pstChnPortLd->stAttachedChnPortPara.u32Layer)                                           \
                    {                                                                                             \
                        break;                                                                                    \
                    }                                                                                             \
                }                                                                                                 \
                CAM_OS_LIST_ADD_TAIL(&pstConfigLd[u32Cnt].stConfigList, &pstPos->stConfigList);                   \
                u32Cnt++;                                                                                         \
            }                                                                                                     \
        }                                                                                                         \
    } while (0)

static MI_U32 _MI_RGN_MFF_ResetMffInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MI_U32 u32Ret = 0;

    if (pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo->stLineInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->pstMffInfo->stLineInfoOps.fpReset(pstChnPortListHead);
    }
    return u32Ret;
}

static void _MI_RGN_MFF_DestroyMffInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MI_U32 i;

    if (pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpDestroy)
    {
        pstChnPortListHead->pstMffInfo->stCoverInfoOps.fpDestroy(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpDestroy)
    {
        pstChnPortListHead->pstMffInfo->stFrameInfoOps.fpDestroy(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo->stLineInfoOps.fpDestroy)
    {
        pstChnPortListHead->pstMffInfo->stLineInfoOps.fpDestroy(pstChnPortListHead);
    }
    for (i = 0; i < pstChnPortListHead->pstMffInfo->u32HalMffGroupNum; i++)
    {
        if (pstChnPortListHead->pstMffInfo->pastHalMffPalette[i])
        {
            CamOsMemRelease(pstChnPortListHead->pstMffInfo->pastHalMffPalette[i]);
        }
    }
    MI_RGN_BUFQ_DestroyBufListHead(pstChnPortListHead->pstMffInfo->pstMffCmdBufLhd);
    CamOsMemRelease(pstChnPortListHead->pstMffInfo);
    pstChnPortListHead->pstMffInfo = NULL;
}

static MI_S32 _MI_RGN_MFF_CreateMffInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32GroupNum;
    MI_U8 i;

    MI_RGN_CONVERT_MODULE_TARGET(0x6b, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstMffInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    if (!g_stMhalChipCapOps.fpGetMffGroupNum || g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType) == 0)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    u32GroupNum = g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType);
    pstChnPortListHead->pstMffInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffInfo_t));
    if (!pstChnPortListHead->pstMffInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo, 0, sizeof(MI_RGN_COMMON_MffInfo_t));
    pstMffInfo = pstChnPortListHead->pstMffInfo;
    pstMffInfo->pstMffCmdBufLhd = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_MFF_CMDQ, 0xffff, 0xffff);
    if (!pstMffInfo->pstMffCmdBufLhd)
    {
        goto EXIT_FREE;
    }
    pstMffInfo->u32HalMffGroupNum = u32GroupNum;
    CamOsMemset(pstMffInfo->astHalMffCntData, 0, sizeof(pstMffInfo->astHalMffCntData));
    for (i = 0; i < pstMffInfo->u32HalMffGroupNum; i++)
    {
        if (g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, i))
        {
            pstMffInfo->pastHalMffPalette[i] =
                CamOsMemAlloc(g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, i) * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
            if (!pstMffInfo->pastHalMffPalette[i])
            {
                goto EXIT_FREE;
            }
            CamOsMemset(pstMffInfo->pastHalMffPalette[i], 0,
                        g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, i) * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
        }
        pstMffInfo->astHalMffCntData[i].u32MaxCnt = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i);
    }
    pstMffInfo->u32MffCmdBufSize = g_stMhalChipCapOps.fpGetMffWinBufferSize(eMhalTargetType);
    pstMffInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->stMffInfoOps.fpReset = _MI_RGN_MFF_ResetMffInfo;
    pstChnPortListHead->stMffInfoOps.fpDestroy = _MI_RGN_MFF_DestroyMffInfo;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;

EXIT_FREE:
    _MI_RGN_MFF_DestroyMffInfo(pstChnPortListHead);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_ERR_RGN_NOMEM;
}

static MI_BOOL _MI_RGN_MFF_MffNeedEnable(MI_RGN_COMMON_MffInfo_t *pstMffInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 i;

    MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
    for (i = 0; i < g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType); i++)
    {
        if (pstMffInfo->astHalMffCntData[i].u32CurCnt)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_RGN_MFF_CmdBufDone(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    if (pstBufToRefCntLd && pstBufToRefCntLd->astBuf[E_MI_RGN_BUF_TYPE_MFF_CMDQ].pstBufLhd
        && pstBufToRefCntLd->astBuf[E_MI_RGN_BUF_TYPE_MFF_CMDQ].pstBufLd)
    {
        MI_RGN_SYS_UnVmap(&pstBufToRefCntLd->astBuf[E_MI_RGN_BUF_TYPE_MFF_CMDQ].pstBufLd->stBufInfo);
    }
    MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefCntLd, E_MI_RGN_BUF_TYPE_MFF_CMDQ);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_TryUpdateMffCmdBufferInfo(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstMffInfo)
    {
        return MI_SUCCESS;
    }
    if (!_MI_RGN_MFF_MffNeedEnable(pstMffInfo, pstCmdInfo) || !pstMffInfo->u32MffCmdBufSize)
    {
        goto EXIT_CLEAR;
    }
    MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, E_MI_RGN_BUF_TYPE_MFF_CMDQ, pstMffInfo->pstMffCmdBufLhd, FALSE, &pstBufLd);
    if (!pstBufLd || pstBufLd->u16UsingCnt)
    {
        mi_rgn_BufInitParam_t stInitParam = {0};
        MI_U8 au8Name[32] = {0};

        if (pstBufLd)
        {
            MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefCntLd, E_MI_RGN_BUF_TYPE_MFF_CMDQ);
        }
        stInitParam.eFmt = E_MI_RGN_BUF_FMT_8BPP;
        stInitParam.stSize.u32Width = pstMffInfo->u32MffCmdBufSize;
        stInitParam.stSize.u32Height = 1;
        stInitParam.u32Stride = pstMffInfo->u32MffCmdBufSize;
        CamOsSprintf((char *)au8Name, "mff%02d%02d%02d%02d%d", pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId,
                     pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort);
        s32Ret = pstMffInfo->pstMffCmdBufLhd->stBufListOps.fpGetBuf(pstMffInfo->pstMffCmdBufLhd, &stInitParam, au8Name, &pstBufLd);
        if (s32Ret)
        {
            DBG_ERR(0xe0, "Get canvas failed.");
            goto EXIT_CLEAR;
        }
        pstMffInfo->pstMffCmdBufLhd->stBufListOps.fpUpdateBuf(pstMffInfo->pstMffCmdBufLhd);
        MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, E_MI_RGN_BUF_TYPE_MFF_CMDQ, pstMffInfo->pstMffCmdBufLhd, FALSE, &pstBufLd);
    }
    MI_RGN_SYS_InitBuf(&pstBufLd->stBufInfo, 0);
    s32Ret = MI_RGN_SYS_Vmap(&pstBufLd->stBufInfo);
    if (s32Ret)
    {
        DBG_ERR(0xeb, "Vmap failed!\n");
        goto EXIT_CLEAR;
    }
    CamOsMemcpy(&pstMffInfo->stMffCmdBufInfo, &pstBufLd->stBufInfo, sizeof(mi_rgn_BufInfo_t));
    return s32Ret;

EXIT_CLEAR:
    CamOsMemset(&pstMffInfo->stMffCmdBufInfo, 0, sizeof(mi_rgn_BufInfo_t));
    return s32Ret;
}

static MI_S32 _MI_RGN_MFF_HalConfigMff(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    struct CamOsListHead_t stConfigListHead;
    MI_RGN_MFF_ConfigListData_t *pstConfigLd;
    MI_RGN_MFF_ConfigListData_t *pstPos;
    MI_RGN_MFF_ConfigListData_t *pstNext;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData;
    MHAL_RGN_MffMapBlockSize_e eMapBlkSize = 0;
    MI_BOOL bMapEn = FALSE;
    MI_PHY phyAddr = 0;
    MI_VIRT virtAddr = 0;
    MI_U32 u32ConfigCnt;
    MI_U32 u32WinId;
    MI_U32 u32Size;
    MI_U32 i;
    MI_S32 s32Ret;

    CAM_OS_INIT_LIST_HEAD(&stConfigListHead);
    MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
    if (!pstCmdInfo->stChnPortAttr.bEnable || !_MI_RGN_MFF_MffNeedEnable(pstMffInfo, pstCmdInfo))
    {
        MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
        MI_RGN_HAL_DisableMff(eMhalTargetType, pstMffInfo->pMffHalIns);
        return MI_SUCCESS;
    }
    if (pstMffInfo->u32MffCmdBufSize && pstMffInfo->stMffCmdBufInfo.phyAddr && pstMffInfo->stMffCmdBufInfo.virtAddr)
    {
        phyAddr = pstMffInfo->stMffCmdBufInfo.phyAddr;
        virtAddr = pstMffInfo->stMffCmdBufInfo.virtAddr;
    }
    MI_RGN_HAL_SetMffCmdBuf(phyAddr, virtAddr, pstMffInfo->pMffHalIns);
    MI_RGN_HAL_SetMffInputResolution(&pstCmdInfo->stChnPortAttr.stInputSize, pstMffInfo->pMffHalIns);
    MI_RGN_HAL_SetResolution(&pstCmdInfo->stChnPortAttr.stScreenSize, pstMffInfo->pMffHalIns);
    if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_COVER] && pstMffInfo->pstCoverInfo && pstMffInfo->pstCoverInfo->stCoverMapInfo.phyAddr)
    {
        phyAddr = pstMffInfo->pstCoverInfo->stCoverMapInfo.phyAddr;
        eMapBlkSize = pstMffInfo->pstCoverInfo->eMhalCoverMapBlkSize;
        bMapEn = TRUE;
    }
    MI_RGN_HAL_SetMffCoverMap(bMapEn, eMapBlkSize, phyAddr, pstMffInfo->pMffHalIns);
    for (i = 0; i < pstMffInfo->u32HalMffGroupNum; i++)
    {
        u32ConfigCnt = 0;
        if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, i, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
        {
            MI_RGN_HAL_SetMffPalette(pstMffInfo->pastHalMffPalette[i], g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, i), i, pstMffInfo->pMffHalIns);
        }
        u32Size = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i) * sizeof(MI_RGN_MFF_ConfigListData_t);
        pstConfigLd = CamOsMemAlloc(u32Size);
        mi_rgn_MemAllocCnt((MI_U32)pstConfigLd, u32Size, E_MI_RGN_BUF_TYPE_MAX, 0x13a);
        if (!pstConfigLd)
        {
            MI_RGN_HAL_DisableMff(eMhalTargetType, pstMffInfo->pMffHalIns);
            return MI_ERR_RGN_NOMEM;
        }
        CamOsMemset(pstConfigLd, 0, u32Size);
        if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_COVER] && pstMffInfo->pstCoverInfo && pstMffInfo->pstCoverInfo->stCoverList.u32DevGroupId == i)
        {
            MI_RGN_MFF_ADD_CONFIG(&pstMffInfo->pstCoverInfo->stCoverList, pstConfigLd, u32ConfigCnt, &stConfigListHead);
        }
        if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_FRAME] && pstMffInfo->pstFrameInfo && pstMffInfo->pstFrameInfo->stFrameList.u32DevGroupId == i)
        {
            MI_RGN_MFF_ADD_CONFIG(&pstMffInfo->pstFrameInfo->stFrameList, pstConfigLd, u32ConfigCnt, &stConfigListHead);
        }
        if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_LINE] && pstMffInfo->pstLineInfo)
        {
            if (pstMffInfo->pstLineInfo->stSolidLineList.u32DevGroupId == i)
            {
                MI_RGN_MFF_ADD_CONFIG(&pstMffInfo->pstLineInfo->stSolidLineList, pstConfigLd, u32ConfigCnt, &stConfigListHead);
            }
            if (pstMffInfo->pstLineInfo->stHollowLineList.u32DevGroupId == i)
            {
                MI_RGN_MFF_ADD_CONFIG(&pstMffInfo->pstLineInfo->stHollowLineList, pstConfigLd, u32ConfigCnt, &stConfigListHead);
            }
        }
        u32WinId = 0;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &stConfigListHead, stConfigList)
        {
            CAM_OS_LIST_DEL(&pstPos->stConfigList);
            pstChnPortListData = pstPos->pstChnPortLd;
            if (pstChnPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_COVER)
            {
                s32Ret = MI_RGN_COVER_HalConfigCover(pstMffInfo, i, u32WinId, NULL, pstChnPortListData, pstCmdInfo);
            }
            else if (pstChnPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_FRAME)
            {
                s32Ret = MI_RGN_FRAME_HalConfigFrame(pstMffInfo, i, u32WinId, pstChnPortListData, pstCmdInfo);
            }
            else
            {
                s32Ret = MI_RGN_LINE_HalConfigLine(pstMffInfo, i, u32WinId, pstChnPortListData, pstCmdInfo);
            }
            if (s32Ret == MI_SUCCESS)
            {
                u32WinId++;
            }
        }
        if (!CAM_OS_LIST_EMPTY(&stConfigListHead))
        {
            MI_SYS_Proc_BugOn(0x1eb);
        }
        MI_RGN_HAL_DisableMffWin(u32WinId, g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i), i, pstMffInfo->pMffHalIns);
        mi_rgn_MemFreeCnt((MI_U32)pstConfigLd, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstConfigLd);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_HalUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    void *pMffHalIns = NULL;

    if (_MI_RGN_MFF_TryUpdateMffCmdBufferInfo(pstMffInfo, pstBufToRefCntLd, pstCmdInfo))
    {
        DBG_ERR(0x1ff, "Update Mff Cmd buffer failed.");
        return MI_ERR_RGN_BUF_EMPTY;
    }
    if (pstMffInfo && (_MI_RGN_MFF_MffNeedEnable(pstMffInfo, pstCmdInfo) || pstCmdInfo->stChnPortAttr.bForceUpdate))
    {
        if (!pstMffInfo->pMffHalIns)
        {
            MI_RGN_HAL_GetStrongInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF, &pstMffInfo->pMffHalIns);
        }
        if (pstMffInfo->pMffHalIns)
        {
            _MI_RGN_MFF_HalConfigMff(pstChnPortListHead, pstCmdInfo);
            MI_RGN_HAL_Process(pstCmdqInt, pstMffInfo->pMffHalIns);
        }
    }
    else
    {
        MI_RGN_HAL_GetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF, &pMffHalIns);
        if (pMffHalIns)
        {
            MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
            MI_RGN_HAL_DisableMff(eMhalTargetType, pMffHalIns);
            MI_RGN_HAL_Process(pstCmdqInt, pMffHalIns);
            MI_RGN_HAL_Deactive(pMffHalIns);
            if (pstMffInfo && pstMffInfo->pMffHalIns)
            {
                MI_RGN_HAL_WeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF);
                pstMffInfo->pMffHalIns = NULL;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32Ret;

    s32Ret = _MI_RGN_MFF_CreateMffInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x236, "Unsupport MFF.\n");
        return s32Ret;
    }
    switch (pstChnPortListData->stRgnAttr.eType)
    {
        case E_MI_RGN_TYPE_COVER:
            s32Ret = MI_RGN_COVER_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x241, "MFF COVER Create Windows error.\n");
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32Ret = MI_RGN_FRAME_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x24b, "MFF FRAME Create Windows error.\n");
            }
            break;
        case E_MI_RGN_TYPE_LINE:
            s32Ret = MI_RGN_LINE_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x255, "MFF LINE Create Windows error.\n");
            }
            break;
        default:
            DBG_EXIT_ERR(0x25d, "Type error.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
            break;
    }
    return s32Ret;
}

static MI_S32 _MI_RGN_MFF_WindowUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (!MI_RGN_HAL_CheckInstanceExist(pstCmdInfo->stChnPortAttr.enType, E_MHAL_RGN_DEV_TYPE_MFF))
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstChnPortListHead->pstMffInfo)
    {
        MI_RGN_COVER_BitMapUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo);
    }
    _MI_RGN_MFF_HalUpdate(pstChnPortListHead, pstBufToRefCntLd, pstCmdInfo, pstCmdqInt);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_WindowDone(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    if (!MI_RGN_HAL_CheckInstanceExist(pstCmdInfo->stChnPortAttr.enType, E_MHAL_RGN_DEV_TYPE_MFF) || !pstChnPortListHead->pstMffInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_MFF_CmdBufDone(pstBufToRefCntLd);
    MI_RGN_COVER_BitMapDone(pstBufToRefCntLd);
    return MI_SUCCESS;
}

static void _MI_RGN_MFF_DisableHalAll(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MHAL_RGN_TargetType_e eMhalTargetType, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (pstMffInfo && pstMffInfo->pMffHalIns)
    {
        MI_RGN_HAL_Active(pstMffInfo->pMffHalIns);
        MI_RGN_HAL_DisableMff(eMhalTargetType, pstMffInfo->pMffHalIns);
        MI_RGN_HAL_Process(pstCmdqInt, pstMffInfo->pMffHalIns);
        MI_RGN_HAL_Deactive(pstMffInfo->pMffHalIns);
    }
}

static MI_S32 _MI_RGN_MFF_BufDeinit(MI_RGN_COMMON_MffInfo_t *pstMffInfo)
{
    if (!pstMffInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstMffInfo->pstMffCmdBufLhd->stBufListOps.fpDestroyUnusedBuf(pstMffInfo->pstMffCmdBufLhd);
    MI_RGN_COVER_BufDeinit(pstMffInfo->pstCoverInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_PassDeinit(MI_RGN_COMMON_MffInfo_t *pstMffInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    if (!pstMffInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstMffInfo->pMffHalIns)
    {
        MI_RGN_HAL_WeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF);
        pstMffInfo->pMffHalIns = NULL;
    }
    return MI_SUCCESS;
}

void MI_RGN_MFF_SetEnv(MI_RGN_MFF_Ops_t *pstOps)
{
    pstOps->fpWindowCreate = _MI_RGN_MFF_WindowCreate;
    pstOps->fpWindowUpdate = _MI_RGN_MFF_WindowUpdate;
    pstOps->fpWindowDone = _MI_RGN_MFF_WindowDone;
    pstOps->fpBufDeinit = _MI_RGN_MFF_BufDeinit;
    pstOps->fpPassDeinit = _MI_RGN_MFF_PassDeinit;
    pstOps->fpDisableHalAll = _MI_RGN_MFF_DisableHalAll;
}
