#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../../include/sensorif/mhal_sensorif.h"
#include "../../inc/sensorif_ut.h"

MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo);

void DrvSensorIfUt(const char *pCmdStr)
{
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);

    sscanf(pCmdStr, "%s", cmd);

    if (strcmp(cmd, "planemode") == 0)
    {
        u32 nSnrPAD;
        u32 nHDR_Mode;

        sscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &nHDR_Mode);
        MHal_SNR_SetPlaneMode(nSnrPAD, nHDR_Mode);
    }
    else if (strcmp(cmd, "enable") == 0)
    {
        u32 nSnrPAD;

        sscanf(pCmdStr, "%s %u", cmd, &nSnrPAD);
        CamOsPrintf("SensorID=%u\n", nSnrPAD);
        MHal_SNR_SensorEnable(nSnrPAD);
    }
    else if (strcmp(cmd, "disable") == 0)
    {
        u32 nSnrPAD;

        sscanf(pCmdStr, "%s %u", cmd, &nSnrPAD);
        CamOsPrintf("SensorID=%u\n", nSnrPAD);
        MHal_SNR_SensorDisable(nSnrPAD);
    }
    else if (strcmp(cmd, "set_res") == 0)
    {
        u32 nSnrPAD;
        u32 nRes;

        sscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &nRes);
        CamOsPrintf("SensorID=%u Resolution=%u\n", nSnrPAD, nRes);
        MHal_SNR_SetRes(nSnrPAD, nRes);
    }
    else if (strcmp(cmd, "fps") == 0)
    {
        u32 nFpsX1000;
        u32 nSnrPAD;

        sscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &nFpsX1000);
        CamOsPrintf("SensorID=%u, FpsX1000=%d\n", nSnrPAD, nFpsX1000);
        MHal_SNR_SetFPS(nSnrPAD, nFpsX1000);
    }
    else if (strcmp(cmd, "early_info") == 0)
    {
        u32 nSnrPAD;
        Mhal_SNR_EarlyInitInfo Info;

        sscanf(pCmdStr, "%s %u", cmd, &nSnrPAD);
        MHal_SNR_GetEarlyInitSnrInfo(nSnrPAD, &Info);
        CamOsPrintf("ImgW=%u, ImgH=%u, Fps=%u, Shutter=%u, Gain=%u \n", Info.u32Width, Info.u32Height, Info.u32FpsX1000,
                    Info.u32ShutterUs, Info.u32GainX1024);
        CamOsPrintf("\n");
    }
    else if (strcmp(cmd, "shutter") == 0)
    {
        u32 nCh;
        u32 nShutterUs;

        sscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nShutterUs);
        CamOsPrintf("nCh=%u, ShutterUs=%d\n", nCh, nShutterUs);
        DrvSensorSetUs(nCh, nShutterUs);
    }
    else if (strcmp(cmd, "gain") == 0)
    {
        u32 nCh;
        u32 nGain;

        sscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nGain);
        CamOsPrintf("nCh=%u, GainX1024=%d\n", nCh, nGain);
        DrvSensorSetGain(nCh, nGain);
    }
    else if (strcmp(cmd, "notify") == 0)
    {
        u32 nCh;
        u32 nStage;

        sscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nStage);
        CamOsPrintf("nCh=%u, Stage=%u\n", nCh, nStage);
        DrvSensorAeNotify(nCh, nStage);
    }
    else if (strcmp(cmd, "i2c_read") == 0)
    {
        u32 nPad;
        u32 nSlave;
        u32 nRegLen;
        u32 nDataLen;
        u32 nReg;
        SensorI2cParam tParam;

        sscanf(pCmdStr, "%s %u %x %u %u %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg);
        CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X,", nPad, nSlave, nRegLen * 8, nDataLen * 8, nReg);
        CamOsPrintf("\n");

        tParam.u32I2cSpeed = 200000;
        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32Reg = nReg;
        tParam.u32Data = 0;
        DrvSensorI2cRead(nPad, &tParam);
        CamOsPrintf("Data=0x%X", tParam.u32Data);
    }
    else if (strcmp(cmd, "i2c_write") == 0)
    {
        u32 nPad;
        u32 nSlave;
        u32 nRegLen;
        u32 nDataLen;
        u32 nReg;
        u32 nData;
        SensorI2cParam tParam;

        sscanf(pCmdStr, "%s %u %x %u %u %x %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg, &nData);
        CamOsPrintf("I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X, Data=0x%X", nPad, nSlave, nRegLen * 8, nDataLen * 8, nReg, nData);
        CamOsPrintf("\n");

        tParam.u32I2cSpeed = 200000;
        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32Reg = nReg;
        tParam.u32Data = nData;
        DrvSensorI2cWrite(nPad, &tParam);
    }
    else if (strcmp(cmd, "mf") == 0)
    {
        u32 nPad;
        u32 bMirror;
        u32 bFlip;

        sscanf(pCmdStr, "%s %u %u %u", cmd, &nPad, &bMirror, &bFlip);
        MHal_SNR_SetOrien(nPad, bMirror, bFlip);
    }
    else if (strcmp(cmd, "setpos") == 0)
    {
        u32 nCh;
        u32 nPos;

        sscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nPos);
        CamOsPrintf("nCh=%u, nPos=%u\n", nCh, nPos);
        DrvVcmSetPos(nCh, nPos);
    }
    else if (strcmp(cmd, "getcurpos") == 0)
    {
        u32 nCh;
        u32 nPos;

        sscanf(pCmdStr, "%s %u", cmd, &nCh);
        DrvVcmGetCurPos(nCh, &nPos);
        CamOsPrintf("nCh=%u, CurPos=%u\n", nCh, nPos);
    }
    else if (strcmp(cmd, "getposrange") == 0)
    {
        u32 nCh;
        u32 nMinPos, nMaxPos;

        sscanf(pCmdStr, "%s %u", cmd, &nCh);
        DrvVcmGetMinMaxPos(nCh, &nMinPos, &nMaxPos);
        CamOsPrintf("nCh=%u, min Pos=%u, max Pos=%u\n", nCh, nMinPos, nMaxPos);
    }
}
