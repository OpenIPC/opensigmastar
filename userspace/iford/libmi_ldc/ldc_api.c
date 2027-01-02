#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "ldc_api.h"
#include "ldc_cv_intf.h"
#include "ldc_disalgo.h"
#include "ldc_eptz_intf.h"
#include "ldc_genbin.h"
#include "ldc_ioctl.h"
#include "mi_ldc.h"
#include "mi_ldc_bin_cfg.h"
#include "mi_sys.h"
#include "mi_syscall.h"

#define LDC_MAX_DEV_NUM     1
#define LDC_MAX_CHN_NUM     16
#define LDC_MAX_DIS_CHN_NUM 4
#define LDC_DIS_EVENT_NUM   8

struct MI_LDC_ModuleInfo_s
{
    MI_U16 u16DevUseCnt;
    CamOsTsem_t astChnLock[LDC_MAX_DEV_NUM * LDC_MAX_CHN_NUM];
    MI_BOOL bModInited;
    mi_ldc_ChnInfo_t *apstChnInfo[LDC_MAX_DEV_NUM * LDC_MAX_CHN_NUM];
    CamOsThread adisCalcRstTask[LDC_MAX_DEV_NUM * LDC_MAX_CHN_NUM];
};

typedef struct MI_LDC_ModuleInfo_s MI_LDC_ModuleInfo_t;

MI_LDC_ModuleInfo_t g_stLdcModuleInfo __attribute__((common));

MI_MODULE_DEFINE()

#define LDC_CHN_IDX(devId, chnId)  ((devId) * LDC_MAX_CHN_NUM + (chnId))
#define LDC_CHN_LOCK(devId, chnId) (&g_stLdcModuleInfo.astChnLock[LDC_CHN_IDX(devId, chnId)])

#define LDC_IS_DIS_MODE(eWorkMode) ((eWorkMode) == MI_LDC_WORKMODE_DIS || (eWorkMode) == MI_LDC_WORKMODE_DIS_LDC)

#define LDC_CHECK_PARAM(devId, chnId, eWorkMode)                                                         \
    do                                                                                                   \
    {                                                                                                    \
        _MI_LDC_CheckInitMod();                                                                          \
        if ((devId) >= LDC_MAX_DEV_NUM)                                                                  \
        {                                                                                                \
            return MI_ERR_LDC_INVALID_DEVID;                                                             \
        }                                                                                                \
        if ((chnId) >= _MI_LDC_GetMaxChnNum(eWorkMode))                                                  \
        {                                                                                                \
            DBG_ERR("Not support chnid[%u] in workmode[%u]\n", chnId, eWorkMode);                        \
            return MI_ERR_LDC_INVALID_CHNID;                                                             \
        }                                                                                                \
        if (!_MI_LDC_CheckCapatity(eWorkMode))                                                           \
        {                                                                                                \
            DBG_ERR("Not support workmode[%u], please check kconfig!\n", eWorkMode);                     \
            return MI_ERR_LDC_NOT_SUPPORT;                                                               \
        }                                                                                                \
    } while (0)

#define LDC_CHECK_CHN_CREATED(devId, chnId)                              \
    do                                                                   \
    {                                                                    \
        if (_MI_LDC_GetChnInfo(devId, chnId) == NULL)                    \
        {                                                                \
            return MI_ERR_LDC_CHN_NOT_CREATE;                           \
        }                                                                \
    } while (0)

#define LDC_LOCK_CHN(devId, chnId)                                       \
    do                                                                   \
    {                                                                    \
        CamOsTsemDown(LDC_CHN_LOCK(devId, chnId));                       \
        if (_MI_LDC_GetChnInfo(devId, chnId) == NULL)                    \
        {                                                                \
            CamOsTsemUp(LDC_CHN_LOCK(devId, chnId));                     \
            return MI_ERR_LDC_CHN_NOT_CREATE;                           \
        }                                                                \
    } while (0)

#define LDC_UNLOCK_CHN(devId, chnId) CamOsTsemUp(LDC_CHN_LOCK(devId, chnId))

void MI_LDC_Munmap(void *pUsrVirAddr, MI_U32 u32BufSize)
{
    if (pUsrVirAddr != NULL && u32BufSize != 0)
    {
        MI_SYS_FlushInvCache(pUsrVirAddr, u32BufSize);
        MI_SYS_Munmap(pUsrVirAddr, u32BufSize);
    }
}

MI_S32 MI_LDC_AllocLdcImplBuf(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_U8 *pu8BufBame, mi_ldc_MMaBuf_t *pdstBuf, MI_U32 u32BufSize)
{
    MI_S32 s32Ret;
    MI_LDC_MmaAlloc_t stMmaAlloc = {0};
    MI_LDC_MmaFree_t stMmaFree = {0};

    stMmaAlloc.devId = devId;
    stMmaAlloc.chnId = chnId;
    stMmaAlloc.stBuf.u32BufSize = u32BufSize;
    CamOsStrncpy((char *)stMmaAlloc.szBufName, (char *)pu8BufBame, sizeof(stMmaAlloc.szBufName) - 1);
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_MMA_ALLOC, &stMmaAlloc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to alloc buf\n");
        return MI_ERR_LDC_NOMEM;
    }
    s32Ret = MI_SYS_Mmap(stMmaAlloc.stBuf.phyAddr, u32BufSize, &stMmaAlloc.stBuf.pUsrVirAddr, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to map buf\n");
        goto EXIT;
    }
    *pdstBuf = stMmaAlloc.stBuf;
    return MI_SUCCESS;

EXIT:
    stMmaFree.devId = devId;
    stMmaFree.chnId = chnId;
    stMmaFree.stBuf = stMmaAlloc.stBuf;
    MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_MMA_FREE, &stMmaFree);
    return MI_ERR_LDC_FAIL;
}

void MI_LDC_FreeLdcImplBuf(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pdstBuf)
{
    MI_LDC_MmaFree_t stMmaFree;

    if (pdstBuf == NULL)
    {
        return;
    }
    if (pdstBuf->phyAddr != 0 && pdstBuf->pUsrVirAddr != NULL && pdstBuf->u32BufSize != 0)
    {
        stMmaFree.devId = devId;
        stMmaFree.chnId = chnId;
        stMmaFree.stBuf = *pdstBuf;
        MI_LDC_Munmap(pdstBuf->pUsrVirAddr, pdstBuf->u32BufSize);
        MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_MMA_FREE, &stMmaFree);
        CamOsMemset(pdstBuf, 0, sizeof(mi_ldc_MMaBuf_t));
    }
}

MI_S32 MI_LDC_AllocMmaBuf(char *szBufName, mi_ldc_MMaBuf_t *pdstBuf, MI_U32 u32BufSize)
{
    MI_S32 s32Ret;
    MI_U8 au8MMAHeapName[32] = {0};

    if (u32BufSize == 0)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (szBufName != NULL)
    {
        CamOsSnprintf((char *)au8MMAHeapName, sizeof(au8MMAHeapName), "mma_heap_name0#%s", szBufName);
    }
    s32Ret = MI_SYS_MMA_Alloc(0, au8MMAHeapName, u32BufSize, &pdstBuf->phyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_LDC_NOMEM;
    }
    pdstBuf->pVirAddr = NULL;
    s32Ret = MI_SYS_Mmap(pdstBuf->phyAddr, u32BufSize, &pdstBuf->pUsrVirAddr, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, pdstBuf->phyAddr);
        pdstBuf->pUsrVirAddr = NULL;
        pdstBuf->phyAddr = 0;
        return MI_ERR_LDC_FAIL;
    }
    CamOsMemset(pdstBuf->pUsrVirAddr, 0, u32BufSize);
    pdstBuf->u32BufSize = u32BufSize;
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_CreateShadowBuff(mi_ldc_MMaBuf_t *pKernelBuf, mi_ldc_MMaBuf_t *pShadowBuf)
{
    MI_S32 s32Ret;

    if (pKernelBuf->phyAddr == 0)
    {
        DBG_ERR("buff phy is NULL\n");
        return MI_ERR_LDC_FAIL;
    }
    if (pKernelBuf->phyAddr == pShadowBuf->phyAddr)
    {
        return MI_SUCCESS;
    }
    if (pShadowBuf->pUsrVirAddr != NULL)
    {
        DBG_WRN("show buff va not NULL: %p\n", pShadowBuf->pUsrVirAddr);
    }
    if (pKernelBuf->pUsrVirAddr == NULL)
    {
        s32Ret = MI_SYS_Mmap(pKernelBuf->phyAddr, pKernelBuf->u32BufSize, &pKernelBuf->pUsrVirAddr, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("fail to map buf\n");
            return MI_ERR_LDC_FAIL;
        }
    }
    *pShadowBuf = *pKernelBuf;
    pKernelBuf->pUsrVirAddr = NULL;
    return MI_SUCCESS;
}

MI_S32 MI_LDC_DupMmaBuf(MI_LDC_DEV devId, MI_LDC_CHN chnId, char *szBufName, mi_ldc_MMaBuf_t *pdstBuf, void *pUsrVirAddr,
                        MI_U32 u32DataSize, MI_BOOL IsString)
{
    MI_S32 s32Ret;
    MI_U32 u32BufSize;
    MI_LDC_MmaAlloc_t stMmaAlloc;
    MI_LDC_MmaFree_t stMmaFree;

    if (pUsrVirAddr == NULL || u32DataSize == 0)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    u32BufSize = IsString ? u32DataSize + 1 : u32DataSize;
    memset(&stMmaAlloc, 0, sizeof(stMmaAlloc));
    stMmaAlloc.devId = devId;
    stMmaAlloc.chnId = chnId;
    stMmaAlloc.stBuf.u32BufSize = u32BufSize;
    CamOsStrncpy((char *)stMmaAlloc.szBufName, szBufName, sizeof(stMmaAlloc.szBufName) - 1);
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_MMA_ALLOC, &stMmaAlloc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to alloc buf\n");
        return MI_ERR_LDC_NOMEM;
    }
    s32Ret = MI_SYS_Mmap(stMmaAlloc.stBuf.phyAddr, u32BufSize, &stMmaAlloc.stBuf.pUsrVirAddr, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to map buf\n");
        goto EXIT;
    }
    CamOsMemcpy(stMmaAlloc.stBuf.pUsrVirAddr, pUsrVirAddr, u32DataSize);
    if (IsString)
    {
        ((char *)stMmaAlloc.stBuf.pUsrVirAddr)[u32DataSize] = '\0';
    }
    s32Ret = MI_SYS_FlushInvCache(stMmaAlloc.stBuf.pUsrVirAddr, u32BufSize);
    if (s32Ret != MI_SUCCESS)
    {
        MI_LDC_Munmap(stMmaAlloc.stBuf.pUsrVirAddr, u32BufSize);
        goto EXIT;
    }
    *pdstBuf = stMmaAlloc.stBuf;
    return MI_SUCCESS;

EXIT:
    stMmaFree.devId = devId;
    stMmaFree.chnId = chnId;
    stMmaFree.stBuf = stMmaAlloc.stBuf;
    MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_MMA_FREE, &stMmaFree);
    return MI_ERR_LDC_FAIL;
}

void MI_LDC_ReleaseMmaBuf(mi_ldc_MMaBuf_t *pdstBuf)
{
    if (pdstBuf->pUsrVirAddr != NULL && pdstBuf->u32BufSize != 0 && pdstBuf->phyAddr != 0)
    {
        MI_LDC_Munmap(pdstBuf->pUsrVirAddr, pdstBuf->u32BufSize);
        MI_SYS_MMA_Free(0, pdstBuf->phyAddr);
        pdstBuf->pUsrVirAddr = NULL;
        pdstBuf->u32BufSize = 0;
        pdstBuf->phyAddr = 0;
    }
}

static void _MI_LDC_CheckInitMod(void)
{
    MI_S32 s32ChnId;

    if (!g_stLdcModuleInfo.bModInited)
    {
        for (s32ChnId = 0; s32ChnId < LDC_MAX_CHN_NUM; s32ChnId++)
        {
            CamOsTsemInit(&g_stLdcModuleInfo.astChnLock[s32ChnId], 1);
        }
        g_stLdcModuleInfo.bModInited = TRUE;
    }
}

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateDevice_t stCreateDev = {0};

    DBG_INFO("Function In\n");
    _MI_LDC_CheckInitMod();
    if (devId >= LDC_MAX_DEV_NUM)
    {
        return MI_ERR_LDC_INVALID_DEVID;
    }
    if (pstDevAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    stCreateDev.devId = devId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_CREATE_DEVICE, &stCreateDev);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    g_stLdcModuleInfo.u16DevUseCnt++;
    DBG_INFO("Function Exit\n");
    return MI_SUCCESS;
}

MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    DBG_INFO("Function In\n");
    _MI_LDC_CheckInitMod();
    if (devId >= LDC_MAX_DEV_NUM)
    {
        return MI_ERR_LDC_INVALID_DEVID;
    }
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DESTROY_DEVICE, &devId);
    if (s32Ret == MI_SUCCESS && g_stLdcModuleInfo.u16DevUseCnt > 0)
    {
        g_stLdcModuleInfo.u16DevUseCnt--;
    }
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

static MI_S32 _MI_LDC_WaitDisEvent(MI_U8 u8DevId, MI_U16 u16ChnId, mi_ldc_DisEvent_t *pstEvent)
{
    MI_S32 s32Ret;
    MI_LDC_WaitDisEvent_t stWaitEvent = {0};

    DBG_INFO("Function In\n");
    stWaitEvent.devId = u8DevId;
    stWaitEvent.chnId = u16ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(u8DevId), MI_LDC_WAIT_DIS_EVENT, &stWaitEvent);
    CamOsMemcpy(pstEvent, &stWaitEvent.stDisEvent, sizeof(mi_ldc_DisEvent_t));
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

