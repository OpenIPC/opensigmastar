#include "isp_macros.h"

int DRV_ISP_CmdqRegWrite(u32 dev, ISP_CmdqIf_t *pThis, u32 riuAddr, u16 val)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;
    u32 ret;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(25, "null pointer err\n");
        return -1;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        ret = pCurCmdqHnd->MHAL_CMDQ_WriteRegCmdq(pCurCmdqHnd, riuAddr, val);
        if (ret == 0)
        {
            return 0;
        }
        ISP_ERR(31, "write reg val to cmdq error:%d\n", ret);
        return ret;
    }
    ISP_ERR(26, "null pointer err\n");
    return -1;
}

int DRV_ISP_CmdqRegWriteMask(u32 dev, ISP_CmdqIf_t *pThis, u32 riuAddr, u16 val, u16 mask)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;
    u32 ret;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(41, "null pointer err\n");
        return -1;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        ret = pCurCmdqHnd->MHAL_CMDQ_WriteRegCmdqMask(pCurCmdqHnd, riuAddr, val, mask);
        if (ret == 0)
        {
            return 0;
        }
        ISP_ERR(47, "write reg val mask to cmdq error:%d\n", ret);
        return ret;
    }
    ISP_ERR(42, "null pointer err\n");
    return -1;
}

int DRV_ISP_CmdqRegWriteMaskMulti(u32 dev, ISP_CmdqIf_t *pThis, void *pCmdBuf, u16 size)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;
    MS_U32 ret;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(57, "null pointer err\n");
        return -1;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        ret = pCurCmdqHnd->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCurCmdqHnd, pCmdBuf, size);
        if (ret == 0)
        {
            return 0;
        }
        ISP_ERR(64, "write reg val mask multi to cmdq error:%d\n", ret);
        return ret;
    }
    ISP_ERR(58, "null pointer err\n");
    return -1;
}

int DRV_ISP_CmdqRegPollWait(u32 dev, ISP_CmdqIf_t *pThis, u32 riuAddr, u16 val, u16 mask, u32 timeUs)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;
    u32 ret;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(76, "null pointer err\n");
        return -1;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        ret = pCurCmdqHnd->MHAL_CMDQ_CmdqPollRegBits(pCurCmdqHnd, riuAddr, val, mask, 1);
        if (ret == 0)
        {
            return 0;
        }
        ISP_ERR(82, "set poll reg in cmdq error:%d\n", ret);
        return ret;
    }
    ISP_ERR(77, "null pointer err\n");
    return -1;
}

int DRV_ISP_CmdqRegDelay(u32 dev, ISP_CmdqIf_t *pThis, u32 timeUs)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(93, "null pointer err\n");
        return -1;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        timeUs = pCurCmdqHnd->MHAL_CMDQ_CmdDelay(pCurCmdqHnd, timeUs * 1000);
        if (timeUs == 0)
        {
            return 0;
        }
        ISP_ERR(99, "set delay in cmdq error:%d\n", timeUs);
        return timeUs;
    }
    ISP_ERR(94, "null pointer err\n");
    return -1;
}

int DRV_ISP_CmdqBufModeRegWriteMask(u32 dev, ISP_CmdqIf_t *pThis, u32 riuAddr, u16 val, u16 mask)
{
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdqBuf;
    u32 bufIndex;
    u32 writeIndex;

    if (pDev == NULL)
    {
        ISP_ERR(111, "null pointer err\n");
        return -1;
    }
    if (pDev->cmdqBufPool.poolHnd == NULL)
    {
        ISP_ERR(112, "null pointer err\n");
        return -1;
    }
    bufIndex = pDev->cmdqBufPool.bufIndex;
    writeIndex = pDev->cmdqBufPool.writeIndex[bufIndex];
    if (writeIndex >= pDev->cmdqBufPool.poolSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t))
    {
        ISP_ERR(118, "cmdq buffer write overflow, bufIndex:%d writeIndex:%d, poolSize:%d\n", bufIndex, writeIndex, pDev->cmdqBufPool.poolSize);
        return -1;
    }
    pCmdqBuf = DRV_ISP_BufGetVirtAddr(pDev->cmdqBufPool.bufHnd[bufIndex]);
    pCmdqBuf[writeIndex].u32RegAddr = riuAddr;
    pCmdqBuf[writeIndex].u16RegValue = val;
    pCmdqBuf[writeIndex].u16Mask = mask;
    pDev->cmdqBufPool.writeIndex[bufIndex]++;
    pDev->cmdqBufPool.dirtyStatus[bufIndex] = true;
    return 0;
}

