#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_platform.h"

static mi_sys_ChipIdx_e _g_eCurrentChipIdx = E_MI_SYS_CHIP_IDX_MAX;

static mi_sys_ChipIdx_e g_eCurrChipIdx = E_MI_SYS_CHIP_IDX_MAX;

mi_sys_ChipIdx_e MI_VENC_PLATFORM_GetChipIdx(void)
{
    return g_eCurrChipIdx;
}

void MI_VENC_PLATFORM_SetChipIdx(mi_sys_ChipIdx_e eCurrentChipIdx)
{
    g_eCurrChipIdx = eCurrentChipIdx;
}
