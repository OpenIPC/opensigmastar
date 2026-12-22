#include "sigma_isp_general.h"
#include "mi_isp_3a_datatype.h"
#include "isp_3a_if.h"
#include "cam_os_wrapper.h"
#include "iq_utility.h"
#include "drv_cam_autoexposure.h"
#include "calibration_api.h"
#include "drv_cam_autowhitebalance.h"
#include "mi_isp_iq_datatype.h"
#include "mi_common_datatype.h"
#include "drv_cam_autofocus.h"
#include "mi_isp_api_id.h"
#define SUCCESS 0
#define FALSE 0

#define ISP3A_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define ISP3A_MAX(a, b) (((a) > (b)) ? (a) : (b))

#define ISP_API_CALL(func, handle, type)                                                      \
    if (nSize != sizeof(type))                                                                \
    {                                                                                         \
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", nCtlID);   \
        return 14;                                                                            \
    }                                                                                         \
    ret = func(handle, (type *)pData)

#define ISP_API_DEBUG()                                                                       \
    if (pIQHandle)                                                                            \
    {                                                                                         \
        iq_handle_t *pIqHandle = (iq_handle_t *)pIQHandle;                                    \
        MS_U8 *u8Data = (MS_U8 *)pData;                                                       \
        int i;                                                                                \
        if (pIqHandle->IQ_Debug_Log_ID == 0x200)                                              \
        {                                                                                     \
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);                         \
        }                                                                                     \
        if (pIqHandle->IQ_Debug_Log_ID == 0x201)                                              \
        {                                                                                     \
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);                         \
            CamOsPrintf("[%s] nSize = %d \n", __FUNCTION__, nSize);                           \
            CamOsPrintf("[%s] (MS_U8*)pData[] = ", __FUNCTION__);                             \
            for (i = 0; i < nSize; i++)                                                       \
            {                                                                                 \
                CamOsPrintf("%x, ", u8Data[i]);                                               \
            }                                                                                 \
        }                                                                                     \
    }