static MI_S32 _MI_LDC_DoneDisEvent(MI_U8 u8DevId, MI_U16 u16ChnId, mi_ldc_DisEvent_t *pstEvent)
{
    MI_S32 s32Ret;
    MI_LDC_DoneDisEvent_t stDoneEvent = {0};

    DBG_INFO("Function In\n");
    stDoneEvent.devId = u8DevId;
    stDoneEvent.chnId = u16ChnId;
    CamOsMemcpy(&stDoneEvent.stDisEvent, pstEvent, sizeof(mi_ldc_DisEvent_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(u8DevId), MI_LDC_DONE_DIS_EVENT, &stDoneEvent);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_TryGenLdcCfg(mi_ldc_ChnInfo_t *pstChnInfo, mi_ldc_ChnParam_t *pstChnParam, mi_ldc_ChnParamUser_t *pstChnParamUser,
                           MI_LDC_InputPortAttr_t *pstInputAttr, MI_LDC_OutputPortAttr_t *pstPortMode,
                           mi_ldc_DisEventData_t *pstDisData, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    MI_S32 s32Ret;
    MI_S32 s32SliceNum = 0;
    MI_BOOL bUpdateScreen = FALSE;
    LDC_GENBIN_ChnAttr_t stChnAttr = {0};
    LDC_GENBIN_Param_t *pstParam;
    LDC_GENBIN_Bin_t *pstConfig = NULL;

    if (LDC_IS_DIS_MODE(pstChnParam->eWorkMode))
    {
        if (pstDisData != NULL)
        {
            s32SliceNum = pstDisData->u32SliceNum;
        }
        else
        {
            s32SliceNum = pstChnParam->stViewPara[0].stDisAttr.u32UserSliceNum;
            if (s32SliceNum == 0)
            {
                s32SliceNum = 1;
            }
        }
        pstParam = CamOsMemCalloc(1, sizeof(LDC_GENBIN_Param_t));
        if (pstParam == NULL)
        {
            DBG_ERR("faild to CamOsMemAlloc pstParam\n");
            return MI_ERR_LDC_NOMEM;
        }
        if (pstDisData != NULL)
        {
            CamOsMemcpy(pstParam->stDisParam.stDisBlk, pstDisData->stDisBlk, s32SliceNum * sizeof(mi_ldc_DisBlk_t));
            CamOsMemcpy(pstParam->stDisParam.as32Projection3x3Matrix, pstDisData->as32Matrix,
                        s32SliceNum * LDC_MAXTRIX_NUM * sizeof(MI_S32));
        }
        pstParam->u32UserSliceNum = s32SliceNum;
    }
    else
    {
        pstParam = CamOsMemCalloc(1, sizeof(LDC_GENBIN_Param_t));
        if (pstParam == NULL)
        {
            DBG_ERR("faild to CamOsMemAlloc pstParam\n");
            return MI_ERR_LDC_NOMEM;
        }
        pstParam->u32UserSliceNum = 1;
    }

    stChnAttr.pstChnParam = pstChnParam;
    stChnAttr.pstChnParamUser = pstChnParamUser;
    stChnAttr.pstSrcWin = pstInputAttr;
    stChnAttr.pstPortMode = pstPortMode;
    s32Ret = LDC_GENBIN_UpdateCfg(pstChnInfo, &stChnAttr, pstParam, &pstConfig, &s32SliceNum, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("failed to Update Cfg\n");
        CamOsMemRelease(pstParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    *ppstCfg = pstConfig;
    *ps32CfgNum = s32SliceNum;
    CamOsMemRelease(pstParam);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_TryGenLdcBin(mi_ldc_ChnInfo_t *pstChnInfo, mi_ldc_ChnParam_t *pstChnParam, mi_ldc_ChnParamUser_t *pstChnParamUser,
                           MI_LDC_InputPortAttr_t *pstInputAttr, MI_LDC_OutputPortAttr_t *pstPortMode,
                           mi_ldc_DisEventData_t *pstDisData, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    MI_S32 s32Ret;
    MI_S32 s32SliceNum = 0;
    LDC_GENBIN_ChnAttr_t stChnAttr = {0};
    LDC_GENBIN_Param_t *pstParam;
    LDC_GENBIN_Bin_t *pstConfig = NULL;

    if (LDC_IS_DIS_MODE(pstChnParam->eWorkMode))
    {
        if (pstDisData != NULL)
        {
            s32SliceNum = pstDisData->u32SliceNum;
        }
        else
        {
            s32SliceNum = pstChnParam->stViewPara[0].stDisAttr.u32UserSliceNum;
        }
        pstParam = CamOsMemCalloc(1, sizeof(LDC_GENBIN_Param_t));
        if (pstParam == NULL)
        {
            DBG_ERR("faild to CamOsMemAlloc pstParam\n");
            return MI_ERR_LDC_NOMEM;
        }
        if (pstDisData != NULL)
        {
            CamOsMemcpy(pstParam->stDisParam.stDisBlk, pstDisData->stDisBlk, sizeof(MI_S32));
            CamOsMemcpy(pstParam->stDisParam.as32Projection3x3Matrix, pstDisData->as32Matrix,
                        s32SliceNum * LDC_MAXTRIX_NUM * sizeof(MI_S32));
        }
        pstParam->u32UserSliceNum = s32SliceNum;
    }
    else
    {
        pstParam = CamOsMemCalloc(1, sizeof(LDC_GENBIN_Param_t));
        if (pstParam == NULL)
        {
            DBG_ERR("faild to CamOsMemAlloc pstParam\n");
            return MI_ERR_LDC_NOMEM;
        }
        pstParam->u32UserSliceNum = 1;
    }

    stChnAttr.pstChnParam = pstChnParam;
    stChnAttr.pstChnParamUser = pstChnParamUser;
    stChnAttr.pstSrcWin = pstInputAttr;
    stChnAttr.pstPortMode = pstPortMode;
    s32Ret = LDC_GENBIN_GetBins(pstChnInfo, &stChnAttr, pstParam, &pstConfig, &s32SliceNum);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("failed to Update Cfg\n");
        CamOsMemRelease(pstParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    *ppstCfg = pstConfig;
    *ps32CfgNum = s32SliceNum;
    CamOsMemRelease(pstParam);
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_PrivateData2Bin(mi_ldc_ChnInfo_t *pstChnInfo, MI_S32 *ps32CfgNum, LDC_GENBIN_Bin_t **ppstConfig)
{
    MI_S32 i;
    MI_S32 s32CfgNum = *ps32CfgNum;
    MI_S32 s32TotoalBinNum;
    LDC_GENBIN_Bin_t *ptempCfg;
    LDC_GENBIN_Bin_t *pstConfig = *ppstConfig;

    if (pstChnInfo->s32PrivateCnt <= 0)
    {
        return MI_SUCCESS;
    }
    s32TotoalBinNum = pstChnInfo->s32PrivateCnt + s32CfgNum;
    ptempCfg = CamOsMemCalloc(s32TotoalBinNum, sizeof(LDC_GENBIN_Bin_t));
    CamOsMemcpy(ptempCfg, pstConfig, s32CfgNum * sizeof(LDC_GENBIN_Bin_t));
    CamOsMemRelease(pstConfig);
    for (i = *ps32CfgNum; i < s32TotoalBinNum; i++)
    {
        ptempCfg[i].eType = E_LDC_GENBIN_TYPE_ST_CUSTOM;
        ptempCfg[i].stBuf = pstChnInfo->stPrivateData[i - s32CfgNum];
        CamOsMemset(&pstChnInfo->stPrivateData[i - s32CfgNum], 0, sizeof(mi_ldc_MMaBuf_t));
    }
    *ppstConfig = ptempCfg;
    *ps32CfgNum = s32TotoalBinNum;
    pstChnInfo->s32PrivateCnt = 0;
    return MI_SUCCESS;
}

static MI_LDC_DbgBufType_e _MI_LDC_GetBufType(LDC_GENBIN_BINType_e eType)
{
    switch (eType)
    {
    case E_LDC_GENBIN_TYPE_LDC:
        return MI_LDC_DBGBIN_LDCBIN;
    case E_LDC_GENBIN_TYPE_ST_REGION:
        return MI_LDC_DBGBIN_STITCHINFO;
    case E_LDC_GENBIN_TYPE_ST_CUSTOM:
        return MI_LDC_DBGBIN_ST_CUSTOM;
    default:
        return MI_LDC_DBGBIN_BUTT;
    }
}

MI_S32 MI_LDC_QueueLdcCfg(mi_ldc_ChnInfo_t *pstChnInfo, MI_U64 u64Pts, LDC_GENBIN_Bin_t *pstCfg, MI_S32 s32CfgNum)
{
    MI_S32 s32Index;
    MI_S32 s32Ret;
    MI_LDC_SetBatchCfg_t stSetBatchCfg = {0};
    mi_ldc_BinCfg_t *pstBinCfg;

    s32Ret = MI_LDC_AllocLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, (MI_U8 *)"LdcBinCfgs", &stSetBatchCfg.stBinCfgBuf,
                                    LDC_BIN_CFG_SIZE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("cannot alloc mma memory\n");
        LDC_GENBIN_PutBins(pstChnInfo, &pstCfg, s32CfgNum);
        return MI_ERR_LDC_NOMEM;
    }
    _MI_LDC_PrivateData2Bin(pstChnInfo, &s32CfgNum, &pstCfg);
    stSetBatchCfg.devId = pstChnInfo->u8DevId;
    stSetBatchCfg.chnId = pstChnInfo->u16ChnId;
    pstBinCfg = stSetBatchCfg.stBinCfgBuf.pUsrVirAddr;
    pstBinCfg->u32BufNum = s32CfgNum;
    pstBinCfg->u64Pts = u64Pts;
    for (s32Index = 0; s32Index < pstBinCfg->u32BufNum; s32Index++)
    {
        pstBinCfg->astBinBuf[s32Index].eType = _MI_LDC_GetBufType(pstCfg[s32Index].eType);
        if (pstCfg->bSupportMatrix)
        {
            CamOsMemcpy(pstBinCfg->astBinBuf[s32Index].as32Matrix, pstCfg[s32Index].as32Projection3x3Matrix,
                        sizeof(pstBinCfg->astBinBuf[s32Index].as32Matrix));
        }
        pstBinCfg->astBinBuf[s32Index].stBinBuf = pstCfg[s32Index].stBuf;
        pstBinCfg->astBinBuf[s32Index].bHwPadding = pstCfg[s32Index].bHwPadding;
    }
    for (s32Index = 0; s32Index < pstBinCfg->u32BufNum; s32Index++)
    {
        MI_LDC_Munmap(pstBinCfg->astBinBuf[s32Index].stBinBuf.pUsrVirAddr, pstBinCfg->astBinBuf[s32Index].stBinBuf.u32BufSize);
        pstCfg[s32Index].stBuf.pUsrVirAddr = NULL;
        pstCfg[s32Index].stBuf.phyAddr = 0;
        pstCfg[s32Index].stBuf.u32BufSize = 0;
    }
    MI_SYS_FlushInvCache(pstBinCfg, LDC_BIN_CFG_SIZE);
    s32Ret = MI_SYSCALL(MI_SOC_ID(stSetBatchCfg.devId), MI_LDC_SET_BATCH_CFG, &stSetBatchCfg);
    MI_LDC_FreeLdcImplBuf(stSetBatchCfg.devId, stSetBatchCfg.chnId, &stSetBatchCfg.stBinCfgBuf);
    LDC_GENBIN_PutBins(pstChnInfo, &pstCfg, s32CfgNum);
    return s32Ret;
}

void *MI_LDC_DisCalcRstTask(void *argu)
{
    MI_S32 s32Ret;
    mi_ldc_ChnInfo_t *pstChnInfo = argu;
    MI_U8 u8DevId = pstChnInfo->u8DevId;
    MI_U16 u16ChnId = pstChnInfo->u16ChnId;
    MI_U8 s8CurSeqNum;
    mi_ldc_DisEventData_t *pstDisData;
    LDC_DISALGO_Instance_t *pstDisAlgoInst = NULL;
    MI_U64 u64GenBinCurPts = 0;
    MI_U64 u64GenBinDonePts = 0;
    MI_U64 u64DisCurPts = 0;
    MI_U64 u64DisDonePts = 0;

    DBG_INFO("\n");
    LDC_DISALGO_Init(&pstDisAlgoInst);
    pstDisAlgoInst->pstChnInfo = pstChnInfo;
    while (1)
    {
        mi_ldc_DisEvent_t stWaitEvent = {0};

        CamOsTsemDown(LDC_CHN_LOCK(u8DevId, u16ChnId));
        _MI_LDC_CheckInitMod();
        if (g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(u8DevId, u16ChnId)] == NULL)
        {
            CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
            DBG_INFO("\n");
            break;
        }
        if (pstChnInfo->stChnParamUser.eCurUsrTaskStatus == E_MI_LDC_USRCHN_STATE_DESTROYED)
        {
            CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
            DBG_INFO("\n");
            break;
        }
        CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));

        _MI_LDC_WaitDisEvent(u8DevId, u16ChnId, &stWaitEvent);

        CamOsTsemDown(LDC_CHN_LOCK(u8DevId, u16ChnId));
        if (stWaitEvent.eType == E_MI_LDC_DISEVENT_DEVEXIT || stWaitEvent.eType == E_MI_LDC_DISEVENT_CHNEXIT)
        {
            pstChnInfo->stChnParamUser.eCurUsrTaskStatus = E_MI_LDC_USRCHN_STATE_DESTROYED;
            CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
            DBG_INFO("\n");
            break;
        }
        s32Ret = LDC_DISALGO_StartOps(pstDisAlgoInst, &pstChnInfo->pstDisPool->stDisalgoAttr);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
            DBG_ERR("dev[%u] chn[%u] dis-task start failed, ret[0x%x]\n", pstChnInfo->u8DevId, pstChnInfo->u16ChnId, s32Ret);
            break;
        }
        DBG_INFO("dev:%d chn:%d bstarted:%u rdseq:%d wrseq:%d submitseq:%d type:%d\n", u8DevId, u16ChnId, pstDisAlgoInst->bStarted,
                 (MI_U8)pstChnInfo->pstDisPool->s8RdSeqNum, (MI_U8)pstChnInfo->pstDisPool->s8WrSeqNum,
                 (MI_U8)pstChnInfo->pstDisPool->s8SubmitNum, stWaitEvent.eType);
        if (!pstDisAlgoInst->bStarted || stWaitEvent.eType != E_MI_LDC_DISEVENT_DATARDY)
        {
            CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
            DBG_INFO("\n");
            continue;
        }

        s8CurSeqNum = pstChnInfo->pstDisPool->s8RdSeqNum & (LDC_DIS_EVENT_NUM - 1);
        pstDisData = &pstChnInfo->pstDisPool->stEventData[s8CurSeqNum];
        pstDisData->s32AlgoResult = MI_SUCCESS;
        pstDisAlgoInst->eDisMode = pstChnInfo->pstDisPool->stDisalgoAttr.eDisMode;
        MI_SYS_GetCurPts(0, &u64DisCurPts);
        s32Ret = LDC_DISALGO_CalMatrix(pstDisAlgoInst, pstDisData, &pstChnInfo->pstDisPool->stDisalgoAttr);
        if (s32Ret != MI_SUCCESS)
        {
            pstDisData->s32AlgoResult = s32Ret;
        }
        else
        {
            MI_S32 s32CfgNum = 0;
            LDC_GENBIN_Bin_t *pstConfig = NULL;

            MI_SYS_GetCurPts(0, &u64DisDonePts);
            DBG_INFO("dev:%d chn:%d dealing seqn:%d framepts: %llu, disalgo done time[%llu]us\n", u8DevId, u16ChnId, s8CurSeqNum,
                     pstDisData->u64Pts, u64DisDonePts - u64DisCurPts);
            MI_SYS_GetCurPts(0, &u64GenBinCurPts);
            s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnInfo->pstChnParam, &pstChnInfo->stChnParamUser,
                                         &pstChnInfo->pstChnParam->stSetInputAttr, &pstChnInfo->pstChnParam->stSetOutputAttr,
                                         pstDisData, &pstConfig, &s32CfgNum);
            if (s32Ret == MI_SUCCESS)
            {
                s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, pstDisData->u64Pts, pstConfig, s32CfgNum);
            }
            if (s32Ret != MI_SUCCESS)
            {
                pstDisData->s32AlgoResult = s32Ret;
            }
        }
        MI_SYS_GetCurPts(0, &u64GenBinDonePts);
        DBG_INFO("dev:%d chn:%d done GenBin process, time[%llu]us\n", u8DevId, u16ChnId, u64GenBinDonePts - u64GenBinCurPts);
        pstChnInfo->pstDisPool->s8RdSeqNum++;
        _MI_LDC_DoneDisEvent(u8DevId, u16ChnId, &stWaitEvent);
        CamOsTsemUp(LDC_CHN_LOCK(u8DevId, u16ChnId));
    }
    LDC_DISALGO_StopOps(pstDisAlgoInst);
    LDC_DISALGO_DeInit(pstDisAlgoInst);
    DBG_INFO("\n");
    return NULL;
}

