#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "sys/mi_sys_internal.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId)
{
    return PortId == 0;
}

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel)
{
    return MI_VIF_CHECK_IsYuv422(ePixel) || MI_VIF_CHECK_IsBayer(ePixel);
}

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel)
{
    if (PortId == 0)
    {
        return MI_VIF_CHECK_IsYuv422(ePixel) || MI_VIF_CHECK_IsBayer(ePixel);
    }

    return FALSE;
}
