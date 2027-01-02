#include "cam_os_wrapper.h"
#include "sensor/mi_sensor_internal.h"
#include "../../../../hal/pub/hal_sensor_if_pub.h"
#include "../../../inc/sensorif/drv_sensor_if.h"
#include "../../../inc/sensorif/sensorif_log.h"
#include "../../../inc/sensorif/sensorif_ut.h"

void DrvSensorIfUt(const char *pCmdStr)
{
    char cmd[128];

    CamOsSscanf(pCmdStr, "%s", cmd);

    if (CamOsStrncmp(cmd, "planemode", CamOsStrlen("planemode")) == 0)
    {
        u32 nSnrPAD;
        u32 u8HdrMode;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &u8HdrMode);
        DRV_SENSOR_IF_SetPlaneMode(nSnrPAD, u8HdrMode);
        return;
    }

    if (CamOsStrncmp(cmd, "enable", CamOsStrlen("enable")) == 0)
    {
        u32 nSnrPAD;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &nSnrPAD);
        DRV_SENSOR_IF_Init(nSnrPAD);
        return;
    }

    if (CamOsStrncmp(cmd, "disable", CamOsStrlen("disable")) == 0)
    {
        u32 nSnrPAD;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &nSnrPAD);
        DRV_SENSOR_IF_DeInit(nSnrPAD);
        return;
    }

    if (CamOsStrncmp(cmd, "set_res", CamOsStrlen("set_res")) == 0)
    {
        u32 nSnrPAD;
        u32 nRes;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &nRes);
        DRV_SENSOR_IF_SetRes(nSnrPAD, nRes);
        return;
    }

    if (CamOsStrncmp(cmd, "fps", CamOsStrlen("fps")) == 0)
    {
        u32 nFpsX1000;
        u32 nSnrPAD;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nSnrPAD, &nFpsX1000);
        DRV_SENSOR_IF_SetFPS(nSnrPAD, nFpsX1000);
        return;
    }

    if (CamOsStrncmp(cmd, "shutter", CamOsStrlen("shutter")) == 0)
    {
        u32 nCh;
        u32 nShutterUs;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nShutterUs);
        DRV_SENSOR_IF_SetUs(nCh, nShutterUs);
        return;
    }

    if (CamOsStrncmp(cmd, "gain", CamOsStrlen("gain")) == 0)
    {
        u32 nCh;
        u32 nGain;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nGain);
        DRV_SENSOR_IF_SetGain(nCh, nGain);
        return;
    }

    if (CamOsStrncmp(cmd, "mf", CamOsStrlen("mf")) == 0)
    {
        u32 nPad;
        u32 bMirror;
        u32 bFlip;

        CamOsSscanf(pCmdStr, "%s %u %u %u", cmd, &nPad, &bMirror, &bFlip);
        DRV_SENSOR_IF_SetOrien(nPad, bMirror, bFlip);
    }

    if (CamOsStrncmp(cmd, "ircfg", CamOsStrlen("ircfg")) == 0)
    {
        u32 nPad;
        u32 nShutterType;
        u32 nPwmId;
        u32 bLedEn;
        u64 nDuty;
        u64 nPeriod;
        CUS_SNR_IR_Attr_t stIrCfg;

        CamOsSscanf(pCmdStr, "%s %u %u %u %u %llu %llu", cmd, &nPad, &nShutterType, &nPwmId, &bLedEn, &nDuty, &nPeriod);
        stIrCfg.bLedEn = bLedEn;
        stIrCfg.eShutterType = nShutterType;
        stIrCfg.nPwm_Duty = nDuty;
        stIrCfg.nPwm_period = nPeriod;
        stIrCfg.nPwm_Id = nPwmId;
        DRV_SENSOR_IF_IrControl(nPad, &stIrCfg);
    }

    if (CamOsStrncmp(cmd, "i2c_read", CamOsStrlen("i2c_read")) == 0)
    {
        u32 nPad;
        u32 nSlave;
        u32 nRegLen;
        u32 nDataLen;
        u32 nReg;
        SensorI2cParam_t tParam;

        CamOsSscanf(pCmdStr, "%s %u %x %u %u %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg);

        tParam.u32I2cSpeed = 200000;
        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32Reg = nReg;
        tParam.u32Data = 0;
        DRV_SENSOR_IF_I2cRead(nPad, &tParam);
        return;
    }

    if (CamOsStrncmp(cmd, "i2c_write", CamOsStrlen("i2c_write")) == 0)
    {
        u32 nPad;
        u32 nSlave;
        u32 nRegLen;
        u32 nDataLen;
        u32 nReg;
        u32 nData;
        SensorI2cParam_t tParam;

        CamOsSscanf(pCmdStr, "%s %u %x %u %u %x %x", cmd, &nPad, &nSlave, &nRegLen, &nDataLen, &nReg, &nData);

        tParam.u32I2cSpeed = 200000;
        tParam.u32SlaveAddr = nSlave;
        tParam.u32RegLen = nRegLen;
        tParam.u32DataLen = nDataLen;
        tParam.u32Reg = nReg;
        tParam.u32Data = nData;
        DRV_SENSOR_IF_I2cWrite(nPad, &tParam);
        return;
    }

    if (CamOsStrncmp(cmd, "notify", CamOsStrlen("notify")) == 0)
    {
        u32 nCh;
        u32 nStage;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nStage);
        DRV_SENSOR_IF_AeNotify(nCh, nStage);
        return;
    }

    if (CamOsStrncmp(cmd, "setpos", CamOsStrlen("setpos")) == 0)
    {
        u32 nCh;
        u32 nPos;

        CamOsSscanf(pCmdStr, "%s %u %u", cmd, &nCh, &nPos);
        DRV_SENSOR_IF_VcmSetPos(nCh, nPos);
        return;
    }

    if (CamOsStrncmp(cmd, "getcurpos", CamOsStrlen("getcurpos")) == 0)
    {
        u32 nCh;
        u32 nPos;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &nCh);
        DRV_SENSOR_IF_VcmGetCurPos(nCh, &nPos);
        return;
    }

    if (CamOsStrncmp(cmd, "getposrange", CamOsStrlen("getposrange")) == 0)
    {
        u32 nCh;
        u32 nMinPos;
        u32 nMaxPos;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &nCh);
        DRV_SENSOR_IF_VcmGetMinMaxPos(nCh, &nMinPos, &nMaxPos);
        return;
    }
}
