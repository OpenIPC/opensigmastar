#include "cam_os_wrapper.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../ifado/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "../drv_isp.h"
#include "../drv_isp_work_pool.h"
#include "../isplog.h"

#define ISP_DRIVER_DEV_MAX 1
#define ISP_DRIVER_THREAD_WQ_MAX 256

static IspDriverThreadWqPool_t g_stIspDriverThreadWqPool[ISP_DRIVER_DEV_MAX];

int DRV_ISP_WORK_ThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, ISP_DRIVER_THREAD_WORK_CALLBACK_FP fpCB, void *pData, void *pParam);
int DRV_ISP_WORK_ThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork);
void *DRV_ISP_WORK_ThreadWqProc(void *pArg);
int DRV_ISP_WORK_ThreadWqClean(IspDriverThreadWqPool_t *ptWorkPool);
void DRV_ISP_WORK_ThreadWqInit(u32 nDevId, IspDriverThreadWqPool_t *pWorkPool);
void DRV_ISP_WORK_ThreadWqDeinit(u32 nDevId, IspDriverThreadWqPool_t *pWorkPool);
void DRV_ISP_WORK_ThreadWqFlush(u32 nDevId);
int DRV_ISP_WORK_ThreadWqAddInIsr(u32 nDevId, DrvIspCallback fpCB, void *pData, void *pParam);
int DRV_ISP_WORK_ThreadWqStatusNumWorks(u32 nDevId);
int DRV_ISP_WORK_ThreadWqStatusWorkCounter(u32 nDevId);
int DRV_ISP_WORK_ThreadWqStatusFuncCounter(u32 nDevId);
int DRV_ISP_WORK_ThreadWqStatusTimeoutCounter(u32 nDevId);
void DRV_ISP_WORK_EarlyInit(u32 nDevId);
void DRV_ISP_WORK_FinalRelease(u32 nDevId);

int DRV_ISP_WORK_ThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, ISP_DRIVER_THREAD_WORK_CALLBACK_FP fpCB, void *pData, void *pParam)
{
    if (ptWorkPool == NULL || fpCB == NULL || ptWorkPool->tWorks == NULL)
        return -1;

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= ISP_DRIVER_THREAD_WQ_MAX)
        return -1;

    ptWorkPool->tWorks[ptWorkPool->nWIdx].fpCB = fpCB;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pData = pData;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pParam = pParam;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].eStatus = E_ISP_DRIVER_THREAD_WORK_WAIT;
    ptWorkPool->nWIdx++;
    if (ptWorkPool->nWIdx >= ISP_DRIVER_THREAD_WQ_MAX)
        ptWorkPool->nWIdx = 0;
    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int DRV_ISP_WORK_ThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork)
{
    if (ptWorkPool == NULL || ptWork == NULL || ptWorkPool->tWorks == NULL)
        return -1;

    CamOsMutexLock(&ptWorkPool->tLock);
    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) == 0
        || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_ISP_DRIVER_THREAD_WORK_INVALID)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }

    CamOsMemcpy(ptWork, &ptWorkPool->tWorks[ptWorkPool->nRIdx], sizeof(IspDriverThreadWork_t));
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_ISP_DRIVER_THREAD_WORK_INVALID;
    ptWorkPool->nRIdx++;
    if (ptWorkPool->nRIdx >= ISP_DRIVER_THREAD_WQ_MAX)
        ptWorkPool->nRIdx = 0;
    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);
    CamOsMutexUnlock(&ptWorkPool->tLock);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

void *DRV_ISP_WORK_ThreadWqProc(void *pArg)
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
            while (DRV_ISP_WORK_ThreadWqGet(ptWorkPool, &tWork) >= 0)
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
            ISPMID_ERR("\n[IspDriverThreadWq] Wait Unknown, CamOsTsemTimedDown() = %d", eRet);
            break;
        }
    } while (ptWorkPool->bShouldStop != 1);

    ISPMID_ERR("---[%s]--- Terminal !!! by ShouldStop=%d\n", __FUNCTION__, ptWorkPool->bShouldStop);
    return NULL;
}

