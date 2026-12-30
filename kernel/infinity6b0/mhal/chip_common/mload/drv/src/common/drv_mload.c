#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"
#include "../../../hal/infinity6b0/inc/hal_mload.h"
#include "../../inc/drv_mload.h"

#define MLOAD_MAX_CFG_QUEUE 6
#define MLOAD_MAX_AVAILABLE 2
#define MLOAD_ISP_BANK 0x130D
#define MLOAD_SCL_BANK 0xFFFF

void _DrvIsp_MLoadInitCfg(mload_handle *ptMloadHandle);
int _DrvIsp_MLoadNewCfg(mload_handle *ptMloadHandle);
int _DrvIsp_MLoadFreeCfg(mload_handle *ptMloadHandle, int iIndex);
int DrvIsp_MLoadInit(MLOAD_HANDLE *handle);
int DrvIsp_MLoadFreeHandle(MLOAD_HANDLE handle);
int DrvIsp_MLoadNextFrame(MLOAD_HANDLE handle);
int DrvIsp_MLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);
MloadCmdqIf_t *DrvIsp_MLoadChangeCmdQ(MLOAD_HANDLE handle, MloadCmdqIf_t *pNewCmdQ);
int DrvIsp_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int DrvScl_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int DrvIsp_MLoadTableSet(MLOAD_HANDLE handle, int idx, const short unsigned int *table);
const short unsigned int *DrvIsp_MLoadTableGet(MLOAD_HANDLE handle, int idx);
int DrvIsp_MLoadGetMaxShdNum(void);
int DrvIsp_MLoadApply(MLOAD_HANDLE handle);
int DrvScl_MLoadApply(MLOAD_HANDLE handle);
int DrvIsp_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
int DrvScl_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
void DrvIsp_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf);
void DrvScl_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf);
int DrvMloadGetIdTableAmount(MLOAD_HANDLE handle, int id);
int DrvMloadGetWdrSize(void);
int DrvMloadUT_InitShdContent(void *pMloadShd, char cPattern);
int DrvMloadGetMaxShdId(void);
int DrvMloadGetSize(int nMloadId);
int DrvMloadConvertIDs(int nMloadShdEnumId);
void *DrvMloadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

void _DrvIsp_MLoadInitCfg(mload_handle *ptMloadHandle)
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

int _DrvIsp_MLoadNewCfg(mload_handle *ptMloadHandle)
{
    MLOAD_IQ_MEM *pMVar1;
    void *pTempVirAddr;
    MLOAD_IQ_MEM **ppMVar2;
    int iVar4;
    int iVar5;
    u32 local_1c;

    local_1c = 0;
    CamOsMutexLock((&ptMloadHandle->tMloadLock));
    if (ptMloadHandle == NULL)
    {
        CamOsMutexUnlock((&ptMloadHandle->tMloadLock));
        return -1;
    }
    ppMVar2 = ptMloadHandle->ptMload_mem_cfg;
    for (iVar5 = 0; iVar5 < 6; iVar5++)
    {
        pMVar1 = *ppMVar2;
        if (ptMloadHandle->iMloadAvailableCounter == 0)
        {
            if (pMVar1 == NULL)
            {
                pMVar1 = MloadMalloc(0x130);
                ptMloadHandle->ptMload_mem_cfg[iVar5] = pMVar1;
                if (pMVar1 != NULL)
                {
                    pTempVirAddr = MloadMallocNonCache(0x2cc0,0x10,&local_1c);
                    pMVar1 = ptMloadHandle->ptMload_mem_cfg[iVar5];
                    if (pTempVirAddr == NULL || local_1c == 0)
                    {
                        MloadFree(pMVar1);
                        ptMloadHandle->ptMload_mem_cfg[iVar5] = NULL;
                        break;
                    }
                    ptMloadHandle->mload_mem_cfg = pMVar1;
                    iVar4 = ptMloadHandle->iMloadAllocatedCounter + 1;
                    ptMloadHandle->iMloadAllocatedCounter = iVar4;
                    if (ptMloadHandle->iDbgMaxAllocated < iVar4)
                        ptMloadHandle->iDbgMaxAllocated = iVar4;
                    ptMloadHandle->iMloadWorkingQueueIndex = iVar5;
                    ISP_MLoadRefreshCfgContent(pMVar1,pTempVirAddr,local_1c);
                    CamOsMutexUnlock((&ptMloadHandle->tMloadLock));
                    return iVar5;
                }
                break;
            }
        }
        else if ((pMVar1 != NULL) && (pMVar1->length == 0))
        {
            ptMloadHandle->iMloadAvailableCounter = ptMloadHandle->iMloadAvailableCounter + -1;
            pTempVirAddr = pMVar1->pVirAddr;
            local_1c = pMVar1->u32physAddr;
            if (pTempVirAddr == NULL || local_1c == 0)
            {
                MloadFree(pMVar1);
                ptMloadHandle->ptMload_mem_cfg[iVar5] = NULL;
                break;
            }
            ptMloadHandle->mload_mem_cfg = pMVar1;
            ptMloadHandle->iMloadWorkingQueueIndex = iVar5;
            ISP_MLoadRefreshCfgContent(pMVar1,pTempVirAddr,local_1c);
            CamOsMutexUnlock((&ptMloadHandle->tMloadLock));
            return iVar5;
        }
        ppMVar2 = ppMVar2 + 1;
    }
    ptMloadHandle->iDbgErrorFlag = (ptMloadHandle->iMloadAllocatedCounter >= 6) ? ptMloadHandle->iDbgErrorFlag | 2 : ptMloadHandle->iDbgErrorFlag | 1;
    CamOsPrintf("\n[Mload]~~~$$$ _DrvIsp_MLoadNewCfg MLOAD_FAIL");
    CamOsPrintf("\n[Mload]Working=%d", ptMloadHandle->iMloadWorkingQueueIndex);
    CamOsPrintf("\n[Mload]~~~Max=%d, Used=%d, Available=%d\n", 6, ptMloadHandle->iMloadAllocatedCounter, ptMloadHandle->iMloadAvailableCounter);
    CamOsMutexUnlock((&ptMloadHandle->tMloadLock));
    return -1;
}

