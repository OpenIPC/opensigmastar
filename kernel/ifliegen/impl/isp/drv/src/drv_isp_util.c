#include "isp_macros.h"

static CamOsAtomic_t g_allocCount;

void *ISP_SYS_MemAlloc(u32 nSize)
{
    void *virt;

    virt = CamOsMemAlloc(nSize);
    if (virt != NULL)
    {
        CamOsAtomicIncReturn(&g_allocCount);
    }
    return virt;
}

void *ISP_SYS_MemCalloc(u32 nNum, u32 nSize)
{
    void *virt;

    virt = CamOsMemCalloc(nNum, nSize);
    if (virt != NULL)
    {
        CamOsAtomicIncReturn(&g_allocCount);
    }
    return virt;
}

void ISP_SYS_MemRelease(void *pPtr)
{
    if (*(void **)pPtr != NULL)
    {
        CamOsMemRelease(*(void **)pPtr);
        *(u32 *)pPtr = 0;
        CamOsAtomicDecReturn(&g_allocCount);
    }
}

void ISP_SYS_SetAllocCount(int count)
{
    CamOsAtomicSet(&g_allocCount, count);
}

int ISP_SYS_GetAllocCount(void)
{
    return CamOsAtomicRead(&g_allocCount);
}

typedef struct
{
    CamOsAtomic_t elmNum;
    u32 wIdx;
    u32 rIdx;
    u32 elmSize;
    u32 elmMax;
    u8 *pElm;
} ISP_FrameCtxtRingBuf_t;

int DRV_ISP_FrameCtxtRingBufPush(ISP_RING_BUF_HND hnd, void *pData)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf = hnd;

    if (pRingBuf == NULL || (u32)CamOsAtomicRead(&pRingBuf->elmNum) >= pRingBuf->elmMax)
    {
        return -1;
    }
    CamOsMemcpy(pRingBuf->pElm + pRingBuf->wIdx * pRingBuf->elmSize, pData, pRingBuf->elmSize);
    pRingBuf->wIdx++;
    if (pRingBuf->wIdx >= pRingBuf->elmMax)
    {
        pRingBuf->wIdx = 0;
    }
    CamOsAtomicIncReturn(&pRingBuf->elmNum);
    return CamOsAtomicRead(&pRingBuf->elmNum);
}

int DRV_ISP_FrameCtxtRingBufPop(ISP_RING_BUF_HND hnd, void *pData)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf = hnd;
    u32 rIdx;

    if (pRingBuf == NULL || CamOsAtomicRead(&pRingBuf->elmNum) == 0)
    {
        return -1;
    }
    CamOsMemcpy(pData, pRingBuf->pElm + pRingBuf->rIdx * pRingBuf->elmSize, pRingBuf->elmSize);
    rIdx = pRingBuf->rIdx + 1;
    pRingBuf->rIdx = rIdx;
    if (pRingBuf->elmMax <= rIdx)
    {
        pRingBuf->rIdx = 0;
    }
    CamOsAtomicDecReturn(&pRingBuf->elmNum);
    return CamOsAtomicRead(&pRingBuf->elmNum);
}

ISP_RING_BUF_HND DRV_ISP_FrameCtxtRingBufCreate(u32 elmSize, u32 elmMax)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf;

    pRingBuf = ISP_SYS_MemAlloc(sizeof(ISP_FrameCtxtRingBuf_t));
    if (pRingBuf != NULL)
    {
        pRingBuf->pElm = ISP_SYS_MemCalloc(elmSize, elmMax);
        if (pRingBuf->pElm == NULL)
        {
            ISP_SYS_MemRelease(&pRingBuf);
            return NULL;
        }
        pRingBuf->elmSize = elmSize;
        pRingBuf->elmMax = elmMax;
        pRingBuf->wIdx = 0;
        pRingBuf->rIdx = 0;
        CamOsAtomicSet(&pRingBuf->elmNum, 0);
    }
    return pRingBuf;
}

void DRV_ISP_FrameCtxtRingBufRelease(ISP_RING_BUF_HND pHandle)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf;

    if (pHandle == NULL)
    {
        return;
    }
    pRingBuf = pHandle;
    if (((ISP_FrameCtxtRingBuf_t *)pHandle)->pElm != NULL)
    {
        ISP_SYS_MemRelease(&((ISP_FrameCtxtRingBuf_t *)pHandle)->pElm);
        pRingBuf->pElm = NULL;
    }
    ISP_SYS_MemRelease(&pRingBuf);
}

