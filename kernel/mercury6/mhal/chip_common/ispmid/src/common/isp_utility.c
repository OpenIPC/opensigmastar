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
int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1);
int IspMidThreadWqGet(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWork_t *ptWork);
int IspMidThreadWqClean(IspMidThreadWqPool_t *ptWorkPool);
void *IspMidThreadWqProc(void *pArg);
void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool);
void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool);
inline void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool);
IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCnt_ForceRun);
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

int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1)
{
    if (!ptWorkPool || !fpCB || !ptWorkPool->tWorks)
        return -1;

    if (CamOsAtomicRead(&ptWorkPool->tNumWorks) >= ISPMID_THREAD_WQ_MAX_WORKS)
        return -1;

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
    IspMidThreadWork_t tWork;

    do
    {
        CamOsRet_e eRet;

        eRet = CamOsTsemTimedDown(&ptWorkPool->tTsem, 5000);
        if (eRet == CAM_OS_OK)
        {
            while (IspMidThreadWqGet(ptWorkPool, &tWork) >= 0)
                tWork.fpCB(tWork.pData, tWork.pParam, tWork.pParam1);
        }
        else if (eRet != CAM_OS_TIMEOUT)
        {
            CamOsPrintf("\n[IspMidThreadWq] Wait Unknown, CamOsTsemTimedDown() = %d", eRet);
            break;
        }
    } while (CamOsThreadShouldStop() != CAM_OS_OK);

    return NULL;
}

void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    if (CamOsMutexInit(&pWorkPool->tLock) != CAM_OS_OK)
        return;

    CamOsAtomicSet(&pWorkPool->tNumWorks, 0);
    CamOsTsemInit(&pWorkPool->tTsem, 0);
    pWorkPool->tWorks = CamOsMemAlloc(sizeof(IspMidThreadWork_t) * ISPMID_THREAD_WQ_MAX_WORKS);
    if (pWorkPool->tWorks)
        memset(pWorkPool->tWorks, 0, sizeof(IspMidThreadWork_t) * ISPMID_THREAD_WQ_MAX_WORKS);
    else
        CamOsPrintf("\n[%s] tWorks Alloc FAIL ======------");

    {
        CamOsThreadAttrb_t tAttr = {.nPriority = 99, .szName = "IspMidThreadWq"};

        CamOsThreadCreate((CamOsThread *)&pWorkPool->tThread, &tAttr, IspMidThreadWqProc, pWorkPool);
    }
}

void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool)
{
    if (!pWorkPool)
        return;

    CamOsThreadStop(pWorkPool->tThread);
    IspMidThreadWqFlush(pWorkPool);
    if (pWorkPool->tWorks)
    {
        CamOsMemRelease(pWorkPool->tWorks);
        pWorkPool->tWorks = NULL;
    }
    CamOsTsemDeinit(&pWorkPool->tTsem);
    CamOsMutexDestroy(&pWorkPool->tLock);
}

inline void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool)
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

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ)
{
    u32 n;

    if (!pWQ)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 437);
        return ISPMID_WORK_FAIL;
    }

    if (CamOsMutexInit(&pWQ->tLock) != CAM_OS_OK)
        return ISPMID_WORK_FAIL;

    pWQ->nNumWorks = ISPMID_WORK_QUEUE_NUM;
    pWQ->nCurIndex = 0;
    pWQ->pWorks = CamOsMemCalloc(ISPMID_WORK_QUEUE_NUM, sizeof(IspMidWork_t));
    if (!pWQ->pWorks)
        return ISPMID_WORK_FAIL;

    for (n = 0; n < pWQ->nNumWorks; n++)
        pWQ->pWorks[n].eStatus = ISPMID_WORK_STATUS_INVALID;

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 463);
        return ISPMID_WORK_FAIL;
    }

    CamOsMemRelease(pWQ->pWorks);
    pWQ->pWorks = NULL;
    pWQ->nNumWorks = 0;
    pWQ->nCurIndex = 0;
    CamOsMutexDestroy(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCnt_ForceRun)
{
    u32 n;
    u32 bflag = 0;
    u32 index = 0;

    if (!pWQ || !pWQ->nNumWorks)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 482);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);

    for (n = pWQ->nCurIndex + pWQ->nNumWorks * 2 - 1; n >= pWQ->nCurIndex + pWQ->nNumWorks; n--)
    {
        index = n % pWQ->nNumWorks;
        if ((pWQ->pWorks[index].eStatus == ISPMID_WORK_STATUS_WAITING || (u32DiffCnt_ForceRun & 0xFFFF))
            && pWQ->pWorks[index].nFrameID == nFrameID
            && pWQ->pWorks[index].ParamType == ParamType
            && !strcmp(pWQ->pWorks[index].sTxtMsg, sTxtMsg))
        {
            bflag = 1;
            break;
        }
    }

    if (!bflag)
    {
        for (n = pWQ->nCurIndex; n < pWQ->nCurIndex + pWQ->nNumWorks; n++)
        {
            index = n % pWQ->nNumWorks;
            if (pWQ->pWorks[index].eStatus == ISPMID_WORK_STATUS_INVALID)
            {
                pWQ->nCurIndex = (index + 1 < pWQ->nNumWorks) ? index + 1 : 0;
                bflag = 1;
                break;
            }
        }
    }

    if (!bflag)
    {
        CamOsPrintf("(wqpush fail), Type = %d, sTxtMsg = %s, nFrameID = %lld\n", ParamType, sTxtMsg, nFrameID);
        CamOsMutexUnlock(&pWQ->tLock);
        return ISPMID_WORK_FAIL;
    }

    memset(pWQ->pWorks[index].sTxtMsg, 0, sizeof(pWQ->pWorks[index].sTxtMsg));
    pWQ->pWorks[index].nFrameID = nFrameID;
    pWQ->pWorks[index].nDiffCnt = u32DiffCnt_ForceRun >> 16;
    pWQ->pWorks[index].fpCb = fpCb;
    pWQ->pWorks[index].ParamType = ParamType;
    memcpy(&pWQ->pWorks[index].Param, pParam, sizeof(IspMidWorkParam_t));
    if (sTxtMsg)
        CamOsSnprintf(pWQ->pWorks[index].sTxtMsg, sizeof(pWQ->pWorks[index].sTxtMsg), sTxtMsg);
    pWQ->pWorks[index].eStatus = ISPMID_WORK_STATUS_WAITING;
    CamOsMutexUnlock(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ)
{
    u32 n;

    if (!pWQ || !pWQ->nNumWorks)
    {
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 562);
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
        CamOsPrintf("[%s] line: %d error!\n", __FUNCTION__, 589);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);
    for (n = pWQ->nCurIndex; n < pWQ->nCurIndex + pWQ->nNumWorks; n++)
    {
        index = n % pWQ->nNumWorks;
        if ((u32ForceRun || pWQ->pWorks[index].eStatus == ISPMID_WORK_STATUS_WAITING)
            && (ParamType & pWQ->pWorks[index].ParamType))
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
                        fpCb(pParam);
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
