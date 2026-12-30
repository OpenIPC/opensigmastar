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
    BufPoolElm_t pBuf[0];
} BufPool_t;

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData);
int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData);
RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);
void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);
void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);
int IspFrameCtxtRingBufStatus(RingBufHandle pHandle);
BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, u32 PhysBase, u32 VirtBase, u32 MiuBase);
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
IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32ForceRun);
IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun);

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
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)pHandle;

    if (!ptRingBuf || !ptRingBuf->pElms)
        return;

    ptRingBuf->nWIdx = 0;
    ptRingBuf->nRIdx = 0;
    CamOsAtomicSet(&ptRingBuf->tNumElmsWaiting, 0);
}

int IspFrameCtxtRingBufStatus(RingBufHandle pHandle)
{
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)pHandle;

    if (!ptRingBuf)
        return 0;

    return CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting);
}

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, u32 PhysBase, u32 VirtBase, u32 MiuBase)
{
    unsigned int n;
    unsigned int nHandleSize = sizeof(BufPool_t) + nNumBuf * sizeof(BufPoolElm_t);
    BufPool_t *ptBufPool;

    ptBufPool = CamOsMemAlloc(nHandleSize);
    memset(ptBufPool, 0, nHandleSize);
    ptBufPool->nNumBuf = nNumBuf;
    ptBufPool->nBufSize = nBufSize;
    ptBufPool->nCurrentIndex = 0;
    ptBufPool->nNumUsed = 0;
    ptBufPool->nMaxUsed = 0;
    for (n = 0; n < nNumBuf; n++)
    {
        ptBufPool->pBuf[n].nStatus = 0;
        ptBufPool->pBuf[n].nPhysAddr = PhysBase + n * nBufSize;
        ptBufPool->pBuf[n].nVirtAddr = VirtBase + n * nBufSize;
        ptBufPool->pBuf[n].nMiuAddr = MiuBase + n * nBufSize;
    }

    return (BufPoolHandle)ptBufPool;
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
    int iVar1;
    int iVar2;

    if (ptWorkPool == NULL || fpCB == (IspMidThreadWorkCallback_fp)0x0)
        return -1;
    iVar1 = CamOsAtomicRead((&ptWorkPool->tNumWorks));
    if (iVar1 >= 0x40)
        return -1;
    iVar1 = ptWorkPool->nWIdx;
    iVar2 = iVar1 + 1;
    ptWorkPool->tWorks[iVar1].eStatus = E_ISPMID_THREAD_WORK_WAIT;
    ptWorkPool->tWorks[iVar1].fpCB = fpCB;
    ptWorkPool->tWorks[iVar1].pData = pData;
    ptWorkPool->tWorks[iVar1].pParam = pParam;
    ptWorkPool->nWIdx = (iVar2 < 0x40) ? iVar2 : (iVar2 < 0x40);
    CamOsAtomicIncReturn((&ptWorkPool->tNumWorks));
    CamOsTcondSignal(&ptWorkPool->tTcond);
    return CamOsAtomicRead((&ptWorkPool->tNumWorks));
}