void DRV_ISP_FrameCtxtRingBufFlush(ISP_RING_BUF_HND hnd)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf = hnd;

    if (pRingBuf != NULL && pRingBuf->pElm != NULL)
    {
        pRingBuf->wIdx = 0;
        pRingBuf->rIdx = 0;
        CamOsAtomicSet(&pRingBuf->elmNum, 0);
    }
}

int DRV_ISP_FrameCtxtRingBufStatus(ISP_RING_BUF_HND hnd)
{
    ISP_FrameCtxtRingBuf_t *pRingBuf = hnd;

    if (pRingBuf == NULL)
    {
        return -1;
    }
    return CamOsAtomicRead(&pRingBuf->elmNum);
}

typedef struct
{
    u32 status;
    ss_miu_addr_t phyAddr;
    void *virtAddr;
    ss_miu_addr_t miuAddr;
} ISP_BufPoolElm_t;

typedef struct
{
    u32 bufNum;
    u32 bufSize;
    u32 curIndex;
    u32 numUsed;
    u32 maxUsed;
    ISP_BufPoolElm_t pBuf[0];
} ISP_BufPool_t;

ISP_BUF_POOL_HND DRV_ISP_BufPoolInit(u32 bufNum, u32 bufSize, ss_phys_addr_t phyBase, void *virtBase, ss_miu_addr_t miuBase)
{
    ISP_BufPool_t *pBufPool;
    u32 poolSize = sizeof(ISP_BufPool_t) + bufNum * sizeof(ISP_BufPoolElm_t);
    u32 offset = 0;
    u32 i;

    pBufPool = ISP_SYS_MemAlloc(poolSize);
    if (pBufPool == NULL)
    {
        ISP_ERR(245, "Alloc Buf Fail\n");
        return NULL;
    }
    CamOsMemset(pBufPool, 0, poolSize);
    pBufPool->bufNum = bufNum;
    pBufPool->bufSize = bufSize;
    pBufPool->curIndex = 0;
    pBufPool->numUsed = 0;
    pBufPool->maxUsed = 0;
    for (i = 0; i < bufNum; i++)
    {
        pBufPool->pBuf[i].status = 0;
        pBufPool->pBuf[i].phyAddr = phyBase + offset;
        pBufPool->pBuf[i].virtAddr = virtBase + offset;
        pBufPool->pBuf[i].miuAddr = miuBase + offset;
        offset += bufSize;
    }
    return pBufPool;
}

void DRV_ISP_BufPoolRelease(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool;

    pBufPool = hnd;
    ISP_SYS_MemRelease(&pBufPool);
}

void DRV_ISP_BufPoolFlush(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    u32 i;

    if (pBufPool == NULL)
    {
        return;
    }
    pBufPool->curIndex = 0;
    pBufPool->numUsed = 0;
    for (i = 0; i < pBufPool->bufNum; i++)
    {
        pBufPool->pBuf[i].status = 0;
    }
}

ISP_BUF_POOL_ELM_HND DRV_ISP_BufPoolGet(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    u32 curIndex = pBufPool->curIndex;
    u32 index;
    u32 i;

    for (i = curIndex; i < pBufPool->bufNum + curIndex; i++)
    {
        index = i % pBufPool->bufNum;
        if (pBufPool->pBuf[index].status == 0)
        {
            pBufPool->pBuf[index].status = 1;
            pBufPool->numUsed++;
            if (pBufPool->numUsed > pBufPool->maxUsed)
            {
                pBufPool->maxUsed = pBufPool->numUsed;
            }
            pBufPool->curIndex = (curIndex + 1) % pBufPool->bufNum;
            return &pBufPool->pBuf[index];
        }
    }
    return NULL;
}

ISP_BUF_POOL_ELM_HND DRV_ISP_BufPoolForceGet(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    ISP_BUF_POOL_ELM_HND pBuf;

    if (pBufPool == NULL)
    {
        return NULL;
    }
    pBuf = DRV_ISP_BufPoolGet(pBufPool);
    if (pBuf != NULL)
    {
        return pBuf;
    }
    pBufPool->curIndex = (pBufPool->curIndex + 1) % pBufPool->bufNum;
    return &pBufPool->pBuf[pBufPool->curIndex];
}

