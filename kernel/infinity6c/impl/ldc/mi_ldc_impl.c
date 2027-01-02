#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "../../interface/include/ldc/mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "inc/mi_ldc_bin_cfg.h"
#include "mi_ldc_blending.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_modparam.h"
#include "mi_ldc_drv.h"
#include "mi_ldc_common.h"

#define LDC_DEV_MAGIC              0x56577724
#define LDC_CHN_MAGIC              0x56588888
#define LDC_MOD_MAGIC              0x56566666
#define LDC_MOD_MAGIC_EXTERNAL     0x56533333

#define LDC_MAX_DEV_NUM            1
#define LDC_MAX_CHN_NUM            16
#define LDC_SET_CONFIG_RETRY       100
#define LDC_SET_CONFIG_SLEEP_MS    2
#define LDC_STOP_RETRY             500
#define LDC_STOP_SLEEP_MS          10

#define LDC_DEVCFG_IRQ_NUM         0
#define LDC_DEVCFG_CMDQ_LEN        1

#define LDC_MOD_IS_INIT(pstModRes) ((pstModRes)->u32InitCnt != 0 && ((pstModRes)->u32MagicNumber == LDC_MOD_MAGIC_EXTERNAL || (pstModRes)->u32MagicNumber == LDC_MOD_MAGIC))
#define LDC_MMABUF_VALID(pstBuf)   ((pstBuf)->phyAddr != 0 && (pstBuf)->u32BufSize != 0)

MI_LDC_IMPL_ModRes_t g_stLdcModRes;

CamProcEntry_t *MI_DEVICE_GetSelfDir_ldc(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);
MI_S32          MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32          MI_LDC_IMPL_InitExternal(void);
MI_S32          MI_LDC_IMPL_DeInit(void);

static void _MI_LDC_IMPL_IsrProc(MI_U32 nIrq, void *data)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)data;
    MHAL_LDC_DEV_HANDLE    hHandle    = pstDevInfo->hLdcHandle;
    MI_S32                 ret;

    LDC_IMPL_BUGON(108, pstDevInfo->u32LdcIrqNum != nIrq);

    ret = MHAL_LDC_IsrProc(hHandle);
    if (ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(113, "Mhal Isr Trigger Failed, ret:%d\n", ret);
        return;
    }

    pstDevInfo->u32IsrCnt++;
    pstDevInfo->u32BlockDoneCnt++;
    CamOsGetMonotonicTime(&pstDevInfo->stIsrDoneTime);

    if (pstDevInfo->pstLdcCmdQInf == NULL)
    {
        pstDevInfo->bIsrTrigger = TRUE;
        CamOsConditionWakeUpAll(&pstDevInfo->stCompletion);
    }

    if (pstDevInfo->u32BlockDoneCnt >= pstDevInfo->u32LdcTotalBlkNum)
    {
        pstDevInfo->u32BlockDoneCnt = 0;
        pstDevInfo->u32FrameDoneCnt++;
    }
}

