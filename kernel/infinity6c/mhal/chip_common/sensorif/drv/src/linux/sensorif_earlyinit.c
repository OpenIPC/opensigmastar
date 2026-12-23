#include "cam_os_wrapper.h"
#include "../../inc/sensorif_earlyinit.h"

static int g_s32EarlyInitFlag[9] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};

int DrvSensorIsEarlyInitEnabled(u32 nSNRPadID)
{
    if (g_s32EarlyInitFlag[nSNRPadID] < 0)
    {
        g_s32EarlyInitFlag[nSNRPadID] = 0;
    }
    return g_s32EarlyInitFlag[nSNRPadID];
}

int DrvSensorStopEarlyInit(u32 nSNRPadID)
{
    return 0;
}

void DrvSensorClearEarlyInitStatus(u32 nSNRPadID)
{
    g_s32EarlyInitFlag[nSNRPadID] = 0;
}

int DrvSensorGetEarlyInitInfo(u32 nSNRPadID, EarlyInitSensorInfo_t *pInfo)
{
    memset(pInfo, 0, sizeof(EarlyInitSensorInfo_t));
    return 0;
}
