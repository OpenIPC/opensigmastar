#include "cam_os_wrapper.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"
#include "../ifado/hal_mload.h"
#include "../drv_mload.h"

#define MLOAD_MAX_CFG_QUEUE 8
#define MLOAD_MAX_AVAILABLE 2
#define MLOAD_ISP_BANK 0x130D
#define MLOAD_SCL_BANK 0xFFFF

int DrvIspMloadGetMaxShdNum(void);
int DrvIspMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
int DrvSclMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
int DrvMloadGetIdTableAmount(MLOAD_HANDLE handle, int id);
int DrvMloadUtInitShdContent(void *pMloadShd, char cPattern);

static inline void _DRV_MLOAD_InitCfg(MloadHandle_t *ptMloadHandle)
{
    if (ptMloadHandle)
    {
        for (ptMloadHandle->iMloadWorkingQueueIndex = 0; ptMloadHandle->iMloadWorkingQueueIndex < MLOAD_MAX_CFG_QUEUE;
             ptMloadHandle->iMloadWorkingQueueIndex++)
        {
            ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex] = NULL;
        }

        ptMloadHandle->mload_mem_cfg = NULL;

        ptMloadHandle->iMloadWorkingQueueIndex = 0;
        ptMloadHandle->iMloadAvailableCounter = 0;
        ptMloadHandle->iMloadAllocatedCounter = 0;

        ptMloadHandle->iDbgMaxAllocated = 0;
        ptMloadHandle->iDbgIsSetOrApply = 0;
        ptMloadHandle->iDbgErrorFlag = 0;
    }
}

static int _DRV_MLOAD_NewCfg(MloadHandle_t *ptMloadHandle)
{
    int i;
    void *pTempVirAddr = NULL;
    ss_miu_addr_t u32TempPhyAddr = 0;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL)
    {
        goto FAIL;
    }

    for (i = 0; i < MLOAD_MAX_CFG_QUEUE; i++)
    {
        if (ptMloadHandle->iMloadAvailableCounter == 0)
        {
            if (ptMloadHandle->ptMload_mem_cfg[i] == NULL)
            {
                ptMloadHandle->ptMload_mem_cfg[i] = MloadMalloc(sizeof(MLOAD_IQ_MEM));
                if (ptMloadHandle->ptMload_mem_cfg[i] == NULL)
                {
                    break;
                }

                pTempVirAddr = MloadMallocNonCache(ptMloadHandle->nDevId, sizeof(I6DCMLoadLayout_t), 16, &u32TempPhyAddr);
                if (pTempVirAddr == NULL || u32TempPhyAddr == 0)
                {
                    MloadFree(ptMloadHandle->ptMload_mem_cfg[i]);
                    ptMloadHandle->ptMload_mem_cfg[i] = NULL;
                    break;
                }

                ptMloadHandle->iMloadAllocatedCounter++;
                if (ptMloadHandle->iMloadAllocatedCounter > ptMloadHandle->iDbgMaxAllocated)
                {
                    ptMloadHandle->iDbgMaxAllocated = ptMloadHandle->iMloadAllocatedCounter;
                }
                goto SUCCESS;
            }
        }
        else if (ptMloadHandle->ptMload_mem_cfg[i] && ptMloadHandle->ptMload_mem_cfg[i]->length == 0)
        {
            ptMloadHandle->iMloadAvailableCounter--;

            u32TempPhyAddr = ptMloadHandle->ptMload_mem_cfg[i]->u32physAddr;
            pTempVirAddr = ptMloadHandle->ptMload_mem_cfg[i]->pVirAddr;
            if (pTempVirAddr == NULL || u32TempPhyAddr == 0)
            {
                MloadFree(ptMloadHandle->ptMload_mem_cfg[i]);
                ptMloadHandle->ptMload_mem_cfg[i] = NULL;
                break;
            }
            goto SUCCESS;
        }
    }

    if (ptMloadHandle->iMloadAllocatedCounter < MLOAD_MAX_CFG_QUEUE)
    {
        ptMloadHandle->iDbgErrorFlag |= 1;
    }
    else
    {
        ptMloadHandle->iDbgErrorFlag |= 2;
    }

    CamOsCallStack();
    CamOsPrintf("\n[Mload]~~~$$$ _DRV_MLOAD_NewCfg MLOAD_FAIL");
    CamOsPrintf("\n[Mload]Working=%d", ptMloadHandle->iMloadWorkingQueueIndex);
    CamOsPrintf("\n[Mload]~~~Max=%d, Used=%d, Available=%d\n", MLOAD_MAX_CFG_QUEUE, ptMloadHandle->iMloadAllocatedCounter,
                ptMloadHandle->iMloadAvailableCounter);

