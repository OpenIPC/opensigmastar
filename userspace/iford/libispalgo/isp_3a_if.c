#include "sigma_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "mi_isp_awb_datatype.h"
#include "isp_3a_if.h"
#include "cam_os_wrapper.h"
#include "iq_utility.h"
#include "drv_cam_autoexposure.h"
#include "calibration_api.h"
#include "drv_cam_autowhitebalance.h"
#include "mi_isp_af_datatype.h"
#include "mi_common_datatype.h"
#include "drv_cam_autofocus.h"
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
            u8 *ptr = (u8 *)pData;                                                            \
            memset(ptr, 0, sizeof(type));                                                     \
            ret = MI_ISP_IQ_ERR_NULL_POINTER;                                                                          \
        }                                                                                     \
    }

MS_S32 DrvAlgo_IF_AE_SetSceneIndex(AeHandle hAe, MI_ISP_AE_SceneIndType_t *pData);
MS_S32 DrvAlgo_IF_AE_GetSceneIndex(AeHandle hAe, MI_ISP_AE_SceneIndType_t *pData);
MS_S32 DrvAlgo_IF_AE_SetSceneAdj(AeHandle hAe, MI_ISP_AE_SceneAdjType_t *pData);
MS_S32 DrvAlgo_IF_AE_GetSceneAdj(AeHandle hAe, MI_ISP_AE_SceneAdjType_t *pData);
MS_S32 DrvAlgo_IF_AE_GetSceneCurLevelInfo(AeHandle hAe, MI_ISP_AE_SceneCurLevelType_t *pData);
MS_S32 DrvAlgo_IF_AE_SetFaceDetectInfo(AeHandle hAe, MI_ISP_AE_FDInfoType_t *sFDInfo);
MS_S32 DrvAlgo_IF_AE_SetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam);
MS_S32 DrvAlgo_IF_AE_GetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam);
MS_S32 DrvAlgo_IF_AE_SetFaceDetectParam_EX(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX);
MS_S32 DrvAlgo_IF_AE_GetFaceDetectParam_EX(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX);
MS_S32 DrvAlgo_IF_AE_SetFDExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo);
MS_S32 DrvAlgo_IF_AE_GetFDExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo);
MS_S32 DrvAlgo_IF_AE_SetFDExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam);
MS_S32 DrvAlgo_IF_AE_GetFDExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam);
MS_S32 DrvAlgo_IF_AWB_UpdateAIAwbStatis(AwbHandle hAwb, MI_ISP_AWB_AIAwbStatisType_t *pData);
MS_S32 DrvAlgo_IF_AWB_SetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pData);
MS_S32 DrvAlgo_IF_AWB_GetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pData);
MS_S32 DrvAlgo_IF_AWB_GetAIAwbInfo(AwbHandle hAwb, MI_ISP_AWB_AIAwbInfoType_t *pData);
MS_S32 DrvAlgo_IF_AWB_SetFaceDetectInfo(AwbHandle hAwb, MI_ISP_AWB_FdInfoType_t *sFDInfo);
MS_S32 DrvAlgo_IF_AWB_SetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *sFDAWBParam);
MS_S32 DrvAlgo_IF_AWB_GetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *sFDAWBParam);
MS_S32 DrvAlgo_IF_AWB_GetFDAWBInfo(AwbHandle hAwb, MI_ISP_AWB_FdAwbInfoType_t *sFDAWBInfo);
MS_S32 DrvAlgo_IF_AWB_SetSceneIndex(AwbHandle hAwb, MI_ISP_AWB_SceneIndType_t *pData);
MS_S32 DrvAlgo_IF_AWB_GetSceneIndex(AwbHandle hAwb, MI_ISP_AWB_SceneIndType_t *pData);
MS_S32 DrvAlgo_IF_AWB_SetSceneAdj(AwbHandle hAwb, MI_ISP_AWB_SceneAdjType_t *pData);
MS_S32 DrvAlgo_IF_AWB_GetSceneAdj(AwbHandle hAwb, MI_ISP_AWB_SceneAdjType_t *pData);
MS_S32 DrvAlgo_IF_AWB_GetSceneCurLevelInfo(AwbHandle hAwb, MI_ISP_AWB_SceneCurLevelType_t *pData);
MS_S32 DrvAlgo_IF_AE_SetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode);
MS_S32 DrvAlgo_IF_AE_GetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode);
MS_S32 DrvAlgo_IF_AE_SetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx);
MS_S32 DrvAlgo_IF_AE_GetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx);
MS_S32 DrvAlgo_IF_AE_SetHDRMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio);
MS_S32 DrvAlgo_IF_AE_GetHDRMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio);
MS_S32 DrvAlgo_IF_AE_SetHDRSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio);
MS_S32 DrvAlgo_IF_AE_GetHDRSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio);
MS_S32 DrvAlgo_IF_AE_SetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode);
MS_S32 DrvAlgo_IF_AE_GetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode);
MS_S32 DrvAlgo_IF_AE_QueryHDRDynamicRatioInfo(AeHandle hAe, MI_ISP_AE_QueryHdrDynamicRatioInfoType_t *sHDRDynamicRatioInfo);
MS_S32 DrvAlgo_IF_AE_SetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_GetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_QueryVeryShortExposureInfo(AeHandle hAe, MI_ISP_AE_VeryShortExpoInfoType_t *sExpInfo);
MS_S32 DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HistWeightYType_t *eAeHistWghtY);
MS_S32 DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_ExpoInfoType_t *sExpInfo);
MS_S32 DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp);
MS_S32 DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp);
MS_S32 DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode);
MS_S32 DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode);
MS_S32 DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp);
MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState);
MS_S32 DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState);
MS_S32 DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit);
MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit);
MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt);
MS_S32 DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt);
MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker);
MS_S32 DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker);
MS_S32 DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FlickerExInfoType_t *sFlickerInfo);
MS_S32 DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy);
MS_S32 DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_StrategyExInfoType_t *sStrategyInfo);
MS_S32 DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE);
MS_S32 DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE);
MS_S32 DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr);
MS_S32 DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr);
MS_S32 DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer);
MS_S32 DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer);
MS_S32 DrvAlgo_IF_AE_SetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect);
MS_S32 DrvAlgo_IF_AE_GetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect);
MS_S32 DrvAlgo_IF_AE_SetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt);
MS_S32 DrvAlgo_IF_AE_GetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt);
MS_S32 DrvAlgo_IF_AE_GetDayNightInfo(AeHandle hAe, MI_ISP_AE_DaynightInfoType_t *sDayNightInfo);
MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr);
MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr);
MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx);
MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx);
MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QueryInfoType_t *sWBInfo);
MS_S32 DrvAlgo_IF_AWB_SetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_GetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_GetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CurCtCaliType_t *sLightArea);
MS_S32 DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight);
MS_S32 DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight);
MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HwStatisticsType_t *sHWStatis);
MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CtStatisticsType_t *pCtStatis);
MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr);
MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr);
MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *sCTMwb);
MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *pCTMwb);
MS_S32 DrvAlgo_IF_AWB_SetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect);
MS_S32 DrvAlgo_IF_AWB_GetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect);
MS_S32 DrvAlgo_IF_AWB_GetDayNightInfo(AwbHandle hAwb, MI_ISP_AWB_DaynightInfoType_t *sDayNightInfo);
MS_S32 DrvAlgo_IF_AWB_SetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer);
MS_S32 DrvAlgo_IF_AWB_GetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer);
MS_S32 DrvAlgo_IF_AE_SetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_GetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy);
MS_S32 DrvAlgo_IF_AE_SetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine);
MS_S32 DrvAlgo_IF_AE_GetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine);
MS_S32 DrvAlgo_IF_AE_GetPowerLineInfo(AeHandle hAe, MI_ISP_AE_PowerLineInfoType_t *sPLInfo);
MS_S32 DrvAlgo_IF_AE_GetVersionInfo(AeHandle hAe, MI_ISP_AE_VerInfoType_t *sVerInfo);
#ifdef ID_API_ISP_AE_IRISAE
#endif
MS_S32 DrvAlgo_IF_AWB_SetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial);
MS_S32 DrvAlgo_IF_AWB_GetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial);
MS_S32 DrvAlgo_IF_AWB_SetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData);
MS_S32 DrvAlgo_IF_AWB_GetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData);
MS_S32 DrvAlgo_IF_AWB_SetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData);
MS_S32 DrvAlgo_IF_AWB_GetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData);
MS_S32 DrvAlgo_IF_AWB_QuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sSpecial);
#ifdef ID_API_ISP_AWB_QUERY_PROATTR_INFO
#endif
MS_S32 DrvAlgo_IF_AWB_GetVersionInfo(AwbHandle hAwb, MI_ISP_AWB_VerInfoType_t *sVerInfo);
#ifdef ID_API_ISP_AWB_INCLUDE_AREA
#endif
MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData);
MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);
MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HistWeightYType_t *eAeHistWghtY)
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

