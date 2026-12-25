#include "cam_os_wrapper.h"
#include "../../../../../../interface/include/sensor/drv_sensor_earlyinit_datatype.h"
#include "../../../inc/sensorif/sensorif_earlyinit.h"

int SENSORIF_EARLYINIT_IsEarlyInitEnabled(u32 nSNRPadID)
{
    return 0;
}

int SENSORIF_EARLYINIT_StopEarlyInit(u32 nSNRPadID)
{
    return 0;
}

void SENSORIF_EARLYINIT_ClearEarlyInitStatus(u32 nSNRPadID)
{
}

int SENSORIF_EARLYINIT_GetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo)
{
    CamOsMemset(pInfo, 0, sizeof(EarlyInitSensorInfo_t));

    return 0;
}