FAIL:
    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
    return -1;

SUCCESS:
    ptMloadHandle->mload_mem_cfg = ptMloadHandle->ptMload_mem_cfg[i];
    ptMloadHandle->iMloadWorkingQueueIndex = i;
    HalMloadRefreshCfgContent(ptMloadHandle->mload_mem_cfg, pTempVirAddr, u32TempPhyAddr);
    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return i;
}

static int _DRV_MLOAD_FreeCfg(MloadHandle_t *ptMloadHandle, int iIndex)
{
    int iResult = -1;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    if (iIndex == MLOAD_MAX_CFG_QUEUE)
    {
        if (ptMloadHandle->iDbgIsSetOrApply)
        {
            ptMloadHandle->iDbgErrorFlag |= 0x4;
            CamOsPrintf("\n~$[Mload]Warning Free All but working\n");
        }

        for (ptMloadHandle->iMloadWorkingQueueIndex = 0; ptMloadHandle->iMloadWorkingQueueIndex < MLOAD_MAX_CFG_QUEUE;
             ptMloadHandle->iMloadWorkingQueueIndex++)
        {
            if (ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex])
            {
                MloadFreeNonCache(ptMloadHandle->nDevId, sizeof(I6DCMLoadLayout_t),
                                  ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex]->pVirAddr,
                                  ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex]->u32physAddr);
                MloadFree(ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex]);

                ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex] = NULL;
            }
        }

        ptMloadHandle->iMloadWorkingQueueIndex = MLOAD_MAX_CFG_QUEUE;
        ptMloadHandle->iMloadAvailableCounter = 0;
        ptMloadHandle->iMloadAllocatedCounter = 0;
        ptMloadHandle->mload_mem_cfg = NULL;
        iResult = 0;
    }
    else if (iIndex < MLOAD_MAX_CFG_QUEUE && ptMloadHandle->ptMload_mem_cfg[iIndex]
             && ptMloadHandle->ptMload_mem_cfg[iIndex]->length)
    {
        if (ptMloadHandle->iDbgIsSetOrApply && ptMloadHandle->iMloadWorkingQueueIndex == iIndex)
        {
            ptMloadHandle->iDbgErrorFlag |= 0x8;
            CamOsPrintf("\n~$[Mload]Warning Free %d is working\n", iIndex);
        }

        if (ptMloadHandle->iMloadAvailableCounter < MLOAD_MAX_AVAILABLE)
        {
            ptMloadHandle->ptMload_mem_cfg[iIndex]->length = 0;
            ptMloadHandle->iMloadAvailableCounter++;
        }
        else
        {
            MloadFreeNonCache(ptMloadHandle->nDevId, sizeof(I6DCMLoadLayout_t),
                              ptMloadHandle->ptMload_mem_cfg[iIndex]->pVirAddr,
                              ptMloadHandle->ptMload_mem_cfg[iIndex]->u32physAddr);
            MloadFree(ptMloadHandle->ptMload_mem_cfg[iIndex]);

            ptMloadHandle->ptMload_mem_cfg[iIndex] = NULL;

            ptMloadHandle->iMloadAllocatedCounter--;
        }

        if (ptMloadHandle->iMloadWorkingQueueIndex == iIndex)
        {
            ptMloadHandle->mload_mem_cfg = NULL;
        }
        iResult = 0;
    }

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

u16 DrvIspMloadGetLayoutSize(void)
{
    return sizeof(I6DCMLoadLayout_t);
}

int DrvIspMloadInit(MLOAD_HANDLE *handle, u32 nDevId)
{
    MloadHandle_t *ptMloadHandle;

    ptMloadHandle = MloadMalloc(sizeof(MloadHandle_t));
    *handle = ptMloadHandle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    ptMloadHandle->pCmqInterface_t = NULL;
    CamOsMutexInit(&ptMloadHandle->tMloadLock);
    _DRV_MLOAD_InitCfg(ptMloadHandle);
    ptMloadHandle->nDevId = nDevId;

    CamOsPrintf("[Mload] MloadHandle_t = %lu\n", sizeof(MloadHandle_t));
    CamOsPrintf("[Mload] MLOAD_IQ_MEM = %lu\n", sizeof(MLOAD_IQ_MEM));
    CamOsPrintf("[Mload] SIZE_OF_MLOAD_LAYOUT=%d\n", sizeof(I6DCMLoadLayout_t));

    return 0;
}