int DRV_ISP_BufPoolPut(ISP_BUF_POOL_HND hnd, ISP_BUF_POOL_ELM_HND hBuf)
{
    ISP_BufPool_t *pBufPool = hnd;
    ISP_BufPoolElm_t *pBuf = hBuf;

    if (pBuf == NULL || pBufPool == NULL)
    {
        return -1;
    }
    pBuf->status = 0;
    if (pBufPool->numUsed == 0)
    {
        return 0;
    }
    pBufPool->numUsed--;
    return 0;
}

u32 DRV_ISP_BufPoolGetElmSize(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    u32 bufSize;

    bufSize = 0;
    if (pBufPool != NULL)
    {
        bufSize = pBufPool->bufSize;
    }
    return bufSize;
}

u32 DRV_ISP_BufPoolGetNumUsed(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    u32 numUsed;

    numUsed = 0;
    if (pBufPool != NULL)
    {
        numUsed = pBufPool->numUsed;
    }
    return numUsed;
}

u32 DRV_ISP_BufPoolGetMaxUsed(ISP_BUF_POOL_HND hnd)
{
    ISP_BufPool_t *pBufPool = hnd;
    u32 maxUsed;

    maxUsed = 0;
    if (pBufPool != NULL)
    {
        maxUsed = pBufPool->maxUsed;
    }
    return maxUsed;
}

void *DRV_ISP_BufGetVirtAddr(ISP_BUF_POOL_ELM_HND hnd)
{
    ISP_BufPoolElm_t *pBuf = hnd;

    return pBuf->virtAddr;
}

ss_phys_addr_t DRV_ISP_BufGetPhyAddr(ISP_BUF_POOL_ELM_HND hnd)
{
    ISP_BufPoolElm_t *pBuf = hnd;

    return pBuf->phyAddr;
}

ss_miu_addr_t DRV_ISP_BufGetMiuAddr(ISP_BUF_POOL_ELM_HND hnd)
{
    ISP_BufPoolElm_t *pBuf = hnd;

    return pBuf->miuAddr;
}

int DRV_ISP_WorkQueueFlush(ISP_WorkQueue_t *pWQ)
{
    ISP_WorkQueueData_t *pWork;

    if (pWQ == NULL || pWQ->workNum == 0 || pWQ->pWorks == NULL)
    {
        ISP_WRN(410, "null ptr or zero work num\n");
        return 0;
    }
    CamOsMutexLock(&pWQ->lock);
    for (pWQ->curIndex = 0; pWQ->curIndex < pWQ->workNum; pWQ->curIndex++)
    {
        pWork = &pWQ->pWorks[pWQ->curIndex];
        pWork->frameId = 0;
        pWork->paramType = 0;
        pWork->status = E_ISP_WORK_QUEUE_STATUS_INVALID;
        pWork->fpWorkCb = NULL;
        CamOsMemset(pWork->msg, 0, sizeof(pWork->msg));
    }
    pWQ->curIndex = 0;
    CamOsMutexUnlock(&pWQ->lock);
    return 0;
}

int DRV_ISP_WorkQueueDestroy(ISP_WorkQueue_t *pWQ)
{
    if (pWQ == NULL)
    {
        ISP_ERR(434, "null ptr\n");
        return 0;
    }
    if (pWQ->pWorks != NULL)
    {
        ISP_SYS_MemRelease(&pWQ->pWorks);
    }
    pWQ->pWorks = NULL;
    pWQ->workNum = 0;
    pWQ->curIndex = 0;
    CamOsMutexDestroy(&pWQ->lock);
    return 0;
}

int DRV_ISP_WorkQueueCreate(ISP_WorkQueue_t *pWQ)
{
    if (pWQ == NULL)
    {
        ISP_ERR(454, "null ptr\n");
        return -1;
    }
    if (CamOsMutexInit(&pWQ->lock) != (int)CAM_OS_OK)
    {
        return DRV_ISP_WorkQueueDestroy(pWQ);
    }
    pWQ->workNum = 32;
    pWQ->pWorks = ISP_SYS_MemCalloc(32, sizeof(ISP_WorkQueueData_t));
    if (pWQ->pWorks == NULL)
    {
        ISP_ERR(__LINE__, "alloc mem for work queue fail\n");
        DRV_ISP_WorkQueueDestroy(pWQ);
        return -1;
    }
    return DRV_ISP_WorkQueueFlush(pWQ);
}

