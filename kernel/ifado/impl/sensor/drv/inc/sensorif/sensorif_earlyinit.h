#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_SENSORIF_EARLYINIT_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_SENSORIF_EARLYINIT_H_

#include "../../../../../interface/include/sensor/drv_sensor_earlyinit_datatype.h"
#include "cam_os_wrapper.h"

int SENSORIF_EARLYINIT_IsEarlyInitEnabled(u32 nSNRPadID);

void SENSORIF_EARLYINIT_ClearEarlyInitStatus(u32 nSNRPadID);

int SENSORIF_EARLYINIT_StopEarlyInit(u32 nSNRPadID);

int SENSORIF_EARLYINIT_GetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo);

#endif
