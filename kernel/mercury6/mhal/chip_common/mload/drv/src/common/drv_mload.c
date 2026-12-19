#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"
#include "../../../hal/mercury6/inc/hal_mload.h"
#include "../../inc/drv_mload.h"

#define MLOAD_MAX_CFG_QUEUE 8
#define MLOAD_MAX_AVAILABLE 2
#define MLOAD_ISP_BANK 0x130D
#define MLOAD_SCL_BANK 0xFFFF

inline void _DrvIsp_MLoadInitCfg(mload_handle *ptMloadHandle);
void DrvIsp_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf);
void DrvScl_MLoadDump(MLOAD_HANDLE handle, int ID, short int *buf);

inline void _DrvIsp_MLoadInitCfg(mload_handle *ptMloadHandle)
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
    int i;
    void *pTempVirAddr;
    u32 u32TempPhyAddr = 0;
    int iResult = -1;

    if (ptMloadHandle == NULL)
        return -1;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    for (i = 0; i < MLOAD_MAX_CFG_QUEUE; i++)
    {
        if (ptMloadHandle->iMloadAvailableCounter == 0)
        {
            if (ptMloadHandle->ptMload_mem_cfg[i] == NULL)
            {
                ptMloadHandle->ptMload_mem_cfg[i] = MloadMalloc(sizeof(MLOAD_IQ_MEM));
                if (ptMloadHandle->ptMload_mem_cfg[i])
                {
                    pTempVirAddr = MloadMallocNonCache(ptMloadHandle->nDevId, sizeof(M6_MLoadLayout_t), 16, &u32TempPhyAddr);
                    if (pTempVirAddr == NULL || u32TempPhyAddr == 0)
                    {
                        MloadFree(ptMloadHandle->ptMload_mem_cfg[i]);
                        ptMloadHandle->ptMload_mem_cfg[i] = NULL;
                        break;
                    }

                    ptMloadHandle->mload_mem_cfg = ptMloadHandle->ptMload_mem_cfg[i];
                    ptMloadHandle->iMloadAllocatedCounter++;
                    if (ptMloadHandle->iMloadAllocatedCounter > ptMloadHandle->iDbgMaxAllocated)
                    {
                        ptMloadHandle->iDbgMaxAllocated = ptMloadHandle->iMloadAllocatedCounter;
                    }
                    iResult = i;
                }
                break;
            }
        }
        else
        {
            if (ptMloadHandle->ptMload_mem_cfg[i] && ptMloadHandle->ptMload_mem_cfg[i]->length == 0)
            {
                ptMloadHandle->iMloadAvailableCounter--;

                pTempVirAddr = ptMloadHandle->ptMload_mem_cfg[i]->pVirAddr;
                u32TempPhyAddr = ptMloadHandle->ptMload_mem_cfg[i]->u32physAddr;

                if (pTempVirAddr == NULL || u32TempPhyAddr == 0)
                {
                    MloadFree(ptMloadHandle->ptMload_mem_cfg[i]);
                    ptMloadHandle->ptMload_mem_cfg[i] = NULL;
                    break;
                }

                ptMloadHandle->mload_mem_cfg = ptMloadHandle->ptMload_mem_cfg[i];
                iResult = i;
                break;
            }
        }
    }

    if (iResult != -1)
    {
        ptMloadHandle->iMloadWorkingQueueIndex = iResult;

        ISP_MLoadRefreshCfgContent(ptMloadHandle->mload_mem_cfg, pTempVirAddr, u32TempPhyAddr);

        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

        return iResult;
    }

    if (ptMloadHandle->iMloadAllocatedCounter < MLOAD_MAX_CFG_QUEUE)
    {
        ptMloadHandle->iDbgErrorFlag |= 0x1;
    }
    else
    {
        ptMloadHandle->iDbgErrorFlag |= 0x2;
    }

    CamOsPrintf("\n[Mload]~~~$$$ _DrvIsp_MLoadNewCfg MLOAD_FAIL");
    CamOsPrintf("\n[Mload]Working=%d", ptMloadHandle->iMloadWorkingQueueIndex);
    CamOsPrintf("\n[Mload]~~~Max=%d, Used=%d, Available=%d\n", MLOAD_MAX_CFG_QUEUE,
                ptMloadHandle->iMloadAllocatedCounter, ptMloadHandle->iMloadAvailableCounter);

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return iResult;
}

int _DrvIsp_MLoadFreeCfg(mload_handle *ptMloadHandle, int iIndex)
{
    int iResult = -1;

    if (ptMloadHandle == NULL)
        return -1;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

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
                MloadFreeNonCache(ptMloadHandle->nDevId, sizeof(M6_MLoadLayout_t),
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
    else if (iIndex >= 0 && iIndex < MLOAD_MAX_CFG_QUEUE && ptMloadHandle->ptMload_mem_cfg[iIndex]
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
            MloadFreeNonCache(ptMloadHandle->nDevId, sizeof(M6_MLoadLayout_t),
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

int DrvIsp_MLoadInit(MLOAD_HANDLE *handle, u32 nDevId)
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
    ptMloadHandle->nDevId = nDevId;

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

    if (ptMloadHandle == NULL)
        return NULL;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    pRet = ptMloadHandle->pCmqInterface_t;

    ptMloadHandle->pCmqInterface_t = pNewCmdQ;

    CamOsMutexUnlock(&ptMloadHandle->tMloadLock);

    return pRet;
}

int DrvIsp_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    if (ptMloadHandle == NULL)
        return -1;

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

    if (ptMloadHandle == NULL)
        return -1;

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

int DrvIsp_MLoadTableSet(MLOAD_HANDLE handle, int idx, const u16 *table)
{
    mload_handle *ptMloadHandle = (mload_handle *)handle;
    int iResult;

    if (ptMloadHandle == NULL)
        return -1;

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

const u16 *DrvIsp_MLoadTableGet(MLOAD_HANDLE handle, int idx)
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

    if (ptMloadHandle == NULL)
        return -1;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(M6_MLoadLayout_t));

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

    if (ptMloadHandle == NULL)
        return -1;

    CamOsMutexLock(&ptMloadHandle->tMloadLock);

    if (ptMloadHandle->mload_mem_cfg == NULL)
    {
        CamOsMutexUnlock(&ptMloadHandle->tMloadLock);
        return -1;
    }

    ptMloadHandle->iDbgIsSetOrApply = 1;

    MloadFlushNonCache(ptMloadHandle->mload_mem_cfg->pVirAddr, sizeof(M6_MLoadLayout_t));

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
