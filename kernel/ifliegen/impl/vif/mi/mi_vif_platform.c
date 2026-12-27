#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_check.h"
#include "mi_vif_debug.h"
#include "mi_vif_trans.h"
#include "mi_vif_platform.h"
#include "vif_macros.h"

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = gp_stVifModRes;

    if (PortId == 0)
    {
        bSupport = TRUE;
    }
    else if (PortId == 1)
    {
        if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_TIRAMISU)
        {
            bSupport = TRUE;
        }
    }
    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel)
{
    MI_BOOL bSupport = FALSE;

    if (MI_VIF_CHECK_IsYuv422(ePixel) || MI_VIF_CHECK_IsBayer(ePixel))
    {
        bSupport = TRUE;
    }
    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel)
{
    MI_BOOL bSupport = FALSE;

    if (PortId == 0)
    {
        if (MI_VIF_CHECK_IsYuv422(ePixel) || MI_VIF_CHECK_IsBayer(ePixel))
        {
            bSupport = TRUE;
        }
    }
    else if (PortId == 1)
    {
        if (MI_VIF_CHECK_IsBayer(ePixel))
        {
            bSupport = TRUE;
        }
    }
    return bSupport;
}