static MI_S32 _MI_LDC_MapShadowBuff(mi_ldc_ChnInfo_t *pstChnInfo)
{
    mi_ldc_ChnParam_t *pstChnParam = pstChnInfo->pstChnParam;
    mi_ldc_ChnParamUser_t *pstChnParamUser = &pstChnInfo->stChnParamUser;

    if (pstChnParam->stCalibInfo.phyAddr != 0)
    {
        return _MI_LDC_CreateShadowBuff(&pstChnParam->stCalibInfo, &pstChnParamUser->stCalibInfo);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_QueryChannelShareData(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_LDC_QueryChannelShareData_t stShareData;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret;

    memset(&stShareData, 0, sizeof(stShareData));
    pstChnInfo = g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)];
    if (pstChnInfo == NULL)
    {
        pstChnInfo = CamOsMemCalloc(1, sizeof(mi_ldc_ChnInfo_t));
        if (pstChnInfo == NULL)
        {
            return MI_ERR_LDC_NOMEM;
        }
        pstChnInfo->u8DevId = devId;
        pstChnInfo->u16ChnId = chnId;
    }
    stShareData.devId = devId;
    stShareData.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_QUERY_CHANNEL_SHARE_DATA, &stShareData);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    if (stShareData.stShareMem.stBufChnParam.phyAddr == 0)
    {
        s32Ret = MI_ERR_LDC_CHN_NOT_CREATE;
        DBG_ERR("dev%d chn%d share data is NULL\n", stShareData.devId, stShareData.chnId);
        goto EXIT;
    }
    if (stShareData.stShareMem.stBufChnParam.phyAddr == pstChnInfo->stShareMem.stBufChnParam.phyAddr)
    {
        return MI_SUCCESS;
    }
    if (pstChnInfo->pstChnParam != NULL)
    {
        DBG_INFO("dev%d, chn%d ParamUpdate %p\n", devId, chnId, pstChnInfo->pstChnParam);
        MI_LDC_Munmap(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
        pstChnInfo->pstChnParam = NULL;
    }
    s32Ret = MI_SYS_Mmap(stShareData.stShareMem.stBufChnParam.phyAddr, LDC_CHN_PARAM_SIZE, (void **)&pstChnInfo->pstChnParam, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("DIS not supprt multi OS/Process\n");
        goto EXIT;
    }
    s32Ret = _MI_LDC_MapShadowBuff(pstChnInfo);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] = pstChnInfo;
    MI_SYS_FlushInvCache(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    return MI_SUCCESS;

EXIT:
    g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] = NULL;
    MI_LDC_Munmap(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    CamOsMemRelease(pstChnInfo);
    return s32Ret;
}

static mi_ldc_ChnInfo_t *_MI_LDC_GetChnInfo(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    if (_MI_LDC_QueryChannelShareData(devId, chnId) != MI_SUCCESS)
    {
        return NULL;
    }
    return g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)];
}

static MI_U32 _MI_LDC_GetMaxChnNum(MI_LDC_WorkMode_e eWorkMode)
{
    switch (eWorkMode)
    {
    case MI_LDC_WORKMODE_DIS:
        return LDC_MAX_DIS_CHN_NUM;
    case MI_LDC_WORKMODE_STITCH:
        return 0;
    default:
        return LDC_MAX_CHN_NUM;
    }
}

static MI_BOOL _MI_LDC_CheckCapatity(MI_LDC_WorkMode_e eWorkMode)
{
    MI_BOOL bSupport;

    switch (eWorkMode)
    {
    case MI_LDC_WORKMODE_LDC:
    case MI_LDC_WORKMODE_DIS:
    case MI_LDC_WORKMODE_DIS_LDC:
    case MI_LDC_WORKMODE_PMF:
    case MI_LDC_WORKMODE_BUTT:
        bSupport = TRUE;
        break;
    default:
        bSupport = FALSE;
        break;
    }
    return bSupport;
}

MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateChannel_t stLdcChnAttr;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_S8 as8Name[32] = {0};

    memset(&stLdcChnAttr, 0, sizeof(stLdcChnAttr));
    DBG_INFO("Function In\n");
    if (pstChnAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, pstChnAttr->eWorkMode);
    CamOsTsemDown(LDC_CHN_LOCK(devId, chnId));
    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    if (pstChnAttr->eInputBindType == 0)
    {
        pstChnAttr->eInputBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }
    CamOsMemcpy(&stLdcChnAttr.stChnAttr, pstChnAttr, sizeof(MI_LDC_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_CREATE_CHANNEL, &stLdcChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    LDC_ASSERT(g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] == NULL);
    LDC_ASSERT(stLdcChnAttr.stShareMem.stBufChnParam.phyAddr != 0);
    pstChnInfo = CamOsMemCalloc(1, sizeof(mi_ldc_ChnInfo_t));
    if (pstChnInfo == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        goto EXIT;
    }
    s32Ret = MI_SYS_Mmap(stLdcChnAttr.stShareMem.stBufChnParam.phyAddr, LDC_CHN_PARAM_SIZE, (void **)&pstChnInfo->pstChnParam, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT_FREE;
    }
    pstChnInfo->u8DevId = devId;
    pstChnInfo->u16ChnId = chnId;
    pstChnInfo->stChnParamUser.eCurUsrTaskStatus = E_MI_LDC_USRCHN_STATE_CREATED;
    pstChnInfo->pstChnParam->eWorkMode = pstChnAttr->eWorkMode;
    pstChnInfo->pstChnParam->eInputBindType = pstChnAttr->eInputBindType;
    pstChnInfo->stShareMem = stLdcChnAttr.stShareMem;
    g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] = pstChnInfo;
    if (LDC_IS_DIS_MODE(pstChnAttr->eWorkMode))
    {
        LDC_ASSERT(stLdcChnAttr.stShareMem.stBufDisPool.phyAddr != 0);
        s32Ret = MI_SYS_Mmap(stLdcChnAttr.stShareMem.stBufDisPool.phyAddr, sizeof(mi_ldc_DisEventPool_t),
                             (void **)&pstChnInfo->pstDisPool, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_FREE;
        }
        CamOsSnprintf((char *)as8Name, sizeof(as8Name), "ldc%dchn%d-CalcDisRst", devId, chnId);
        CamOsThreadCreate(&g_stLdcModuleInfo.adisCalcRstTask[LDC_CHN_IDX(devId, chnId)], NULL, MI_LDC_DisCalcRstTask, pstChnInfo);
        CamOsThreadSetName(g_stLdcModuleInfo.adisCalcRstTask[LDC_CHN_IDX(devId, chnId)], (char *)as8Name);
    }
    s32Ret = MI_SUCCESS;
    goto EXIT;

EXIT_FREE:
    g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] = NULL;
    MI_LDC_Munmap(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    MI_LDC_Munmap(pstChnInfo->pstDisPool, sizeof(mi_ldc_DisEventPool_t));
    CamOsMemRelease(pstChnInfo);
    s32Ret = MI_ERR_LDC_FAIL;
EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_ReleaseLdcCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_Bin_t *pstCfg, MI_S32 s32CfgNum)
{
    return LDC_GENBIN_PutBins(pstChnInfo, &pstCfg, s32CfgNum);
}

void MI_LDC_RegionOpt(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_ChnParamUser_t *pstChnParamUser,
                      mi_ldc_ChnParamUser_t *pstNewChnParamUser, mi_ldc_ChnParam_t *pstChnParam, mi_ldc_ChnParam_t *pstNewChnParam,
                      MI_U32 u32RegionStart, MI_U32 u32RegionEnd, MI_S32 s32RegionMask)
{
    MI_S32 s32Index;
    MI_S32 s32Count = 0;
    mi_ldc_ViewPara_t *pstViewPara;
    mi_ldc_ViewParaUser_t *pstViewParaUser;

    DBG_ENTER();
    for (s32Index = u32RegionStart; s32Index < u32RegionEnd; s32Index++)
    {
        pstViewPara = &pstChnParam->stViewPara[s32Index];
        pstViewParaUser = &pstChnParamUser->stViewPara[s32Index];
        if (pstViewPara->eRegionMode == MI_LDC_REGION_MAP2BIN)
        {
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstViewParaUser->stMapInfo.stXmap);
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstViewParaUser->stMapInfo.stYmap);
        }
        LDC_EPTZ_LdcParaDeconf(&pstViewPara->stEptzPara);
        if (s32RegionMask & REGION_OPT_MOD)
        {
            CamOsMemcpy(pstViewPara, &pstNewChnParam->stViewPara[s32Count++], sizeof(mi_ldc_ViewPara_t));
        }
    }
    DBG_EXIT();
}

static void _MI_LDC_ParaDeconf(mi_ldc_ChnInfo_t *pstChnInfo, mi_ldc_ChnParamUser_t *pstChnParamUser,
                               mi_ldc_ChnParamUser_t *pstNewChnParamUser, mi_ldc_ChnParam_t *pstChnParam,
                               mi_ldc_ChnParam_t *pstNewChnParam)
{
    MI_S32 s32Index;
    MI_S32 s32TotalRegionNum = 0;
    MI_LDC_DEV devId = pstChnInfo->u8DevId;
    MI_LDC_CHN chnId = pstChnInfo->u16ChnId;
    mi_ldc_ChnParam_t *pstRefChnParam;

    if (pstChnParam == NULL)
    {
        return;
    }
    if (pstChnParam->bCustom)
    {
        for (s32Index = 0; s32Index < pstChnParam->u8PlaneNum; s32Index++)
        {
            s32TotalRegionNum += pstChnParam->u32RegionNumArry[s32Index];
        }
        for (s32Index = 0; s32Index < s32TotalRegionNum; s32Index++)
        {
            mi_ldc_ViewPara_t *pstViewPara = &pstChnParam->stViewPara[s32Index];
            mi_ldc_ViewParaUser_t *pstViewParaUser = &pstChnParamUser->stViewPara[s32Index];

            if (pstViewPara->eRegionMode == MI_LDC_REGION_MAP2BIN)
            {
                MI_LDC_FreeLdcImplBuf(devId, chnId, &pstViewParaUser->stMapInfo.stXmap);
                MI_LDC_FreeLdcImplBuf(devId, chnId, &pstViewParaUser->stMapInfo.stYmap);
            }
            LDC_EPTZ_LdcParaDeconf(&pstViewPara->stEptzPara);
        }
    }
    pstRefChnParam = pstNewChnParam != NULL ? pstNewChnParam : pstChnInfo->pstChnParam;
    if (pstChnParam->stCalibInfo.phyAddr != pstRefChnParam->stCalibInfo.phyAddr
        || pstChnInfo->stChnParamUser.eCurUsrTaskStatus == E_MI_LDC_USRCHN_STATE_DESTROYED)
    {
        MI_LDC_FreeLdcImplBuf(devId, chnId, &pstChnParamUser->stCalibInfo);
        pstChnParam->stCalibInfo = pstChnParamUser->stCalibInfo;
    }

    switch (pstChnParam->eWorkMode)
    {
    case MI_LDC_WORKMODE_LDC:
        if (!pstChnParam->bCustom)
        {
            REGION_OPT_FLAG_E eOpt = REGION_OPT_DEL;
            MI_U32 u32RegionNum = pstChnParam->u32RegionNum;

            if (pstNewChnParam != NULL)
            {
                eOpt = pstNewChnParam->s32RegionMask;
                u32RegionNum = pstNewChnParam->u32RegionNum;
                CamOsMemcpy(pstChnParam, pstNewChnParam, sizeof(mi_ldc_ChnParam_t));
            }
            MI_LDC_RegionOpt(devId, chnId, pstChnParamUser, pstNewChnParamUser, pstChnParam, pstNewChnParam, 0, u32RegionNum, eOpt);
            goto COPY_USER;
        }
        break;
    case MI_LDC_WORKMODE_DIS_LDC:
        if (pstNewChnParam != NULL)
        {
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstNewChnParam->stCalibInfo);
            pstNewChnParam->stCalibInfo = pstNewChnParam->stTmpCalibInfo;
        }
        else
        {
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstChnParam->stTmpCalibInfo);
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstChnParam->stCalibInfo);
        }
        /* fall through */
    case MI_LDC_WORKMODE_DIS:
        for (s32Index = 0; s32Index < pstChnParam->u32RegionNum; s32Index++)
        {
            LDC_EPTZ_RscParaDeconf(&pstChnParam->stViewPara[s32Index].stEptzPara);
            if (pstNewChnParam != NULL)
            {
                LDC_EPTZ_RscParaDeconf(&pstNewChnParam->stViewPara[s32Index].stEptzPara);
            }
        }
        break;
    case MI_LDC_WORKMODE_PMF:
        LDC_EPTZ_PmfParaDeconf(&pstChnParam->stViewPara[0].stEptzPara);
        break;
    case MI_LDC_WORKMODE_LDC_HORIZONTAL:
        LDC_CV_LdcHorParaDeconf(&pstChnParam->stViewPara[0].stCvPara);
        break;
    case MI_LDC_WORKMODE_STITCH:
    case MI_LDC_WORKMODE_NIR:
    case MI_LDC_WORKMODE_DPU:
        LDC_CV_StitchParaDeconf(&pstChnParam->stViewPara[0].stCvPara);
        break;
    default:
        break;
    }
    if (pstNewChnParam != NULL)
    {
        CamOsMemcpy(pstChnParam, pstNewChnParam, LDC_CHN_PARAM_SIZE);
        MI_SYS_FlushInvCache(pstChnParam, LDC_CHN_PARAM_SIZE);
    }

