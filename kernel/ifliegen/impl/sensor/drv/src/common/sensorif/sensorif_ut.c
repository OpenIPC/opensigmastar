#include "cam_os_wrapper.h"
#include "mi_sensor_internal.h"
#include "hal_sensor_if_pub.h"
#include "drv_sensor_if.h"
#include "sensorif_log.h"
#include "sensorif_ut.h"
#include "sensor_macros.h"

void DrvSensorIfUt(const char *pCmdStr)
{
    char cmd[128];

    if (CamOsSscanf(pCmdStr, "%127s", cmd) != 1)
        return;

    if (CamOsStrncmp(cmd, "mclk", CamOsStrlen("mclk")) == 0)
    {
        u32 nSnrPAD = 3;
        u32 eBusType = CUS_SENIF_BUS_MAX;
        u32 nPara = 0;
        u32 bONOFF = 0;
        u32 eMclk = 0xff;

        CamOsSscanf(pCmdStr, "%127s %u %u %u %u %u", cmd, &nSnrPAD, &eBusType, &nPara, &bONOFF, &eMclk);
        DRV_SENSOR_IfSetVifSetIoPad(nSnrPAD, eBusType, nPara);
        DRV_SENSOR_IfSetSensorMCLK(nSnrPAD, bONOFF, eMclk);
        goto SENSORIF_UT_EXIT;
    }

    if (CamOsStrncmp(cmd, "awbgainratio", CamOsStrlen("awbgainratio")) == 0)
    {
        u32 nCh = 0;
        u32 nRgainRatio = 0, nGgainRatio = 0, nBgainRatio = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u %u %u", cmd, &nCh, &nRgainRatio, &nGgainRatio, &nBgainRatio);
        DRV_SENSOR_IfSetAwbGainRatio(nCh, nRgainRatio, nGgainRatio, nBgainRatio);
        goto SENSORIF_UT_EXIT;
    }

    if (CamOsStrncmp(cmd, "awbgain", CamOsStrlen("awbgain")) == 0)
    {
        u8 reverse;
        u32 nCh = 0;
        u32 nRgain = 0, nGgain = 0, nBgain = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u %u %u", cmd, &nCh, &nRgain, &nGgain, &nBgain);
        DRV_SENSOR_IfSetAwbGain(nCh, nRgain, nGgain, nBgain, &reverse);
        goto SENSORIF_UT_EXIT;
    }

SENSORIF_UT_EXIT:
    return;
}
