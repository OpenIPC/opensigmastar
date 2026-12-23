#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "mi_ldc_impl_datatype.h"
#include "inc/mi_ldc_bin_cfg.h"
#include "mi_ldc_blending.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_debug.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "mi_ldc_common.h"
#include "../../interface/include/ldc/mi_ldc_internal.h"

#define LDC_VIEW_RES_NUM 2
#define LDC_MAX_VIEW_NUM 16

#define LDC_VIEWRES_LOCK(line)                                         \
    do                                                                 \
    {                                                                  \
        CamOsTsemDown(&pstChnInfo->stViewResMutex);                    \
        LDC_IMPL_BUGON(line, pstChnInfo->stDebug.s32VLockCnt++ != 0);  \
    } while (0)

#define LDC_VIEWRES_UNLOCK(line)                                       \
    do                                                                 \
    {                                                                  \
        LDC_IMPL_BUGON(line, --pstChnInfo->stDebug.s32VLockCnt != 0);  \
        CamOsTsemUp(&pstChnInfo->stViewResMutex);                      \
    } while (0)

extern MI_S32              mi_ldc_Reset(MI_U32 u32DevId);
extern MI_S32              mi_ldc_Prepare(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask, MI_SYS_WindowRect_t *pstInputRect);
extern mi_sys_TaskStatus_e mi_ldc_Process(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask, mi_ldc_ChnParam_t *pstChnParam);
extern MI_S32              mi_ldc_Barrier(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask);
extern MI_S32              mi_ldc_NotifyFrameDone(MI_U32 u32DevId, MI_U32 u32ChnId, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask);

static inline MI_S32 _MI_LDC_DRV_InvalidViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstLdcViewInfo)
{
    LDC_IMPL_BUGON(60, pstLdcViewInfo == NULL);

    if (pstLdcViewInfo->pVirAddr)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, pstLdcViewInfo, TRUE);
    }

    memset(pstLdcViewInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_DRV_UpdateViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstLdcViewInfo, MI_LDC_IMPL_MmaBuf_t *pstSrcInfo)
{
    LDC_IMPL_BUGON(75, pstLdcViewInfo == NULL);

    if (pstLdcViewInfo->pVirAddr)
    {
        _MI_LDC_DRV_InvalidViewInfo(pstChnInfo, pstLdcViewInfo);
    }

    *pstLdcViewInfo = *pstSrcInfo;
    memset(pstSrcInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_DRV_InValidateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_U32 u32Index;

    LDC_IMPL_BUGON(92, pstViewRes == NULL);

    for (u32Index = 0; u32Index < LDC_MAX_VIEW_NUM; u32Index++)
    {
        _MI_LDC_DRV_InvalidViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo);
    }
    _MI_LDC_DRV_InvalidViewInfo(pstChnInfo, &pstViewRes->stRegionInfo);

    memset(pstViewRes, 0, sizeof(MI_LDC_IMPL_ViewRes_t));
    return MI_SUCCESS;
}

MI_S32 MI_LDC_DRV_InvalidateAllViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 u32Index;

    LDC_IMPL_BUGON(108, pstChnInfo == NULL);

    LDC_VIEWRES_LOCK(110);

    for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
    {
        _MI_LDC_DRV_InValidateViewRes(pstChnInfo, &pstChnInfo->stLdcViewRes[u32Index]);
    }

    LDC_VIEWRES_UNLOCK(115);

    return MI_SUCCESS;
}

static MI_BOOL _MI_LDC_DRV_IsMapXValid(MI_LDC_MapX_header_t *pstHeader, MI_U32 u32BufSize)
{
    MI_U64 u64Size;

    if (u32BufSize < sizeof(MI_LDC_MapX_header_t) || pstHeader->u32MapGridBits == 0 || pstHeader->u32LdcImage_w > 0xFFFF || pstHeader->u32LdcImage_h > 0xFFFF)
    {
        return FALSE;
    }

    u64Size = ALIGN(pstHeader->u32LdcImage_w / pstHeader->u32MapGridBits + 1, 32);
    u64Size *= DIV_ROUND_UP(pstHeader->u32LdcImage_h, pstHeader->u32MapGridBits) + 1;
    return u64Size * sizeof(MI_U16) <= u32BufSize - sizeof(MI_LDC_MapX_header_t);
}