int DRV_ISP_WorkQueueDump(ISP_WorkQueue_t *pWQ)
{
    ISP_WorkQueueData_t *pWork;
    u32 n;

    if (pWQ == NULL || pWQ->workNum == 0 || pWQ->pWorks == NULL)
    {
        ISP_ERR(476, "null ptr or zero work num\n");
        return -1;
    }
    CamOsMutexLock(&pWQ->lock);
    ISP_INF(482, "[WQ] current index=%d\n", pWQ->curIndex);
    for (n = 0; n < pWQ->workNum; n++)
    {
        pWork = &pWQ->pWorks[n];
        ISP_INF(486, "[WQ] [%d] framd id=%llu, type=%d, msg=%s, status=%d\n", n, pWork->frameId, pWork->paramType, pWork->msg, pWork->status);
    }
    CamOsMutexUnlock(&pWQ->lock);
    return 0;
}

int DRV_ISP_WorkQueueAdd(ISP_WorkQueue_t *pWQ, u64 frameId, ISP_WORK_QUEUE_CALLBACK_FP fpCb, ISP_WorkQueueParamType_e paramType, ISP_WorkQueueParam_u *pParam, const char *msg, u32 diffCntAndRunMode)
{
    u32 i;
    u32 idx;
    bool found;
    ISP_WorkQueueData_t *pWork;

    if (pWQ == NULL || pWQ->workNum == 0 || pWQ->pWorks == NULL)
    {
        ISP_ERR(505, "null ptr or zero work num\n");
        return -1;
    }
    CamOsMutexLock(&pWQ->lock);
    found = false;
    idx = 0;
    for (i = pWQ->curIndex - 1 + pWQ->workNum * 2; i >= pWQ->curIndex + pWQ->workNum; i--)
    {
        idx = i % pWQ->workNum;
        pWork = &pWQ->pWorks[idx];
        if ((pWork->status == E_ISP_WORK_QUEUE_STATUS_WAITING || diffCntAndRunMode & 0xffff) && pWork->frameId == frameId && pWork->paramType == paramType && CamOsStrncmp(pWork->msg, msg, CamOsStrlen(msg)) == 0)
        {
            found = true;
            break;
        }
    }
    if (!found)
    {
        for (i = pWQ->curIndex; i < pWQ->curIndex + pWQ->workNum; i++)
        {
            idx = i % pWQ->workNum;
            if (pWQ->pWorks[idx].status == E_ISP_WORK_QUEUE_STATUS_INVALID)
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            CamOsMutexUnlock(&pWQ->lock);
            return -1;
        }
        pWQ->curIndex = idx + 1 < pWQ->workNum ? idx + 1 : 0;
    }
    pWork = &pWQ->pWorks[idx];
    CamOsMemset(pWork->msg, 0, sizeof(pWork->msg));
    pWork->frameId = frameId;
    pWork->diffCnt = diffCntAndRunMode >> 16;
    pWork->fpWorkCb = fpCb;
    pWork->paramType = paramType;
    CamOsMemcpy(&pWork->param, pParam, sizeof(ISP_WorkQueueParam_u));
    if (msg != NULL)
    {
        CamOsSnprintf(pWork->msg, 32, msg);
    }
    pWork->status = E_ISP_WORK_QUEUE_STATUS_WAITING;
    CamOsMutexUnlock(&pWQ->lock);
    return 0;
}

