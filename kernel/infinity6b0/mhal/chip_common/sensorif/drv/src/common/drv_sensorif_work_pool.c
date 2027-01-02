#include "cam_os_wrapper.h"
#include "../../inc/drv_sensorif_work_pool.h"

int SensorIfThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData);
int SensorIfThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork);
int SensorIfThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool);
void *SensorIfThreadWqProc(void *pArg);
void SensorIfThreadWqInit(SensorIfThreadWqPool_t *pWorkPool);
void SensorIfThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool);
void SensorIfThreadWqFlush(void);

#define SENSORIF_THREAD_WORK_MAX 16

SensorIfThreadWqPool_t _g_tSensorIfThreadWqPool;

int SensorIfThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData)
{
    int iVar1;
    int iVar2;

    if (ptWorkPool == NULL || fpCB == (SensorIfThreadWorkCallback_fp)0x0)
        return -1;
    iVar1 = CamOsAtomicRead((&ptWorkPool->tNumWorks));
    if (iVar1 >= 0x10)
        return -1;
    iVar1 = ptWorkPool->nWIdx;
    iVar2 = iVar1 + 1;
    if (0xf < iVar2)
        iVar2 = 0;
    ptWorkPool->tWorks[iVar1].fpCB = fpCB;
    ptWorkPool->tWorks[iVar1].pData = pData;
    ptWorkPool->tWorks[iVar1].eStatus = eSensorIfThreadWork_Wait;
    ptWorkPool->nWIdx = iVar2;
    CamOsAtomicIncReturn((&ptWorkPool->tNumWorks));
    CamOsTcondSignal(&ptWorkPool->tTcond);
    return CamOsAtomicRead((&ptWorkPool->tNumWorks));
}

int SensorIfThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork)
{
    if (!ptWorkPool || !ptWork)
        return -1;
    CamOsMutexLock(&ptWorkPool->tLock);
    if (!CamOsAtomicRead(&ptWorkPool->tNumWorks) || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == eSensorIfThreadWork_Invalid)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }
    *ptWork = ptWorkPool->tWorks[ptWorkPool->nRIdx];
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = eSensorIfThreadWork_Invalid;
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
    int iVar1;
    SensorIfThreadWork_t tWork;

    do
    {
        iVar1 = CamOsTcondTimedWaitInterruptible(pArg + 0x38,5000);
        if (iVar1 == 0)
        {
            while (iVar1 = SensorIfThreadWqGet(pArg,&tWork), -1 < iVar1)
                (*tWork.fpCB)(tWork.pData);
        }
        else if (iVar1 != -4)
        {
            CamOsPrintf("\n[SensorIfThreadWq] Wait Unknown, CamOsTcondTimedWaitInterruptible() = %d", iVar1);
            return NULL;
        }
        iVar1 = CamOsThreadShouldStop();
    } while (iVar1 != 0);
    return NULL;
}

void SensorIfThreadWqInit(SensorIfThreadWqPool_t *pWorkPool)
{
    CamOsThreadAttrb_t tAttr;

    if ((pWorkPool != NULL) && (tAttr.nStackSize = CamOsMutexInit(&pWorkPool->tLock), tAttr.nStackSize == 0))
    {
        CamOsAtomicSet(&pWorkPool->tNumWorks,0);
        CamOsTcondInit(&pWorkPool->tTcond);
        memset(pWorkPool->tWorks,0,0xc0);
        tAttr.nPriority = 0x5f;
        tAttr.szName = "SensorIfThreadWq";
        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread,&tAttr,SensorIfThreadWqProc,pWorkPool);
    }
}

void SensorIfThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool)
{
    if (pWorkPool != NULL)
    {
        CamOsThreadStop(pWorkPool->tThread);
        CamOsTcondDeinit(&pWorkPool->tTcond);
        CamOsMutexDestroy(&pWorkPool->tLock);
        return;
    }
}

void SensorIfThreadWqFlush(void)
{
    SensorIfThreadWqClean(&_g_tSensorIfThreadWqPool);
    CamOsMutexLock(&_g_tSensorIfThreadWqPool.tLock);
    CamOsAtomicSet(&_g_tSensorIfThreadWqPool.tNumWorks,0);
    _g_tSensorIfThreadWqPool.nRIdx = 0;
    _g_tSensorIfThreadWqPool.nWIdx = 0;
    __memzero(_g_tSensorIfThreadWqPool.tWorks,0xc0);
    CamOsMutexUnlock(&_g_tSensorIfThreadWqPool.tLock);
}