MI_S32 MI_LDC_IMPL_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32ConfigSize)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_S32                 s32Ret      = MI_SUCCESS;
    MI_LDC_GENBIN_Bin_t    stCfgArray  = {0};
    MI_S32                 s32RetryCnt = LDC_SET_CONFIG_RETRY;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(161, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    stCfgArray.stBuf.pVirAddr   = pCfgViraddr;
    stCfgArray.stBuf.u32BufSize = u32ConfigSize;

    while (1)
    {
        LDC_CHN_WLOCK(168, pstChnInfo);
        s32Ret = MI_LDC_DRV_UpdateViewRes(pstChnInfo, &stCfgArray, 1, TRUE);
        if (s32Ret != MI_ERR_LDC_BUSY || s32RetryCnt-- == 0)
        {
            break;
        }
        LDC_CHN_WUNLOCK(173, pstChnInfo);
        CamOsMsSleepInterruptible(LDC_SET_CONFIG_SLEEP_MS);
    }

    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(179, "Failed to Set Config Retry: %dms Ret: 0x%px\n", LDC_SET_CONFIG_RETRY * LDC_SET_CONFIG_SLEEP_MS, s32Ret);
    }

    LDC_CHN_WUNLOCK(184, pstChnInfo);
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_IMPL_MmaBuf_t *pstCfg, MI_U32 u32CfgNum)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_S32                 s32Index;
    MI_LDC_GENBIN_Bin_t *  pstBinCfg;
    MI_S32                 s32RetryCnt = LDC_SET_CONFIG_RETRY;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(203, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    pstBinCfg = CamOsMemCalloc(u32CfgNum, sizeof(MI_LDC_GENBIN_Bin_t));
    if (pstBinCfg == NULL)
    {
        LDC_IMPL_ERR(210, "dev %d chn %d CamOsMemCalloc\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    for (s32Index = 0; s32Index < u32CfgNum; s32Index++)
    {
        pstBinCfg[s32Index].stBuf = pstCfg[s32Index];
    }

    while (1)
    {
        LDC_CHN_WLOCK(220, pstChnInfo);
        s32Ret = MI_LDC_DRV_UpdateViewRes(pstChnInfo, pstBinCfg, u32CfgNum, FALSE);
        if (s32Ret != MI_ERR_LDC_BUSY || s32RetryCnt-- == 0)
        {
            break;
        }
        LDC_CHN_WUNLOCK(225, pstChnInfo);
        CamOsMsSleepInterruptible(LDC_SET_CONFIG_SLEEP_MS);
    }

    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(231, "Set Config ERR,Retry: %dms Ret: 0x%px\n", LDC_SET_CONFIG_RETRY * LDC_SET_CONFIG_SLEEP_MS, s32Ret);
    }

    CamOsMemRelease(pstBinCfg);
    LDC_CHN_WUNLOCK(240, pstChnInfo);
    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_UnSetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstTmpChnAttr)
{
    MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr = pstTmpChnAttr ? pstTmpChnAttr : &pstChnInfo->stInternalChnAttr;

    while (LDC_MMABUF_VALID(&pstInerChnAttr->stConfigBuf))
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, &pstInerChnAttr->stConfigBuf, TRUE);
        memset(&pstInerChnAttr->stConfigBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }

    if (pstInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        while (LDC_MMABUF_VALID(&pstInerChnAttr->stDispMapInfo_X))
        {
            MI_LDC_COMMON_MemFree(pstChnInfo, &pstInerChnAttr->stDispMapInfo_X, TRUE);
            memset(&pstInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
        while (LDC_MMABUF_VALID(&pstInerChnAttr->stDispMapInfo_Y))
        {
            MI_LDC_COMMON_MemFree(pstChnInfo, &pstInerChnAttr->stDispMapInfo_Y, TRUE);
            memset(&pstInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
    }
    else if (pstInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
    {
        while (LDC_MMABUF_VALID(&pstInerChnAttr->stCalibInfo))
        {
            MI_LDC_COMMON_MemFree(pstChnInfo, &pstInerChnAttr->stCalibInfo, TRUE);
            memset(&pstInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
    }

    memset(pstInerChnAttr, 0, sizeof(MI_LDC_IMPL_ChnAttr_t));

    if (pstTmpChnAttr == NULL)
    {
        MI_LDC_GENBIN_LibDeInit(pstChnInfo);
        MI_LDC_DRV_InvalidateAllViewRes(pstChnInfo);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_TryInitAlgo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr)
{
    MI_S32                 s32Ret        = MI_SUCCESS;
    MI_S32                 s32SliceNum   = 0;
    MI_BOOL                bUpdateScreen = FALSE;
    MI_LDC_GENBIN_Param_t *pstParam      = NULL;
    MI_LDC_GENBIN_Bin_t *  pstConfig     = NULL;

    LDC_IMPL_BUGON(305, pstInerChnAttr->eMode == MI_LDC_WORKMODE_LUT);

    pstParam = CamOsMemCalloc(1, sizeof(MI_LDC_GENBIN_Param_t));
    if (pstParam == NULL)
    {
        LDC_IMPL_ERR(310, "faild to CamOsMemAlloc pstParam\n");
        return MI_ERR_LDC_NOMEM;
    }

    if (pstInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        pstParam->u16UserSliceNum = pstInerChnAttr->u16UserSliceNum;
    }

    LDC_CHN_WLOCK(319, pstChnInfo);

    s32Ret = MI_LDC_GENBIN_UpdateCfg(pstChnInfo, pstInerChnAttr, pstParam, &pstConfig, &s32SliceNum, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(323, "failed to Update Cfg\n");
        LDC_CHN_WUNLOCK(324, pstChnInfo);
        goto EXIT;
    }

    pstInerChnAttr->bCfgUpdated = s32SliceNum ? TRUE : pstInerChnAttr->bCfgUpdated;
    LDC_CHN_WUNLOCK(344, pstChnInfo);

    MI_LDC_GENBIN_PutBins(pstChnInfo, &pstConfig, s32SliceNum);

EXIT:
    CamOsMemRelease(pstParam);
    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_SetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_ChnAttr_t *pstUsrChnAttr, MI_LDC_ChnParam_t *pstUsrChnParam)
{
    MI_S32                        s32Ret            = MI_SUCCESS;
    MI_LDC_IMPL_ChnAttr_t *       pstTmpInerChnAttr = NULL;
    MI_LDC_IMPL_ChnAttr_t *       pstCurInerChnAttr = &pstChnInfo->stInternalChnAttr;
    MI_LDC_DisplacementMapInfo_t *pstDispMapInfo    = NULL;
    MI_LDC_SensorCalibInfo_t *    pstCalibInfo      = NULL;
    void *                        pConfigAddr       = NULL;
    MI_U32                        u32ConfigSize     = 0;
    MI_BOOL                       bIsRtos           = FALSE;

    if (pstChnInfo == NULL || (pstUsrChnAttr == NULL && pstUsrChnParam == NULL))
    {
        LDC_IMPL_ERR(395, "Invalid Param: 0x%px 0x%px 0x%px\n", pstChnInfo, pstUsrChnAttr, pstUsrChnParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    pstTmpInerChnAttr = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_ChnAttr_t));
    if (pstTmpInerChnAttr == NULL)
    {
        LDC_IMPL_ERR(402, "failed to alloc A pstTmpInerChnAttr\n");
        return MI_ERR_LDC_NOMEM;
    }
    memcpy(pstTmpInerChnAttr, pstCurInerChnAttr, sizeof(MI_LDC_IMPL_ChnAttr_t));

    if (pstUsrChnAttr)
    {
        if (pstUsrChnAttr->eMode)
        {
            pstTmpInerChnAttr->eMode = pstUsrChnAttr->eMode;
        }
        if (pstTmpInerChnAttr->eMode != MI_LDC_WORKMODE_LDC)
        {
            LDC_IMPL_ERR(425, "chip only support ldc mode\n");
            if (!pstUsrChnAttr->eMode)
            {
                goto SUCCESS;
            }
            s32Ret = MI_ERR_LDC_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstUsrChnAttr->eInfoType)
        {
            if (pstTmpInerChnAttr->eInfoType != pstUsrChnAttr->eInfoType)
            {
                memset(&pstTmpInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
                memset(&pstTmpInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            }
            pstTmpInerChnAttr->eInfoType = pstUsrChnAttr->eInfoType;
        }
        pConfigAddr    = pstUsrChnAttr->pConfigAddr;
        u32ConfigSize  = pstUsrChnAttr->u32ConfigSize;
        pstDispMapInfo = &pstUsrChnAttr->stDispMapInfo;
        pstCalibInfo   = &pstUsrChnAttr->stCalibInfo;
    }
    else
    {
        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_LUT)
        {
            goto SUCCESS;
        }
        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
        {
            if (pstTmpInerChnAttr->u16UserSliceNum == 0 || pstTmpInerChnAttr->u16UserSliceNum > 16)
            {
                LDC_IMPL_ERR(486, "Invalid SliceNum:%d \n", pstTmpInerChnAttr->u16UserSliceNum);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (pstUsrChnParam->bUseProjection3x3Matrix)
            {
                MI_S32 i;

                for (i = 0; i < 9; i++)
                {
                    pstTmpInerChnAttr->as32Projection3x3Matrix[i] = pstUsrChnParam->as32Projection3x3Matrix[i];
                }
            }
            if (pstUsrChnParam->bUseProjection3x3Matrix)
            {
                pstTmpInerChnAttr->bUseProjection3x3Matrix = pstUsrChnParam->bUseProjection3x3Matrix;
            }
        }
        pConfigAddr    = pstUsrChnParam->pConfigAddr;
        u32ConfigSize  = pstUsrChnParam->u32ConfigSize;
        pstDispMapInfo = &pstUsrChnParam->stDispMapInfo;
        pstCalibInfo   = &pstUsrChnParam->stCalibInfo;
    }

    if (pConfigAddr && u32ConfigSize)
    {
        if (u32ConfigSize == 0xFFFFFFFF)
        {
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto FAIL;
        }
        s32Ret = MI_LDC_COMMON_MemAlloc(pstChnInfo, "config_buf", &pstTmpInerChnAttr->stConfigBuf, u32ConfigSize + 1, TRUE, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_ERR(530, "failed to alloc mem:%s\n", "config_buf");
            goto FAIL;
        }
        s32Ret = MI_LDC_COMMON_Memcpy(pstTmpInerChnAttr->stConfigBuf.pVirAddr, pConfigAddr, u32ConfigSize, bIsRtos);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_ERR(549, "failed to copy from user\n");
            goto FAIL;
        }
        ((char *)pstTmpInerChnAttr->stConfigBuf.pVirAddr)[u32ConfigSize] = 0;
    }

    if (pstTmpInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        if (pstDispMapInfo->pXmapAddr && pstDispMapInfo->u32XmapSize)
        {
            s32Ret = MI_LDC_COMMON_MemAlloc(pstChnInfo, "dispmap_x", &pstTmpInerChnAttr->stDispMapInfo_X, pstDispMapInfo->u32XmapSize, TRUE, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(535, "failed to alloc mem:%s\n", "dispmap_x");
                goto FAIL;
            }
            s32Ret = MI_LDC_COMMON_Memcpy(pstTmpInerChnAttr->stDispMapInfo_X.pVirAddr, pstDispMapInfo->pXmapAddr, pstDispMapInfo->u32XmapSize, bIsRtos);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(549, "failed to copy from user\n");
                goto FAIL;
            }
        }
        if (pstDispMapInfo->pYmapAddr && pstDispMapInfo->u32YmapSize)
        {
            s32Ret = MI_LDC_COMMON_MemAlloc(pstChnInfo, "dispmap_y", &pstTmpInerChnAttr->stDispMapInfo_Y, pstDispMapInfo->u32YmapSize, TRUE, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(537, "failed to alloc mem:%s\n", "dispmap_y");
                goto FAIL;
            }
            s32Ret = MI_LDC_COMMON_Memcpy(pstTmpInerChnAttr->stDispMapInfo_Y.pVirAddr, pstDispMapInfo->pYmapAddr, pstDispMapInfo->u32YmapSize, bIsRtos);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(549, "failed to copy from user\n");
                goto FAIL;
            }
        }
    }
    else if (pstTmpInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
    {
        if (pstCalibInfo->pCalibPolyBinAddr && pstCalibInfo->u32CalibPolyBinSize)
        {
            s32Ret = MI_LDC_COMMON_MemAlloc(pstChnInfo, "sensorcalib", &pstTmpInerChnAttr->stCalibInfo, pstCalibInfo->u32CalibPolyBinSize, TRUE, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(541, "failed to alloc mem:%s\n", "sensorcalib");
                goto FAIL;
            }
            s32Ret = MI_LDC_COMMON_Memcpy(pstTmpInerChnAttr->stCalibInfo.pVirAddr, pstCalibInfo->pCalibPolyBinAddr, pstCalibInfo->u32CalibPolyBinSize, bIsRtos);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(549, "failed to copy from user\n");
                goto FAIL;
            }
        }
    }
    else
    {
        LDC_IMPL_ERR(545, "no support such map mode:%d\n", pstTmpInerChnAttr->eInfoType);
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto FAIL;
    }

    s32Ret = _MI_LDC_IMPL_TryInitAlgo(pstChnInfo, pstTmpInerChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        if (pstTmpInerChnAttr->stConfigBuf.phyAddr == pstCurInerChnAttr->stConfigBuf.phyAddr)
        {
            memset(&pstCurInerChnAttr->stConfigBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
        if (pstCurInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
        {
            if (pstTmpInerChnAttr->stDispMapInfo_X.phyAddr == pstCurInerChnAttr->stDispMapInfo_X.phyAddr)
            {
                memset(&pstCurInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            }
            if (pstTmpInerChnAttr->stDispMapInfo_Y.phyAddr == pstCurInerChnAttr->stDispMapInfo_Y.phyAddr)
            {
                memset(&pstCurInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            }
        }
        else if (pstCurInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
        {
            if (pstTmpInerChnAttr->stCalibInfo.phyAddr == pstCurInerChnAttr->stCalibInfo.phyAddr)
            {
                memset(&pstCurInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            }
        }
        else
        {
            LDC_IMPL_ERR(615, "no support such map mode:%d\n", pstCurInerChnAttr->eInfoType);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        }

        _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, pstCurInerChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        goto SUCCESS;
    }

FAIL:
    if (pstTmpInerChnAttr->stConfigBuf.phyAddr == pstCurInerChnAttr->stConfigBuf.phyAddr)
    {
        memset(&pstTmpInerChnAttr->stConfigBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }
    if (pstTmpInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        if (pstTmpInerChnAttr->stDispMapInfo_X.phyAddr == pstCurInerChnAttr->stDispMapInfo_X.phyAddr)
        {
            memset(&pstTmpInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
        if (pstTmpInerChnAttr->stDispMapInfo_Y.phyAddr == pstCurInerChnAttr->stDispMapInfo_Y.phyAddr)
        {
            memset(&pstTmpInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
    }
    else if (pstTmpInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
    {
        if (pstTmpInerChnAttr->stCalibInfo.phyAddr == pstCurInerChnAttr->stCalibInfo.phyAddr)
        {
            memset(&pstTmpInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }
    }
    else
    {
        LDC_IMPL_ERR(581, "no support such map mode:%d\n", pstTmpInerChnAttr->eInfoType);
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
    }
    _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, pstTmpInerChnAttr);
    goto EXIT;

SUCCESS:
    s32Ret = MI_SUCCESS;
    memcpy(pstCurInerChnAttr, pstTmpInerChnAttr, sizeof(MI_LDC_IMPL_ChnAttr_t));

EXIT:
    CamOsMemRelease(pstTmpInerChnAttr);
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_GetChnAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo     = NULL;
    MI_LDC_IMPL_ChnAttr_t *pstInerChannel = NULL;
    MI_S32                 i;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(644, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    LDC_CHN_RLOCK(647, pstChnInfo);

    pstInerChannel                      = &pstChnInfo->stInternalChnAttr;
    pstChnAttr->eMode                   = pstInerChannel->eMode;
    pstChnAttr->bUseProjection3x3Matrix = pstInerChannel->bUseProjection3x3Matrix;
    for (i = 0; i < 9; i++)
    {
        pstChnAttr->as32Projection3x3Matrix[i] = pstInerChannel->as32Projection3x3Matrix[i];
    }
    pstChnAttr->u16UserSliceNum = pstInerChannel->u16UserSliceNum;
    pstChnAttr->u16FocalLength  = pstInerChannel->u16FocalLength;
    pstChnAttr->eInfoType       = pstInerChannel->eInfoType;

    LDC_CHN_RUNLOCK(656, pstChnInfo);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(669, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    return _MI_LDC_IMPL_SetChnAttr(pstChnInfo, NULL, pstChnParam);
}

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    LDC_IMPL_ERR(797, "No Support This Function\n");
    return MI_ERR_LDC_BUSY;
}

static inline MI_S32 _MI_LDC_IMPL_StartChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal, MI_SYS_ChnPort_t *pstAttachChnPort)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    MI_LDC_COMMON_GetLdcModParam();

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(816, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(822, "Invalid channel id: %d.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (pstAttachChnPort)
    {
        s32Ret = MI_LDC_COMMON_GetLdcAttachedChn(devId, chnId, pstAttachChnPort, NULL);
        if (s32Ret != MI_ERR_LDC_FAIL)
        {
            LDC_IMPL_WARN(831, "Isp dev:%d chn id: %d has been attached.\n", devId, pstAttachChnPort->u32ChnId);
            return s32Ret;
        }
    }

    LDC_CHN_WLOCK(836, pstChnInfo);

    if (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START)
    {
        LDC_IMPL_WARN(839, "channel %d, have start \n", chnId);
        LDC_CHN_WUNLOCK(840, pstChnInfo);
        return MI_SUCCESS;
    }

    if (pstAttachChnPort)
    {
        pstChnInfo->bAttached         = TRUE;
        pstChnInfo->stAttachedChnPort = *pstAttachChnPort;
    }
    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_START;

    LDC_CHN_WUNLOCK(850, pstChnInfo);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    LDC_IMPL_WARN(893, "no support this function\n\n");
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_StartChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    LDC_IMPL_WARN(903, "no support this function\n\n");
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    return _MI_LDC_IMPL_StartChannelWrap(devId, chnId, TRUE, pstChnPort);
}

static inline MI_S32 _MI_LDC_IMPL_StopChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal, MI_SYS_ChnPort_t *pstAttachChnPort)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32                 u32AtomCnt = LDC_STOP_RETRY;

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(932, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(938, "chn %d not created.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (pstAttachChnPort)
    {
        s32Ret = MI_LDC_COMMON_GetLdcAttachedChn(devId, chnId, pstAttachChnPort, NULL);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_ERR(947, "Cannot find matched attach Channel:%d %d, %d %d, ret:0x%x.\n", devId, chnId, pstAttachChnPort->u32DevId, pstAttachChnPort->u32ChnId, s32Ret);
            return MI_ERR_LDC_BUSY;
        }
    }

    LDC_CHN_WLOCK(953, pstChnInfo);

    if (pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        LDC_IMPL_WARN(956, "channel %d, not start \n", chnId);
        LDC_CHN_WUNLOCK(957, pstChnInfo);
        return MI_SUCCESS;
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_STOP;

    while (CamOsAtomicRead(&pstChnInfo->stAtomTask) != 0)
    {
        if (u32AtomCnt-- == 0)
        {
            LDC_IMPL_WARN(970, "try 5s, mhal not return buffer, or maybe LDC always can get buffer\n");
            break;
        }
        LDC_CHN_WUNLOCK(973, pstChnInfo);
        CamOsMsSleep(LDC_STOP_SLEEP_MS);
        LDC_CHN_WLOCK(975, pstChnInfo);
    }

    pstChnInfo->bAttached = FALSE;
    LDC_CHN_WUNLOCK(979, pstChnInfo);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    LDC_IMPL_WARN(996, "no support this function\n\n");
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_StopChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    LDC_IMPL_WARN(1006, "no support this function\n\n");
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    return _MI_LDC_IMPL_StopChannelWrap(devId, chnId, TRUE, pstChnPort);
}

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_U8                  u8Port     = 0;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1034, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(1038, pstChnInfo);

    if (pstChnInfo->stInternalChnAttr.eMode != MI_LDC_WORKMODE_LUT)
    {
        pstLdcViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);
        if (pstLdcViewRes == NULL || pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr == NULL)
        {
            pstGetOutputAttr->u16Width  = 0;
            pstGetOutputAttr->u16Height = 0;
            pstGetOutputAttr->ePixelFmt = 0;
        }
        else
        {
            MI_LDC_BIN_Config_t *      pstViewInfo    = (MI_LDC_BIN_Config_t *)pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
            MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8Port];

            pstGetOutputAttr->u16Width  = pstViewInfo->stMapXy.stHeader.stSclOutImage.u16Width;
            pstGetOutputAttr->u16Height = pstViewInfo->stMapXy.stHeader.stSclOutImage.u16Height;
            pstGetOutputAttr->ePixelFmt = pstOutPortInfo->stPortMode.ePixelFmt;
        }
    }

    LDC_CHN_RUNLOCK(1065, pstChnInfo);
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes;
    MI_LDC_BIN_Config_t *  pstLdcViewBin;

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1134, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(1138, pstChnInfo);

    pstLdcViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);
    if (pstLdcViewRes == NULL)
    {
        s32Ret = MI_ERR_LDC_NULL_PTR;
        goto EXIT;
    }

    pstLdcViewBin = (MI_LDC_BIN_Config_t *)pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (pstLdcViewBin == NULL)
    {
        LDC_IMPL_ERR(1149, "chn %d, viewid 0, table info null \n", chnId);
        s32Ret = MI_ERR_LDC_NULL_PTR;
        goto EXIT;
    }

    if (pstSrcRect == NULL)
    {
        LDC_IMPL_ERR(1156, "chn %d, param null \n", chnId);
        s32Ret = MI_ERR_LDC_NULL_PTR;
        goto EXIT;
    }

    pstSrcRect->u16X      = pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16StartX;
    pstSrcRect->u16Y      = pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16StartY;
    pstSrcRect->u16Width  = pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Width;
    pstSrcRect->u16Height = pstLdcViewBin->stMapXy.stHeader.stLdcInputImage.u16Height;

EXIT:
    LDC_CHN_RUNLOCK(1169, pstChnInfo);
    return s32Ret;
}

static inline MI_S32 _MI_LDC_IMPL_UnRegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    return mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
}

static inline MI_S32 _MI_LDC_IMPL_RegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId)
{
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;

    MI_LDC_COMMON_GetLdcModParam();

    pstModInfo = CamOsMemCalloc(1, sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        LDC_IMPL_ERR(1186, "failed to calloc modinfo\n");
        return MI_ERR_LDC_NOMEM;
    }

    pstModInfo->eModuleId     = E_MI_MODULE_ID_LDC;
    pstModInfo->u32DevChnNum  = 0;
    pstModInfo->u32DevPassNum = 0;

    pstDevInfo->hDevSysHandle = mi_sys_RegisterDev(pstModInfo, pstDevInfo, &g_stModuleProcfsOps, MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_ldc()));
    if (pstDevInfo->hDevSysHandle == NULL)
    {
        CamOsMemRelease(pstModInfo);
        return MI_ERR_LDC_FAIL;
    }

    CamOsMemRelease(pstModInfo);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_UnRegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    if (!pstDevInfo->bEnbaleIrq)
    {
        return MI_SUCCESS;
    }

    pstDevInfo->bEnbaleIrq = FALSE;
    CamOsIrqFree(pstDevInfo->u32LdcIrqNum, pstDevInfo);
    return MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
}

static inline MI_S32 _MI_LDC_IMPL_RegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId)
{
    MHAL_LDC_PARAM_INIT_T stLdcParam = {0};

    if (MHAL_LDC_CreateDevice(u32DevId, &pstDevInfo->hLdcHandle) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1243, "Create mhal_ldc dev %d failed\n", u32DevId);
        return MI_ERR_LDC_FAIL;
    }

    stLdcParam.stVerCtl.u32Size    = sizeof(MHAL_LDC_PARAM_INIT_T);
    stLdcParam.stVerCtl.u32Version = 1;

    if (MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_CMDQ_LEN, &stLdcParam) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1256, "MHAL_LDC_GetDevConfig Get CmdqLen Fail\n");
        goto FAIL;
    }

    if (MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, LDC_DEVCFG_IRQ_NUM, &stLdcParam) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1265, "MHAL_LDC_GetDevConfig Get IrqNum Fail\n");
        goto FAIL;
    }

    pstDevInfo->u32LdcIrqNum = stLdcParam.u32Val;
    if (CamOsIrqRequest(pstDevInfo->u32LdcIrqNum, _MI_LDC_IMPL_IsrProc, "_LdcIsr", pstDevInfo) != 0)
    {
        LDC_IMPL_ERR(1275, "Request irq %d failed\n", pstDevInfo->u32LdcIrqNum);
        goto FAIL;
    }

    CamOsConditionInit(&pstDevInfo->stCompletion);
    pstDevInfo->bEnbaleIrq = TRUE;
    return MI_SUCCESS;

FAIL:
    MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    return MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_IMPL_CreateDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    MI_S32                       s32Ret     = MI_SUCCESS;
    static MI_LDC_IMPL_ModRes_t *pstModRes  = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *      pstDevInfo = NULL;

    if (!LDC_MOD_IS_INIT(pstModRes))
    {
        LDC_IMPL_ERR(1297, "Mod is No Init: Cnt:%d magic: 0x%px\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }

    if (devId >= LDC_MAX_DEV_NUM)
    {
        LDC_IMPL_ERR(1298, "DEV %d, overrange >= %d\n", devId, LDC_MAX_DEV_NUM);
        return MI_ERR_LDC_INVALID_DEVID;
    }

    CamOsTsemDown(&pstModRes->stDevOpLock);
    CamOsTsemDown(&pstModRes->stModLock);

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) == MI_SUCCESS)
    {
        pstDevInfo->u32InitCnt++;
        goto EXIT;
    }

    pstDevInfo = CamOsMemAlloc(sizeof(MI_LDC_IMPL_DevInfo_t));
    if (pstDevInfo == NULL)
    {
        LDC_IMPL_ERR(1312, "failed to alloc dev info\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto EXIT;
    }
    memset(pstDevInfo, 0, sizeof(MI_LDC_IMPL_DevInfo_t));
    pstDevInfo->u32DevId       = devId;
    pstDevInfo->u32MagicNumber = LDC_DEV_MAGIC;
    pstDevInfo->hDevSysHandle  = NULL;
    CAM_OS_INIT_LIST_HEAD(&pstDevInfo->listChnHead);

    if (!bExternal && _MI_LDC_IMPL_RegisterSysDev(pstDevInfo, devId) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1319, "Fail to register sys dev.\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto FAIL;
    }

    if (_MI_LDC_IMPL_RegisterMHalDev(pstDevInfo, devId) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1326, "Fail to register mhal dev.\n");
        if (!bExternal)
        {
            /* waits for a reader, which takes stModLock */
            CamOsTsemUp(&pstModRes->stModLock);
            _MI_LDC_IMPL_UnRegisterSysDev(pstDevInfo);
            CamOsTsemDown(&pstModRes->stModLock);
        }
        s32Ret = MI_ERR_LDC_FAIL;
        goto FAIL;
    }

    CamOsTsemInit(&pstDevInfo->stDevLock, 1);
    pstDevInfo->u32InitCnt = 1;
    CAM_OS_LIST_ADD_TAIL(&pstDevInfo->node, &pstModRes->listDevHead);
    goto EXIT;

FAIL:
    if (pstDevInfo)
    {
        CamOsMemRelease(pstDevInfo);
    }

EXIT:
    CamOsTsemUp(&pstModRes->stModLock);
    CamOsTsemUp(&pstModRes->stDevOpLock);
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId)
{
    return _MI_LDC_IMPL_CreateDeviceWrap(devId, FALSE);
}

MI_S32 MI_LDC_IMPL_CreateDeviceExternal(MI_LDC_DEV devId)
{
    MI_S32 s32Ret = MI_LDC_IMPL_InitExternal();

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    return _MI_LDC_IMPL_CreateDeviceWrap(devId, TRUE);
}

static MI_S32 _MI_LDC_IMPL_DestroyDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    static MI_LDC_IMPL_ModRes_t *pstModRes  = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *      pstDevInfo = NULL;
    MI_S32                       s32Ret     = MI_SUCCESS;

    if (!LDC_MOD_IS_INIT(pstModRes))
    {
        LDC_IMPL_ERR(1379, "Mod is No Init: Cnt:%d magic: 0x%px\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }

    CamOsTsemDown(&pstModRes->stDevOpLock);
    CamOsTsemDown(&pstModRes->stModLock);

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstModRes->stModLock);
        goto EXIT;
    }

    if (pstDevInfo->u32InitCnt > 1)
    {
        pstDevInfo->u32InitCnt--;
        CamOsTsemUp(&pstModRes->stModLock);
        goto EXIT;
    }

    pstDevInfo->u32InitCnt = 0;
    CAM_OS_LIST_DEL(&pstDevInfo->node);

    CamOsTsemUp(&pstModRes->stModLock);

    /* Waits for a reader of the /proc file, which takes stModLock and uses the handle. */
    if (!bExternal && _MI_LDC_IMPL_UnRegisterSysDev(pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1407, "mi UnRegister Sys dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    if (_MI_LDC_IMPL_UnRegisterMHalDev(pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1401, "mi UnRegister Mhal dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    CamOsTsemDeinit(&pstDevInfo->stDevLock);
    CamOsMemRelease(pstDevInfo);

EXIT:
    CamOsTsemUp(&pstModRes->stDevOpLock);
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId)
{
    return _MI_LDC_IMPL_DestroyDeviceWrap(devId, FALSE);
}

MI_S32 MI_LDC_IMPL_DestroyDeviceExternal(MI_LDC_DEV devId)
{
    MI_S32 s32Ret = _MI_LDC_IMPL_DestroyDeviceWrap(devId, TRUE);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    return MI_LDC_IMPL_DeInit();
}

static MI_S32 _MI_LDC_IMPL_CreateChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32                 s32Ret         = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo     = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo     = NULL;
    MI_U32                 u32ChnInfoSize = sizeof(MI_LDC_IMPL_ChnInfo_t);

    if (chnId >= LDC_MAX_CHN_NUM)
    {
        LDC_IMPL_ERR(1496, "Chn %d, overrange >= %d\n", chnId, LDC_MAX_CHN_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1500, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) == MI_SUCCESS)
    {
        LDC_IMPL_WARN(1509, "dev %d chn %d has been created\n", devId, chnId);
        s32Ret = MI_ERR_LDC_CHN_CREATED;
        goto EXIT;
    }

    pstChnInfo = CamOsMemAlloc(u32ChnInfoSize);
    if (pstChnInfo == NULL)
    {
        LDC_IMPL_ERR(1516, "alloc chninfo failed, size:%d.\n", u32ChnInfoSize);
        s32Ret = MI_ERR_LDC_NOMEM;
        goto EXIT;
    }
    memset(pstChnInfo, 0, u32ChnInfoSize);

    s32Ret = MHAL_LDC_CreateInstance(pstDevInfo->hLdcHandle, &pstChnInfo->hLdcInst);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1525, "MHAL_LDC_CreateInstance Failed, ret: %d.\n", s32Ret);
        if (pstChnInfo)
        {
            CamOsMemRelease(pstChnInfo);
        }
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }

    CamOsAtomicSet(&pstChnInfo->stAtomTask, 0);
    pstChnInfo->bCreated       = TRUE;
    pstChnInfo->u32ChnId       = chnId;
    pstChnInfo->u32MagicNumber = LDC_CHN_MAGIC;
    pstChnInfo->private_data   = pstDevInfo;
    CamOsRwsemInit(&pstChnInfo->stChnRwLock);
    CamOsTsemInit(&pstChnInfo->stViewResMutex, 1);
    CamOsAtomicSet(&pstChnInfo->stDebug.stAtomicLockCnt, 0);
    CAM_OS_LIST_ADD_TAIL(&pstChnInfo->node, &pstDevInfo->listChnHead);
    pstChnInfo->as32TaskFence[0] = -1;
    pstChnInfo->as32TaskFence[1] = -1;
    pstChnInfo->as32TaskFence[2] = -1;

EXIT:
    CamOsTsemUp(&pstDevInfo->stDevLock);
    return s32Ret;
}

inline MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_CreateChannelWrap(devId, chnId);
}

MI_S32 MI_LDC_IMPL_CreateChannelV3(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr)
{
    MI_S32                 s32Ret         = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo     = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo     = NULL;
    MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr = NULL;

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1448, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    s32Ret = MI_LDC_IMPL_CreateChannel(devId, chnId);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    LDC_IMPL_BUGON(1459, MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS);

    pstInerChnAttr = &pstChnInfo->stInternalChnAttr;
    s32Ret         = _MI_LDC_IMPL_SetChnAttr(pstChnInfo, pstChnnAttr, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        MI_LDC_IMPL_DestroyChannel(devId, chnId);
        return s32Ret;
    }

    if (pstInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        LDC_CHN_WLOCK(1470, pstChnInfo);
        LDC_CHN_WUNLOCK(1472, pstChnInfo);
    }

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_CreateChannelWrap(devId, chnId);
}

static MI_S32 _MI_LDC_IMPL_DestroyChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (MI_LDC_COMMON_GetLdcDevInfo(devId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1579, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);

    if (MI_LDC_COMMON_GetLdcChnInfo(devId, chnId, &pstChnInfo) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        LDC_IMPL_ERR(1588, "chn %d not created\n", devId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    if (pstChnInfo->bAttached)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        LDC_IMPL_ERR(1594, "Please detach chn before destroy\n");
        return MI_ERR_LDC_CHN_NOT_STOP;
    }

    CAM_OS_LIST_DEL(&pstChnInfo->node);

    LDC_CHN_WLOCK(1607, pstChnInfo);
    pstChnInfo->bCreated = FALSE;
    MI_LDC_BLENDING_DeInit(pstChnInfo);
    pstChnInfo->u8LdcChnViewNum = 0;
    _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, NULL);

    if (MHAL_LDC_DestroyInstance(pstChnInfo->hLdcInst) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1633, "Ldc Destroy instance Fail\n");
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_DESTROYED;
    LDC_CHN_WUNLOCK(1637, pstChnInfo);
    CamOsTsemUp(&pstDevInfo->stDevLock);

    CamOsRwsemDeinit(&pstChnInfo->stChnRwLock);
    CamOsTsemDeinit(&pstChnInfo->stViewResMutex);
    CamOsMemRelease(pstChnInfo);
    return MI_SUCCESS;
}

inline MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_DestroyChannelWrap(devId, chnId);
}

MI_S32 MI_LDC_IMPL_DestroyChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_DestroyChannelWrap(devId, chnId);
}

static MI_S32 _MI_LDC_IMPL_InitWrap(MI_BOOL bExternal)
{
    MI_S32                       s32Ret    = MI_SUCCESS;
    static MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    if (LDC_MOD_IS_INIT(pstModRes))
    {
        pstModRes->u32InitCnt++;
        LDC_IMPL_WARN(1669, "already inited, InitCnt: %d.\n", pstModRes->u32InitCnt);
        return MI_SUCCESS;
    }

    pstModRes->u32InitCnt = 1;
    CamOsTsemInit(&pstModRes->stModLock, 1);
    CamOsTsemInit(&pstModRes->stDevOpLock, 1);
    pstModRes->u32MagicNumber = bExternal ? LDC_MOD_MAGIC_EXTERNAL : LDC_MOD_MAGIC;
    CAM_OS_INIT_LIST_HEAD(&pstModRes->listDevHead);

    s32Ret = MI_LDC_MODPARAM_ModparamInit();
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(1689, "MI_LDC_MODPARAM_ModparamInit failed\n\n");
        return s32Ret;
    }

    return MI_LDC_DRV_RegisterIspCallBack();
}

MI_S32 MI_LDC_IMPL_Init(void)
{
    return _MI_LDC_IMPL_InitWrap(FALSE);
}

MI_S32 MI_LDC_IMPL_InitExternal(void)
{
    return _MI_LDC_IMPL_InitWrap(TRUE);
}

static MI_S32 _MI_LDC_IMPL_DeInitWrap(MI_BOOL bExternal)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    if (pstModRes->u32InitCnt == 0)
    {
        LDC_IMPL_WARN(1720, "MI_LDC already DeInit, return ok !\n");
        return MI_SUCCESS;
    }

    if (pstModRes->u32MagicNumber != LDC_MOD_MAGIC_EXTERNAL && pstModRes->u32MagicNumber != LDC_MOD_MAGIC)
    {
        LDC_IMPL_ERR(1731, "unknown err\n");
        return MI_ERR_LDC_FAIL;
    }

    if (pstModRes->u32InitCnt > 1)
    {
        pstModRes->u32InitCnt--;
        LDC_IMPL_WARN(1726, "another one occupy the module, InitCnt:%d\n", pstModRes->u32InitCnt);
        return MI_SUCCESS;
    }

    pstModRes->u32InitCnt = 0;
    CamOsTsemDeinit(&pstModRes->stModLock);
    CamOsTsemDeinit(&pstModRes->stDevOpLock);
    MI_LDC_MODPARAM_ModparamDeinit();
    s32Ret = MI_LDC_DRV_UnRegisterIspCallBack();
    memset(pstModRes, 0, sizeof(MI_LDC_IMPL_ModRes_t));
    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DeInit(void)
{
    return _MI_LDC_IMPL_DeInitWrap(FALSE);
}

MI_S32 MI_LDC_IMPL_DeInitExternal(void)
{
    return _MI_LDC_IMPL_DeInitWrap(TRUE);
}
