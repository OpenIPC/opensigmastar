#include "cam_os_wrapper.h"
#include "../../inc/drv_isp_work_pool.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"

int IspDriverThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWorkCallback_fp fpCB, void *pData, void *pParam);
int IspDriverThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork);
int IspDriverThreadWqClean(IspDriverThreadWqPool_t *ptWorkPool);
void *IspDriverThreadWqProc(void *pArg);
void IspDriverThreadWqInit(IspDriverThreadWqPool_t *pWorkPool);
void IspDriverThreadWqDeinit(IspDriverThreadWqPool_t *pWorkPool);
void IspDriverThreadWqFlush(void);
int IspDriverThreadWqAddInISR(DrvIspCallback fpCB, void *pData, void *pParam);
void IspDriverEarlyInit(void);
void IspDriverFinalRelease(void);

#define ISP_DRIVER_THREAD_WQ_MAX 64

IspDriverThreadWqPool_t _g_tIspDriverThreadWqPool;

int IspDriverThreadWqAdd(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWorkCallback_fp fpCB, void *pData, void *pParam)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    CamOsAtomic_t *p0;

    if ((ptWorkPool != NULL) && (fpCB != (IspDriverThreadWorkCallback_fp)0x0))
    {
        p0 = &ptWorkPool->tNumWorks;
        uVar1 = CamOsAtomicRead(p0);
        if ((int)uVar1 < 0x40)
        {
            iVar3 = ptWorkPool->nWIdx;
            ptWorkPool->tWorks[iVar3].eStatus = eIspDriverThreadWork_Wait;
            iVar2 = iVar3 + 1;
            ptWorkPool->tWorks[iVar3].fpCB = fpCB;
            ptWorkPool->tWorks[iVar3].pData = pData;
            if (0x3f < iVar2)
            {
                iVar2 = 0;
            }
            ptWorkPool->tWorks[iVar3].pParam = pParam;
            ptWorkPool->nWIdx = iVar2;
            CamOsAtomicIncReturn(p0);
            CamOsTcondSignal(&ptWorkPool->tTcond);
            uVar1 = CamOsAtomicRead(p0);
            return uVar1;
        }
    }
    return -1;
}

int IspDriverThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork)
{
    u32 uVar1;
    IspDriverThreadWork_t *pIVar2;
    int iVar4;
    CamOsAtomic_t *p0;
    void **ppvVar3;

    if ((ptWorkPool != NULL) && (ptWork != NULL))
    {
        p0 = &ptWorkPool->tNumWorks;
        CamOsMutexLock(&ptWorkPool->tLock);
        uVar1 = CamOsAtomicRead(p0);
        if ((uVar1 != 0) && (iVar4 = ptWorkPool->nRIdx, ptWorkPool->tWorks[iVar4].eStatus != eIspDriverThreadWork_Invalid ))
        {
            pIVar2 = ptWorkPool->tWorks + iVar4;
            do
            {
                ppvVar3 = &pIVar2->pData;
                ptWork->fpCB = pIVar2->fpCB;
                pIVar2 = (IspDriverThreadWork_t *)ppvVar3;
                ptWork = (IspDriverThreadWork_t *)&ptWork->pData;
            } while ((IspDriverThreadWork_t *)ppvVar3 != ptWorkPool->tWorks + iVar4 + 1);
            iVar4 = ptWorkPool->nRIdx + 1;
            if (0x3f < iVar4)
            {
                iVar4 = 0;
            }
            ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = eIspDriverThreadWork_Invalid;
            ptWorkPool->nRIdx = iVar4;
            CamOsAtomicDecReturn(p0);
            CamOsMutexUnlock(&ptWorkPool->tLock);
            uVar1 = CamOsAtomicRead(p0);
            return uVar1;
        }
        CamOsMutexUnlock(&ptWorkPool->tLock);
    }
    return -1;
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
    u32 uVar1;
    int iVar2;
    IspDriverThreadWork_t tWork;

    do
    {
        uVar1 = CamOsTcondTimedWaitInterruptible((void *)((int)pArg + 0x38),5000);
        if (uVar1 == 0)
        {
            while (iVar2 = IspDriverThreadWqGet(pArg,&tWork), -1 < iVar2)
            {
                (*tWork.fpCB)(tWork.pData,tWork.pParam);
            }
        }
        else if (uVar1 != 0xfffffffc)
        {
            CamOsPrintf("\n[IspDriverThreadWq] Wait Unknown, CamOsTcondTimedWaitInterruptible() = %d", uVar1);
            return NULL;
        }
    } while (*(char *)((int)pArg + 0x48c) != 1);
    return NULL;
}

void IspDriverThreadWqInit(IspDriverThreadWqPool_t *pWorkPool)
{
    u32 uVar1;
    CamOsThreadAttrb_t tAttr;

    if ((pWorkPool != NULL) && (uVar1 = CamOsMutexInit(&pWorkPool->tLock), uVar1 == 0))
    {
        CamOsAtomicSet(&pWorkPool->tNumWorks,0);
        pWorkPool->bShouldStop = 0;
        CamOsTcondInit(&pWorkPool->tTcond);
        __memzero(pWorkPool->tWorks,0x400);
        memset(&tAttr,0,0xc);
        tAttr.nPriority = 99;
        tAttr.szName = "IspDriverThreadWq";
        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread,&tAttr,IspDriverThreadWqProc,pWorkPool);
    }
}

void IspDriverThreadWqDeinit(IspDriverThreadWqPool_t *pWorkPool)
{
    if (pWorkPool == NULL)
        return;

    pWorkPool->bShouldStop = 1;
    CamOsTcondSignal(&pWorkPool->tTcond);
    CamOsThreadStop(pWorkPool->tThread);
    pWorkPool->bShouldStop = 0;
    CamOsTcondDeinit(&pWorkPool->tTcond);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

void IspDriverThreadWqFlush(void)
{
    IspDriverThreadWqClean(&_g_tIspDriverThreadWqPool);
    CamOsMutexLock(&_g_tIspDriverThreadWqPool.tLock);
    CamOsAtomicSet(&_g_tIspDriverThreadWqPool.tNumWorks,0);
    _g_tIspDriverThreadWqPool.nRIdx = 0;
    _g_tIspDriverThreadWqPool.nWIdx = 0;
    __memzero(_g_tIspDriverThreadWqPool.tWorks,0x400);
    CamOsMutexUnlock(&_g_tIspDriverThreadWqPool.tLock);
}

int IspDriverThreadWqAddInISR(DrvIspCallback fpCB, void *pData, void *pParam)
{
    if (fpCB == NULL)
        return -1;

    return IspDriverThreadWqAdd(&_g_tIspDriverThreadWqPool, fpCB, pData, pParam);
}

void IspDriverEarlyInit(void)
{
    IspDriverThreadWqInit(&_g_tIspDriverThreadWqPool);
}

void IspDriverFinalRelease(void)
{
    IspDriverThreadWqDeinit(&_g_tIspDriverThreadWqPool);
}
