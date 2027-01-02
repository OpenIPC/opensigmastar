#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../isp_utility.h"
#include "mhal_common.h"
#include "../isplog.h"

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

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData);
int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData);
RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);
void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);
void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);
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
IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);
IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCntAndRunMode);
IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun, u32 nIqGroup);

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData)
{
    IspFrameCtxtRingBuf_t *ptRingBuf = (IspFrameCtxtRingBuf_t *)Handle;

    if (!ptRingBuf)
        return -1;

    if (CamOsAtomicRead(&ptRingBuf->tNumElmsWaiting) >= ptRingBuf->nMaxElms)
        return -1;

    CamOsMemcpy(ptRingBuf->pElms + ptRingBuf->nWIdx * ptRingBuf->nElmUnitSize, pData, ptRingBuf->nElmUnitSize);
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

    CamOsMemcpy(pData, ptRingBuf->pElms + ptRingBuf->nRIdx * ptRingBuf->nElmUnitSize, ptRingBuf->nElmUnitSize);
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
    int iVar1;

    if (pHandle != (RingBufHandle)0x0)
    {
        iVar1 = CamOsAtomicRead(pHandle);
        return iVar1;
    }
    return 0;
}

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, ss_phys_addr_t PhysBase, void *pVirtBase, ss_miu_addr_t MiuBase)
{
    unsigned int n;
    unsigned int nHandleSize = sizeof(BufPool_t) + nNumBuf * sizeof(BufPoolElm_t);
    BufPool_t *ptBufPool;

    ptBufPool = CamOsMemAlloc(nHandleSize);
    CamOsMemset(ptBufPool, 0, nHandleSize);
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

        bRetBuf = (BufHandle)&ptBufPool->pBuf[ptBufPool->nCurrentIndex];
        ptBufPool->nCurrentIndex = (ptBufPool->nCurrentIndex + 1) % ptBufPool->nNumBuf;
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

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        ISPMID_ERR("[%s] Exit!\n", __FUNCTION__);
        return ISPMID_WORK_OK;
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
        ISPMID_DBG("[%s] Exit!\n", __FUNCTION__);
        return ISPMID_WORK_OK;
    }

    CamOsMutexLock(&pWQ->tLock);
    for (pWQ->nCurIndex = 0; pWQ->nCurIndex < pWQ->nNumWorks; pWQ->nCurIndex++)
    {
        pWQ->pWorks[pWQ->nCurIndex].nWorkFrameID = 0;
        pWQ->pWorks[pWQ->nCurIndex].eWorkParamType = 0;
        pWQ->pWorks[pWQ->nCurIndex].eWorkStatus = ISPMID_WORK_STATUS_INVALID;
        pWQ->pWorks[pWQ->nCurIndex].fpWorkCb = NULL;
        CamOsMemset(pWQ->pWorks[pWQ->nCurIndex].strWorkTxtMsg, 0, sizeof(pWQ->pWorks[pWQ->nCurIndex].strWorkTxtMsg));
    }
    pWQ->nCurIndex = 0;
    CamOsMutexUnlock(&pWQ->tLock);

    return ISPMID_WORK_OK;
}

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ)
{
    if (!pWQ)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 548);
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

IspMidWorkResult_e IspMidWorkDumpQueue(IspMIdWorkQueue_t *pWQ)
{
    u32 uVar1;
    IspMidWorkResult_e IVar2;
    u32 uVar3;
    int iVar4;
    IspMidWork_t *pIVar5;
    u64 uVar6;

    if (((pWQ == NULL) || (pWQ->nNumWorks == 0)) || (pWQ->pWorks == NULL))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] line: %d error!\n","IspMidWorkDumpQueue",0x26a);
        IVar2 = ISPMID_WORK_FAIL;
    }
    else
    {
        CamOsMutexLock((void **)pWQ);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[WQ] CurrentIndex=%d\n",pWQ->nCurIndex);
        for (uVar1 = 0; uVar1 < pWQ->nNumWorks; uVar1 = uVar1 + 1)
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
            {
                uVar6 = (((u64)((u32)(uVar1) % (u32)(pWQ->nNumWorks)) << 32) | ((u32)(uVar1) / (u32)(pWQ->nNumWorks)));
                iVar4 = (int)(uVar6 >> 0x20);
                pIVar5 = pWQ->pWorks;
                CamOsPrintf("[WQ] [%d] FID=%llu, Type=%d, Msg=%s, Status=%d\n",uVar1, pIVar5[iVar4].nWorkFrameID,pIVar5[iVar4].eWorkParamType, pIVar5[iVar4].strWorkTxtMsg,pIVar5[iVar4].eWorkStatus);
            }
        }
        CamOsMutexUnlock((void **)pWQ);
        IVar2 = ISPMID_WORK_OK;
    }
    return IVar2;
}

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCntAndRunMode)
{
    u32 n;
    u32 uIndex = 0;
    u32 bflag = 0;
    IspMidWorkResult_e eRetVal = ISPMID_WORK_FAIL;

    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 0x286);
        return ISPMID_WORK_FAIL;
    }

    CamOsMutexLock(&pWQ->tLock);

    for (n = pWQ->nCurIndex + pWQ->nNumWorks * 2 - 1; n >= pWQ->nCurIndex + pWQ->nNumWorks; n--)
    {
        uIndex = n % pWQ->nNumWorks;
        if ((pWQ->pWorks[uIndex].eWorkStatus == ISPMID_WORK_STATUS_WAITING || (u32DiffCntAndRunMode & 0xFFFF))
            && pWQ->pWorks[uIndex].nWorkFrameID == nFrameID
            && pWQ->pWorks[uIndex].eWorkParamType == ParamType
            && !CamOsStrncmp(pWQ->pWorks[uIndex].strWorkTxtMsg, sTxtMsg, CamOsStrlen(sTxtMsg)))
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
        CamOsMemset(pWQ->pWorks[uIndex].strWorkTxtMsg, 0, sizeof(pWQ->pWorks[uIndex].strWorkTxtMsg));
        pWQ->pWorks[uIndex].nWorkFrameID = nFrameID;
        pWQ->pWorks[uIndex].uWorkDiffCnt = u32DiffCntAndRunMode >> 16;
        pWQ->pWorks[uIndex].fpWorkCb = fpCb;
        pWQ->pWorks[uIndex].eWorkParamType = ParamType;
        CamOsMemcpy(&pWQ->pWorks[uIndex].ustWorkParam, pParam, sizeof(IspMidWorkParam_t));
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
    MS_BOOL bTempIsNextFrame = false;

    if (!pWQ || !pWQ->nNumWorks || !pWQ->pWorks)
    {
        ISPMID_ERR("[%s] line: %d error!\n", __FUNCTION__, 0x2e6);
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

