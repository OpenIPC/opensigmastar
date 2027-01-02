#include <linux/stddef.h>

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_private.h"
#include "../../../../../include/hal_ipu_public.h"

#define IPU_LOG_DONE_LOOP_COUNT 8000
#define IPU_LOG_INT_DONE        0x4
#define IPU_LOG_BUFFER_FULL     0x8

static void _waitIpuLogDone(uint32_t dev_id)
{
    int iVar1;

    iVar1 = 0x1f41;
    do
    {
        iVar1 = iVar1 + -1;
        if (iVar1 == 0)
            return;
    } while (-1 < (int)(_gpstDev->ipu_log[dev_id]->ipu_log_dma_sts << 0x1d));
    _gpstDev->ipu_log[dev_id]->ipu_log_dma_int_clr = 1;
}

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param)
{
    ipu_dev *piVar1;
    uint32_t u32DevId;

    piVar1 = _gpstDev;
    u32DevId = pdev_param->dev_id;
    if (plog_param->addr_param[u32DevId].size != 0)
    {
        Hal_Ipu_ClearL2Mem(u32DevId);
        Hal_Ipu_ClearBiasMem(u32DevId);
        piVar1->ipu_log[u32DevId]->ipu_log_dma_rst = 1;
        piVar1->ipu_ctrl[u32DevId]->inst_dec_misc_ctrl = piVar1->ipu_ctrl[u32DevId]->inst_dec_misc_ctrl | 4;
        piVar1->ipu_ctrl[u32DevId]->inst_dec_misc_ctrl = (piVar1->ipu_ctrl[u32DevId]->inst_dec_misc_ctrl & 0xff) | plog_param->ipu_ctrl_crc_cfg << 8;
        piVar1->ipu_log[u32DevId]->ipu_log_dma_buf_addr = plog_param->addr_param[u32DevId].addr << 1;
        piVar1->ipu_log[u32DevId]->ipu_log_dma_buf_depth = plog_param->addr_param[u32DevId].size << 1;
        piVar1->ipu_log[u32DevId]->ipu_log_start = 1;
    }
}

uint32_t Hal_Ipu_GetLogBufferFullStatus(uint32_t dev_id)
{
    return _gpstDev->ipu_log[dev_id]->ipu_log_dma_sts & 8;
}

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    if (plog_param->addr_param[dev_id].size != 0)
    {
        _gpstDev->ipu_log[dev_id]->ipu_log_stop = 1;
        _waitIpuLogDone(dev_id);
        plog_param->addr_param[dev_id].used_size = piVar1->ipu_log[dev_id]->ipu_log_dma_buf_wptr << 4;
    }
}
