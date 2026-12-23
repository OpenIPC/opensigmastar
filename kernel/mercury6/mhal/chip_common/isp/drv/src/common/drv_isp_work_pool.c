#include "cam_os_wrapper.h"
#include "../../inc/drv_isp_work_pool.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"

int IspDriverThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWorkCallback_fp fpCB, void *pData, void *pParam);
int IspDriverThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork);
int IspDriverThreadWqClean(IspDriverThreadWqPool_t *ptWorkPool);
void *IspDriverThreadWqProc(void *pArg);
inline void IspDriverThreadWqInit(IspDriverThreadWqPool_t *pWorkPool);
inline void IspDriverThreadWqDeinit(IspDriverThreadWqPool_t *pWorkPool);
void IspDriverThreadWqFlush(void);
int IspDriverThreadWqAddInISR(DrvIspCallback fpCB, void *pData, void *pParam);
int IspDriverThreadWqStatusNumWorks(void);
int IspDriverThreadWqStatusWorkCounter(void);
int IspDriverThreadWqStatusFuncCounter(void);
int IspDriverThreadWqStatusTimeoutCounter(void);
void IspDriverEarlyInit(void);
void IspDriverFinalRelease(void);

#define ISP_DRIVER_THREAD_WQ_MAX 256

IspDriverThreadWqPool_t _g_tIspDriverThreadWqPool;

int IspDriverThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWorkCallback_fp fpCB, void *pData, void *pParam)
{
    if (ptWorkPool == NULL || fpCB == NULL || ptWorkPool->tWorks == NULL)
        return -1;

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= ISP_DRIVER_THREAD_WQ_MAX)
        return -1;

    ptWorkPool->tWorks[ptWorkPool->nWIdx].fpCB = fpCB;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pData = pData;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pParam = pParam;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].eStatus = eIspDriverThreadWork_Wait;
    ptWorkPool->nWIdx++;
    if (ptWorkPool->nWIdx >= ISP_DRIVER_THREAD_WQ_MAX)
        ptWorkPool->nWIdx = 0;
    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int IspDriverThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork)
{
    if (ptWorkPool == NULL || ptWork == NULL || ptWorkPool->tWorks == NULL)
        return -1;

    CamOsMutexLock(&ptWorkPool->tLock);
    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) == 0
        || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == eIspDriverThreadWork_Invalid)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }

    *ptWork = ptWorkPool->tWorks[ptWorkPool->nRIdx];
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = eIspDriverThreadWork_Invalid;
    ptWorkPool->nRIdx++;
    if (ptWorkPool->nRIdx >= ISP_DRIVER_THREAD_WQ_MAX)
        ptWorkPool->nRIdx = 0;
    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);
    CamOsMutexUnlock(&ptWorkPool->tLock);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int IspDriverThreadWqClean(IspDriverThreadWqPool_t *ptWorkPool)
{
    int bRet;
    int i;
    int s32WorkNum;
    IspDriverThreadWork_t tWork;

    if (ptWorkPool == NULL)
        return -1;

    s32WorkNum = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (s32WorkNum <= 0)
        return -1;

    for (i = 0; i < s32WorkNum; i++)
    {
        bRet = IspDriverThreadWqGet(ptWorkPool, &tWork);
        if (bRet < 0)
            break;
    }
    return 0;
}

void *IspDriverThreadWqProc(void *pArg)
{
    IspDriverThreadWqPool_t *ptWorkPool = (IspDriverThreadWqPool_t *)pArg;
    IspDriverThreadWork_t tWork;
    CamOsRet_e eRet;

    do
    {
        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, 5000);
        if (eRet == CAM_OS_OK)
        {
            ptWorkPool->nThreadWorkCounter++;
            while (IspDriverThreadWqGet(ptWorkPool, &tWork) >= 0)
            {
                ptWorkPool->nThreadFuncCounter++;
                tWork.fpCB(tWork.pData, tWork.pParam);
            }
        }
        else if (eRet == CAM_OS_TIMEOUT)
        {
            ptWorkPool->nThreadTimeoutCounter++;
        }
        else
        {
            CamOsPrintf("\n[IspDriverThreadWq] Wait Unknown, CamOsTsemTimedDown() = %d", eRet);
            break;
        }
    } while (ptWorkPool->bShouldStop != 1);

    CamOsPrintf("\n---[%s]--- Terminal !!! by ShouldStop=%d\n", __FUNCTION__, ptWorkPool->bShouldStop);
    while (CamOsThreadShouldStop() != CAM_OS_OK)
        CamOsMsSleep(1);
    return NULL;
}

