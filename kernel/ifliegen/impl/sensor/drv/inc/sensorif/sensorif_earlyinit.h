#ifndef _SENSORIF_EARLYINIT_H_
#define _SENSORIF_EARLYINIT_H_


#include "cam_os_wrapper.h"
#include "drv_sensor_earlyinit_datatype.h"

int SENSORIF_EARLYINIT_IsEarlyInitEnabled(u32 nSNRPadID);

void SENSORIF_EARLYINIT_ClearEarlyInitStatus(u32 nSNRPadID);

int SENSORIF_EARLYINIT_StopEarlyInit(u32 nSNRPadID);

int SENSORIF_EARLYINIT_GetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo);

#endif