int DRV_ISP_CmdqBufModeRegWrite(u32 dev, ISP_CmdqIf_t *pThis, u32 riuAddr, u16 val)
{
    return DRV_ISP_CmdqBufModeRegWriteMask(dev, pThis, riuAddr, val, 0xffff);
}

int DRV_ISP_CmdqBufModeRegWriteMaskMulti(u32 dev, ISP_CmdqIf_t *pThis, void *pCmdBuf, u16 size)
{
    u32 bufIndex;
    u32 writeIndex;
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdqBuf;
    ISP_Device_t *pDev;
    u32 poolSize;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(145, "null pointer err\n");
        return -1;
    }
    if (pDev->cmdqBufPool.poolHnd != NULL)
    {
        bufIndex = pDev->cmdqBufPool.bufIndex;
        poolSize = pDev->cmdqBufPool.poolSize;
        writeIndex = pDev->cmdqBufPool.writeIndex[bufIndex];
        if (size + writeIndex < poolSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t))
        {
            pCmdqBuf = DRV_ISP_BufGetVirtAddr(pDev->cmdqBufPool.bufHnd[bufIndex]);
            CamOsMemcpy(&pCmdqBuf[writeIndex], pCmdBuf, size * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            pDev->cmdqBufPool.writeIndex[bufIndex] += size;
            pDev->cmdqBufPool.dirtyStatus[bufIndex] = true;
            return 0;
        }
        ISP_ERR(152, "cmdq buffer write overflow, bufIndex:%d writeIndex:%d, poolSize:%d\n", bufIndex, writeIndex, poolSize);
        return -1;
    }
    ISP_ERR(146, "null pointer err\n");
    return -1;
}

void DRV_ISP_CmdqClearStatus(u32 dev)
{
    ISP_HalHandle_t *hnd;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(224, "null pointer err\n");
        return;
    }
    hnd = gp_ispModule->ispHwDev[dev]->halHnd;
    if (hnd != NULL)
    {
        HAL_ISP_CmdqIrqForceTrigger(hnd, E_ISP_CMDQ_IRQ_IDLE, false);
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_IDLE0, false);
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_ISP_BUSY_RISING, false);
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_DMA420_DONE, false);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_IDLE);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_IDLE0);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_ISP_BUSY_RISING);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_DMA420_DONE);
        return;
    }
    ISP_ERR(225, "null pointer err\n");
}

static int _DRV_ISP_CmdqAllocBuffer(u32 dev)
{
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];
    char strName[] = "cmdq_mem";
    u32 bufSize[1] = {0};
    int ret;

    if (pDev == NULL)
    {
        ISP_ERR(173, "null pointer err\n");
        return -1;
    }
    HAL_ISP_CmdqGetBufferSizePerFrame(bufSize, 1);
    pDev->cmdqBufPool.poolSize = bufSize[0];
    pDev->cmdqBufPool.bufInfo.size = bufSize[0] * 2;
    pDev->cmdqBufPool.bufInfo.cache = true;
    ret = DRV_ISP_AllocLocalBuffer(dev, &pDev->memAlloc, strName, &pDev->cmdqBufPool.bufInfo);
    if (ret != 0)
    {
        ISP_ERR(185, "alloc mem for cmdq bufer mode fail, ret=%d\n", ret);
        return -1;
    }
    pDev->cmdqBufPool.poolHnd = DRV_ISP_BufPoolInit(2, pDev->cmdqBufPool.poolSize, pDev->cmdqBufPool.bufInfo.phyAddr, pDev->cmdqBufPool.bufInfo.virtAddr, pDev->cmdqBufPool.bufInfo.miuAddr);
    if (pDev->cmdqBufPool.poolHnd == NULL)
    {
        DRV_ISP_FreeLocalBuffer(dev, &pDev->memAlloc, &pDev->cmdqBufPool.bufInfo);
        ISP_ERR(195, "init buf pool for cmdq bufer mode fail\n");
        return -1;
    }
    return 0;
}

