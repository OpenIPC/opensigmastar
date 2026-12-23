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
#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"

#define IPU_CORE_NUM 1

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam)
{
    ipu_dev *pDev     = _gpstDev;
    uint32_t u32DevId = pstDevParam->dev_id;

    pDev->ipu_ctrl[u32DevId]->inst_dec0_vec0_mem_idle_sel = 1;
    pDev->ipu_ctrl[u32DevId]->inst_dec0_en                = 0;
    pDev->ipu_ctrl[u32DevId]->inst_dec0_cmd_wr_prot       = 1;
    pDev->ipu_ctrl[u32DevId]->inst_dec0_mem_wr_prot       = 0;
    if (pstDevParam->bSerialMode)
    {
        pDev->ipu_ctrl[u32DevId]->inst_dec0_serial_mode = 1;
    }
    else
    {
        pDev->ipu_ctrl[u32DevId]->inst_dec0_serial_mode = 0;
    }
    pDev->ipu_ctrl[u32DevId]->inst_dec0_buf_mode     = 1;
    pDev->ipu_ctrl[u32DevId]->inst_dec0_en           = 1;
    pDev->ipu_ctrl[u32DevId]->inst_dec_misc_reserved = 2;
}

void Hal_Ipu_ClearSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }

    pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_clr = 1;
}

int Hal_Ipu_GetSwdispIrqStatus(int core)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_ctrl[core]->inst_dec0_swdisp_task_irq_status;
}

void Hal_Ipu_UnmaskSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32Mask;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }

    u32Mask = pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask;
    u32Mask &= ~0x1;
    pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask = u32Mask;
}

void Hal_Ipu_MaskSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32Mask;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }

    u32Mask = pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask;
    u32Mask |= 0x1;
    pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask = u32Mask;
}

int Hal_Ipu_GetSwdispTask(int core, uint32_t *pu32Task)
{
    ipu_dev *pDev = _gpstDev;

    if (core >= IPU_CORE_NUM)
    {
        return -1;
    }

    *pu32Task = pDev->ipu_ctrl[core]->inst_dec0_swdisp_task;

    return 0;
}
