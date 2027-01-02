#include "cam_os_wrapper.h"
#include "../../inc/drv_isp_work_pool.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6e/inc/hal_mload.h"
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
    int iVar1;
    int iVar2;
    CamOsAtomic_t *pCVar3;

    if ((ptWorkPool != NULL) && (fpCB != (IspDriverThreadWorkCallback_fp)0x0))
    {
        pCVar3 = &ptWorkPool->tNumWorks;
        iVar1 = CamOsAtomicRead(pCVar3);
        if (iVar1 < 0x40)
        {
            iVar1 = ptWorkPool->nWIdx;
            iVar2 = iVar1 + 1;
            ptWorkPool->tWorks[iVar1].eStatus = eIspDriverThreadWork_Wait;
            ptWorkPool->tWorks[iVar1].fpCB = fpCB;
            ptWorkPool->tWorks[iVar1].pData = pData;
            ptWorkPool->tWorks[iVar1].pParam = pParam;
            if (iVar2 < 0x40)
            {
                ptWorkPool->nWIdx = iVar2;
            }
            else
            {
                ptWorkPool->nWIdx = (u32)(iVar2 < 0x40);
            }
            CamOsAtomicIncReturn(pCVar3);
            CamOsTcondSignal(&ptWorkPool->tTcond);
            iVar1 = CamOsAtomicRead(pCVar3);
            return iVar1;
        }
    }
    return -1;
}

int IspDriverThreadWqGet(IspDriverThreadWqPool_t *ptWorkPool, IspDriverThreadWork_t *ptWork)
{
    if (ptWorkPool == NULL || ptWork == NULL)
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
    int iVar1;
    IspDriverThreadWork_t tWork;

    do
    {
        iVar1 = CamOsTcondTimedWaitInterruptible((int)pArg + 0x38,5000);
        if (iVar1 == 0)
        {
            while (iVar1 = IspDriverThreadWqGet(pArg,&tWork), -1 < iVar1)
            {
                (*tWork.fpCB)(tWork.pData,tWork.pParam);
            }
        }
        else if (iVar1 != -4)
        {
            CamOsPrintf("\n[IspDriverThreadWq] Wait Unknown, CamOsTcondTimedWaitInterruptible() = %d", iVar1);
            return NULL;
        }
    } while (*(s8 *)((int)pArg + 0x48c) != 1);
    return NULL;
}

void IspDriverThreadWqInit(IspDriverThreadWqPool_t *pWorkPool)
{
    CamOsThreadAttrb_t tAttr;

    if (pWorkPool && CamOsMutexInit(&pWorkPool->tLock) == 0)
    {
        CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
        pWorkPool->bShouldStop = 0;
        CamOsTcondInit(&pWorkPool->tTcond);
        memset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
        tAttr.nPriority = 99;
        tAttr.nStackSize = 0;
        tAttr.szName = "IspDriverThreadWq";
        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, IspDriverThreadWqProc, pWorkPool);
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
    IspDriverThreadWqPool_t *pWorkPool = &_g_tIspDriverThreadWqPool;

    IspDriverThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    memset(pWorkPool->tWorks, 0, sizeof(pWorkPool->tWorks));
    CamOsMutexUnlock(&pWorkPool->tLock);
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
