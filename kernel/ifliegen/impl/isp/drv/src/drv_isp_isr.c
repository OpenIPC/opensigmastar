#include "isp_macros.h"

int DRV_ISP_ThreadWqAdd(ISP_ThreadWorkPool_t *pWorkPool, ISP_THREAD_WORK_CALLBACK_FP fpCB, void *pData, void *pParam)
{
    u32 wIdx;
    ISP_ThreadWork_t *pWork;

    if (pWorkPool == NULL || fpCB == NULL)
    {
        return -1;
    }
    CamOsSpinLockIrqSave(&pWorkPool->lock);
    if (CamOsAtomicRead(&pWorkPool->workNum) >= 32)
    {
        CamOsTsemUp(&pWorkPool->sem);
        CamOsSpinUnlockIrqRestore(&pWorkPool->lock);
        return -1;
    }
    wIdx = pWorkPool->wIdx;
    pWork = &pWorkPool->work[wIdx];
    pWork->status = E_ISP_THREAD_WORK_WAIT;
    pWork->fpCB = fpCB;
    pWork->pData = pData;
    pWork->pParam = pParam;
    if (wIdx + 1 < 32)
    {
        pWorkPool->wIdx = wIdx + 1;
    }
    else
    {
        pWorkPool->wIdx = wIdx + 1 < 32;
    }
    CamOsAtomicIncReturn(&pWorkPool->workNum);
    CamOsTsemUp(&pWorkPool->sem);
    CamOsSpinUnlockIrqRestore(&pWorkPool->lock);
    return CamOsAtomicRead(&pWorkPool->workNum);
}

int DRV_ISP_ThreadWorkPoolGet(ISP_ThreadWorkPool_t *pWorkPool, ISP_ThreadWork_t *pWork)
{
    u32 rIdx;

    if (pWorkPool == NULL || pWork == NULL)
    {
        return -1;
    }
    CamOsSpinLockIrqSave(&pWorkPool->lock);
    if (CamOsAtomicRead(&pWorkPool->workNum) == 0 || pWorkPool->work[pWorkPool->rIdx].status == E_ISP_THREAD_WORK_INVALID)
    {
        CamOsSpinUnlockIrqRestore(&pWorkPool->lock);
        return -1;
    }
    CamOsMemcpy(pWork, pWorkPool->work + pWorkPool->rIdx, sizeof(ISP_ThreadWork_t));
    rIdx = pWorkPool->rIdx + 1;
    if (rIdx > 31)
    {
        rIdx = 0;
    }
    pWorkPool->work[pWorkPool->rIdx].status = E_ISP_THREAD_WORK_INVALID;
    pWorkPool->rIdx = rIdx;
    CamOsAtomicDecReturn(&pWorkPool->workNum);
    CamOsSpinUnlockIrqRestore(&pWorkPool->lock);
    return CamOsAtomicRead(&pWorkPool->workNum);
}

void *DRV_ISP_ThreadWorkPoolProc(void *pArg)
{
    CamOsRet_e ret;
    ISP_ThreadWorkPool_t *pWorkPool = pArg;
    ISP_ThreadWork_t work;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        ret = CamOsTsemTimedDown(&pWorkPool->sem, 100);
        if (ret == CAM_OS_TIMEOUT)
        {
            pWorkPool->threadTimeoutCounter++;
            continue;
        }
        if (ret != CAM_OS_OK)
        {
            ISP_ERR(120, "wait unknown, CamOsTsemTimedDown() = %d", ret);
            break;
        }
        pWorkPool->threadWorkCounter++;
        while (DRV_ISP_ThreadWorkPoolGet(pWorkPool, &work) >= 0)
        {
            pWorkPool->threadFuncCounter++;
            work.fpCB(work.pData, work.pParam);
        }
    }
    ISP_INF(124, "terminal work thread by manually\n");
    return NULL;
}

