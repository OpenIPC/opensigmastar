#include "isp_macros.h"

bool DRV_ISP_IsSensorBindValid(u32 id)
{
    bool ret;

    if (id == 0xffffffff)
    {
        ret = false;
        return ret;
    }
    ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_Exist(id) == 0;
    return ret;
}

int DRV_ISP_SensorSetShutter(u32 chn, u32 shutter)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(chn, shutter);
}

int DRV_ISP_SensorSetGain(u32 chn, u32 gain)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(chn, gain);
}

int DRV_ISP_SensorGetShutter(u32 chn, u32 *pShutter)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUs(chn, pShutter);
}

int DRV_ISP_SensorGetGain(u32 chn, u32 *pGain)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetGain(chn, pGain);
}

int DRV_ISP_SensorGetFps(u32 chn, u32 *pFps)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS(chn, pFps);
}

int DRV_ISP_SensorTryGain(u32 chn, u32 gain)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryGain(chn, gain);
}

int DRV_ISP_SensorTryShutter(u32 chn, u32 us)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryShutter(chn, us);
}

int DRV_ISP_SensorGetPlaneMode(u32 pad, u8 *pPlaneMode)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneMode(pad, pPlaneMode);
}

int DRV_ISP_SensorGetPlaneInfoByChn(u32 chn, void *pInfo)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(chn, pInfo);
}

void DRV_ISP_SensorAeNotify(ISP_ChnData_t *pChnData)
{
    u32 i;
    u32 vifChnId;
    u32 snrHdrPipeNum;

    if (pChnData == NULL)
    {
        ISP_ERR(143, "null pointer err\n");
        return;
    }
    vifChnId = pChnData->snrData.vifChnId;
    if (HAL_ISP_DbgGetSkipFuncCfg(0, pChnData->chn, E_ISP_SKIP_FUNC_SENSOR))
    {
        return;
    }
    snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
    if (snrHdrPipeNum < 1 || vifChnId & 3)
    {
        snrHdrPipeNum = 1;
    }
    for (i = 0; i < snrHdrPipeNum; i++)
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(vifChnId + i, E_SENSOR_FRAME_ACTIVE);
    }
}

int DRV_ISP_SensorI2CRead(ISP_ChnData_t *pChnData, CusSensorI2cParam_t *pParam)
{
    SensorI2cParam_t param;

    memset(&param, 0, sizeof(param));
    if (pChnData->snrData.bindId == 0xffffffff)
    {
        ISP_ERR(176, "ch: %d data:NULL\n", pChnData->chn);
        return -1;
    }
    CamOsMemcpy(&param, pParam, sizeof(param));
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cRead(pChnData->snrData.bindId, &param);
    pParam->u32Data = param.u32Data;
    return 0;
}

int DRV_ISP_SensorI2CWrite(ISP_ChnData_t *pChnData, CusSensorI2cParam_t *pParam)
{
    SensorI2cParam_t param;

    memset(&param, 0, sizeof(param));
    if (pChnData->snrData.bindId == 0xffffffff)
    {
        ISP_ERR(196, "ch: %d data:NULL\n", pChnData->chn);
        return -1;
    }
    CamOsMemcpy(&param, pParam, sizeof(param));
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cWrite(pChnData->snrData.bindId, &param);
    return 0;
}

int DRV_ISP_SensorVcmSetPos(u32 chn, u32 pos)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmSetPos(chn, pos);
}

int DRV_ISP_SensorVcmGetCurPos(u32 chn, u32 *curPos)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmGetCurPos(chn, curPos);
}

int DRV_ISP_SensorVcmGetMinMaxPos(u32 chn, u32 *minPos, u32 *maxPos)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmGetMinMaxPos(chn, minPos, maxPos);
}

int DRV_ISP_SensorGetHdrCtrlTable(u32 pad, u32 *pHdrCtlTable)
{
    *pHdrCtlTable = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetShutterGainShare(pad);
    return 0;
}

u64 DRV_ISP_SensorGetFrameCnt(u32 chn)
{
    return g_miVifInternalApis.DRV_VIF_GetSensorFrmCnt64(chn);
}

void DRV_ISP_SensorRegisterCallback(u32 type, u32 id, void *cb)
{
    g_miVifInternalApis.DRV_VIF_ISP_RegisterCallback(type, id, cb);
}

void DRV_ISP_SensorUnRegisterCallback(u32 type, u32 id)
{
    g_miVifInternalApis.DRV_VIF_ISP_UnRegisterCallback(type, id);
}

int DRV_ISP_SensorGetTempInfo(u32 chn, u32 *pTemp)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetTempInfo(chn, pTemp);
}

int DRV_ISP_SensorGetPmStatus(u32 pad, MI_U32 *pStatus)
{
    return g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(pad, pStatus);
}

u8 DRV_ISP_VifSnrPad2VifChn(u8 snrPadId)
{
    u8 groupId = 0;
    u8 planeId = 0;
    u8 vifDevId = 255;

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SnrPad2GroupId(snrPadId, &groupId, &planeId);
    g_miVifInternalApis.DRV_VIF_Group2DevId(groupId, &vifDevId);
    return vifDevId;
}