int DRV_ISP_CmdqInit(u32 dev)
{
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];

    if (pDev == NULL)
    {
        ISP_ERR(265, "null pointer err\n");
        return -1;
    }
    DRV_ISP_CmdqClearStatus(dev);
    if (_DRV_ISP_CmdqAllocBuffer(dev) != 0)
    {
        return -1;
    }
    if (pDev->cmdqBufPool.poolHnd != NULL)
    {
        DRV_ISP_BufPoolFlush(pDev->cmdqBufPool.poolHnd);
    }
    pDev->cmdqBufPool.dbgWriteMaxNum = 0;
    pDev->cmdqBufPool.bufIndex = 0;
    pDev->cmdqBufPool.bufHnd[0] = NULL;
    pDev->cmdqBufPool.bufHnd[1] = NULL;
    pDev->cmdqBufPool.writeIndex[0] = 0;
    pDev->cmdqBufPool.writeIndex[1] = 0;
    pDev->cmdqBufPool.dirtyStatus[0] = false;
    pDev->cmdqBufPool.dirtyStatus[1] = false;
    return 0;
}

static int _DRV_ISP_CmdqReleaseBuffer(u32 dev)
{
    ISP_Device_t *pDev;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(206, "null pointer err\n");
        return -1;
    }
    if (pDev->cmdqBufPool.poolHnd != NULL)
    {
        DRV_ISP_BufPoolRelease(pDev->cmdqBufPool.poolHnd);
    }
    pDev->cmdqBufPool.poolHnd = NULL;
    pDev->cmdqBufPool.poolSize = 0;
    DRV_ISP_FreeLocalBuffer(dev, &pDev->memAlloc, &pDev->cmdqBufPool.bufInfo);
    return 0;
}

int DRV_ISP_CmdqDeInit(u32 dev)
{
    DRV_ISP_CmdqClearStatus(dev);
    return _DRV_ISP_CmdqReleaseBuffer(dev);
}

int DRV_ISP_CmdqReset(u32 dev)
{
    return 0;
}

u32 DRV_ISP_CmdqGetBufferSizePerFrame(u32 *buf, u32 num)
{
    return HAL_ISP_CmdqGetBufferSizePerFrame(buf, num);
}

