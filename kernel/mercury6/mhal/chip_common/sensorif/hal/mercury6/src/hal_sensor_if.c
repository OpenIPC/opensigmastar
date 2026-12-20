#include "cam_os_wrapper.h"

u8 gSensorI2CMaster[4] = {1, 2, 1, 0};

u32 HalSensorPatchCropStartX(u32 nStartX)
{
    return (nStartX + 3) & ~0x3;
}

s32 HalSensorSetI2CMaster(u32 nGroup, u32 nI2CMaster)
{
    if (nGroup >= 4)
        return -1;

    gSensorI2CMaster[nGroup] = nI2CMaster;
    return 0;
}

s32 HalSensorGetI2CMaster(u32 nGroup)
{
    return gSensorI2CMaster[nGroup];
}
