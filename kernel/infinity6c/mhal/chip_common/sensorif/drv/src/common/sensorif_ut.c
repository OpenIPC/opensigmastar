#include "cam_os_wrapper.h"
#include "../../inc/drv_sensor_pwm.h"
#include "../../inc/sensorif_ut.h"
#include "../../../../../include/sensorif/mhal_sensorif.h"

void DrvSensorIfUt(const char *pCmdStr)
{
    char cmd[128] = "";

    sscanf(pCmdStr, "%127s", cmd);

    if (strcmp(cmd, "planemode") == 0)
    {
        u32 nSnrPAD;
        u32 u32HdrMode;

        sscanf(pCmdStr, "%127s %u %u", cmd, &nSnrPAD, &u32HdrMode);
        MHal_SNR_SetPlaneMode(nSnrPAD, u32HdrMode);
    }
    else if (strcmp(cmd, "enable") == 0)
    {
        u32 nSnrPAD;

        sscanf(pCmdStr, "%127s %u", cmd, &nSnrPAD);
        MHal_SNR_SensorEnable(nSnrPAD);
    }
    else if (strcmp(cmd, "disable") == 0)
    {
        u32 nSnrPAD;

        sscanf(pCmdStr, "%127s %u", cmd, &nSnrPAD);
        MHal_SNR_SensorDisable(nSnrPAD);
    }
    else if (strcmp(cmd, "set_res") == 0)
    {
        u32 nSnrPAD;
        u32 nRes;

        sscanf(pCmdStr, "%127s %u %u", cmd, &nSnrPAD, &nRes);
        MHal_SNR_SetRes(nSnrPAD, nRes);
    }
    else if (strcmp(cmd, "set_pwm") == 0)
    {
        u32 PWMID;
        u32 duty;
        u32 period;
        u32 polarity;
        u32 enabled;
        VIFCamPwmState_t tCamPwmState;

        sscanf(pCmdStr, "%127s %u %u %u %u %u ", cmd, &PWMID, &duty, &period, &polarity, &enabled);
        CamOsPrintf("PWMID=%u\n", PWMID);
        tCamPwmState.duty = duty * 1000;
        tCamPwmState.period = period * 1000;
        tCamPwmState.polarity = polarity;
        tCamPwmState.enabled = enabled;
        DrvSensorPWMConfig(PWMID, &tCamPwmState);
    }
}
