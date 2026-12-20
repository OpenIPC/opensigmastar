#include "cam_os_wrapper.h"
#include "../../pub/drv_sensor_earlyinit.h"
#include "../../inc/earlyinit_ut.h"

#define EARLYINIT_UT_BUF_SIZE 0x8000

static inline u32 _timeGetTime(void)
{
    CamOsTimespec_t tRes;

    CamOsGetTimeOfDay(&tRes);
    return (tRes.nSec * 1000000 + tRes.nNanoSec / 1000);
}

void DrvEarlyInitUt(const char *pCmdStr)
{
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);

    sscanf(pCmdStr, "%s", cmd);

    if (strcmp(cmd, "trigger") == 0)
    {
        void *pVirt = NULL;
        void *pPhys = NULL;
        void *pMiu = NULL;
        EarlyInitParam_t tParam;
        u32 nTimeMs;
        unsigned int nFpsX1000;
        unsigned int nShutterUs;
        unsigned int nGainX1024;

        sscanf(pCmdStr, "%s %u %u %u", cmd, &nFpsX1000, &nShutterUs, &nGainX1024);
        CamOsPrintf("EarlyInit sensor, fpsX1000=%d, Shutter_us=%d, GainX1024=%d\n", nFpsX1000, nShutterUs, nGainX1024);

        CamOsDirectMemAlloc("EarlyInit", EARLYINIT_UT_BUF_SIZE, &pVirt, &pPhys, &pMiu);
        tParam.nShutter = nShutterUs;
        tParam.nSensorGain = nGainX1024;
        tParam.nFps = nFpsX1000;
        tParam.nBufMiuAddr = (unsigned long)pMiu;
        tParam.nBufVirtAddr = (unsigned long)pVirt;
        tParam.nBufLen = EARLYINIT_UT_BUF_SIZE;

        nTimeMs = _timeGetTime();
        rtk_sensor_early_init_ex2(&tParam);

        while (DrvEarlyInitGetStatusEx(E_EARLY_INIT_SN_PAD0) == E_EARLYINIT_RUNNING)
        {
        }

        CamOsPrintf("********** CMDQ takes %u ms ***********\n", _timeGetTime() - nTimeMs);

        CamOsDirectMemRelease(pVirt, EARLYINIT_UT_BUF_SIZE);
    }
}