int DRV_ISP_ThreadWorkPoolInit(ISP_ThreadWorkPool_t *pWorkPool)
{
    CamOsRet_e ret;
    CamOsThreadAttrb_t threadAttr;

    memset(&threadAttr, 0, sizeof(threadAttr));
    if (pWorkPool == NULL || CamOsSpinInit(&pWorkPool->lock) != CAM_OS_OK || CamOsTsemInit(&pWorkPool->sem, 0) != CAM_OS_OK)
    {
        return -1;
    }
    CamOsAtomicSet(&pWorkPool->workNum, 0);
    CamOsMemset(pWorkPool->work, 0, sizeof(pWorkPool->work));
    threadAttr.nPriority = pWorkPool->priority;
    if (threadAttr.nPriority == 0)
    {
        threadAttr.nPriority = 99;
    }
    threadAttr.nStackSize = pWorkPool->stackSize;
    if (threadAttr.nStackSize == 0)
    {
        threadAttr.nStackSize = 0x1400;
    }
    threadAttr.szName = "IspThreadWorkPool";
    ret = CamOsThreadCreate(&pWorkPool->thread, &threadAttr, DRV_ISP_ThreadWorkPoolProc, pWorkPool);
    if (ret != (int)CAM_OS_OK)
    {
        ISP_ERR(176, "create work pool thread fail, ret=%d\n", ret);
    }
    return 0;
}

int DRV_ISP_ThreadWorkPoolDeinit(ISP_ThreadWorkPool_t *pWorkPool)
{
    if (pWorkPool == NULL)
    {
        return -1;
    }
    CamOsTsemUp(&pWorkPool->sem);
    if (pWorkPool->thread != NULL)
    {
        CamOsThreadStop(pWorkPool->thread);
        pWorkPool->thread = NULL;
    }
    CamOsTsemDeinit(&pWorkPool->sem);
    CamOsSpinDeinit(&pWorkPool->lock);
    return 0;
}

void DRV_ISP_ThreadWookPoolFlush(ISP_ThreadWorkPool_t *pWorkPool)
{
    CamOsSpinLockIrqSave(&pWorkPool->lock);
    CamOsAtomicSet(&pWorkPool->workNum, 0);
    pWorkPool->wIdx = 0;
    pWorkPool->rIdx = 0;
    CamOsMemset(pWorkPool->work, 0, sizeof(pWorkPool->work));
    CamOsSpinUnlockIrqRestore(&pWorkPool->lock);
}

