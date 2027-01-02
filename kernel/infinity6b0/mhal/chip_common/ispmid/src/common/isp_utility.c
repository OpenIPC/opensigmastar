#include "cam_os_wrapper.h"
#include "../../inc/isp_utility.h"

#define ISPMID_THREAD_WQ_MAX_WORKS  256
#define ISPMID_WORK_QUEUE_NUM       32

typedef struct
{
    CamOsAtomic_t tNumElmsWaiting;
    int nWIdx;
    int nRIdx;
    int nElmUnitSize;
    int nMaxElms;
    unsigned char *pElms;
} IspFrameCtxtRingBuf_t;

typedef struct
{
    unsigned int nStatus;
    unsigned int nPhysAddr;
    unsigned int nVirtAddr;
    unsigned int nMiuAddr;
} BufPoolElm_t;

typedef struct
{
    unsigned int nNumBuf;
    unsigned int nBufSize;
    unsigned int nCurrentIndex;
    unsigned int nNumUsed;
    unsigned int nMaxUsed;
    BufPoolElm_t pBuf[];
} BufPool_t;

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData);
int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData);
RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);
void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);
void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);
BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, unsigned int PhysBase, unsigned int VirtBase, unsigned int MiuBase);
void BufPoolRelease(BufPoolHandle Handle);
BufHandle BufPoolGet(BufPoolHandle Handle);
int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);
unsigned int BufPoolGetElmSize(BufPoolHandle Handle);
unsigned int BufPoolGetNumUsed(BufPoolHandle Handle);
unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle);
unsigned int BufGetVirtAddr(BufHandle hBuf);
unsigned int BufGetPhysAddr(BufHandle hBuf);
unsigned int BufGetMiuAddr(BufHandle hBuf);
int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam);
int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork);
int IspMidThreadWqClean(IspMidThreadWqPool_t *ptWorkPool);
void *IspMidThreadWqProc(void *pArg);
void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool);
void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool);
void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool);
IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, unsigned int u32ForceRun);
IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkParamType_e ParamType, unsigned int u32ForceRun);

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData)
{
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)Handle;

    if (!ptRingBuf)
        return -1;

    if (CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting) >= ptRingBuf->nMaxElms)
        return -1;

    memcpy(ptRingBuf->pElms + ptRingBuf->nWIdx * ptRingBuf->nElmUnitSize, pData, ptRingBuf->nElmUnitSize);
    ptRingBuf->nWIdx++;
    if (ptRingBuf->nWIdx >= ptRingBuf->nMaxElms)
        ptRingBuf->nWIdx = 0;
    CamOsAtomicIncReturn(&ptRingBuf->tNumElmsWaiting);

    return CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting);
}

int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData)
{
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)pHandle;

    if (!ptRingBuf)
        return -1;

    if (CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting) == 0)
        return -1;

    memcpy(pData, ptRingBuf->pElms + ptRingBuf->nRIdx * ptRingBuf->nElmUnitSize, ptRingBuf->nElmUnitSize);
    ptRingBuf->nRIdx++;
    if (ptRingBuf->nRIdx >= ptRingBuf->nMaxElms)
        ptRingBuf->nRIdx = 0;
    CamOsAtomicDecReturn(&ptRingBuf->tNumElmsWaiting);

    return CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting);
}

RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms)
{
    IspFrameCtxtRingBuf_t *ptRingBuf;

    ptRingBuf = CamOsMemAlloc(sizeof(IspFrameCtxtRingBuf_t));
    if (ptRingBuf)
    {
        ptRingBuf->pElms = CamOsMemCalloc(nElmUnitSize, nNumElms);
        if (ptRingBuf->pElms)
        {
            ptRingBuf->nElmUnitSize = nElmUnitSize;
            ptRingBuf->nMaxElms = nNumElms;
            ptRingBuf->nWIdx = 0;
            ptRingBuf->nRIdx = 0;
            CamOsAtomicSet(&ptRingBuf->tNumElmsWaiting, 0);
            return (RingBufHandle)ptRingBuf;
        }
        CamOsMemRelease(ptRingBuf);
        return NULL;
    }
    return NULL;
}

void IspFrameCtxtRingBufRelease(RingBufHandle pHandle)
{
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)pHandle;

    if (!ptRingBuf)
        return;

    if (ptRingBuf->pElms)
    {
        CamOsMemRelease(ptRingBuf->pElms);
        ptRingBuf->pElms = NULL;
    }
    CamOsMemRelease(ptRingBuf);
}