int DRV_ISP_CmdqGetBuffer(u32 dev)
{
    void *pBufHnd;
    int ret;
    u32 bufIndex;
    u32 writeIndex;
    void *pBakBuf;
    void *pNewBuf;
    ISP_Device_t *pDev;
    void *hnd;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(346, "null pointer err\n");
        return -1;
    }
    bufIndex = pDev->cmdqBufPool.bufIndex;
    pBufHnd = pDev->cmdqBufPool.bufHnd[bufIndex];
    writeIndex = pDev->cmdqBufPool.writeIndex[bufIndex];
    if (pDev->cmdqBufPool.poolHnd != NULL)
    {
        if (writeIndex == 0)
        {
            pBakBuf = NULL;
        }
        else
        {
            if (pBufHnd == NULL)
            {
                writeIndex = 0;
                pBakBuf = NULL;
            }
            else
            {
                pBakBuf = DRV_ISP_BufGetVirtAddr(pBufHnd);
                if (pBakBuf == NULL)
                {
                    writeIndex = 0;
                }
            }
            pDev->cmdqBufPool.writeIndex[bufIndex] = 0;
        }
        hnd = pDev->cmdqBufPool.poolHnd;
        if (pBufHnd == NULL)
        {
            pBufHnd = DRV_ISP_BufPoolGet(hnd);
        }
        else
        {
            bufIndex = (bufIndex + 1) & 1;
            pBufHnd = DRV_ISP_BufPoolForceGet(hnd);
        }
        if (pBufHnd == NULL)
        {
            ret = -1;
            writeIndex = 0;
        }
        else
        {
            pNewBuf = DRV_ISP_BufGetVirtAddr(pBufHnd);
            if (pBakBuf != NULL)
            {
                ret = 0;
                if (pNewBuf == NULL)
                {
                    pDev->cmdqBufPool.bufIndex = bufIndex;
                    pDev->cmdqBufPool.bufHnd[bufIndex] = pBufHnd;
                    pDev->cmdqBufPool.writeIndex[bufIndex] = writeIndex;
                    return ret;
                }
                CamOsMemcpy(pNewBuf, pBakBuf, writeIndex << 3);
            }
            ret = 0;
        }
        pDev->cmdqBufPool.bufIndex = bufIndex;
        pDev->cmdqBufPool.bufHnd[bufIndex] = pBufHnd;
        pDev->cmdqBufPool.writeIndex[bufIndex] = writeIndex;
        return ret;
    }
    ISP_ERR(353, "invalid cmdq buf pool\n");
    return -1;
}

int DRV_ISP_CmdqKickOffBuffer(u32 dev)
{
    ISP_Device_t *pDev;
    ISP_CmdqBufPoolInfo_t *pPool;
    u32 bufIndex;
    u32 writeIndex;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(407, "null pointer err\n");
        return -1;
    }
    pPool = &pDev->cmdqBufPool;
    bufIndex = pPool->bufIndex;
    writeIndex = pPool->writeIndex[bufIndex];
    if (pDev->pCurCmdqHnd != NULL && writeIndex != 0)
    {
        pDev->pCurCmdqHnd->MHAL_CMDQ_WriteRegCmdqMaskMulti(pDev->pCurCmdqHnd, (MHAL_CMDQ_MultiCmdBufMask_t *)DRV_ISP_BufGetVirtAddr(pPool->bufHnd[bufIndex]), (MS_U16)writeIndex);
    }
    pPool->writeIndex[bufIndex] = 0;
    pPool->dbgWriteMaxNum = IQ_MAX(pPool->dbgWriteMaxNum, writeIndex);
    return 0;
}

int DRV_ISP_CmdqGetService(u32 dev)
{
    return 0;
}

int DRV_ISP_CmdqPutService(u32 dev)
{
    return 0;
}

int DRV_ISP_CmdqSwitchMode(u32 dev, ISP_CmdqMode_e mode, MHAL_CMDQ_CmdqInterface_t *pNewCmdqHnd)
{
    ISP_CmdqIf_t *pCmdqIf;
    ISP_Device_t *pDev;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(505, "null pointer err\n");
        return -1;
    }
    if (mode == E_ISP_CMDQ_MODE_BUF && DRV_ISP_CmdqGetBuffer(dev) == -1)
    {
        mode = E_ISP_CMDQ_MODE_CMD;
    }
    if (pNewCmdqHnd == NULL)
    {
        mode = E_ISP_CMDQ_MODE_RIU;
    }
    pCmdqIf = &pDev->regCmdIf;
    switch (mode)
    {
        case E_ISP_CMDQ_MODE_RIU:
            CamOsMemset(&pDev->regCmdIf, 0, sizeof(ISP_CmdqIf_t));
            pNewCmdqHnd = NULL;
            pCmdqIf = NULL;
            break;
        case E_ISP_CMDQ_MODE_CMD:
            pDev->regCmdIf.RegW = DRV_ISP_CmdqRegWrite;
            pDev->regCmdIf.RegWM = DRV_ISP_CmdqRegWriteMask;
            pDev->regCmdIf.RegWMaskMulti = DRV_ISP_CmdqRegWriteMaskMulti;
            pDev->regCmdIf.RegPollWait = DRV_ISP_CmdqRegPollWait;
            pDev->regCmdIf.CmdDelay = DRV_ISP_CmdqRegDelay;
            break;
        case E_ISP_CMDQ_MODE_BUF:
            pDev->regCmdIf.RegW = DRV_ISP_CmdqBufModeRegWrite;
            pDev->regCmdIf.RegWM = DRV_ISP_CmdqBufModeRegWriteMask;
            pDev->regCmdIf.RegWMaskMulti = DRV_ISP_CmdqBufModeRegWriteMaskMulti;
            pDev->regCmdIf.RegPollWait = NULL;
            pDev->regCmdIf.CmdDelay = NULL;
            break;
        default:
            ISP_ERR(546, "unsupport cmdq mode:%d\n", mode);
            return -1;
    }
    pDev->lastCmdqMode = pDev->cmdqMode;
    pDev->pLastCmdqHnd = pDev->pCurCmdqHnd;
    pDev->cmdqMode = mode;
    pDev->pCurCmdqHnd = pNewCmdqHnd;
    HAL_ISP_CmdqChangeInterface(gp_ispModule->ispHwDev[dev]->halHnd, pCmdqIf);
    return 0;
}

