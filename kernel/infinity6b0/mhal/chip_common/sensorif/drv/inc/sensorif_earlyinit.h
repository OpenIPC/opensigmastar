#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_EARLYINIT_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_EARLYINIT_H_

#include "../../../../sensordriver/drv_sensor_earlyinit.h"

int DrvSensorIsEarlyInitEnabled(unsigned int nSNRPadID);

void DrvSensorClearEarlyInitStatus(unsigned int nSNRPadID);

int DrvSensorStopEarlyInit(unsigned int nSNRPadID);

int DrvSensorGetEarlyInitInfo(unsigned int nSNRPadID, EarlyInitSensorInfo_t *pInfo);

#endif
