#include <string.h>
#include "sgs_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "mi_isp_awb_datatype.h"
#include "isp_3a_if.h"
#include "cam_os_wrapper.h"
#include "iq_utility.h"
#include "drv_cam_ae.h"
#include "calibration_api.h"
#include "drv_cam_awb.h"
#include "mi_isp_af_datatype.h"
#include "mi_common_datatype.h"
#include "drv_cam_af.h"
#include "isp/mi_isp_api_id.h"
#include "isp/mi_isp_datatype.h"
#define SUCCESS 0
#define FALSE 0

#define ISP3A_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define ISP3A_MAX(a, b) (((a) > (b)) ? (a) : (b))

#define ISP_API_CALL(func, handle, type)                                                      \
    if (nSize != sizeof(type))                                                                \
    {                                                                                         \
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", nCtlID);   \
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;                                                                            \
    }                                                                                         \
    ret = func(handle, (type *)pData)

#define AF_API_CALL(func, type)                                                               \
    if (nSize != sizeof(type))                                                                \
    {                                                                                         \
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", nCtlID);   \
        return MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH;                                                                            \
    }                                                                                         \
    {                                                                                         \
        cam_af_handle_t *pAfHandle = (cam_af_handle_t *)pAFHandle;                            \
        if (pAfHandle)                                                                        \
        {                                                                                     \
            ret = pAfHandle->func(pAFHandle, (type *)pData);                                  \
        }                                                                                     \
        else                                                                                  \
        {                                                                                     \
            MS_U8 *ptr = (MS_U8 *)pData;                                                            \
            memset(ptr, 0, sizeof(type));                                                     \
            ret = MI_ISP_IQ_ERR_NULL_POINTER;                                                                          \
        }                                                                                     \
    }

MS_S32 ISP_3A_IF_AeGetHistWghtY(AeHandle hAe, MI_ISP_AE_HistWeightYType_t *eAeHistWghtY);
MS_S32 ISP_3A_IF_AeQueryExposureInfo(AeHandle hAe, MI_ISP_AE_ExpoInfoType_t *sExpInfo);
MS_S32 ISP_3A_IF_AeSetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp);
MS_S32 ISP_3A_IF_AeGetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp);
MS_S32 ISP_3A_IF_AeSetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode);
MS_S32 ISP_3A_IF_AeGetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode);
MS_S32 ISP_3A_IF_AeSetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 ISP_3A_IF_AeGetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 ISP_3A_IF_AeSetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 ISP_3A_IF_AeGetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 ISP_3A_IF_AeSetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState);
MS_S32 ISP_3A_IF_AeGetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState);
MS_S32 ISP_3A_IF_AeSetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget);
MS_S32 ISP_3A_IF_AeGetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget);
MS_S32 ISP_3A_IF_AeSetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin);
MS_S32 ISP_3A_IF_AeGetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin);
MS_S32 ISP_3A_IF_AeSetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit);
MS_S32 ISP_3A_IF_AeGetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit);
MS_S32 ISP_3A_IF_AeSetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 ISP_3A_IF_AeGetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 ISP_3A_IF_AeSetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 ISP_3A_IF_AeGetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 ISP_3A_IF_AeSetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType);
MS_S32 ISP_3A_IF_AeGetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType);
MS_S32 ISP_3A_IF_AeSetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt);
MS_S32 ISP_3A_IF_AeGetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt);
MS_S32 ISP_3A_IF_AeSetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker);
MS_S32 ISP_3A_IF_AeGetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker);
MS_S32 ISP_3A_IF_AeSetFlickerEx(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker);
MS_S32 ISP_3A_IF_AeGetFlickerEx(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker);
MS_S32 ISP_3A_IF_AeGetFlickerInfo(AeHandle hAe, MI_ISP_AE_FlickerExInfoType_t *sFlickerInfo);
MS_S32 ISP_3A_IF_AeSetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy);
MS_S32 ISP_3A_IF_AeGetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy);
MS_S32 ISP_3A_IF_AeSetStrategyEx(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy);
MS_S32 ISP_3A_IF_AeGetStrategyEx(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy);
MS_S32 ISP_3A_IF_AeGetStrategyExInfo(AeHandle hAe, MI_ISP_AE_StrategyExInfoType_t *sStrategyInfo);
MS_S32 ISP_3A_IF_AeSetRgbirAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE);
MS_S32 ISP_3A_IF_AeGetRgbirAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE);
MS_S32 ISP_3A_IF_AeSetAeHdr(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr);
MS_S32 ISP_3A_IF_AeGetAeHdr(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr);
MS_S32 ISP_3A_IF_AeSetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer);
MS_S32 ISP_3A_IF_AeGetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer);
MS_S32 ISP_3A_IF_AeSetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect);
MS_S32 ISP_3A_IF_AeGetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect);
MS_S32 ISP_3A_IF_AeSetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt);
MS_S32 ISP_3A_IF_AeGetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt);
MS_S32 ISP_3A_IF_AeGetDayNightInfo(AeHandle hAe, MI_ISP_AE_DaynightInfoType_t *sDayNightInfo);
MS_S32 ISP_3A_IF_AwbSetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr);
MS_S32 ISP_3A_IF_AwbGetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr);
MS_S32 ISP_3A_IF_AwbSetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx);
MS_S32 ISP_3A_IF_AwbGetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx);
MS_S32 ISP_3A_IF_AwbQueryInfo(AwbHandle hAwb, MI_ISP_AWB_QueryInfoType_t *sWBInfo);
MS_S32 ISP_3A_IF_AwbSetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea);
MS_S32 ISP_3A_IF_AwbGetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea);
MS_S32 ISP_3A_IF_AwbGetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CurCtCaliType_t *sLightArea);
MS_S32 ISP_3A_IF_AwbSetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight);
MS_S32 ISP_3A_IF_AwbGetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight);
MS_S32 ISP_3A_IF_AwbGetHwStats(AwbHandle hAwb, MI_ISP_AWB_HwStatisticsType_t *sHWStatis);
MS_S32 ISP_3A_IF_AwbGetCTStats(AwbHandle hAwb, MI_ISP_AWB_CtStatisticsType_t *pCtStatis);
MS_S32 ISP_3A_IF_AwbSetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr);
MS_S32 ISP_3A_IF_AwbGetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr);
MS_S32 ISP_3A_IF_AwbSetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *sCTMwb);
MS_S32 ISP_3A_IF_AwbGetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *pCTMwb);
MS_S32 ISP_3A_IF_AwbSetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect);
MS_S32 ISP_3A_IF_AwbGetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect);
MS_S32 ISP_3A_IF_AwbGetDayNightInfo(AwbHandle hAwb, MI_ISP_AWB_DaynightInfoType_t *sDayNightInfo);
MS_S32 ISP_3A_IF_AwbSetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer);
MS_S32 ISP_3A_IF_AwbGetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer);
MS_S32 ISP_3A_IF_AeSetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy);
MS_S32 ISP_3A_IF_AeGetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy);
MS_S32 ISP_3A_IF_AeSetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine);
MS_S32 ISP_3A_IF_AeGetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine);
MS_S32 ISP_3A_IF_AeGetPowerLineInfo(AeHandle hAe, MI_ISP_AE_PowerLineInfoType_t *sPLInfo);
MS_S32 ISP_3A_IF_AeGetVersionInfo(AeHandle hAe, MI_ISP_AE_VerInfoType_t *sVerInfo);
MS_S32 ISP_3A_IF_AwbSetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial);
MS_S32 ISP_3A_IF_AwbGetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial);
MS_S32 ISP_3A_IF_AwbSetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData);
MS_S32 ISP_3A_IF_AwbGetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData);
MS_S32 ISP_3A_IF_AwbSetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData);
MS_S32 ISP_3A_IF_AwbGetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData);
MS_S32 ISP_3A_IF_AwbQuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sSpecial);
MS_S32 ISP_3A_IF_AwbGetProAttrInfo(AwbHandle hAwb, MI_ISP_AWB_ProAttrInfoType_t *sData);
MS_S32 ISP_3A_IF_AwbGetVersionInfo(AwbHandle hAwb, MI_ISP_AWB_VerInfoType_t *sVerInfo);
MS_S32 ISP_3A_IF_AwbSetIncludeArea(AwbHandle hAwb, MI_ISP_AWB_IncludeAreaType_t *sData);
MS_S32 ISP_3A_IF_AwbGetIncludeArea(AwbHandle hAwb, MI_ISP_AWB_IncludeAreaType_t *sData);
MS_S32 ISP_3A_IF_AwbSetExcludeArea(AwbHandle hAwb, MI_ISP_AWB_ExcludeAreaType_t *sData);
MS_S32 ISP_3A_IF_AwbGetExcludeArea(AwbHandle hAwb, MI_ISP_AWB_ExcludeAreaType_t *sData);
MS_S32 ISP_3A_IF_CalIv30AwbCaliApply(AwbHandle hAwb, void *pData);
MS_S32 ISP_3A_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 nSize, const void *pData);
MS_S32 ISP_3A_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 nSize, const void *pData);

MS_S32 ISP_3A_IF_AeGetHistWghtY(AeHandle hAe, MI_ISP_AE_HistWeightYType_t *eAeHistWghtY)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    eAeHistWghtY->u32LumY = pAeHandle->pAE_GetLumY(hAe);
    eAeHistWghtY->u32AvgY = pAeHandle->pAE_GetAvgY(hAe);
    ret = pAeHandle->pAE_GetHist(hAe, eAeHistWghtY->u32Hits);

    return ret;
}

