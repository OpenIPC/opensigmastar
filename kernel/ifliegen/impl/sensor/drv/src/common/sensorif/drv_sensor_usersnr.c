#include "cam_os_wrapper.h"
#include "drv_sensor_if.h"
#include "drv_sensor_usersnr.h"
#include "sensor_macros.h"

int DRV_SENSOR_UserSnrMemAlloc(void)
{
    return 0;
}

void DRV_SENSOR_UserSnrMemFree(void)
{
}

int DRV_SENSOR_IfSetRegToSnrDirect(u32 vifChn, void *pstSnrRgeInfo)
{
    return 0;
}