COPY_USER:
    if (pstNewChnParamUser != NULL)
    {
        CamOsMemcpy(pstChnParamUser, pstNewChnParamUser, sizeof(mi_ldc_ChnParamUser_t));
    }
}

MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_DestroyChannel_t stDestroyChn = {0};
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_S32 s32WorkMode;

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_LOCK_CHN(devId, chnId);
    stDestroyChn.devId = devId;
    stDestroyChn.chnId = chnId;
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    LDC_ASSERT(pstChnInfo != NULL);
    LDC_ASSERT(pstChnInfo->pstChnParam != NULL);
    if (pstChnInfo->stChnParamUser.eCurUsrTaskStatus == E_MI_LDC_USRCHN_STATE_CREATED)
    {
        s32WorkMode = pstChnInfo->pstChnParam->eWorkMode;
        pstChnInfo->stChnParamUser.eCurUsrTaskStatus = E_MI_LDC_USRCHN_STATE_DESTROYED;
        if (LDC_IS_DIS_MODE(s32WorkMode))
        {
            LDC_UNLOCK_CHN(devId, chnId);
            CamOsThreadJoin(g_stLdcModuleInfo.adisCalcRstTask[LDC_CHN_IDX(devId, chnId)]);
            CamOsTsemDown(LDC_CHN_LOCK(devId, chnId));
        }
        MI_LDC_Munmap(pstChnInfo->pstDisPool, sizeof(mi_ldc_DisEventPool_t));
    }
    LDC_GENBIN_LibDeInit(pstChnInfo);
    _MI_LDC_ParaDeconf(pstChnInfo, &pstChnInfo->stChnParamUser, NULL, pstChnInfo->pstChnParam, NULL);
    MI_SYS_FlushInvCache(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    MI_LDC_Munmap(pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    g_stLdcModuleInfo.apstChnInfo[LDC_CHN_IDX(devId, chnId)] = NULL;
    CamOsMemRelease(pstChnInfo);
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DESTROY_CHANNEL, &stDestroyChn);
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_SetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstInputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_LDC_SetInputPortAttr_t stLdcSetInputAttr = {0};

    DBG_INFO("Function In\n");
    if (pstInputAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo->pstChnParam->eWorkMode == 0)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0)
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("cannot change input attr\n");
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->u32RegionNum != 0 && pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;

        s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnInfo->pstChnParam, &pstChnInfo->stChnParamUser, pstInputAttr,
                                     &pstChnInfo->pstChnParam->stSetOutputAttr, NULL, &pstConfig, &s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, 0, pstConfig, s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    pstChnInfo->pstChnParam->stSetInputAttr = *pstInputAttr;
    stLdcSetInputAttr.devId = devId;
    stLdcSetInputAttr.chnId = chnId;
    CamOsMemcpy(&stLdcSetInputAttr.stSetInputAttr, pstInputAttr, sizeof(MI_LDC_InputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_SET_INPUT_PORT_ATTR, &stLdcSetInputAttr);

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstInputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_LDC_SetInputPortAttr_t stLdcSetInputAttr = {0};

    DBG_INFO("Function In\n");
    if (pstInputAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo->pstChnParam->eWorkMode == 0)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        goto EXIT;
    }
    stLdcSetInputAttr.devId = devId;
    stLdcSetInputAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_GET_INPUT_PORT_ATTR, &stLdcSetInputAttr);
    CamOsMemcpy(&pstChnInfo->pstChnParam->stSetInputAttr, &stLdcSetInputAttr.stSetInputAttr, sizeof(MI_LDC_InputPortAttr_t));
    *pstInputAttr = pstChnInfo->pstChnParam->stSetInputAttr;
    DBG_INFO("Function Exit\n");

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    return s32Ret;
}

MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_LDC_SetOutputPortAttr_t stLdcSetOutputAttr = {0};

    DBG_INFO("Function In\n");
    if (pstOutputAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo == NULL)
    {
        s32Ret = MI_ERR_LDC_CHN_NOT_CREATE;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == 0)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("cannot change output attr\n");
        goto EXIT;
    }
    if (pstOutputAttr->u16Width == 0 || pstOutputAttr->u16Height == 0)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->u32RegionNum != 0 && pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;

        s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnInfo->pstChnParam, &pstChnInfo->stChnParamUser,
                                     &pstChnInfo->pstChnParam->stSetInputAttr, pstOutputAttr, NULL, &pstConfig, &s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, 0, pstConfig, s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    pstChnInfo->pstChnParam->stSetOutputAttr = *pstOutputAttr;
    stLdcSetOutputAttr.devId = devId;
    stLdcSetOutputAttr.chnId = chnId;
    CamOsMemcpy(&stLdcSetOutputAttr.stSetOutputAttr, pstOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_SET_OUTPUT_PORT_ATTR, &stLdcSetOutputAttr);
    DBG_INFO("Function Exit\n");

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    return s32Ret;
}

