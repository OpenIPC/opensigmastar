#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId)
{
    if (PortId == 0)
    {
        return TRUE;
    }
    if (PortId == 1)
    {
        return gp_stVifModRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_TIRAMISU;
    }

    return FALSE;
}

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel)
{
    return MI_VIF_CHECK_IsYuv422(ePixel) || MI_VIF_CHECK_IsBayer(ePixel);
}

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel)
{
    switch (PortId)
    {
        case 0:
            if (MI_VIF_CHECK_IsYuv422(ePixel))
            {
                return TRUE;
            }
            fallthrough;
        case 1:
            return MI_VIF_CHECK_IsBayer(ePixel) != FALSE;
        default:
            return FALSE;
    }
}