void IspFrameCtxtRingBufFlush(RingBufHandle pHandle)
{
    if ((pHandle != (RingBufHandle)0x0) && (*(int *)((int)pHandle + 0x14) != 0))
    {
        *(u32 *)((int)pHandle + 8) = 0;
        *(u32 *)((int)pHandle + 4) = 0;
        CamOsAtomicSet(pHandle,0);
        return;
    }
}

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, unsigned int PhysBase, unsigned int VirtBase, unsigned int MiuBase)
{
    u32 *p0;
    int iVar1;
    u32 uVar2;
    u32 *puVar3;
    int iVar4;

    uVar2 = nNumBuf * 0x10 + 0x14;
    p0 = CamOsMemAlloc(uVar2);
    iVar4 = VirtBase - PhysBase;
    __memzero(p0,uVar2);
    iVar1 = MiuBase - PhysBase;
    *p0 = nNumBuf;
    p0[1] = nBufSize;
    p0[2] = 0;
    p0[3] = 0;
    p0[4] = 0;
    puVar3 = p0 + 6;
    for (uVar2 = 0; uVar2 != nNumBuf; uVar2 = uVar2 + 1)
    {
        *puVar3 = PhysBase;
        puVar3[1] = iVar4 + PhysBase;
        puVar3[-1] = 0;
        puVar3[2] = iVar1 + PhysBase;
        PhysBase = PhysBase + nBufSize;
        puVar3 = puVar3 + 4;
    }
    return p0;
}

void BufPoolRelease(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;

    CamOsMemRelease(ptBufPool);
}

BufHandle BufPoolGet(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;
    unsigned int n;
    unsigned int index;

    for (n = ptBufPool->nCurrentIndex; n < ptBufPool->nCurrentIndex + ptBufPool->nNumBuf; n++)
    {
        index = n % ptBufPool->nNumBuf;
        if (ptBufPool->pBuf[index].nStatus == 0)
        {
            ptBufPool->pBuf[index].nStatus = 1;
            ptBufPool->nCurrentIndex = (ptBufPool->nCurrentIndex + 1) % ptBufPool->nNumBuf;
            ptBufPool->nNumUsed++;
            if (ptBufPool->nNumUsed > ptBufPool->nMaxUsed)
                ptBufPool->nMaxUsed = ptBufPool->nNumUsed;
            return (BufHandle)&ptBufPool->pBuf[index];
        }
    }

    return NULL;
}

int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    if (!pBuf)
        return -1;

    pBuf->nStatus = 0;
    if (ptBufPool->nNumUsed)
        ptBufPool->nNumUsed--;

    return 0;
}

unsigned int BufPoolGetElmSize(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;

    return ptBufPool ? ptBufPool->nBufSize : 0;
}

unsigned int BufPoolGetNumUsed(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;

    return ptBufPool ? ptBufPool->nNumUsed : 0;
}

unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;

    return ptBufPool ? ptBufPool->nMaxUsed : 0;
}

unsigned int BufGetVirtAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->nVirtAddr;
}

unsigned int BufGetPhysAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->nPhysAddr;
}

unsigned int BufGetMiuAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->nMiuAddr;
}