MS_S32 DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_ExpoInfoType_t *sExpInfo)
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

    ret = DrvAlgo_IF_AE_GetHistWghtY(hAe, &sExpInfo->stHistWeightY);
    if (ret != SUCCESS)
    {
        return MI_ISP_IQ_ERR_EMPTY_VARIABLE;
    }

    sExpInfo->u32LVx10 = pAeHandle->pAE_GetCurLV(hAe);
    sExpInfo->s32BV = pAeHandle->pAE_GetCurBV(hAe);
    sExpInfo->u32SceneTarget = pAeHandle->u4SceneTargetx10;

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp)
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

MS_S32 DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EvCompType_t *sAeEvComp)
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

MS_S32 DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode)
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

MS_S32 DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_ModeType_e *mode)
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

MS_S32 DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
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

MS_S32 DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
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

MS_S32 DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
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

MS_S32 DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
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

MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState)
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

MS_S32 DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_AE_SmStateType_e *eState)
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
            case AE_SM_START:
            case AE_SM_CAL:
            case AE_SM_RESUME:
                *eState = E_SS_AE_STATE_NORMAL;
                break;
            case AE_SM_PAUSE:
            case AE_SM_STOP:
            case AE_SM_EXIT:
                *eState = E_SS_AE_STATE_PAUSE;
                break;
            default:
                break;
        }
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget)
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

MS_S32 DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_IntpLutType_t *sAETarget)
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

MS_S32 DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin)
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

MS_S32 DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_ConvConditonType_t *sConvConditoin)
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

MS_S32 DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit)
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

MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_ExpoLimitType_t *sExpLimit)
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

MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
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

MS_S32 DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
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

MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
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

MS_S32 DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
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

MS_S32 DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType)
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

MS_S32 DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WinWeightModeType_e *eSetAeWinWgtType)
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

MS_S32 DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt)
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

MS_S32 DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WinWeightType_t *sAeWinWgt)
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

MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker)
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
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_DISABLE);
            break;
        case E_SS_AE_FLICKER_TYPE_AUTO:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_AUTO);
            break;
        case E_SS_AE_FLICKER_TYPE_60HZ:
        case E_SS_AE_FLICKER_TYPE_50HZ:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_MANUAL);
            if (*eFlicker == E_SS_AE_FLICKER_TYPE_60HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, BANDING_60HZ);
            }
            else if (*eFlicker == E_SS_AE_FLICKER_TYPE_50HZ)
            {
                ret = pAeHandle->pAE_SetFlicker(hAe, BANDING_50HZ);
            }
            break;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FlickerType_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_FLICKER_MODE ae_flicker_mode = AE_FLICKER_MANUAL;
        AE_BANDING ae_flicker = BANDING_60HZ;

        pAeHandle->pAE_GetFlickerMode(hAe, &ae_flicker_mode);

        if (ae_flicker_mode != AE_FLICKER_MANUAL)
        {
            *eFlicker = E_SS_AE_FLICKER_TYPE_DISABLE;
        }
        else
        {
            ret = pAeHandle->pAE_GetFlicker(hAe, &ae_flicker);
            if (ae_flicker == BANDING_60HZ)
            {
                *eFlicker = E_SS_AE_FLICKER_TYPE_60HZ;
            }
            else if (ae_flicker == BANDING_50HZ)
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

MS_S32 DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker)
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

MS_S32 DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FlickerExType_t *strFlicker)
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

MS_S32 DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FlickerExInfoType_t *sFlickerInfo)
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

MS_S32 DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy)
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

MS_S32 DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_StrategyType_t *sSetAeStrategy)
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

MS_S32 DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy)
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

MS_S32 DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_StrategyExType_t *sStrategy)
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

MS_S32 DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_StrategyExInfoType_t *sStrategyInfo)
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

MS_S32 DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE)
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

MS_S32 DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RgbirAeType_t *sRGBIRAE)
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

MS_S32 DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr)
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

MS_S32 DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HdrType_t *AeHdr)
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

MS_S32 DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer)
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

MS_S32 DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_StabilizerType_t *sStabilizer)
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

MS_S32 DrvAlgo_IF_AE_SetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect)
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

MS_S32 DrvAlgo_IF_AE_GetDayNightDetection(AeHandle hAe, MI_ISP_AE_DaynightDetectionType_t *sDNdetect)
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

MS_S32 DrvAlgo_IF_AE_SetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt)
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

MS_S32 DrvAlgo_IF_AE_GetLumaWgt(AeHandle hAe, MI_ISP_AE_LumaWgtType_t *sLumaWgt)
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

MS_S32 DrvAlgo_IF_AE_GetDayNightInfo(AeHandle hAe, MI_ISP_AE_DaynightInfoType_t *sDayNightInfo)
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

MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr)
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

MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_AttrType_t *sWBAttr)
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

MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx)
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

MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_AttrExType_t *sWBAttrEx)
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

MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QueryInfoType_t *sWBInfo)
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

MS_S32 DrvAlgo_IF_AWB_SetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea)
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

MS_S32 DrvAlgo_IF_AWB_GetGoldenLightArea(AwbHandle hAwb, MI_ISP_AWB_CtCaliType_t *sLightArea)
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

MS_S32 DrvAlgo_IF_AWB_GetCurLightArea(AwbHandle hAwb, MI_ISP_AWB_CurCtCaliType_t *sLightArea)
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

MS_S32 DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight)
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
        CamOsPrintf("[%s] LvIndex = %02d error\n", __FUNCTION__, uLvIndex);
        ret = MI_ISP_IQ_ERR_OUT_OF_ARRAY;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, MI_ISP_AWB_CtWeightParam_t *sCtWeight)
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
        CamOsPrintf("[%s] LvIndex = %02d error\n", __FUNCTION__, uLvIndex);
        ret = MI_ISP_IQ_ERR_OUT_OF_ARRAY;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HwStatisticsType_t *sHWStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetStatisLong(hAwb, (IspAwbStatis_t *)sHWStatis);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CtStatisticsType_t *pCtStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (pCtStatis == NULL)
    {
        CamOsPrintf("[%s] buffer is empty\n", __FUNCTION__);
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetCTStatistics(hAwb, &pCtStatis->u16Width, &pCtStatis->u16Height, pCtStatis->u16StatisX, pCtStatis->u16StatisY);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr)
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

MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MultiLsType_t *sWBMultiLSAttr)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    if (sWBMultiLSAttr == NULL)
    {
        CamOsPrintf("[%s] WBMultiLSAttr is empty\n", __FUNCTION__);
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

MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *sCTMwb)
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

MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CtmwbParam_t *pCTMwb)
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

MS_S32 DrvAlgo_IF_AWB_SetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect)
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

MS_S32 DrvAlgo_IF_AWB_GetDayNightDetection(AwbHandle hAwb, MI_ISP_AWB_DaynightDetectionType_t *sDNdetect)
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

MS_S32 DrvAlgo_IF_AWB_GetDayNightInfo(AwbHandle hAwb, MI_ISP_AWB_DaynightInfoType_t *sDayNightInfo)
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

MS_S32 DrvAlgo_IF_AWB_SetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer)
{
    s32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_SetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 DrvAlgo_IF_AWB_GetStabilizer(AwbHandle hAwb, MI_ISP_AWB_StabilizerType_t *sStabilizer)
{
    s32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pAwbHandle->pAWB_GetStabilizer(hAwb, (AWB_STABILIZER_PARAM *)sStabilizer);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy)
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

MS_S32 DrvAlgo_IF_AE_GetStrategyExAdv(AeHandle hAe, MI_ISP_AE_StrategyExAdvType_t *sStrategy)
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

MS_S32 DrvAlgo_IF_AE_SetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine)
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

MS_S32 DrvAlgo_IF_AE_GetPowerLine(AeHandle hAe, MI_ISP_AE_PowerLineType_t *sPowerLine)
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

MS_S32 DrvAlgo_IF_AE_GetPowerLineInfo(AeHandle hAe, MI_ISP_AE_PowerLineInfoType_t *sPLInfo)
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

MS_S32 DrvAlgo_IF_AE_GetVersionInfo(AeHandle hAe, MI_ISP_AE_VerInfoType_t *sVerInfo)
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