int DRV_ISP_CmdqRestoreMode(u32 dev)
{
    ISP_Device_t *pDev;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev != NULL)
    {
        return DRV_ISP_CmdqSwitchMode(dev, pDev->lastCmdqMode, pDev->pLastCmdqHnd);
    }
    ISP_ERR(569, "null pointer err\n");
    return -1;
}

void DRV_ISP_CmdqDelay(u32 dev, int timeoutNs)
{
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(578, "null pointer err\n");
        return;
    }
    pCurCmdqHnd = gp_ispModule->ispHwDev[dev]->pCurCmdqHnd;
    if (pCurCmdqHnd != NULL)
    {
        pCurCmdqHnd->MHAL_CMDQ_CmdDelay(pCurCmdqHnd, timeoutNs);
        return;
    }
    ISP_ERR(580, "null pointer err\n");
}

void DRV_ISP_CmdqAddWaitEvent(u32 dev, ISP_CmdqIrqEvent_e event, bool clearStatus, bool realtimeMode)
{
    ISP_Device_t *pDev;
    MHAL_CMDQ_EventId_e triggerBusId;
    int idleBusId;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(590, "null pointer err\n");
        return;
    }
    if (pDev->pCurCmdqHnd != NULL)
    {
        triggerBusId = HAL_ISP_CmdqGetTriggerBusId(pDev->halHnd, event);
        if ((int)triggerBusId < 0)
        {
            ISP_ERR(597, "get cmdq trigger bus id fail, id:%d\n", triggerBusId);
            return;
        }
        if (clearStatus)
        {
            HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, event);
        }
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, event, false);
        HAL_ISP_CmdqIrqMask(gp_ispModule->ispHwDev[dev]->halHnd, event, false);
        pDev->pCurCmdqHnd->MHAL_CMDQ_CmdqAddWaitEventCmd(pDev->pCurCmdqHnd, triggerBusId);
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, event, false);
        HAL_ISP_CmdqIrqMask(gp_ispModule->ispHwDev[dev]->halHnd, event, true);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, event);
        if (!realtimeMode)
        {
            return;
        }
        if (event != E_ISP_CMDQ_IRQ_IDLE && event != E_ISP_CMDQ_IRQ_DMA420_DONE)
        {
            return;
        }
        idleBusId = HAL_ISP_CmdqGetTriggerBusId(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_IDLE);
        if (idleBusId != HAL_ISP_CmdqGetTriggerBusId(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_DMA420_DONE))
        {
            return;
        }
        if (event == E_ISP_CMDQ_IRQ_IDLE)
        {
            HAL_ISP_CmdqIrqMask(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_DMA420_DONE, false);
            return;
        }
        HAL_ISP_CmdqIrqMask(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_IDLE, false);
        return;
    }
    ISP_ERR(592, "null pointer err\n");
}
