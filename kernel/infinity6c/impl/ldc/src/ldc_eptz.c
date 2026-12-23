#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../mhal/include/common/mhal_common.h"
#include "../../../mhal/include/common/mhal_cmdq.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../mi_ldc_impl_datatype.h"
#include "../mi_ldc_blending.h"
#include "../mi_ldc_pass.h"
#include "../mi_ldc_debug.h"

MI_S32 LDC_EPTZ_ConvertToRegionInfo(MI_LDC_BLENDING_Info_t **ppstBlendInfo, MI_LDC_IMPL_MmaBuf_t *pstEptzRegionBin)
{
    return MI_ERR_LDC_FAIL;
}

MI_S32 LDC_EPTZ_ReleaseRegionInfo(MI_LDC_BLENDING_Info_t *pstBlendInfo)
{
    return MI_SUCCESS;
}