MI_S32 MI_LDC_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_LDC_SetOutputPortAttr_t stLdcSetOutputAttr = {0};

    DBG_INFO("Function In\n");
    if (pstOutputAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo == NULL)
    {
        s32Ret = MI_ERR_LDC_CHN_NOT_CREATE;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == 0)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        goto EXIT;
    }
    stLdcSetOutputAttr.devId = devId;
    stLdcSetOutputAttr.chnId = chnId;
    CamOsMemcpy(&stLdcSetOutputAttr.stSetOutputAttr, pstOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_GET_OUTPUT_PORT_ATTR, &stLdcSetOutputAttr);
    CamOsMemcpy(&pstChnInfo->pstChnParam->stSetOutputAttr, &stLdcSetOutputAttr.stSetOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    CamOsMemcpy(pstOutputAttr, &pstChnInfo->pstChnParam->stSetOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    DBG_INFO("Function Exit\n");

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    return s32Ret;
}

MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StartChannel_t stStarChn = {0};

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_CHECK_CHN_CREATED(devId, chnId);
    stStarChn.devId = devId;
    stStarChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_START_CHANNEL, &stStarChn);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StopChannel_t stStopChn = {0};

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_CHECK_CHN_CREATED(devId, chnId);
    stStopChn.devId = devId;
    stStopChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_STOP_CHANNEL, &stStopChn);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_LDC_AttachChn_t stAttachChn = {0};

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_CHECK_CHN_CREATED(devId, chnId);
    if (pstChnPort == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    stAttachChn.devId = devId;
    stAttachChn.chnId = chnId;
    CamOsMemcpy(&stAttachChn.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_ATTACH_TO_CHN, &stAttachChn);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_LDC_DetachChn_t stDetachChn = {0};

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_BUTT);
    LDC_CHECK_CHN_CREATED(devId, chnId);
    if (pstChnPort == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    stDetachChn.devId = devId;
    stDetachChn.chnId = chnId;
    CamOsMemcpy(&stDetachChn.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DETACH_FROM_CHN, &stDetachChn);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetRegionBorderMappedPointCnt(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_U32 u32RegionId, MI_U32 *pu32PointCnt)
{
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret;

    DBG_ENTER();
    if (pu32PointCnt == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    s32Ret = LDC_GENBIN_MapBorderInit(pstChnInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Map-border Initialization failure!\n");
        goto EXIT;
    }
    s32Ret = LDC_GENBIN_MapBorderGetSize(pstChnInfo, u32RegionId, pu32PointCnt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to get the size of map-border\n");
        goto EXIT;
    }
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    LDC_GENBIN_MapBorderDeInit(pstChnInfo);
    LDC_UNLOCK_CHN(devId, chnId);
    return s32Ret;
}

MI_S32 MI_LDC_GetRegionBorderMappedPoints(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_U32 u32RegionId, MI_LDC_Point_t *pstPoints)
{
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret;

    DBG_ENTER();
    if (pstPoints == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    s32Ret = LDC_GENBIN_MapBorderGetData(pstChnInfo, u32RegionId, pstPoints);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("fail to get map-border data!\n");
        LDC_GENBIN_MapBorderDeInit(pstChnInfo);
        LDC_UNLOCK_CHN(devId, chnId);
        return s32Ret;
    }
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_EXIT();
    return MI_SUCCESS;
}

MI_S32 MI_LDC_GetChnLDCAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnLDCAttr_t *pstChnLDCAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParam_t *pstChnParam;
    LDC_EPTZ_LdcPara_t stLdcEptzPara = {0};
    MI_LDC_RegionAttr_t *pstRegionAttr;
    mi_ldc_ViewPara_t *pstViewPara;

    DBG_INFO("Function In\n");
    if (pstChnLDCAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    pstChnParam = pstChnInfo->pstChnParam;
    if (pstChnParam->eWorkMode != MI_LDC_WORKMODE_LDC && pstChnParam->eWorkMode != MI_LDC_WORKMODE_DIS_LDC)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("current mode:%d\n", pstChnParam->eWorkMode);
        goto EXIT;
    }
    pstChnLDCAttr->bBgColor = pstChnParam->bBgColor;
    pstChnLDCAttr->u32BgColor = pstChnParam->u32BgColor;
    pstChnLDCAttr->u32RegionNum = pstChnParam->u32RegionNum;
    pstChnLDCAttr->eMountMode = pstChnParam->eMountMode;
    DBG_INFO("bBgColor     :%d\n", pstChnLDCAttr->bBgColor);
    DBG_INFO("u32BgColor   :0x%x\n", pstChnLDCAttr->u32BgColor);
    DBG_INFO("u32RegionNum :%d\n", pstChnLDCAttr->u32RegionNum);
    DBG_INFO("eMountMode   :%d\n", pstChnLDCAttr->eMountMode);
    for (s32Index = 0; s32Index < pstChnParam->u32RegionNum; s32Index++)
    {
        pstRegionAttr = &pstChnLDCAttr->stRegionAttr[s32Index];
        pstViewPara = &pstChnParam->stViewPara[s32Index];
        pstRegionAttr->eRegionMode = pstViewPara->eRegionMode;
        pstRegionAttr->u8Map2RegionId = pstViewPara->u32MapRegionId;
        pstRegionAttr->stOutRect = pstViewPara->stOutRect;
        DBG_INFO("regionIndex:%d, eRegionMode: %d, MapRegionId: %d\n", s32Index, pstRegionAttr->eRegionMode,
                 pstRegionAttr->u8Map2RegionId);
        DBG_INFO("  out_rect, x:%d y:%d w:%d h:%d\n", pstRegionAttr->stOutRect.u16X, pstRegionAttr->stOutRect.u16Y,
                 pstRegionAttr->stOutRect.u16Width, pstRegionAttr->stOutRect.u16Height);
        stLdcEptzPara.u32RegionIndex = s32Index;
        stLdcEptzPara.eMountMode = pstChnLDCAttr->eMountMode;
        stLdcEptzPara.pstCalibInfo = &pstChnLDCAttr->stCalibInfo;
        stLdcEptzPara.pstRegionAttr = pstRegionAttr;
        s32Ret = LDC_EPTZ_LdcTransParaToAttr(&stLdcEptzPara, &pstViewPara->stEptzPara);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        if (pstRegionAttr->eRegionMode == MI_LDC_REGION_MAP2BIN)
        {
            pstRegionAttr->stRegionMapInfo.u32Grid = pstViewPara->stMapInfo.u32Grid;
            DBG_INFO("  Grid:%d\n", pstRegionAttr->stRegionMapInfo.u32Grid);
        }
        else
        {
            DBG_INFO("  eCropMode          :%d\n", pstRegionAttr->stRegionPara.eCropMode);
            DBG_INFO("  s32Pan             :%d\n", pstRegionAttr->stRegionPara.s32Pan);
            DBG_INFO("  s32Tilt            :%d\n", pstRegionAttr->stRegionPara.s32Tilt);
            DBG_INFO("  s32ZoomH           :%d\n", pstRegionAttr->stRegionPara.s32ZoomH);
            DBG_INFO("  s32ZoomV           :%d\n", pstRegionAttr->stRegionPara.s32ZoomV);
            DBG_INFO("  s32InRadius        :%d\n", pstRegionAttr->stRegionPara.s32InRadius);
            DBG_INFO("  s32OutRadius       :%d\n", pstRegionAttr->stRegionPara.s32OutRadius);
            DBG_INFO("  s32FocalRatio      :%d\n", pstRegionAttr->stRegionPara.s32FocalRatio);
            DBG_INFO("  s32DistortionRatio :%d\n", pstRegionAttr->stRegionPara.s32DistortionRatio);
            DBG_INFO("  s32OutRotate       :%d\n", pstRegionAttr->stRegionPara.s32OutRotate);
        }
    }
    DBG_INFO("CalibInfo : \n");
    DBG_INFO("  s32FisheyeRadius:%d \n", pstChnLDCAttr->stCalibInfo.s32FisheyeRadius);
    DBG_INFO("  s32CenterXOffset:%d \n", pstChnLDCAttr->stCalibInfo.s32CenterXOffset);
    DBG_INFO("  s32CenterYOffset:%d \n", pstChnLDCAttr->stCalibInfo.s32CenterYOffset);

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_ReorderLdcCfg(MI_LDC_ChnLDCAttr_t *pstChnLDCAttr, LDC_GENBIN_Bin_t **pstConfig)
{
    MI_S32 s32Index;
    MI_S32 s32Count = 0;
    MI_LDC_BIN_Config_t *pViewBinAddr;
    LDC_GENBIN_Bin_t *pstTempCfg;

    DBG_INFO("Function In\n");
    pstTempCfg = CamOsMemCalloc(pstChnLDCAttr->u32RegionNum, sizeof(LDC_GENBIN_Bin_t));
    if (pstTempCfg == NULL)
    {
        DBG_ERR("failed to alloc memory\n");
        return MI_ERR_LDC_NOMEM;
    }
    for (s32Index = 0; s32Index < pstChnLDCAttr->u32RegionNum; s32Index++)
    {
        if (pstChnLDCAttr->stRegionAttr[s32Index].eRegionMode == MI_LDC_REGION_BUTT)
        {
            pstTempCfg[s32Index].eType = E_LDC_GENBIN_TYPE_BUTT;
            continue;
        }
        CamOsMemcpy(&pstTempCfg[s32Index], &(*pstConfig)[s32Count], sizeof(LDC_GENBIN_Bin_t));
        pViewBinAddr = (*pstConfig)[s32Count].stBuf.pUsrVirAddr;
        pViewBinAddr->stHeader.u32Id = s32Index;
        s32Count++;
    }
    CamOsMemRelease(*pstConfig);
    *pstConfig = pstTempCfg;
    DBG_INFO("Function Exit\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_InitChnDisLdcCompositeAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_ChnParam_t *pstChnParam,
                                                 const MI_LDC_ChnLDCAttr_t *pstChnLDCAttr, const MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    MI_S32 s32Ret;

    if (pstChnParam == NULL || (pstChnLDCAttr == NULL && pstChnDISAttr == NULL))
    {
        DBG_ERR("attr have ill: pstChnParam[%px], pstChnLDCAttr[%px], pstChnDISAttr[%px]\n", pstChnParam, pstChnLDCAttr,
                pstChnDISAttr);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (pstChnDISAttr != NULL && pstChnDISAttr->eMode != MI_LDC_DIS_GYRO)
    {
        DBG_ERR("This composite function can't support the dis[%u] mode\n", pstChnDISAttr->eMode);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (pstChnLDCAttr != NULL)
    {
        if (pstChnLDCAttr->stCalibInfo.pCalibPolyBinAddr == NULL || pstChnLDCAttr->stCalibInfo.u32CalibPolyBinSize == 0)
        {
            DBG_ERR("This composite function need to set pstChnLDCAttr->stCalibInfo structure which called the "
                    "MI_LDC_SetChnLdcAttr interface: pCalibPolyBinAddr[%px], u32CalibPolyBinSize[%u]\n",
                    pstChnLDCAttr->stCalibInfo.pCalibPolyBinAddr, pstChnLDCAttr->stCalibInfo.u32CalibPolyBinSize);
            return MI_ERR_LDC_ILLEGAL_PARAM;
        }
        if (pstChnParam->stTmpCalibInfo.pUsrVirAddr != NULL)
        {
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstChnParam->stTmpCalibInfo);
        }
        s32Ret = MI_LDC_DupMmaBuf(devId, chnId, "LdcCalibInfo", &pstChnParam->stTmpCalibInfo,
                                  pstChnLDCAttr->stCalibInfo.pCalibPolyBinAddr, pstChnLDCAttr->stCalibInfo.u32CalibPolyBinSize,
                                  FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("cannot alloc mem memory, ret[0x%x]\n", s32Ret);
            return s32Ret;
        }
        pstChnParam->u32RegionNum = 0;
        pstChnParam->s32CenterXOffset = pstChnLDCAttr->stCalibInfo.s32CenterXOffset;
        pstChnParam->s32CenterYOffset = pstChnLDCAttr->stCalibInfo.s32CenterYOffset;
        pstChnParam->s32FisheyeRadius = pstChnLDCAttr->stCalibInfo.s32FisheyeRadius;
    }
    else if (pstChnParam->stTmpCalibInfo.pUsrVirAddr == NULL)
    {
        DBG_ERR("This composite function need to call the MI_LDC_SetChnLdcAttr interface frist, and then the "
                "MI_LDC_SetChnDisAttr interface later\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    DBG_INFO("TmpCalibInfo:VA[%px] PA[0x%llx] Size[0x%x]\n", pstChnParam->stTmpCalibInfo.pUsrVirAddr,
             pstChnParam->stTmpCalibInfo.phyAddr, pstChnParam->stTmpCalibInfo.u32BufSize);
    return MI_SUCCESS;
}

static void _MI_LDC_UpdateChnDisLdcCompositeAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_ChnParam_t *pstChnParam,
                                                 mi_ldc_ChnParam_t *pstNewestChnParam)
{
    if (pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS_LDC)
    {
        MI_LDC_FreeLdcImplBuf(devId, chnId, &pstNewestChnParam->stCalibInfo);
        pstNewestChnParam->stCalibInfo = pstNewestChnParam->stTmpCalibInfo;
    }
    CamOsMemcpy(pstChnParam, pstNewestChnParam, LDC_CHN_PARAM_SIZE);
}

MI_S32 MI_LDC_SetChnLDCAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnLDCAttr_t *pstChnLDCAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index;
    MI_S32 s32Count = 0;
    mi_ldc_ChnParam_t *pstChnParam = NULL;
    mi_ldc_ChnParamUser_t *pstChnParamUser = NULL;
    LDC_EPTZ_LdcPara_t stLdcEptzPara = {0};
    MI_LDC_RegionAttr_t *pstRegionAttr;
    mi_ldc_ViewPara_t *pstViewPara;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_LDC_SensorCalibInfo_t stLdcCalibInfo = {0};

    DBG_INFO("Function In\n");
    if (pstChnLDCAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo->pstChnParam->eWorkMode != MI_LDC_WORKMODE_LDC
        && pstChnInfo->pstChnParam->eWorkMode != MI_LDC_WORKMODE_DIS_LDC)
    {
        s32Ret = MI_ERR_LDC_NULL_PTR;
        DBG_ERR("not Support change workmode:%d \n", pstChnInfo->pstChnParam->eWorkMode);
        goto EXIT_DECONF;
    }
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS_LDC)
    {
        s32Ret = _MI_LDC_InitChnDisLdcCompositeAttr(devId, chnId, pstChnInfo->pstChnParam, pstChnLDCAttr, NULL);
        goto EXIT_DECONF;
    }
    if (pstChnLDCAttr->u32RegionNum == 0 || pstChnLDCAttr->u32RegionNum > LDC_MAX_REGION_NUM)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("invalid Ldc RegionNum :%d. must be larger than zero and less than %d\n", pstChnLDCAttr->u32RegionNum,
                LDC_MAX_REGION_NUM);
        goto EXIT_DECONF;
    }
    if (pstChnInfo->pstChnParam->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC && pstChnLDCAttr->u32RegionNum != 1)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("invalid Ldc RegionNum :%d. must be equal to one\n", pstChnLDCAttr->u32RegionNum);
        goto EXIT_DECONF;
    }
    pstChnParam = CamOsMemCalloc(1, LDC_CHN_PARAM_SIZE);
    if (pstChnParam == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_DECONF;
    }
    pstChnParamUser = CamOsMemCalloc(1, sizeof(mi_ldc_ChnParamUser_t));
    if (pstChnParamUser == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_DECONF;
    }
    pstChnParamUser->eCurUsrTaskStatus = pstChnInfo->stChnParamUser.eCurUsrTaskStatus;
    CamOsMemcpy(pstChnParam, pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    pstChnParam->eWorkMode = MI_LDC_WORKMODE_LDC;
    pstChnParam->bBgColor = pstChnLDCAttr->bBgColor;
    pstChnParam->u32BgColor = pstChnLDCAttr->u32BgColor;
    pstChnParam->u32RegionNum = pstChnLDCAttr->u32RegionNum;
    pstChnParam->eMountMode = pstChnLDCAttr->eMountMode;
    pstChnParam->u8PlaneNum = 1;
    pstChnParam->s32RegionMask = 0;

    if (pstChnLDCAttr->stCalibInfo.pCalibPolyBinAddr != NULL && pstChnLDCAttr->stCalibInfo.u32CalibPolyBinSize != 0)
    {
        s32Ret = MI_LDC_DupMmaBuf(devId, chnId, "LdcCalibInfo", &pstChnParam->stCalibInfo,
                                  pstChnLDCAttr->stCalibInfo.pCalibPolyBinAddr, pstChnLDCAttr->stCalibInfo.u32CalibPolyBinSize,
                                  FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("cannot alloc mem memory \n");
            goto EXIT_DECONF;
        }
        _MI_LDC_CreateShadowBuff(&pstChnParam->stCalibInfo, &pstChnParamUser->stCalibInfo);
        pstChnParam->s32CenterXOffset = pstChnLDCAttr->stCalibInfo.s32CenterXOffset;
        pstChnParam->s32CenterYOffset = pstChnLDCAttr->stCalibInfo.s32CenterYOffset;
        pstChnParam->s32FisheyeRadius = pstChnLDCAttr->stCalibInfo.s32FisheyeRadius;
        stLdcCalibInfo.s32CenterXOffset = pstChnLDCAttr->stCalibInfo.s32CenterXOffset;
        stLdcCalibInfo.s32CenterYOffset = pstChnLDCAttr->stCalibInfo.s32CenterYOffset;
        stLdcCalibInfo.s32FisheyeRadius = pstChnLDCAttr->stCalibInfo.s32FisheyeRadius;
    }
    else
    {
        pstChnParamUser->stCalibInfo = pstChnInfo->stChnParamUser.stCalibInfo;
        stLdcCalibInfo.s32CenterXOffset = pstChnInfo->pstChnParam->s32CenterXOffset;
        stLdcCalibInfo.s32CenterYOffset = pstChnInfo->pstChnParam->s32CenterYOffset;
        stLdcCalibInfo.s32FisheyeRadius = pstChnInfo->pstChnParam->s32FisheyeRadius;
    }

    for (s32Index = 0; s32Index < pstChnLDCAttr->u32RegionNum; s32Index++)
    {
        mi_ldc_ViewParaUser_t *pstViewParaUser = &pstChnParamUser->stViewPara[s32Index];

        pstRegionAttr = &pstChnLDCAttr->stRegionAttr[s32Index];
        if (pstRegionAttr->eRegionMode == MI_LDC_REGION_BUTT)
        {
            if (pstChnInfo->pstChnParam->u32RegionNum == 0)
            {
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                DBG_ERR("Invalid RegionMode:%d\n", pstChnLDCAttr->stRegionAttr[s32Index].eRegionMode);
                goto EXIT_DECONF;
            }
            pstChnParam->s32RegionMask &= ~(1 << s32Index);
            continue;
        }
        if (pstChnInfo->pstChnParam->u32RegionNum != 0)
        {
            pstViewPara = &pstChnParam->stViewPara[s32Count++];
            pstChnParam->u32RegionNum = s32Count;
        }
        else
        {
            pstViewPara = &pstChnParam->stViewPara[s32Index];
        }
        pstChnParam->s32RegionMask |= 1 << s32Index;
        stLdcEptzPara.u32RegionIndex = s32Index;
        stLdcEptzPara.eMountMode = pstChnLDCAttr->eMountMode;
        stLdcEptzPara.pstCalibInfo = &stLdcCalibInfo;
        stLdcEptzPara.pstRegionAttr = pstRegionAttr;
        if (pstRegionAttr->eRegionMode == MI_LDC_REGION_MAP2BIN)
        {
            s32Ret = MI_LDC_DupMmaBuf(devId, chnId, "LdcXmap", &pstViewParaUser->stMapInfo.stXmap,
                                      pstRegionAttr->stRegionMapInfo.pXmapAddr, pstRegionAttr->stRegionMapInfo.u32XmapSize, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR("region:%d invalid dispmap X\n", s32Index);
                goto EXIT_DECONF;
            }
            s32Ret = MI_LDC_DupMmaBuf(devId, chnId, "LdcYmap", &pstViewParaUser->stMapInfo.stYmap,
                                      pstRegionAttr->stRegionMapInfo.pYmapAddr, pstRegionAttr->stRegionMapInfo.u32YmapSize, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR("region:%d invalid dispmap Y\n", s32Index);
                goto EXIT_DECONF;
            }
            pstViewPara->stMapInfo.u32Grid = pstRegionAttr->stRegionMapInfo.u32Grid;
        }
        pstViewPara->eRegionMode = pstRegionAttr->eRegionMode;
        pstViewPara->stOutRect = pstRegionAttr->stOutRect;
        pstViewPara->u32MapRegionId = pstRegionAttr->u8Map2RegionId;
        s32Ret = LDC_EPTZ_LdcParaConfig(&stLdcEptzPara, &pstViewPara->stEptzPara);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("fail to parse the outside ldc attribution!\n");
            goto EXIT_DECONF;
        }
    }

    if (pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0 && pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;
        MI_U32 u32Index;

        for (u32Index = 0; u32Index < pstChnLDCAttr->u32RegionNum; u32Index++)
        {
            pstChnParam->stViewPara[u32Index].stEptzPara.tconfig_para.in_width = pstChnInfo->pstChnParam->stSetInputAttr.u16Width;
            pstChnParam->stViewPara[u32Index].stEptzPara.tconfig_para.in_height =
                pstChnInfo->pstChnParam->stSetInputAttr.u16Height;
        }
        if (pstChnParam->s32RegionMask != 0)
        {
            s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnParam, pstChnParamUser, &pstChnInfo->pstChnParam->stSetInputAttr,
                                         &pstChnInfo->pstChnParam->stSetOutputAttr, NULL, &pstConfig, &s32CfgNum);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR("fail to generate bin!\n");
                goto EXIT_DECONF;
            }
        }
        if (pstChnLDCAttr->u32RegionNum < pstChnInfo->pstChnParam->u32RegionNum)
        {
            MI_LDC_RegionOpt(devId, chnId, &pstChnInfo->stChnParamUser, pstChnParamUser, pstChnInfo->pstChnParam, NULL,
                             pstChnLDCAttr->u32RegionNum, pstChnInfo->pstChnParam->u32RegionNum, REGION_OPT_DEL);
        }
        if (pstChnParam->u32RegionNum < pstChnLDCAttr->u32RegionNum || pstChnParam->s32RegionMask == 0)
        {
            s32Ret = MI_LDC_ReorderLdcCfg(pstChnLDCAttr, &pstConfig);
            s32CfgNum = pstChnLDCAttr->u32RegionNum;
            if (s32Ret != MI_SUCCESS)
            {
                goto EXIT_DECONF;
            }
        }
        s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, 0, pstConfig, s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DECONF;
        }
    }
    pstChnParam->u32RegionNum = pstChnLDCAttr->u32RegionNum;
    pstChnParam->s32RegionMask |= REGION_OPT_MOD;
    _MI_LDC_ParaDeconf(pstChnInfo, &pstChnInfo->stChnParamUser, pstChnParamUser, pstChnInfo->pstChnParam, pstChnParam);
    s32Ret = MI_SUCCESS;
    goto EXIT;