MI_S32 MI_LDC_DRV_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Bin_t *pstCfg, MI_U32 u32CfgNum, MI_BOOL bWorkRes)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 u32Index;
    MI_U8                  u8ViewId      = 0;
    MI_LDC_IMPL_MmaBuf_t   stViewBufInfo = {0};
    MI_LDC_BIN_Config_t *  pVirViewBinAddr;
    MI_LDC_IMPL_ViewRes_t *pstViewRes    = NULL;
    MI_LDC_IMPL_ViewRes_t *pstNewViewRes = NULL;

    LDC_IMPL_BUGON(183, pstChnInfo == NULL);

    LDC_VIEWRES_LOCK(185);

    if (bWorkRes)
    {
        for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
        {
            if (pstChnInfo->stLdcViewRes[u32Index].u32Ref == 0)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
                break;
            }
        }
    }
    else
    {
        for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
        {
            if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            {
                pstNewViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
        }
    }

    if (pstViewRes == NULL)
    {
        s32Ret = MI_ERR_LDC_BUSY;
        goto EXIT;
    }

    if (pstNewViewRes && pstNewViewRes->u32Ref == 0)
    {
        _MI_LDC_DRV_InValidateViewRes(pstChnInfo, pstNewViewRes);
        s32Ret = MI_ERR_LDC_BUSY;
        goto EXIT;
    }

    for (u32Index = 0; u32Index < u32CfgNum; u32Index++, pstCfg++)
    {
        stViewBufInfo.phyAddr  = 0;
        stViewBufInfo.pVirAddr = NULL;

        if (pstCfg->stBuf.pVirAddr == NULL || pstCfg->stBuf.u32BufSize == 0)
        {
            LDC_IMPL_ERR(234, "Invalid addr 0x%llx, size:%d \n", pstCfg->stBuf.pVirAddr, pstCfg->stBuf.u32BufSize);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto EXIT_PRINT;
        }

        stViewBufInfo.u32BufSize = pstCfg->stBuf.u32BufSize;
        stViewBufInfo.u32Private = pstCfg->stBuf.u32Private;

        if (pstCfg->stBuf.phyAddr)
        {
            stViewBufInfo.phyAddr  = pstCfg->stBuf.phyAddr;
            stViewBufInfo.pVirAddr = pstCfg->stBuf.pVirAddr;
            pstCfg->stBuf.phyAddr  = 0;
            pstCfg->stBuf.pVirAddr = NULL;
        }
        else
        {
            if (CamOsMemIsUserSpace(pstCfg->stBuf.pVirAddr) == CAM_OS_OK && !access_ok(pstCfg->stBuf.pVirAddr, pstCfg->stBuf.u32BufSize))
            {
                LDC_IMPL_ERR(262, "Invalid addr 0x%px, size:%d \n", pstCfg->stBuf.pVirAddr, pstCfg->stBuf.u32BufSize);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto EXIT_PRINT;
            }

            if (MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-loadbin", &stViewBufInfo, pstCfg->stBuf.u32BufSize, TRUE, FALSE) != MI_SUCCESS)
            {
                LDC_IMPL_ERR(274, "Failed to alloc mem \n");
                s32Ret = MI_ERR_LDC_NULL_PTR;
                goto EXIT_PRINT;
            }

            if (MI_LDC_COMMON_Memcpy(stViewBufInfo.pVirAddr, pstCfg->stBuf.pVirAddr, pstCfg->stBuf.u32BufSize, FALSE) != MI_SUCCESS)
            {
                LDC_IMPL_ERR(282, "Failed to memcpy\n");
                s32Ret = MI_ERR_LDC_NULL_PTR;
                goto EXIT_PRINT;
            }
        }

        pVirViewBinAddr = (MI_LDC_BIN_Config_t *)stViewBufInfo.pVirAddr;
        MI_LDC_COMMON_FlushCache(pVirViewBinAddr, stViewBufInfo.u32BufSize);

        if (pstCfg->eType == E_MI_LDC_GENBIN_TYPE_LDC_MAPXY)
        {
            if (stViewBufInfo.u32BufSize < sizeof(MI_LDC_BIN_Header_t) || pVirViewBinAddr->stMapXy.stHeader.u32Id >= LDC_MAX_VIEW_NUM || pVirViewBinAddr->stMapXy.stHeader.u32NumRuns > (stViewBufInfo.u32BufSize - sizeof(MI_LDC_BIN_Header_t)) / sizeof(MI_LDC_BIN_BlkConfig_t))
            {
                LDC_IMPL_ERR(295, "Invalid view bin, size:%d \n", stViewBufInfo.u32BufSize);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto EXIT_PRINT;
            }
            u8ViewId = pVirViewBinAddr->stMapXy.stHeader.u32Id;

            s32Ret            = _MI_LDC_DRV_UpdateViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo, &stViewBufInfo);
            pstViewRes->eType = E_MI_LDC_MAP_TYPE_MAPXY;
        }
        else if (pstCfg->eType == E_MI_LDC_GENBIN_TYPE_ST_REGION)
        {
            MI_LDC_BLENDING_Param_t stParam = {0};
            MI_LDC_BIN_Config_t *   pstLdcViewBin;

            s32Ret = _MI_LDC_DRV_UpdateViewInfo(pstChnInfo, &pstViewRes->stRegionInfo, &stViewBufInfo);
            if (s32Ret == MI_SUCCESS)
            {
                pstLdcViewBin             = (MI_LDC_BIN_Config_t *)pstViewRes->stRegionInfo.pVirAddr;
                stParam.u32BlendingWidth  = pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16Width;
                stParam.u32BlendingHeight = pstLdcViewBin->stMapXy.stHeader.stLdcOutputImage.u16Height;
                s32Ret                    = MI_LDC_BLENDING_Init(pstChnInfo, &pstChnInfo->stInternalChnAttr, &stParam);
            }
            pstViewRes->eType = E_MI_LDC_MAP_TYPE_MAPXY;
        }
        else if (pstCfg->eType == E_MI_LDC_GENBIN_TYPE_LDC_MAPX)
        {
            if (!_MI_LDC_DRV_IsMapXValid(&pVirViewBinAddr->stMapX.stHeader, stViewBufInfo.u32BufSize))
            {
                LDC_IMPL_ERR(320, "Invalid mapx bin, size:%d \n", stViewBufInfo.u32BufSize);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto EXIT_PRINT;
            }
            pstViewRes->eType = E_MI_LDC_MAP_TYPE_MAPX;
            s32Ret            = _MI_LDC_DRV_UpdateViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo, &stViewBufInfo);
        }
        else
        {
            s32Ret = MI_ERR_LDC_FAIL;
        }

        if (s32Ret == MI_ERR_LDC_BUSY)
        {
            goto EXIT;
        }
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_PRINT;
        }
    }

    pstViewRes->s32ViewNum = 0;
    for (u32Index = 0; u32Index < u32CfgNum; u32Index++)
    {
        if (pstViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.phyAddr)
        {
            pstViewRes->s32ViewNum++;
        }
    }

    pstViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_2;

    LDC_VIEWRES_UNLOCK(353);
    return MI_SUCCESS;

