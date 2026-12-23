#include "cam_os_wrapper.h"
#include "../pub/hal_ispscl_vif.h"
#include "../pub/drv_ispscl.h"

int HalVifIspsclYuv2BSetRunningMode(u32 u32Pipe, VifIspsclRuningMode_e mode);
int HalVifIspsclYuvRealTimePipeSettle(u32 u32Pipe, u32 nInWidth, u32 nInHeight, u8 bEn);

int HalVifIspsclYuv2BSetRunningMode(u32 u32Pipe, VifIspsclRuningMode_e mode)
{
    return 0;
}

int HalVifIspsclYuvRealTimePipeSettle(u32 u32Pipe, u32 nInWidth, u32 nInHeight, u8 bEn)
{
    if (u32Pipe == 2)
    {
        return DrvIspScl_YuvPipe_Settle(0, NULL, nInWidth, nInHeight, bEn);
    }

    return 0;
}
