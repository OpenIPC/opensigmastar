#include "../../../hal/infinity6b0/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"
#include "../../../common/drv_ms_isp_general_vif.h"

ISP_DRV_HANDLE DrvVifIsp_Open(void);
void DrvVifIsp_Close(ISP_DRV_HANDLE handle);
ISP_DRV_HANDLE DrvVifIsp_GetHandle(void);

static drv_isp_handle g_IspHandle;

ISP_DRV_HANDLE DrvVifIsp_Open(void)
{
    g_IspHandle.hal = NULL;
    HalVifIsp_Init(&g_IspHandle.hal);
    return &g_IspHandle;
}

void DrvVifIsp_Close(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (!isp)
        return;
    HalVifIsp_Deinit(isp->hal);
}

ISP_DRV_HANDLE DrvVifIsp_GetHandle(void)
{
    return &g_IspHandle;
}