int _DrvIsp_MLoadFreeCfg(mload_handle *ptMloadHandle, int iIndex)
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
                MloadFreeNonCache(sizeof(I6B0_MLoadLayout_t),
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
            MloadFreeNonCache(sizeof(I6B0_MLoadLayout_t),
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

int DrvIsp_MLoadInit(MLOAD_HANDLE *handle)
{
    mload_handle *ptMloadHandle;

    ptMloadHandle = MloadMalloc(sizeof(mload_handle));
    *handle = ptMloadHandle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    ptMloadHandle->pCmqInterface_t = NULL;
    CamOsMutexInit(&ptMloadHandle->tMloadLock);
    _DrvIsp_MLoadInitCfg(ptMloadHandle);

    return 0;
}

int DrvIsp_MLoadFreeHandle(MLOAD_HANDLE handle)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    _DrvIsp_MLoadFreeCfg(ptMloadHandle, MLOAD_MAX_CFG_QUEUE);

    CamOsMutexDestroy(&ptMloadHandle->tMloadLock);

    MloadFree(ptMloadHandle);

    return 0;
}

int DrvIsp_MLoadNextFrame(MLOAD_HANDLE handle)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    return _DrvIsp_MLoadNewCfg(ptMloadHandle);
}

int DrvIsp_MLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle == NULL)
    {
        return -1;
    }

    return _DrvIsp_MLoadFreeCfg(ptMloadHandle, iToFreeFrameIndex);
}

MloadCmdqIf_t *DrvIsp_MLoadChangeCmdQ(MLOAD_HANDLE handle, MloadCmdqIf_t *pNewCmdQ)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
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

int DrvIsp_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIsp_MLoadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL || pMloadShd == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = ISP_MLoadTableShadSet(ptMloadHandle->mload_mem_cfg, pMloadShd, eMloadIdActType);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvScl_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIsp_MLoadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL || pMloadShd == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = SCL_MLoadTableShadSet(ptMloadHandle->mload_mem_cfg, pMloadShd, eMloadIdActType);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvIsp_MLoadTableSet(MLOAD_HANDLE handle, int idx, const short unsigned int *table)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    if (ptMloadHandle->mload_mem_cfg == NULL)
        DrvIsp_MLoadNextFrame(handle);

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;
    iResult = ISP_MLoadTableSet(idx, table, ptMloadHandle->mload_mem_cfg);
    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

const short unsigned int *DrvIsp_MLoadTableGet(MLOAD_HANDLE handle, int idx)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        return NULL;
    }

    return ISP_MLoadTableGet(idx, ptMloadHandle->mload_mem_cfg);
}

int DrvIsp_MLoadGetMaxShdNum(void)
{
    return ISP_MLoadGetMaxShdNum();
}

