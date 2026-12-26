#include "isp_macros.h"

u32 HAL_ISP_IrqGetSgdmaMiscEvent(HAL_ISP_HANDLE hnd, ISP_IrqBit_e irqBit)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *pSgrdma;

    if (irqBit == E_INT3_RDMA1_MISC)
    {
        pSgrdma = (hal_reg_isp_sgwdma *)handle->isp_rdma_cfg[0].sgrdma[1];
    }
    else if (irqBit == E_INT7_WDMA_IMG_MISC)
    {
        pSgrdma = handle->isp_dma420_cfg.wdma.sgwdma[0];
    }
    else
    {
        if (irqBit != E_INT3_RDMA0_MISC)
        {
            return 0;
        }
        pSgrdma = (hal_reg_isp_sgwdma *)handle->isp_rdma_cfg[0].sgrdma[0];
    }
    return pSgrdma->reg_wevent_status;
}

void HAL_ISP_IrqClearSgdmaMiscEvent(HAL_ISP_HANDLE hnd, ISP_IrqBit_e irqBit, u16 clearBit)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *pSgrdma;
    volatile hal_reg_isp_sgwdma *pSgwdma;

    if (irqBit == E_INT3_RDMA1_MISC)
    {
        pSgrdma = handle->isp_rdma_cfg[0].sgrdma[1];
    }
    else
    {
        if (irqBit == E_INT7_WDMA_IMG_MISC)
        {
            pSgwdma = handle->isp_dma420_cfg.wdma.sgwdma[0];
            pSgwdma->reg_wevent_clr = (u8)(1 << clearBit) | pSgwdma->reg_wevent_clr;
            return;
        }
        if (irqBit != E_INT3_RDMA0_MISC)
        {
            return;
        }
        pSgrdma = handle->isp_rdma_cfg[0].sgrdma[0];
    }
    pSgrdma->reg_revent_clr = (u8)(1 << clearBit) | pSgrdma->reg_revent_clr;
}

