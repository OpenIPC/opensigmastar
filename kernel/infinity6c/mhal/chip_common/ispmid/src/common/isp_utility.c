#include "cam_os_wrapper.h"
#include "../../inc/isp_utility.h"
#include "../../inc/isplog.h"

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
    ss_miu_addr_t nPhysAddr;
    void *pVirtAddr;
    ss_miu_addr_t nMiuAddr;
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
BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, ss_phys_addr_t PhysBase, void *pVirtBase, ss_miu_addr_t MiuBase);
void BufPoolRelease(BufPoolHandle Handle);
void BufPoolFlush(BufPoolHandle Handle);
BufHandle BufPoolGet(BufPoolHandle Handle);
BufHandle BufPoolForceGet(BufPoolHandle Handle);
int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);
unsigned int BufPoolGetElmSize(BufPoolHandle Handle);
unsigned int BufPoolGetNumUsed(BufPoolHandle Handle);
unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle);
void *BufGetVirtAddr(BufHandle hBuf);
ss_phys_addr_t BufGetPhysAddr(BufHandle hBuf);
ss_miu_addr_t BufGetMiuAddr(BufHandle hBuf);
int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1);
int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork);
int IspMidThreadWqClean(IspMidThreadWqPool_t *ptWorkPool);
void *IspMidThreadWqProc(void *pArg);
void IspMidThreadWqInit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);
void IspMidThreadWqDeinit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);
inline void IspMidThreadWqFlush(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);
int IspMidThreadWqStatusNumWorks(IspMidThreadWqPool_t *ptWorkPool);
u32 IspMidThreadWqStatusWorkCounter(IspMidThreadWqPool_t *ptWorkPool);
u32 IspMidThreadWqStatusFuncCounter(IspMidThreadWqPool_t *ptWorkPool);
u32 IspMidThreadWqStatusTimeoutCounter(IspMidThreadWqPool_t *ptWorkPool);
IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);
inline IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkDumpQueue(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCntAndRunMode);
IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun, u32 nIqGroup);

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
    if (!ptRingBuf)
        return NULL;

    ptRingBuf->pElms = CamOsMemCalloc(nElmUnitSize, nNumElms);
    if (!ptRingBuf->pElms)
    {
        CamOsMemRelease(ptRingBuf);
        return NULL;
    }

    ptRingBuf->nElmUnitSize = nElmUnitSize;
    ptRingBuf->nMaxElms = nNumElms;
    ptRingBuf->nWIdx = 0;
    ptRingBuf->nRIdx = 0;
    CamOsAtomicSet(&ptRingBuf->tNumElmsWaiting, 0);

    return (RingBufHandle)ptRingBuf;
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

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, ss_phys_addr_t PhysBase, void *pVirtBase, ss_miu_addr_t MiuBase)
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
        ptBufPool->pBuf[n].pVirtAddr = pVirtBase + n * nBufSize;
        ptBufPool->pBuf[n].nMiuAddr = MiuBase + n * nBufSize;
    }

    return (BufPoolHandle)ptBufPool;
}

void BufPoolRelease(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;

    CamOsMemRelease(ptBufPool);
}

void BufPoolFlush(BufPoolHandle Handle)
{
    BufPool_t *ptBufPool = (BufPool_t *)Handle;
    unsigned int index;

    if (!ptBufPool)
        return;

    ptBufPool->nCurrentIndex = 0;
    ptBufPool->nNumUsed = 0;
    for (index = 0; index < ptBufPool->nNumBuf; index++)
        ptBufPool->pBuf[index].nStatus = 0;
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

BufHandle BufPoolForceGet(BufPoolHandle Handle)
{
    BufHandle bRetBuf;

    if (!Handle)
        return NULL;

    bRetBuf = BufPoolGet(Handle);
    if (!bRetBuf)
    {
        BufPool_t *ptBufPool = (BufPool_t *)Handle;
        unsigned int n;

        n = (ptBufPool->nCurrentIndex + 1) % ptBufPool->nNumBuf;
        ptBufPool->nCurrentIndex = n;
        bRetBuf = (BufHandle)&ptBufPool->pBuf[n];
    }

    return bRetBuf;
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

void *BufGetVirtAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->pVirtAddr;
}

ss_phys_addr_t BufGetPhysAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->nPhysAddr;
}

ss_miu_addr_t BufGetMiuAddr(BufHandle hBuf)
{
    BufPoolElm_t *pBuf = (BufPoolElm_t *)hBuf;

    return pBuf->nMiuAddr;
}

