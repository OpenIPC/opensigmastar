#include "cam_os_wrapper.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"
#include "../iford/hal_mload.h"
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
    MLOAD_IQ_MEM *pMVar1;
    void *pTempVirAddr;
    MLOAD_IQ_MEM **ppMVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;
    CamOsMutex_t *p0;
    ss_miu_addr_t u32TempPhyAddr;

    p0 = &ptMloadHandle->tMloadLock;
    u32TempPhyAddr = 0;
    CamOsMutexLock(p0);
    if (ptMloadHandle != NULL)
    {
        iVar5 = 0;
        ppMVar2 = ptMloadHandle->ptMload_mem_cfg;
        do
        {
            pMVar1 = *ppMVar2;
            if (ptMloadHandle->iMloadAvailableCounter == 0)
            {
                if (pMVar1 == NULL)
                {
                    pMVar1 = MloadMalloc(0x138);
                    ptMloadHandle->ptMload_mem_cfg[iVar5] = pMVar1;
                    if (pMVar1 != NULL)
                    {
                        pTempVirAddr = MloadMallocNonCache(ptMloadHandle->nDevId,0x30b0,0x10,&u32TempPhyAddr);
                        pMVar1 = ptMloadHandle->ptMload_mem_cfg[iVar5];
                        if ((pTempVirAddr != NULL) && (u32TempPhyAddr != 0))
                        {
                            iVar4 = ptMloadHandle->iMloadAllocatedCounter + 1;
                            ptMloadHandle->iMloadAllocatedCounter = iVar4;
                            if (ptMloadHandle->iDbgMaxAllocated < iVar4)
                                ptMloadHandle->iDbgMaxAllocated = iVar4;
                            ptMloadHandle->mload_mem_cfg = pMVar1;
                            ptMloadHandle->iMloadWorkingQueueIndex = iVar5;
                        LAB_60039a48:
                            HalMloadRefreshCfgContent(pMVar1,pTempVirAddr,u32TempPhyAddr);
                            CamOsMutexUnlock(p0);
                            goto LAB_60039a52;
                        }
                        MloadFree(pMVar1);
                        ptMloadHandle->ptMload_mem_cfg[iVar5] = NULL;
                    }
                    break;
                }
            }
            else if ((pMVar1 != NULL) && (pMVar1->length == 0))
            {
                ptMloadHandle->iMloadAvailableCounter = ptMloadHandle->iMloadAvailableCounter + -1;
                u32TempPhyAddr = pMVar1->u32physAddr;
                pTempVirAddr = pMVar1->pVirAddr;
                if ((pTempVirAddr != NULL) && (u32TempPhyAddr != 0) )
                {
                    ptMloadHandle->mload_mem_cfg = pMVar1;
                    ptMloadHandle->iMloadWorkingQueueIndex = iVar5;
                    goto LAB_60039a48;
                }
                MloadFree(pMVar1);
                ptMloadHandle->ptMload_mem_cfg[iVar5] = NULL;
                break;
            }
            iVar5 = iVar5 + 1;
            ppMVar2 = ppMVar2 + 1;
        } while (iVar5 != 8);
        if (ptMloadHandle->iMloadAllocatedCounter < 8)
        {
            uVar3 = ptMloadHandle->iDbgErrorFlag | 1;
        }
        else
            uVar3 = ptMloadHandle->iDbgErrorFlag | 2;
        ptMloadHandle->iDbgErrorFlag = uVar3;
        CamOsCallStack();
        CamOsPrintf("\n[Mload]~~~$$$ _DRV_MLOAD_NewCfg MLOAD_FAIL");
        CamOsPrintf("\n[Mload]Working=%d",ptMloadHandle->iMloadWorkingQueueIndex);
        CamOsPrintf("\n[Mload]~~~Max=%d, Used=%d, Available=%d\n",8, ptMloadHandle->iMloadAllocatedCounter,ptMloadHandle->iMloadAvailableCounter);
    }
    iVar5 = -1;
    CamOsMutexUnlock(p0);
LAB_60039a52:
    return iVar5;
}