EXIT_PRINT:
    LDC_IMPL_ERR(360, "va: 0x%px pa:0x%px s32Ret: 0x%px \n", stViewBufInfo.pVirAddr, stViewBufInfo.phyAddr, s32Ret);

EXIT:
    if (stViewBufInfo.phyAddr)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, &stViewBufInfo, TRUE);
    }

    if (pstViewRes && pstViewRes->u32Ref == 0)
    {
        _MI_LDC_DRV_InValidateViewRes(pstChnInfo, pstViewRes);
    }

    LDC_VIEWRES_UNLOCK(370);
    return s32Ret;
}

MI_U32 MI_LDC_DRV_UpdateViewResScore(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts)
{
    MI_U32                 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstOldViewRes  = NULL;
    MI_LDC_IMPL_ViewRes_t *pstCurViewRes  = NULL;
    MI_LDC_IMPL_ViewRes_t *pstWorkViewRes = NULL;

    LDC_IMPL_BUGON(382, pstChnInfo == NULL);

    LDC_VIEWRES_LOCK(386);

    for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_1)
        {
            pstOldViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        }
        else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
        {
            pstCurViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        }
    }

    pstWorkViewRes = (pstOldViewRes && pstOldViewRes->u32Ref) ? pstOldViewRes : pstCurViewRes;
    LDC_IMPL_BUGON(400, pstWorkViewRes == NULL);
    LDC_IMPL_BUGON(401, pstWorkViewRes->u32Ref == 0);

    pstWorkViewRes->u32Ref--;

    if (pstOldViewRes)
    {
        if (pstOldViewRes->u64Pts <= u64Pts && pstOldViewRes->u32Ref == 0 && pstCurViewRes)
        {
            _MI_LDC_DRV_InValidateViewRes(pstChnInfo, pstOldViewRes);
            pstCurViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_1;
        }
    }
    else if (pstCurViewRes)
    {
        pstCurViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_1;
    }

    LDC_VIEWRES_UNLOCK(422);
    return MI_SUCCESS;
}