int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1)
{
    if (!ptWorkPool || !fpCB || !ptWorkPool->tWorks)
        return -1;

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= ISPMID_THREAD_WQ_MAX_WORKS)
        return -2;

    ptWorkPool->tWorks[ptWorkPool->nWIdx].fpCB = fpCB;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pData = pData;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pParam = pParam;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].pParam1 = pParam1;
    ptWorkPool->tWorks[ptWorkPool->nWIdx].eStatus = E_ISPMID_THREAD_WORK_WAIT;
    ptWorkPool->nWIdx = (ptWorkPool->nWIdx + 1 >= ISPMID_THREAD_WQ_MAX_WORKS) ? 0 : ptWorkPool->nWIdx + 1;
    CamOsAtomicIncReturn(&ptWorkPool->tNumWorks);
    CamOsTsemUp(&ptWorkPool->tTsem);

    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork)
{
    int nThreadNumWorks;

    if (!ptWorkPool || !ptWork || !ptWorkPool->tWorks)
        return -1;

    CamOsMutexLock(&ptWorkPool->tLock);
    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) == 0
        || ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus == E_ISPMID_THREAD_WORK_INVALID)
    {
        CamOsMutexUnlock(&ptWorkPool->tLock);
        return -1;
    }

    *ptWork = ptWorkPool->tWorks[ptWorkPool->nRIdx];
    ptWorkPool->tWorks[ptWorkPool->nRIdx].eStatus = E_ISPMID_THREAD_WORK_INVALID;
    ptWorkPool->nRIdx = (ptWorkPool->nRIdx + 1 >= ISPMID_THREAD_WQ_MAX_WORKS) ? 0 : ptWorkPool->nRIdx + 1;
    CamOsAtomicDecReturn(&ptWorkPool->tNumWorks);
    nThreadNumWorks = CamOsAtomicRead(&ptWorkPool->tNumWorks);
    CamOsMutexUnlock(&ptWorkPool->tLock);

    return nThreadNumWorks;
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
    IspMidThreadWqPool_t *ptWorkPool = (IspMidThreadWqPool_t *)pArg;

    do
    {
        IspMidThreadWork_t tWork;
        CamOsRet_e eRet;

        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, 5000);
        if (eRet == CAM_OS_OK)
        {
            ptWorkPool->nThreadWorkCounter++;
            while (IspMidThreadWqGet(ptWorkPool, &tWork) >= 0)
            {
                ptWorkPool->nThreadFuncCounter++;
                tWork.fpCB(tWork.pData, tWork.pParam, tWork.pParam1);
            }
        }
        else if (eRet == CAM_OS_TIMEOUT)
        {
            ptWorkPool->nThreadTimeoutCounter++;
        }
        else
        {
            ISPMID_ERR("\n[IspMidThreadWq] Wait Unknown, CamOsTsemTimedDown() = %d", eRet);
            break;
        }
    } while (CamOsThreadShouldStop() != CAM_OS_OK);

    ISPMID_ERR("---[%s]--- Stop !!!\n", __FUNCTION__);

    return NULL;
}

void IspMidThreadWqInit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool || nDevId >= 1)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    CamOsTsemInit(&pWorkPool->tTsem, 0);
    pWorkPool->tWorks = CamOsMemAlloc(sizeof(IspMidThreadWork_t) * ISPMID_THREAD_WQ_MAX_WORKS);
    if (pWorkPool->tWorks)
        memset(pWorkPool->tWorks, 0, sizeof(IspMidThreadWork_t) * ISPMID_THREAD_WQ_MAX_WORKS);
    else
        ISPMID_ERR("\n[%s] tWorks Alloc FAIL ======------");

    {
        CamOsThreadAttrb_t tAttr = {.nPriority = 99, .szName = "IspMidThreadWq"};

        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, IspMidThreadWqProc, pWorkPool);
    }
}

void IspMidThreadWqDeinit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    CamOsThreadStop(pWorkPool->tThread);
    IspMidThreadWqFlush(nDevId, pWorkPool);
    if (pWorkPool->tWorks)
    {
        CamOsMemRelease(pWorkPool->tWorks);
        pWorkPool->tWorks = NULL;
    }
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

inline void IspMidThreadWqFlush(u32 nDevId, IspMidThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    IspMidThreadWqClean(pWorkPool);
    CamOsMutexLock(&pWorkPool->tLock);
    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    pWorkPool->nWIdx = 0;
    pWorkPool->nRIdx = 0;
    if (pWorkPool->tWorks)
        memset(pWorkPool->tWorks, 0, sizeof(IspMidThreadWork_t) * ISPMID_THREAD_WQ_MAX_WORKS);
    CamOsMutexUnlock(&pWorkPool->tLock);
}