int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    CamOsAtomic_t *p0;

    if ((ptWorkPool != NULL) && (fpCB != (IspMidThreadWorkCallback_fp)0x0))
    {
        p0 = &ptWorkPool->tNumWorks;
        uVar1 = CamOsAtomicRead(p0);
        if ((int)uVar1 < 0x40)
        {
            iVar3 = ptWorkPool->nWIdx;
            ptWorkPool->tWorks[iVar3].eStatus = E_ISPMID_THREAD_WORK_WAIT;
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

int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork)
{
    u32 uVar1;
    IspMidThreadWork_t *pIVar2;
    int iVar4;
    CamOsAtomic_t *p0;
    void **ppvVar3;

    if ((ptWorkPool != NULL) && (ptWork != NULL))
    {
        p0 = &ptWorkPool->tNumWorks;
        CamOsMutexLock(&ptWorkPool->tLock);
        uVar1 = CamOsAtomicRead(p0);
        if ((uVar1 != 0) && (iVar4 = ptWorkPool->nRIdx, ptWorkPool->tWorks[iVar4].eStatus != E_ISPMID_THREAD_WORK_INVALID ))
        {
            pIVar2 = ptWorkPool->tWorks + iVar4;
            do
            {
                ppvVar3 = &pIVar2->pData;
                ptWork->fpCB = pIVar2->fpCB;
                pIVar2 = (IspMidThreadWork_t *)ppvVar3;
                ptWork = (IspMidThreadWork_t *)&ptWork->pData;
            } while ((IspMidThreadWork_t *)ppvVar3 != ptWorkPool->tWorks + iVar4 + 1);
            iVar4 = ptWorkPool->nRIdx + 1;
            if (0x3f < iVar4)
            {
                iVar4 = 0;
            }
            ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_ISPMID_THREAD_WORK_INVALID;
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

int IspMidThreadWqClean(IspMidThreadWqPool_t *ptWorkPool)
{
    int bRet = -1;
    int i;
    int s32WorkNum;
    IspMidThreadWork_t tWork;

    if (!ptWorkPool)
        return bRet;

    s32WorkNum = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    if (s32WorkNum <= 0)
        return bRet;

    for (i = 0; i < s32WorkNum; i++)
    {
        if (IspMidThreadWqGet(ptWorkPool, &tWork) < 0)
            break;
    }
    bRet = 0;

    return bRet;
}

void *IspMidThreadWqProc(void *pArg)
{
    u32 uVar1;
    int iVar2;
    IspMidThreadWork_t tWork;

    do
    {
        uVar1 = CamOsTcondTimedWaitInterruptible((void *)((int)pArg + 0x38),5000);
        if (uVar1 == 0)
        {
            while (iVar2 = IspMidThreadWqGet(pArg,&tWork), -1 < iVar2)
            {
                (*tWork.fpCB)(tWork.pData,tWork.pParam);
            }
        }
        else if (uVar1 != 0xfffffffc)
        {
            CamOsPrintf("\n[IspMidThreadWq] Wait Unknown, CamOsTcondTimedWaitInterruptible() = %d",uVar1);
            return NULL;
        }
        uVar1 = CamOsThreadShouldStop();
    } while (uVar1 != 0);
    return NULL;
}

void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool)
{
    u32 uVar1;
    CamOsThreadAttrb_t tAttr;

    if ((pWorkPool != NULL) && (uVar1 = CamOsMutexInit(&pWorkPool->tLock), uVar1 == 0))
    {
        CamOsAtomicSet(&pWorkPool->tNumWorks,0);
        CamOsTcondInit(&pWorkPool->tTcond);
        __memzero(pWorkPool->tWorks,0x400);
        memset(&tAttr,0,0xc);
        tAttr.nPriority = 99;
        tAttr.szName = "IspMidThreadWq";
        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread,&tAttr,IspMidThreadWqProc,pWorkPool);
    }
}

void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool)
{
    if (pWorkPool != NULL)
    {
        CamOsThreadStop(pWorkPool->tThread);
        IspMidThreadWqFlush(pWorkPool);
        CamOsTcondDeinit(&pWorkPool->tTcond);
        CamOsMutexDestroy(&pWorkPool->tLock);
        return;
    }
}

void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool)
{
    if (pWorkPool != NULL)
    {
        IspMidThreadWqClean(pWorkPool);
        CamOsMutexLock(&pWorkPool->tLock);
        CamOsAtomicSet(&pWorkPool->tNumWorks,0);
        pWorkPool->nRIdx = 0;
        pWorkPool->nWIdx = 0;
        __memzero(pWorkPool->tWorks,0x400);
        CamOsMutexUnlock(&pWorkPool->tLock);
        return;
    }
}

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ)
{
    u32 uVar1;
    IspMidWork_t *pIVar2;

    if (pWQ == NULL)
    {
        CamOsPrintf("[%s] line: %d error!\n",__FUNCTION__,0x19f);
    }
    else
    {
        uVar1 = CamOsMutexInit(&pWQ->tLock);
        if (uVar1 == 0)
        {
            pWQ->nNumWorks = 0x20;
            pIVar2 = CamOsMemCalloc(0x20,0x80);
            pWQ->nCurIndex = 0;
            pWQ->pWorks = pIVar2;
            if (pIVar2 != NULL)
            {
                for (uVar1 = 0; uVar1 < pWQ->nNumWorks; uVar1 = uVar1 + 1)
                {
                    pWQ->pWorks[uVar1].eStatus = ISPMID_WORK_STATUS_INVALID;
                }
                return ISPMID_WORK_OK;
            }
        }
    }
    return ISPMID_WORK_FAIL;
}

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 441);
        return ISPMID_WORK_FAIL;
    }

    CamOsMemRelease(pWQ->pWorks);
    pWQ->pWorks = NULL;
    pWQ->nNumWorks = 0;
    pWQ->nCurIndex = 0;
    CamOsMutexDestroy(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, unsigned int u32ForceRun)
{
    u32 uVar1;
    int iVar2;
    IspMidWork_t *pIVar3;
    u32 uVar4;
    u32 uVar5;
    u32 a;
    u32 b;
    u32 a_00;
    u64 uVar6;

    if ((pWQ == NULL) || (pWQ->nNumWorks == 0))
    {
        CamOsPrintf("[%s] line: %d error!\n",__FUNCTION__,460);
    }
    else
    {
        CamOsMutexLock(&pWQ->tLock);
        b = pWQ->nNumWorks;
        a = pWQ->nCurIndex;
        uVar4 = b + a;
        for (a_00 = (a - 1) + b * 2; uVar4 <= a_00; a_00 = a_00 - 1)
        {
            uVar6 = (u64)((u32)(a_00) % (u32)(b)) << 32;
            iVar2 = (int)(uVar6 >> 0x20);
            pIVar3 = pWQ->pWorks;
            if ((((pIVar3[iVar2].eStatus == ISPMID_WORK_STATUS_WAITING) || (u32ForceRun != 0)) && (nFrameID == pIVar3[iVar2].nFrameID)) && ((pIVar3[iVar2].ParamType == ParamType && (uVar1 = strcmp(pIVar3[iVar2].sTxtMsg,sTxtMsg), uVar1 == 0))))
                goto LAB_0003b0b4;
        }
        for (; a < uVar4; a = a + 1)
        {
            uVar6 = (u64)((u32)(a) % (u32)(b)) << 32;
            iVar2 = (int)(uVar6 >> 0x20);
            if (pWQ->pWorks[iVar2].eStatus == ISPMID_WORK_STATUS_INVALID)
            {
                uVar5 = 0;
                if (iVar2 + 1U < b)
                    uVar5 = iVar2 + 1U;
                pWQ->nCurIndex = uVar5;
            LAB_0003b0b4:
                memset(pWQ->pWorks[iVar2].sTxtMsg,0,0x20);
                pWQ->pWorks[iVar2].nFrameID = nFrameID;
                pWQ->pWorks[iVar2].fpCb = fpCb;
                pWQ->pWorks[iVar2].ParamType = ParamType;
                memcpy(&pWQ->pWorks[iVar2].Param,pParam,0x44);
                if (sTxtMsg != NULL)
                    CamOsSnprintf(pWQ->pWorks[iVar2].sTxtMsg,0x20,sTxtMsg);
                pWQ->pWorks[iVar2].eStatus = ISPMID_WORK_STATUS_WAITING;
                CamOsMutexUnlock(&pWQ->tLock);
                return ISPMID_WORK_OK;
            }
        }
        CamOsPrintf("(wqpush fail), Type = %d, sTxtMsg = %s, nFrameID = %lld\n",ParamType,sTxtMsg,nFrameID);
        CamOsMutexUnlock(&pWQ->tLock);
    }
    return ISPMID_WORK_FAIL;
}

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ)
{
    u32 n;

    if (!pWQ || !pWQ->nNumWorks)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 529);
        return ISPMID_WORK_FAIL;
    }
    CamOsMutexLock(&pWQ->tLock);
    pWQ->nCurIndex = 0;
    for (n = 0; n < pWQ->nNumWorks; n++)
    {
        pWQ->pWorks[n].nFrameID = 0;
        pWQ->pWorks[n].ParamType = 0;
        pWQ->pWorks[n].eStatus = ISPMID_WORK_STATUS_INVALID;
        pWQ->pWorks[n].fpCb = NULL;
        memset(pWQ->pWorks[n].sTxtMsg, 0, sizeof(pWQ->pWorks[n].sTxtMsg));
    }
    CamOsMutexUnlock(&pWQ->tLock);
    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkParamType_e ParamType, unsigned int u32ForceRun)
{
    u32 n, index;
    IspMidWorkResult_e eRetVal = ISPMID_WORK_FAIL;

    if (!pWQ || !pWQ->nNumWorks)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 556);
        return ISPMID_WORK_FAIL;
    }
    CamOsMutexLock(&pWQ->tLock);
    for (n = pWQ->nCurIndex; n < pWQ->nCurIndex + pWQ->nNumWorks; n++)
    {
        index = n % pWQ->nNumWorks;
        if ((u32ForceRun || pWQ->pWorks[index].eStatus == ISPMID_WORK_STATUS_WAITING) && (ParamType & pWQ->pWorks[index].ParamType))
        {
            if (pWQ->pWorks[index].nFrameID < nFrameID)
            {
                pWQ->pWorks[index].eStatus = ISPMID_WORK_STATUS_INVALID;
            }
            else if (pWQ->pWorks[index].nFrameID == nFrameID)
            {
                void *pParam = &pWQ->pWorks[index].Param;
                if (pParam)
                {
                    IspMidWorkCallback_fp fpCb = pWQ->pWorks[index].fpCb;
                    CamOsMutexUnlock(&pWQ->tLock);
                    if (fpCb)
                    {
                        fpCb(pParam);
                    }
                    else
                        CamOsPrintf("[%s] fpCb is NULL\n", __FUNCTION__);
                    eRetVal = ISPMID_WORK_OK;
                    CamOsMutexLock(&pWQ->tLock);
                    pWQ->pWorks[index].eStatus = ISPMID_WORK_STATUS_INVALID;
                }
            }
        }
    }
    CamOsMutexUnlock(&pWQ->tLock);
    return eRetVal;
}