EXIT_DECONF:
    _MI_LDC_ParaDeconf(pstChnInfo, pstChnParamUser, NULL, pstChnParam, NULL);
EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    if (pstChnParam != NULL)
    {
        CamOsMemRelease(pstChnParam);
    }
    if (pstChnParamUser != NULL)
    {
        CamOsMemRelease(pstChnParamUser);
    }
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetChnDISAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    MI_S32 s32Ret;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParam_t *pstChnParam;
    LDC_EPTZ_RscPara_t stRscPara = {0};

    DBG_INFO("Function In\n");
    if (pstChnDISAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DIS);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    pstChnParam = pstChnInfo->pstChnParam;
    if (!LDC_IS_DIS_MODE(pstChnParam->eWorkMode))
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("current mode[%d] not support\n", pstChnParam->eWorkMode);
        goto EXIT;
    }
    s32Ret = LDC_EPTZ_RscTransParaToAttr(&stRscPara, &pstChnParam->stViewPara[0].stEptzPara);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    *pstChnDISAttr = pstChnParam->stViewPara[0].stDisAttr;
    DBG_INFO("--------------- DisAttr start ---------------\n");
    DBG_INFO("\teMode:%u\n", pstChnDISAttr->eMode);
    DBG_INFO("\teSceneType:%u\n", pstChnDISAttr->eSceneType);
    DBG_INFO("\teMotionLevel:%u\n", pstChnDISAttr->eMotionLevel);
    DBG_INFO("\tu32UserSliceNum:%u\n", pstChnDISAttr->u32UserSliceNum);
    DBG_INFO("\tu32FocalLengthX:%u\n", pstChnDISAttr->u32FocalLengthX);
    DBG_INFO("\tu32FocalLengthY:%u\n", pstChnDISAttr->u32FocalLengthY);
    DBG_INFO("\tu8CropRatio:%u\n", pstChnDISAttr->u8CropRatio);
    DBG_INFO("\tas32RotationMatrix:[0x%x 0x%x 0x%x, 0x%x 0x%x 0x%x, 0x%x 0x%x 0x%x]\n", pstChnDISAttr->as32RotationMatrix[0],
             pstChnDISAttr->as32RotationMatrix[1], pstChnDISAttr->as32RotationMatrix[2], pstChnDISAttr->as32RotationMatrix[3],
             pstChnDISAttr->as32RotationMatrix[4], pstChnDISAttr->as32RotationMatrix[5], pstChnDISAttr->as32RotationMatrix[6],
             pstChnDISAttr->as32RotationMatrix[7], pstChnDISAttr->as32RotationMatrix[8]);
    DBG_INFO("--------------- DisAttr end ---------------\n");

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

#define LDC_IS_CROP_RATIO_VALID(u8CropRatio) ((u8CropRatio) >= 50 && (u8CropRatio) <= 98)