int DrvIsp_MLoadApply(MLOAD_HANDLE handle)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(I6B0_MLoadLayout_t));

    iResult = ISP_MLoadApply(ptMloadHandle->pCmqInterface_t, ptMloadHandle->mload_mem_cfg);

    ISP_MLoadPatchDomain(ptMloadHandle->pCmqInterface_t);

    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvScl_MLoadApply(MLOAD_HANDLE handle)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(I6B0_MLoadLayout_t));

    iResult = SCL_MLoadApply(ptMloadHandle->pCmqInterface_t, ptMloadHandle->mload_mem_cfg);
    if (iResult == 0)
    {
        SCL_WaitMloadIdle(ptMloadHandle->pCmqInterface_t, 100);
    }

    ptMloadHandle->iDbgIsSetOrApply = 0;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int DrvIsp_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return MLoadRead(MLOAD_ISP_BANK, nDataWidth, id, sram_offset, output);
}

int DrvScl_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    return MLoadRead(MLOAD_SCL_BANK, nDataWidth, id, sram_offset, output);
}

void DrvIsp_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf)
{
    int i, j;
    int item_num;
    int item_width;
    ISP_MLOAD_OUTPUT mload_output;
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle->mload_mem_cfg == NULL)
    {
        return;
    }

    item_width = ptMloadHandle->mload_mem_cfg->tblSramWidth[ID];
    item_num = ptMloadHandle->mload_mem_cfg->tblRealSize[ID] / item_width;

    for (i = 0, j = 0; i < item_num; i++)
    {
        DrvIsp_MLoadRead(ptMloadHandle->mload_mem_cfg->tblSramWidth[ID], ID, i, &mload_output);

        buf[j] = mload_output.mload_rdata[0];
        if (item_width >= 4)
            buf[j + 1] = mload_output.mload_rdata[1];
        if (item_width >= 6)
            buf[j + 2] = mload_output.mload_rdata[2];
        if (item_width >= 8)
            buf[j + 3] = 0;

        if (item_width == 2)
            j += 1;
        else if (item_width == 4)
            j += 2;
        else if (item_width == 6)
            j += 3;
        else if (item_width == 8)
            j += 4;
    }
}

void DrvScl_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf)
{
    int i, j;
    int item_num;
    int item_width;
    ISP_MLOAD_OUTPUT mload_output;
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle->mload_mem_cfg == NULL)
    {
        return;
    }

    item_width = ptMloadHandle->mload_mem_cfg->tblSramWidth[ID];
    item_num = ptMloadHandle->mload_mem_cfg->tblRealSize[ID] / item_width;

    for (i = 0, j = 0; i < item_num; i++)
    {
        DrvScl_MLoadRead(ptMloadHandle->mload_mem_cfg->tblSramWidth[ID], ID, i, &mload_output);

        buf[j] = mload_output.mload_rdata[0];
        if (item_width >= 4)
            buf[j + 1] = mload_output.mload_rdata[1];
        if (item_width >= 6)
            buf[j + 2] = mload_output.mload_rdata[2];
        if (item_width >= 8)
            buf[j + 3] = 0;

        if (item_width == 2)
            j += 1;
        else if (item_width == 4)
            j += 2;
        else if (item_width == 6)
            j += 3;
        else if (item_width == 8)
            j += 4;
    }
}

int DrvMloadGetIdTableAmount(MLOAD_HANDLE handle, int id)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;

    if (ptMloadHandle == NULL || ptMloadHandle->mload_mem_cfg == NULL)
    {
        return -1;
    }

    return ISP_MLoadGetIdTableAmount(ptMloadHandle->mload_mem_cfg, id);
}

int DrvMloadGetWdrSize(void)
{
    return ISP_MLoadGetWdrSize();
}

int DrvMloadUT_InitShdContent(void *pMloadShd, char cPattern)
{
    return ISP_MLoadUT_InitShdContent(pMloadShd, cPattern);
}

int DrvMloadGetMaxShdId(void)
{
    return _IspMloadGetMaxShdId();
}

int DrvMloadGetSize(int nMloadId)
{
    return _IspMloadLayoutGetSize(nMloadId);
}

int DrvMloadConvertIDs(int nMloadShdEnumId)
{
    return _IspMloadConvertIDs(nMloadShdEnumId);
}

void *DrvMloadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd)
{
    return _IspMloadLayoutConvertBuffAddr(nMloadId, pMloadLayoutShd);
}