int DRV_ISP_WorkQueueExecute(ISP_WorkQueue_t *pWQ, u64 frameId, ISP_WorkQueueParamType_e paramType, u32 forceRun)
{
    int ret;
    int diff;
    int minDiff;
    int shiftId;
    u32 idx;
    u64 runFrameId;
    ISP_WorkQueueData_t *pWork;
    ISP_WORK_QUEUE_CALLBACK_FP fpCb;

    if (pWQ == NULL || pWQ->workNum == 0 || pWQ->pWorks == NULL)
    {
        ISP_ERR(600, "null ptr or zero work num\n");
        return -1;
    }
    CamOsMutexLock(&pWQ->lock);
    if (forceRun & 0xffff)
    {
        forceRun |= 0x40000000;
    }
    minDiff = 10000;
    shiftId = 0;
    while (1)
    {
        ret = -1;
        for (idx = pWQ->curIndex; idx < pWQ->curIndex + pWQ->workNum; idx++)
        {
            pWork = &pWQ->pWorks[idx % pWQ->workNum];
            if (pWork->status != E_ISP_WORK_QUEUE_STATUS_WAITING || !(paramType & pWork->paramType))
            {
                continue;
            }
            runFrameId = shiftId < 0 ? pWork->frameId - 1 : pWork->frameId + shiftId;
            if (frameId == runFrameId)
            {
                fpCb = pWork->fpWorkCb;
                CamOsMutexUnlock(&pWQ->lock);
                if (fpCb == NULL)
                {
                    ISP_ERR(640, "fpCb is NULL\n");
                }
                else
                {
                    fpCb(&pWork->param);
                }
                CamOsMutexLock(&pWQ->lock);
                ret = 0;
                pWork->status = E_ISP_WORK_QUEUE_STATUS_INVALID;
                continue;
            }
            if (frameId > pWork->frameId && (!(forceRun & 0xffff) || frameId - pWork->frameId > 8))
            {
                pWork->status = E_ISP_WORK_QUEUE_STATUS_INVALID;
            }
            if (frameId >= pWork->frameId)
            {
                diff = frameId - pWork->frameId;
                if (minDiff <= diff)
                {
                    pWork->status = E_ISP_WORK_QUEUE_STATUS_INVALID;
                }
                else
                {
                    minDiff = diff;
                }
            }
        }
        if (ret == 0 || !(forceRun & 0x40000000) || minDiff == 10000)
        {
            break;
        }
        if (forceRun & 0x80000000)
        {
            ISP_INF(702, "param type=%d, frame id=%d, shift id=0x%x, isNext=%d\n", paramType, (u32)frameId, minDiff, 0);
        }
        forceRun &= 0xbfffffff;
        shiftId = minDiff;
    }
    CamOsMutexUnlock(&pWQ->lock);
    return ret;
}

static void _DRV_ISP_DumpFillBufInfo(ISP_ChnData_t *pChnData, int type, ISP_BasicBufInfo_t *pInfo)
{
    if (type == 2)
    {
        pInfo->addr = pChnData->dnrData.refBufInfo.miuAddr;
        pInfo->size = pChnData->dnrData.refBufInfo.size;
        pInfo->frameSize = pChnData->dnrData.refBufInfo.size;
        pInfo->lineSize = 0;
        pInfo->offset = 0;
    }
    else if (type == 3)
    {
        pInfo->addr = pChnData->dnrData.histBufInfo.miuAddr;
        pInfo->size = pChnData->dnrData.histBufInfo.size;
        pInfo->frameSize = pChnData->dnrData.histBufInfo.size;
        pInfo->lineSize = 0;
        pInfo->offset = 0;
    }
    else if (type == 12 || type == 13)
    {
        pInfo->addr = pChnData->wdrData.aiwdrTsAddr.au64PhyAddr[type == 12 ? 0 : 2];
        pInfo->size = pChnData->wdrData.bufLayout.fSize;
        pInfo->frameSize = pChnData->wdrData.bufLayout.fSize;
        pInfo->lineSize = 0;
        pInfo->offset = 0;
    }
    else
    {
        u32 bufIdx = type - 4;

        pInfo->addr = pChnData->aibnrData.buf[bufIdx].miuAddr;
        pInfo->size = pChnData->aibnrData.buf[bufIdx].size;
        pInfo->frameSize = pChnData->aibnrData.buf[bufIdx].frameSize;
        pInfo->lineSize = pChnData->aibnrData.buf[bufIdx].lineSize;
        pInfo->offset = pChnData->aibnrData.buf[bufIdx].lastOffsetAddr;
    }
}

int DRV_ISP_DumpToFile(char *pFilePath, u8 *pBuf, u32 len)
{
    u32 writeLen;
    void *ptFd;

    if (CamFsOpen(&ptFd, pFilePath, 0xc000c, 511) != CAM_FS_OK)
    {
        DBG_ERR(782, "Open %s Faild\n", pFilePath);
        return CAM_FS_FAIL;
    }
    CamFsSeek(ptFd, 0, 0xff000002);
    writeLen = CamFsWrite(ptFd, pBuf, len);
    if (writeLen == len)
    {
        DBG_WRN(794, "dump file(%s) v1 ok [len:0x%x]\n", pFilePath, writeLen);
    }
    else
    {
        DBG_ERR(790, "fwrite %s failed\n", pFilePath);
    }
    CamFsClose(ptFd);
    return CAM_FS_OK;
}

