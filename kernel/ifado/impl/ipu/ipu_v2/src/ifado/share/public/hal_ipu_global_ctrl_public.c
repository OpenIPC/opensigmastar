#include <linux/stddef.h>

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode)
{
    HAL_IPU_REG(_gpstDev->ipu_global_ctrl[u32DevId], sr_debug_en)->sr_debug_en_used = 1;
}

void Hal_Ipu_TimerStart(uint32_t u32DevId)
{
    HAL_IPU_REG(_gpstDev->ipu_global_ctrl[u32DevId], ipu_timer_sw_rstn_core)->ipu_timer_sw_rstn_core = 0xf;
}