#define AF_API_CALL(func, type)                                                               \
    if (nSize != sizeof(type))                                                                \
    {                                                                                         \
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", nCtlID);   \
        return 14;                                                                            \
    }                                                                                         \
    {                                                                                         \
        cam_af_handle_t *pAfHandle = (cam_af_handle_t *)pAFHandle;                            \
        if (pAfHandle)                                                                        \
        {                                                                                     \
            ret = pAfHandle->func(pAFHandle, (type *)pData);                                  \
        }                                                                                     \
        else                                                                                  \
        {                                                                                     \
            u8 *ptr = (u8 *)pData;                                                            \
            memset(ptr, 0, sizeof(type));                                                     \
            ret = 6;                                                                          \
        }                                                                                     \
    }

MS_S32 DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *eAeHistWghtY);
MS_S32 DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_EXPO_INFO_TYPE_t *sExpInfo);
MS_S32 DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp);
MS_S32 DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp);
MS_S32 DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode);
MS_S32 DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode);
MS_S32 DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
inline MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
MS_S32 DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
MS_S32 DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
inline MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
inline MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
MS_S32 DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
inline MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
MS_S32 DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *sFlickerInfo);
MS_S32 DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy);
MS_S32 DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *sStrategyInfo);
MS_S32 DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE);
MS_S32 DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE);
MS_S32 DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr);
MS_S32 DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr);
MS_S32 DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer);
MS_S32 DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer);
MS_S32 DrvAlgo_IF_AE_SetDayNightDetection(AeHandle hAe, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect);
MS_S32 DrvAlgo_IF_AE_GetDayNightDetection(AeHandle hAe, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect);
MS_S32 DrvAlgo_IF_AE_SetLumaWgt(AeHandle hAe, MI_ISP_AE_LUMA_WGT_TYPE_t *sLumaWgt);
MS_S32 DrvAlgo_IF_AE_GetLumaWgt(AeHandle hAe, MI_ISP_AE_LUMA_WGT_TYPE_t *sLumaWgt);
inline MS_S32 DrvAlgo_IF_AE_GetDayNightInfo(AeHandle hAe, MI_ISP_DAYNIGHT_INFO_TYPE_t *sDayNightInfo);
inline MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
inline MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
inline MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
inline MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo);
MS_S32 DrvAlgo_IF_AWB_SetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_GetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_GetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
MS_S32 DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
inline MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis);
inline MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis);
inline MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
inline MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb);
MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb);
MS_S32 DrvAlgo_IF_AWB_SetDayNightDetection(AwbHandle hAwb, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect);
MS_S32 DrvAlgo_IF_AWB_GetDayNightDetection(AwbHandle hAwb, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect);
inline MS_S32 DrvAlgo_IF_AWB_GetDayNightInfo(AwbHandle hAwb, MI_ISP_DAYNIGHT_INFO_TYPE_t *sDayNightInfo);
MS_S32 DrvAlgo_IF_AWB_SetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer);
MS_S32 DrvAlgo_IF_AWB_GetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer);
inline MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData);
MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);
MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *eAeHistWghtY)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    eAeHistWghtY->u32LumY = pAeHandle->pAE_GetLumY(hAe);
    eAeHistWghtY->u32AvgY = pAeHandle->pAE_GetAvgY(hAe);
    ret = pAeHandle->pAE_GetHist(hAe, eAeHistWghtY->u32Hits);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_EXPO_INFO_TYPE_t *sExpInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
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
        return 12;
    }

    ret = DrvAlgo_IF_AE_GetHistWghtY(hAe, &sExpInfo->stHistWeightY);
    if (ret != SUCCESS)
    {
        return 12;
    }

    sExpInfo->u32LVx10 = pAeHandle->pAE_GetCurLV(hAe);
    sExpInfo->s32BV = pAeHandle->pAE_GetCurBV(hAe);
    sExpInfo->u32SceneTarget = pAeHandle->u4SceneTargetx10;

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetEVComp(hAe, sAeEvComp->s32EV, sAeEvComp->u32Grad);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetEVComp(hAe, &sAeEvComp->s32EV, &sAeEvComp->u32Grad);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetExpMode(hAe, (AE_EXP_MODE)*mode);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetExpMode(hAe, (AE_EXP_MODE *)mode);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetManualExpo(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16FNx10 = 0;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetManualExpo(hAe, &u16FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
    sManualExp->u32FNx10 = u16FNx10;

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetManualExpoShort(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16FNx10 = 0;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetManualExpoShort(hAe, &u16FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
    sManualExp->u32FNx10 = u16FNx10;

    return ret;
}

inline MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    if (*eState == SS_ISP_STATE_PAUSE)
    {
        ret = pAeHandle->pAE_Pause(hAe);
    }
    else
    {
        ret = pAeHandle->pAE_Resume(hAe);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    {
        AE_SM eAE_SMState = pAeHandle->pAE_GetSMState(hAe);

        switch (eAE_SMState)
        {
            case AE_SM_START:
            case AE_SM_CAL:
            case AE_SM_RESUME:
                *eState = SS_ISP_STATE_NORMAL;
                break;
            case AE_SM_PAUSE:
            case AE_SM_STOP:
            case AE_SM_EXIT:
                *eState = SS_ISP_STATE_PAUSE;
                break;
            default:
                break;
        }
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetTarget(hAe, (INTP_LUT *)sAETarget);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetTarget(hAe, (INTP_LUT *)sAETarget);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_SetConvergeThd(hAe, sConvConditoin->stConvThrd.u32InThd, sConvConditoin->stConvThrd.u32OutThd);
    ret = pAeHandle->pAE_SetConvergeSpeed(hAe, sConvConditoin->stConvSpeed.u32SpeedX, sConvConditoin->stConvSpeed.u32SpeedY);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetConvergeThd(hAe, &sConvConditoin->stConvThrd.u32InThd, &sConvConditoin->stConvThrd.u32OutThd);
    ret = pAeHandle->pAE_GetConvergeSpeed(hAe, sConvConditoin->stConvSpeed.u32SpeedX, sConvConditoin->stConvSpeed.u32SpeedY);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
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

MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    MS_U16 u16MinShutterUS = 0, u16MinFNx10 = 0, u16MaxFNx10 = 0, u16MinISPGain = 0, u16MinSensorGain = 0;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetMinMaxShutterUS(hAe, &u16MinShutterUS, &sExpLimit->u32MaxShutterUS);
    pAeHandle->pAE_GetMinMaxAperture(hAe, &u16MinFNx10, &u16MaxFNx10);
    pAeHandle->pAE_GetMinGains(hAe, &u16MinISPGain, &u16MinSensorGain);
    sExpLimit->u32MinShutterUS = u16MinShutterUS;
    sExpLimit->u32MinFNx10 = u16MinFNx10;
    sExpLimit->u32MaxFNx10 = u16MaxFNx10;
    sExpLimit->u32MinISPGain = u16MinISPGain;
    sExpLimit->u32MinSensorGain = u16MinSensorGain;
    ret = pAeHandle->pAE_GetMaxGains(hAe, &sExpLimit->u32MaxISPGain, &sExpLimit->u32MaxSensorGain);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    {
        AE_EXPO_TBL strTBL;

        memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
        strTBL.u2NumPoints = sExpTbl->u32NumPoints;
        ret = pAeHandle->pAE_SetPlainExpTbl(hAe, &strTBL);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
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

inline MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    {
        AE_EXPO_TBL strTBL;

        memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
        strTBL.u2NumPoints = sExpTbl->u32NumPoints;
        ret = pAeHandle->pAE_SetPlainShortExpTbl(hAe, &strTBL);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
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

MS_S32 DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetAEWinWgtType(hAe, (AE_WIN_WGT)*eSetAeWinWgtType);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetAEWinWgtType(hAe, (AE_WIN_WGT *)eSetAeWinWgtType);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_SetAEWinWgtType(hAe, (AE_WIN_WGT)sAeWinWgt->eTypeID);
    ret = pAeHandle->pAE_SetAEWinWgtTbl(hAe, sAeWinWgt->stParaAPI.u8AverageTbl, sAeWinWgt->stParaAPI.u8CenterTbl, sAeWinWgt->stParaAPI.u8SpotTbl);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetAEWinWgtType(hAe, (AE_WIN_WGT *)&sAeWinWgt->eTypeID);
    ret = pAeHandle->pAE_GetAEWinWgtTbl(hAe, sAeWinWgt->stParaAPI.u8AverageTbl, sAeWinWgt->stParaAPI.u8CenterTbl, sAeWinWgt->stParaAPI.u8SpotTbl);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    switch (*eFlicker)
    {
        case SS_AE_FLICKER_TYPE_AUTO:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_AUTO);
            break;
        case SS_AE_FLICKER_TYPE_60HZ:
        case SS_AE_FLICKER_TYPE_50HZ:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_MANUAL);
            if (*eFlicker == SS_AE_FLICKER_TYPE_60HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, BANDING_60HZ);
            }
            else if (*eFlicker == SS_AE_FLICKER_TYPE_50HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, BANDING_50HZ);
            }
            break;
        case SS_AE_FLICKER_TYPE_DISABLE:
        default:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_DISABLE);
            break;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    {
        AE_FLICKER_MODE ae_flicker_mode = AE_FLICKER_MANUAL;
        AE_BANDING ae_flicker = BANDING_60HZ;

        pAeHandle->pAE_GetFlickerMode(hAe, &ae_flicker_mode);

        if (ae_flicker_mode != AE_FLICKER_MANUAL)
        {
            *eFlicker = SS_AE_FLICKER_TYPE_DISABLE;
        }
        else
        {
            ret = pAeHandle->pAE_GetFlicker(hAe, &ae_flicker);
            if (ae_flicker == BANDING_60HZ)
            {
                *eFlicker = SS_AE_FLICKER_TYPE_60HZ;
            }
            else if (ae_flicker == BANDING_50HZ)
            {
                *eFlicker = SS_AE_FLICKER_TYPE_50HZ;
            }
            else
            {
                ret = 5;
            }
        }
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_SetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *sFlickerInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    sFlickerInfo->bIsEffective = pAeHandle->strFlickerEx.bScoreEffective;
    sFlickerInfo->eFlickerType = pAeHandle->strFlickerEx.strParam.eFlickerType;
    sFlickerInfo->u16Score = pAeHandle->strFlickerEx.u2Score;

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetAEStrategy(hAe, (AE_STRATEGY_PARAM *)sSetAeStrategy);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetAEStrategy(hAe, (AE_STRATEGY_PARAM *)sSetAeStrategy);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetAEStrategyEX(hAe, (AE_STRATEGYEX_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetAEStrategyEX(hAe, (AE_STRATEGYEX_MI_PARAM *)sStrategy);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *sStrategyInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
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

MS_S32 DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetRGBIRAE(hAe, (AE_RGBIR_AE *)sRGBIRAE);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetRGBIRAE(hAe, (AE_RGBIR_AE *)sRGBIRAE);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetAeHdrRatio(hAe, (AE_HDR_TYPE *)AeHdr);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetAeHdrRatio(hAe, (AE_HDR_TYPE *)AeHdr);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetStabilizerParam(hAe, (AE_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetStabilizerParam(hAe, (AE_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetDayNightDetection(AeHandle hAe, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetDayNightDetectionParam(hAe, (AE_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetDayNightDetection(AeHandle hAe, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetDayNightDetectionParam(hAe, (AE_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetLumaWgt(AeHandle hAe, MI_ISP_AE_LUMA_WGT_TYPE_t *sLumaWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_SetLumaWgtParam(hAe, (AE_LUMA_WGT_PARAM *)sLumaWgt);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetLumaWgt(AeHandle hAe, MI_ISP_AE_LUMA_WGT_TYPE_t *sLumaWgt)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetLumaWgtParam(hAe, (AE_LUMA_WGT_PARAM *)sLumaWgt);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AE_GetDayNightInfo(AeHandle hAe, MI_ISP_DAYNIGHT_INFO_TYPE_t *sDayNightInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    sDayNightInfo->bD2N = pAeHandle->strDNDetection.strInfo.bDay2Night;

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    MWB_PARAMS *sMwbAttr;
    AWB_API_STATE eState;
    AWB_API_MODE eMode;
    AWB_CTLIMIT sCTLimit;
    MS_U8 LvIndex;
    MS_U8 CtIndex;
    MS_U32 ErrocCount = 0;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sMwbAttr = (MWB_PARAMS *)CamOsMemCalloc(1, sizeof(MWB_PARAMS));
    if (sMwbAttr == NULL)
    {
        return 12;
    }

    eState = (AWB_API_STATE)sWBAttr->eState;
    pAwbHandle->pAWB_SetApiState(hAwb, eState);

    eMode = (AWB_API_MODE)sWBAttr->eOpType;
    pAwbHandle->pAWB_SetApiMode(hAwb, eMode);

    pAwbHandle->pAWB_SetConvergeSpeed(hAwb, sWBAttr->stAutoParaAPI.u8Speed);

    memcpy(sMwbAttr, &sWBAttr->stManualParaAPI, sizeof(MWB_PARAMS));
    ErrocCount -= pAwbHandle->pAWB_SetMwbAttr(hAwb, sMwbAttr);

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

    CamOsMemRelease(sMwbAttr);

    pAwbHandle->bForceUpdate = 1;

    if (ErrocCount)
    {
        ret = 7;
    }
    else
    {
        ret = SUCCESS;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    MWB_PARAMS *sMwbAttr;
    AWB_API_STATE eState;
    AWB_API_MODE eMode;
    AWB_CTLIMIT sCTLimit;
    MS_U16 u2AwbAdvType = 0;
    MS_U16 u2AwbAlgMode = 0;
    MS_U8 LvIndex;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sMwbAttr = (MWB_PARAMS *)CamOsMemCalloc(1, sizeof(MWB_PARAMS));
    if (sMwbAttr == NULL)
    {
        return 12;
    }

    pAwbHandle->pAWB_GetApiState(hAwb, &eState);
    sWBAttr->eState = (MI_ISP_SM_STATE_TYPE_e)eState;

    pAwbHandle->pAWB_GetApiMode(hAwb, &eMode);
    sWBAttr->eOpType = (MI_ISP_AWB_MODE_TYPE_e)eMode;

    pAwbHandle->pAWB_GetConvergeSpeed(hAwb, &sWBAttr->stAutoParaAPI.u8Speed);

    pAwbHandle->pAWB_GetMwbAttr(hAwb, sMwbAttr);
    memcpy(&sWBAttr->stManualParaAPI, sMwbAttr, sizeof(MWB_PARAMS));

    pAwbHandle->pAWB_GetAwbAdvMode(hAwb, &u2AwbAdvType);
    sWBAttr->stAutoParaAPI.eAdvType = (MI_ISP_AWB_ADV_TYPE_e)u2AwbAdvType;

    pAwbHandle->pAWB_GetConvergeThd(hAwb, &sWBAttr->stAutoParaAPI.u8ConvInThd, &sWBAttr->stAutoParaAPI.u8ConvOutThd);

    pAwbHandle->pAWB_GetGainStrength(hAwb, &sWBAttr->stAutoParaAPI.u8RGStrength, &sWBAttr->stAutoParaAPI.u8BGStrength);

    pAwbHandle->pAWB_GetAwbAlgMode(hAwb, &u2AwbAlgMode);
    sWBAttr->stAutoParaAPI.eAlgType = (MI_ISP_AWB_ALG_TYPE_e)u2AwbAlgMode;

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

    CamOsMemRelease(sMwbAttr);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    ADV_PARAMS *sExtraLT;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sExtraLT = (ADV_PARAMS *)CamOsMemCalloc(1, sizeof(ADV_PARAMS));
    if (sExtraLT == NULL)
    {
        return 12;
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

inline MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    ADV_PARAMS *sExtraLT;
    MS_U8 i;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sExtraLT = (ADV_PARAMS *)CamOsMemCalloc(1, sizeof(ADV_PARAMS));
    if (sExtraLT == NULL)
    {
        return 12;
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

inline MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;
    AWB_ISP_GAIN *sAwbGain;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sAwbGain = (AWB_ISP_GAIN *)CamOsMemCalloc(1, sizeof(AWB_ISP_GAIN));
    if (sAwbGain == NULL)
    {
        return 12;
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

    CamOsMemRelease(sAwbGain);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_SetGoldenLightArea(hAwb, (AWB_CT_CALIB_S *)sLightArea);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_GetGoldenLightArea(hAwb, (AWB_CT_CALIB_S *)sLightArea);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sLightArea)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_GetCurLightArea(hAwb, (AWB_CT_PARAMS_S *)sLightArea);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    if (uLvIndex < 18)
    {
        ret = pAwbHandle->pAWB_SetLvColorTempWeight(hAwb, uLvIndex, sCtWeight->u16Weight);
    }
    else
    {
        CamOsPrintf("[%s] LvIndex = %02d error\n", __FUNCTION__, uLvIndex);
        ret = 10;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    if (sCtWeight == NULL)
    {
        CamOsPrintf("[%s] address is empty\n", __FUNCTION__);
        return 6;
    }

    if (uLvIndex < 18)
    {
        ret = pAwbHandle->pAWB_GetLvColorTempWeight(hAwb, uLvIndex, sCtWeight->u16Weight);
    }
    else
    {
        CamOsPrintf("[%s] LvIndex = %02d error\n", __FUNCTION__, uLvIndex);
        ret = 10;
    }

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    memcpy(sHWStatis, pAwbHandle->AwbInputParameter->pAwbStatis, sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    if (pCtStatis == NULL)
    {
        CamOsPrintf("[%s] buffer is empty\n", __FUNCTION__);
        return 6;
    }

    ret = pAwbHandle->pAWB_GetCTStatistics(hAwb, &pCtStatis->u16Width, &pCtStatis->u16Height, pCtStatis->u16StatisX, pCtStatis->u16StatisY);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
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

inline MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    if (sWBMultiLSAttr == NULL)
    {
        CamOsPrintf("[%s] WBMultiLSAttr is empty\n", __FUNCTION__);
        return 12;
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

MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_SetCTMwb(hAwb, (CTMWB_PARAMS *)sCTMwb);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_GetCTMwb(hAwb, (CTMWB_PARAMS *)pCTMwb);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetDayNightDetection(AwbHandle hAwb, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_SetDayNightDetectionParam(hAwb, (AWB_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetDayNightDetection(AwbHandle hAwb, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *sDNdetect)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_GetDayNightDetectionParam(hAwb, (AWB_DAYNIGHT_DETECTION_PARAM *)sDNdetect);

    return ret;
}

inline MS_S32 DrvAlgo_IF_AWB_GetDayNightInfo(AwbHandle hAwb, MI_ISP_DAYNIGHT_INFO_TYPE_t *sDayNightInfo)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    sDayNightInfo->bN2D = pAwbHandle->sDNDetection.strInfo.bNight2Day;
    sDayNightInfo->u32N2D_VsbLtScore = pAwbHandle->sDNDetection.strInfo.u4N2D_VsbLtScore;

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer)
{
    s32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_SetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer)
{
    s32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return 6;
    }

    ret = pAwbHandle->pAWB_GetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

inline MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData)
{
    MS_S32 ret = SUCCESS;
    MS_U8 _calibration_version;
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)hAwb;
    AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (awb_handle == NULL)
    {
        return 6;
    }

    if (pData == NULL)
    {
        return 12;
    }

    _calibration_version = pHeader->u4Version;

    if (_calibration_version == 3)
    {
        AWB_CALI_UNIT_DATAv3 *pCaliData = (AWB_CALI_UNIT_DATAv3 *)pData;

        sAwbUnitCalib.u4HighCT = pCaliData->param.u4HighCT;
        sAwbUnitCalib.u4LowCT = pCaliData->param.u4LowCT;
        sAwbUnitCalib.u4CaliNum = pCaliData->param.uCaliNum;
        memcpy(&sAwbUnitCalib.sGolden, &pCaliData->sGolden, sizeof(AWB_UNIT_CALIB_GAIN_S));
        memcpy(&sAwbUnitCalib.sModule, &pCaliData->sModule, sizeof(AWB_UNIT_CALIB_GAIN_S));

        ret = awb_handle->pAWB_ApplyUnitCalibration(hAwb, &sAwbUnitCalib);

        pCaliData->param.u4HighCT = sAwbUnitCalib.u4HighCT;
        pCaliData->param.u4LowCT = sAwbUnitCalib.u4LowCT;
        pCaliData->param.uCaliNum = sAwbUnitCalib.u4CaliNum;
        memcpy(&pCaliData->sGolden, &sAwbUnitCalib.sGolden, sizeof(AWB_UNIT_CALIB_GAIN_S));
        memcpy(&pCaliData->sModule, &sAwbUnitCalib.sModule, sizeof(AWB_UNIT_CALIB_GAIN_S));
    }
    else if (_calibration_version == 4)
    {
        AWB_EX_CALI_UNIT_DATAv3 *pCaliData = (AWB_EX_CALI_UNIT_DATAv3 *)pData;

        sAwbUnitCalib.u4HighCT = pCaliData->param.u4HighCT;
        sAwbUnitCalib.u4LowCT = pCaliData->param.u4LowCT;
        sAwbUnitCalib.u4CaliNum = pCaliData->param.uCaliNum;
        memcpy(&sAwbUnitCalib.sGolden, &pCaliData->sGolden, sizeof(AWB_UNIT_CALIB_GAIN_S));
        memcpy(&sAwbUnitCalib.sModule, &pCaliData->sModule, sizeof(AWB_UNIT_CALIB_GAIN_S));

        ret = awb_handle->pAWB_ApplyUnitCalibration(hAwb, &sAwbUnitCalib);

        pCaliData->param.u4HighCT = sAwbUnitCalib.u4HighCT;
        pCaliData->param.u4LowCT = sAwbUnitCalib.u4LowCT;
        pCaliData->param.uCaliNum = sAwbUnitCalib.u4CaliNum;
        memcpy(&pCaliData->sGolden, &sAwbUnitCalib.sGolden, sizeof(AWB_UNIT_CALIB_GAIN_S));
        memcpy(&pCaliData->sModule, &sAwbUnitCalib.sModule, sizeof(AWB_UNIT_CALIB_GAIN_S));
    }
    else
    {
        CamOsPrintf("Wrong Awb unit calibratoin version!!\n");
        return 13;
    }

    if (ret == -1)
    {
        CamOsPrintf("Wrong Awb unit calibratoin data!!\n");
    }

    return ret;
}

MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(DrvAlgo_IF_AE_SetEVComp, pAEHandle, MI_ISP_AE_EV_COMP_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetExpMode, pAEHandle, MI_ISP_AE_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetManualExpo, pAEHandle, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetState, pAEHandle, MI_ISP_SM_STATE_TYPE_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(DrvAlgo_IF_AE_SetTarget, pAEHandle, MI_ISP_AE_INTP_LUT_TYPE_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetConverge, pAEHandle, MI_ISP_AE_CONV_CONDITON_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetExposureLimit, pAEHandle, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPlainExpTbl, pAEHandle, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPlainShortExpTbl, pAEHandle, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetWinWgtType, pAEHandle, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetWinWgt, pAEHandle, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFlicker, pAEHandle, MI_ISP_AE_FLICKER_TYPE_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFlickerEX, pAEHandle, MI_ISP_AE_FLICKER_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStrategy, pAEHandle, MI_ISP_AE_STRATEGY_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStrategyEX, pAEHandle, MI_ISP_AE_STRATEGY_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(DrvAlgo_IF_AE_SetRGBIRAE, pAEHandle, MI_ISP_AE_RGBIR_AE_TYPE_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(DrvAlgo_IF_AE_SetAEHDR, pAEHandle, MI_ISP_AE_HDR_TYPE_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetManualExpoShort, pAEHandle, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStabilizer, pAEHandle, MI_ISP_AE_STABILIZER_TYPE_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AE_SetDayNightDetection, pAEHandle, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetLumaWgt, pAEHandle, MI_ISP_AE_LUMA_WGT_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetAttr, pAWBHandle, MI_ISP_AWB_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetAttrEx, pAWBHandle, MI_ISP_AWB_ATTR_EX_TYPE_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MULTILS_LS_TYPE_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetCTMwb, pAWBHandle, MI_ISP_AWB_CTMWB_PARAM_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetDayNightDetection, pAWBHandle, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetStabilizer, pAWBHandle, MI_ISP_AWB_STABILIZER_PARAM_t);
            break;
        case ID_API_ISP_AF_HW_ROI_MODE:
            AF_API_CALL(pAF_SetHWRoiMode, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_SetHWWin, MI_ISP_AF_HW_WIN_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_SetHWFilterAttr, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_SetHWFilterSq, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_SetHWYParam, MI_ISP_AF_HW_YPARAM_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_SetHWSource, MI_ISP_AF_HW_SOURCE_TYPE_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_SetHWPreFilter, MI_ISP_AF_HW_PREFILTER_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_SetHWYMap, MI_ISP_AF_HW_YMAP_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_SetHWLdg, MI_ISP_AF_HW_LDG_TYPE_t);
            break;
        case ID_API_ISP_AF_ATTR:
            AF_API_CALL(pAF_SetAttr, MI_ISP_AF_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            AF_API_CALL(pAF_SetMotor, MI_ISP_AF_MOTOR_TYPE_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            AF_API_CALL(pAF_SetAccWeight, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            AF_API_CALL(pAF_SetOneShot, MI_ISP_AF_ONESHOT_TYPE_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            AF_API_CALL(pAF_SetSceneChange, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            AF_API_CALL(pAF_SetSearchStart, MI_ISP_AF_SEARCH_START_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            AF_API_CALL(pAF_SetSearch, MI_ISP_AF_SEARCH_TYPE_t);
            break;
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CT_CALI_TYPE_t);
            break;
        case ID_API_CALIBRATION_30_ApplyAWB:
            ret = DrvAlgo_IF_CALIv30_AWB_CaliApply(pAWBHandle, (void *)pData);
            break;
        default:
            ret = 15;
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
            break;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_AE_HIST_WEIGHT_Y:
            ISP_API_CALL(DrvAlgo_IF_AE_GetHistWghtY, pAEHandle, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_EXPOSURE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_QueryExposureInfo, pAEHandle, MI_ISP_AE_EXPO_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(DrvAlgo_IF_AE_GetEVComp, pAEHandle, MI_ISP_AE_EV_COMP_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetExpMode, pAEHandle, MI_ISP_AE_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetManualExpo, pAEHandle, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetState, pAEHandle, MI_ISP_SM_STATE_TYPE_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(DrvAlgo_IF_AE_GetTarget, pAEHandle, MI_ISP_AE_INTP_LUT_TYPE_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetConverge, pAEHandle, MI_ISP_AE_CONV_CONDITON_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetExposureLimit, pAEHandle, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPlainExpTbl, pAEHandle, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPlainShortExpTbl, pAEHandle, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetWinWgtType, pAEHandle, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetWinWgt, pAEHandle, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlicker, pAEHandle, MI_ISP_AE_FLICKER_TYPE_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlickerEX, pAEHandle, MI_ISP_AE_FLICKER_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_FLICKER_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlickerInfo, pAEHandle, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategy, pAEHandle, MI_ISP_AE_STRATEGY_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategyEX, pAEHandle, MI_ISP_AE_STRATEGY_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategyEXInfo, pAEHandle, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(DrvAlgo_IF_AE_GetRGBIRAE, pAEHandle, MI_ISP_AE_RGBIR_AE_TYPE_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(DrvAlgo_IF_AE_GetAEHDR, pAEHandle, MI_ISP_AE_HDR_TYPE_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetManualExpoShort, pAEHandle, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStabilizer, pAEHandle, MI_ISP_AE_STABILIZER_TYPE_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AE_GetDayNightDetection, pAEHandle, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetLumaWgt, pAEHandle, MI_ISP_AE_LUMA_WGT_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetDayNightInfo, pAEHandle, MI_ISP_DAYNIGHT_INFO_TYPE_t);
            break;
        case ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_QueryInfo, pAWBHandle, MI_ISP_AWB_QUERY_INFO_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAttr, pAWBHandle, MI_ISP_AWB_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAttrEx, pAWBHandle, MI_ISP_AWB_ATTR_EX_TYPE_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MULTILS_LS_TYPE_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCTMwb, pAWBHandle, MI_ISP_AWB_CTMWB_PARAM_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetDayNightDetection, pAWBHandle, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
            break;
        case ID_API_ISP_AWB_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetDayNightInfo, pAWBHandle, MI_ISP_DAYNIGHT_INFO_TYPE_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetStabilizer, pAWBHandle, MI_ISP_AWB_STABILIZER_PARAM_t);
            break;
        case ID_API_ISP_AF_HW_ROI_MODE:
            AF_API_CALL(pAF_GetHWRoiMode, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_GetHWWin, MI_ISP_AF_HW_WIN_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_GetHWFilterAttr, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_GetHWFilterSq, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_GetHWYParam, MI_ISP_AF_HW_YPARAM_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_GetHWSource, MI_ISP_AF_HW_SOURCE_TYPE_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_GetHWPreFilter, MI_ISP_AF_HW_PREFILTER_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_GetHWYMap, MI_ISP_AF_HW_YMAP_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_GetHWLdg, MI_ISP_AF_HW_LDG_TYPE_t);
            break;
        case ID_API_ISP_AF_ATTR:
            AF_API_CALL(pAF_GetAttr, MI_ISP_AF_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            AF_API_CALL(pAF_GetMotor, MI_ISP_AF_MOTOR_TYPE_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            AF_API_CALL(pAF_GetAccWeight, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            AF_API_CALL(pAF_GetOneShot, MI_ISP_AF_ONESHOT_TYPE_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            AF_API_CALL(pAF_GetSceneChange, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            AF_API_CALL(pAF_GetSearchStart, MI_ISP_AF_SEARCH_START_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            AF_API_CALL(pAF_GetSearch, MI_ISP_AF_SEARCH_TYPE_t);
            break;
        case ID_API_ISP_AF_QUERY_FOCUS_INFO:
            AF_API_CALL(pAF_QueryInfo, MI_ISP_AF_QUERY_INFO_TYPE_t);
            break;
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CT_CALI_TYPE_t);
            break;
        case ID_API_PLUGIN_CUR_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCurLightArea, pAWBHandle, MI_ISP_AWB_CUR_CT_CALI_TYPE_t);
            break;
        case ID_API_PLUGIN_AWBCTStats:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCTStats, pAWBHandle, MI_ISP_AWB_CT_STATISTICS_TYPE_t);
            break;
        case ID_API_PLUGIN_AWBHWStats:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetHWStats, pAWBHandle, MI_ISP_AWB_HW_STATISTICS_TYPE_t);
            break;
        default:
            ret = 15;
            CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
            break;
    }

    return ret;
}