void *DRV_ISP_DumpBufThread(void *pArg)
{
    ISP_Device_t *pDev = pArg;
    ISP_DumpTask_t *pTask;
    ISP_DumpTask_t *pTmp;

    CamOsPrintf("%s start.\n", __FUNCTION__);
    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pTask, pTmp, &pDev->dumpTaskList.list, dumpTask)
        {
            DRV_ISP_DumpToFile(pTask->fileName, pTask->bufInfo.virtAddr, pTask->fileSize);
            CamOsTsemDown(&pDev->dumpTaskList.semlock);
            CAM_OS_LIST_DEL(&pTask->dumpTask);
            CamOsTsemUp(&pDev->dumpTaskList.semlock);
            DRV_ISP_FreeLocalBuffer(0, &pDev->memAlloc, &pTask->bufInfo);
            ISP_SYS_MemRelease(&pTask);
        }
        CamOsMsSleepInterruptible(100);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pTask, pTmp, &pDev->dumpTaskList.list, dumpTask)
    {
        CAM_OS_LIST_DEL(&pTask->dumpTask);
        DRV_ISP_FreeLocalBuffer(0, &pDev->memAlloc, &pTask->bufInfo);
        ISP_SYS_MemRelease(&pTask);
    }
    CamOsPrintf("%s exit.\n", __FUNCTION__);
    return NULL;
}

void DRV_ISP_ReleaseDumpInfo(int chn, int i)
{
    ISP_DumpBufInfo_t *pDumpBufInfo;

    if (i >= 14)
    {
        return;
    }
    pDumpBufInfo = gp_ispModule->pDebugData[0][chn]->pDumpBufInfo[i];
    if (pDumpBufInfo != NULL)
    {
        ISP_SYS_MemRelease(&pDumpBufInfo);
        gp_ispModule->pDebugData[0][chn]->pDumpBufInfo[i] = NULL;
    }
}

static void _DRV_ISP_DumpOneBuffer(ISP_ChnData_t *pChnData, int type, ISP_DumpBufInfo_t *pDumpInfo)
{
    int ret;
    int n = 0;
    int dumpCount = 0;
    int width;
    int height;
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[pChnData->dev];
    ISP_AiBnrData_t *pData = &pChnData->aibnrData;
    ISP_MemAllocator_t *pMemAlloc = &pDev->memAlloc;
    ISP_DumpTask_t *pTask = NULL;
    ISP_BasicBufInfo_t bufInfo = {0};
    u64 paDest;
    u64 paSrc;
    u32 size;

    _DRV_ISP_DumpFillBufInfo(pChnData, type, &bufInfo);
    if (bufInfo.size == 0)
    {
        return;
    }
    pTask = ISP_SYS_MemAlloc(sizeof(ISP_DumpTask_t));
    if (pTask == NULL)
    {
        ISP_ERR(877, "alloc for pTask fali\n");
        return;
    }
    CamOsMemset(pTask, 0, sizeof(ISP_DumpTask_t));
    pTask->fileSize = bufInfo.frameSize;
    pTask->bufInfo.size = (bufInfo.frameSize + 63) & ~63;
    ret = DRV_ISP_AllocLocalBuffer(pChnData->dev, pMemAlloc, "isp_dumptaskbuffer", &pTask->bufInfo);
    if (ret != 0)
    {
        ISP_SYS_MemRelease(&pTask);
        pTask = NULL;
        ISP_ERR(890, "alloc for isp_dumptaskbuffer fali\n");
        return;
    }
    n = CamOsSnprintf(pTask->fileName, sizeof(pTask->fileName), "%s/isp_buf_", pDumpInfo->filePath);
    n += CamOsSnprintf(pTask->fileName + n, sizeof(pTask->fileName) - n, "model%d_", pData->aiDesc.chnDesc.aiIspType);
    n += CamOsSnprintf(pTask->fileName + n, sizeof(pTask->fileName) - n, "%s_", pDumpInfo->bufName);
    if (bufInfo.lineSize != 0)
    {
        width = bufInfo.lineSize << 4;
        height = bufInfo.frameSize / (u32)width;
        n += CamOsSnprintf(pTask->fileName + n, sizeof(pTask->fileName) - n, "%dx%d_", width, height);
    }
    if (pDumpInfo->oneFile)
    {
        CamOsSnprintf(pTask->fileName + n, sizeof(pTask->fileName) - n, "frame%d_onefile_fence_%llu_%llu.raw", pDumpInfo->totalNum, pChnData->frameCount, pDumpInfo->dumpFence);
    }
    else
    {
        dumpCount = pDumpInfo->totalNum - pDumpInfo->currentNum + 1;
        CamOsSnprintf(pTask->fileName + n, sizeof(pTask->fileName) - n, "frame%d_%d_fence_%llu_%llu.raw", dumpCount, pDumpInfo->totalNum, pChnData->frameCount, pDumpInfo->dumpFence);
    }
    paDest = pTask->bufInfo.miuAddr;
    paSrc = bufInfo.addr + bufInfo.offset;
    if (bufInfo.offset + bufInfo.frameSize > bufInfo.size)
    {
        size = bufInfo.size - bufInfo.offset;
        pMemAlloc->sys_memcpypa(paDest, paSrc, size);
        paDest = pTask->bufInfo.miuAddr + bufInfo.size - bufInfo.offset;
        paSrc = bufInfo.addr;
        size = bufInfo.offset + bufInfo.frameSize - bufInfo.size;
        pMemAlloc->sys_memcpypa(paDest, paSrc, size);
    }
    else
    {
        pMemAlloc->sys_memcpypa(paDest, paSrc, bufInfo.frameSize);
    }
    CamOsTsemDown(&pDev->dumpTaskList.semlock);
    CAM_OS_LIST_ADD_TAIL(&pTask->dumpTask, &pDev->dumpTaskList.list);
    CamOsTsemUp(&pDev->dumpTaskList.semlock);
    ISP_INF(943, "dump[%d]: %s, addr: 0x%llx, size: 0x%x\n", dumpCount, pTask->fileName, pTask->bufInfo.miuAddr, pTask->fileSize);
}

