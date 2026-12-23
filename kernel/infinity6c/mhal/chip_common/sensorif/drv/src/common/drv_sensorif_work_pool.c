#include "cam_os_wrapper.h"
#include "../../inc/drv_sensorif_work_pool.h"

#define SENSORIF_THREAD_WORK_MAX 16

int SensorIfThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork);
int SensorIfThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool);
void *SensorIfThreadWqProc(void *pArg);
void SensorIfThreadWqFlush(void);

SensorIfThreadWqPool_t g_stSensorIfThreadWqPool;

int SensorIfThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData)
{
    SensorIfThreadWork_t *ptWork;
    int nWIdx;

    if (!ptWorkPool || !fpCB)
        return -1;

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= SENSORIF_THREAD_WORK_MAX)
        return -1;

    ptWork = &ptWorkPool->tWorks[ptWorkPool->nWIdx];
    nWIdx = ptWorkPool->nWIdx;
    ptWork->fpCB = fpCB;
    ptWork->pData = pData;
    ptWork->eStatus = E_SENSORIF_THREAD_WORK_WAIT;

    ptWorkPool->nWIdx = (nWIdx + 1 >= SENSORIF_THREAD_WORK_MAX) ? 0 : nWIdx + 1;

    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int SensorIfThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork)
{
    if (!ptWorkPool || !ptWork)
        return -1;

    CamOsMutexLock(&ptWorkPool->tLock);

    if (!CamOsAtomicRead(&ptWorkPool->tNumWorks) || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_SENSORIF_THREAD_WORK_INVALID)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }

    *ptWork = ptWorkPool->tWorks[ptWorkPool->nRIdx];
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_SENSORIF_THREAD_WORK_INVALID;

    ptWorkPool->nRIdx = (ptWorkPool->nRIdx + 1 >= SENSORIF_THREAD_WORK_MAX) ? 0 : ptWorkPool->nRIdx + 1;

    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);

    CamOsMutexUnlock(&ptWorkPool->tLock);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int SensorIfThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool)
{
    int bRet;
    int i;
    int s32WorkNum;
    SensorIfThreadWork_t tWork;

    if (!ptWorkPool)
        return -1;

    s32WorkNum = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (s32WorkNum <= 0)
        return -1;

    for (i = 0; i < s32WorkNum; i++)
    {
        bRet = SensorIfThreadWqGet(ptWorkPool, &tWork);
        if (bRet < 0)
            break;
    }

    return 0;
}

void *SensorIfThreadWqProc(void *pArg)
{
    SensorIfThreadWqPool_t *ptWorkPool = (SensorIfThreadWqPool_t *)pArg;
    SensorIfThreadWork_t tWork;
    CamOsRet_e eRet;

    while (1)
    {
        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, 5000);

        if (eRet == CAM_OS_OK)
        {
            while (SensorIfThreadWqGet(ptWorkPool, &tWork) >= 0)
            {
                tWork.fpCB(tWork.pData);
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

void SensorIfThreadWqInit(SensorIfThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName)
{
    if (!pWorkPool)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);

    CamOsTsemInit(&pWorkPool->tTsem, 0);

    memset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));

    CamOsThreadAttrb_t tAttr = {0};

    tAttr.nPriority = u8Priority;
    tAttr.szName = (char *)szName;
    strcpy(pWorkPool->szName, szName);
    CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, SensorIfThreadWqProc, pWorkPool);
}

void SensorIfThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    CamOsThreadStop(pWorkPool->tThread);
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void SensorIfThreadWqFlush(void)
{
    SensorIfThreadWqPool_t *pWorkPool = &g_stSensorIfThreadWqPool;

    SensorIfThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    memset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    CamOsMutexUnlock(&pWorkPool->tLock);
}