inline void IspDriverThreadWqInit(IspDriverThreadWqPool_t *pWorkPool)
{
    CamOsThreadAttrb_t tAttr;

    if (pWorkPool == NULL)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->bShouldStop = 0;
    CamOsTsemInit(&pWorkPool->tTsem, 0);

    pWorkPool->tWorks = CamOsMemAlloc(sizeof(IspDriverThreadWqPool_t) * ISP_DRIVER_THREAD_WQ_MAX);
    if (pWorkPool->tWorks)
        memset(pWorkPool->tWorks, 0, sizeof(IspDriverThreadWqPool_t) * ISP_DRIVER_THREAD_WQ_MAX);
    else
        CamOsPrintf("\n[%s] tWorks Alloc FAIL ======------", __FUNCTION__);

    memset(&tAttr, 0, sizeof(CamOsThreadAttrb_t));
    tAttr.nPriority = 99;
    tAttr.nStackSize = 0;
    tAttr.szName = "IspDriverThreadWq";
    CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, IspDriverThreadWqProc, pWorkPool);
}

inline void IspDriverThreadWqDeinit(IspDriverThreadWqPool_t *pWorkPool)
{
    if (pWorkPool == NULL)
        return;

    pWorkPool->bShouldStop = 1;
    CamOsTsemUp(&pWorkPool->tTsem);
    CamOsMsSleep(5);
    CamOsThreadStop((CamOsThread)pWorkPool->tThread);
    pWorkPool->bShouldStop = 0;

    if (pWorkPool->tWorks)
    {
        CamOsMemRelease(pWorkPool->tWorks);
        pWorkPool->tWorks = NULL;
    }
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void IspDriverThreadWqFlush(void)
{
    IspDriverThreadWqPool_t *pWorkPool = &_g_tIspDriverThreadWqPool;

    IspDriverThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    if (pWorkPool->tWorks)
        memset(pWorkPool->tWorks, 0, sizeof(IspDriverThreadWqPool_t) * ISP_DRIVER_THREAD_WQ_MAX);
    CamOsMutexUnlock(&pWorkPool->tLock);
}
EXPORT_SYMBOL(IspDriverThreadWqFlush);

int IspDriverThreadWqAddInISR(DrvIspCallback fpCB, void *pData, void *pParam)
{
    if (fpCB == NULL)
        return -1;

    return IspDriverThreadWqAdd(&_g_tIspDriverThreadWqPool, fpCB, pData, pParam);
}

int IspDriverThreadWqStatusNumWorks(void)
{
    return CamOsAtomicRead(&_g_tIspDriverThreadWqPool.tNumWorks);
}
EXPORT_SYMBOL(IspDriverThreadWqStatusNumWorks);

int IspDriverThreadWqStatusWorkCounter(void)
{
    return _g_tIspDriverThreadWqPool.nThreadWorkCounter;
}
EXPORT_SYMBOL(IspDriverThreadWqStatusWorkCounter);

int IspDriverThreadWqStatusFuncCounter(void)
{
    return _g_tIspDriverThreadWqPool.nThreadFuncCounter;
}
EXPORT_SYMBOL(IspDriverThreadWqStatusFuncCounter);

int IspDriverThreadWqStatusTimeoutCounter(void)
{
    return _g_tIspDriverThreadWqPool.nThreadTimeoutCounter;
}
EXPORT_SYMBOL(IspDriverThreadWqStatusTimeoutCounter);

void IspDriverEarlyInit(void)
{
    IspDriverThreadWqInit(&_g_tIspDriverThreadWqPool);
}
EXPORT_SYMBOL(IspDriverEarlyInit);

void IspDriverFinalRelease(void)
{
    IspDriverThreadWqDeinit(&_g_tIspDriverThreadWqPool);
}
EXPORT_SYMBOL(IspDriverFinalRelease);
