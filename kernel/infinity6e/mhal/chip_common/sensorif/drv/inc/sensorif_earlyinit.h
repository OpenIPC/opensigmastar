#ifndef _CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_EARLYINIT_H_
#define _CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_EARLYINIT_H_

#include "../../../../sensordriver/drv_sensor_earlyinit.h"
#include "cam_os_wrapper.h"

int DrvSensorIsEarlyInitEnabled(u32 nSNRPadID);

void DrvSensorClearEarlyInitStatus(u32 nSNRPadID);

int DrvSensorStopEarlyInit(u32 nSNRPadID);

int DrvSensorGetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo);

#endif
