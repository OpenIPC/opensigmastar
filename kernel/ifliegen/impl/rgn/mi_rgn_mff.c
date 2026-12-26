#include "mi_rgn_mff.h"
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
#include "mi_rgn_cover.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_frame.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_line.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_sys.h"
#include "rgn_macros.h"

static MI_U32 _MI_RGN_MFF_ResetMffInfo(void *pData);
static void _MI_RGN_MFF_DestroyMffInfo(void *pData);

static MI_RGN_COMMON_ChnPortInfoOps_t g_stMffChnPortInfoOps = {
    .fpReset = _MI_RGN_MFF_ResetMffInfo,
    .fpDestroy = _MI_RGN_MFF_DestroyMffInfo,
};

static MI_U32 _MI_RGN_MFF_ResetMffInfo(void *pData)
{
    MI_U32 u32Val = 0;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo)
    {
        MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

        if (pstMffInfo->pstCoverInfo && pstMffInfo->pstCoverInfo->pstOps)
        {
            u32Val |= pstMffInfo->pstCoverInfo->pstOps->fpReset(pstChnPortListHead);
        }
        if (pstMffInfo->pstFrameInfo && pstMffInfo->pstFrameInfo->pstOps)
        {
            u32Val |= pstMffInfo->pstFrameInfo->pstOps->fpReset(pstChnPortListHead);
        }
        if (pstMffInfo->pstLineInfo && pstMffInfo->pstLineInfo->pstOps)
        {
            u32Val |= pstMffInfo->pstLineInfo->pstOps->fpReset(pstChnPortListHead);
        }
    }
    return u32Val;
}

static void _MI_RGN_MFF_DestroyMffInfo(void *pData)
{
    MI_U32 i;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo)
    {
        MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

        if (pstMffInfo->pstCoverInfo && pstMffInfo->pstCoverInfo->pstOps)
        {
            pstMffInfo->pstCoverInfo->pstOps->fpDestroy(pstChnPortListHead);
        }
        if (pstMffInfo->pstFrameInfo && pstMffInfo->pstFrameInfo->pstOps)
        {
            pstMffInfo->pstFrameInfo->pstOps->fpDestroy(pstChnPortListHead);
        }
        if (pstMffInfo->pstLineInfo && pstMffInfo->pstLineInfo->pstOps)
        {
            pstMffInfo->pstLineInfo->pstOps->fpDestroy(pstChnPortListHead);
        }
        for (i = 0; i < pstChnPortListHead->stModCap.u8MffGroupNum; i++)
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
}

