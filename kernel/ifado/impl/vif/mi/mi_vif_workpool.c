#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_local.h"
#include "mi_vif_workpool.h"

#define MI_VIF_WORK_NUM_MAX    16
#define MI_VIF_WORK_TIMEOUT_MS 2000

MI_VIF_ThreadWqPool_t g_stVifThreadWqPool;

int MI_VIF_WORK_ThreadWqAdd(MI_VIF_ThreadWqPool_t *ptWorkPool, MI_VIF_ThreadWorkCallback_fp fpCB, void *pData, int pDataSize)
{
    void *pBuf;
    int nWIdx;

    if (!ptWorkPool || !fpCB)
    {
        return -1;
    }

    pBuf = CamOsMemAlloc(pDataSize);
    if (!pBuf)
    {
        return -1;
    }
    CamOsMemcpy(pBuf, pData, pDataSize);
    CamOsMutexLock(&ptWorkPool->tLock);
    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= MI_VIF_WORK_NUM_MAX)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        CamOsMemRelease(pBuf);
        return -1;
    }
    nWIdx = ptWorkPool->nWIdx;
    ptWorkPool->tWorks[nWIdx].fpCB = fpCB;
    ptWorkPool->tWorks[nWIdx].pData = pBuf;
    ptWorkPool->tWorks[nWIdx].pDataSize = pDataSize;
    ptWorkPool->tWorks[nWIdx].eStatus = E_MI_VIF_THREAD_WORK_WAIT;
    ptWorkPool->nWIdx = nWIdx + 1 >= MI_VIF_WORK_NUM_MAX ? 0 : nWIdx + 1;
    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsMutexUnlock(&ptWorkPool->tLock);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int MI_VIF_WORK_ThreadWqGet(MI_VIF_ThreadWqPool_t *ptWorkPool, MI_VIF_ThreadWork_t *ptWork)
{
    int nRIdx;

    if (!ptWorkPool || !ptWork)
    {
        return -1;
    }

    CamOsMutexLock(&ptWorkPool->tLock);
    if (!CamOsAtomicRead(&ptWorkPool->tNumWorks) || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_MI_VIF_THREAD_WORK_INVALID)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }
    CamOsMemcpy(ptWork, &ptWorkPool->tWorks[ptWorkPool->nRIdx], sizeof(*ptWork));
    nRIdx = ptWorkPool->nRIdx;
    ptWorkPool->tWorks[nRIdx].eStatus = E_MI_VIF_THREAD_WORK_INVALID;
    ptWorkPool->nRIdx = nRIdx + 1 >= MI_VIF_WORK_NUM_MAX ? 0 : nRIdx + 1;
    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);
    CamOsMutexUnlock(&ptWorkPool->tLock);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

void *MI_VIF_WORK_ThreadWqProc(void *pArg)
{
    MI_VIF_ThreadWqPool_t *ptWorkPool = pArg;
    MI_VIF_ThreadWork_t stWork;
    CamOsRet_e eRet;

    do
    {
        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, MI_VIF_WORK_TIMEOUT_MS);
        if (eRet == CAM_OS_OK)
        {
            while (MI_VIF_WORK_ThreadWqGet(ptWorkPool, &stWork) >= 0)
            {
                stWork.fpCB(stWork.pData, stWork.pDataSize);
                CamOsMemRelease(stWork.pData);
            }
        }
        else if (eRet != CAM_OS_TIMEOUT)
        {
            break;
        }
    } while (CamOsThreadShouldStop());

    return NULL;
}

int MI_VIF_WORK_ThreadWqClean(MI_VIF_ThreadWqPool_t *ptWorkPool)
{
    MI_VIF_ThreadWork_t stWork;
    int nWorks;
    int i;

    if (!ptWorkPool)
    {
        return -1;
    }
    nWorks = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (nWorks <= 0)
    {
        return -1;
    }
    for (i = 0; i < nWorks; i++)
    {
        if (MI_VIF_WORK_ThreadWqGet(ptWorkPool, &stWork) < 0)
        {
            break;
        }
        CamOsMemRelease(stWork.pData);
    }

    return 0;
}

void MI_VIF_WORK_ThreadWqInit(MI_VIF_ThreadWqPool_t *pWorkPool, u8 u8Priority, char *szName)
{
    CamOsThreadAttrb_t stAttr;

    if (!pWorkPool)
    {
        return;
    }
    if (CamOsMutexInit(&pWorkPool->tLock))
    {
        return;
    }

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    CamOsTsemInit(&pWorkPool->tTsem, 0);
    CamOsMemset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    memset(&stAttr, 0, sizeof(stAttr));
    stAttr.nPriority = u8Priority;
    stAttr.szName = szName;
    CamOsSnprintf(pWorkPool->szName, sizeof(pWorkPool->szName), "%s", szName);
    if (CamOsThreadCreate(&pWorkPool->tThread, &stAttr, MI_VIF_WORK_ThreadWqProc, pWorkPool))
    {
        pWorkPool->tThread = NULL;
    }
}

void MI_VIF_WORK_ThreadWqDeinit(MI_VIF_ThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
    {
        return;
    }

    if (pWorkPool->tThread)
    {
        CamOsThreadStop(pWorkPool->tThread);
        pWorkPool->tThread = NULL;
    }
    MI_VIF_WORK_ThreadWqClean(pWorkPool);
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void MI_VIF_WORK_ThreadWqFlush(void)
{
    MI_VIF_WORK_ThreadWqClean(&g_stVifThreadWqPool);
    CamOsMutexLock(&g_stVifThreadWqPool.tLock);
    CamOsAtomicSet(&g_stVifThreadWqPool.tNumWorks, 0);
    g_stVifThreadWqPool.nWIdx = 0;
    g_stVifThreadWqPool.nRIdx = 0;
    CamOsMemset(g_stVifThreadWqPool.tWorks, 0, sizeof(g_stVifThreadWqPool.tWorks));
    CamOsMutexUnlock(&g_stVifThreadWqPool.tLock);
}
