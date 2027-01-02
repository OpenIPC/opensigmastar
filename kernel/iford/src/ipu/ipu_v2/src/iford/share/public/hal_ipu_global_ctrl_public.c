#include <linux/stddef.h>

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_public.h"

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    _gpstDev->ipu_global_ctrl[u32DevId]->sr_debug_en = _gpstDev->ipu_global_ctrl[u32DevId]->sr_debug_en | 1;
}

void Hal_Ipu_SrWriteDisable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    _gpstDev->ipu_global_ctrl[u32DevId]->sr_debug_en = _gpstDev->ipu_global_ctrl[u32DevId]->sr_debug_en & 0xfffffffe;
}

void Hal_Ipu_TimerStart(uint32_t u32DevId)
{
    _gpstDev->ipu_global_ctrl[u32DevId]->ipu_timer_sw_rstn_core = 0xf;
}
