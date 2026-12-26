#include "cam_os_wrapper.h"
#include "../../../inc/sensorif/drv_sensorif_work_pool.h"

#define SENSORIF_THREAD_WORK_MAX 16

int DRV_SENSORIF_WORK_ThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork);
int DRV_SENSORIF_WORK_ThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool);
void *DRV_SENSORIF_WORK_ThreadWqProc(void *pArg);
void DRV_SENSORIF_WORK_ThreadWqFlush(void);

SensorIfThreadWqPool_t g_stSensorIfThreadWqPool;

int DRV_SENSORIF_WORK_ThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData, u32 pDataSize)
{
    void *pWorkData;

    if (!ptWorkPool || !fpCB)
        return -1;

    pWorkData = CamOsMemAllocAtomic(pDataSize);
    if (!pWorkData)
        return -1;

    CamOsMemcpy(pWorkData, pData, pDataSize);

    CamOsSpinLockIrqSave(&ptWorkPool->tAddLock);

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= SENSORIF_THREAD_WORK_MAX)
    {
        CamOsSpinUnlockIrqRestore(&ptWorkPool->tAddLock);
        CamOsMemRelease(pWorkData);
        return -1;
    }

    ptWorkPool->tWorks[ptWorkPool->nWIdx].fpCB = fpCB;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pData = pWorkData;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].eStatus = E_SENSORIF_THREAD_WORK_WAIT;

    ptWorkPool->nWIdx++;
    if (ptWorkPool->nWIdx >= SENSORIF_THREAD_WORK_MAX)
        ptWorkPool->nWIdx = 0;

    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsSpinUnlockIrqRestore(&ptWorkPool->tAddLock);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int DRV_SENSORIF_WORK_ThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork)
{
    if (!ptWorkPool || !ptWork)
        return -1;

    CamOsMutexLock(&ptWorkPool->tLock);

    if (!CamOsAtomicRead(&ptWorkPool->tNumWorks) || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_SENSORIF_THREAD_WORK_INVALID)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }

    CamOsMemcpy(ptWork, &ptWorkPool->tWorks[ptWorkPool->nRIdx], sizeof(SensorIfThreadWork_t));
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_SENSORIF_THREAD_WORK_INVALID;

    ptWorkPool->nRIdx++;
    if (ptWorkPool->nRIdx >= SENSORIF_THREAD_WORK_MAX)
        ptWorkPool->nRIdx = 0;

    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);

    CamOsMutexUnlock(&ptWorkPool->tLock);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int DRV_SENSORIF_WORK_ThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool)
{
    int bRet;
    int i, s32WorkNum;
    SensorIfThreadWork_t tWork;

    if (!ptWorkPool)
        return -1;

    s32WorkNum = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (s32WorkNum <= 0)
        return -1;

    for (i = 0; i < s32WorkNum; i++)
    {
        bRet = DRV_SENSORIF_WORK_ThreadWqGet(ptWorkPool, &tWork);
        if (bRet < 0)
            break;
        CamOsMemRelease(tWork.pData);
    }

    return 0;
}

void *DRV_SENSORIF_WORK_ThreadWqProc(void *pArg)
{
    SensorIfThreadWqPool_t *ptWorkPool = (SensorIfThreadWqPool_t *)pArg;

    while (1)
    {
        SensorIfThreadWork_t tWork;
        CamOsRet_e eRet;

        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, 5000);

        if (eRet == CAM_OS_OK)
        {
            while (DRV_SENSORIF_WORK_ThreadWqGet(ptWorkPool, &tWork) >= 0)
            {
                tWork.fpCB(tWork.pData);
                CamOsMemRelease(tWork.pData);
            }
        }
        else if (eRet != CAM_OS_TIMEOUT)
        {
            break;
        }

        if (CamOsThreadShouldStop() == CAM_OS_OK)
            break;
    }

    return NULL;
}

void DRV_SENSORIF_WORK_ThreadWqInit(SensorIfThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName)
{
    if (!pWorkPool)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsSpinInit(&pWorkPool->tAddLock);

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;

    CamOsTsemInit(&pWorkPool->tTsem, 0);

    CamOsMemset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));

    {
        CamOsThreadAttrb_t tAttr = {0};

        tAttr.nPriority = u8Priority;
        tAttr.szName = (char *)szName;
        CamOsStrncpy(pWorkPool->szName, szName, sizeof(pWorkPool->szName) - 1);
        if (CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, DRV_SENSORIF_WORK_ThreadWqProc, pWorkPool) != CAM_OS_OK)
            pWorkPool->tThread = NULL;
    }
}

void DRV_SENSORIF_WORK_ThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    if (pWorkPool->tThread)
        CamOsThreadStop(pWorkPool->tThread);
    pWorkPool->tThread = NULL;
    DRV_SENSORIF_WORK_ThreadWqClean(pWorkPool);
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsSpinDeinit(&pWorkPool->tAddLock);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void DRV_SENSORIF_WORK_ThreadWqFlush(void)
{
    static SensorIfThreadWqPool_t *pWorkPool = &g_stSensorIfThreadWqPool;

    DRV_SENSORIF_WORK_ThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    CamOsMemset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    CamOsMutexUnlock(&pWorkPool->tLock);
}