#ifdef ID_API_ISP_AE_IRISAE
#endif

MS_S32 DrvAlgo_IF_AWB_SetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial)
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

MS_S32 DrvAlgo_IF_AWB_GetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecial)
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

MS_S32 DrvAlgo_IF_AWB_SetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData)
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

MS_S32 DrvAlgo_IF_AWB_GetStatisFilter(AwbHandle hAwb, MI_ISP_AWB_StatisFilterType_t *sData)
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

MS_S32 DrvAlgo_IF_AWB_SetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData)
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

MS_S32 DrvAlgo_IF_AWB_GetStatisNr(AwbHandle hAwb, MI_ISP_AWB_StatisNrType_t *sData)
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

MS_S32 DrvAlgo_IF_AWB_QuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sSpecial)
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

#ifdef ID_API_ISP_AWB_QUERY_PROATTR_INFO
#endif

MS_S32 DrvAlgo_IF_AWB_GetVersionInfo(AwbHandle hAwb, MI_ISP_AWB_VerInfoType_t *sVerInfo)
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

#ifdef ID_API_ISP_AWB_INCLUDE_AREA
#endif

MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData)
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
        AWB_CALI_UNIT_DATAv3 *pCaliData = (AWB_CALI_UNIT_DATAv3 *)pData;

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

        if (ret == -1)
        {
            CamOsPrintf("Wrong Awb unit calibratoin data!!\n");
        }
    }
    else if (_calibration_version == 4)
    {
        AWB_EX_CALI_UNIT_DATAv3 *pCaliData = (AWB_EX_CALI_UNIT_DATAv3 *)pData;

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

        if (ret == -1)
        {
            CamOsPrintf("Wrong Awb unit calibratoin data!!\n");
        }
    }
    else
    {
        CamOsPrintf("Wrong Awb unit calibratoin version!!\n");
        return MI_ISP_IQ_ERR_CALIB_VERSION_FAIL;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetConvergeSpeedEX(AeHandle hAe, MI_ISP_AE_ConvSpeed_EX_t *pstData)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAE_SetConvergeSpeedEX(pHandle, (MS_CAM_BOOL)pstData->bEnable,
                                           pstData->stConvSpeedEX.u32SpeedX, pstData->stConvSpeedEX.u32SpeedY);
}

MS_S32 DrvAlgo_IF_AE_GetConvergeSpeedEX(AeHandle hAe, MI_ISP_AE_ConvSpeed_EX_t *pstData)
{
    cam_ae_handle_t *pHandle = (cam_ae_handle_t *)hAe;
    MS_CAM_BOOL bEnable = MS_FALSE;
    MS_S32 ret;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    ret = pHandle->pAE_GetConvergeSpeedEX(pHandle, &bEnable, pstData->stConvSpeedEX.u32SpeedX, pstData->stConvSpeedEX.u32SpeedY);
    pstData->bEnable = (MI_ISP_AE_Bool_e)bEnable;
    return ret;
}

MS_S32 DrvAlgo_IF_AWB_SetFewStatisStrategy(AwbHandle hAwb, MI_ISP_AWB_FwstStrategyParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetFWST_Strategy(pHandle, (AWB_FWST_STRATEGY_PARAM *)pstData);
}

MS_S32 DrvAlgo_IF_AWB_GetFewStatisStrategy(AwbHandle hAwb, MI_ISP_AWB_FwstStrategyParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetFWST_Strategy(pHandle, (AWB_FWST_STRATEGY_PARAM *)pstData);
}

MS_S32 DrvAlgo_IF_AWB_SetRunPeriod(AwbHandle hAwb, MI_ISP_AWB_RunPeriodParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_SetRunPeriod(pHandle, (AWB_RUN_PERIOD *)pstData);
}

