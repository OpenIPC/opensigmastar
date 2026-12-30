#include "cam_os_wrapper.h"

u32 HalSensorPatchCropStartX(u32 nStartX);
s32 HalSensorSetI2CMaster(u32 nGroup, u32 nI2CMaster);
s32 HalSensorGetI2CMaster(u32 nGroup);

u8 gSensorI2CMaster[3] = {1, 2, 1};

u32 HalSensorPatchCropStartX(u32 nStartX)
{
    return (nStartX + 3) & ~0x3;
}

s32 HalSensorSetI2CMaster(u32 nGroup, u32 nI2CMaster)
{
    s32 sVar1;
    u8 *in_r3;

    if (nGroup < 3)
    {
        in_r3 = gSensorI2CMaster;
    }
    if (nGroup < 3)
    {
        in_r3[nGroup] = (u8)nI2CMaster;
        sVar1 = 0;
    }
    else
    {
        sVar1 = -1;
    }
    return sVar1;
}

s32 HalSensorGetI2CMaster(u32 nGroup)
{
    return gSensorI2CMaster[nGroup];
}