ISP_IrqStatus_e DRV_ISP_Isr(u32 dev, ISP_IrqMode_e mode)
{
    int i;
    ISP_IrqStatus_e irqStatus;
    ISP_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    void *pParam;
    ISP_Device_t *pDev;
    bool callBackStatus[8] = {false};
    ISP_IrqWqParam_t irqParam;
    u64 isrStatusWq;

    irqStatus = E_ISP_IRQ_STATUS_NONE;
    irqParam.value = 0;
    isrStatusWq = 0;
    pDev = gp_ispModule->ispHwDev[dev];
    HAL_ISP_Isr(pDev->halHnd, mode, &irqParam.value, &isrStatusWq, &irqStatus);
    pParam = irqParam.pParam;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IRQ_INFO))
    {
        ISP_INF(232, "paramWq=0x%x, statusWq=0x%llx, status=0x%x\n", (u32)irqParam.value, isrStatusWq, irqStatus);
    }
    if (isrStatusWq & ISP_ISR_RESULT_FRAME_START)
    {
        callBackStatus[E_ISP_CALLBACK_TYPE_FRAME_START] = true;
    }
    if (isrStatusWq & ISP_ISR_RESULT_FRAME_DONE)
    {
        callBackStatus[E_ISP_CALLBACK_TYPE_FRAME_DONE] = true;
    }
    if (isrStatusWq & ISP_ISR_RESULT_BE_FRAME_DONE)
    {
        callBackStatus[E_ISP_CALLBACK_TYPE_BE_FRAME_DONE] = true;
    }
    if ((irqStatus & (E_ISP_IRQ_STATUS_OVERFLOW | E_ISP_IRQ_STATUS_FIFOFULL)) != E_ISP_IRQ_STATUS_NONE)
    {
        if (pDev->fifofullStatus.inProcess)
        {
            irqStatus &= ~(E_ISP_IRQ_STATUS_OVERFLOW | E_ISP_IRQ_STATUS_FIFOFULL);
        }
        else
        {
            if (isrStatusWq & ISP_ISR_RESULT_OVERFLOW)
            {
                pDev->fifofullStatus.eType = irqParam.field.fifoFullType;
                pDev->fifofullStatus.afifoId = -1;
            }
            else
            {
                pDev->fifofullStatus.eType = E_ISP_FIFOFULL_TYPE_AFIFO;
                for (i = 0; i < 4; i++)
                {
                    if (isrStatusWq & (ISP_ISR_RESULT_P0_FIFO_FULL << i))
                    {
                        pDev->fifofullStatus.afifoId = i;
                        break;
                    }
                }
            }
            callBackStatus[E_ISP_CALLBACK_TYPE_FIFO_FULL] = true;
            pDev->fifofullStatus.inProcess = true;
            pParam = &pDev->fifofullStatus;
            ISP_WRN(284, "fifofull type=%d, afifoId=%d\n", pDev->fifofullStatus.eType, pDev->fifofullStatus.afifoId);
        }
    }
    if (irqStatus & E_ISP_IRQ_STATUS_SKIP_FRAME)
    {
        callBackStatus[E_ISP_CALLBACK_TYPE_SKIP_FRAME] = true;
        pParam = (void *)(u32)irqParam.field.skipType;
    }
    if (irqStatus & E_ISP_IRQ_STATUS_WAIT_FRAME)
    {
        callBackStatus[E_ISP_CALLBACK_TYPE_WAIT_FRAME] = true;
    }
    for (i = 0; i < 8; i++)
    {
        fpCB = pDev->callbackParam[i].fpCB;
        pData = pDev->callbackParam[i].pData;
        if (callBackStatus[i] && fpCB != NULL && pData != NULL && DRV_ISP_ThreadWqAdd(&pDev->threadWorkPool, fpCB, pData, pParam) == -1)
        {
            ISP_ERR(315, "add callback:%d fail, fpCB:0x%px, pData:0x%px, (workNum:%d,max:%d), workCnt:%d, funCnt:%d, timeoutCnt:%d\n", i, fpCB, pData, CamOsAtomicRead(&pDev->threadWorkPool.workNum), 32, pDev->threadWorkPool.threadWorkCounter, pDev->threadWorkPool.threadFuncCounter, pDev->threadWorkPool.threadTimeoutCounter);
        }
    }
    return irqStatus;
}

int DRV_ISP_IrqShowInts(u32 dev, char *pBuf, u32 len)
{
    HAL_ISP_HANDLE halHnd;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(332, "null pointer err\n");
        return -1;
    }
    halHnd = gp_ispModule->ispHwDev[dev]->halHnd;
    if (halHnd != NULL)
    {
        return HAL_ISP_IrqShowInts(halHnd, pBuf, len);
    }
    ISP_ERR(334, "null pointer err\n");
    return -1;
}

void DRV_ISP_IsrCbSensorLineCntHit(void *data, void *param)
{
    ISP_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    ISP_Device_t *pDev;

    if (data == NULL)
    {
        ISP_ERR(352, "null param\n");
        return;
    }
    pDev = gp_ispModule->ispHwDev[0];
    fpCB = pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].fpCB;
    pData = pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].pData;
    pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].param = *(u32 *)data;
    if (fpCB != NULL && pData != NULL && DRV_ISP_ThreadWqAdd(&pDev->threadWorkPool, fpCB, pData, &pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].param) == -1)
    {
        ISP_ERR(365, "sensor isr add wq fail, fpCB:0x%px, pData:0x%px, (workNum:%d,max:%d), workCnt:%d, funCnt:%d, timeoutCnt:%d\n", fpCB, pData, CamOsAtomicRead(&pDev->threadWorkPool.workNum), 32, pDev->threadWorkPool.threadWorkCounter, pDev->threadWorkPool.threadFuncCounter, pDev->threadWorkPool.threadTimeoutCounter);
    }
}