static int _DRV_MLOAD_FreeCfg(MloadHandle_t *ptMloadHandle, int iIndex)
{
    MLOAD_IQ_MEM *pMVar1;
    int iVar2;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);
    if (ptMloadHandle == NULL)
    {
        CamOsMutexUnlock((void *)0x38);
        return -1;
    }
    if (iIndex == 8)
    {
        if (ptMloadHandle->iDbgIsSetOrApply != 0)
        {
            ptMloadHandle->iDbgErrorFlag = ptMloadHandle->iDbgErrorFlag | 4;
            CamOsPrintf("\n~$[Mload]Warning Free All but working\n");
        }
        ptMloadHandle->iMloadWorkingQueueIndex = 0;
        while (ptMloadHandle->iMloadWorkingQueueIndex < 8)
        {
            pMVar1 = ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex];
            if (pMVar1 != NULL)
            {
                MloadFreeNonCache(ptMloadHandle->nDevId,0x30b0,pMVar1->pVirAddr,pMVar1->u32physAddr);
                MloadFree(ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex]);
                ptMloadHandle->ptMload_mem_cfg[ptMloadHandle->iMloadWorkingQueueIndex] = NULL ;
            }
            ptMloadHandle->iMloadWorkingQueueIndex = ptMloadHandle->iMloadWorkingQueueIndex + 1;
        }
        ptMloadHandle->iMloadAllocatedCounter = 0;
        ptMloadHandle->iMloadWorkingQueueIndex = 8;
        ptMloadHandle->iMloadAvailableCounter = 0;
    LAB_600398be:
        ptMloadHandle->mload_mem_cfg = NULL;
    LAB_60039946:
        iVar2 = 0;
    }
    else
    {
        if (iIndex < 8)
        {
            if ((ptMloadHandle->ptMload_mem_cfg[iIndex] != NULL) && (ptMloadHandle->ptMload_mem_cfg[iIndex]->length != 0))
            {
                if ((ptMloadHandle->iDbgIsSetOrApply != 0) && (ptMloadHandle->iMloadWorkingQueueIndex == iIndex))
                {
                    ptMloadHandle->iDbgErrorFlag = ptMloadHandle->iDbgErrorFlag | 8;
                    CamOsPrintf("\n~$[Mload]Warning Free %d is working\n",iIndex);
                }
                pMVar1 = ptMloadHandle->ptMload_mem_cfg[iIndex];
                if (ptMloadHandle->iMloadAvailableCounter < 2)
                {
                    pMVar1->length = 0;
                    ptMloadHandle->iMloadAvailableCounter = ptMloadHandle->iMloadAvailableCounter + 1;
                }
                else
                {
                    MloadFreeNonCache(ptMloadHandle->nDevId,0x30b0,pMVar1->pVirAddr,pMVar1->u32physAddr);
                    MloadFree(ptMloadHandle->ptMload_mem_cfg[iIndex]);
                    ptMloadHandle->ptMload_mem_cfg[iIndex] = NULL;
                    ptMloadHandle->iMloadAllocatedCounter = ptMloadHandle->iMloadAllocatedCounter + -1;
                }
                if (ptMloadHandle->iMloadWorkingQueueIndex == iIndex)
                    goto LAB_600398be;
                goto LAB_60039946;
            }
        }
        iVar2 = -1;
    }
    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
    return iVar2;
}

u16 DrvIspMloadGetLayoutSize(void)
{
    return 0x30b0;
}

int DrvIspMloadInit(MLOAD_HANDLE *handle, u32 nDevId)
{
    MloadHandle_t *ptMloadHandle;
    int iVar1;

    ptMloadHandle = MloadMalloc(0x4c);
    *handle = ptMloadHandle;
    if (ptMloadHandle == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        ptMloadHandle->pCmqInterface_t = NULL;
        CamOsMutexInit(&ptMloadHandle->tMloadLock);
        _DRV_MLOAD_InitCfg(ptMloadHandle);
        ptMloadHandle->nDevId = nDevId;
        CamOsPrintf("[Mload] MloadHandle_t = %lu\n",0x4c);
        CamOsPrintf("[Mload] MLOAD_IQ_MEM = %lu\n",0x138);
        CamOsPrintf("[Mload] SIZE_OF_MLOAD_LAYOUT=%d\n",0x30b0);
        iVar1 = 0;
    }
    return iVar1;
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
    int iVar1;
    void *p0;

    p0 = (void *)((int)handle + 0x38);
    CamOsMutexLock(p0);
    if ((handle == (MLOAD_HANDLE)0x0) || (*(int *)((int)handle + 4) == 0))
    {
        iVar1 = -1;
        CamOsMutexUnlock(p0);
    }
    else
    {
        *(u32 *)((int)handle + 0x44) = 1;
        MloadFlushNonCache(*(void **)(*(int *)((int)handle + 4) + 8),0x30b0);
        iVar1 = HalIspMloadApply(*(u32 *)handle,*(MloadCmdqIf_t **)((int)handle + 8), *(MLOAD_IQ_MEM **)((int)handle + 4));
        HalMloadPatchDomain(*(MloadCmdqIf_t **)((int)handle + 8));
        *(u32 *)((int)handle + 0x44) = 0;
        CamOsMutexUnlock(p0);
    }
    return iVar1;
}

