#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_log.h"
#include "ipu_macros.h"

#define IPU_LOG_DONE_LOOP_COUNT 8000
#define IPU_LOG_INT_DONE        0x4
#define IPU_LOG_BUFFER_FULL     0x8

static int _gas32LogStarted[IPU_CORE_NUM];

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param)
{
    int      i, max;
    int      dev_id = pdev_param->dev_id;
    ipu_dev *pDev   = _gpstDev;

    max = (pdev_param->work_mode != IPU_SINGLECORE_MODE) ? 2 : 1;
    for (i = 0; i < max; i++, dev_id++)
    {
        if (plog_param->addr_param[dev_id].size == 0)
        {
            continue;
        }
        HAL_IPU_SET(dev_id, pDev->ipu_ctrl[dev_id], sw_reset, inst_dec0_reset, 1);
        HAL_IPU_SET(dev_id, pDev->ipu_ctrl[dev_id], sw_reset, inst_dec0_reset, 0);
        HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_rst, ipu_log_dma_rst, 1);
        HAL_IPU_SET(dev_id, pDev->ipu_ctrl[dev_id], inst_dec_misc_ctrl, inst_dec_log_en, 1);
        HAL_IPU_SET(dev_id, pDev->ipu_ctrl[dev_id], inst_dec_misc_ctrl, inst_dec_engine_log_en, plog_param->ipu_ctrl_crc_cfg);
        HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_buf_addr, ipu_log_dma_buf_addr, plog_param->addr_param[dev_id].addr);
        HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_buf_depth, ipu_log_dma_buf_depth, plog_param->addr_param[dev_id].size);
        HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_start, ipu_log_start, 1);
        _gas32LogStarted[dev_id] = 1;
    }
}

static int _waitIpuLogDone(uint32_t dev_id)
{
    ipu_dev *pDev      = _gpstDev;
    int      LoopCount = IPU_LOG_DONE_LOOP_COUNT;

    while (LoopCount--)
    {
        uint32_t u32IPULogIntStatus = HAL_IPU_GET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_sts, ipu_log_dma_sts);

        if (u32IPULogIntStatus & IPU_LOG_INT_DONE)
        {
            HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_int_clr, ipu_log_dma_int_clr, IPU_LOG_INT_DONE);
            return 0;
        }
    }
    CamOsPrintf("ipu%u: log does not stop\n", dev_id);

    return -1;
}

uint32_t Hal_Ipu_GetLogBufferFullStatus(uint32_t dev_id)
{
    ipu_dev *pDev = _gpstDev;
    return HAL_IPU_GET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_sts, ipu_log_dma_sts) & IPU_LOG_BUFFER_FULL;
}

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param)
{
    int      i, max;
    ipu_dev *pDev = _gpstDev;
    int      s32Val, s32DevId, s32Ret;
    uint32_t log_used_size, u32Wptr;

    max      = (work_mode != IPU_SINGLECORE_MODE) ? 2 : 1;
    s32DevId = dev_id;
    s32Val   = Hal_Get_IpuRegMethod(s32DevId);
    Hal_Setup_IpuRegMethod(s32DevId, E_ACCESS_REG_BY_BIT_FIELD);
    for (i = 0; i < max; i++, dev_id++)
    {
        if (plog_param->addr_param[dev_id].size == 0 || !_gas32LogStarted[dev_id])
        {
            continue;
        }
        HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_stop, ipu_log_stop, 1);
        s32Ret                                     = _waitIpuLogDone(dev_id);
        u32Wptr                                    = pDev->ipu_log[dev_id]->ipu_log_dma_buf_wptr;
        log_used_size                              = u32Wptr << 4;
        plog_param->addr_param[dev_id].used_size = log_used_size;
        if (s32Ret)
        {
            HAL_IPU_SET(dev_id, pDev->ipu_log[dev_id], ipu_log_dma_rst, ipu_log_dma_rst, 1);
        }
        _gas32LogStarted[dev_id] = 0;
    }
    Hal_Setup_IpuRegMethod(s32DevId, s32Val);
}
