#include "../../../../../../../interface/include/ipu/reg_ipu_global_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_cctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_sr.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_dma_para.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_log.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_dma_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_mmu_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_lut_ctrl.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_datatype.h"
#include "../../../../../../../interface/include/ipu/ipu_common_datatype.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_private.h"

#define IPU_LOG_DONE_LOOP_COUNT 8000

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param)
{
    int      dev_id = pdev_param->dev_id;
    ipu_dev *pDev   = _gpstDev;

    if (plog_param->addr_param[dev_id].size == 0)
    {
        return;
    }

    Hal_Ipu_ClearL2Mem(dev_id);
    Hal_Ipu_ClearBiasMem(dev_id);

    pDev->ipu_log[dev_id]->ipu_log_dma_rst         = 1;
    pDev->ipu_ctrl[dev_id]->inst_dec_log_en        = 1;
    pDev->ipu_ctrl[dev_id]->inst_dec_engine_log_en = plog_param->ipu_ctrl_crc_cfg;
    pDev->ipu_log[dev_id]->ipu_log_dma_buf_addr    = plog_param->addr_param[dev_id].addr << 1;
    pDev->ipu_log[dev_id]->ipu_log_dma_buf_depth   = plog_param->addr_param[dev_id].size << 1;
    pDev->ipu_log[dev_id]->ipu_log_start           = 1;
}

static inline void _waitIpuLogDone(uint32_t dev_id)
{
    ipu_dev *pDev      = _gpstDev;
    int      LoopCount = IPU_LOG_DONE_LOOP_COUNT;

    while (LoopCount--)
    {
        uint32_t u32IPULogIntStatus = pDev->ipu_log[dev_id]->ipu_log_dma_sts;

        if (u32IPULogIntStatus & 0x4)
        {
            pDev->ipu_log[dev_id]->ipu_log_dma_int_clr = 1;
            break;
        }
    }
}

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param)
{
    int      log_used_size;
    ipu_dev *pDev = _gpstDev;

    if (plog_param->addr_param[dev_id].size == 0)
    {
        return;
    }

    pDev->ipu_log[dev_id]->ipu_log_stop = 1;
    _waitIpuLogDone(dev_id);
    log_used_size                            = pDev->ipu_log[dev_id]->ipu_log_dma_buf_wptr << 4;
    plog_param->addr_param[dev_id].used_size = (log_used_size + 127) & ~127;
}
