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

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[u32DevId]->sr_debug_en_used = 1;
}

void Hal_Ipu_SrWriteDisable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[u32DevId]->sr_debug_en_used = 0;
}

void Hal_Ipu_TimerStart(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[u32DevId]->ipu_timer_sw_rstn_core = 0xf;
}
