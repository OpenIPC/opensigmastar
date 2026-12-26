#include "mi_vif_workpool.h"
#include "vif_macros.h"

#define MI_VIF_WORK_NUM_MAX    16
#define MI_VIF_WORK_TIMEOUT_MS 2000

MI_VIF_WORKPOOL_ThreadWqPool_t g_stVifWorkPool;
static CamOsSpinlock_t         g_stVifWorkLock;

int MI_VIF_WORKPOOL_ThreadWqAdd(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool, MI_VIF_THREAD_WORK_CALLBACK_FP fpCB, void *pData, int pDataSize)
{
    void *pDataIn = NULL;

    if (ptWorkPool == NULL || fpCB == NULL)
    {
        return -1;
    }
    pDataIn = CamOsMemAlloc(pDataSize);
    if (pDataIn == NULL)
    {
        return -1;
    }
    CamOsMemcpy(pDataIn, pData, pDataSize);
    CamOsSpinLockIrqSave(&g_stVifWorkLock);
    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= MI_VIF_WORK_NUM_MAX || ptWorkPool->nWIdx < 0 || ptWorkPool->nWIdx >= MI_VIF_WORK_NUM_MAX)
    {
        CamOsSpinUnlockIrqRestore(&g_stVifWorkLock);
        CamOsMemRelease(pDataIn);
        return -1;
    }
    ptWorkPool->tWorks[ptWorkPool->nWIdx].fpCB      = fpCB;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pData     = pDataIn;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pDataSize = pDataSize;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].eStatus   = E_MI_VIF_THREAD_WORK_WAIT;
    if (++ptWorkPool->nWIdx >= MI_VIF_WORK_NUM_MAX)
    {
        ptWorkPool->nWIdx = 0;
    }
    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsSpinUnlockIrqRestore(&g_stVifWorkLock);
    CamOsTsemUp(&ptWorkPool->tTsem);
    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int MI_VIF_WORKPOOL_ThreadWqGet(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool, MI_VIF_WORKPOOL_ThreadWork_t *ptWork)
{
    if (ptWorkPool == NULL || ptWork == NULL)
    {
        return -1;
    }
    CamOsMutexLock(&ptWorkPool->tLock);
    CamOsSpinLockIrqSave(&g_stVifWorkLock);
    if (ptWorkPool->nRIdx < 0 || ptWorkPool->nRIdx >= MI_VIF_WORK_NUM_MAX || CamOsAtomicRead(&ptWorkPool->tNumWorks) == 0
        || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_MI_VIF_THREAD_WORK_INVALID)
    {
        CamOsSpinUnlockIrqRestore(&g_stVifWorkLock);
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }
    CamOsMemcpy(ptWork, &ptWorkPool->tWorks[ptWorkPool->nRIdx], sizeof(MI_VIF_WORKPOOL_ThreadWork_t));
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_MI_VIF_THREAD_WORK_INVALID;
    ptWorkPool->nRIdx++;
    if (ptWorkPool->nRIdx >= MI_VIF_WORK_NUM_MAX)
    {
        ptWorkPool->nRIdx = 0;
    }
    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);
    CamOsSpinUnlockIrqRestore(&g_stVifWorkLock);
    CamOsMutexUnlock(&ptWorkPool->tLock);
    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int MI_VIF_WORKPOOL_ThreadWqClean(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool)
{
    int                          bRet = 0;
    int                          i, s32WorkNum;
    MI_VIF_WORKPOOL_ThreadWork_t tWork;

    if (ptWorkPool == NULL)
    {
        return -1;
    }
    s32WorkNum = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (s32WorkNum <= 0)
    {
        return -1;
    }
    for (i = 0; i < s32WorkNum; i++)
    {
        if (MI_VIF_WORKPOOL_ThreadWqGet(ptWorkPool, &tWork) < 0)
        {
            break;
        }
        CamOsMemRelease(tWork.pData);
    }
    return bRet;
}

void *MI_VIF_WORKPOOL_ThreadWqProc(void *pArg)
{
    MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool = pArg;

    while (1)
    {
        MI_VIF_WORKPOOL_ThreadWork_t tWork;
        CamOsRet_e                   eRet = CAM_OS_OK;

        if (ptWorkPool->state == 1)
        {
            eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, MI_VIF_WORK_TIMEOUT_MS);
        }
        else
        {
            CamOsUsSleep(100);
        }
        if (eRet == CAM_OS_OK)
        {
            while (1)
            {
                if (MI_VIF_WORKPOOL_ThreadWqGet(ptWorkPool, &tWork) < 0)
                {
                    break;
                }
                tWork.fpCB(tWork.pData, tWork.pDataSize);
                CamOsMemRelease(tWork.pData);
            }
        }
        else if (eRet != CAM_OS_TIMEOUT)
        {
            CamOsPrintf("unknow flag:%d", eRet);
            break;
        }
        if (CamOsThreadShouldStop() == CAM_OS_OK)
        {
            break;
        }
    }
    return NULL;
}

void MI_VIF_WORKPOOL_ThreadWqInit(MI_VIF_WORKPOOL_ThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName)
{
    if (pWorkPool == NULL)
    {
        return;
    }
    if (CamOsMutexInit(&pWorkPool->tLock))
    {
        return;
    }
    CamOsSpinInit(&g_stVifWorkLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    CamOsTsemInit(&pWorkPool->tTsem, 0);
    CamOsMemset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    {
        CamOsThreadAttrb_t tAttr = {0};

        tAttr.nPriority = u8Priority;
        tAttr.szName    = (char *)szName;
        CamOsStrncpy(pWorkPool->szName, szName, CamOsStrlen(szName));
        pWorkPool->state = 1;
        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, MI_VIF_WORKPOOL_ThreadWqProc, pWorkPool);
    }
}

void MI_VIF_WORKPOOL_ThreadWqDeinit(MI_VIF_WORKPOOL_ThreadWqPool_t *pWorkPool)
{
    if (pWorkPool == NULL)
    {
        return;
    }
    MI_VIF_WORKPOOL_ThreadWqFlush();
    pWorkPool->state = 0;
    CamOsTsemUp(&pWorkPool->tTsem);
    CamOsThreadStop(pWorkPool->tThread);
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void MI_VIF_WORKPOOL_ThreadWqFlush(void)
{
    MI_VIF_WORKPOOL_ThreadWqPool_t *pWorkPool = &g_stVifWorkPool;

    MI_VIF_WORKPOOL_ThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsSpinLockIrqSave(&g_stVifWorkLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    CamOsMemset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    CamOsSpinUnlockIrqRestore(&g_stVifWorkLock);
    CamOsMutexUnlock(&pWorkPool->tLock);
}