MI_LDC_IMPL_ViewRes_t *MI_LDC_DRV_GetAndSetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_BufInfo_t *     pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_U64                 u64Pts     = pstBufInfo->u64Pts;
    MI_U32                 u32ResIndex;
    MI_U32                 u32PlaneIndex;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstViewResTmp;
    MI_LDC_BIN_Config_t *  pstLdcViewBin;
    MI_SYS_WindowRect_t    stHoriBufWin = {0};
    MI_SYS_WindowRect_t    stVertBufWin = {0};

    LDC_IMPL_BUGON(435, pstChnInfo == NULL);

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        stHoriBufWin.u16Width  = pstBufInfo->stFrameData.u16Width;
        stHoriBufWin.u16Height = pstBufInfo->stFrameData.u16Height;
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        stVertBufWin.u16Width = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        for (u32PlaneIndex = 0; u32PlaneIndex < pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; u32PlaneIndex++)
        {
            if (stVertBufWin.u16Width != pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneIndex].u16Width)
            {
                LDC_IMPL_ERR(452, "width plane0: %d, plane%d: %d must be equal\n", stVertBufWin.u16Width, u32PlaneIndex, pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneIndex].u16Width);
                return NULL;
            }
            stHoriBufWin.u16Width += stVertBufWin.u16Width;
        }

        stHoriBufWin.u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
        for (u32PlaneIndex = 0; u32PlaneIndex < pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum; u32PlaneIndex++)
        {
            stVertBufWin.u16Height += stHoriBufWin.u16Height;
            if (stHoriBufWin.u16Height != pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneIndex].u16Height)
            {
                LDC_IMPL_ERR(470, "height plane0: %d, plane%d: %d must be equal\n", stHoriBufWin.u16Height, u32PlaneIndex, pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneIndex].u16Height);
                return NULL;
            }
        }
    }

    for (u32ResIndex = 0; u32ResIndex < LDC_VIEW_RES_NUM; u32ResIndex++)
    {
        pstViewResTmp = &pstChnInfo->stLdcViewRes[u32ResIndex];
        if (pstViewResTmp->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
        {
            continue;
        }

        pstLdcViewBin = (MI_LDC_BIN_Config_t *)pstViewResTmp->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        if (pstLdcViewBin == NULL)
        {
            continue;
        }

        if (pstViewResTmp->eType == E_MI_LDC_MAP_TYPE_MAPXY)
        {
            if (pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Width == stHoriBufWin.u16Width && pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Height == stHoriBufWin.u16Height)
            {
                if (pstViewRes == NULL || pstViewResTmp->eScore > pstViewRes->eScore)
                {
                    pstViewRes = pstViewResTmp;
                }
            }

            if (pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Width == stVertBufWin.u16Width && pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Height == stVertBufWin.u16Height)
            {
                if (pstViewRes == NULL || pstViewResTmp->eScore > pstViewRes->eScore)
                {
                    pstViewRes = pstViewResTmp;
                }
            }
        }
        else if (pstViewResTmp->eType == E_MI_LDC_MAP_TYPE_MAPX)
        {
            if (pstViewRes == NULL || pstViewResTmp->eScore > pstViewRes->eScore)
            {
                pstViewRes = pstViewResTmp;
            }
        }
        else
        {
            LDC_IMPL_ERR(522, "not support map type:%d now\n\n", pstViewResTmp->eType);
        }
    }

    if (pstViewRes == NULL)
    {
        LDC_IMPL_ERR(528, "fail get view res\n");
        return NULL;
    }

    pstViewRes->u64Pts = u64Pts;
    pstViewRes->u32Ref++;

    return pstViewRes;
}

