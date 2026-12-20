#include "cam_os_wrapper.h"
#include "../../inc/sensorif_earlyinit.h"

static int gEarlyInitFlag[4] = {-1, -1, -1, -1};

int DrvSensorIsEarlyInitEnabled(u32 nSNRPadID)
{
    if (gEarlyInitFlag[nSNRPadID] < 0)
    {
        gEarlyInitFlag[nSNRPadID] = 0;
    }
    return gEarlyInitFlag[nSNRPadID];
}

int DrvSensorStopEarlyInit(u32 nSNRPadID)
{
    return 0;
}

void DrvSensorClearEarlyInitStatus(u32 nSNRPadID)
{
    gEarlyInitFlag[nSNRPadID] = 0;
}

int DrvSensorGetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo)
{
    memset(pInfo, 0, sizeof(EarlyInitSensorInfo_t));
    return 0;
}