int DrvIspMloadFreeHandle(MLOAD_HANDLE handle)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    _DRV_MLOAD_FreeCfg(ptMloadHandle, MLOAD_MAX_CFG_QUEUE);

    CamOsMutexDestroy(&ptMloadHandle->tMloadLock);

    MloadFree(ptMloadHandle);

    return 0;
}

int DrvIspMloadNextFrame(MLOAD_HANDLE handle)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    return _DRV_MLOAD_NewCfg(ptMloadHandle);
}

int DrvIspMloadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    return _DRV_MLOAD_FreeCfg(ptMloadHandle, iToFreeFrameIndex);
}

MloadCmdqIf_t *DrvIspMloadChangeCmdQ(MLOAD_HANDLE handle, MloadCmdqIf_t *pNewCmdQ)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    MloadCmdqIf_t *pRet;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return NULL;
    }

    pRet = ptMloadHandle->pCmqInterface_t;

    ptMloadHandle->pCmqInterface_t = pNewCmdQ;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return pRet;
}

int DrvIspMloadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, u32 nMloadIdActType)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIspMloadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL || pMloadShd == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = HalIspMloadTableShadSet(ptMloadHandle->mload_mem_cfg, pMloadShd, nMloadIdActType);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvSclMloadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, u32 nMloadIdActType)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIspMloadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL || pMloadShd == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = HalSclMloadTableShadSet(ptMloadHandle->mload_mem_cfg, pMloadShd, nMloadIdActType);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvIspMloadTableSet(MLOAD_HANDLE handle, int idx, const u16 *table)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIspMloadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = HalMloadTableSet(idx, table, ptMloadHandle->mload_mem_cfg);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

const u16 *DrvIspMloadTableGet(MLOAD_HANDLE handle, int idx)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        return NULL;
    }

    return HalMloadTableGet(idx, ptMloadHandle->mload_mem_cfg);
}

int DrvIspMloadGetMaxShdNum(void)
{
    return HalMloadGetMaxShdNum();
}

int DrvIspMloadApply(MLOAD_HANDLE handle)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    int iResult;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(I6DCMLoadLayout_t));

    iResult = HalIspMloadApply(ptMloadHandle->nDevId, ptMloadHandle->pCmqInterface_t, ptMloadHandle->mload_mem_cfg);

    HalMloadPatchDomain(ptMloadHandle->pCmqInterface_t);

    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvSclMloadApply(MLOAD_HANDLE handle)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;
    int iResult;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(I6DCMLoadLayout_t));

    iResult = HalSclMloadApply(ptMloadHandle->pCmqInterface_t, ptMloadHandle->mload_mem_cfg);
    if (iResult == 0)
    {
        HalSclWaitMloadIdle(ptMloadHandle->pCmqInterface_t, 100);
    }

    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvIspMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return HalMloadRead(nDevId, MLOAD_ISP_BANK, nDataWidth, id, sram_offset, output);
}

int DrvSclMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return HalMloadRead(nDevId, MLOAD_SCL_BANK, nDataWidth, id, sram_offset, output);
}



int DrvMloadGetIdTableAmount(MLOAD_HANDLE handle, int id)
{
    MloadHandle_t *ptMloadHandle = (MloadHandle_t *)handle;

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        return -1;
    }

    return HalMloadGetIdTableAmount(ptMloadHandle->mload_mem_cfg, id);
}

int DrvMloadGetWdrSize(void)
{
    return HalMloadGetWdrSize();
}

int DrvMloadUtInitShdContent(void *pMloadShd, char cPattern)
{
    return HalMloadUtInitShdContent(pMloadShd, cPattern);
}

int DrvMloadGetMaxShdId(void)
{
    return HalMloadGetMaxShdId();
}

int DrvMloadGetSize(int nMloadId)
{
    return HalMloadLayoutGetSize(nMloadId);
}

int DrvMloadConvertIDs(int nMloadShdEnumId)
{
    return HalMloadConvertIDs(nMloadShdEnumId);
}

void *DrvMloadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd)
{
    return HalMloadLayoutConvertBuffAddr(nMloadId, pMloadLayoutShd);
}