int IspMidThreadWqStatusNumWorks(IspMidThreadWqPool_t *ptWorkPool)
{
    return CamOsAtomicRead(&ptWorkPool->tNumWorks);
}

u32 IspMidThreadWqStatusWorkCounter(IspMidThreadWqPool_t *ptWorkPool)
{
    return ptWorkPool->nThreadWorkCounter;
}

u32 IspMidThreadWqStatusFuncCounter(IspMidThreadWqPool_t *ptWorkPool)
{
    return ptWorkPool->nThreadFuncCounter;
}

u32 IspMidThreadWqStatusTimeoutCounter(IspMidThreadWqPool_t *ptWorkPool)
{
    return ptWorkPool->nThreadTimeoutCounter;
}

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 556);
        return ISPMID_WORK_FAIL;
    }

    if (CamOsMutexInit(&pWQ->tLock) != CAM_OS_OK)
    {
        IspMidWorkDestroy(pWQ);
        return ISPMID_WORK_FAIL;
    }

    pWQ->nNumWorks = ISPMID_WORK_QUEUE_NUM;
    pWQ->pWorks = CamOsMemCalloc(ISPMID_WORK_QUEUE_NUM, sizeof(IspMidWork_t));

    return IspMidWorkFlush(pWQ);
}

inline IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 579);
        return ISPMID_WORK_FAIL;
    }

    if (pWQ->pWorks)
        CamOsMemRelease(pWQ->pWorks);
    pWQ->pWorks = NULL;
    pWQ->nNumWorks = 0;
    pWQ->nCurIndex = 0;
    CamOsMutexDestroy(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 599);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);
    for (pWQ->nCurIndex = 0; pWQ->nCurIndex < pWQ->nNumWorks; pWQ->nCurIndex++)
    {
        pWQ->pWorks[pWQ->nCurIndex].nWorkFrameID = 0;
        pWQ->pWorks[pWQ->nCurIndex].eWorkParamType = 0;
        pWQ->pWorks[pWQ->nCurIndex].eWorkStatus = ISPMID_WORK_STATUS_INVALID;
        pWQ->pWorks[pWQ->nCurIndex].fpWorkCb = NULL;
        memset(pWQ->pWorks[pWQ->nCurIndex].strWorkTxtMsg, 0, sizeof(pWQ->pWorks[pWQ->nCurIndex].strWorkTxtMsg));
    }
    pWQ->nCurIndex = 0;
    CamOsMutexUnlock(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkDumpQueue(IspMIdWorkQueue_t *pWQ)
{
    u32 n;

    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 625);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);
    ISPMID_DBG("[WQ] CurrentIndex=%d\n", pWQ->nCurIndex);
    for (n = 0; n < pWQ->nNumWorks; n++)
    {
        ISPMID_DBG("[WQ] [%d] FID=%llu, Type=%d, Msg=%s, Status=%d\n", n,
                   pWQ->pWorks[n % pWQ->nNumWorks].nWorkFrameID,
                   pWQ->pWorks[n % pWQ->nNumWorks].eWorkParamType,
                   pWQ->pWorks[n % pWQ->nNumWorks].strWorkTxtMsg,
                   pWQ->pWorks[n % pWQ->nNumWorks].eWorkStatus);
    }
    CamOsMutexUnlock(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCntAndRunMode)
{
    u32 n;
    u32 uIndex = 0;
    u32 bflag = 0;
    IspMidWorkResult_e eRetVal = ISPMID_WORK_FAIL;

    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 653);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);

    for (n = pWQ->nCurIndex + pWQ->nNumWorks * 2 - 1; n >= pWQ->nCurIndex + pWQ->nNumWorks; n--)
    {
        uIndex = n % pWQ->nNumWorks;
        if ((pWQ->pWorks[uIndex].eWorkStatus == ISPMID_WORK_STATUS_WAITING || (u32DiffCntAndRunMode & 0xFFFF))
            && pWQ->pWorks[uIndex].nWorkFrameID == nFrameID
            && pWQ->pWorks[uIndex].eWorkParamType == ParamType
            && !strcmp(pWQ->pWorks[uIndex].strWorkTxtMsg, sTxtMsg))
        {
            bflag = 1;
            break;
        }
    }

    if (!bflag)
    {
        for (n = pWQ->nCurIndex; n < pWQ->nCurIndex + pWQ->nNumWorks; n++)
        {
            uIndex = n % pWQ->nNumWorks;
            if (pWQ->pWorks[uIndex].eWorkStatus == ISPMID_WORK_STATUS_INVALID)
            {
                pWQ->nCurIndex = (uIndex + 1 < pWQ->nNumWorks) ? uIndex + 1 : 0;
                bflag = 1;
                break;
            }
        }
    }

    if (bflag)
    {
        memset(pWQ->pWorks[uIndex].strWorkTxtMsg, 0, sizeof(pWQ->pWorks[uIndex].strWorkTxtMsg));
        pWQ->pWorks[uIndex].nWorkFrameID = nFrameID;
        pWQ->pWorks[uIndex].uWorkDiffCnt = u32DiffCntAndRunMode >> 16;
        pWQ->pWorks[uIndex].fpWorkCb = fpCb;
        pWQ->pWorks[uIndex].eWorkParamType = ParamType;
        memcpy(&pWQ->pWorks[uIndex].ustWorkParam, pParam, sizeof(IspMidWorkParam_t));
        if (sTxtMsg)
            CamOsSnprintf(pWQ->pWorks[uIndex].strWorkTxtMsg, sizeof(pWQ->pWorks[uIndex].strWorkTxtMsg), sTxtMsg);
        pWQ->pWorks[uIndex].eWorkStatus = ISPMID_WORK_STATUS_WAITING;
        eRetVal = ISPMID_WORK_OK;
    }
    CamOsMutexUnlock(&pWQ->tLock);

    return eRetVal;
}

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun, u32 nIqGroup)
{
    u32 n, uIndex;
    IspMidWorkResult_e eRetVal;
    s32 s32ShiftFenceId = 0;
    s32 s32TempDiff, s32TempMinDiff = 10000;
    bool bTempIsNextFrame = false;

    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 747);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);

    if (u32ForceRun & 0xFFFF)
        u32ForceRun |= 0x40000000;

