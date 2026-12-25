#include "cam_os_wrapper.h"
#include "../../../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../../../hal/pub/hal_sensor_if_pub.h"
#include "../../../inc/sensorif/drv_sensor_if.h"
#include "../../../inc/sensorif/sensorif_log.h"
#include "../../../inc/sensorif/sensorif_ut.h"

void DrvSensorIfUt(const char *pCmdStr)
{
    char cmd[128];

    SNR_LOG(SNR_LOG_MSG, "cmd arg = %s\n", pCmdStr);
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
        SNR_LOG(SNR_LOG_MSG, "[%s] SensorPad: %u, eBusType: %u, nPara: %u, bONOFF:%u, eMclk:%u\n", cmd, nSnrPAD, eBusType, nPara, bONOFF, eMclk);
        DRV_SENSOR_IF_SetVifSetIoPad(nSnrPAD, eBusType, nPara);
        DRV_SENSOR_IF_SetSensorMCLK(nSnrPAD, bONOFF, eMclk);
        return;
    }

    if (CamOsStrncmp(cmd, "planemode", CamOsStrlen("planemode")) == 0)
    {
        u32 nSnrPAD = 0;
        u32 u8HdrMode = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nSnrPAD, &u8HdrMode);
        DRV_SENSOR_IF_SetPlaneMode(nSnrPAD, u8HdrMode);
        return;
    }

    if (CamOsStrncmp(cmd, "enable", CamOsStrlen("enable")) == 0)
    {
        u32 nSnrPAD = 0;

        CamOsSscanf(pCmdStr, "%127s %u", cmd, &nSnrPAD);
        CamOsPrintf("SensorID=%u\n", nSnrPAD);
        DRV_SENSOR_IF_Enable(nSnrPAD);
        return;
    }

    if (CamOsStrncmp(cmd, "disable", CamOsStrlen("disable")) == 0)
    {
        u32 nSnrPAD = 0;

        CamOsSscanf(pCmdStr, "%127s %u", cmd, &nSnrPAD);
        CamOsPrintf("SensorID=%u\n", nSnrPAD);
        DRV_SENSOR_IF_Disable(nSnrPAD);
        return;
    }

    if (CamOsStrncmp(cmd, "set_res", CamOsStrlen("set_res")) == 0)
    {
        u32 nSnrPAD = 0;
        u32 nRes = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nSnrPAD, &nRes);
        SNR_LOG(SNR_LOG_MSG, "SensorID=%u Resolution=%u\n", nSnrPAD, nRes);
        DRV_SENSOR_IF_SetRes(nSnrPAD, nRes);
        return;
    }

    if (CamOsStrncmp(cmd, "fps", CamOsStrlen("fps")) == 0)
    {
        u32 nFpsX1000 = 0;
        u32 nSnrPAD = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nSnrPAD, &nFpsX1000);
        SNR_LOG(SNR_LOG_MSG, "SensorID=%u, FpsX1000=%d\n", nSnrPAD, nFpsX1000);
        DRV_SENSOR_IF_SetFPS(nSnrPAD, nFpsX1000);
        return;
    }

    if (CamOsStrncmp(cmd, "shutter", CamOsStrlen("shutter")) == 0)
    {
        u32 nCh = 0;
        u32 nShutterUs = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nCh, &nShutterUs);
        SNR_LOG(SNR_LOG_MSG, "nCh=%u, ShutterUs=%d\n", nCh, nShutterUs);
        DRV_SENSOR_IF_SetUs(nCh, nShutterUs);
        return;
    }

    if (CamOsStrncmp(cmd, "gain", CamOsStrlen("gain")) == 0)
    {
        u32 nCh = 0;
        u32 nGain = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nCh, &nGain);
        SNR_LOG(SNR_LOG_MSG, "nCh=%u, GainX1024=%d\n", nCh, nGain);
        DRV_SENSOR_IF_SetGain(nCh, nGain);
        return;
    }

    if (CamOsStrncmp(cmd, "mf", CamOsStrlen("mf")) == 0)
    {
        u32 nPad = 0;
        u32 bMirror = 0;
        u32 bFlip = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u %u", cmd, &nPad, &bMirror, &bFlip);
        SNR_LOG(SNR_LOG_MSG, "Pad=%u, bMirror=%u, bFlip=%u\n", nPad, bMirror, bFlip);
        DRV_SENSOR_IF_SetOrien(nPad, bMirror, bFlip);
        return;
    }

    if (CamOsStrncmp(cmd, "i2c_read", CamOsStrlen("i2c_read")) == 0)
    {
        u32 nPad = 0;
        u32 nSlave = 0;
        u32 nRegLen = 0;
        u32 nDataLen = 0;
        u32 nReg = 0;
        SensorI2cParam_t tParam;

        CamOsSscanf(pCmdStr, "%127s %u %x %u %u %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg);
        SNR_LOG(SNR_LOG_MSG, "I2C Read: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X,", nPad, nSlave, nRegLen * 8, nDataLen * 8, nReg);
        SNR_LOG(SNR_LOG_MSG, "\n");

        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32I2cSpeed = 200000;
        tParam.u32Reg = nReg;
        tParam.u32Data = 0;
        DRV_SENSOR_IF_I2cRead(nPad, &tParam);
        CamOsPrintf("snr i2c read Data=0x%X\n", tParam.u32Data);
        return;
    }

    if (CamOsStrncmp(cmd, "i2c_write", CamOsStrlen("i2c_write")) == 0)
    {
        u32 nPad = 0;
        u32 nSlave = 0;
        u32 nRegLen = 0;
        u32 nDataLen = 0;
        u32 nReg = 0;
        u32 nData = 0;
        SensorI2cParam_t tParam;

        CamOsSscanf(pCmdStr, "%127s %u %x %u %u %x %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg, &nData);
        SNR_LOG(SNR_LOG_MSG, "I2C Write: PAD=%u, SlaveAddr=0x%X, Fmt=A%uD%u, Reg=0x%X, Data=0x%X", nPad, nSlave, nRegLen * 8, nDataLen * 8, nReg, nData);
        SNR_LOG(SNR_LOG_MSG, "\n");

        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32I2cSpeed = 200000;
        tParam.u32Reg = nReg;
        tParam.u32Data = nData;
        DRV_SENSOR_IF_I2cWrite(nPad, &tParam);
        return;
    }

    if (CamOsStrncmp(cmd, "notify", CamOsStrlen("notify")) == 0)
    {
        u32 nCh = 0;
        u32 nStage = 0;

        CamOsSscanf(pCmdStr, "%127s %u %u", cmd, &nCh, &nStage);
        SNR_LOG(SNR_LOG_MSG, "nCh=%u, Stage=%u\n", nCh, nStage);
        DRV_SENSOR_IF_AeNotify(nCh, nStage);
        return;
    }

    if (CamOsStrncmp(cmd, "resume", CamOsStrlen("resume")) == 0)
    {
        u32 nPad = 0;

        CamOsSscanf(pCmdStr, "%127s %u", cmd, &nPad);
        DRV_SENSOR_IF_Resume(nPad, 0);
        SNR_LOG(SNR_LOG_ERR, "nPad=%u resume", nPad);
        return;
    }

    if (CamOsStrncmp(cmd, "suspend", CamOsStrlen("suspend")) == 0)
    {
        u32 nPad = 0;

        CamOsSscanf(pCmdStr, "%127s %u", cmd, &nPad);
        DRV_SENSOR_IF_Suspend(nPad);
        SNR_LOG(SNR_LOG_ERR, "nPad=%u suspend", nPad);
    }
}