int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork)
{
    IspMidThreadWork_t *pIVar2;
    int iVar4;

    if (ptWorkPool == NULL || ptWork == NULL)
        return -1;
    CamOsMutexLock(&ptWorkPool->tLock);
    if (CamOsAtomicRead((&ptWorkPool->tNumWorks)) == 0 || (iVar4 = ptWorkPool->nRIdx, ptWorkPool->tWorks[iVar4].eStatus == E_ISPMID_THREAD_WORK_INVALID))
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }
    pIVar2 = ptWorkPool->tWorks + iVar4;
    *ptWork = ptWorkPool->tWorks[iVar4];
    iVar4 = ptWorkPool->nRIdx + 1;
    if (0x3f < iVar4)
        iVar4 = 0;
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_ISPMID_THREAD_WORK_INVALID;
    ptWorkPool->nRIdx = iVar4;
    CamOsAtomicDecReturn((&ptWorkPool->tNumWorks));
    CamOsMutexUnlock(&ptWorkPool->tLock);
    return CamOsAtomicRead((&ptWorkPool->tNumWorks));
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
    int iVar1;
    IspMidThreadWork_t tWork;

    do
    {
        iVar1 = CamOsTcondTimedWaitInterruptible(pArg + 0x38,5000);
        if (iVar1 == 0)
        {
            while (iVar1 = IspMidThreadWqGet(pArg,&tWork), -1 < iVar1)
                (*tWork.fpCB)(tWork.pData,tWork.pParam);
        }
        else if (iVar1 != -4)
        {
            CamOsPrintf("\n[IspMidThreadWq] Wait Unknown, CamOsTcondTimedWaitInterruptible() = %d", iVar1);
            return NULL;
        }
        iVar1 = CamOsThreadShouldStop();
    } while (iVar1 != 0);
    return NULL;
}

void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool)
{
    CamOsThreadAttrb_t tAttr;

    if ((pWorkPool != NULL) && (tAttr.nStackSize = CamOsMutexInit(&pWorkPool->tLock), tAttr.nStackSize == 0))
    {
        CamOsAtomicSet(&pWorkPool->tNumWorks,0);
        CamOsTcondInit(&pWorkPool->tTcond);
        memset(pWorkPool->tWorks,0,0x400);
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
        pWorkPool->nWIdx = 0;
        pWorkPool->nRIdx = 0;
        memset(pWorkPool->tWorks,0,0x400);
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
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 0x1a8);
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
                    pWQ->pWorks[uVar1].eStatus = ISPMID_WORK_STATUS_INVALID;
                return ISPMID_WORK_OK;
            }
        }
    }
    return ISPMID_WORK_FAIL;
}

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ)
{
    IspMidWorkResult_e IVar1;

    if (pWQ == NULL)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 0x1c2);
        IVar1 = ISPMID_WORK_FAIL;
    }
    else
    {
        IVar1 = ISPMID_WORK_OK;
        CamOsMemRelease(pWQ->pWorks);
        pWQ->pWorks = NULL;
        pWQ->nNumWorks = 0;
        pWQ->nCurIndex = 0;
        CamOsMutexDestroy(&pWQ->tLock);
    }
    return IVar1;
}

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32ForceRun)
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
        CamOsPrintf("[%s] line: %d error!\n",__FUNCTION__,0x1d5);
    }
    else
    {
        CamOsMutexLock(&pWQ->tLock);
        b = pWQ->nNumWorks;
        a = pWQ->nCurIndex;
        uVar4 = b + a;
        for (a_00 = (a - 1) + b * 2; uVar4 <= a_00; a_00 = a_00 - 1)
        {
            uVar6 = (((u64)((u32)(a_00) % (u32)(b)) << 32) | ((u32)(a_00) / (u32)(b)));
            iVar2 = (int)(uVar6 >> 0x20);
            pIVar3 = pWQ->pWorks;
            if ((((pIVar3[iVar2].eStatus == ISPMID_WORK_STATUS_WAITING) || (u32ForceRun != 0)) && (nFrameID == pIVar3[iVar2].nFrameID)) && ((pIVar3[iVar2].ParamType == ParamType && (uVar1 = strcmp(pIVar3[iVar2].sTxtMsg,sTxtMsg), uVar1 == 0))))
                goto LAB_0003b0b4;
        }
        for (; a < uVar4; a = a + 1)
        {
            uVar6 = (((u64)((u32)(a) % (u32)(b)) << 32) | ((u32)(a) / (u32)(b)));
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
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 538);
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

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun)
{
    u32 n, index;
    IspMidWorkResult_e eRetVal = ISPMID_WORK_FAIL;

    if (!pWQ || !pWQ->nNumWorks)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 565);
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