int DRV_ISP_WORK_ThreadWqClean(IspDriverThreadWqPool_t *ptWorkPool)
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
        bRet = DRV_ISP_WORK_ThreadWqGet(ptWorkPool, &tWork);
        if (bRet < 0)
            break;
    }
    return 0;
}

void DRV_ISP_WORK_ThreadWqInit(u32 nDevId, IspDriverThreadWqPool_t *pWorkPool)
{
    CamOsThreadAttrb_t tAttr;

    if (pWorkPool == NULL || nDevId >= ISP_DRIVER_DEV_MAX)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->bShouldStop = 0;
    CamOsTsemInit(&pWorkPool->tTsem, 0);

    pWorkPool->tWorks = CamOsMemAlloc(sizeof(IspDriverThreadWork_t) * ISP_DRIVER_THREAD_WQ_MAX);
    if (pWorkPool->tWorks)
        CamOsMemset(pWorkPool->tWorks, 0, sizeof(IspDriverThreadWork_t) * ISP_DRIVER_THREAD_WQ_MAX);
    else
        ISPMID_ERR("\n[%s] tWorks Alloc FAIL ======------", __FUNCTION__);

    CamOsMemset(&tAttr, 0, sizeof(CamOsThreadAttrb_t));
    tAttr.nPriority = 99;
    tAttr.nStackSize = 0;
    tAttr.szName = "IspDriverThreadWq";
    CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, DRV_ISP_WORK_ThreadWqProc, pWorkPool);
}

void DRV_ISP_WORK_ThreadWqDeinit(u32 nDevId, IspDriverThreadWqPool_t *pWorkPool)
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

void DRV_ISP_WORK_ThreadWqFlush(u32 nDevId)
{
    IspDriverThreadWqPool_t *pWorkPool = &g_stIspDriverThreadWqPool[nDevId];

    DRV_ISP_WORK_ThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    if (pWorkPool->tWorks)
        CamOsMemset(pWorkPool->tWorks, 0, sizeof(IspDriverThreadWork_t) * ISP_DRIVER_THREAD_WQ_MAX);
    CamOsMutexUnlock(&pWorkPool->tLock);
}

int DRV_ISP_WORK_ThreadWqAddInIsr(u32 nDevId, DrvIspCallback fpCB, void *pData, void *pParam)
{
    if (fpCB == NULL || nDevId >= ISP_DRIVER_DEV_MAX)
        return -1;

    return DRV_ISP_WORK_ThreadWqAdd(&g_stIspDriverThreadWqPool[nDevId], fpCB, pData, pParam);
}

int DRV_ISP_WORK_ThreadWqStatusNumWorks(u32 nDevId)
{
    return CamOsAtomicRead(&g_stIspDriverThreadWqPool[nDevId].tNumWorks);
}

int DRV_ISP_WORK_ThreadWqStatusWorkCounter(u32 nDevId)
{
    return g_stIspDriverThreadWqPool[nDevId].nThreadWorkCounter;
}

int DRV_ISP_WORK_ThreadWqStatusFuncCounter(u32 nDevId)
{
    return g_stIspDriverThreadWqPool[nDevId].nThreadFuncCounter;
}

int DRV_ISP_WORK_ThreadWqStatusTimeoutCounter(u32 nDevId)
{
    return g_stIspDriverThreadWqPool[nDevId].nThreadTimeoutCounter;
}

void DRV_ISP_WORK_FinalRelease(u32 nDevId)
{
    DRV_ISP_WORK_ThreadWqDeinit(nDevId, &g_stIspDriverThreadWqPool[nDevId]);
}

void DRV_ISP_WORK_EarlyInit(u32 nDevId)
{
    ISPMID_DBG("[%s] ==================== >>>>>>>>>>\n", __FUNCTION__);
    DRV_ISP_WORK_ThreadWqInit(nDevId, &g_stIspDriverThreadWqPool[nDevId]);
}