MI_LDC_IMPL_ViewRes_t *MI_LDC_DRV_GetViewResByPts(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64CurPts)
{
    MI_U32                 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pView;

    LDC_IMPL_BUGON(545, pstChnInfo == NULL);

    LDC_VIEWRES_LOCK(546);

    for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
    {
        pView = &pstChnInfo->stLdcViewRes[u32Index];
        if (pView->eScore != E_MI_LDC_VIEW_RES_SCORE_INV && pView->u64Pts >= u64CurPts)
        {
            if (pstViewRes == NULL || pView->u64Pts < pstViewRes->u64Pts)
            {
                pstViewRes = pView;
            }
        }
    }

    if (pstViewRes == NULL)
    {
        LDC_IMPL_ERR(564, "No Suitable Res: CurPts:%llu \n", u64CurPts);
    }
    else
    {
        for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
        {
            pView = &pstChnInfo->stLdcViewRes[u32Index];
            if (pstViewRes->u64Pts == u64CurPts && pView->u64Pts == u64CurPts && pView->eScore > pstViewRes->eScore)
            {
                pstViewRes = pView;
            }
        }
    }

    LDC_VIEWRES_UNLOCK(581);
    return pstViewRes;
}

MI_LDC_IMPL_ViewRes_t *MI_LDC_DRV_GetNewViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32                 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    LDC_IMPL_BUGON(590, pstChnInfo == NULL);

    CamOsTsemDown(&pstChnInfo->stViewResMutex);
    LDC_IMPL_BUGON(591, pstChnInfo->stDebug.s32VLockCnt != 0);

    for (u32Index = 0; u32Index < LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore != E_MI_LDC_VIEW_RES_SCORE_INV)
        {
            pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        }
    }

    CamOsTsemUp(&pstChnInfo->stViewResMutex);
    return pstViewRes;
}

MI_S32 MI_LDC_DRV_RegisterIspCallBack(void)
{
    MI_S32 s32Ret      = MI_SUCCESS;
    MI_U32 u32IspDevId = 0;

    s32Ret |= mi_isp_RegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCRESET, mi_ldc_Reset);
    s32Ret |= mi_isp_RegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCPREPARE, mi_ldc_Prepare);
    s32Ret |= mi_isp_RegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCPROCESS, mi_ldc_Process);
    s32Ret |= mi_isp_RegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCBARRIER, mi_ldc_Barrier);
    s32Ret |= mi_isp_RegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCNOTIFYFD, mi_ldc_NotifyFrameDone);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(770, "mi_isp_RegisterLdcFuncCB failed, dev %d\n", u32IspDevId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_LDC_DRV_UnRegisterIspCallBack(void)
{
    MI_S32 s32Ret      = MI_SUCCESS;
    MI_U32 u32IspDevId = 0;

    s32Ret |= mi_isp_UnRegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCRESET);
    s32Ret |= mi_isp_UnRegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCPREPARE);
    s32Ret |= mi_isp_UnRegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCPROCESS);
    s32Ret |= mi_isp_UnRegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCBARRIER);
    s32Ret |= mi_isp_UnRegisterLdcFuncCB(u32IspDevId, E_MI_ISP_CBFUNC_LDCNOTIFYFD);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(794, "mi_isp_UnRegisterLdcFuncCB failed, dev %d\n", u32IspDevId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}