static MI_S32 _MI_LDC_CheckDisNoneAttr(MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    if (!LDC_IS_CROP_RATIO_VALID(pstChnDISAttr->u8CropRatio))
    {
        DBG_ERR("dis attr have ill u8CropRatio[%u] value\n", pstChnDISAttr->u8CropRatio);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_CheckDisGmeAttr(MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    if (pstChnDISAttr->eMotionLevel >= MI_LDC_DIS_MOTION_BUTT || pstChnDISAttr->eSceneType >= MI_LDC_DIS_SCENE_BUTT
        || !LDC_IS_CROP_RATIO_VALID(pstChnDISAttr->u8CropRatio))
    {
        DBG_ERR("dis attr have ill value: eMotionLevel[%u], eSceneType[%u], u8CropRatio[%u]\n", pstChnDISAttr->eMotionLevel,
                pstChnDISAttr->eSceneType, pstChnDISAttr->u8CropRatio);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_CheckDisGyroAttr(MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    MI_S32 as32BadRotationMatrix[3] = {0};

    if (pstChnDISAttr->u32FocalLengthX == 0 || pstChnDISAttr->u32FocalLengthY == 0 || pstChnDISAttr->u32UserSliceNum == 0
        || pstChnDISAttr->u32UserSliceNum > LDC_MAX_REGION_NUM
        || CamOsMemcmp(&pstChnDISAttr->as32RotationMatrix[0], as32BadRotationMatrix, sizeof(as32BadRotationMatrix)) == 0
        || CamOsMemcmp(&pstChnDISAttr->as32RotationMatrix[3], as32BadRotationMatrix, sizeof(as32BadRotationMatrix)) == 0
        || CamOsMemcmp(&pstChnDISAttr->as32RotationMatrix[6], as32BadRotationMatrix, sizeof(as32BadRotationMatrix)) == 0)
    {
        DBG_ERR("dis attr have ill value: u32FocalLengthX[%u], u32FocalLengthY[%u], u32UserSliceNum[%u]\n"
                "as32RotationMatrix[0x%x 0x%x 0x%x, 0x%x 0x%x 0x%x, 0x%x 0x%x 0x%x]\n",
                pstChnDISAttr->u32FocalLengthX, pstChnDISAttr->u32FocalLengthY, pstChnDISAttr->u32UserSliceNum,
                pstChnDISAttr->as32RotationMatrix[0], pstChnDISAttr->as32RotationMatrix[1], pstChnDISAttr->as32RotationMatrix[2],
                pstChnDISAttr->as32RotationMatrix[3], pstChnDISAttr->as32RotationMatrix[4], pstChnDISAttr->as32RotationMatrix[5],
                pstChnDISAttr->as32RotationMatrix[6], pstChnDISAttr->as32RotationMatrix[7], pstChnDISAttr->as32RotationMatrix[8]);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_CheckDisAttr(MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    MI_S32 s32Ret;

    switch (pstChnDISAttr->eMode)
    {
    case MI_LDC_DIS_NONE:
        s32Ret = _MI_LDC_CheckDisNoneAttr(pstChnDISAttr);
        break;
    case MI_LDC_DIS_GME_6DOF:
    case MI_LDC_DIS_GME_8DOF:
        s32Ret = _MI_LDC_CheckDisGmeAttr(pstChnDISAttr);
        break;
    case MI_LDC_DIS_GYRO:
        s32Ret = _MI_LDC_CheckDisGyroAttr(pstChnDISAttr);
        break;
    default:
        DBG_ERR("no support dis mode: %d\n", pstChnDISAttr->eMode);
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        break;
    }
    return s32Ret;
}

MI_S32 MI_LDC_SetChnDISAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnDISAttr_t *pstChnDISAttr)
{
    MI_U32 u32Index = 0;
    MI_S32 s32Ret;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParam_t *pstNewChnParam = NULL;
    LDC_EPTZ_RscPara_t stRscPara = {0};

    if (pstChnDISAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    s32Ret = _MI_LDC_CheckDisAttr(pstChnDISAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DIS);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (!LDC_IS_DIS_MODE(pstChnInfo->pstChnParam->eWorkMode))
    {
        s32Ret = MI_ERR_LDC_NULL_PTR;
        DBG_ERR("not Support change workmode:%d \n", pstChnInfo->pstChnParam->eWorkMode);
        goto EXIT;
    }
    pstNewChnParam = CamOsMemCalloc(1, LDC_CHN_PARAM_SIZE);
    if (pstNewChnParam == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT;
    }
    CamOsMemcpy(pstNewChnParam, pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    if (pstChnInfo->pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS_LDC)
    {
        s32Ret = _MI_LDC_InitChnDisLdcCompositeAttr(devId, chnId, pstNewChnParam, NULL, pstChnDISAttr);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        stRscPara.stCalibInfo.s32CenterXOffset = pstNewChnParam->s32CenterXOffset;
        stRscPara.stCalibInfo.s32CenterYOffset = pstNewChnParam->s32CenterYOffset;
        stRscPara.stCalibInfo.s32FisheyeRadius = pstNewChnParam->s32FisheyeRadius;
        stRscPara.stCalibInfo.pCalibPolyBinAddr = pstNewChnParam->stTmpCalibInfo.pUsrVirAddr;
        stRscPara.stCalibInfo.u32CalibPolyBinSize = pstNewChnParam->stTmpCalibInfo.u32BufSize;
    }
    stRscPara.eDisMode = pstChnDISAttr->eMode;
    if (pstChnDISAttr->eMode == MI_LDC_DIS_GYRO)
    {
        stRscPara.stFocalInfo.u32FocalLengthX = pstChnDISAttr->u32FocalLengthX;
        stRscPara.stFocalInfo.u32FocalLengthY = pstChnDISAttr->u32FocalLengthY;
        pstNewChnParam->u32RegionNum = pstChnDISAttr->u32UserSliceNum;
    }
    else
    {
        pstNewChnParam->u32RegionNum = 1;
    }
    pstNewChnParam->eWorkMode = pstChnInfo->pstChnParam->eWorkMode;
    pstNewChnParam->u8PlaneNum = 1;
    for (u32Index = 0; u32Index < pstNewChnParam->u32RegionNum; u32Index++)
    {
        pstNewChnParam->stViewPara[u32Index].stDisAttr = *pstChnDISAttr;
        pstNewChnParam->stViewPara[u32Index].stEptzPara.tconfig_para.ptchnattr = NULL; /* still the one of the channel */
        s32Ret = LDC_EPTZ_RscParaConfig(&stRscPara, &pstNewChnParam->stViewPara[u32Index].stEptzPara);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    if (pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0 && pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;

        s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstNewChnParam, NULL, &pstChnInfo->pstChnParam->stSetInputAttr,
                                     &pstChnInfo->pstChnParam->stSetOutputAttr, NULL, &pstConfig, &s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        MI_LDC_ReleaseLdcCfg(pstChnInfo, pstConfig, s32CfgNum);
    }
    if (pstChnInfo->pstChnParam != NULL)
    {
        for (u32Index = 0; u32Index < pstNewChnParam->u32RegionNum; u32Index++)
        {
            LDC_EPTZ_RscParaDeconf(&pstChnInfo->pstChnParam->stViewPara[u32Index].stEptzPara);
        }
        _MI_LDC_UpdateChnDisLdcCompositeAttr(devId, chnId, pstChnInfo->pstChnParam, pstNewChnParam);
    }
    CamOsMemRelease(pstNewChnParam);
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return MI_SUCCESS;

EXIT:
    while (u32Index > 0)
    {
        LDC_EPTZ_RscParaDeconf(&pstNewChnParam->stViewPara[--u32Index].stEptzPara);
    }
    CamOsMemRelease(pstNewChnParam);
    LDC_UNLOCK_CHN(devId, chnId);
    return s32Ret;
}

MI_S32 MI_LDC_GetChnPMFAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnPMFAttr_t *pstChnPMFAttr)
{
    MI_S32 s32Ret;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParam_t *pstChnParam;
    LDC_EPTZ_PmfPara_t stPmfPara = {0};

    DBG_INFO("Function In\n");
    if (pstChnPMFAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_PMF);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    pstChnParam = pstChnInfo->pstChnParam;
    if (pstChnParam->eWorkMode != MI_LDC_WORKMODE_PMF)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("current mode:%d\n", pstChnParam->eWorkMode);
        goto EXIT;
    }
    stPmfPara.pas64PMFCoef = pstChnPMFAttr->as64PMFCoef;
    s32Ret = LDC_EPTZ_PmfTransParaToAttr(&stPmfPara, &pstChnParam->stViewPara[0].stEptzPara);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    DBG_INFO("PMF Attr:\n");
    DBG_INFO("  PMFCoef[0]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[0]);
    DBG_INFO("  PMFCoef[1]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[1]);
    DBG_INFO("  PMFCoef[2]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[2]);
    DBG_INFO("  PMFCoef[3]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[3]);
    DBG_INFO("  PMFCoef[4]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[4]);
    DBG_INFO("  PMFCoef[5]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[5]);
    DBG_INFO("  PMFCoef[6]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[6]);
    DBG_INFO("  PMFCoef[7]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[7]);
    DBG_INFO("  PMFCoef[8]:%-16lld\n", pstChnPMFAttr->as64PMFCoef[8]);

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_SetChnPMFAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnPMFAttr_t *pstChnPMFAttr)
{
    MI_S32 s32Ret;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParam_t *pstChnParam = NULL;
    LDC_EPTZ_PmfPara_t stPmfPara = {0};

    DBG_INFO("Function In\n");
    if (pstChnPMFAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_PMF);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo->pstChnParam->eWorkMode != MI_LDC_WORKMODE_PMF)
    {
        s32Ret = MI_ERR_LDC_NULL_PTR;
        DBG_ERR("not Support change workmode:%d \n", pstChnInfo->pstChnParam->eWorkMode);
        goto EXIT_DECONF;
    }
    pstChnParam = CamOsMemCalloc(1, LDC_CHN_PARAM_SIZE);
    if (pstChnParam == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_DECONF;
    }
    CamOsMemcpy(pstChnParam, pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    pstChnParam->eWorkMode = MI_LDC_WORKMODE_PMF;
    pstChnParam->u32RegionNum = 1;
    pstChnParam->u8PlaneNum = 1;
    stPmfPara.pas64PMFCoef = pstChnPMFAttr->as64PMFCoef;
    s32Ret = LDC_EPTZ_PmfParaConfig(&stPmfPara, &pstChnParam->stViewPara[0].stEptzPara);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT_DECONF;
    }
    if (pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0 && pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;

        s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnParam, NULL, &pstChnInfo->pstChnParam->stSetInputAttr,
                                     &pstChnInfo->pstChnParam->stSetOutputAttr, NULL, &pstConfig, &s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DECONF;
        }
        s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, 0, pstConfig, s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DECONF;
        }
    }
    _MI_LDC_ParaDeconf(pstChnInfo, NULL, NULL, pstChnInfo->pstChnParam, pstChnParam);
    goto EXIT;

EXIT_DECONF:
    _MI_LDC_ParaDeconf(pstChnInfo, NULL, NULL, pstChnParam, NULL);
EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    if (pstChnParam != NULL)
    {
        CamOsMemRelease(pstChnParam);
    }
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetChnLDCHorAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnLDCHorAttr_t *pstChnLDCHorAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnLDCHorAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC_HORIZONTAL);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_SetChnLDCHorAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnLDCHorAttr_t *pstChnLdcHorAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnLdcHorAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstChnLdcHorAttr->stCalCfg.pCalibCfgAddr == NULL || pstChnLdcHorAttr->stCalCfg.u32CalibCfgSize == 0)
    {
        DBG_ERR("invalid calibn info\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC_HORIZONTAL);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_GetChnStitchAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnStitchAttr_t *pstChnStitchAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnStitchAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_STITCH);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_SetChnStitchAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnStitchAttr_t *pstChnStitchAttr)
{
    MI_S32 s32Index;

    DBG_INFO("Function In\n");
    if (pstChnStitchAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstChnStitchAttr->u8PairNum >= LDC_MAX_PAIR_NUM)
    {
        DBG_ERR("invalid stDisparity num\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if ((pstChnStitchAttr->stCalCfg.pCalibCfgAddr == NULL || pstChnStitchAttr->stCalCfg.u32CalibCfgSize == 0)
        && pstChnStitchAttr->u8PairNum == 0)
    {
        DBG_ERR("invalid calib info or stDisparity info\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    for (s32Index = 0; s32Index < pstChnStitchAttr->u8PairNum; s32Index++)
    {
        if (pstChnStitchAttr->astDisparity[s32Index].pMapData == NULL || pstChnStitchAttr->astDisparity[s32Index].u32MapSize == 0)
        {
            DBG_ERR("invalid stDisparity info\n");
            return MI_ERR_LDC_NULL_PTR;
        }
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_STITCH);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_GetChnCustomAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnCustomAttr_t *pstChnCustomAttr)
{
    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    if (pstChnCustomAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    return MI_SUCCESS;
}

MI_S32 MI_LDC_SetChnCustomAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnCustomAttr_t *pstChnCustomAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index;
    MI_S32 i;
    MI_LDC_RegionAttr_t stRegionAttr = {0};
    mi_ldc_ChnParam_t *pstChnParam = NULL;
    LDC_EPTZ_LdcPara_t stLdcEptzPara = {0};
    mi_ldc_ViewPara_t *pstViewPara;
    mi_ldc_ViewPara_t *pstCurViewPara;
    mi_ldc_ChnInfo_t *pstChnInfo;
    mi_ldc_ChnParamUser_t *pstChnParamUser = NULL;
    mi_ldc_ViewParaUser_t *pstViewParaUser;

    DBG_INFO("Function In\n");
    if (pstChnCustomAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstChnCustomAttr->u8PlaneNum == 0)
    {
        DBG_ERR("invalid Ldc PlaneNum :%d. must be larger than zero\n", pstChnCustomAttr->u8PlaneNum);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (pstChnInfo->pstChnParam->eWorkMode != MI_LDC_WORKMODE_LDC)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        DBG_ERR("not Support workmode:%d \n", pstChnInfo->pstChnParam->eWorkMode);
        goto EXIT_DECONF;
    }
    for (s32Index = 0; s32Index < pstChnCustomAttr->u8PlaneNum; s32Index++)
    {
        if (pstChnCustomAttr->u8DispMapCntPerPlane[s32Index] == 0)
        {
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            DBG_ERR("invalid Map cnt :%d. must be larger than zero\n", pstChnCustomAttr->u8DispMapCntPerPlane[s32Index]);
            goto EXIT_DECONF;
        }
        for (i = 0; i < pstChnCustomAttr->u8DispMapCntPerPlane[s32Index]; i++)
        {
            MI_LDC_DispMapInfoEx_t *ptemp = &pstChnCustomAttr->astDispMap[s32Index][i];

            if (ptemp->stMap.pXmapAddr == NULL || ptemp->stMap.pYmapAddr == NULL)
            {
                if (pstChnInfo->pstChnParam->u32RegionNum == 0)
                {
                    s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                    DBG_ERR("Plane[%d] Map[%d] is NULL\n", s32Index, i);
                    goto EXIT_DECONF;
                }
                continue;
            }
            if (ptemp->stInRect.u16Height == 0 || ptemp->stInRect.u16Width == 0 || ptemp->stOutRect.u16Height == 0
                || ptemp->stOutRect.u16Width == 0 || ptemp->stMap.u32XmapSize == 0 || ptemp->stMap.u32YmapSize == 0
                || ptemp->stMap.u32Grid == 0)
            {
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                DBG_ERR("invalid map info\n");
                goto EXIT_DECONF;
            }
        }
    }
    for (i = 0; i < pstChnCustomAttr->u8PrivateBufCnt; i++)
    {
        if (pstChnCustomAttr->astPrivateBuf[i].pVirAddr == NULL || pstChnCustomAttr->astPrivateBuf[i].u32BufSize == 0)
        {
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            DBG_ERR("invalid astPrivateBuf info, buff cnt:%d\n", pstChnCustomAttr->u8PrivateBufCnt);
            goto EXIT_DECONF;
        }
    }

    pstChnParam = CamOsMemCalloc(1, LDC_CHN_PARAM_SIZE);
    if (pstChnParam == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_DECONF;
    }
    pstChnParamUser = CamOsMemCalloc(1, sizeof(mi_ldc_ChnParamUser_t));
    if (pstChnParamUser == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_DECONF;
    }
    pstChnParamUser->eCurUsrTaskStatus = pstChnInfo->stChnParamUser.eCurUsrTaskStatus;
    pstChnInfo->pstChnParam->bCustom = TRUE;
    CamOsMemcpy(pstChnParam, pstChnInfo->pstChnParam, LDC_CHN_PARAM_SIZE);
    pstChnParam->u8PlaneNum = pstChnCustomAttr->u8PlaneNum;
    pstViewPara = pstChnParam->stViewPara;
    pstCurViewPara = pstChnInfo->pstChnParam->stViewPara;
    pstViewParaUser = pstChnParamUser->stViewPara;
    for (s32Index = 0; s32Index < pstChnCustomAttr->u8PlaneNum; s32Index++)
    {
        pstChnParam->u32RegionNumArry[s32Index] = pstChnCustomAttr->u8DispMapCntPerPlane[s32Index];
        for (i = 0; i < pstChnParam->u32RegionNumArry[s32Index]; i++)
        {
            MI_LDC_DispMapInfoEx_t *ptemp = &pstChnCustomAttr->astDispMap[s32Index][i];

            if (ptemp->stMap.pXmapAddr == NULL || ptemp->stMap.pYmapAddr == NULL)
            {
                DBG_INFO("map addr is null, no need gen plane[%d] view[%d] bin\n", s32Index, i);
                stRegionAttr.eRegionMode = MI_LDC_REGION_BUTT;
                ptemp->stInRect = pstCurViewPara->stInRect;
                ptemp->stOutRect = pstCurViewPara->stOutRect;
                ptemp->stMap.u32Grid = pstCurViewPara->stMapInfo.u32Grid;
            }
            else
            {
                char mmaName[20] = {0};

                stRegionAttr.eRegionMode = MI_LDC_REGION_MAP2BIN;
                s32Ret = MI_LDC_DupMmaBuf(devId, chnId, mmaName, &pstViewParaUser->stMapInfo.stXmap, ptemp->stMap.pXmapAddr,
                                          ptemp->stMap.u32XmapSize, FALSE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR("region:%d invalid dispmap X\n", s32Index);
                    goto EXIT_DECONF;
                }
                CamOsSnprintf(mmaName, sizeof(mmaName), "Ldc%dChn%dP%dYmap%d", devId, chnId, s32Index, i);
                s32Ret = MI_LDC_DupMmaBuf(devId, chnId, mmaName, &pstViewParaUser->stMapInfo.stYmap, ptemp->stMap.pYmapAddr,
                                          ptemp->stMap.u32YmapSize, FALSE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR("region:%d invalid dispmap Y\n", s32Index);
                    goto EXIT_DECONF;
                }
            }
            stRegionAttr.stRegionMapInfo.u32Grid = ptemp->stMap.u32Grid;
            stRegionAttr.stRegionMapInfo.pXmapAddr = ptemp->stMap.pXmapAddr;
            stRegionAttr.stRegionMapInfo.pYmapAddr = ptemp->stMap.pYmapAddr;
            stRegionAttr.stRegionMapInfo.u32XmapSize = ptemp->stMap.u32XmapSize;
            stRegionAttr.stRegionMapInfo.u32YmapSize = ptemp->stMap.u32YmapSize;
            stRegionAttr.stOutRect = ptemp->stOutRect;
            pstViewPara->stInRect = ptemp->stInRect;
            pstViewPara->stMapInfo.u32Grid = ptemp->stMap.u32Grid;
            pstViewPara->stOutRect = stRegionAttr.stOutRect;
            pstViewPara->eRegionMode = stRegionAttr.eRegionMode;
            stLdcEptzPara.u32RegionIndex = i;
            stLdcEptzPara.eMountMode = MI_LDC_WALL_MOUNT;
            stLdcEptzPara.pstCalibInfo = NULL;
            stLdcEptzPara.pstRegionAttr = &stRegionAttr;
            s32Ret = LDC_EPTZ_LdcParaConfig(&stLdcEptzPara, &pstViewPara->stEptzPara);
            if (s32Ret != MI_SUCCESS)
            {
                goto EXIT_DECONF;
            }
            pstViewPara++;
            pstCurViewPara++;
            pstViewParaUser++;
        }
    }
    for (i = 0; i < pstChnCustomAttr->u8PrivateBufCnt; i++)
    {
        MI_U8 au8MmaName[32] = {0};

        CamOsSnprintf((char *)au8MmaName, sizeof(au8MmaName), "Ldc%dChn%d-cus%d", pstChnInfo->u8DevId, pstChnInfo->u16ChnId, i);
        s32Ret = MI_LDC_AllocLdcImplBuf(devId, chnId, au8MmaName, &pstChnInfo->stPrivateData[i],
                                        pstChnCustomAttr->astPrivateBuf[i].u32BufSize);
        if (s32Ret != MI_SUCCESS || pstChnCustomAttr->astPrivateBuf[i].pVirAddr == NULL)
        {
            DBG_ERR("failed to alloc mem\n");
            s32Ret = MI_ERR_LDC_NOMEM;
            goto EXIT_DECONF;
        }
        CamOsMemcpy(pstChnInfo->stPrivateData[i].pUsrVirAddr, pstChnCustomAttr->astPrivateBuf[i].pVirAddr,
                    pstChnCustomAttr->astPrivateBuf[i].u32BufSize);
        pstChnInfo->s32PrivateCnt++;
    }
    if (pstChnInfo->pstChnParam->stSetInputAttr.u16Width != 0 && pstChnInfo->pstChnParam->stSetOutputAttr.u16Width != 0)
    {
        MI_S32 s32CfgNum = 0;
        LDC_GENBIN_Bin_t *pstConfig = NULL;

        s32Ret = MI_LDC_TryGenLdcCfg(pstChnInfo, pstChnParam, pstChnParamUser, &pstChnInfo->pstChnParam->stSetInputAttr,
                                     &pstChnInfo->pstChnParam->stSetOutputAttr, NULL, &pstConfig, &s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DECONF;
        }
        s32Ret = MI_LDC_QueueLdcCfg(pstChnInfo, 0, pstConfig, s32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DECONF;
        }
    }
    _MI_LDC_ParaDeconf(pstChnInfo, &pstChnInfo->stChnParamUser, pstChnParamUser, pstChnInfo->pstChnParam, pstChnParam);
    s32Ret = MI_SUCCESS;
    goto EXIT;

EXIT_DECONF:
    _MI_LDC_ParaDeconf(pstChnInfo, pstChnParamUser, NULL, pstChnParam, NULL);
EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    for (i = 0; i < pstChnInfo->s32PrivateCnt; i++)
    {
        MI_LDC_FreeLdcImplBuf(devId, chnId, &pstChnInfo->stPrivateData[i]);
    }
    pstChnInfo->s32PrivateCnt = 0;
    if (pstChnParam != NULL)
    {
        CamOsMemRelease(pstChnParam);
    }
    if (pstChnParamUser != NULL)
    {
        CamOsMemRelease(pstChnParamUser);
    }
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetChnDPUAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnDPUAttr_t *pstChnDPUAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnDPUAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DPU);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_SetChnDPUAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnDPUAttr_t *pstChnDpuAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnDpuAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstChnDpuAttr->stCalCfg.pCalibCfgAddr == NULL || pstChnDpuAttr->stCalCfg.u32CalibCfgSize == 0)
    {
        DBG_ERR("invalid calibn info\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DPU);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_GetChnNIRAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnNIRAttr_t *pstChnNIRAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnNIRAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_NIR);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_SetChnNIRAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnNIRAttr_t *pstChnNIRAttr)
{
    DBG_INFO("Function In\n");
    if (pstChnNIRAttr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstChnNIRAttr->stCalCfg.pCalibCfgAddr == NULL || pstChnNIRAttr->stCalCfg.u32CalibCfgSize == 0)
    {
        DBG_ERR("invalid calibn info\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_NIR);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LUT);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_SetDebugBin(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_DbgCfg_t *pstConfigAddr)
{
    MI_S32 s32Ret;
    MI_S32 s32Index;
    MI_LDC_SetBatchCfg_t stSetBatchCfg = {0};
    mi_ldc_BinCfg_t *pstBinCfg;

    DBG_INFO("Function In\n");
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_LDC);
    LDC_CHECK_CHN_CREATED(devId, chnId);
    if (pstConfigAddr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstConfigAddr->u32BufNum == 0)
    {
        DBG_ERR("invalid Ldc u32BufNum :%d. must be larger than zero\n", pstConfigAddr->u32BufNum);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    s32Ret = MI_LDC_AllocLdcImplBuf(devId, chnId, (MI_U8 *)"LdcBinCfgs", &stSetBatchCfg.stBinCfgBuf, LDC_BIN_CFG_SIZE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_FREE;
    }
    pstBinCfg = stSetBatchCfg.stBinCfgBuf.pUsrVirAddr;
    if (pstBinCfg == NULL)
    {
        DBG_ERR("cannot alloc mma memory\n");
        goto EXIT_FREE;
    }
    stSetBatchCfg.devId = devId;
    stSetBatchCfg.chnId = chnId;
    pstBinCfg->u32BufNum = pstConfigAddr->u32BufNum;
    for (s32Index = 0; s32Index < pstBinCfg->u32BufNum; s32Index++)
    {
        pstBinCfg->astBinBuf[s32Index].eType = pstConfigAddr->astDbgBuf[s32Index].eType;
        CamOsMemcpy(pstBinCfg->astBinBuf[s32Index].as32Matrix, pstConfigAddr->astDbgBuf[s32Index].as32Matrix,
                    sizeof(pstBinCfg->astBinBuf[s32Index].as32Matrix));
        s32Ret = MI_LDC_AllocLdcImplBuf(devId, chnId, (MI_U8 *)"LdcBinCfgs", &pstBinCfg->astBinBuf[s32Index].stBinBuf,
                                        pstConfigAddr->astDbgBuf[s32Index].u32ConfigSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("cannot alloc mma memory\n");
            goto EXIT;
        }
        CamOsMemcpy(pstBinCfg->astBinBuf[s32Index].stBinBuf.pUsrVirAddr, pstConfigAddr->astDbgBuf[s32Index].pConfigBuf,
                    pstBinCfg->astBinBuf[s32Index].stBinBuf.u32BufSize);
        s32Ret = MI_SYS_FlushInvCache(pstBinCfg->astBinBuf[s32Index].stBinBuf.pUsrVirAddr,
                                      pstBinCfg->astBinBuf[s32Index].stBinBuf.u32BufSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("cannot flush mma memory\n");
            goto EXIT;
        }
    }
    for (s32Index = 0; s32Index < pstBinCfg->u32BufNum; s32Index++)
    {
        MI_LDC_Munmap(pstBinCfg->astBinBuf[s32Index].stBinBuf.pUsrVirAddr, pstBinCfg->astBinBuf[s32Index].stBinBuf.u32BufSize);
    }
    MI_SYS_FlushInvCache(pstBinCfg, LDC_BIN_CFG_SIZE);
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_SET_BATCH_CFG, &stSetBatchCfg);
    MI_LDC_FreeLdcImplBuf(devId, chnId, &stSetBatchCfg.stBinCfgBuf);
    DBG_INFO("Function Exit\n");
    return s32Ret;

EXIT:
    for (s32Index = 0; s32Index < pstBinCfg->u32BufNum; s32Index++)
    {
        MI_LDC_Munmap(pstBinCfg->astBinBuf[s32Index].stBinBuf.pUsrVirAddr, pstBinCfg->astBinBuf[s32Index].stBinBuf.u32BufSize);
        if (pstBinCfg->astBinBuf[s32Index].stBinBuf.phyAddr != 0)
        {
            MI_LDC_FreeLdcImplBuf(devId, chnId, &pstBinCfg->astBinBuf[s32Index].stBinBuf);
        }
    }
EXIT_FREE:
    MI_LDC_FreeLdcImplBuf(devId, chnId, &stSetBatchCfg.stBinCfgBuf);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetDisplacementMapSize(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_DispMapConf_t *pstDispMapConf,
                                     MI_LDC_DispMapSize_t *pstDispMapSize)
{
    if (pstDispMapConf == NULL || pstDispMapSize == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_STITCH);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_GenerateDisplacementMap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_DispMapConf_t *pstDispMapConf,
                                      MI_LDC_DispMapInfo_t *pstDispMapInfo)
{
    if (pstDispMapConf == NULL || pstDispMapInfo == NULL || pstDispMapInfo->pXmapAddr == NULL || pstDispMapInfo->pYmapAddr == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_STITCH);
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_QueryMappingPoint(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_DispMapSize_t *pstDispMapSize,
                                MI_LDC_DispMapInfo_t *pstDispMapInfo, MI_LDC_Point_t *pstOriPoint, MI_LDC_Point_t *pstMapPoint)
{
    if (pstDispMapSize == NULL || pstDispMapInfo == NULL || pstDispMapInfo->pXmapAddr == NULL || pstDispMapInfo->pYmapAddr == NULL
        || pstOriPoint == NULL || pstMapPoint == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    if (pstDispMapSize->u32Height == 0 || pstDispMapSize->u32Width == 0)
    {
        DBG_ERR("invalid parameter: (w,h)=(%d,%d)\n", pstDispMapSize->u32Width, pstDispMapSize->u32Height);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_STITCH);
    return MI_ERR_LDC_NOT_SUPPORT;
}

#define LDC_IS_GYRO_DIS(pstChnInfo)                                                             \
    (LDC_IS_DIS_MODE((pstChnInfo)->pstChnParam->eWorkMode) && (pstChnInfo)->pstDisPool != NULL \
     && (pstChnInfo)->pstDisPool->stDisalgoAttr.eDisMode == MI_LDC_DIS_GYRO)

MI_S32 MI_LDC_CalibIMUBaseDrift(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_U32 u32IMUPart, MI_U32 u32TimeMs)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    LDC_DISALGO_Instance_t *pstDisalgoInstance;

    DBG_INFO("Function In\n");
    if (u32IMUPart == 0 || u32IMUPart > (E_MI_LDC_IMU_PART_GYRO | E_MI_LDC_IMU_PART_ACC) || u32TimeMs == 0)
    {
        DBG_ERR("invalid param, IMUPart:%u TimeMs:%u\n", u32IMUPart, u32TimeMs);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DIS);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (!LDC_IS_GYRO_DIS(pstChnInfo))
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("don't support workmode:%d calib dis mode:%d\n", pstChnInfo->pstChnParam->eWorkMode,
                pstChnInfo->pstDisPool->stDisalgoAttr.eDisMode);
        goto EXIT;
    }
    pstDisalgoInstance = pstChnInfo->pstDisalgoInstance;
    if (pstDisalgoInstance == NULL)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("please wait channel start\n");
        goto EXIT;
    }
    if (u32IMUPart & E_MI_LDC_IMU_PART_ACC)
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("Currently not support calibrate Acc\n");
        goto EXIT;
    }
    if (u32IMUPart & E_MI_LDC_IMU_PART_GYRO)
    {
        if (MI_EIS_GET_CALIB_STATUS(pstDisalgoInstance->pEisAlgoHandle) != 0)
        {
            s32Ret = MI_ERR_LDC_FAIL;
            DBG_ERR("currently calibrating\n");
            goto EXIT;
        }
        if (MI_EIS_START_CALIB(pstDisalgoInstance->pEisAlgoHandle, u32TimeMs) != MI_EIS_ERR_NONE)
        {
            s32Ret = MI_ERR_LDC_FAIL;
            DBG_ERR("start calib fail\n");
            goto EXIT;
        }
        pstDisalgoInstance->s32IMUCalibType |= E_MI_LDC_IMU_PART_GYRO;
    }

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_SetIMUDriftPara(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_IMUDrift_t *pstIMUDrift)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    LDC_DISALGO_Instance_t *pstDisalgoInstance;
    MI_EIS_GYRO_DRIFT_t stGyroDrift = {0};

    DBG_INFO("Function In\n");
    if (pstIMUDrift == NULL)
    {
        DBG_ERR("invalid param:%p\n", pstIMUDrift);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DIS);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (!pstIMUDrift->stGyroDrift.stBaseDrift.bValid && !pstIMUDrift->stAccDrift.stBaseDrift.bValid)
    {
        DBG_WRN("all types of drift data are invalid\n");
        goto EXIT;
    }
    if (!LDC_IS_GYRO_DIS(pstChnInfo))
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("don't support workmode:%d calib dis mode:%d\n", pstChnInfo->pstChnParam->eWorkMode,
                pstChnInfo->pstDisPool->stDisalgoAttr.eDisMode);
        goto EXIT;
    }
    pstDisalgoInstance = pstChnInfo->pstDisalgoInstance;
    if (pstDisalgoInstance == NULL)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("please wait channel start\n");
        goto EXIT;
    }
    if (MI_EIS_GET_CALIB_STATUS(pstDisalgoInstance->pEisAlgoHandle) != 0)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("currently calibrating\n");
        goto EXIT;
    }
    if (MI_EIS_GET_GYRODRIFT(pstDisalgoInstance->pEisAlgoHandle, &stGyroDrift) != MI_EIS_ERR_NONE)
    {
        DBG_WRN("get original drift data fail\n");
    }
    if (pstIMUDrift->stGyroDrift.stBaseDrift.bValid)
    {
        stGyroDrift.Offset_gx = pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[0];
        stGyroDrift.Offset_gy = pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[1];
        stGyroDrift.Offset_gz = pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[2];
    }
    if (pstIMUDrift->stAccDrift.stBaseDrift.bValid)
    {
        stGyroDrift.Offset_ax = pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[0];
        stGyroDrift.Offset_ay = pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[1];
        stGyroDrift.Offset_az = pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[2];
    }
    if (MI_EIS_SET_GYRODRIFT(pstDisalgoInstance->pEisAlgoHandle, &stGyroDrift) != MI_EIS_ERR_NONE)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("set drift data fail\n");
        goto EXIT;
    }
    if (pstIMUDrift->stGyroDrift.stBaseDrift.bValid)
    {
        pstDisalgoInstance->s32IMUCalibType |= E_MI_LDC_IMU_PART_GYRO;
    }
    if (pstIMUDrift->stAccDrift.stBaseDrift.bValid)
    {
        pstDisalgoInstance->s32IMUCalibType |= E_MI_LDC_IMU_PART_ACC;
    }

EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}

MI_S32 MI_LDC_GetIMUDriftPara(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_IMUDrift_t *pstIMUDrift)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_ldc_ChnInfo_t *pstChnInfo;
    LDC_DISALGO_Instance_t *pstDisalgoInstance;
    MI_EIS_GYRO_DRIFT_t stGyroDrift = {0};

    DBG_INFO("Function In\n");
    if (pstIMUDrift == NULL)
    {
        DBG_ERR("invalid param:%p\n", pstIMUDrift);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    LDC_CHECK_PARAM(devId, chnId, MI_LDC_WORKMODE_DIS);
    LDC_LOCK_CHN(devId, chnId);
    pstChnInfo = _MI_LDC_GetChnInfo(devId, chnId);
    if (!LDC_IS_GYRO_DIS(pstChnInfo))
    {
        s32Ret = MI_ERR_LDC_NOT_SUPPORT;
        DBG_ERR("don't support workmode:%d calib dis mode:%d\n", pstChnInfo->pstChnParam->eWorkMode,
                pstChnInfo->pstDisPool->stDisalgoAttr.eDisMode);
        goto EXIT_INVALID;
    }
    pstDisalgoInstance = pstChnInfo->pstDisalgoInstance;
    if (pstDisalgoInstance == NULL)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("please wait channel start\n");
        goto EXIT_INVALID;
    }
    if (MI_EIS_GET_CALIB_STATUS(pstDisalgoInstance->pEisAlgoHandle) != 0)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("currently calibrating\n");
        goto EXIT_INVALID;
    }
    if (MI_EIS_GET_GYRODRIFT(pstDisalgoInstance->pEisAlgoHandle, &stGyroDrift) != MI_EIS_ERR_NONE)
    {
        pstIMUDrift->stGyroDrift.stBaseDrift.bValid = FALSE;
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("get drift data fail\n");
        goto EXIT_INVALID;
    }
    pstIMUDrift->stGyroDrift.stBaseDrift.bValid = pstDisalgoInstance->s32IMUCalibType & E_MI_LDC_IMU_PART_GYRO;
    pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[0] = stGyroDrift.Offset_gx;
    pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[1] = stGyroDrift.Offset_gy;
    pstIMUDrift->stGyroDrift.stBaseDrift.as32BaseDrift[2] = stGyroDrift.Offset_gz;
    pstIMUDrift->stAccDrift.stBaseDrift.bValid = pstDisalgoInstance->s32IMUCalibType & E_MI_LDC_IMU_PART_ACC;
    pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[0] = stGyroDrift.Offset_ax;
    pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[1] = stGyroDrift.Offset_ax;
    pstIMUDrift->stAccDrift.stBaseDrift.as32BaseDrift[2] = stGyroDrift.Offset_ax;
    goto EXIT;

EXIT_INVALID:
    pstIMUDrift->stGyroDrift.stBaseDrift.bValid = FALSE;
    pstIMUDrift->stAccDrift.stBaseDrift.bValid = FALSE;
EXIT:
    LDC_UNLOCK_CHN(devId, chnId);
    DBG_INFO("Function Exit\n");
    return s32Ret;
}