int HAL_ISP_IrqCheckIrqMapStatus(void *pArgs, void *pData)
{
    ISP_IrqArgs_t *args = pArgs;
    ISP_IrqItem_t *irq = pData;
    ISP_IrqParam_t *param = (ISP_IrqParam_t *)args->isrParamWq;
    volatile hal_reg_isp_sgrdma *pSgrdma;

    switch (irq->bit)
    {
        case E_INT1_ISP_FRAME_DONE:
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_FRAMEDONE;
            break;
        case E_INT1_P0_ISPIF_VSYNC:
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_VSYNC;
            break;
        case E_INT1_P0_FIFO_FULL:
            *args->isrResultWq |= ISP_ISR_RESULT_P0_FIFO_FULL;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_FIFOFULL;
            break;
        case E_INT1_P1_FIFO_FULL:
            *args->isrResultWq |= ISP_ISR_RESULT_P1_FIFO_FULL;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_FIFOFULL;
            break;
        case E_INT1_P2_FIFO_FULL:
            *args->isrResultWq |= ISP_ISR_RESULT_P2_FIFO_FULL;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_FIFOFULL;
            break;
        case E_INT1_P3_FIFO_FULL:
            *args->isrResultWq |= ISP_ISR_RESULT_P3_FIFO_FULL;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_FIFOFULL;
            break;
        case E_INT2_ISP_BE_FRAME_DONE:
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_BE_FRAMEDONE;
            break;
        case E_INT3_RDMA0_MISC:
            pSgrdma = ((ISP_HalHandle_t *)args->hnd)->isp_rdma_cfg[0].sgrdma[0];
            if (pSgrdma->reg_revent_status & 0x40)
            {
                *args->isrMapStatus |= E_ISP_IRQ_STATUS_CRC_FAIL;
                pSgrdma->reg_revent_clr |= 0x40;
            }
            break;
        case E_INT10_IPU_TO_BE_WAIT_FRAME:
        case E_INT10_FE_TO_BE_WAIT_FRAME:
            *args->isrResultWq |= ISP_ISR_RESULT_WAIT_FRAME;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_WAIT_FRAME;
            break;
        case E_INT10_IPU_TO_BE_SKIP_FRAME:
            *args->isrResultWq |= ISP_ISR_RESULT_SKIP_FRAME;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_SKIP_FRAME;
            param->skipType = 1;
            break;
        case E_INT10_FE_TO_BE_SKIP_FRAME:
            *args->isrResultWq |= ISP_ISR_RESULT_SKIP_FRAME;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_SKIP_FRAME;
            param->skipType = 0;
            break;
        case E_INT10_IPU_TO_BE_OVERFLOW:
            *args->isrResultWq |= ISP_ISR_RESULT_OVERFLOW;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_OVERFLOW;
            param->fifoFullType = E_ISP_FIFOFULL_TYPE_IPU_TO_BE;
            break;
        case E_INT10_FE_TO_BE_OVERFLOW:
            *args->isrResultWq |= ISP_ISR_RESULT_OVERFLOW;
            *args->isrMapStatus |= E_ISP_IRQ_STATUS_OVERFLOW;
            param->fifoFullType = E_ISP_FIFOFULL_TYPE_FE_TO_BE;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_ISP_IrqGeneralAction(void *pArgs, void *pData)
{
    ISP_IrqArgs_t *args = pArgs;
    ISP_IrqItem_t *irq = pData;
    ISP_HalHandle_t *handle = args->hnd;
    ISP_IrqParam_t *param = (ISP_IrqParam_t *)args->isrParamWq;
    u16 debugFenceId;

    HAL_ISP_IrqCheckIrqMapStatus(args, irq);
    if (irq->bit == E_INT1_P0_ISPIF_VSYNC)
    {
        debugFenceId = HAL_ISP_GetDebugFenceId(handle, 0);
        param->curChn = debugFenceId;
        param->runMode = HAL_ISP_GetRunMode(handle, debugFenceId);
        *args->isrResultWq |= ISP_ISR_RESULT_FRAME_START;
    }
    if (irq->bit == E_INT1_ISP_FRAME_DONE)
    {
        *args->isrResultWq |= ISP_ISR_RESULT_FRAME_DONE;
    }
    if (irq->bit == E_INT2_ISP_BE_FRAME_DONE)
    {
        param->doneChn = HAL_ISP_GetDebugFenceId(handle, 7);
        param->idle = (handle->isp0_cfg->reg_irq_raw_status >> 10) & 1;
        param->feLine = handle->isp_ai_ring_cfg->reg_fe0_ipu_line_cnt;
        *args->isrResultWq |= ISP_ISR_RESULT_BE_FRAME_DONE;
    }
    return 0;
}

int HAL_ISP_IrqFifofullAction(void *pArgs, void *pData)
{
    ISP_IrqItem_t *irq = pData;
    int afifoId;

    switch (irq->bit)
    {
        case E_INT1_P0_FIFO_FULL:
            afifoId = 0;
            break;
        case E_INT1_P1_FIFO_FULL:
            afifoId = 1;
            break;
        case E_INT1_P2_FIFO_FULL:
            afifoId = 2;
            break;
        case E_INT1_P3_FIFO_FULL:
            afifoId = 3;
            break;
        default:
            return -1;
    }
    ISP_ERR(203, "ISP P%d FIFO FULL.\n", afifoId);
    HAL_ISP_IrqCheckIrqMapStatus(pArgs, irq);
    return 0;
}

static ISP_IrqItem_t g_ispIrqList[37] = {
    {.pName = "ISP IF VSYNC", .bit = E_INT1_P0_ISPIF_VSYNC, .bitPre = E_INT1_P0_ISPIF_VSYNC, .fp = HAL_ISP_IrqGeneralAction},
    {.pName = "P0 VIF FS Rising", .bit = E_INT1_ISP_BUSY_RISING_EDGE, .bitPre = E_INT1_P0_ISPIF_VSYNC, .fp = NULL},
    {.pName = "P0 FIFO FULL", .bit = E_INT1_P0_FIFO_FULL, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqFifofullAction},
    {.pName = "P1 FIFO FULL", .bit = E_INT1_P1_FIFO_FULL, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqFifofullAction},
    {.pName = "P2 FIFO FULL", .bit = E_INT1_P2_FIFO_FULL, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqFifofullAction},
    {.pName = "P0 VS ERR", .bit = E_INT1_P0_VSYNC_ERR, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "P1 VS ERR", .bit = E_INT1_P1_VSYNC_ERR, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "WDMA0 DONE", .bit = E_INT5_WDMA0_DONE, .bitPre = E_INT5_WDMA0_DONE, .fp = NULL},
    {.pName = "RDMA0 DONE", .bit = E_INT3_RDMA0_DONE, .bitPre = E_INT3_RDMA0_DONE, .fp = NULL},
    {.pName = "RDMA1 DONE", .bit = E_INT3_RDMA1_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "AE DONE", .bit = E_INT4_AE_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "AWB DONE", .bit = E_INT4_AWB_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "AF DONE", .bit = E_INT4_AF_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "MLOAD DONE", .bit = E_INT4_MENULOAD_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "3DNR REF DONE", .bit = E_INT3_3DNR0_WDMA_REF_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "3DNR HIST DONE", .bit = E_INT3_3DNR0_WDMA_HIST_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "3DNR FRAME DONE", .bit = E_ISP_INT2_MAX, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "TNR DONE", .bit = E_INT3_TNR_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "ROT FRAME DONE", .bit = E_INT2_ROT_RDMA_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "ISP IDLE", .bit = E_INT1_ISP_BUSY_FALLING_EDGE, .bitPre = E_INT1_ISP_BUSY_RISING_EDGE, .fp = NULL},
    {.pName = "FRAME DONE", .bit = E_INT1_ISP_FRAME_DONE, .bitPre = E_INT1_ISP_BUSY_RISING_EDGE, .fp = HAL_ISP_IrqGeneralAction},
    {.pName = "WDMA420 DONE", .bit = E_INT7_WDMA_IMG_DONE, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "RDMA0 MISC", .bit = E_INT3_RDMA0_MISC, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "FE FRAME START", .bit = E_INT7_ISP_FE_FRAME_START, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "BE FRAME START", .bit = E_INT7_ISP_BE_FRAME_START, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqGeneralAction},
    {.pName = "FE FRAME DONE", .bit = E_INT2_ISP_FE_FRAME_DONE, .bitPre = E_INT7_ISP_FE_FRAME_START, .fp = NULL},
    {.pName = "BE FRAME DONE", .bit = E_INT2_ISP_BE_FRAME_DONE, .bitPre = E_INT7_ISP_BE_FRAME_START, .fp = HAL_ISP_IrqGeneralAction},
    {.pName = "FE FRAME IDLE", .bit = E_INT4_ISP_FE_IDLE, .bitPre = E_INT2_ISP_FE_FRAME_DONE, .fp = NULL},
    {.pName = "BE FRAME IDLE", .bit = E_INT4_ISP_BE_IDLE, .bitPre = E_INT2_ISP_BE_FRAME_DONE, .fp = NULL},
    {.pName = "IPU->BE SKIP", .bit = E_INT10_IPU_TO_BE_SKIP_FRAME, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "IPU->BE WAIT", .bit = E_INT10_IPU_TO_BE_WAIT_FRAME, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "IPU->BE OV", .bit = E_INT10_IPU_TO_BE_OVERFLOW, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "IPU->BE BLOCK", .bit = E_INT10_IPU_TO_BE_RDY_FALLING, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
    {.pName = "FE->BE SKIP", .bit = E_INT10_FE_TO_BE_SKIP_FRAME, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "FE->BE WAIT", .bit = E_INT10_FE_TO_BE_WAIT_FRAME, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "FE->BE OV", .bit = E_INT10_FE_TO_BE_OVERFLOW, .bitPre = E_ISP_INT_INVALID, .fp = HAL_ISP_IrqCheckIrqMapStatus},
    {.pName = "FE->BE BLOCK", .bit = E_INT10_FE_TO_BE_RDY_FALLING, .bitPre = E_ISP_INT_INVALID, .fp = NULL},
};

u32 HAL_ISP_IrqGetFrameDoneCount(HAL_ISP_HANDLE hnd, u32 chn)
{
    ISP_IrqHandle_t *irqHandle;
    ISP_HalHandle_t *handle = hnd;

    if (handle == NULL)
    {
        ISP_ERR(272, "null pointer err\n");
        return 0xffffffff;
    }
    irqHandle = handle->irqHnd;
    if (irqHandle == NULL)
    {
        ISP_ERR(274, "null pointer err\n");
        return 0xffffffff;
    }
    return irqHandle->frameDoneCount[chn];
}

int HAL_ISP_IrqShowInts(HAL_ISP_HANDLE hnd, char *pBuf, u32 len)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_IrqHandle_t *irqHandle;
    ISP_IrqItem_t *irq;
    ISP_IrqStatistic_t *irqStatis;
    char *p = pBuf;
    int i;

    if (handle == NULL)
    {
        ISP_ERR(288, "null pointer err\n");
        return -1;
    }
    irqHandle = handle->irqHnd;
    if (irqHandle == NULL)
    {
        ISP_ERR(290, "null pointer err\n");
        return -1;
    }
    p += CamOsSnprintf(p, len, "================== ISP Core %d int info ==================\n", irqHandle->dev);
    for (i = 0; i < 37; i++)
    {
        irq = &irqHandle->irqList[i];
        if (irq->pName == NULL)
        {
            continue;
        }
        irqStatis = &irqHandle->irqStatis[i];
        if (irq->bitPre == E_ISP_INT_INVALID)
        {
            p += CamOsSnprintf(p, pBuf + len - p, "%2d:%-20s: %d\n", i, irq->pName, irqStatis->count);
        }
        else
        {
            p += CamOsSnprintf(p, pBuf + len - p, "%2d:%-20s: %d\t(%d-%d)%d us\n", i, irq->pName, irqStatis->count, irqHandle->map[irq->bitPre], i, irqStatis->frameInterval / 1000);
        }
    }
    p += CamOsSnprintf(p, pBuf + len - p, "\n");
    p += CamOsSnprintf(p, pBuf + len - p, "===========================================================\n");
    return p - pBuf;
}

static void _HAL_ISP_IrqSetRegGroup(ISP_IrqRegAddr_t *pReg, u32 group, volatile void *pBank, u32 offset)
{
    pReg->mask_addr[group] = &ISP_BANK_REG(pBank, offset);
    pReg->force_addr[group] = &ISP_BANK_REG(pBank, offset + 1);
    pReg->clear_addr[group] = &ISP_BANK_REG(pBank, offset + 2);
    pReg->status_addr[group] = &ISP_BANK_REG(pBank, offset + 3);
}

int HAL_ISP_IrqInit(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_IrqHandle_t *irqHandle = NULL;
    ISP_IrqStatistic_t *irqStatis;
    ISP_IrqItem_t *irq;
    int i;

    if (handle == NULL)
    {
        ISP_ERR(367, "null pointer err\n");
        return -1;
    }
    irqHandle = ISP_SYS_MemAlloc(sizeof(ISP_IrqHandle_t));
    if (irqHandle == NULL)
    {
        ISP_ERR(372, "can't alloc mem for irq handle\n");
        return -1;
    }
    irqStatis = ISP_SYS_MemAlloc(37 * sizeof(ISP_IrqStatistic_t));
    if (irqStatis == NULL)
    {
        ISP_ERR(379, "can't alloc mem for irq statis\n");
        ISP_SYS_MemRelease(&irqHandle);
        return -1;
    }
    CamOsMemset(irqStatis, 0, 37 * sizeof(ISP_IrqStatistic_t));
    handle->irqHnd = irqHandle;
    irqHandle->dev = handle->dev;
    irqHandle->irqStatis = irqStatis;
    irqHandle->irqList = g_ispIrqList;
    for (i = 0; i < 8; i++)
    {
        _HAL_ISP_IrqSetRegGroup(&irqHandle->reg, i, handle->isp0_cfg, 0x28 + i * 4);
    }
    _HAL_ISP_IrqSetRegGroup(&irqHandle->reg, 8, handle->isp_ldc_cfg, 0x10);
    _HAL_ISP_IrqSetRegGroup(&irqHandle->reg, 9, handle->isp_ai_ring_cfg, 0x50);
    _HAL_ISP_IrqSetRegGroup(&irqHandle->reg, 10, handle->isp_ai_ring_cfg, 0x54);
    for (i = 0; i < 11; i++)
    {
        *irqHandle->reg.mask_addr[i] = 0xffff;
        *irqHandle->reg.force_addr[i] = 0;
        *irqHandle->reg.clear_addr[i] = 0xffff;
    }
    for (i = 0; i < 37; i++)
    {
        irq = &irqHandle->irqList[i];
        if (irq->bit >= E_ISP_INT_INVALID || irq->bitPre > E_ISP_INT_INVALID)
        {
            ISP_ERR(454, "init dev:%d irq:%d failed, bit:%d, bitPre:%d\n", irqHandle->dev, i, irq->bit, irq->bitPre);
            return -1;
        }
        *irqHandle->reg.mask_addr[irq->bit >> 4] &= ~(1 << (irq->bit & 0xf));
        irqHandle->map[irq->bit] = i;
    }
    return 0;
}

int HAL_ISP_IrqDeinit(HAL_ISP_HANDLE hnd)
{
    u32 i;
    ISP_HalHandle_t *handle = hnd;
    ISP_IrqHandle_t *irqHandle;

    if (handle == NULL)
    {
        ISP_ERR(472, "null pointer err\n");
        return -1;
    }
    irqHandle = handle->irqHnd;
    if (irqHandle == NULL)
    {
        ISP_ERR(474, "null pointer err\n");
        return -1;
    }
    for (i = 0; i < 11; i++)
    {
        *irqHandle->reg.mask_addr[i] = 0xffff;
        *irqHandle->reg.force_addr[i] = 0;
        *irqHandle->reg.clear_addr[i] = 0xffff;
    }
    if (irqHandle->irqStatis != NULL)
    {
        ISP_SYS_MemRelease(&irqHandle->irqStatis);
    }
    ISP_SYS_MemRelease(&irqHandle);
    return 0;
}

int HAL_ISP_IrqSetEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_IrqHandle_t *irqHandle;
    ISP_IrqItem_t *irq;
    int i;

    if (handle == NULL)
    {
        ISP_ERR(501, "null pointer err\n");
        return -1;
    }
    irqHandle = handle->irqHnd;
    if (irqHandle == NULL)
    {
        ISP_ERR(503, "null pointer err\n");
        return -1;
    }
    if (enable)
    {
        for (i = 0; i < 37; i++)
        {
            irq = &irqHandle->irqList[i];
            *irqHandle->reg.clear_addr[irq->bit >> 4] |= 1 << (irq->bit & 0xf);
            *irqHandle->reg.mask_addr[irq->bit >> 4] &= ~(1 << (irq->bit & 0xf));
        }
    }
    else
    {
        for (i = 0; i < 11; i++)
        {
            *irqHandle->reg.mask_addr[i] = 0xffff;
            *irqHandle->reg.force_addr[i] = 0;
            *irqHandle->reg.clear_addr[i] = 0xffff;
        }
    }
    return 0;
}

int HAL_ISP_Isr(HAL_ISP_HANDLE hnd, ISP_IrqMode_e mode, unsigned long *pIsrParamWq, u64 *pIsrResultWq, ISP_IrqStatus_e *pStatus)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_IrqHandle_t *irqHandle = handle->irqHnd;
    ISP_IrqArgs_t args;
    ISP_IrqItem_t *irq;
    ISP_IrqStatistic_t *irqStatis;
    ISP_IrqStatistic_t *preStatis;
    int i;

    args.dev = 0;
    args.hnd = handle;
    args.irqHandle = irqHandle;
    args.isrResultWq = pIsrResultWq;
    args.isrMapStatus = pStatus;
    args.isrParamWq = pIsrParamWq;
    for (i = 0; i < 11; i++)
    {
        irqHandle->status[i] = *irqHandle->reg.status_addr[i];
        irqHandle->status[i] &= ~*irqHandle->reg.mask_addr[i];
    }
    for (i = 0; i < 37; i++)
    {
        irq = &irqHandle->irqList[i];
        if (!((irqHandle->status[irq->bit >> 4] >> (irq->bit & 0xf)) & 1))
        {
            continue;
        }
        irqHandle->irqStatis[i].count++;
        if (irq->bitPre != E_ISP_INT_INVALID)
        {
            irqStatis = &irqHandle->irqStatis[i];
            CamOsGetMonotonicTime(&irqStatis->curTimeStamp);
            if (irq->bit == irq->bitPre)
            {
                if (irqStatis->curTimeStamp.nNanoSec != 0 && irqStatis->prevTimeStamp.nNanoSec != 0)
                {
                    irqStatis->frameInterval = CamOsTimeDiff(&irqStatis->prevTimeStamp, &irqStatis->curTimeStamp, CAM_OS_TIME_DIFF_NS);
                }
                else
                {
                    irqStatis->frameInterval = 0;
                }
            }
            else if (irqStatis->curTimeStamp.nNanoSec != 0)
            {
                preStatis = &irqHandle->irqStatis[irqHandle->map[irq->bitPre]];
                if (preStatis->curTimeStamp.nNanoSec != 0)
                {
                    irqStatis->frameInterval = CamOsTimeDiff(&preStatis->curTimeStamp, &irqStatis->curTimeStamp, CAM_OS_TIME_DIFF_NS);
                }
            }
            CamOsMemcpy(&irqStatis->prevTimeStamp, &irqStatis->curTimeStamp, sizeof(CamOsTimespec_t));
        }
        if (irq->fp != NULL)
        {
            irq->fp(&args, irq);
        }
        *irqHandle->reg.force_addr[irq->bit >> 4] &= ~(1 << (irq->bit & 0xf));
        *irqHandle->reg.clear_addr[irq->bit >> 4] |= 1 << (irq->bit & 0xf);
    }
    return 0;
}