int DRV_ISP_SensorSetAwbGain(u32 chn, u32 rgain, u32 ggain, u32 bgain, u8 *snrReverseEn)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetAwbGain(chn, rgain, ggain, bgain, snrReverseEn);
}

int DRV_ISP_SensorSetAwbGainRatio(u32 chn, u32 rgainRatio, u32 ggainRatio, u32 bgainRatio)
{
    return g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetAwbGainRatio(chn, rgainRatio, ggainRatio, bgainRatio);
}

int DRV_ISP_VifNormalWdmaCfg(u16 wdmaId, u16 width, u16 height, VIF_DATAPRECISION inPrec)
{
    return g_miVifInternalApis.DRV_VIF_NormalWdmaCfg(wdmaId, width, height, inPrec);
}

int DRV_ISP_VifNormalWdmaQueueBuff(u16 wdmaId, u64 addr, u16 multiPushEn)
{
    return g_miVifInternalApis.DRV_VIF_NormalWdmaQueueBuff(wdmaId, addr, multiPushEn);
}

int DRV_ISP_VifMultiPushSet(VIF_MultiPush_t cfg)
{
    return g_miVifInternalApis.DRV_VIF_MultiPushSet(cfg);
}

int DRV_ISP_VifStaWdmaQueueBuff(u8 aePipe, u8 afPipe, u64 phyAddrAe, u64 phyAddrAf, u32 aeSize, u32 afSize)
{
    return g_miVifInternalApis.DRV_VIF_StaWdmaQueueBuff(aePipe, afPipe, phyAddrAe, phyAddrAf, aeSize, afSize);
}

int DRV_ISP_VifStaIqParamSet(u8 sensorPad, VIF_IqCfg_t *iqCfg)
{
    return g_miVifInternalApis.DRV_VIF_IqParamSet(sensorPad, iqCfg);
}

void DRV_ISP_VifAiLog12to8Set(MI_U16 wdmaId, log12to8cfg_t *cfg)
{
    g_miVifInternalApis.DRV_VIF_Log12to8Set(wdmaId, cfg);
}

void DRV_ISP_VifStaSetStaRegUpdateMode(VIF_StaUpdateCfg_t *staCfg)
{
    g_miVifInternalApis.DRV_VIF_SetStaRegUpdateMode(staCfg);
}

int DRV_ISP_VifStaSetUpdate(void *pIspVifStaParam)
{
    return g_miVifInternalApis.DRV_VIF_StaSetUpdate(pIspVifStaParam);
}

int DRV_ISP_VifSetFormat(u32 chn, MI_SYS_PixelFormat_e format)
{
    return g_miVifInternalApis.mi_vif_IspSetExceptPixelFormat((u8)chn, format);
}

int DRV_ISP_GetUserSensorShutterGain(u32 chn, mi_vif_InternalMetaData_t *pParam)
{
    return (u32)g_miVifInternalApis.mi_vif_GetUserSensorShutterGain(chn, pParam);
}

int DRV_ISP_SensorGetAeHdrModeBySensorGainShutter(u32 aeGainCtrlNum, u32 aeShutterCtlNum, u8 isHdrMode, u8 *pHdrMode)
{
    u8 hdrMode;

    hdrMode = 0;
    if (isHdrMode != 0)
    {
        if (aeGainCtrlNum == 1)
        {
            if (aeShutterCtlNum != 2)
            {
                return 0;
            }
            *pHdrMode = 2;
            return 0;
        }
        if (aeGainCtrlNum == 2)
        {
            if (aeShutterCtlNum == 1)
            {
                hdrMode = 3;
            }
            else
            {
                if (aeShutterCtlNum != 2)
                {
                    return 0;
                }
                hdrMode = 1;
            }
        }
        else
        {
            if (aeGainCtrlNum != 3)
            {
                return 0;
            }
            if (aeShutterCtlNum != 3)
            {
                return 0;
            }
            hdrMode = 4;
        }
    }
    *pHdrMode = hdrMode;
    return 0;
}

int DRV_ISP_SensorSwitch(ISP_ChnData_t *pChnData)
{
    u32 devIdBySnrPadId;
    u32 snrPad;
    ISP_CmdqIf_t *pRegCmdIf;

    pRegCmdIf = &gp_ispModule->ispHwDev[pChnData->dev]->regCmdIf;
    if (!pChnData->snrData.snrSwitch.flag)
    {
        g_miVifInternalApis.DRV_VIF_SwitchRealtimeVifCh(pChnData->dev, pRegCmdIf, 0, pChnData->snrData.vifChnId, 1);
        return 0;
    }
    snrPad = pChnData->snrData.snrSwitch.snrPad;
    pChnData->snrData.snrSwitch.flag = false;
    devIdBySnrPadId = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetDevIdBySnrPadId(snrPad);
    g_miVifInternalApis.DRV_VIF_SwitchRealtimeVifCh(pChnData->dev, pRegCmdIf, 0, devIdBySnrPadId, 0);
    ISP_INF(448, "chn:%d switch snr:%d dev:%d\n", pChnData->chn, pChnData->snrData.snrSwitch.snrPad, devIdBySnrPadId);
    return 0;
}
