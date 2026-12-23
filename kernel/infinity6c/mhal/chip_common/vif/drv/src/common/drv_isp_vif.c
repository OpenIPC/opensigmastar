#include "cam_os_wrapper.h"
#include "../../../hal/infinity6c/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"

ISP_DRV_HANDLE DrvVifIspOpen(void);
void DrvVifIspClose(ISP_DRV_HANDLE handle);
ISP_DRV_HANDLE DrvVifIspGetHandle(void);

static DrvVifIspHandle_t g_stIspHandle;

ISP_DRV_HANDLE DrvVifIspOpen(void)
{
    g_stIspHandle.hal = NULL;
    HalVifIspInit(&g_stIspHandle.hal);
    HalVifIspItuWdmaInit(g_stIspHandle.hal);

    return &g_stIspHandle;
}

void DrvVifIspClose(ISP_DRV_HANDLE handle)
{
    DrvVifIspHandle_t *isp = (DrvVifIspHandle_t *)handle;

    if (isp != NULL)
    {
        HalVifIspDeinit(isp->hal);
    }
}

ISP_DRV_HANDLE DrvVifIspGetHandle(void)
{
    return &g_stIspHandle;
}
EXPORT_SYMBOL(DrvVifIspGetHandle);
