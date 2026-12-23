#include "cam_os_wrapper.h"
#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_sensor.h"

u32 HalSensorPatchCropStartX(u32 nStartX);
s32 HalSensorSetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane);
s32 HalSensorGetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nNumLane);

u8 g_u8SensorI2cMaster[6][3] = {{0, 1, 0}, {1, 0, 1}, {0, 0, 0}, {0, 1, 0}, {0, 0, 0}, {0, 0, 0}};

u32 HalSensorPatchCropStartX(u32 nStartX)
{
    return ALIGN(nStartX, 4);
}

s32 HalSensorSetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane)
{
    if (nGroup >= 3)
        return -1;
    g_u8SensorI2cMaster[eBusIf][nGroup] = nI2CMaster;
    return 0;
}

s32 HalSensorGetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nNumLane)
{
    return g_u8SensorI2cMaster[eBusIf][nGroup];
}