void DRV_ISP_DumpBuffer(ISP_ChnData_t *pChnData)
{
    int i;
    ISP_DumpBufInfo_t *pInfo;

    CamOsMutexLock(&gp_ispModule->pDebugData[pChnData->dev][pChnData->chn]->dumpLock);
    for (i = 2; i < 14; i++)
    {
        pInfo = pChnData->pDumpInfo[i];
        if (pInfo == NULL || pInfo->totalNum == 0)
        {
            continue;
        }
        if (pInfo->currentNum > 0)
        {
            if (pChnData->frameCount >= pInfo->startFrame)
            {
                _DRV_ISP_DumpOneBuffer(pChnData, i, pInfo);
                pInfo->currentNum--;
            }
        }
        else
        {
            DRV_ISP_ReleaseDumpInfo(pChnData->chn, i);
            pChnData->pDumpInfo[i] = NULL;
        }
    }
    CamOsMutexUnlock(&gp_ispModule->pDebugData[pChnData->dev][pChnData->chn]->dumpLock);
}

void DRV_ISP_GetInputDumpInfo(u32 dev, u32 chn, u16 *count, u8 *extraInfo, char *filePath, int len)
{
    ISP_DumpBufInfo_t *pInfo;

    pInfo = gp_ispModule->pDebugData[dev][chn]->pDumpBufInfo[0];
    if (pInfo == NULL || pInfo->totalNum <= 0)
    {
        return;
    }
    *count = pInfo->totalNum;
    *extraInfo = 1;
    CamOsStrncpy(filePath, pInfo->filePath, len);
    pInfo->totalNum = 0;
}

void DRV_ISP_GetOutputDumpInfo(u32 dev, u32 chn, u16 *count, u8 *extraInfo, char *filePath, int len)
{
    ISP_DumpBufInfo_t *pInfo;

    pInfo = gp_ispModule->pDebugData[dev][chn]->pDumpBufInfo[1];
    if (pInfo == NULL || pInfo->totalNum <= 0)
    {
        return;
    }
    *count = pInfo->totalNum;
    *extraInfo = 1;
    CamOsStrncpy(filePath, pInfo->filePath, len);
    pInfo->totalNum = 0;
}