static MI_S32 _MI_RGN_MFF_CreateMffInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead = CAM_OS_CONTAINER_OF(pstChnPortListHead, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData);
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = NULL;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U8 i;

    _MI_RGN_HAL_MapModToMhal(&eMhalTargetType, pstHashMapHead->stChnPort);
    if (pstChnPortListHead->pstMffInfo)
    {
        return MI_SUCCESS;
    }
    if (!pstChnPortListHead->stModCap.u8MffGroupNum)
    {
        DBG_EXIT_ERR(118, "Not support MFF.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstMffInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_MffInfo_t));
    if (!pstChnPortListHead->pstMffInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstChnPortListHead->pstMffInfo, 0, sizeof(MI_RGN_COMMON_MffInfo_t));
    pstMffInfo = pstChnPortListHead->pstMffInfo;
    pstMffInfo->pstMffCmdBufLhd = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_MFF_CMDQ, 0xffff, 0xffff);
    if (!pstMffInfo->pstMffCmdBufLhd)
    {
        goto NO_MEM;
    }
    for (i = 0; i < pstChnPortListHead->stModCap.u8MffGroupNum; i++)
    {
        MI_RGN_BlockSize_e eBlkSize;
        MHAL_RGN_MffBlockSize_e eMhalBlkSize;

        for (eBlkSize = E_MI_RGN_BLOCK_SIZE_4; eBlkSize < E_MI_RGN_BLOCK_SIZE_MAX; eBlkSize++)
        {
            _MI_RGN_HAL_MapMosaicBlockSizeToMhal(&eMhalBlkSize, eBlkSize);
            pstMffInfo->au8HAlign[i][eBlkSize] = g_stMhalChipCapOps.fpGetMffHAlign(eMhalTargetType, i, eMhalBlkSize);
            pstMffInfo->au8VAlign[i][eBlkSize] = g_stMhalChipCapOps.fpGetMffVAlign(eMhalTargetType, i, eMhalBlkSize);
        }
        pstMffInfo->au16HalMffPaletteNum[i] = g_stMhalChipCapOps.fpGetMffPaletteNum(eMhalTargetType, i);
        if (pstMffInfo->au16HalMffPaletteNum[i])
        {
            pstMffInfo->pastHalMffPalette[i] = CamOsMemAlloc(pstMffInfo->au16HalMffPaletteNum[i] * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
            if (!pstMffInfo->pastHalMffPalette[i])
            {
                goto NO_MEM;
            }
            CamOsMemset(pstMffInfo->pastHalMffPalette[i], 0, pstMffInfo->au16HalMffPaletteNum[i] * sizeof(MI_RGN_HAL_YUVPaletteEntry_t));
        }
        pstMffInfo->astHalMffCntData[i].u16MaxCnt = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i);
        CAM_OS_INIT_LIST_HEAD(&pstMffInfo->astConfigListHead[i]);
    }
    pstMffInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstMffInfo->pstOps = &g_stMffChnPortInfoOps;
    return MI_SUCCESS;

NO_MEM:
    if (pstChnPortListHead->pstMffInfo)
    {
        for (i = 0; i < pstChnPortListHead->stModCap.u8MffGroupNum; i++)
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
    DBG_ERR(176, "Out-of-memory\n");
    return MI_ERR_RGN_NOMEM;
}

static MI_BOOL _MI_RGN_MFF_MffNeedEnable(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_U8 u8GroupId;

    for (u8GroupId = 0; u8GroupId < pstChnPortListHead->stModCap.u8MffGroupNum; u8GroupId++)
    {
        if (pstChnPortListHead->pstMffInfo->astHalMffCntData[u8GroupId].u16CurCnt)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_RGN_MFF_HalConfigMff(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MS_U16 u16WinId;
    MI_U8 u8GroupId;
    MI_RGN_COMBINE_ChnPortListData_t *pos;
    struct CamOsListHead_t *pstConfigListHead;
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;
    MI_S32 s32Ret;

    if (!pstCmdInfo->stChnPortAttr.bEnable || !_MI_RGN_MFF_MffNeedEnable(pstChnPortListHead, pstCmdInfo))
    {
        MI_RGN_HAL_DisableMff(pstChnPortListHead->stModCap.u8MffGroupNum, pstMffInfo->pMffHalIns);
        return MI_SUCCESS;
    }
    MI_RGN_HAL_SetMffInputResolution(&pstCmdInfo->stChnPortAttr.stInputSize, pstMffInfo->pMffHalIns);
    MI_RGN_HAL_SetResolution(&pstCmdInfo->stChnPortAttr.stScreenSize, pstMffInfo->pMffHalIns);
    for (u8GroupId = 0; u8GroupId < pstChnPortListHead->stModCap.u8MffGroupNum; u8GroupId++)
    {
        if (pstMffInfo->pastHalMffPalette[u8GroupId])
        {
            MI_RGN_HAL_SetMffPalette(pstMffInfo->pastHalMffPalette[u8GroupId], pstMffInfo->au16HalMffPaletteNum[u8GroupId], u8GroupId, pstMffInfo->pMffHalIns);
        }
        u16WinId = 0;
        pstConfigListHead = &pstMffInfo->astConfigListHead[u8GroupId];
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, pstConfigListHead, stConfigList)
        {
            if (!pos->stAttachedChnPortPara.bShow)
            {
                continue;
            }
            if (pos->stRgnAttr.eType == E_MI_RGN_TYPE_COVER)
            {
                if (pos->stAttachedChnPortPara.stCoverChnPort.eAreaType == E_MI_RGN_AREA_TYPE_POLY)
                {
                    continue;
                }
                s32Ret = MI_RGN_COVER_HalConfigCover(pstMffInfo, u8GroupId, u16WinId, NULL, pos, pstCmdInfo);
            }
            else if (pos->stRgnAttr.eType == E_MI_RGN_TYPE_FRAME)
            {
                s32Ret = MI_RGN_FRAME_HalConfigFrame(pstMffInfo, u8GroupId, u16WinId, pos, pstCmdInfo);
            }
            else
            {
                s32Ret = MI_RGN_LINE_HalConfigLine(pstMffInfo, u8GroupId, u16WinId, pos);
            }
            if (s32Ret == MI_SUCCESS)
            {
                u16WinId++;
            }
        }
        MI_RGN_HAL_DisableMffWin(u16WinId, pstMffInfo->astHalMffCntData[u8GroupId].u16MaxCnt, u8GroupId, pstMffInfo->pMffHalIns);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_HalUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    void *pHalIns = NULL;
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

    if (!pstMffInfo && pstCmdInfo->stChnPortAttr.bForceUpdate)
    {
        _MI_RGN_MFF_CreateMffInfo(pstChnPortListHead);
        pstMffInfo = pstChnPortListHead->pstMffInfo;
    }
    if (pstMffInfo && (_MI_RGN_MFF_MffNeedEnable(pstChnPortListHead, pstCmdInfo) || pstCmdInfo->stChnPortAttr.bForceUpdate))
    {
        if (!pstMffInfo->pMffHalIns)
        {
            MI_RGN_HAL_GetStrongInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF, &pstMffInfo->pMffHalIns);
            if (!pstMffInfo->pMffHalIns)
            {
                return MI_SUCCESS;
            }
        }
        _MI_RGN_MFF_HalConfigMff(pstChnPortListHead, pstCmdInfo);
        MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pstMffInfo->pMffHalIns);
        if (pstMffInfo->stMffCmdBufInfo.phyAddr && pstMffInfo->stMffCmdBufInfo.virtAddr)
        {
            MI_RGN_SYS_FlushCache(&pstMffInfo->stMffCmdBufInfo);
        }
    }
    else
    {
        MI_RGN_HAL_GetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF, &pHalIns);
        if (pHalIns)
        {
            MI_RGN_HAL_DisableMff(pstChnPortListHead->stModCap.u8MffGroupNum, pHalIns);
            MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pHalIns);
            if (pstMffInfo && pstMffInfo->pMffHalIns)
            {
                MI_RGN_HAL_WeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_MFF);
                pstMffInfo->pMffHalIns = NULL;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_MFF_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_MFF_CreateMffInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    switch (pstChnPortListData->stRgnAttr.eType)
    {
        case E_MI_RGN_TYPE_COVER:
            s32ErrorCode = MI_RGN_COVER_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32ErrorCode = MI_RGN_FRAME_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            break;
        case E_MI_RGN_TYPE_LINE:
            s32ErrorCode = MI_RGN_LINE_WindowCreate(pstChnPortListHead, pstChnPortListData, pstChnAttr);
            break;
        default:
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            DBG_EXIT_ERR(539, "Type error.\n");
            break;
    }
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_MFF_WindowUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (!MI_RGN_HAL_CheckInstanceExist(pstChnPortListHead->eMhalTargetType, E_MHAL_RGN_DEV_TYPE_MFF))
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

static void _MI_RGN_MFF_DisableHalAll(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (pstChnPortListHead && pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pMffHalIns)
    {
        MI_RGN_HAL_Active(pstChnPortListHead->pstMffInfo->pMffHalIns);
        MI_RGN_HAL_DisableMff(pstChnPortListHead->stModCap.u8MffGroupNum, pstChnPortListHead->pstMffInfo->pMffHalIns);
        MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pstChnPortListHead->pstMffInfo->pMffHalIns);
        MI_RGN_HAL_Deactive(pstChnPortListHead->pstMffInfo->pMffHalIns);
    }
}

static MI_S32 _MI_RGN_MFF_BufDeinit(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

    if (!pstMffInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstMffInfo->pstMffCmdBufLhd->pstBufListOps->fpDestroyUnusedBuf(pstMffInfo->pstMffCmdBufLhd);
    MI_RGN_COVER_BufDeinit(pstMffInfo->pstCoverInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_MFF_PassDeinit(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_COMMON_MffInfo_t *pstMffInfo = pstChnPortListHead->pstMffInfo;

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

void MI_RGN_MFF_SetEnv(MI_RGN_COMMON_WindowOps_t *pstOps)
{
    pstOps->fpWindowUpdate = _MI_RGN_MFF_WindowUpdate;
    pstOps->fpBufDeinit = _MI_RGN_MFF_BufDeinit;
    pstOps->fpPassDeinit = _MI_RGN_MFF_PassDeinit;
    pstOps->fpDisableHalAll = _MI_RGN_MFF_DisableHalAll;
}
