#include "../../../../../sensordriver/drv_sensor_earlyinit.h"
#include "../../inc/sensorif_earlyinit.h"

int DrvSensorIsEarlyInitEnabled(unsigned int nSNRPadID);
int DrvSensorStopEarlyInit(unsigned int nSNRPadID);
void DrvSensorClearEarlyInitStatus(unsigned int nSNRPadID);
int DrvSensorGetEarlyInitInfo(unsigned int nSNRPadID, EarlyInitSensorInfo_t *pInfo);

void *memset(void *, int, __kernel_size_t);

static int gEarlyInitFlag[4] = {-1, -1, -1, -1};

int DrvSensorIsEarlyInitEnabled(unsigned int nSNRPadID)
{
    if (gEarlyInitFlag[nSNRPadID] < 0)
    {
        gEarlyInitFlag[nSNRPadID] = 0;
    }
    return gEarlyInitFlag[nSNRPadID];
}

int DrvSensorStopEarlyInit(unsigned int nSNRPadID)
{
    return 0;
}

void DrvSensorClearEarlyInitStatus(unsigned int nSNRPadID)
{
    gEarlyInitFlag[nSNRPadID] = 0;
}

int DrvSensorGetEarlyInitInfo(unsigned int nSNRPadID, EarlyInitSensorInfo_t *pInfo)
{
    memset(pInfo, 0, sizeof(EarlyInitSensorInfo_t));
    return 0;
}