void DRV_ISP_ReleaseInjectInfo(int chn, int i)
{
    ISP_InjectBufInfo_t *pInfo;

    if (i >= 14)
    {
        return;
    }
    pInfo = gp_ispModule->pDebugData[0][chn]->pInjectBufInfo[i];
    if (pInfo == NULL)
    {
        return;
    }
    if (pInfo->buf.valid)
    {
        DRV_ISP_FreeLocalBuffer(0, &gp_ispModule->ispHwDev[0]->memAlloc, &pInfo->buf);
    }
    ISP_SYS_MemRelease(&pInfo);
    gp_ispModule->pDebugData[0][chn]->pInjectBufInfo[i] = NULL;
}

static void _DRV_ISP_InjectOneBuffer(ISP_ChnData_t *pChnData, int type, ISP_InjectBufInfo_t *pInjectInfo)
{
    ISP_Device_t *pDev;
    char fileName[128];
    CamFsFd fd;
    ISP_BasicBufInfo_t bufInfo;

    pDev = gp_ispModule->ispHwDev[pChnData->dev];
    memset(fileName, 0, sizeof(fileName));
    fd = NULL;
    memset(&bufInfo, 0, sizeof(bufInfo));
    _DRV_ISP_DumpFillBufInfo(pChnData, type, &bufInfo);
    if (bufInfo.size == 0)
    {
        return;
    }
    if (!pInjectInfo->buf.valid)
    {
        pInjectInfo->buf.size = bufInfo.frameSize;
        if (DRV_ISP_AllocLocalBuffer(pChnData->dev, &pDev->memAlloc, "isp_injectbuffer", &pInjectInfo->buf) != 0)
        {
            ISP_ERR(1107, "alloc for isp_injectbuffer fali\n");
            return;
        }
    }
    if (!pInjectInfo->oneFile)
    {
        CamOsSnprintf(fileName, CamOsStrlen(pInjectInfo->filePath), pInjectInfo->filePath, pInjectInfo->count);
    }
    else
    {
        CamOsStrncpy(fileName, pInjectInfo->filePath, CamOsStrlen(pInjectInfo->filePath));
    }
    if (CamFsOpen(&fd, fileName, 0x10001, 0) != CAM_FS_OK)
    {
        ISP_ERR(1124, "open %s fali\n", fileName);
        return;
    }
    if (!pInjectInfo->oneFile)
    {
        CamFsSeek(fd, 0, 0xff000000);
    }
    else
    {
        CamFsSeek(fd, pInjectInfo->count * bufInfo.frameSize, 0xff000000);
    }
    CamFsRead(fd, pInjectInfo->buf.virtAddr, bufInfo.frameSize);
    CamFsClose(fd);
    ISP_INF(1140, "read: %s success\n", fileName);
}

void DRV_ISP_InjectBuffer(ISP_ChnData_t *pChnData)
{
    int i;
    ISP_InjectBufInfo_t *pInfo;
    int count;

    CamOsMutexLock(&gp_ispModule->pDebugData[pChnData->dev][pChnData->chn]->injectLock);
    for (i = 2; i < 14; i++)
    {
        pInfo = pChnData->pInjectInfo[i];
        if (pInfo != NULL)
        {
            if (pInfo->count < pInfo->num)
            {
                if ((u32)(pChnData->frameCount >> 32) != 0 || pInfo->startFrame <= (u32)pChnData->frameCount)
                {
                    _DRV_ISP_InjectOneBuffer(pChnData, i, pInfo);
                    count = pInfo->count + 1;
                    pInfo->count = count;
                    if (pInfo->loop)
                    {
                        pInfo->count = count - count / pInfo->num * pInfo->num;
                    }
                }
            }
            else
            {
                DRV_ISP_ReleaseInjectInfo(pChnData->chn, i);
                pChnData->pInjectInfo[i] = NULL;
            }
        }
    }
    CamOsMutexUnlock(&gp_ispModule->pDebugData[pChnData->dev][pChnData->chn]->injectLock);
}

s32 DRV_ISP_SplitGetPixelWidthAlign(ISP_DataPrecision_e precision)
{
    s32 precision2align[5] = {16, 64, 64, 64, 8};

    if (precision >= E_ISP_DATA_PRECISION_MAX)
    {
        return -1;
    }
    return precision2align[precision];
}

u8 DRV_ISP_PrecisionToBitDepth(ISP_DataPrecision_e dataPrecision)
{
    return ((s8)dataPrecision + 4) * 2;
}
