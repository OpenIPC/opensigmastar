#include <linux/stddef.h>

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_private.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

#define IPU_LOG_DONE_LOOP_COUNT 8000
#define IPU_LOG_INT_DONE        0x4
#define IPU_LOG_BUFFER_FULL     0x8

static void _waitIpuLogDone(uint32_t dev_id)
{
    ipu_dev *pDev = _gpstDev;
    int LoopCount = IPU_LOG_DONE_LOOP_COUNT;

    while (LoopCount--)
    {
        if (HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_sts)->ipu_log_dma_sts & IPU_LOG_INT_DONE)
        {
            HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_int_clr)->ipu_log_dma_int_clr = 1;
            break;
        }
    }
}

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t dev_id = pdev_param->dev_id;

    if (plog_param->addr_param[dev_id].size == 0)
        return;

    Hal_Ipu_ClearL2Mem(dev_id);
    Hal_Ipu_ClearBiasMem(dev_id);
    HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_rst)->ipu_log_dma_rst = 1;
    HAL_IPU_REG(pDev->ipu_ctrl[dev_id], inst_dec_misc_ctrl)->inst_dec_log_en = 1;
    HAL_IPU_REG(pDev->ipu_ctrl[dev_id], inst_dec_misc_ctrl)->inst_dec_engine_log_en = plog_param->ipu_ctrl_crc_cfg;
    HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_buf_addr)->ipu_log_dma_buf_addr = plog_param->addr_param[dev_id].addr;
    HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_buf_depth)->ipu_log_dma_buf_depth = plog_param->addr_param[dev_id].size;
    HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_start)->ipu_log_start = 1;
}

uint32_t Hal_Ipu_GetLogBufferFullStatus(uint32_t dev_id)
{
    return HAL_IPU_REG(_gpstDev->ipu_log[dev_id], ipu_log_dma_sts)->ipu_log_dma_sts & IPU_LOG_BUFFER_FULL;
}

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param)
{
    ipu_dev *pDev = _gpstDev;

    if (plog_param->addr_param[dev_id].size == 0)
        return;

    HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_stop)->ipu_log_stop = 1;
    _waitIpuLogDone(dev_id);
    plog_param->addr_param[dev_id].used_size = HAL_IPU_REG(pDev->ipu_log[dev_id], ipu_log_dma_buf_wptr)->ipu_log_dma_buf_wptr << 4;
}