MS_S32 ISP_3A_IF_AeQueryExposureInfo(AeHandle hAe, MI_ISP_AE_ExpoInfoType_t *sExpInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExpInfo->stExpoValueLong.u32FNx10 = (MS_U16)sExpInfo->stExpoValueLong.u32FNx10;
    sExpInfo->stExpoValueShort.u32FNx10 = (MS_U16)sExpInfo->stExpoValueShort.u32FNx10;

    sExpInfo->bIsStable = pAeHandle->pAE_isStable(hAe);
    sExpInfo->bIsReachBoundary = pAeHandle->pAE_isReachBoundary(hAe);

    pAeHandle->pAE_GetCurExpo(hAe, (MS_U16 *)&sExpInfo->stExpoValueLong.u32FNx10, &sExpInfo->stExpoValueLong.u32SensorGain,
                              &sExpInfo->stExpoValueLong.u32ISPGain, &sExpInfo->stExpoValueLong.u32US);
    ret = pAeHandle->pAE_GetCurShortExpo(hAe, (MS_U16 *)&sExpInfo->stExpoValueShort.u32FNx10, &sExpInfo->stExpoValueShort.u32SensorGain,
                                         &sExpInfo->stExpoValueShort.u32ISPGain, &sExpInfo->stExpoValueShort.u32US);
    if (ret != SUCCESS)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    ret = ISP_3A_IF_AeGetHistWghtY(hAe, &sExpInfo->stHistWeightY);
    if (ret != SUCCESS)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sExpInfo->u32LVx10 = pAeHandle->pAE_GetCurLV(hAe);
    sExpInfo->s32BV = pAeHandle->pAE_GetCurBV(hAe);
    sExpInfo->u32SceneTarget = pAeHandle->u4SceneTargetx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetEVComp(hAe, sAeEvComp->s32EV, sAeEvComp->u32Grad);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetEVComp(hAe, &sAeEvComp->s32EV, &sAeEvComp->u32Grad);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetExpMode(hAe, (AE_EXP_MODE)*mode);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetExpMode(hAe, (AE_EXP_MODE *)mode);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetManualExpo(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16FNx10 = 0;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetManualExpo(hAe, &u16FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
    sManualExp->u32FNx10 = u16FNx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetManualExpoShort(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16FNx10 = 0;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetManualExpoShort(hAe, &u16FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
    sManualExp->u32FNx10 = u16FNx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (*eState == E_SS_AE_STATE_PAUSE)
    {
        ret = pAeHandle->pAE_Pause(hAe);
    }
    else
    {
        ret = pAeHandle->pAE_Resume(hAe);
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeGetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_SM eAE_SMState = pAeHandle->pAE_GetSMState(hAe);

        switch (eAE_SMState)
        {
            case E_AE_SM_START:
            case E_AE_SM_CAL:
            case E_AE_SM_RESUME:
                *eState = E_SS_AE_STATE_NORMAL;
                break;
            case E_AE_SM_PAUSE:
            case E_AE_SM_STOP:
            case E_AE_SM_EXIT:
                *eState = E_SS_AE_STATE_PAUSE;
                break;
            default:
                break;
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeSetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetTarget(hAe, (INTP_LUT *)sAETarget);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_GetTarget(hAe, (INTP_LUT *)sAETarget);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_SetConvergeThd(hAe, sConvConditoin->stConvThrd.u32InThd, sConvConditoin->stConvThrd.u32OutThd);
    ret = pAeHandle->pAE_SetConvergeSpeed(hAe, sConvConditoin->stConvSpeed.u32SpeedX, sConvConditoin->stConvSpeed.u32SpeedY);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_GetConvergeThd(hAe, &sConvConditoin->stConvThrd.u32InThd, &sConvConditoin->stConvThrd.u32OutThd);
    ret = pAeHandle->pAE_GetConvergeSpeed(hAe, sConvConditoin->stConvSpeed.u32SpeedX, sConvConditoin->stConvSpeed.u32SpeedY);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExpLimit->u32MinShutterUS = ISP3A_MIN(ISP3A_MAX(sExpLimit->u32MinShutterUS, 1), pAeHandle->strPlainLongExpo.u4HWSensorMaxUS);
    sExpLimit->u32MaxShutterUS = ISP3A_MIN(ISP3A_MAX(sExpLimit->u32MaxShutterUS, 1), pAeHandle->strPlainLongExpo.u4HWSensorMaxUS);
    sExpLimit->u32MinFNx10 = ISP3A_MIN(ISP3A_MAX(sExpLimit->u32MinFNx10, 10), 220);
    sExpLimit->u32MaxFNx10 = ISP3A_MIN(ISP3A_MAX(sExpLimit->u32MaxFNx10, 10), 220);
    sExpLimit->u32MinISPGain = ISP3A_MAX(sExpLimit->u32MinISPGain, 1024);
    sExpLimit->u32MinSensorGain = ISP3A_MAX(sExpLimit->u32MinSensorGain, 1024);
    sExpLimit->u32MaxISPGain = ISP3A_MAX(sExpLimit->u32MaxISPGain, 1024);
    sExpLimit->u32MaxSensorGain = ISP3A_MAX(sExpLimit->u32MaxSensorGain, 1024);

    pAeHandle->pAE_SetMinMaxShutterUS(hAe, sExpLimit->u32MinShutterUS, sExpLimit->u32MaxShutterUS);
    pAeHandle->pAE_SetMinMaxAperture(hAe, sExpLimit->u32MinFNx10, sExpLimit->u32MaxFNx10);
    pAeHandle->pAE_SetMinGains(hAe, sExpLimit->u32MinISPGain, sExpLimit->u32MinSensorGain);
    ret = pAeHandle->pAE_SetMaxGains(hAe, sExpLimit->u32MaxISPGain, sExpLimit->u32MaxSensorGain);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16MinFNx10 = 0, u16MaxFNx10 = 0;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_GetMinMaxShutterUS(hAe, &sExpLimit->u32MinShutterUS, &sExpLimit->u32MaxShutterUS);
    pAeHandle->pAE_GetMinMaxAperture(hAe, &u16MinFNx10, &u16MaxFNx10);
    pAeHandle->pAE_GetMinGains(hAe, &sExpLimit->u32MinISPGain, &sExpLimit->u32MinSensorGain);
    ret = pAeHandle->pAE_GetMaxGains(hAe, &sExpLimit->u32MaxISPGain, &sExpLimit->u32MaxSensorGain);
    sExpLimit->u32MinFNx10 = u16MinFNx10;
    sExpLimit->u32MaxFNx10 = u16MaxFNx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
        strTBL.u2NumPoints = sExpTbl->u32NumPoints;
        ret = pAeHandle->pAE_SetPlainExpTbl(hAe, &strTBL, 1);
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeGetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        ret = pAeHandle->pAE_GetPlainExpTbl(hAe, &strTBL);
        if (ret == SUCCESS)
        {
            memcpy(sExpTbl->stExpoTbl, strTBL.ExpoTbl, sizeof(strTBL.ExpoTbl));
            sExpTbl->u32NumPoints = strTBL.u2NumPoints;
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeSetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
        strTBL.u2NumPoints = sExpTbl->u32NumPoints;
        ret = pAeHandle->pAE_SetPlainShortExpTbl(hAe, &strTBL, 1);
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeGetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        ret = pAeHandle->pAE_GetPlainShortExpTbl(hAe, &strTBL);
        if (ret == SUCCESS)
        {
            memcpy(sExpTbl->stExpoTbl, strTBL.ExpoTbl, sizeof(strTBL.ExpoTbl));
            sExpTbl->u32NumPoints = strTBL.u2NumPoints;
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeSetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetAEWinWgtType(hAe, (AE_WIN_WGT)*eSetAeWinWgtType);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetAEWinWgtType(hAe, (AE_WIN_WGT *)eSetAeWinWgtType);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_SetAEWinWgtType(hAe, (AE_WIN_WGT)sAeWinWgt->eTypeID);
    ret = pAeHandle->pAE_SetAEWinWgtTbl(hAe, sAeWinWgt->stParaAPI.u8AverageTbl, sAeWinWgt->stParaAPI.u8CenterTbl, sAeWinWgt->stParaAPI.u8SpotTbl);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_GetAEWinWgtType(hAe, (AE_WIN_WGT *)&sAeWinWgt->eTypeID);
    ret = pAeHandle->pAE_GetAEWinWgtTbl(hAe, sAeWinWgt->stParaAPI.u8AverageTbl, sAeWinWgt->stParaAPI.u8CenterTbl, sAeWinWgt->stParaAPI.u8SpotTbl);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    switch (*eFlicker)
    {
        case E_SS_AE_FLICKER_TYPE_DISABLE:
        default:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, E_AE_FLICKER_DISABLE);
            break;
        case E_SS_AE_FLICKER_TYPE_AUTO:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, E_AE_FLICKER_AUTO);
            break;
        case E_SS_AE_FLICKER_TYPE_60HZ:
        case E_SS_AE_FLICKER_TYPE_50HZ:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, E_AE_FLICKER_MANUAL);
            if (*eFlicker == E_SS_AE_FLICKER_TYPE_60HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, E_BANDING_60HZ);
            }
            else if (*eFlicker == E_SS_AE_FLICKER_TYPE_50HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, E_BANDING_50HZ);
            }
            break;
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeGetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_FLICKER_MODE ae_flicker_mode = E_AE_FLICKER_MANUAL;
        AE_BANDING ae_flicker = E_BANDING_60HZ;

        pAeHandle->pAE_GetFlickerMode(hAe, &ae_flicker_mode);

        if (ae_flicker_mode != E_AE_FLICKER_MANUAL)
        {
            *eFlicker = E_SS_AE_FLICKER_TYPE_DISABLE;
        }
        else
        {
            ret = pAeHandle->pAE_GetFlicker(hAe, &ae_flicker);
            if (ae_flicker == E_BANDING_60HZ)
            {
                *eFlicker = E_SS_AE_FLICKER_TYPE_60HZ;
            }
            else if (ae_flicker == E_BANDING_50HZ)
            {
                *eFlicker = E_SS_AE_FLICKER_TYPE_50HZ;
            }
            else
            {
                ret = MI_ISP_IQ_ERR_NOT_SUPPORT;
            }
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeSetFlickerEx(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_SetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetFlickerEx(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAeHandle->pAE_GetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetFlickerInfo(AeHandle hAe, MI_ISP_AE_FlickerExInfoType_t *sFlickerInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sFlickerInfo->bIsEffective = pAeHandle->strFlickerEx.bScoreEffective;
    sFlickerInfo->eFlickerType = pAeHandle->strFlickerEx.strParam.eFlickerType;
    sFlickerInfo->u16Score = pAeHandle->strFlickerEx.u2Score;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetAEStrategy(hAe, (AE_STRATEGY_PARAM *)sSetAeStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetAEStrategy(hAe, (AE_STRATEGY_PARAM *)sSetAeStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetStrategyEx(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetAEStrategyEX(hAe, (AE_STRATEGYEX_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetStrategyEx(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetAEStrategyEX(hAe, (AE_STRATEGYEX_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetStrategyExInfo(AeHandle hAe, MI_ISP_AE_StrategyExInfoType_t *sStrategyInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sStrategyInfo->u16GMBlendRatio = pAeHandle->strStrategyEx.strInfo.u2GMBlendRatio;
    sStrategyInfo->u16UpperLimitTargetx10 = pAeHandle->strStrategyEx.strInfo.u2UpperLimitTargetx10;
    sStrategyInfo->u16LowerLimitTargetx10 = pAeHandle->strStrategyEx.strInfo.u2LowerLimitTargetx10;
    sStrategyInfo->u16BTCntPcntx10 = pAeHandle->strStrategyEx.strInfo.u2BTCntPcntx10;
    sStrategyInfo->u16DTCntPcntx10 = pAeHandle->strStrategyEx.strInfo.u2DTCntPcntx10;
    sStrategyInfo->u16BTYx10 = pAeHandle->strStrategyEx.strInfo.u2BTYx10;
    sStrategyInfo->u16DTYx10 = pAeHandle->strStrategyEx.strInfo.u2DTYx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetRgbirAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetRGBIRAE(hAe, (AE_RGBIR_AE *)sRGBIRAE);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetRgbirAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetRGBIRAE(hAe, (AE_RGBIR_AE *)sRGBIRAE);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetAeHdr(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetAeHdrRatio(hAe, (AE_HDR_TYPE *)AeHdr);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetAeHdr(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetAeHdrRatio(hAe, (AE_HDR_TYPE *)AeHdr);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetStabilizerParam(hAe, (AE_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetStabilizerParam(hAe, (AE_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetDayNightDetectionParam(hAe, (AE_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetDayNightDetectionParam(hAe, (AE_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetLumaWgtParam(hAe, (AE_LUMA_WGT_TYPE_t *)sLumaWgt);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetLumaWgtParam(hAe, (AE_LUMA_WGT_TYPE_t *)sLumaWgt);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetDayNightInfo(AeHandle hAe, MI_ISP_AE_DaynightInfoType_t *sDayNightInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sDayNightInfo->bD2N = pAeHandle->strDNDetection.strInfo.bDay2Night;

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    MWB_PARAMS sMwbAttr;
    AWB_API_STATE eState;
    AWB_API_MODE eMode;
    AWB_CTLIMIT sCTLimit;
    MS_U8 LvIndex;
    MS_U8 CtIndex;
    MS_U32 ErrocCount = 0;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    eState = (AWB_API_STATE)sWBAttr->eState;
    pAwbHandle->pAWB_SetApiState(hAwb, eState);

    eMode = (AWB_API_MODE)sWBAttr->eOpType;
    pAwbHandle->pAWB_SetApiMode(hAwb, eMode);

    pAwbHandle->pAWB_SetConvergeSpeed(hAwb, sWBAttr->stAutoParaAPI.u8Speed);

    memcpy(&sMwbAttr, &sWBAttr->stManualParaAPI, sizeof(MWB_PARAMS));
    ErrocCount -= pAwbHandle->pAWB_SetMwbAttr(hAwb, &sMwbAttr);

    pAwbHandle->pAWB_SetAwbAdvMode(hAwb, sWBAttr->stAutoParaAPI.eAdvType);

    pAwbHandle->pAWB_SetConvergeThd(hAwb, sWBAttr->stAutoParaAPI.u8ConvInThd, sWBAttr->stAutoParaAPI.u8ConvOutThd);

    pAwbHandle->pAWB_SetGainStrength(hAwb, sWBAttr->stAutoParaAPI.u8RGStrength, sWBAttr->stAutoParaAPI.u8BGStrength);

    pAwbHandle->pAWB_SetAwbAlgMode(hAwb, (AWB_ALG_MODE)sWBAttr->stAutoParaAPI.eAlgType);

    sCTLimit.u2MaxRgain = sWBAttr->stAutoParaAPI.stCTLimit.u16MaxRgain;
    sCTLimit.u2MinRgain = sWBAttr->stAutoParaAPI.stCTLimit.u16MinRgain;
    sCTLimit.u2MaxBgain = sWBAttr->stAutoParaAPI.stCTLimit.u16MaxBgain;
    sCTLimit.u2MinBgain = sWBAttr->stAutoParaAPI.stCTLimit.u16MinBgain;
    pAwbHandle->pAWB_SetCtLimit(hAwb, sCTLimit);

    for (LvIndex = 0; LvIndex < 18; LvIndex++)
    {
        pAwbHandle->pAWB_SetLvColorTempWeight(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stLvWeight[LvIndex].u16Weight);
        pAwbHandle->pAWB_SetPreferRRatio(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stPreferRRatio[LvIndex].u16Ratio);
        pAwbHandle->pAWB_SetPreferBRatio(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stPreferBRatio[LvIndex].u16Ratio);
    }

    for (CtIndex = 0; CtIndex < 10; CtIndex++)
    {
        sWBAttr->stAutoParaAPI.u16WpWeight[CtIndex] = ISP3A_MAX(ISP3A_MIN(sWBAttr->stAutoParaAPI.u16WpWeight[CtIndex], 400), 1);
    }
    pAwbHandle->pAWB_SetWpWeight(hAwb, sWBAttr->stAutoParaAPI.u16WpWeight);

    pAwbHandle->pAWB_SetWeightWin(hAwb, sWBAttr->stAutoParaAPI.u32WeightWin);

    pAwbHandle->bForceUpdate = 1;

    if (ErrocCount)
    {
        ret = MI_ISP_IQ_ERR_3A_FAIL;
    }
    else
    {
        ret = SUCCESS;
    }

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    MWB_PARAMS sMwbAttr;
    AWB_API_STATE eState;
    AWB_API_MODE eMode;
    AWB_CTLIMIT sCTLimit;
    MS_U16 u2AwbAdvType = 0;
    MS_U16 u2AwbAlgMode = 0;
    MS_U8 LvIndex;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAwbHandle->pAWB_GetApiState(hAwb, &eState);
    sWBAttr->eState = (MI_ISP_AWB_SmStateType_e)eState;

    pAwbHandle->pAWB_GetApiMode(hAwb, &eMode);
    sWBAttr->eOpType = (MI_ISP_AWB_ModeType_e)eMode;

    pAwbHandle->pAWB_GetConvergeSpeed(hAwb, &sWBAttr->stAutoParaAPI.u8Speed);

    pAwbHandle->pAWB_GetMwbAttr(hAwb, &sMwbAttr);
    memcpy(&sWBAttr->stManualParaAPI, &sMwbAttr, sizeof(MWB_PARAMS));

    pAwbHandle->pAWB_GetAwbAdvMode(hAwb, &u2AwbAdvType);
    sWBAttr->stAutoParaAPI.eAdvType = (MI_ISP_AWB_AdvType_e)u2AwbAdvType;

    pAwbHandle->pAWB_GetConvergeThd(hAwb, &sWBAttr->stAutoParaAPI.u8ConvInThd, &sWBAttr->stAutoParaAPI.u8ConvOutThd);

    pAwbHandle->pAWB_GetGainStrength(hAwb, &sWBAttr->stAutoParaAPI.u8RGStrength, &sWBAttr->stAutoParaAPI.u8BGStrength);

    pAwbHandle->pAWB_GetAwbAlgMode(hAwb, &u2AwbAlgMode);
    sWBAttr->stAutoParaAPI.eAlgType = (MI_ISP_AWB_AlgoType_e)u2AwbAlgMode;

    pAwbHandle->pAWB_GetCtLimit(hAwb, &sCTLimit);
    sWBAttr->stAutoParaAPI.stCTLimit.u16MaxRgain = sCTLimit.u2MaxRgain;
    sWBAttr->stAutoParaAPI.stCTLimit.u16MinRgain = sCTLimit.u2MinRgain;
    sWBAttr->stAutoParaAPI.stCTLimit.u16MaxBgain = sCTLimit.u2MaxBgain;
    sWBAttr->stAutoParaAPI.stCTLimit.u16MinBgain = sCTLimit.u2MinBgain;

    for (LvIndex = 0; LvIndex < 18; LvIndex++)
    {
        pAwbHandle->pAWB_GetLvColorTempWeight(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stLvWeight[LvIndex].u16Weight);
        pAwbHandle->pAWB_GetPreferRRatio(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stPreferRRatio[LvIndex].u16Ratio);
        pAwbHandle->pAWB_GetPreferBRatio(hAwb, LvIndex, sWBAttr->stAutoParaAPI.stPreferBRatio[LvIndex].u16Ratio);
    }

    ret = pAwbHandle->pAWB_GetWpWeight(hAwb, sWBAttr->stAutoParaAPI.u16WpWeight);

    pAwbHandle->pAWB_GetWeightWin(hAwb, sWBAttr->stAutoParaAPI.u32WeightWin);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    ADV_PARAMS *sExtraLT;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExtraLT = (ADV_PARAMS *)CamOsMemCalloc(1, sizeof(ADV_PARAMS));
    if (sExtraLT == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sExtraLT->bEnable = sWBAttrEx->bExtraLightEn;

    for (i = 0; i < 4; i++)
    {
        sExtraLT->stUserArea[i].u2WhiteRgain = sWBAttrEx->stLightInfo[i].u16WhiteRgain;
        sExtraLT->stUserArea[i].u2WhiteBgain = sWBAttrEx->stLightInfo[i].u16WhiteBgain;
        sExtraLT->stUserArea[i].uAreaSize = sWBAttrEx->stLightInfo[i].u8AreaSize;
        sExtraLT->stUserArea[i].bExclude = sWBAttrEx->stLightInfo[i].bExclude;
    }

    ret = pAwbHandle->pAWB_SetUserExtraArea(hAwb, *sExtraLT);

    CamOsMemRelease(sExtraLT);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    ADV_PARAMS *sExtraLT;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExtraLT = (ADV_PARAMS *)CamOsMemCalloc(1, sizeof(ADV_PARAMS));
    if (sExtraLT == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    ret = pAwbHandle->pAWB_GetUserExtraArea(hAwb, sExtraLT);

    sWBAttrEx->bExtraLightEn = sExtraLT->bEnable;

    for (i = 0; i < 4; i++)
    {
        sWBAttrEx->stLightInfo[i].u16WhiteRgain = sExtraLT->stUserArea[i].u2WhiteRgain;
        sWBAttrEx->stLightInfo[i].u16WhiteBgain = sExtraLT->stUserArea[i].u2WhiteBgain;
        sWBAttrEx->stLightInfo[i].u8AreaSize = sExtraLT->stUserArea[i].uAreaSize;
        sWBAttrEx->stLightInfo[i].bExclude = sExtraLT->stUserArea[i].bExclude;
    }

    CamOsMemRelease(sExtraLT);

    return ret;
}

MS_S32 ISP_3A_IF_AwbQueryInfo(AwbHandle hAwb, MI_ISP_AWB_QueryInfoType_t *sWBInfo)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sWBInfo->bIsStable = pAwbHandle->IsStable;
    sWBInfo->u16ColorTemp = pAwbHandle->u2ColorTemp;
    sWBInfo->u16Rgain = pAwbHandle->sCurIspGain.u4Rgain;
    sWBInfo->u16Grgain = pAwbHandle->sCurIspGain.u4Grgain;
    sWBInfo->u16Gbgain = pAwbHandle->sCurIspGain.u4Gbgain;
    sWBInfo->u16Bgain = pAwbHandle->sCurIspGain.u4Bgain;
    sWBInfo->u8WPInd = pAwbHandle->sMultiLS.uRefWPInd;
    sWBInfo->bMultiLSDetected = pAwbHandle->sMultiLS.sInfo.bMultiLSDetected;
    sWBInfo->u8FirstLSInd = pAwbHandle->sMultiLS.sInfo.uFisrtLSInd;
    sWBInfo->u8SecondLSInd = pAwbHandle->sMultiLS.sInfo.uSecondLSInd;

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetGoldenLightArea(hAwb, (AWB_CT_CALIB_S *)sLightArea);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetGoldenLightArea(hAwb, (AWB_CT_CALIB_S *)sLightArea);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CurCtCaliType_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetCurLightArea(hAwb, (AWB_CT_PARAMS_S *)sLightArea);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (uLvIndex < 18)
    {
        ret = pAwbHandle->pAWB_SetLvColorTempWeight(hAwb, uLvIndex, sCtWeight->u16Weight);
    }
    else
    {
        ret = MI_ISP_IQ_ERR_OUT_OF_ARRAY;
    }

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (sCtWeight == NULL)
    {
        CamOsPrintf("[%s] address is empty\n", __FUNCTION__);
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (uLvIndex < 18)
    {
        ret = pAwbHandle->pAWB_GetLvColorTempWeight(hAwb, uLvIndex, sCtWeight->u16Weight);
    }
    else
    {
        ret = MI_ISP_IQ_ERR_OUT_OF_ARRAY;
    }

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetHwStats(AwbHandle hAwb, MI_ISP_AWB_HwStatisticsType_t *sHWStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    CamOsMemcpy(sHWStatis, pAwbHandle->AwbInputParameter->pAwbStatis, sizeof(MI_ISP_AWB_HwStatisticsType_t));

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetCTStats(AwbHandle hAwb, MI_ISP_AWB_CtStatisticsType_t *pCtStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (pCtStatis == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetCTStatistics(hAwb, &pCtStatis->u16Width, &pCtStatis->u16Height, pCtStatis->u16StatisX, pCtStatis->u16StatisY);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pAwbHandle->sMultiLS.sParam.bEnable = ISP3A_MIN(sWBMultiLSAttr->bEnable, 1);
    pAwbHandle->sMultiLS.sParam.uSensitive = ISP3A_MAX(ISP3A_MIN(sWBMultiLSAttr->u8Sensitive, 10), 1);
    pAwbHandle->sMultiLS.sParam.uCaliStrength = ISP3A_MIN(sWBMultiLSAttr->u8CaliStrength, 100);

    {
        MS_U8 i;

        for (i = 0; i < 9; i++)
        {
            pAwbHandle->sMultiLS.sParam.u2CcmForHigh[i] = ISP3A_MIN(sWBMultiLSAttr->u16CcmForHigh[i], 0x1FFF);
            pAwbHandle->sMultiLS.sParam.u2CcmForLow[i] = ISP3A_MIN(sWBMultiLSAttr->u16CcmForLow[i], 0x1FFF);
        }
    }

    pAwbHandle->sMultiLS.sInfo.bApiCcmUpdate = 1;

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (sWBMultiLSAttr == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sWBMultiLSAttr->bEnable = pAwbHandle->sMultiLS.sParam.bEnable;
    sWBMultiLSAttr->u8Sensitive = pAwbHandle->sMultiLS.sParam.uSensitive;
    sWBMultiLSAttr->u8CaliStrength = pAwbHandle->sMultiLS.sParam.uCaliStrength;

    {
        MS_U8 i;

        for (i = 0; i < 9; i++)
        {
            sWBMultiLSAttr->u16CcmForHigh[i] = pAwbHandle->sMultiLS.sParam.u2CcmForHigh[i];
            sWBMultiLSAttr->u16CcmForLow[i] = pAwbHandle->sMultiLS.sParam.u2CcmForLow[i];
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *sCTMwb)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetCTMwb(hAwb, (CTMWB_PARAMS *)sCTMwb);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *pCTMwb)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetCTMwb(hAwb, (CTMWB_PARAMS *)pCTMwb);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetDayNightDetectionParam(hAwb, (AWB_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetDayNightDetectionParam(hAwb, (AWB_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetDayNightInfo(AwbHandle hAwb, MI_ISP_AWB_DaynightInfoType_t *sDayNightInfo)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sDayNightInfo->bN2D = pAwbHandle->sDNDetection.strInfo.bNight2Day;
    sDayNightInfo->u32N2D_VsbLtScore = pAwbHandle->sDNDetection.strInfo.u4N2D_VsbLtScore;

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetAEStrategyEX_ADV(hAe, (AE_STRATEGYEX_ADV_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetAEStrategyEX_ADV(hAe, (AE_STRATEGYEX_ADV_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 ISP_3A_IF_AeSetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetPowerLineParam(hAe, (AE_POWERLINE_FLICKER_PARAM *)sPowerLine);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetPowerLineParam(hAe, (AE_POWERLINE_FLICKER_PARAM *)sPowerLine);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetPowerLineInfo(AeHandle hAe, MI_ISP_AE_PowerLineInfoType_t *sPLInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetPowerLineInfo(hAe, (AE_POWERLINE_FLICKER_INFO *)sPLInfo);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetVersionInfo(AeHandle hAe, MI_ISP_AE_VerInfoType_t *sVerInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetVersionInfo(hAe, (AE_VERSION_INFO_TYPE_t *)sVerInfo);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetSpecialCase(hAwb, (AWB_SPECIALCASE_PARAM *)sSpecial);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetSpecialCase(hAwb, (AWB_SPECIALCASE_PARAM *)sSpecial);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetStatisFilter(hAwb, (AWB_STATIS_FILTER_PARAM *)sData);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetStatisFilter(hAwb, (AWB_STATIS_FILTER_PARAM *)sData);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetStatisNr(hAwb, (AWB_STATIS_NR_PARAM *)sData);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetStatisNr(hAwb, (AWB_STATIS_NR_PARAM *)sData);

    return ret;
}

MS_S32 ISP_3A_IF_AwbQuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sSpecial)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetSpecialCaseInfo(hAwb, (AWB_SPECIALCASE_INFO *)sSpecial);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetProAttrInfo(AwbHandle hAwb, MI_ISP_AWB_ProAttrInfoType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetProAttrInfo(hAwb, (AWB_PROATTR_INFO *)sData);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetVersionInfo(AwbHandle hAwb, MI_ISP_AWB_VerInfoType_t *sVerInfo)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetVersionInfo(hAwb, (AWB_VERSION_INFO_TYPE_t *)sVerInfo);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetIncludeArea(AwbHandle hAwb, MI_ISP_AWB_IncludeAreaType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    PRO_INCLUDE_PARAMS *sIncludeParams;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sIncludeParams = (PRO_INCLUDE_PARAMS *)CamOsMemCalloc(1, sizeof(PRO_INCLUDE_PARAMS));
    if (sIncludeParams == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sIncludeParams->bEnable = sData->bEnable;

    for (i = 0; i < 8; i++)
    {
        sIncludeParams->bAreaEnable[i] = sData->stArea[i].bAreaEn;
        sIncludeParams->stBvWeightTbl[i].u2NumOfPoints = sData->stArea[i].u32NodeNum;
        memcpy(sIncludeParams->stBvWeightTbl[i].i4Y, sData->stArea[i].s32LutY_Weight, sizeof(sIncludeParams->stBvWeightTbl[i].i4Y));
        memcpy(sIncludeParams->stBvWeightTbl[i].i4X, sData->stArea[i].s32LutX_BV, sizeof(sIncludeParams->stBvWeightTbl[i].i4X));
        sIncludeParams->stAreaParam[i].uCenterX = sData->stArea[i].u8CenterX;
        sIncludeParams->stAreaParam[i].uCenterY = sData->stArea[i].u8CenterY;
        sIncludeParams->stAreaParam[i].uHalfWidth = sData->stArea[i].u8HalfWidth;
        sIncludeParams->stAreaParam[i].uHalfHeight = sData->stArea[i].u8HalfHeight;
        pAwbHandle->pAWB_SetUserProArea(hAwb, &sIncludeParams->stAreaParam[i], i, 1);
    }

    ret = pAwbHandle->pAWB_SetUserProIncludeParam(hAwb, sIncludeParams);

    CamOsMemRelease(sIncludeParams);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetIncludeArea(AwbHandle hAwb, MI_ISP_AWB_IncludeAreaType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    PRO_INCLUDE_PARAMS *sIncludeParams;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sIncludeParams = (PRO_INCLUDE_PARAMS *)CamOsMemCalloc(1, sizeof(PRO_INCLUDE_PARAMS));
    if (sIncludeParams == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    ret = pAwbHandle->pAWB_GetUserProIncludeParam(hAwb, sIncludeParams);

    sData->bEnable = sIncludeParams->bEnable;

    for (i = 0; i < 8; i++)
    {
        sData->stArea[i].bAreaEn = sIncludeParams->bAreaEnable[i];
        sData->stArea[i].u32NodeNum = sIncludeParams->stBvWeightTbl[i].u2NumOfPoints;
        memcpy(sData->stArea[i].s32LutY_Weight, sIncludeParams->stBvWeightTbl[i].i4Y, sizeof(sIncludeParams->stBvWeightTbl[i].i4Y));
        memcpy(sData->stArea[i].s32LutX_BV, sIncludeParams->stBvWeightTbl[i].i4X, sizeof(sIncludeParams->stBvWeightTbl[i].i4X));
        sData->stArea[i].u8CenterX = sIncludeParams->stAreaParam[i].uCenterX;
        sData->stArea[i].u8CenterY = sIncludeParams->stAreaParam[i].uCenterY;
        sData->stArea[i].u8HalfWidth = sIncludeParams->stAreaParam[i].uHalfWidth;
        sData->stArea[i].u8HalfHeight = sIncludeParams->stAreaParam[i].uHalfHeight;
    }

    CamOsMemRelease(sIncludeParams);

    return ret;
}

MS_S32 ISP_3A_IF_AwbSetExcludeArea(AwbHandle hAwb, MI_ISP_AWB_ExcludeAreaType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    PRO_EXCLUDE_PARAMS *sExcludeParams;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExcludeParams = (PRO_EXCLUDE_PARAMS *)CamOsMemCalloc(1, sizeof(PRO_EXCLUDE_PARAMS));
    if (sExcludeParams == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sExcludeParams->bEnable = sData->bEnable;
    sExcludeParams->stBvWeightTbl.u2NumOfPoints = sData->u32NodeNum;
    memcpy(sExcludeParams->stBvWeightTbl.i4Y, sData->s32LutY_Weight, sizeof(sExcludeParams->stBvWeightTbl.i4Y));
    memcpy(sExcludeParams->stBvWeightTbl.i4X, sData->s32LutX_BV, sizeof(sExcludeParams->stBvWeightTbl.i4X));

    for (i = 0; i < 8; i++)
    {
        sExcludeParams->bAreaEnable[i] = sData->stArea[i].bAreaEn;
        sExcludeParams->stFilter[i].s4BvThdLow = sData->stArea[i].s32BvThdLow;
        sExcludeParams->stFilter[i].s4BvThdHigh = sData->stArea[i].s32BvThdHigh;
        sExcludeParams->stFilter[i].u2CountThd = sData->stArea[i].u16CountThd;
        sExcludeParams->stAreaParam[i].uCenterX = sData->stArea[i].u8CenterX;
        sExcludeParams->stAreaParam[i].uCenterY = sData->stArea[i].u8CenterY;
        sExcludeParams->stAreaParam[i].uHalfWidth = sData->stArea[i].u8HalfWidth;
        sExcludeParams->stAreaParam[i].uHalfHeight = sData->stArea[i].u8HalfHeight;
        pAwbHandle->pAWB_SetUserProArea(hAwb, &sExcludeParams->stAreaParam[i], i, 0);
    }

    ret = pAwbHandle->pAWB_SetUserProExcludeParam(hAwb, sExcludeParams);

    CamOsMemRelease(sExcludeParams);

    return ret;
}

MS_S32 ISP_3A_IF_AwbGetExcludeArea(AwbHandle hAwb, MI_ISP_AWB_ExcludeAreaType_t *sData)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    PRO_EXCLUDE_PARAMS *sExcludeParams;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExcludeParams = (PRO_EXCLUDE_PARAMS *)CamOsMemCalloc(1, sizeof(PRO_EXCLUDE_PARAMS));
    if (sExcludeParams == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    ret = pAwbHandle->pAWB_GetUserProExcludeParam(hAwb, sExcludeParams);

    sData->bEnable = sExcludeParams->bEnable;
    sData->u32NodeNum = sExcludeParams->stBvWeightTbl.u2NumOfPoints;
    memcpy(sData->s32LutY_Weight, sExcludeParams->stBvWeightTbl.i4Y, sizeof(sExcludeParams->stBvWeightTbl.i4Y));
    memcpy(sData->s32LutX_BV, sExcludeParams->stBvWeightTbl.i4X, sizeof(sExcludeParams->stBvWeightTbl.i4X));

    for (i = 0; i < 8; i++)
    {
        sData->stArea[i].bAreaEn = sExcludeParams->bAreaEnable[i];
        sData->stArea[i].s32BvThdLow = sExcludeParams->stFilter[i].s4BvThdLow;
        sData->stArea[i].s32BvThdHigh = sExcludeParams->stFilter[i].s4BvThdHigh;
        sData->stArea[i].u16CountThd = sExcludeParams->stFilter[i].u2CountThd;
        sData->stArea[i].u8CenterX = sExcludeParams->stAreaParam[i].uCenterX;
        sData->stArea[i].u8CenterY = sExcludeParams->stAreaParam[i].uCenterY;
        sData->stArea[i].u8HalfWidth = sExcludeParams->stAreaParam[i].uHalfWidth;
        sData->stArea[i].u8HalfHeight = sExcludeParams->stAreaParam[i].uHalfHeight;
    }

    CamOsMemRelease(sExcludeParams);

    return ret;
}

MS_S32 ISP_3A_IF_CalIv30AwbCaliApply(AwbHandle hAwb, void *pData)
{
    MS_S32 ret = SUCCESS;
    MS_U8 _calibration_version;
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)hAwb;
    AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (awb_handle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (pData == NULL)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    _calibration_version = pHeader->u4Version;

    if (_calibration_version == 3)
    {
        AWB_CALI_UNIT_DATA_V3 *pCaliData = (AWB_CALI_UNIT_DATA_V3 *)pData;

        sAwbUnitCalib.u4HighCT = pCaliData->param.u4HighCT;
        sAwbUnitCalib.u4LowCT = pCaliData->param.u4LowCT;
        sAwbUnitCalib.u4CaliNum = pCaliData->param.uCaliNum;
        sAwbUnitCalib.sGolden.u2HighRg = pCaliData->sGolden.u2HighRg;
        sAwbUnitCalib.sGolden.u2HighBg = pCaliData->sGolden.u2HighBg;
        sAwbUnitCalib.sGolden.u2LowRg = pCaliData->sGolden.u2LowRg;
        sAwbUnitCalib.sGolden.u2LowBg = pCaliData->sGolden.u2LowBg;
        sAwbUnitCalib.sModule.u2HighRg = pCaliData->sModule.u2HighRg;
        sAwbUnitCalib.sModule.u2HighBg = pCaliData->sModule.u2HighBg;
        sAwbUnitCalib.sModule.u2LowRg = pCaliData->sModule.u2LowRg;
        sAwbUnitCalib.sModule.u2LowBg = pCaliData->sModule.u2LowBg;

        ret = awb_handle->pAWB_ApplyUnitCalibration(hAwb, &sAwbUnitCalib);

        pCaliData->param.u4HighCT = sAwbUnitCalib.u4HighCT;
        pCaliData->param.u4LowCT = sAwbUnitCalib.u4LowCT;
        pCaliData->param.uCaliNum = sAwbUnitCalib.u4CaliNum;
        pCaliData->sGolden.u2HighRg = sAwbUnitCalib.sGolden.u2HighRg;
        pCaliData->sGolden.u2HighBg = sAwbUnitCalib.sGolden.u2HighBg;
        pCaliData->sGolden.u2LowRg = sAwbUnitCalib.sGolden.u2LowRg;
        pCaliData->sGolden.u2LowBg = sAwbUnitCalib.sGolden.u2LowBg;
        pCaliData->sModule.u2HighRg = sAwbUnitCalib.sModule.u2HighRg;
        pCaliData->sModule.u2HighBg = sAwbUnitCalib.sModule.u2HighBg;
        pCaliData->sModule.u2LowRg = sAwbUnitCalib.sModule.u2LowRg;
        pCaliData->sModule.u2LowBg = sAwbUnitCalib.sModule.u2LowBg;

    }
    else if (_calibration_version == 4)
    {
        AWB_EX_CALI_UNIT_DATA_V3 *pCaliData = (AWB_EX_CALI_UNIT_DATA_V3 *)pData;

        sAwbUnitCalib.u4HighCT = pCaliData->param.u4HighCT;
        sAwbUnitCalib.u4LowCT = pCaliData->param.u4LowCT;
        sAwbUnitCalib.u4CaliNum = pCaliData->param.uCaliNum;
        sAwbUnitCalib.sGolden.u2HighRg = pCaliData->sGolden.u2HighRg;
        sAwbUnitCalib.sGolden.u2HighBg = pCaliData->sGolden.u2HighBg;
        sAwbUnitCalib.sGolden.u2LowRg = pCaliData->sGolden.u2LowRg;
        sAwbUnitCalib.sGolden.u2LowBg = pCaliData->sGolden.u2LowBg;
        sAwbUnitCalib.sModule.u2HighRg = pCaliData->sModule.u2HighRg;
        sAwbUnitCalib.sModule.u2HighBg = pCaliData->sModule.u2HighBg;
        sAwbUnitCalib.sModule.u2LowRg = pCaliData->sModule.u2LowRg;
        sAwbUnitCalib.sModule.u2LowBg = pCaliData->sModule.u2LowBg;

        ret = awb_handle->pAWB_ApplyUnitCalibration(hAwb, &sAwbUnitCalib);

        pCaliData->param.u4HighCT = sAwbUnitCalib.u4HighCT;
        pCaliData->param.u4LowCT = sAwbUnitCalib.u4LowCT;
        pCaliData->param.uCaliNum = sAwbUnitCalib.u4CaliNum;
        pCaliData->sGolden.u2HighRg = sAwbUnitCalib.sGolden.u2HighRg;
        pCaliData->sGolden.u2HighBg = sAwbUnitCalib.sGolden.u2HighBg;
        pCaliData->sGolden.u2LowRg = sAwbUnitCalib.sGolden.u2LowRg;
        pCaliData->sGolden.u2LowBg = sAwbUnitCalib.sGolden.u2LowBg;
        pCaliData->sModule.u2HighRg = sAwbUnitCalib.sModule.u2HighRg;
        pCaliData->sModule.u2HighBg = sAwbUnitCalib.sModule.u2HighBg;
        pCaliData->sModule.u2LowRg = sAwbUnitCalib.sModule.u2LowRg;
        pCaliData->sModule.u2LowBg = sAwbUnitCalib.sModule.u2LowBg;

    }
    else
    {
        return MI_ISP_IQ_ERR_CALIB_VERSION_FAIL;
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeSetConvergeSpeedEx(AeHandle hAe, MI_ISP_AE_ConvSpeed_EX_t *pstData)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetConvergeSpeedEX(pHandle, pstData->bEnable,
                                           pstData->stConvSpeedEX.u32SpeedX, pstData->stConvSpeedEX.u32SpeedY);
}

MS_S32 ISP_3A_IF_AeGetConvergeSpeedEx(AeHandle hAe, MI_ISP_AE_ConvSpeed_EX_t *pstData)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;
    MS_CAM_BOOL bEnable = E_MS_FALSE;
    MS_S32 ret;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pHandle->pAE_GetConvergeSpeedEX(pHandle, &bEnable, pstData->stConvSpeedEX.u32SpeedX, pstData->stConvSpeedEX.u32SpeedY);
    pstData->bEnable = bEnable;
    return ret;
}

MS_S32 ISP_3A_IF_AwbSetFewStatisStrategy(AwbHandle hAwb, MI_ISP_AWB_FwstStrategyParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetFWST_Strategy(pHandle, (AWB_FWST_STRATEGY_PARAM *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetFewStatisStrategy(AwbHandle hAwb, MI_ISP_AWB_FwstStrategyParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetFWST_Strategy(pHandle, (AWB_FWST_STRATEGY_PARAM *)pstData);
}

MS_S32 ISP_3A_IF_AwbSetFaceDetectInfo(AwbHandle hAwb, MI_ISP_AWB_FdInfoType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetFaceDetectInfo(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbSetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetFDAWBParam(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetFDAWBParam(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetFDAWBInfo(AwbHandle hAwb, MI_ISP_AWB_FdAwbInfoType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetFDAWBInfo(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbUpdateAIAwbStatis(AwbHandle hAwb, MI_ISP_AWB_AIAwbStatisType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetAIAwbStatis(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbSetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetAIAwbAdj(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetAIAwbAdj(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetAIAwbInfo(AwbHandle hAwb, MI_ISP_AWB_AIAwbInfoType_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetAIAwbInfo(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbSetRunPeriod(AwbHandle hAwb, MI_ISP_AWB_RunPeriodParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetRunPeriod(pHandle, (void *)pstData);
}

MS_S32 ISP_3A_IF_AwbGetRunPeriod(AwbHandle hAwb, MI_ISP_AWB_RunPeriodParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetRunPeriod(pHandle, (void *)pstData);
}


MS_S32 ISP_3A_IF_AeGetDcgEnhanceMode(AeHandle hAe, MI_ISP_AE_DcgEnhanceModeType_t *sDcgEnhanceMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pHandle->pAE_GetDcgEnhanceMode(hAe, (void *)sDcgEnhanceMode);

    return SUCCESS;
}

MS_S32 ISP_3A_IF_AeGetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetExpoTableModeParam(hAe, (void *)sExpoTableMode);
}

MS_S32 ISP_3A_IF_AeGetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFaceDetectParam(hAe, (void *)sFDParam);
}

MS_S32 ISP_3A_IF_AeGetFaceDetectParamEx(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFaceDetectParam_EX(hAe, (void *)sFDParam_EX);
}

MS_S32 ISP_3A_IF_AeGetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    pHandle->pAE_GetFastMode(hAe, (void *)eMode);

    return SUCCESS;
}

MS_S32 ISP_3A_IF_AeGetFdExAdvParam(AeHandle hAe, MI_ISP_AE_FDEXAdvParamType_t *sFDExAdvParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFDExAdvParam(hAe, (void *)sFDExAdvParam);
}

MS_S32 ISP_3A_IF_AeGetFdExIIParam(AeHandle hAe, MI_ISP_AE_FDEXIIParamType_t *sFDExIIParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFDExIIParam(hAe, (void *)sFDExIIParam);
}

MS_S32 ISP_3A_IF_AeGetFdExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFDExInfo(hAe, (void *)sFDExInfo);
}

MS_S32 ISP_3A_IF_AeGetFdExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetFDExParam(hAe, (void *)sFDExParam);
}

MS_S32 ISP_3A_IF_AeGetHdrMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetHDRMLDynamicRatioParam(hAe, (void *)sHDRDynamicRatio);
}

MS_S32 ISP_3A_IF_AeGetHdrSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetHDRSMDynamicRatioParam(hAe, (void *)sHDRDynamicRatio);
}

MS_S32 ISP_3A_IF_AeGetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetStabilizerExParam(hAe, (void *)sStabilizerEx);
}

MS_S32 ISP_3A_IF_AeQueryHdrDynamicRatioInfo(AeHandle hAe, MI_ISP_AE_QueryHdrDynamicRatioInfoType_t *sHDRDynamicRatioInfo)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_GetHDRDynamicRatioInfo(hAe, (void *)sHDRDynamicRatioInfo);
}

MS_S32 ISP_3A_IF_AeSetDcgEnhanceMode(AeHandle hAe, MI_ISP_AE_DcgEnhanceModeType_t *sDcgEnhanceMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetDcgEnhanceMode(hAe, (void *)sDcgEnhanceMode);
}

MS_S32 ISP_3A_IF_AeSetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetExpoTableModeParam(hAe, (void *)sExpoTableMode);
}

MS_S32 ISP_3A_IF_AeSetFaceDetectInfo(AeHandle hAe, MI_ISP_AE_FDInfoType_t *sFDInfo)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFaceDetectInfo(hAe, (void *)sFDInfo);
}

MS_S32 ISP_3A_IF_AeSetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFaceDetectParam(hAe, (void *)sFDParam);
}

MS_S32 ISP_3A_IF_AeSetFaceDetectParamEx(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFaceDetectParam_EX(hAe, (void *)sFDParam_EX);
}

MS_S32 ISP_3A_IF_AeSetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFastMode(hAe, (void *)eMode);
}

MS_S32 ISP_3A_IF_AeSetFdExAdvParam(AeHandle hAe, MI_ISP_AE_FDEXAdvParamType_t *sFDExAdvParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFDExAdvParam(hAe, (void *)sFDExAdvParam);
}

MS_S32 ISP_3A_IF_AeSetFdExIIParam(AeHandle hAe, MI_ISP_AE_FDEXIIParamType_t *sFDExIIParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFDExIIParam(hAe, (void *)sFDExIIParam);
}

MS_S32 ISP_3A_IF_AeSetFdExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFDExInfo(hAe, (void *)sFDExInfo);
}

MS_S32 ISP_3A_IF_AeSetFdExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetFDExParam(hAe, (void *)sFDExParam);
}

MS_S32 ISP_3A_IF_AeSetHdrMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetHDRMLDynamicRatioParam(hAe, (void *)sHDRDynamicRatio);
}

MS_S32 ISP_3A_IF_AeSetHdrSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetHDRSMDynamicRatioParam(hAe, (void *)sHDRDynamicRatio);
}

MS_S32 ISP_3A_IF_AeSetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetStabilizerExParam(hAe, (void *)sStabilizerEx);
}

MS_S32 ISP_3A_IF_AwbGetStatisInfo(AwbHandle hAwb, MI_ISP_AWB_StatisInfoType_t *sData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetStatisInfo(hAwb, (void *)sData);
}

MS_S32 ISP_3A_IF_AwbGetStatisSelect(AwbHandle hAwb, MI_ISP_AWB_StatisSelectParam_t *sStatisSelect)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetStatisSelect(hAwb, (void *)sStatisSelect);
}

MS_S32 ISP_3A_IF_AwbSetStatisSelect(AwbHandle hAwb, MI_ISP_AWB_StatisSelectParam_t *sStatisSelect)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetStatisSelect(hAwb, (void *)sStatisSelect);
}

MS_S32 ISP_3A_IF_AeSetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_SetManualExpoVeryShort(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

MS_S32 ISP_3A_IF_AeGetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16FNx10 = 0;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAeHandle->pAE_GetManualExpoVeryShort(hAe, &u16FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
    sManualExp->u32FNx10 = u16FNx10;

    return ret;
}

MS_S32 ISP_3A_IF_AeSetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
        strTBL.u2NumPoints = sExpTbl->u32NumPoints;
        ret = pAeHandle->pAE_SetPlainVeryShortExpTbl(hAe, &strTBL, 1);
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeGetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        ret = pAeHandle->pAE_GetPlainVeryShortExpTbl(hAe, &strTBL);
        if (ret == SUCCESS)
        {
            memcpy(sExpTbl->stExpoTbl, strTBL.ExpoTbl, sizeof(strTBL.ExpoTbl));
            sExpTbl->u32NumPoints = strTBL.u2NumPoints;
        }
    }

    return ret;
}

MS_S32 ISP_3A_IF_AeQueryVeryShortExposureInfo(AeHandle hAe, MI_ISP_AE_VeryShortExpoInfoType_t *sExpInfo)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    sExpInfo->stExpoValueVeryShort.u32FNx10 = (MS_U16)sExpInfo->stExpoValueVeryShort.u32FNx10;

    return pHandle->pAE_GetCurVeryShortExpo(hAe, (MS_U16 *)&sExpInfo->stExpoValueVeryShort.u32FNx10, &sExpInfo->stExpoValueVeryShort.u32SensorGain,
                                            &sExpInfo->stExpoValueVeryShort.u32ISPGain, &sExpInfo->stExpoValueVeryShort.u32US);
}

MS_S32 ISP_3A_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(ISP_3A_IF_AeSetEVComp, pAEHandle, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(ISP_3A_IF_AeSetExpMode, pAEHandle, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(ISP_3A_IF_AeSetManualExpo, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(ISP_3A_IF_AeSetState, pAEHandle, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(ISP_3A_IF_AeSetTarget, pAEHandle, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(ISP_3A_IF_AeSetConverge, pAEHandle, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(ISP_3A_IF_AeSetExposureLimit, pAEHandle, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeSetPlainExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeSetPlainShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(ISP_3A_IF_AeSetWinWgtType, pAEHandle, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(ISP_3A_IF_AeSetWinWgt, pAEHandle, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(ISP_3A_IF_AeSetFlicker, pAEHandle, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(ISP_3A_IF_AeSetFlickerEx, pAEHandle, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(ISP_3A_IF_AeSetStrategy, pAEHandle, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(ISP_3A_IF_AeSetStrategyEx, pAEHandle, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(ISP_3A_IF_AeSetRgbirAE, pAEHandle, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(ISP_3A_IF_AeSetAeHdr, pAEHandle, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(ISP_3A_IF_AeSetManualExpoShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(ISP_3A_IF_AeSetStabilizer, pAEHandle, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(ISP_3A_IF_AeSetDayNightDetection, pAEHandle, MI_ISP_AE_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(ISP_3A_IF_AeSetLumaWgt, pAEHandle, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            ISP_API_CALL(ISP_3A_IF_AeSetStrategyExAdv, pAEHandle, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            ISP_API_CALL(ISP_3A_IF_AeSetPowerLine, pAEHandle, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(ISP_3A_IF_AwbSetAttr, pAWBHandle, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(ISP_3A_IF_AwbSetAttrEx, pAWBHandle, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(ISP_3A_IF_AwbSetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(ISP_3A_IF_AwbSetCTMwb, pAWBHandle, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(ISP_3A_IF_AwbSetDayNightDetection, pAWBHandle, MI_ISP_AWB_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(ISP_3A_IF_AwbSetStabilizer, pAWBHandle, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            ISP_API_CALL(ISP_3A_IF_AwbSetSpecialCase, pAWBHandle, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            ISP_API_CALL(ISP_3A_IF_AwbSetStatisFilter, pAWBHandle, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            ISP_API_CALL(ISP_3A_IF_AwbSetStatisNr, pAWBHandle, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AWB_INCLUDE_AREA:
            ISP_API_CALL(ISP_3A_IF_AwbSetIncludeArea, pAWBHandle, MI_ISP_AWB_IncludeAreaType_t);
            break;
        case ID_API_ISP_AWB_EXCLUDE_AREA:
            ISP_API_CALL(ISP_3A_IF_AwbSetExcludeArea, pAWBHandle, MI_ISP_AWB_ExcludeAreaType_t);
            break;
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(ISP_3A_IF_AwbSetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CtCaliType_t);
            break;
        case ID_API_CALIBRATION_30_ApplyAWB:
            ret = ISP_3A_IF_CalIv30AwbCaliApply(pAWBHandle, (void *)pData);
            break;
        case ID_API_ISP_AE_CONVERGE_SPEED_EX:
            ISP_API_CALL(ISP_3A_IF_AeSetConvergeSpeedEx, pAEHandle, MI_ISP_AE_ConvSpeed_EX_t);
            break;
        case ID_API_ISP_AWB_FWST_STRATEGY:
            ISP_API_CALL(ISP_3A_IF_AwbSetFewStatisStrategy, pAWBHandle, MI_ISP_AWB_FwstStrategyParam_t);
            break;
        case ID_API_ISP_AWB_FD_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbSetFaceDetectInfo, pAWBHandle, MI_ISP_AWB_FdInfoType_t);
            break;
        case ID_API_ISP_AWB_FDAWB_PARAM:
            ISP_API_CALL(ISP_3A_IF_AwbSetFDAWBParam, pAWBHandle, MI_ISP_AWB_FdAwbParam_t);
            break;
        case ID_API_ISP_AWB_UPDATE_AIAWB_STATIS:
            ISP_API_CALL(ISP_3A_IF_AwbUpdateAIAwbStatis, pAWBHandle, MI_ISP_AWB_AIAwbStatisType_t);
            break;
        case ID_API_ISP_AWB_AIAWB_ADJ:
            ISP_API_CALL(ISP_3A_IF_AwbSetAIAwbAdj, pAWBHandle, MI_ISP_AWB_AIAwbAdjType_t);
            break;
        case ID_API_ISP_AWB_RUN_PERIOD:
            ISP_API_CALL(ISP_3A_IF_AwbSetRunPeriod, pAWBHandle, MI_ISP_AWB_RunPeriodParam_t);
            break;
        case ID_API_ISP_AE_HDR_ML_DYNAMIC_RATIO:
            ISP_API_CALL(ISP_3A_IF_AeSetHdrMLDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_HDR_SM_DYNAMIC_RATIO:
            ISP_API_CALL(ISP_3A_IF_AeSetHdrSMDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_PLAIN_VERY_SHORT_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeSetPlainVeryShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_VERY_SHORT:
            ISP_API_CALL(ISP_3A_IF_AeSetManualExpoVeryShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_PLAIN_EXPO_TABLE_MODE:
            ISP_API_CALL(ISP_3A_IF_AeSetExpoTableMode, pAEHandle, MI_ISP_AE_ExpoTableMode_t);
            break;
        case ID_API_ISP_AE_STABILIZER_EX:
            ISP_API_CALL(ISP_3A_IF_AeSetStabilizerEx, pAEHandle, MI_ISP_AE_StabilizerExType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeSetFaceDetectParam, pAEHandle, MI_ISP_AE_FDParamType_t);
            break;
        case ID_API_ISP_AE_SetFD_INFO:
            ISP_API_CALL(ISP_3A_IF_AeSetFaceDetectInfo, pAEHandle, MI_ISP_AE_FDInfoType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM_EX:
            ISP_API_CALL(ISP_3A_IF_AeSetFaceDetectParamEx, pAEHandle, MI_ISP_AE_FDParamEXType_t);
            break;
        case ID_API_ISP_AE_DCG_ENHANCE_MODE:
            ISP_API_CALL(ISP_3A_IF_AeSetDcgEnhanceMode, pAEHandle, MI_ISP_AE_DcgEnhanceModeType_t);
            break;
        case ID_API_ISP_AE_FD_EX_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeSetFdExParam, pAEHandle, MI_ISP_AE_FDEXParamType_t);
            break;
        case ID_API_ISP_AE_FD_COR_EX_INFO:
            ISP_API_CALL(ISP_3A_IF_AeSetFdExInfo, pAEHandle, MI_ISP_AE_FDEXInfoType_t);
            break;
        case ID_API_ISP_AE_FD_EX_ADV_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeSetFdExAdvParam, pAEHandle, MI_ISP_AE_FDEXAdvParamType_t);
            break;
        case ID_API_ISP_AE_FD_EX_II_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeSetFdExIIParam, pAEHandle, MI_ISP_AE_FDEXIIParamType_t);
            break;
        case ID_API_ISP_AE_FAST_MODE:
            ISP_API_CALL(ISP_3A_IF_AeSetFastMode, pAEHandle, MI_ISP_AE_Bool_e);
            break;
        case ID_API_ISP_AWB_STATIS_SELECT:
            ISP_API_CALL(ISP_3A_IF_AwbSetStatisSelect, pAWBHandle, MI_ISP_AWB_StatisSelectParam_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_SetHWWin, CusAFWin_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_SetHWFilterAttr, CusAFFilter_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_SetHWFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_SetHWYParam, CusAFYParam_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_SetHWSource, CusAFSource_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_SetHWPreFilter, CusAFPreFilter_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_SetHWYMap, CusAFYMap_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_SetHWLdg, CusAFLdg_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            AF_API_CALL(pAF_SetHWBNR, CusAFBNR_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            AF_API_CALL(pAF_SetHWPeakMode, CusAFPeakMode_t);
            break;
        case ID_API_ISP_AF_ATTR:
            AF_API_CALL(pAF_SetAttr, MI_ISP_AF_AttrType_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            AF_API_CALL(pAF_SetMotor, MI_ISP_AF_MotorType_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            AF_API_CALL(pAF_SetAccWeight, MI_ISP_AF_AccWeightType_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            AF_API_CALL(pAF_SetOneShot, MI_ISP_AF_OneShotType_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            AF_API_CALL(pAF_SetSceneChange, MI_ISP_AF_SceneChangeType_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            AF_API_CALL(pAF_SetSearchStart, MI_ISP_AF_SearchStartType_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            AF_API_CALL(pAF_SetSearch, MI_ISP_AF_SearchType_t);
            break;
        case ID_API_ISP_AF_ADJUST:
            AF_API_CALL(pAF_SetAdjust, MI_ISP_AF_AdjustType_t);
            break;
        case ID_API_ISP_AF_DETECTFLATZONE:
            AF_API_CALL(pAF_SetDetectFlatZone, MI_ISP_AF_DetectFlatZoneType_t);
            break;
        case ID_API_ISP_AF_FDAF:
            AF_API_CALL(pAF_SetFDAF, MI_ISP_AF_FDAFType_t);
            break;
        case ID_API_ISP_AF_FDAFINFO:
            AF_API_CALL(pAF_SetFDAFInfo, MI_ISP_AF_FDAFInfoType_t);
            break;
        case ID_API_ISP_AF_STATUS:
            AF_API_CALL(pAF_SetStatus, MI_ISP_AF_StatusType_t);
            break;
        case ID_API_ISP_AF_STARTVCMPOS:
            AF_API_CALL(pAF_SetStartVCMPos, MI_ISP_AF_StartVCMPosType_t);
            break;
        case ID_API_ISP_AF_ADJUST_II:
            AF_API_CALL(pAF_SetAdjustII, MI_ISP_AF_AdjustIIType_t);
            break;
        case ID_API_ISP_AF_OFFSET:
            AF_API_CALL(pAF_SetOffset, MI_ISP_AF_OffsetType_t);
            break;
        case ID_API_ISP_AF_BACKUPPOSITION:
            AF_API_CALL(pAF_SetBackUpPosition, MI_ISP_AF_BackUpPositionType_t);
            break;
        case ID_API_ISP_AF_AWBINFO:
            AF_API_CALL(pAF_SetAWBInfo, MI_ISP_AF_AWBInfoType_t);
            break;
        case ID_API_ISP_AF_FDAEINFO:
            AF_API_CALL(pAF_SetFDAEInfo, MI_ISP_AF_FDAEInfoType_t);
            break;
        case ID_API_ISP_AF_ADJUST_III:
            AF_API_CALL(pAF_SetAdjustIII, MI_ISP_AF_AdjustIIIType_t);
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
            break;
    }

    return ret;
}

MS_S32 ISP_3A_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_AE_HIST_WEIGHT_Y:
            ISP_API_CALL(ISP_3A_IF_AeGetHistWghtY, pAEHandle, MI_ISP_AE_HistWeightYType_t);
            break;
        case ID_API_ISP_AE_QUERY_EXPOSURE_INFO:
            ISP_API_CALL(ISP_3A_IF_AeQueryExposureInfo, pAEHandle, MI_ISP_AE_ExpoInfoType_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(ISP_3A_IF_AeGetEVComp, pAEHandle, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(ISP_3A_IF_AeGetExpMode, pAEHandle, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(ISP_3A_IF_AeGetManualExpo, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(ISP_3A_IF_AeGetState, pAEHandle, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(ISP_3A_IF_AeGetTarget, pAEHandle, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(ISP_3A_IF_AeGetConverge, pAEHandle, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(ISP_3A_IF_AeGetExposureLimit, pAEHandle, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeGetPlainExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeGetPlainShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(ISP_3A_IF_AeGetWinWgtType, pAEHandle, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(ISP_3A_IF_AeGetWinWgt, pAEHandle, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(ISP_3A_IF_AeGetFlicker, pAEHandle, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(ISP_3A_IF_AeGetFlickerEx, pAEHandle, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_QUERY_FLICKER_EX_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetFlickerInfo, pAEHandle, MI_ISP_AE_FlickerExInfoType_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(ISP_3A_IF_AeGetStrategy, pAEHandle, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(ISP_3A_IF_AeGetStrategyEx, pAEHandle, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetStrategyExInfo, pAEHandle, MI_ISP_AE_StrategyExInfoType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(ISP_3A_IF_AeGetRgbirAE, pAEHandle, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(ISP_3A_IF_AeGetAeHdr, pAEHandle, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(ISP_3A_IF_AeGetManualExpoShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(ISP_3A_IF_AeGetStabilizer, pAEHandle, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(ISP_3A_IF_AeGetDayNightDetection, pAEHandle, MI_ISP_AE_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(ISP_3A_IF_AeGetLumaWgt, pAEHandle, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetDayNightInfo, pAEHandle, MI_ISP_AE_DaynightInfoType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            ISP_API_CALL(ISP_3A_IF_AeGetStrategyExAdv, pAEHandle, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            ISP_API_CALL(ISP_3A_IF_AeGetPowerLine, pAEHandle, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AE_QUERY_POWERLINE_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetPowerLineInfo, pAEHandle, MI_ISP_AE_PowerLineInfoType_t);
            break;
        case ID_API_ISP_AE_VERSION_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetVersionInfo, pAEHandle, MI_ISP_AE_VerInfoType_t);
            break;
        case ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbQueryInfo, pAWBHandle, MI_ISP_AWB_QueryInfoType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(ISP_3A_IF_AwbGetAttr, pAWBHandle, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(ISP_3A_IF_AwbGetAttrEx, pAWBHandle, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(ISP_3A_IF_AwbGetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(ISP_3A_IF_AwbGetCTMwb, pAWBHandle, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(ISP_3A_IF_AwbGetDayNightDetection, pAWBHandle, MI_ISP_AWB_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AWB_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetDayNightInfo, pAWBHandle, MI_ISP_AWB_DaynightInfoType_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(ISP_3A_IF_AwbGetStabilizer, pAWBHandle, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            ISP_API_CALL(ISP_3A_IF_AwbGetSpecialCase, pAWBHandle, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbQuerySpecialCaseInfo, pAWBHandle, MI_ISP_AWB_SpecialCaseInfoType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            ISP_API_CALL(ISP_3A_IF_AwbGetStatisFilter, pAWBHandle, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            ISP_API_CALL(ISP_3A_IF_AwbGetStatisNr, pAWBHandle, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AWB_INCLUDE_AREA:
            ISP_API_CALL(ISP_3A_IF_AwbGetIncludeArea, pAWBHandle, MI_ISP_AWB_IncludeAreaType_t);
            break;
        case ID_API_ISP_AWB_EXCLUDE_AREA:
            ISP_API_CALL(ISP_3A_IF_AwbGetExcludeArea, pAWBHandle, MI_ISP_AWB_ExcludeAreaType_t);
            break;
        case ID_API_ISP_AWB_QUERY_PROATTR_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetProAttrInfo, pAWBHandle, MI_ISP_AWB_ProAttrInfoType_t);
            break;
        case ID_API_ISP_AWB_VERSION_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetVersionInfo, pAWBHandle, MI_ISP_AWB_VerInfoType_t);
            break;
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(ISP_3A_IF_AwbGetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CtCaliType_t);
            break;
        case ID_API_PLUGIN_CUR_WBCT:
            ISP_API_CALL(ISP_3A_IF_AwbGetCurLightArea, pAWBHandle, MI_ISP_AWB_CurCtCaliType_t);
            break;
        case ID_API_PLUGIN_AWBCTStats:
            ISP_API_CALL(ISP_3A_IF_AwbGetCTStats, pAWBHandle, MI_ISP_AWB_CtStatisticsType_t);
            break;
        case ID_API_PLUGIN_AWBHWStats:
            ISP_API_CALL(ISP_3A_IF_AwbGetHwStats, pAWBHandle, MI_ISP_AWB_HwStatisticsType_t);
            break;
        case ID_API_ISP_AE_CONVERGE_SPEED_EX:
            ISP_API_CALL(ISP_3A_IF_AeGetConvergeSpeedEx, pAEHandle, MI_ISP_AE_ConvSpeed_EX_t);
            break;
        case ID_API_ISP_AWB_FWST_STRATEGY:
            ISP_API_CALL(ISP_3A_IF_AwbGetFewStatisStrategy, pAWBHandle, MI_ISP_AWB_FwstStrategyParam_t);
            break;
        case ID_API_ISP_AWB_FDAWB_PARAM:
            ISP_API_CALL(ISP_3A_IF_AwbGetFDAWBParam, pAWBHandle, MI_ISP_AWB_FdAwbParam_t);
            break;
        case ID_API_ISP_AWB_FDAWB_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetFDAWBInfo, pAWBHandle, MI_ISP_AWB_FdAwbInfoType_t);
            break;
        case ID_API_ISP_AWB_AIAWB_ADJ:
            ISP_API_CALL(ISP_3A_IF_AwbGetAIAwbAdj, pAWBHandle, MI_ISP_AWB_AIAwbAdjType_t);
            break;
        case ID_API_ISP_AWB_QUERY_AIAWB_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetAIAwbInfo, pAWBHandle, MI_ISP_AWB_AIAwbInfoType_t);
            break;
        case ID_API_ISP_AWB_RUN_PERIOD:
            ISP_API_CALL(ISP_3A_IF_AwbGetRunPeriod, pAWBHandle, MI_ISP_AWB_RunPeriodParam_t);
            break;
        case ID_API_ISP_AE_HDR_ML_DYNAMIC_RATIO:
            ISP_API_CALL(ISP_3A_IF_AeGetHdrMLDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_HDR_SM_DYNAMIC_RATIO:
            ISP_API_CALL(ISP_3A_IF_AeGetHdrSMDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_QUERY_HDR_DYNAMIC_RATIO_INFO:
            ISP_API_CALL(ISP_3A_IF_AeQueryHdrDynamicRatioInfo, pAEHandle, MI_ISP_AE_QueryHdrDynamicRatioInfoType_t);
            break;
        case ID_API_ISP_AE_PLAIN_VERY_SHORT_EXPO_TABLE:
            ISP_API_CALL(ISP_3A_IF_AeGetPlainVeryShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_VERY_SHORT:
            ISP_API_CALL(ISP_3A_IF_AeGetManualExpoVeryShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_PLAIN_EXPO_TABLE_MODE:
            ISP_API_CALL(ISP_3A_IF_AeGetExpoTableMode, pAEHandle, MI_ISP_AE_ExpoTableMode_t);
            break;
        case ID_API_ISP_AE_STABILIZER_EX:
            ISP_API_CALL(ISP_3A_IF_AeGetStabilizerEx, pAEHandle, MI_ISP_AE_StabilizerExType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeGetFaceDetectParam, pAEHandle, MI_ISP_AE_FDParamType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM_EX:
            ISP_API_CALL(ISP_3A_IF_AeGetFaceDetectParamEx, pAEHandle, MI_ISP_AE_FDParamEXType_t);
            break;
        case ID_API_ISP_AE_DCG_ENHANCE_MODE:
            ISP_API_CALL(ISP_3A_IF_AeGetDcgEnhanceMode, pAEHandle, MI_ISP_AE_DcgEnhanceModeType_t);
            break;
        case ID_API_ISP_AE_FD_EX_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeGetFdExParam, pAEHandle, MI_ISP_AE_FDEXParamType_t);
            break;
        case ID_API_ISP_AE_FD_COR_EX_INFO:
            ISP_API_CALL(ISP_3A_IF_AeGetFdExInfo, pAEHandle, MI_ISP_AE_FDEXInfoType_t);
            break;
        case ID_API_ISP_AE_FD_EX_ADV_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeGetFdExAdvParam, pAEHandle, MI_ISP_AE_FDEXAdvParamType_t);
            break;
        case ID_API_ISP_AE_FD_EX_II_PARAM:
            ISP_API_CALL(ISP_3A_IF_AeGetFdExIIParam, pAEHandle, MI_ISP_AE_FDEXIIParamType_t);
            break;
        case ID_API_ISP_AE_FAST_MODE:
            ISP_API_CALL(ISP_3A_IF_AeGetFastMode, pAEHandle, MI_ISP_AE_Bool_e);
            break;
        case ID_API_ISP_AWB_STATIS_SELECT:
            ISP_API_CALL(ISP_3A_IF_AwbGetStatisSelect, pAWBHandle, MI_ISP_AWB_StatisSelectParam_t);
            break;
        case ID_API_ISP_AWB_QUERY_STATIS_INFO:
            ISP_API_CALL(ISP_3A_IF_AwbGetStatisInfo, pAWBHandle, MI_ISP_AWB_StatisInfoType_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_GetHWWin, CusAFWin_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_GetHWFilterAttr, CusAFFilter_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_GetHWFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_GetHWYParam, CusAFYParam_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_GetHWSource, CusAFSource_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_GetHWPreFilter, CusAFPreFilter_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_GetHWYMap, CusAFYMap_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_GetHWLdg, CusAFLdg_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            AF_API_CALL(pAF_GetHWBNR, CusAFBNR_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            AF_API_CALL(pAF_GetHWPeakMode, CusAFPeakMode_t);
            break;
        case ID_API_ISP_AF_ATTR:
            AF_API_CALL(pAF_GetAttr, MI_ISP_AF_AttrType_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            AF_API_CALL(pAF_GetMotor, MI_ISP_AF_MotorType_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            AF_API_CALL(pAF_GetAccWeight, MI_ISP_AF_AccWeightType_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            AF_API_CALL(pAF_GetOneShot, MI_ISP_AF_OneShotType_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            AF_API_CALL(pAF_GetSceneChange, MI_ISP_AF_SceneChangeType_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            AF_API_CALL(pAF_GetSearchStart, MI_ISP_AF_SearchStartType_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            AF_API_CALL(pAF_GetSearch, MI_ISP_AF_SearchType_t);
            break;
        case ID_API_ISP_AF_QUERY_FOCUS_INFO:
            AF_API_CALL(pAF_QueryInfo, MI_ISP_AF_QueryInfoType_t);
            break;
        case ID_API_ISP_AF_ADJUST:
            AF_API_CALL(pAF_GetAdjust, MI_ISP_AF_AdjustType_t);
            break;
        case ID_API_ISP_AF_DETECTFLATZONE:
            AF_API_CALL(pAF_GetDetectFlatZone, MI_ISP_AF_DetectFlatZoneType_t);
            break;
        case ID_API_ISP_AF_FDAF:
            AF_API_CALL(pAF_GetFDAF, MI_ISP_AF_FDAFType_t);
            break;
        case ID_API_ISP_AF_FDAFINFO:
            AF_API_CALL(pAF_GetFDAFInfo, MI_ISP_AF_FDAFInfoType_t);
            break;
        case ID_API_ISP_AF_AFVERINFO:
            AF_API_CALL(pAF_GetAFVerInfo, MI_ISP_AF_AFVerInfoType_t);
            break;
        case ID_API_ISP_AF_STATUS:
            AF_API_CALL(pAF_GetStatus, MI_ISP_AF_StatusType_t);
            break;
        case ID_API_ISP_AF_STARTVCMPOS:
            AF_API_CALL(pAF_GetStartVCMPos, MI_ISP_AF_StartVCMPosType_t);
            break;
        case ID_API_ISP_AF_ADJUST_II:
            AF_API_CALL(pAF_GetAdjustII, MI_ISP_AF_AdjustIIType_t);
            break;
        case ID_API_ISP_AF_OFFSET:
            AF_API_CALL(pAF_GetOffset, MI_ISP_AF_OffsetType_t);
            break;
        case ID_API_ISP_AF_BACKUPPOSITION:
            AF_API_CALL(pAF_GetBackUpPosition, MI_ISP_AF_BackUpPositionType_t);
            break;
        case ID_API_ISP_AF_AWBINFO:
            AF_API_CALL(pAF_GetAWBInfo, MI_ISP_AF_AWBInfoType_t);
            break;
        case ID_API_ISP_AF_FDAEINFO:
            AF_API_CALL(pAF_GetFDAEInfo, MI_ISP_AF_FDAEInfoType_t);
            break;
        case ID_API_ISP_AF_ADJUST_III:
            AF_API_CALL(pAF_GetAdjustIII, MI_ISP_AF_AdjustIIIType_t);
            break;
        case ID_API_ISP_AF_VERSION_INFO:
            AF_API_CALL(pAF_GetVersionInfo, MI_ISP_AF_VerInfoType_t);
            break;
        case ID_API_ISP_AE_QUERY_VERY_SHORT_EXPO_INFO:
            ISP_API_CALL(ISP_3A_IF_AeQueryVeryShortExposureInfo, pAEHandle, MI_ISP_AE_VeryShortExpoInfoType_t);
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
            break;
    }

    return ret;
}