MS_S32 DrvAlgo_IF_AWB_GetRunPeriod(AwbHandle hAwb, MI_ISP_AWB_RunPeriodParam_t *pstData)
{
    cam_awb_handle_t *pHandle = (cam_awb_handle_t *)hAwb;

    if (pHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pHandle->pAWB_GetRunPeriod(pHandle, (AWB_RUN_PERIOD *)pstData);
}


/* Left out of this library: the caller gets an error */
#define ISP3A_NO_EFFECT()                                                                                    \
    CamOsPrintf("[%s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__); \
    return MI_ISP_IQ_ERR_NOT_SUPPORT

MS_S32 DrvAlgo_IF_AE_SetSceneIndex(AeHandle hAe, MI_ISP_AE_SceneIndType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AE_SceneIndType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetSceneIndex(AeHandle hAe, MI_ISP_AE_SceneIndType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AE_SceneIndType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetSceneAdj(AeHandle hAe, MI_ISP_AE_SceneAdjType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AE_SceneAdjType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetSceneAdj(AeHandle hAe, MI_ISP_AE_SceneAdjType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AE_SceneAdjType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetSceneCurLevelInfo(AeHandle hAe, MI_ISP_AE_SceneCurLevelType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AE_SceneCurLevelType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFaceDetectInfo(AeHandle hAe, MI_ISP_AE_FDInfoType_t *sFDInfo)
{
    memset(sFDInfo, 0, sizeof(MI_ISP_AE_FDInfoType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam)
{
    memset(sFDParam, 0, sizeof(MI_ISP_AE_FDParamType_t));
    sFDParam->u8FacetargetY = 1;
    sFDParam->u8Tolerance = 1;
    sFDParam->u8Speed = 1;
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetFaceDetectParam(AeHandle hAe, MI_ISP_AE_FDParamType_t *sFDParam)
{
    memset(sFDParam, 0, sizeof(MI_ISP_AE_FDParamType_t));
    sFDParam->u8FacetargetY = 1;
    sFDParam->u8Tolerance = 1;
    sFDParam->u8Speed = 1;
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFaceDetectParam_EX(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX)
{
    memset(sFDParam_EX, 0, sizeof(MI_ISP_AE_FDParamEXType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetFaceDetectParam_EX(AeHandle hAe, MI_ISP_AE_FDParamEXType_t *sFDParam_EX)
{
    memset(sFDParam_EX, 0, sizeof(MI_ISP_AE_FDParamEXType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFDExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo)
{
    memset(sFDExInfo, 0, sizeof(MI_ISP_AE_FDEXInfoType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetFDExInfo(AeHandle hAe, MI_ISP_AE_FDEXInfoType_t *sFDExInfo)
{
    memset(sFDExInfo, 0, sizeof(MI_ISP_AE_FDEXInfoType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFDExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam)
{
    memset(sFDExParam, 0, sizeof(MI_ISP_AE_FDEXParamType_t));
    sFDExParam->u8FDCalCycleNum = 1;
    sFDExParam->u16FDStableCountThr = 1;
    sFDExParam->u16FDUnstableCountThr = 1;
    sFDExParam->u16FDFastTriggerCountThr = 1;
    sFDExParam->u16FDLumaNodeNum = 1;
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_GetFDExParam(AeHandle hAe, MI_ISP_AE_FDEXParamType_t *sFDExParam)
{
    memset(sFDExParam, 0, sizeof(MI_ISP_AE_FDEXParamType_t));
    sFDExParam->u8FDCalCycleNum = 1;
    sFDExParam->u16FDStableCountThr = 1;
    sFDExParam->u16FDUnstableCountThr = 1;
    sFDExParam->u16FDFastTriggerCountThr = 1;
    sFDExParam->u16FDLumaNodeNum = 1;
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_UpdateAIAwbStatis(AwbHandle hAwb, MI_ISP_AWB_AIAwbStatisType_t *pData)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_SetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pData)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetAIAwbAdj(AwbHandle hAwb, MI_ISP_AWB_AIAwbAdjType_t *pData)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetAIAwbInfo(AwbHandle hAwb, MI_ISP_AWB_AIAwbInfoType_t *pData)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_SetFaceDetectInfo(AwbHandle hAwb, MI_ISP_AWB_FdInfoType_t *sFDInfo)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_SetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *sFDAWBParam)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetFDAWBParam(AwbHandle hAwb, MI_ISP_AWB_FdAwbParam_t *sFDAWBParam)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetFDAWBInfo(AwbHandle hAwb, MI_ISP_AWB_FdAwbInfoType_t *sFDAWBInfo)
{
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_SetSceneIndex(AwbHandle hAwb, MI_ISP_AWB_SceneIndType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AWB_SceneIndType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetSceneIndex(AwbHandle hAwb, MI_ISP_AWB_SceneIndType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AWB_SceneIndType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_SetSceneAdj(AwbHandle hAwb, MI_ISP_AWB_SceneAdjType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AWB_SceneAdjType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetSceneAdj(AwbHandle hAwb, MI_ISP_AWB_SceneAdjType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AWB_SceneAdjType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AWB_GetSceneCurLevelInfo(AwbHandle hAwb, MI_ISP_AWB_SceneCurLevelType_t *pData)
{
    memset(pData, 0, sizeof(MI_ISP_AWB_SceneCurLevelType_t));
    ISP3A_NO_EFFECT();
}

MS_S32 DrvAlgo_IF_AE_SetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_SetFastMode(pAeHandle, (MS_CAM_BOOL *)eMode);
}

MS_S32 DrvAlgo_IF_AE_GetFastMode(AeHandle hAe, MI_ISP_AE_Bool_e *eMode)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetFastMode(pAeHandle, (MS_CAM_BOOL *)eMode);
}

MS_S32 DrvAlgo_IF_AE_SetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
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

MS_S32 DrvAlgo_IF_AE_GetPlainVeryShortExpTbl(AeHandle hAe, MI_ISP_AE_ExpoTableType_t *sExpTbl)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    {
        AE_EXPO_TBL strTBL;

        memset(&strTBL, 0, sizeof(strTBL));
        ret = pAeHandle->pAE_GetPlainVeryShortExpTbl(hAe, &strTBL);
        if (ret == SUCCESS)
        {
            memcpy(sExpTbl->stExpoTbl, strTBL.ExpoTbl, sizeof(strTBL.ExpoTbl));
            sExpTbl->u32NumPoints = strTBL.u2NumPoints;
        }
    }

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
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

MS_S32 DrvAlgo_IF_AE_GetManualExpoVeryShort(AeHandle hAe, MI_ISP_AE_ExpoValueType_t *sManualExp)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return MI_ISP_IQ_ERR_NULL_POINTER;
    }

    return pAeHandle->pAE_GetManualExpoVeryShort(hAe, (MS_U16 *)&sManualExp->u32FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);
}

MS_S32 DrvAlgo_IF_AE_QueryVeryShortExposureInfo(AeHandle hAe, MI_ISP_AE_VeryShortExpoInfoType_t *sExpInfo)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;

    sExpInfo->stExpoValueVeryShort.u32FNx10 = (MS_U16)sExpInfo->stExpoValueVeryShort.u32FNx10;
    return pAeHandle->pAE_GetCurVeryShortExpo(pAeHandle, (MS_U16 *)&sExpInfo->stExpoValueVeryShort.u32FNx10,
                                              &sExpInfo->stExpoValueVeryShort.u32SensorGain,
                                              &sExpInfo->stExpoValueVeryShort.u32ISPGain,
                                              &sExpInfo->stExpoValueVeryShort.u32US);
}

MS_S32 DrvAlgo_IF_AE_SetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_SetStabilizerExParam(pAeHandle, (AE_STABILIZEREX_PARAM *)sStabilizerEx);
}

MS_S32 DrvAlgo_IF_AE_GetStabilizerEx(AeHandle hAe, MI_ISP_AE_StabilizerExType_t *sStabilizerEx)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetStabilizerExParam(pAeHandle, (AE_STABILIZEREX_PARAM *)sStabilizerEx);
}

MS_S32 DrvAlgo_IF_AE_SetHDRMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_SetHDRMLDynamicRatioParam(pAeHandle, (AE_HDR_DYNAMIC_RATIO_MI_PARAM *)sHDRDynamicRatio);
}

MS_S32 DrvAlgo_IF_AE_GetHDRMLDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetHDRMLDynamicRatioParam(pAeHandle, (AE_HDR_DYNAMIC_RATIO_MI_PARAM *)sHDRDynamicRatio);
}

MS_S32 DrvAlgo_IF_AE_SetHDRSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_SetHDRSMDynamicRatioParam(pAeHandle, (AE_HDR_DYNAMIC_RATIO_MI_PARAM *)sHDRDynamicRatio);
}

MS_S32 DrvAlgo_IF_AE_GetHDRSMDynamicRatio(AeHandle hAe, MI_ISP_AE_HdrDynamicRatioType_t *sHDRDynamicRatio)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetHDRSMDynamicRatioParam(pAeHandle, (AE_HDR_DYNAMIC_RATIO_MI_PARAM *)sHDRDynamicRatio);
}

MS_S32 DrvAlgo_IF_AE_SetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_SetExpoTableModeParam(pAeHandle, (AE_EXPO_TABLE_MDOE_TYPE_t *)sExpoTableMode);
}

MS_S32 DrvAlgo_IF_AE_GetExpoTableMode(AeHandle hAe, MI_ISP_AE_ExpoTableMode_t *sExpoTableMode)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetExpoTableModeParam(pAeHandle, (AE_EXPO_TABLE_MDOE_TYPE_t *)sExpoTableMode);
}

MS_S32 DrvAlgo_IF_AE_QueryHDRDynamicRatioInfo(AeHandle hAe, MI_ISP_AE_QueryHdrDynamicRatioInfoType_t *sHDRDynamicRatioInfo)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        return MI_ISP_IQ_ERR_NULL_POINTER;
    return pAeHandle->pAE_GetHDRDynamicRatioInfo(pAeHandle, (AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *)sHDRDynamicRatioInfo);
}

MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(DrvAlgo_IF_AE_SetEVComp, pAEHandle, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetExpMode, pAEHandle, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetManualExpo, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetState, pAEHandle, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(DrvAlgo_IF_AE_SetTarget, pAEHandle, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetConverge, pAEHandle, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetExposureLimit, pAEHandle, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPlainExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPlainShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetWinWgtType, pAEHandle, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetWinWgt, pAEHandle, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFlicker, pAEHandle, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFlickerEX, pAEHandle, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStrategy, pAEHandle, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStrategyEX, pAEHandle, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(DrvAlgo_IF_AE_SetRGBIRAE, pAEHandle, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(DrvAlgo_IF_AE_SetAEHDR, pAEHandle, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetManualExpoShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStabilizer, pAEHandle, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AE_SetDayNightDetection, pAEHandle, MI_ISP_AE_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetLumaWgt, pAEHandle, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStrategyExAdv, pAEHandle, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPowerLine, pAEHandle, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetAttr, pAWBHandle, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetAttrEx, pAWBHandle, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetCTMwb, pAWBHandle, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetDayNightDetection, pAWBHandle, MI_ISP_AWB_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetStabilizer, pAWBHandle, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetSpecialCase, pAWBHandle, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetStatisFilter, pAWBHandle, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetStatisNr, pAWBHandle, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_SetHWWin, MI_ISP_AF_HwWinType_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_SetHWFilterAttr, MI_ISP_AF_HwFilterAttrType_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_SetHWFilterSq, MI_ISP_AF_HwFilterSqType_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_SetHWYParam, MI_ISP_AF_HwYParamType_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_SetHWSource, MI_ISP_AF_HwSourceType_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_SetHWPreFilter, MI_ISP_AF_HwPrefilterType_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_SetHWYMap, MI_ISP_AF_HwYMapType_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_SetHWLdg, MI_ISP_AF_HwLdgType_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            AF_API_CALL(pAF_SetHWBNR, MI_ISP_AF_HwBnrType_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            AF_API_CALL(pAF_SetHWPeakMode, MI_ISP_AF_HwPeakModeType_t);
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
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CtCaliType_t);
            break;
        case ID_API_CALIBRATION_30_ApplyAWB:
            ret = DrvAlgo_IF_CALIv30_AWB_CaliApply(pAWBHandle, (void *)pData);
            break;
        case ID_API_ISP_AE_CONVERGE_SPEED_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetConvergeSpeedEX, pAEHandle, MI_ISP_AE_ConvSpeed_EX_t);
            break;
        case ID_API_ISP_AWB_FWST_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetFewStatisStrategy, pAWBHandle, MI_ISP_AWB_FwstStrategyParam_t);
            break;
        case ID_API_ISP_AWB_FD_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetFaceDetectInfo, pAWBHandle, MI_ISP_AWB_FdInfoType_t);
            break;
        case ID_API_ISP_AWB_FDAWB_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetFDAWBParam, pAWBHandle, MI_ISP_AWB_FdAwbParam_t);
            break;
        case ID_API_ISP_AWB_UPDATE_AIAWB_STATIS:
            ISP_API_CALL(DrvAlgo_IF_AWB_UpdateAIAwbStatis, pAWBHandle, MI_ISP_AWB_AIAwbStatisType_t);
            break;
        case ID_API_ISP_AWB_AIAWB_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetAIAwbAdj, pAWBHandle, MI_ISP_AWB_AIAwbAdjType_t);
            break;
        case ID_API_ISP_AWB_RUN_PERIOD:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetRunPeriod, pAWBHandle, MI_ISP_AWB_RunPeriodParam_t);
            break;
        case ID_API_ISP_AE_HDR_ML_DYNAMIC_RATIO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetHDRMLDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_HDR_SM_DYNAMIC_RATIO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetHDRSMDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_PLAIN_EXPO_TABLE_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetExpoTableMode, pAEHandle, MI_ISP_AE_ExpoTableMode_t);
            break;
        case ID_API_ISP_AE_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFastMode, pAEHandle, MI_ISP_AE_Bool_e);
            break;
        case ID_API_ISP_AE_PLAIN_VERY_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_SetPlainVeryShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_VERY_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_SetManualExpoVeryShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetStabilizerEx, pAEHandle, MI_ISP_AE_StabilizerExType_t);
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
        case ID_API_ISP_AE_FD_COR_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFDExInfo, pAEHandle, MI_ISP_AE_FDEXInfoType_t);
            break;
        case ID_API_ISP_AE_FD_EX_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFDExParam, pAEHandle, MI_ISP_AE_FDEXParamType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFaceDetectParam, pAEHandle, MI_ISP_AE_FDParamType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFaceDetectParam_EX, pAEHandle, MI_ISP_AE_FDParamEXType_t);
            break;
        case ID_API_ISP_AE_SetFD_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_SetFaceDetectInfo, pAEHandle, MI_ISP_AE_FDInfoType_t);
            break;
        case ID_API_ISP_AE_SCENE_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AE_SetSceneAdj, pAEHandle, MI_ISP_AE_SceneAdjType_t);
            break;
        case ID_API_ISP_AE_SCENE_INDEX:
            ISP_API_CALL(DrvAlgo_IF_AE_SetSceneIndex, pAEHandle, MI_ISP_AE_SceneIndType_t);
            break;
        case ID_API_ISP_AWB_SCENE_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetSceneAdj, pAWBHandle, MI_ISP_AWB_SceneAdjType_t);
            break;
        case ID_API_ISP_AWB_SCENE_INDEX:
            ISP_API_CALL(DrvAlgo_IF_AWB_SetSceneIndex, pAWBHandle, MI_ISP_AWB_SceneIndType_t);
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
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
            ISP_API_CALL(DrvAlgo_IF_AE_GetHistWghtY, pAEHandle, MI_ISP_AE_HistWeightYType_t);
            break;
        case ID_API_ISP_AE_QUERY_EXPOSURE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_QueryExposureInfo, pAEHandle, MI_ISP_AE_ExpoInfoType_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            ISP_API_CALL(DrvAlgo_IF_AE_GetEVComp, pAEHandle, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetExpMode, pAEHandle, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetManualExpo, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetState, pAEHandle, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            ISP_API_CALL(DrvAlgo_IF_AE_GetTarget, pAEHandle, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetConverge, pAEHandle, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetExposureLimit, pAEHandle, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPlainExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPlainShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetWinWgtType, pAEHandle, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetWinWgt, pAEHandle, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlicker, pAEHandle, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlickerEX, pAEHandle, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_QUERY_FLICKER_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFlickerInfo, pAEHandle, MI_ISP_AE_FlickerExInfoType_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategy, pAEHandle, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategyEX, pAEHandle, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategyEXInfo, pAEHandle, MI_ISP_AE_StrategyExInfoType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            ISP_API_CALL(DrvAlgo_IF_AE_GetRGBIRAE, pAEHandle, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            ISP_API_CALL(DrvAlgo_IF_AE_GetAEHDR, pAEHandle, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetManualExpoShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStabilizer, pAEHandle, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AE_GetDayNightDetection, pAEHandle, MI_ISP_AE_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetLumaWgt, pAEHandle, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetDayNightInfo, pAEHandle, MI_ISP_AE_DaynightInfoType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStrategyExAdv, pAEHandle, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPowerLine, pAEHandle, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AE_QUERY_POWERLINE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPowerLineInfo, pAEHandle, MI_ISP_AE_PowerLineInfoType_t);
            break;
        case ID_API_ISP_AE_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetVersionInfo, pAEHandle, MI_ISP_AE_VerInfoType_t);
            break;
        case ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_QueryInfo, pAWBHandle, MI_ISP_AWB_QueryInfoType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAttr, pAWBHandle, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAttrEx, pAWBHandle, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetMultiLSAttr, pAWBHandle, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCTMwb, pAWBHandle, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetDayNightDetection, pAWBHandle, MI_ISP_AWB_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AWB_QUERY_DAYNIGHT_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetDayNightInfo, pAWBHandle, MI_ISP_AWB_DaynightInfoType_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetStabilizer, pAWBHandle, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetSpecialCase, pAWBHandle, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_QuerySpecialCaseInfo, pAWBHandle, MI_ISP_AWB_SpecialCaseInfoType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetStatisFilter, pAWBHandle, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetStatisNr, pAWBHandle, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AWB_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetVersionInfo, pAWBHandle, MI_ISP_AWB_VerInfoType_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            AF_API_CALL(pAF_GetHWWin, MI_ISP_AF_HwWinType_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            AF_API_CALL(pAF_GetHWFilterAttr, MI_ISP_AF_HwFilterAttrType_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            AF_API_CALL(pAF_GetHWFilterSq, MI_ISP_AF_HwFilterSqType_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            AF_API_CALL(pAF_GetHWYParam, MI_ISP_AF_HwYParamType_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            AF_API_CALL(pAF_GetHWSource, MI_ISP_AF_HwSourceType_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            AF_API_CALL(pAF_GetHWPreFilter, MI_ISP_AF_HwPrefilterType_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            AF_API_CALL(pAF_GetHWYMap, MI_ISP_AF_HwYMapType_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            AF_API_CALL(pAF_GetHWLdg, MI_ISP_AF_HwLdgType_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            AF_API_CALL(pAF_GetHWBNR, MI_ISP_AF_HwBnrType_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            AF_API_CALL(pAF_GetHWPeakMode, MI_ISP_AF_HwPeakModeType_t);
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
        case ID_API_PLUGIN_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetGoldenLightArea, pAWBHandle, MI_ISP_AWB_CtCaliType_t);
            break;
        case ID_API_PLUGIN_CUR_WBCT:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCurLightArea, pAWBHandle, MI_ISP_AWB_CurCtCaliType_t);
            break;
        case ID_API_PLUGIN_AWBCTStats:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetCTStats, pAWBHandle, MI_ISP_AWB_CtStatisticsType_t);
            break;
        case ID_API_PLUGIN_AWBHWStats:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetHWStats, pAWBHandle, MI_ISP_AWB_HwStatisticsType_t);
            break;
        case ID_API_ISP_AF_VERSION_INFO:
            AF_API_CALL(pAF_GetVersionInfo, MI_ISP_AF_VerInfoType_t);
            break;
        case ID_API_ISP_AE_CONVERGE_SPEED_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetConvergeSpeedEX, pAEHandle, MI_ISP_AE_ConvSpeed_EX_t);
            break;
        case ID_API_ISP_AWB_FWST_STRATEGY:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetFewStatisStrategy, pAWBHandle, MI_ISP_AWB_FwstStrategyParam_t);
            break;
        case ID_API_ISP_AWB_FDAWB_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetFDAWBParam, pAWBHandle, MI_ISP_AWB_FdAwbParam_t);
            break;
        case ID_API_ISP_AWB_FDAWB_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetFDAWBInfo, pAWBHandle, MI_ISP_AWB_FdAwbInfoType_t);
            break;
        case ID_API_ISP_AWB_AIAWB_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAIAwbAdj, pAWBHandle, MI_ISP_AWB_AIAwbAdjType_t);
            break;
        case ID_API_ISP_AWB_QUERY_AIAWB_INFO:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetAIAwbInfo, pAWBHandle, MI_ISP_AWB_AIAwbInfoType_t);
            break;
        case ID_API_ISP_AWB_RUN_PERIOD:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetRunPeriod, pAWBHandle, MI_ISP_AWB_RunPeriodParam_t);
            break;
        case ID_API_ISP_AE_HDR_ML_DYNAMIC_RATIO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetHDRMLDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_HDR_SM_DYNAMIC_RATIO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetHDRSMDynamicRatio, pAEHandle, MI_ISP_AE_HdrDynamicRatioType_t);
            break;
        case ID_API_ISP_AE_PLAIN_EXPO_TABLE_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetExpoTableMode, pAEHandle, MI_ISP_AE_ExpoTableMode_t);
            break;
        case ID_API_ISP_AE_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFastMode, pAEHandle, MI_ISP_AE_Bool_e);
            break;
        case ID_API_ISP_AE_QUERY_HDR_DYNAMIC_RATIO_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_QueryHDRDynamicRatioInfo, pAEHandle, MI_ISP_AE_QueryHdrDynamicRatioInfoType_t);
            break;
        case ID_API_ISP_AE_PLAIN_VERY_SHORT_EXPO_TABLE:
            ISP_API_CALL(DrvAlgo_IF_AE_GetPlainVeryShortExpTbl, pAEHandle, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_VERY_SHORT:
            ISP_API_CALL(DrvAlgo_IF_AE_GetManualExpoVeryShort, pAEHandle, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STABILIZER_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetStabilizerEx, pAEHandle, MI_ISP_AE_StabilizerExType_t);
            break;
        case ID_API_ISP_AE_QUERY_VERY_SHORT_EXPO_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_QueryVeryShortExposureInfo, pAEHandle, MI_ISP_AE_VeryShortExpoInfoType_t);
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
        case ID_API_ISP_AE_FD_COR_EX_INFO:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFDExInfo, pAEHandle, MI_ISP_AE_FDEXInfoType_t);
            break;
        case ID_API_ISP_AE_FD_EX_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFDExParam, pAEHandle, MI_ISP_AE_FDEXParamType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFaceDetectParam, pAEHandle, MI_ISP_AE_FDParamType_t);
            break;
        case ID_API_ISP_AE_FD_PARAM_EX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetFaceDetectParam_EX, pAEHandle, MI_ISP_AE_FDParamEXType_t);
            break;
        case ID_API_ISP_AE_SCENE_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AE_GetSceneAdj, pAEHandle, MI_ISP_AE_SceneAdjType_t);
            break;
        case ID_API_ISP_AE_SCENE_INDEX:
            ISP_API_CALL(DrvAlgo_IF_AE_GetSceneIndex, pAEHandle, MI_ISP_AE_SceneIndType_t);
            break;
        case ID_API_ISP_AE_QUERY_SCENE_CURRENT_LEVEL:
            ISP_API_CALL(DrvAlgo_IF_AE_GetSceneCurLevelInfo, pAEHandle, MI_ISP_AE_SceneCurLevelType_t);
            break;
        case ID_API_ISP_AWB_SCENE_ADJ:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetSceneAdj, pAWBHandle, MI_ISP_AWB_SceneAdjType_t);
            break;
        case ID_API_ISP_AWB_SCENE_INDEX:
            ISP_API_CALL(DrvAlgo_IF_AWB_GetSceneIndex, pAWBHandle, MI_ISP_AWB_SceneIndType_t);
            break;
        default:
            ret = MI_ISP_IQ_ERR_API_NOT_FOUND;
            CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
            break;
    }

    return ret;
}