int DrvSclMloadApply(MLOAD_HANDLE handle)
{
    int iVar1;
    void *p0;

    p0 = (void *)((int)handle + 0x38);
    CamOsMutexLock(p0);
    if ((handle == (MLOAD_HANDLE)0x0) || (*(int *)((int)handle + 4) == 0))
    {
        iVar1 = -1;
        CamOsMutexUnlock(p0);
    }
    else
    {
        *(u32 *)((int)handle + 0x44) = 1;
        MloadFlushNonCache(*(void **)(*(int *)((int)handle + 4) + 8),0x30b0);
        iVar1 = HalSclMloadApply(*(MloadCmdqIf_t **)((int)handle + 8), *(MLOAD_IQ_MEM **)((int)handle + 4));
        if (iVar1 == 0)
            HalSclWaitMloadIdle(*(MloadCmdqIf_t **)((int)handle + 8),100);
        *(u32 *)((int)handle + 0x44) = 0;
        CamOsMutexUnlock(p0);
    }
    return iVar1;
}

int DrvIspMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return HalMloadRead(nDevId, MLOAD_ISP_BANK, nDataWidth, id, sram_offset, output);
}

int DrvSclMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return HalMloadRead(nDevId, MLOAD_SCL_BANK, nDataWidth, id, sram_offset, output);
}

void DrvIspMloadDump(MLOAD_HANDLE handle, int ID, short int *buf)
{
    u32 uVar1;
    MLOAD_IQ_MEM *pMVar2;
    int sram_offset;
    int iVar3;
    u32 b;
    ISP_MLOAD_OUTPUT stMloadOutput;
    MloadHandle_t *ptMloadHandle = (void *)handle;

    pMVar2 = ptMloadHandle->mload_mem_cfg;
    if (pMVar2 != NULL)
    {
        iVar3 = 0;
        b = pMVar2->tblSramWidth[ID];
        uVar1 = ((u32)(pMVar2->tblRealSize[ID]) / (u32)(b));
        for (sram_offset = 0; sram_offset < (int)uVar1; sram_offset = sram_offset + 1)
        {
            DrvIspMloadRead(ptMloadHandle->nDevId,ptMloadHandle->mload_mem_cfg->tblSramWidth[ID],ID,sram_offset, &stMloadOutput);
            buf[iVar3] = stMloadOutput.mload_rdata[0];
            if ((int)b < 4)
            {
                if (b == 2)
                    iVar3 = iVar3 + 1;
            }
            else
            {
                buf[iVar3 + 1] = stMloadOutput.mload_rdata[1];
                if ((int)b < 6)
                {
                    if (b != 4)
                        goto LAB_60039dbe;
                    iVar3 = iVar3 + 2;
                }
                else
                {
                    buf[iVar3 + 2] = stMloadOutput.mload_rdata[2];
                    if ((int)b < 8)
                    {
                    LAB_60039dbe:
                        if (b == 6)
                        {
                            iVar3 = iVar3 + 3;
                            goto LAB_60039dca;
                        }
                    }
                    else
                        buf[iVar3 + 3] = 0;
                    if (b == 8)
                        iVar3 = iVar3 + 4;
                }
            }
            LAB_60039dca:;
        }
    }
}

void DrvSclMloadDump(MLOAD_HANDLE handle, int ID, short int *buf)
{
    u32 uVar1;
    MLOAD_IQ_MEM *pMVar2;
    int sram_offset;
    int iVar3;
    u32 b;
    ISP_MLOAD_OUTPUT stMloadOutput;
    MloadHandle_t *ptMloadHandle = (void *)handle;

    pMVar2 = ptMloadHandle->mload_mem_cfg;
    if (pMVar2 != NULL)
    {
        iVar3 = 0;
        b = pMVar2->tblSramWidth[ID];
        uVar1 = ((u32)(pMVar2->tblRealSize[ID]) / (u32)(b));
        for (sram_offset = 0; sram_offset < (int)uVar1; sram_offset = sram_offset + 1)
        {
            DrvSclMloadRead(ptMloadHandle->nDevId,ptMloadHandle->mload_mem_cfg->tblSramWidth[ID],ID,sram_offset, &stMloadOutput);
            buf[iVar3] = stMloadOutput.mload_rdata[0];
            if ((int)b < 4)
            {
                if (b == 2)
                    iVar3 = iVar3 + 1;
            }
            else
            {
                buf[iVar3 + 1] = stMloadOutput.mload_rdata[1];
                if ((int)b < 6)
                {
                    if (b != 4)
                        goto LAB_60039e78;
                    iVar3 = iVar3 + 2;
                }
                else
                {
                    buf[iVar3 + 2] = stMloadOutput.mload_rdata[2];
                    if ((int)b < 8)
                    {
                    LAB_60039e78:
                        if (b == 6)
                        {
                            iVar3 = iVar3 + 3;
                            goto LAB_60039e84;
                        }
                    }
                    else
                        buf[iVar3 + 3] = 0;
                    if (b == 8)
                        iVar3 = iVar3 + 4;
                }
            }
            LAB_60039e84:;
        }
    }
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