RETRY:
    eRetVal = ISPMID_WORK_FAIL;
    for (n = pWQ->nCurIndex; n < pWQ->nCurIndex + pWQ->nNumWorks; n++)
    {
        uIndex = n % pWQ->nNumWorks;
        if ((pWQ->pWorks[uIndex].eWorkStatus == ISPMID_WORK_STATUS_WAITING || (u32ForceRun & 0xFFFF))
            && (ParamType & pWQ->pWorks[uIndex].eWorkParamType))
        {
            if ((s32ShiftFenceId >= 0) ? (pWQ->pWorks[uIndex].nWorkFrameID + s32ShiftFenceId == nFrameID)
                                       : (pWQ->pWorks[uIndex].nWorkFrameID - 1 == nFrameID))
            {
                void *pParam = &pWQ->pWorks[uIndex].ustWorkParam;

                if (pParam)
                {
                    IspMidWorkCallback_fp fpCb = pWQ->pWorks[uIndex].fpWorkCb;

                    CamOsMutexUnlock(&pWQ->tLock);
                    if (fpCb)
                        fpCb(pParam, nIqGroup);
                    else
                        ISPMID_ERR("[%s] fpCb is NULL\n", __FUNCTION__);
                    CamOsMutexLock(&pWQ->tLock);
                    pWQ->pWorks[uIndex].eWorkStatus = ISPMID_WORK_STATUS_INVALID;
                    eRetVal = ISPMID_WORK_OK;
                }
            }
            else
            {
                if (pWQ->pWorks[uIndex].nWorkFrameID < nFrameID)
                    pWQ->pWorks[uIndex].eWorkStatus = ISPMID_WORK_STATUS_INVALID;

                if (nFrameID >= pWQ->pWorks[uIndex].nWorkFrameID)
                {
                    s32TempDiff = nFrameID - pWQ->pWorks[uIndex].nWorkFrameID;
                    if (s32TempDiff <= s32TempMinDiff)
                        s32TempMinDiff = s32TempDiff;
                }
            }
        }
    }

    if (eRetVal != ISPMID_WORK_OK && (u32ForceRun & 0x40000000) && s32TempMinDiff != 10000)
    {
        s32ShiftFenceId = s32TempMinDiff;
        if (u32ForceRun & 0x80000000)
            ISPMID_DBG("[%s] ForceRun Type=%d, Id=%d, ShiftId=0x%x, IsNext=%d\n", __FUNCTION__, ParamType, (u32)nFrameID, s32ShiftFenceId, bTempIsNextFrame);
        u32ForceRun &= ~0x40000000;
        goto RETRY;
    }

    CamOsMutexUnlock(&pWQ->tLock);

    return eRetVal;
}
