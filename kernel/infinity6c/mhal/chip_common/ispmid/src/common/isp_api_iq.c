#include "cam_os_wrapper.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/drv/pub/mi_isp_ae_datatype.h"
#include "../../../ispalgo/drv/pub/mi_isp_awb_datatype.h"
#include "../../../ispalgo/drv/pub/mi_isp_af_datatype.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../../ispalgo/hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/mi_isp_iq.h"
#include "../../pub/libcamera_io.h"

#define ISP_API_IQ_FILE "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c"

#define MI_GETAPI(ApiId, Type) \
    MI_S32 s32Ret; \
    s32Ret = MS_CAM_IspApiGet(DevId, Channel, ApiId, sizeof(Type), data); \
    return s32Ret

#define MI_SETAPI(ApiId, Type) \
    MI_S32 s32Ret; \
    MI_U32 *pData = CamOsMemCalloc(1, sizeof(Type) + sizeof(MI_U32)); \
    pData[0] = sizeof(Type); \
    memcpy(&pData[1], data, sizeof(Type)); \
    s32Ret = MS_CAM_IspApiSet(DevId, Channel, ApiId, sizeof(Type), &pData[1]); \
    CamOsMemRelease(pData); \
    return s32Ret

#define MI_CALLAPI(Type, Func) \
    MI_S32 s32Ret; \
    Type *stParam = CamOsMemCalloc(1, sizeof(Type)); \
    memcpy(stParam, param_ary[0], sizeof(Type)); \
    s32Ret = Func(DevId, Channel, stParam); \
    CamOsMemRelease(stParam); \
    return s32Ret

#define MI_SETALL(Type, Func) \
    if (ApiLen == sizeof(Type)) \
    { \
        ret = Func(DevId, Channel, (Type *)pApiBuf); \
    } \
    else \
    { \
        ISPMID_DBG("[%s][%s] APIID:%d error param \n", ISP_API_IQ_FILE, __FUNCTION__, ApiId); \
    }

#define MI_GETALL(Type, Func) \
    *ApiLen = sizeof(Type); \
    ret = Func(DevId, Channel, (Type *)pApiBuf)

#define MI_RESETAPI(Type, Func) \
    { \
        Type *stParam = CamOsMemCalloc(1, sizeof(Type)); \
        memset(stParam, 0, sizeof(Type)); \
        s32Ret = Func(DevId, Channel, stParam); \
        CamOsMemRelease(stParam); \
    }

#define MI_SETCALI(ApiId) \
    { \
        MI_U32 *pData = CamOsMemCalloc(1, BIN_BUF_MAX_LEN + sizeof(MI_U32)); \
        pData[0] = BIN_BUF_MAX_LEN; \
        memcpy(&pData[1], bindata_buf, BIN_BUF_MAX_LEN); \
        s32Ret = MS_CAM_IspApiSet(DevId, Channel, ApiId, BIN_BUF_MAX_LEN, &pData[1]); \
        CamOsMemRelease(pData); \
    }

MI_U32 MI_ISP_IQ_ApiCrc32(MI_U8 *data, MI_U32 len);
MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data);
MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data);
MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamInitInfoType_t *data);
MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data);
MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data);
MI_S32 MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data);
MI_S32 MI_ISP_IQ_GetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data);
MI_S32 MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data);
MI_S32 MI_ISP_IQ_GetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data);
MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data);
MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data);
MI_S32 MI_ISP_IQ_SetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data);
MI_S32 MI_ISP_IQ_GetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data);
MI_S32 MI_ISP_IQ_SetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data);
MI_S32 MI_ISP_IQ_GetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data);
MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data);
MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data);
MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data);
MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data);
MI_S32 MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data);
MI_S32 MI_ISP_IQ_GetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data);
MI_S32 MI_ISP_IQ_SetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data);
MI_S32 MI_ISP_IQ_GetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data);
MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data);
MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data);
MI_S32 MI_ISP_IQ_SetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data);
MI_S32 MI_ISP_IQ_GetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data);
MI_S32 MI_ISP_IQ_SetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data);
MI_S32 MI_ISP_IQ_GetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data);
MI_S32 MI_ISP_IQ_SetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data);
MI_S32 MI_ISP_IQ_GetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data);
MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data);
MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data);
MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data);
MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data);
MI_S32 MI_ISP_IQ_SetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data);
MI_S32 MI_ISP_IQ_GetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data);
MI_S32 MI_ISP_IQ_SetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data);
MI_S32 MI_ISP_IQ_GetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data);
MI_S32 MI_ISP_IQ_SetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data);
MI_S32 MI_ISP_IQ_GetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data);
MI_S32 MI_ISP_IQ_SetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data);
MI_S32 MI_ISP_IQ_GetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data);
MI_S32 MI_ISP_IQ_SetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data);
MI_S32 MI_ISP_IQ_GetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data);
MI_S32 MI_ISP_IQ_SetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data);
MI_S32 MI_ISP_IQ_GetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data);
MI_S32 MI_ISP_IQ_SetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data);
MI_S32 MI_ISP_IQ_GetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data);
MI_S32 MI_ISP_IQ_SetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data);
MI_S32 MI_ISP_IQ_GetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data);
MI_S32 MI_ISP_IQ_SetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data);
MI_S32 MI_ISP_IQ_GetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data);
MI_S32 MI_ISP_IQ_SetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data);
MI_S32 MI_ISP_IQ_GetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data);
MI_S32 MI_ISP_IQ_SetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data);
MI_S32 MI_ISP_IQ_GetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data);
MI_S32 MI_ISP_IQ_SetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data);
MI_S32 MI_ISP_IQ_GetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data);
MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data);
MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data);
MI_S32 MI_ISP_IQ_SetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data);
MI_S32 MI_ISP_IQ_GetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data);
MI_S32 MI_ISP_IQ_SetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data);
MI_S32 MI_ISP_IQ_GetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data);
MI_S32 MI_ISP_IQ_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data);
MI_S32 MI_ISP_IQ_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data);
MI_S32 MI_ISP_IQ_SetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data);
MI_S32 MI_ISP_IQ_GetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data);
MI_S32 MI_ISP_IQ_SetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data);
MI_S32 MI_ISP_IQ_GetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data);
MI_S32 MI_ISP_IQ_SetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data);
MI_S32 MI_ISP_IQ_GetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data);
MI_S32 MI_ISP_IQ_SetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data);
MI_S32 MI_ISP_IQ_GetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data);
MI_S32 MI_ISP_IQ_SetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data);
MI_S32 MI_ISP_IQ_GetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data);
MI_S32 MI_ISP_IQ_SetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data);
MI_S32 MI_ISP_IQ_GetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data);
MI_S32 MI_ISP_IQ_SetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data);
MI_S32 MI_ISP_IQ_GetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data);
MI_S32 MI_ISP_IQ_SetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data);
MI_S32 MI_ISP_IQ_GetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data);
MI_S32 MI_ISP_IQ_SetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data);
MI_S32 MI_ISP_IQ_GetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data);
MI_S32 MI_ISP_IQ_SetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data);
MI_S32 MI_ISP_IQ_GetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data);
MI_S32 MI_ISP_IQ_SetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data);
MI_S32 MI_ISP_IQ_GetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data);
MI_S32 MI_ISP_IQ_SetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data);
MI_S32 MI_ISP_IQ_GetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data);
MI_S32 MI_ISP_IQ_SetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data);
MI_S32 MI_ISP_IQ_GetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data);
MI_S32 MI_ISP_IQ_SetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data);
MI_S32 MI_ISP_IQ_GetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data);
MI_S32 MI_ISP_IQ_GetIqInd(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Index_e *data);
MI_S32 MI_ISP_IQ_SetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data);
MI_S32 MI_ISP_IQ_GetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data);
MI_S32 MI_ISP_IQ_QueryCcmInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CcmInfoType_t *data);
MI_S32 MI_ISP_IQ_SetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data);
MI_S32 MI_ISP_IQ_GetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data);
MI_S32 MI_ISP_IQ_SetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data);
MI_S32 MI_ISP_IQ_GetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data);
MI_S32 MI_ISP_IQ_SetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data);
MI_S32 MI_ISP_IQ_GetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data);
MI_S32 MI_ISP_IQ_SetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data);
MI_S32 MI_ISP_IQ_GetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data);
MI_S32 MI_ISP_IQ_GetTempInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempInfoType_t *data);
MI_S32 MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data);
MI_S32 MI_ISP_IQ_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data);
MI_S32 MI_ISP_IQ_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightInfoType_t *data);
MI_S32 MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data);
MI_S32 MI_ISP_IQ_GetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data);
MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HistWeightYType_t *data);
MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoInfoType_t *data);
MI_S32 MI_ISP_AE_SetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data);
MI_S32 MI_ISP_AE_GetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data);
MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data);
MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data);
MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data);
MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data);
MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data);
MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data);
MI_S32 MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data);
MI_S32 MI_ISP_AE_GetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data);
MI_S32 MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data);
MI_S32 MI_ISP_AE_GetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data);
MI_S32 MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data);
MI_S32 MI_ISP_AE_GetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data);
MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data);
MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data);
MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data);
MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data);
MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data);
MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data);
MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data);
MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data);
MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data);
MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data);
MI_S32 MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data);
MI_S32 MI_ISP_AE_GetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data);
MI_S32 MI_ISP_AE_SetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data);
MI_S32 MI_ISP_AE_GetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data);
MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExInfoType_t *data);
MI_S32 MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data);
MI_S32 MI_ISP_AE_GetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data);
MI_S32 MI_ISP_AE_SetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data);
MI_S32 MI_ISP_AE_GetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data);
MI_S32 MI_ISP_AE_SetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data);
MI_S32 MI_ISP_AE_GetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data);
MI_S32 MI_ISP_AE_QueryStrategyExInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExInfoType_t *data);
MI_S32 MI_ISP_AE_SetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data);
MI_S32 MI_ISP_AE_GetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data);
MI_S32 MI_ISP_AE_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data);
MI_S32 MI_ISP_AE_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data);
MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data);
MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data);
MI_S32 MI_ISP_AE_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data);
MI_S32 MI_ISP_AE_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data);
MI_S32 MI_ISP_AE_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightInfoType_t *data);
MI_S32 MI_ISP_AE_SetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data);
MI_S32 MI_ISP_AE_GetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data);
MI_S32 MI_ISP_AE_QueryPowerLineInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineInfoType_t *data);
MI_S32 MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data);
MI_S32 MI_ISP_AE_GetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data);
MI_S32 MI_ISP_AE_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_VerInfoType_t *data);
MI_S32 MI_ISP_AE_SetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data);
MI_S32 MI_ISP_AE_GetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data);
MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_QueryInfoType_t *data);
MI_S32 MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data);
MI_S32 MI_ISP_AWB_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data);
MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data);
MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data);
MI_S32 MI_ISP_AWB_SetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data);
MI_S32 MI_ISP_AWB_GetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data);
MI_S32 MI_ISP_AWB_SetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data);
MI_S32 MI_ISP_AWB_GetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data);
MI_S32 MI_ISP_AWB_SetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data);
MI_S32 MI_ISP_AWB_GetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data);
MI_S32 MI_ISP_AWB_GetCurCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CurCtCaliType_t *data);
MI_S32 MI_ISP_AWB_GetCtStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtStatisticsType_t *data);
MI_S32 MI_ISP_AWB_SetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data);
MI_S32 MI_ISP_AWB_GetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data);
MI_S32 MI_ISP_AWB_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data);
MI_S32 MI_ISP_AWB_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data);
MI_S32 MI_ISP_AWB_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightInfoType_t *data);
MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data);
MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data);
MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data);
MI_S32 MI_ISP_AWB_SetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data);
MI_S32 MI_ISP_AWB_GetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data);
MI_S32 MI_ISP_AWB_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_VerInfoType_t *data);
MI_S32 MI_ISP_AWB_SetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data);
MI_S32 MI_ISP_AWB_GetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data);
MI_S32 MI_ISP_AWB_SetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data);
MI_S32 MI_ISP_AWB_GetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data);
MI_S32 MI_ISP_AWB_SetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data);
MI_S32 MI_ISP_AWB_GetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data);
MI_S32 MI_ISP_AWB_QueryProAttrInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ProAttrInfoType_t *data);
MI_S32 MI_ISP_AF_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_QueryInfoType_t *data);
MI_S32 MI_ISP_AF_SetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data);
MI_S32 MI_ISP_AF_GetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data);
MI_S32 MI_ISP_AF_SetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data);
MI_S32 MI_ISP_AF_GetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data);
MI_S32 MI_ISP_AF_SetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data);
MI_S32 MI_ISP_AF_GetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data);
MI_S32 MI_ISP_AF_SetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data);
MI_S32 MI_ISP_AF_GetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data);
MI_S32 MI_ISP_AF_SetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data);
MI_S32 MI_ISP_AF_GetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data);
MI_S32 MI_ISP_AF_SetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data);
MI_S32 MI_ISP_AF_GetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data);
MI_S32 MI_ISP_AF_SetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data);
MI_S32 MI_ISP_AF_GetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data);
MI_S32 MI_ISP_AF_SetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data);
MI_S32 MI_ISP_AF_GetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data);
MI_S32 MI_ISP_AF_SetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data);
MI_S32 MI_ISP_AF_GetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data);
MI_S32 MI_ISP_AF_SetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data);
MI_S32 MI_ISP_AF_GetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data);
MI_S32 MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data);
MI_S32 MI_ISP_AF_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data);
MI_S32 MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data);
MI_S32 MI_ISP_AF_GetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data);
MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data);
MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data);
MI_S32 MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data);
MI_S32 MI_ISP_AF_GetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data);
MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data);
MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data);
MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data);
MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data);
MI_S32 MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data);
MI_S32 MI_ISP_AF_GetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data);
MI_S32 MI_ISP_AF_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_VerInfoType_t *data);
MI_S32 MI_ISP_IQ_SetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf);
MI_S32 MI_ISP_IQ_GetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf);
MI_S32 MI_ISP_AE_SetEvCompCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetExpoModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetManualExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetManualShortExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetStateCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetTargetCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetConvergeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetExposureLimitCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetPlainLongExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetPlainShortExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetWinWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetFlickerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetFlickerExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetRgbirAeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetAeHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetStrategyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetStrategyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetStrategyExAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetPowerLineCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetLumaWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AE_SetIrisAECall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetAttrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetMultiLsAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetCtCaliAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetCtMwbAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetSpecialCaseCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetStatisFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetStatisNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetIncludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AWB_SetExcludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwWinCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwFilterAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwFilterSqCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwBnrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwYParamCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwSourceCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwPreFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwYMapCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwLdgCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetHwPeakModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetMotorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetAccWeightCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetOneShotCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetSceneChangeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetSearchStartCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_AF_SetSearchCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetFpnCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetFpnCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDynamicDpCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDynamicDpClusterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetCrossTalkCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetFalseColorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetObcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetObcP1Call(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNrDeSpikeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNrChromaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNr3dCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetRgbMatrixCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetHsvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetRgbGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetAdaptiveGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetBrightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetLightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetContrastCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetColorToGrayCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetSharpnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetSaturationCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetPfcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetYuvGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetWdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetWdrLtmCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetAlscRelCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetWdrNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetWdrCurveFullCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetColorTransCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetColorTransEXCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetRgbirCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetLscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetLscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetAlscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetAlscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDarkShadingCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDefogCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDeMosaicCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetR2YCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNrLumaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNrChromaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNrChromaPreCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetPfcExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetHdrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetShpExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetNr3dExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDummyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDummyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetTempCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetROICall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetVersionInfoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetDayNightDetectionCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 MI_ISP_IQ_SetALSCADJCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
inline void MI_ISP_IQ_ApiDumpParam(MI_ISP_IQ_ApiParam_t param);
MI_S32 MI_ISP_IQ_ApiExecuteCmd(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf);
MI_S32 MI_ISP_IQ_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key);
MI_S32 MI_ISP_IQ_ApiReset(MI_U32 DevId, MI_U32 Channel, MI_U16 APIID);
MI_S32 MI_ISP_IQ_ApiDisableAll(MI_U32 DevId, MI_U32 Channel);
MI_S32 MI_ISP_IQ_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_IQ_CaliItem_e eCaliItem);

MI_U32 MI_ISP_IQ_ApiCrc32(MI_U8 *data, MI_U32 len)
{
    MI_U32 i;
    MI_U32 crc = 0xFFFFFFFF;

    for (i = 0; i < len; i++)
    {
        crc -= data[i];
    }

    return ~crc;
}

MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data)
{
    MI_GETAPI(0x1001, MI_ISP_IQ_VersionInfoType_t);
}

MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data)
{
    MI_SETAPI(0x1001, MI_ISP_IQ_VersionInfoType_t);
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamInitInfoType_t *data)
{
    MI_GETAPI(0x1002, MI_ISP_IQ_ParamInitInfoType_t);
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data)
{
    MI_SETAPI(0x1004, MI_ISP_IQ_ColorToGrayType_t);
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data)
{
    MI_GETAPI(0x1004, MI_ISP_IQ_ColorToGrayType_t);
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data)
{
    MI_SETAPI(0x1005, MI_ISP_IQ_ContrastType_t);
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data)
{
    MI_GETAPI(0x1005, MI_ISP_IQ_ContrastType_t);
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data)
{
    MI_SETAPI(0x1007, MI_ISP_IQ_LightnessType_t);
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data)
{
    MI_GETAPI(0x1007, MI_ISP_IQ_LightnessType_t);
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data)
{
    MI_SETAPI(0x1006, MI_ISP_IQ_BrightnessType_t);
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data)
{
    MI_GETAPI(0x1006, MI_ISP_IQ_BrightnessType_t);
}

MI_S32 MI_ISP_IQ_SetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data)
{
    MI_SETAPI(0x1008, MI_ISP_IQ_RgbGammaType_t);
}

MI_S32 MI_ISP_IQ_GetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data)
{
    MI_GETAPI(0x1008, MI_ISP_IQ_RgbGammaType_t);
}

MI_S32 MI_ISP_IQ_SetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data)
{
    MI_SETAPI(0x1009, MI_ISP_IQ_YuvGammaType_t);
}

MI_S32 MI_ISP_IQ_GetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data)
{
    MI_GETAPI(0x1009, MI_ISP_IQ_YuvGammaType_t);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data)
{
    MI_SETAPI(0x1036, MI_ISP_IQ_AdaptiveGammaType_t);
}

MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data)
{
    MI_GETAPI(0x1036, MI_ISP_IQ_AdaptiveGammaType_t);
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data)
{
    MI_SETAPI(0x100a, MI_ISP_IQ_SaturationType_t);
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data)
{
    MI_GETAPI(0x100a, MI_ISP_IQ_SaturationType_t);
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data)
{
    MI_SETAPI(0x100b, MI_ISP_IQ_DefogType_t);
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data)
{
    MI_GETAPI(0x100b, MI_ISP_IQ_DefogType_t);
}

MI_S32 MI_ISP_IQ_SetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data)
{
    MI_SETAPI(0x100c, MI_ISP_IQ_RgbMatrixType_t);
}

MI_S32 MI_ISP_IQ_GetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data)
{
    MI_GETAPI(0x100c, MI_ISP_IQ_RgbMatrixType_t);
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data)
{
    MI_SETAPI(0x100d, MI_ISP_IQ_FalseColorType_t);
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data)
{
    MI_GETAPI(0x100d, MI_ISP_IQ_FalseColorType_t);
}

MI_S32 MI_ISP_IQ_SetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data)
{
    MI_SETAPI(0x100e, MI_ISP_IQ_Nr3dType_t);
}

MI_S32 MI_ISP_IQ_GetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data)
{
    MI_GETAPI(0x100e, MI_ISP_IQ_Nr3dType_t);
}

MI_S32 MI_ISP_IQ_SetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data)
{
    MI_SETAPI(0x100f, MI_ISP_IQ_NrDespikeType_t);
}

MI_S32 MI_ISP_IQ_GetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data)
{
    MI_GETAPI(0x100f, MI_ISP_IQ_NrDespikeType_t);
}

MI_S32 MI_ISP_IQ_SetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data)
{
    MI_SETAPI(0x1011, MI_ISP_IQ_NrChromaType_t);
}

MI_S32 MI_ISP_IQ_GetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data)
{
    MI_GETAPI(0x1011, MI_ISP_IQ_NrChromaType_t);
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data)
{
    MI_SETAPI(0x1012, MI_ISP_IQ_SharpnessType_t);
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data)
{
    MI_GETAPI(0x1012, MI_ISP_IQ_SharpnessType_t);
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data)
{
    MI_SETAPI(0x1013, MI_ISP_IQ_CrosstalkType_t);
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data)
{
    MI_GETAPI(0x1013, MI_ISP_IQ_CrosstalkType_t);
}

MI_S32 MI_ISP_IQ_SetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_SETAPI(0x1014, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_GetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_GETAPI(0x1014, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_SetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_SETAPI(0x1015, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_GetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_GETAPI(0x1015, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_SetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data)
{
    MI_SETAPI(0x1016, MI_ISP_IQ_WdrType_t);
}

MI_S32 MI_ISP_IQ_GetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data)
{
    MI_GETAPI(0x1016, MI_ISP_IQ_WdrType_t);
}

MI_S32 MI_ISP_IQ_SetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data)
{
    MI_SETAPI(0x1041, MI_ISP_IQ_WdrLtmType_t);
}

MI_S32 MI_ISP_IQ_GetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data)
{
    MI_GETAPI(0x1041, MI_ISP_IQ_WdrLtmType_t);
}

MI_S32 MI_ISP_IQ_SetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data)
{
    MI_SETAPI(0x103e, MI_ISP_IQ_WdrNrType_t);
}

MI_S32 MI_ISP_IQ_GetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data)
{
    MI_GETAPI(0x103e, MI_ISP_IQ_WdrNrType_t);
}

MI_S32 MI_ISP_IQ_SetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data)
{
    MI_SETAPI(0x1035, MI_ISP_IQ_WdrCurveFullType_t);
}

MI_S32 MI_ISP_IQ_GetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data)
{
    MI_GETAPI(0x1035, MI_ISP_IQ_WdrCurveFullType_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data)
{
    MI_SETAPI(0x1017, MI_ISP_IQ_DynamicDpType_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data)
{
    MI_GETAPI(0x1017, MI_ISP_IQ_DynamicDpType_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data)
{
    MI_SETAPI(0x102b, MI_ISP_IQ_DynamicDpClusterType_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data)
{
    MI_GETAPI(0x102b, MI_ISP_IQ_DynamicDpClusterType_t);
}

MI_S32 MI_ISP_IQ_SetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data)
{
    MI_SETAPI(0x1018, MI_ISP_IQ_HsvType_t);
}

MI_S32 MI_ISP_IQ_GetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data)
{
    MI_GETAPI(0x1018, MI_ISP_IQ_HsvType_t);
}

MI_S32 MI_ISP_IQ_SetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data)
{
    MI_SETAPI(0x1019, MI_ISP_IQ_RgbirType_t);
}

MI_S32 MI_ISP_IQ_GetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data)
{
    MI_GETAPI(0x1019, MI_ISP_IQ_RgbirType_t);
}

MI_S32 MI_ISP_IQ_SetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data)
{
    MI_SETAPI(0x101a, MI_ISP_IQ_FpnType_t);
}

MI_S32 MI_ISP_IQ_GetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data)
{
    MI_GETAPI(0x101a, MI_ISP_IQ_FpnType_t);
}

MI_S32 MI_ISP_IQ_SetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data)
{
    MI_SETAPI(0x1043, MI_ISP_IQ_FpnCtrlType_t);
}

MI_S32 MI_ISP_IQ_GetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data)
{
    MI_GETAPI(0x1043, MI_ISP_IQ_FpnCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data)
{
    MI_SETAPI(0x101b, MI_ISP_IQ_PfcType_t);
}

MI_S32 MI_ISP_IQ_GetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data)
{
    MI_GETAPI(0x101b, MI_ISP_IQ_PfcType_t);
}

MI_S32 MI_ISP_IQ_SetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data)
{
    MI_SETAPI(0x101c, MI_ISP_IQ_DemosaicType_t);
}

MI_S32 MI_ISP_IQ_GetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data)
{
    MI_GETAPI(0x101c, MI_ISP_IQ_DemosaicType_t);
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data)
{
    MI_SETAPI(0x1027, MI_ISP_IQ_R2YType_t);
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data)
{
    MI_GETAPI(0x1027, MI_ISP_IQ_R2YType_t);
}

MI_S32 MI_ISP_IQ_SetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data)
{
    MI_SETAPI(0x101d, MI_ISP_IQ_ColorTransType_t);
}

MI_S32 MI_ISP_IQ_GetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data)
{
    MI_GETAPI(0x101d, MI_ISP_IQ_ColorTransType_t);
}

MI_S32 MI_ISP_IQ_SetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data)
{
    MI_SETAPI(0x1042, MI_ISP_IQ_CTExType_t);
}

MI_S32 MI_ISP_IQ_GetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data)
{
    MI_GETAPI(0x1042, MI_ISP_IQ_CTExType_t);
}

MI_S32 MI_ISP_IQ_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data)
{
    MI_SETAPI(0x101e, MI_ISP_IQ_HdrType_t);
}

MI_S32 MI_ISP_IQ_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data)
{
    MI_GETAPI(0x101e, MI_ISP_IQ_HdrType_t);
}

MI_S32 MI_ISP_IQ_SetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data)
{
    MI_SETAPI(0x1021, MI_ISP_IQ_LscType_t);
}

MI_S32 MI_ISP_IQ_GetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data)
{
    MI_GETAPI(0x1021, MI_ISP_IQ_LscType_t);
}

MI_S32 MI_ISP_IQ_SetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data)
{
    MI_SETAPI(0x1029, MI_ISP_IQ_LscCtrlType_t);
}

MI_S32 MI_ISP_IQ_GetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data)
{
    MI_GETAPI(0x1029, MI_ISP_IQ_LscCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data)
{
    MI_SETAPI(0x1028, MI_ISP_IQ_AlscType_t);
}

MI_S32 MI_ISP_IQ_GetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data)
{
    MI_GETAPI(0x1028, MI_ISP_IQ_AlscType_t);
}

MI_S32 MI_ISP_IQ_SetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data)
{
    MI_SETAPI(0x102a, MI_ISP_IQ_AlscCtrlType_t);
}

MI_S32 MI_ISP_IQ_GetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data)
{
    MI_GETAPI(0x102a, MI_ISP_IQ_AlscCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data)
{
    MI_SETAPI(0x1044, MI_ISP_IQ_AlscRelType_t);
}

MI_S32 MI_ISP_IQ_GetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data)
{
    MI_GETAPI(0x1044, MI_ISP_IQ_AlscRelType_t);
}

MI_S32 MI_ISP_IQ_SetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data)
{
    MI_SETAPI(0x1040, MI_ISP_IQ_DarkShadingType_t);
}

MI_S32 MI_ISP_IQ_GetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data)
{
    MI_GETAPI(0x1040, MI_ISP_IQ_DarkShadingType_t);
}

MI_S32 MI_ISP_IQ_SetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data)
{
    MI_SETAPI(0x102d, MI_ISP_IQ_NrLumaAdvType_t);
}

MI_S32 MI_ISP_IQ_GetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data)
{
    MI_GETAPI(0x102d, MI_ISP_IQ_NrLumaAdvType_t);
}

MI_S32 MI_ISP_IQ_SetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data)
{
    MI_SETAPI(0x102e, MI_ISP_IQ_NrChromaAdvType_t);
}

MI_S32 MI_ISP_IQ_GetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data)
{
    MI_GETAPI(0x102e, MI_ISP_IQ_NrChromaAdvType_t);
}

MI_S32 MI_ISP_IQ_SetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data)
{
    MI_SETAPI(0x1037, MI_ISP_IQ_NrChromaPreType_t);
}

MI_S32 MI_ISP_IQ_GetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data)
{
    MI_GETAPI(0x1037, MI_ISP_IQ_NrChromaPreType_t);
}

MI_S32 MI_ISP_IQ_SetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data)
{
    MI_SETAPI(0x102f, MI_ISP_IQ_PfcExType_t);
}

MI_S32 MI_ISP_IQ_GetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data)
{
    MI_GETAPI(0x102f, MI_ISP_IQ_PfcExType_t);
}

MI_S32 MI_ISP_IQ_SetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data)
{
    MI_SETAPI(0x1030, MI_ISP_IQ_HdrExType_t);
}

MI_S32 MI_ISP_IQ_GetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data)
{
    MI_GETAPI(0x1030, MI_ISP_IQ_HdrExType_t);
}

MI_S32 MI_ISP_IQ_SetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data)
{
    MI_SETAPI(0x1031, MI_ISP_IQ_SharpnessExType_t);
}

MI_S32 MI_ISP_IQ_GetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data)
{
    MI_GETAPI(0x1031, MI_ISP_IQ_SharpnessExType_t);
}

MI_S32 MI_ISP_IQ_SetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data)
{
    MI_SETAPI(0x1032, MI_ISP_IQ_Nr3dExType_t);
}

MI_S32 MI_ISP_IQ_GetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data)
{
    MI_GETAPI(0x1032, MI_ISP_IQ_Nr3dExType_t);
}

MI_S32 MI_ISP_IQ_SetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data)
{
    MI_SETAPI(0x1022, MI_ISP_IQ_ParamMode_e);
}

MI_S32 MI_ISP_IQ_GetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data)
{
    MI_GETAPI(0x1022, MI_ISP_IQ_ParamMode_e);
}

MI_S32 MI_ISP_IQ_GetIqInd(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Index_e *data)
{
    MI_GETAPI(0x2802, MI_ISP_IQ_Index_e);
}

MI_S32 MI_ISP_IQ_SetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data)
{
    MI_SETAPI(0x2803, MI_ISP_IQ_ApiBypassType_t);
}

MI_S32 MI_ISP_IQ_GetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data)
{
    MI_GETAPI(0x2803, MI_ISP_IQ_ApiBypassType_t);
}

MI_S32 MI_ISP_IQ_QueryCcmInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CcmInfoType_t *data)
{
    MI_GETAPI(0x102c, MI_ISP_IQ_CcmInfoType_t);
}

MI_S32 MI_ISP_IQ_SetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data)
{
    MI_SETAPI(0x1033, MI_ISP_IQ_DummyType_t);
}

MI_S32 MI_ISP_IQ_GetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data)
{
    MI_GETAPI(0x1033, MI_ISP_IQ_DummyType_t);
}

MI_S32 MI_ISP_IQ_SetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data)
{
    MI_SETAPI(0x1034, MI_ISP_IQ_DummyExType_t);
}

MI_S32 MI_ISP_IQ_GetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data)
{
    MI_GETAPI(0x1034, MI_ISP_IQ_DummyExType_t);
}

MI_S32 MI_ISP_IQ_SetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data)
{
    MI_SETAPI(0x1038, MI_ISP_IQ_TempType_t);
}

MI_S32 MI_ISP_IQ_GetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data)
{
    MI_GETAPI(0x1038, MI_ISP_IQ_TempType_t);
}

MI_S32 MI_ISP_IQ_SetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data)
{
    MI_SETAPI(0x1063, MI_ISP_IQ_ROIType_t);
}

MI_S32 MI_ISP_IQ_GetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data)
{
    MI_GETAPI(0x1063, MI_ISP_IQ_ROIType_t);
}

MI_S32 MI_ISP_IQ_GetTempInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempInfoType_t *data)
{
    MI_GETAPI(0x1039, MI_ISP_IQ_TempInfoType_t);
}

MI_S32 MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data)
{
    MI_S32 s32Ret;
    MI_S32 s32Ret2;

    s32Ret = MI_ISP_AE_SetDayNightDetection(DevId, Channel, (MI_ISP_AE_DaynightDetectionType_t *)data);
    s32Ret2 = MI_ISP_AWB_SetDayNightDetection(DevId, Channel, (MI_ISP_AWB_DaynightDetectionType_t *)data);

    return s32Ret != MI_SUCCESS ? s32Ret : s32Ret2;
}

MI_S32 MI_ISP_IQ_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data)
{
    MI_GETAPI(0x1807, MI_ISP_IQ_DaynightDetectionType_t);
}

MI_S32 MI_ISP_IQ_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightInfoType_t *data)
{
    MI_S32 s32Ret;
    MI_S32 s32Ret2;

    s32Ret = MI_ISP_AE_QueryDayNightInfo(DevId, Channel, (MI_ISP_AE_DaynightInfoType_t *)data);
    s32Ret2 = MI_ISP_AWB_QueryDayNightInfo(DevId, Channel, (MI_ISP_AWB_DaynightInfoType_t *)data);

    return s32Ret != MI_SUCCESS ? s32Ret : s32Ret2;
}

MI_S32 MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_SETAPI(0x1045, MI_ISP_IQ_ALSC_ADJ_t);
}

MI_S32 MI_ISP_IQ_GetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_GETAPI(0x1045, MI_ISP_IQ_ALSC_ADJ_t);
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HistWeightYType_t *data)
{
    MI_GETAPI(0x1401, MI_ISP_AE_HistWeightYType_t);
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoInfoType_t *data)
{
    MI_GETAPI(0x1402, MI_ISP_AE_ExpoInfoType_t);
}

MI_S32 MI_ISP_AE_SetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data)
{
    MI_SETAPI(0x1403, MI_ISP_AE_EvCompType_t);
}

MI_S32 MI_ISP_AE_GetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data)
{
    MI_GETAPI(0x1403, MI_ISP_AE_EvCompType_t);
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data)
{
    MI_SETAPI(0x1404, MI_ISP_AE_ModeType_e);
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data)
{
    MI_GETAPI(0x1404, MI_ISP_AE_ModeType_e);
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_SETAPI(0x1405, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_GETAPI(0x1405, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_SETAPI(0x1412, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_GETAPI(0x1412, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data)
{
    MI_SETAPI(0x1406, MI_ISP_AE_SmStateType_e);
}

MI_S32 MI_ISP_AE_GetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data)
{
    MI_GETAPI(0x1406, MI_ISP_AE_SmStateType_e);
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data)
{
    MI_SETAPI(0x1407, MI_ISP_AE_IntpLutType_t);
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data)
{
    MI_GETAPI(0x1407, MI_ISP_AE_IntpLutType_t);
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data)
{
    MI_SETAPI(0x1408, MI_ISP_AE_ConvConditonType_t);
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data)
{
    MI_GETAPI(0x1408, MI_ISP_AE_ConvConditonType_t);
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data)
{
    MI_SETAPI(0x1409, MI_ISP_AE_ExpoLimitType_t);
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data)
{
    MI_GETAPI(0x1409, MI_ISP_AE_ExpoLimitType_t);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_SETAPI(0x140a, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_GETAPI(0x140a, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_SETAPI(0x140b, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_GETAPI(0x140b, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    MI_SETAPI(0x140c, MI_ISP_AE_WinWeightModeType_e);
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    MI_GETAPI(0x140c, MI_ISP_AE_WinWeightModeType_e);
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data)
{
    MI_SETAPI(0x140d, MI_ISP_AE_WinWeightType_t);
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data)
{
    MI_GETAPI(0x140d, MI_ISP_AE_WinWeightType_t);
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data)
{
    MI_SETAPI(0x140e, MI_ISP_AE_FlickerType_e);
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data)
{
    MI_GETAPI(0x140e, MI_ISP_AE_FlickerType_e);
}

MI_S32 MI_ISP_AE_SetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data)
{
    MI_SETAPI(0x1413, MI_ISP_AE_FlickerExType_t);
}

MI_S32 MI_ISP_AE_GetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data)
{
    MI_GETAPI(0x1413, MI_ISP_AE_FlickerExType_t);
}

MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExInfoType_t *data)
{
    MI_GETAPI(0x1414, MI_ISP_AE_FlickerExInfoType_t);
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data)
{
    MI_SETAPI(0x140f, MI_ISP_AE_StrategyType_t);
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data)
{
    MI_GETAPI(0x140f, MI_ISP_AE_StrategyType_t);
}

MI_S32 MI_ISP_AE_SetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data)
{
    MI_SETAPI(0x1416, MI_ISP_AE_StrategyExType_t);
}

MI_S32 MI_ISP_AE_GetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data)
{
    MI_GETAPI(0x1416, MI_ISP_AE_StrategyExType_t);
}

MI_S32 MI_ISP_AE_SetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data)
{
    MI_SETAPI(0x141a, MI_ISP_AE_StrategyExAdvType_t);
}

MI_S32 MI_ISP_AE_GetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data)
{
    MI_GETAPI(0x141a, MI_ISP_AE_StrategyExAdvType_t);
}

MI_S32 MI_ISP_AE_QueryStrategyExInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExInfoType_t *data)
{
    MI_GETAPI(0x1417, MI_ISP_AE_StrategyExInfoType_t);
}

MI_S32 MI_ISP_AE_SetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data)
{
    MI_SETAPI(0x1410, MI_ISP_AE_RgbirAeType_t);
}

MI_S32 MI_ISP_AE_GetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data)
{
    MI_GETAPI(0x1410, MI_ISP_AE_RgbirAeType_t);
}

MI_S32 MI_ISP_AE_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data)
{
    MI_SETAPI(0x1411, MI_ISP_AE_HdrType_t);
}

MI_S32 MI_ISP_AE_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data)
{
    MI_GETAPI(0x1411, MI_ISP_AE_HdrType_t);
}

MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data)
{
    MI_SETAPI(0x1415, MI_ISP_AE_StabilizerType_t);
}

MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data)
{
    MI_GETAPI(0x1415, MI_ISP_AE_StabilizerType_t);
}

MI_S32 MI_ISP_AE_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data)
{
    MI_SETAPI(0x1418, MI_ISP_AE_DaynightDetectionType_t);
}

MI_S32 MI_ISP_AE_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data)
{
    MI_GETAPI(0x1418, MI_ISP_AE_DaynightDetectionType_t);
}

MI_S32 MI_ISP_AE_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightInfoType_t *data)
{
    MI_GETAPI(0x1419, MI_ISP_AE_DaynightInfoType_t);
}

MI_S32 MI_ISP_AE_SetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data)
{
    MI_SETAPI(0x141e, MI_ISP_AE_PowerLineType_t);
}

MI_S32 MI_ISP_AE_GetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data)
{
    MI_GETAPI(0x141e, MI_ISP_AE_PowerLineType_t);
}

MI_S32 MI_ISP_AE_QueryPowerLineInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineInfoType_t *data)
{
    MI_GETAPI(0x141f, MI_ISP_AE_PowerLineInfoType_t);
}

MI_S32 MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data)
{
    MI_SETAPI(0x141d, MI_ISP_AE_LumaWgtType_t);
}

MI_S32 MI_ISP_AE_GetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data)
{
    MI_GETAPI(0x141d, MI_ISP_AE_LumaWgtType_t);
}

MI_S32 MI_ISP_AE_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_VerInfoType_t *data)
{
    MI_GETAPI(0x1463, MI_ISP_AE_VerInfoType_t);
}

MI_S32 MI_ISP_AE_SetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data)
{
    MI_SETAPI(0x1428, MI_ISP_AE_IrisAEType_t);
}

MI_S32 MI_ISP_AE_GetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data)
{
    MI_GETAPI(0x1428, MI_ISP_AE_IrisAEType_t);
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_QueryInfoType_t *data)
{
    MI_GETAPI(0x1801, MI_ISP_AWB_QueryInfoType_t);
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data)
{
    MI_SETAPI(0x1802, MI_ISP_AWB_AttrType_t);
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data)
{
    MI_GETAPI(0x1802, MI_ISP_AWB_AttrType_t);
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data)
{
    MI_SETAPI(0x1803, MI_ISP_AWB_AttrExType_t);
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data)
{
    MI_GETAPI(0x1803, MI_ISP_AWB_AttrExType_t);
}

MI_S32 MI_ISP_AWB_SetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data)
{
    MI_SETAPI(0x1804, MI_ISP_AWB_MultiLsType_t);
}

MI_S32 MI_ISP_AWB_GetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data)
{
    MI_GETAPI(0x1804, MI_ISP_AWB_MultiLsType_t);
}

MI_S32 MI_ISP_AWB_SetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data)
{
    MI_SETAPI(0x1805, MI_ISP_AWB_CtWeightType_t);
}

MI_S32 MI_ISP_AWB_GetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data)
{
    MI_GETAPI(0x1805, MI_ISP_AWB_CtWeightType_t);
}

MI_S32 MI_ISP_AWB_SetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data)
{
    MI_SETAPI(0x2c03, MI_ISP_AWB_CtCaliType_t);
}

MI_S32 MI_ISP_AWB_GetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data)
{
    MI_GETAPI(0x2c03, MI_ISP_AWB_CtCaliType_t);
}

MI_S32 MI_ISP_AWB_GetCurCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CurCtCaliType_t *data)
{
    MI_GETAPI(0x2c06, MI_ISP_AWB_CurCtCaliType_t);
}

MI_S32 MI_ISP_AWB_GetCtStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtStatisticsType_t *data)
{
    MI_GETAPI(0x2c04, MI_ISP_AWB_CtStatisticsType_t);
}

MI_S32 MI_ISP_AWB_SetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data)
{
    MI_SETAPI(0x1806, MI_ISP_AWB_CtmwbParam_t);
}

MI_S32 MI_ISP_AWB_GetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data)
{
    MI_GETAPI(0x1806, MI_ISP_AWB_CtmwbParam_t);
}

MI_S32 MI_ISP_AWB_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data)
{
    MI_SETAPI(0x1807, MI_ISP_AWB_DaynightDetectionType_t);
}

MI_S32 MI_ISP_AWB_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data)
{
    MI_GETAPI(0x1807, MI_ISP_AWB_DaynightDetectionType_t);
}

MI_S32 MI_ISP_AWB_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightInfoType_t *data)
{
    MI_GETAPI(0x1808, MI_ISP_AWB_DaynightInfoType_t);
}

MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data)
{
    MI_SETAPI(0x1809, MI_ISP_AWB_StabilizerType_t);
}

MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data)
{
    MI_GETAPI(0x1809, MI_ISP_AWB_StabilizerType_t);
}

MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_SETAPI(0x180a, MI_ISP_AWB_SpecialCaseType_t);
}

MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_GETAPI(0x180a, MI_ISP_AWB_SpecialCaseType_t);
}

MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data)
{
    MI_GETAPI(0x180b, MI_ISP_AWB_SpecialCaseInfoType_t);
}

MI_S32 MI_ISP_AWB_SetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data)
{
    MI_SETAPI(0x180c, MI_ISP_AWB_StatisFilterType_t);
}

MI_S32 MI_ISP_AWB_GetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data)
{
    MI_GETAPI(0x180c, MI_ISP_AWB_StatisFilterType_t);
}

MI_S32 MI_ISP_AWB_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_VerInfoType_t *data)
{
    MI_GETAPI(0x1863, MI_ISP_AWB_VerInfoType_t);
}

MI_S32 MI_ISP_AWB_SetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data)
{
    MI_SETAPI(0x180d, MI_ISP_AWB_StatisNrType_t);
}

MI_S32 MI_ISP_AWB_GetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data)
{
    MI_GETAPI(0x180d, MI_ISP_AWB_StatisNrType_t);
}

MI_S32 MI_ISP_AWB_SetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data)
{
    MI_SETAPI(0x180e, MI_ISP_AWB_IncludeAreaType_t);
}

MI_S32 MI_ISP_AWB_GetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data)
{
    MI_GETAPI(0x180e, MI_ISP_AWB_IncludeAreaType_t);
}

MI_S32 MI_ISP_AWB_SetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data)
{
    MI_SETAPI(0x180f, MI_ISP_AWB_ExcludeAreaType_t);
}

MI_S32 MI_ISP_AWB_GetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data)
{
    MI_GETAPI(0x180f, MI_ISP_AWB_ExcludeAreaType_t);
}

MI_S32 MI_ISP_AWB_QueryProAttrInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ProAttrInfoType_t *data)
{
    MI_GETAPI(0x1810, MI_ISP_AWB_ProAttrInfoType_t);
}

MI_S32 MI_ISP_AF_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_QueryInfoType_t *data)
{
    MI_GETAPI(0x1c30, MI_ISP_AF_QueryInfoType_t);
}

MI_S32 MI_ISP_AF_SetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data)
{
    MI_SETAPI(0x1c02, MI_ISP_AF_HwWinType_t);
}

MI_S32 MI_ISP_AF_GetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data)
{
    MI_GETAPI(0x1c02, MI_ISP_AF_HwWinType_t);
}

MI_S32 MI_ISP_AF_SetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data)
{
    MI_SETAPI(0x1c03, MI_ISP_AF_HwFilterAttrType_t);
}

MI_S32 MI_ISP_AF_GetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data)
{
    MI_GETAPI(0x1c03, MI_ISP_AF_HwFilterAttrType_t);
}

MI_S32 MI_ISP_AF_SetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data)
{
    MI_SETAPI(0x1c04, MI_ISP_AF_HwFilterSqType_t);
}

MI_S32 MI_ISP_AF_GetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data)
{
    MI_GETAPI(0x1c04, MI_ISP_AF_HwFilterSqType_t);
}

MI_S32 MI_ISP_AF_SetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data)
{
    MI_SETAPI(0x1c0a, MI_ISP_AF_HwBnrType_t);
}

MI_S32 MI_ISP_AF_GetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data)
{
    MI_GETAPI(0x1c0a, MI_ISP_AF_HwBnrType_t);
}

MI_S32 MI_ISP_AF_SetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data)
{
    MI_SETAPI(0x1c05, MI_ISP_AF_HwYParamType_t);
}

MI_S32 MI_ISP_AF_GetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data)
{
    MI_GETAPI(0x1c05, MI_ISP_AF_HwYParamType_t);
}

MI_S32 MI_ISP_AF_SetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data)
{
    MI_SETAPI(0x1c06, MI_ISP_AF_HwSourceType_e);
}

MI_S32 MI_ISP_AF_GetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data)
{
    MI_GETAPI(0x1c06, MI_ISP_AF_HwSourceType_e);
}

MI_S32 MI_ISP_AF_SetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data)
{
    MI_SETAPI(0x1c07, MI_ISP_AF_HwPrefilterType_t);
}

MI_S32 MI_ISP_AF_GetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data)
{
    MI_GETAPI(0x1c07, MI_ISP_AF_HwPrefilterType_t);
}

MI_S32 MI_ISP_AF_SetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data)
{
    MI_SETAPI(0x1c08, MI_ISP_AF_HwYMapType_t);
}

MI_S32 MI_ISP_AF_GetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data)
{
    MI_GETAPI(0x1c08, MI_ISP_AF_HwYMapType_t);
}

MI_S32 MI_ISP_AF_SetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data)
{
    MI_SETAPI(0x1c09, MI_ISP_AF_HwLdgType_t);
}

MI_S32 MI_ISP_AF_GetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data)
{
    MI_GETAPI(0x1c09, MI_ISP_AF_HwLdgType_t);
}

MI_S32 MI_ISP_AF_SetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data)
{
    MI_SETAPI(0x1c0b, MI_ISP_AF_HwPeakModeType_t);
}

MI_S32 MI_ISP_AF_GetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data)
{
    MI_GETAPI(0x1c0b, MI_ISP_AF_HwPeakModeType_t);
}

MI_S32 MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data)
{
    MI_SETAPI(0x1c29, MI_ISP_AF_AttrType_t);
}

MI_S32 MI_ISP_AF_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data)
{
    MI_GETAPI(0x1c29, MI_ISP_AF_AttrType_t);
}

MI_S32 MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data)
{
    MI_SETAPI(0x1c2a, MI_ISP_AF_MotorType_t);
}

MI_S32 MI_ISP_AF_GetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data)
{
    MI_GETAPI(0x1c2a, MI_ISP_AF_MotorType_t);
}

MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data)
{
    MI_SETAPI(0x1c2b, MI_ISP_AF_AccWeightType_t);
}

MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data)
{
    MI_GETAPI(0x1c2b, MI_ISP_AF_AccWeightType_t);
}

MI_S32 MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data)
{
    MI_SETAPI(0x1c2c, MI_ISP_AF_OneShotType_t);
}

MI_S32 MI_ISP_AF_GetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data)
{
    MI_GETAPI(0x1c2c, MI_ISP_AF_OneShotType_t);
}

MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data)
{
    MI_SETAPI(0x1c2d, MI_ISP_AF_SceneChangeType_t);
}

MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data)
{
    MI_GETAPI(0x1c2d, MI_ISP_AF_SceneChangeType_t);
}

MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data)
{
    MI_SETAPI(0x1c2e, MI_ISP_AF_SearchStartType_t);
}

MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data)
{
    MI_GETAPI(0x1c2e, MI_ISP_AF_SearchStartType_t);
}

MI_S32 MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data)
{
    MI_SETAPI(0x1c2f, MI_ISP_AF_SearchType_t);
}

MI_S32 MI_ISP_AF_GetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data)
{
    MI_GETAPI(0x1c2f, MI_ISP_AF_SearchType_t);
}

MI_S32 MI_ISP_AF_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_VerInfoType_t *data)
{
    MI_GETAPI(0x1c63, MI_ISP_AF_VerInfoType_t);
}

MI_S32 MI_ISP_IQ_SetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case 0x1001:
            MI_SETALL(MI_ISP_IQ_VersionInfoType_t, MI_ISP_IQ_SetVersionInfo);
            break;
        case 0x1004:
            MI_SETALL(MI_ISP_IQ_ColorToGrayType_t, MI_ISP_IQ_SetColorToGray);
            break;
        case 0x1005:
            MI_SETALL(MI_ISP_IQ_ContrastType_t, MI_ISP_IQ_SetContrast);
            break;
        case 0x1006:
            MI_SETALL(MI_ISP_IQ_BrightnessType_t, MI_ISP_IQ_SetBrightness);
            break;
        case 0x1007:
            MI_SETALL(MI_ISP_IQ_LightnessType_t, MI_ISP_IQ_SetLightness);
            break;
        case 0x1008:
            MI_SETALL(MI_ISP_IQ_RgbGammaType_t, MI_ISP_IQ_SetRgbGamma);
            break;
        case 0x1009:
            MI_SETALL(MI_ISP_IQ_YuvGammaType_t, MI_ISP_IQ_SetYuvGamma);
            break;
        case 0x100a:
            MI_SETALL(MI_ISP_IQ_SaturationType_t, MI_ISP_IQ_SetSaturation);
            break;
        case 0x100b:
            MI_SETALL(MI_ISP_IQ_DefogType_t, MI_ISP_IQ_SetDefog);
            break;
        case 0x100c:
            MI_SETALL(MI_ISP_IQ_RgbMatrixType_t, MI_ISP_IQ_SetRgbMatrix);
            break;
        case 0x100d:
            MI_SETALL(MI_ISP_IQ_FalseColorType_t, MI_ISP_IQ_SetFalseColor);
            break;
        case 0x100e:
            MI_SETALL(MI_ISP_IQ_Nr3dType_t, MI_ISP_IQ_SetNr3d);
            break;
        case 0x100f:
            MI_SETALL(MI_ISP_IQ_NrDespikeType_t, MI_ISP_IQ_SetNrDeSpike);
            break;
        case 0x1011:
            MI_SETALL(MI_ISP_IQ_NrChromaType_t, MI_ISP_IQ_SetNrChroma);
            break;
        case 0x1012:
            MI_SETALL(MI_ISP_IQ_SharpnessType_t, MI_ISP_IQ_SetSharpness);
            break;
        case 0x1013:
            MI_SETALL(MI_ISP_IQ_CrosstalkType_t, MI_ISP_IQ_SetCrossTalk);
            break;
        case 0x1014:
            MI_SETALL(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObc);
            break;
        case 0x1015:
            MI_SETALL(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObcP1);
            break;
        case 0x1016:
            MI_SETALL(MI_ISP_IQ_WdrType_t, MI_ISP_IQ_SetWdr);
            break;
        case 0x1017:
            MI_SETALL(MI_ISP_IQ_DynamicDpType_t, MI_ISP_IQ_SetDynamicDp);
            break;
        case 0x1018:
            MI_SETALL(MI_ISP_IQ_HsvType_t, MI_ISP_IQ_SetHsv);
            break;
        case 0x1019:
            MI_SETALL(MI_ISP_IQ_RgbirType_t, MI_ISP_IQ_SetRgbir);
            break;
        case 0x101a:
            MI_SETALL(MI_ISP_IQ_FpnType_t, MI_ISP_IQ_SetFpn);
            break;
        case 0x101b:
            MI_SETALL(MI_ISP_IQ_PfcType_t, MI_ISP_IQ_SetPfc);
            break;
        case 0x101c:
            MI_SETALL(MI_ISP_IQ_DemosaicType_t, MI_ISP_IQ_SetDemosaic);
            break;
        case 0x101d:
            MI_SETALL(MI_ISP_IQ_ColorTransType_t, MI_ISP_IQ_SetColorTrans);
            break;
        case 0x101e:
            MI_SETALL(MI_ISP_IQ_HdrType_t, MI_ISP_IQ_SetHdr);
            break;
        case 0x1021:
            MI_SETALL(MI_ISP_IQ_LscType_t, MI_ISP_IQ_SetLsc);
            break;
        case 0x1022:
            MI_SETALL(MI_ISP_IQ_ParamMode_e, MI_ISP_IQ_SetIqMode);
            break;
        case 0x1027:
            MI_SETALL(MI_ISP_IQ_R2YType_t, MI_ISP_IQ_SetR2Y);
            break;
        case 0x1028:
            MI_SETALL(MI_ISP_IQ_AlscType_t, MI_ISP_IQ_SetAlsc);
            break;
        case 0x1029:
            MI_SETALL(MI_ISP_IQ_LscCtrlType_t, MI_ISP_IQ_SetLscCtrl);
            break;
        case 0x102a:
            MI_SETALL(MI_ISP_IQ_AlscCtrlType_t, MI_ISP_IQ_SetAlscCtrl);
            break;
        case 0x102b:
            MI_SETALL(MI_ISP_IQ_DynamicDpClusterType_t, MI_ISP_IQ_SetDynamicDpCluster);
            break;
        case 0x102d:
            MI_SETALL(MI_ISP_IQ_NrLumaAdvType_t, MI_ISP_IQ_SetNrLumaAdv);
            break;
        case 0x102e:
            MI_SETALL(MI_ISP_IQ_NrChromaAdvType_t, MI_ISP_IQ_SetNrChromaAdv);
            break;
        case 0x102f:
            MI_SETALL(MI_ISP_IQ_PfcExType_t, MI_ISP_IQ_SetPfcEx);
            break;
        case 0x1030:
            MI_SETALL(MI_ISP_IQ_HdrExType_t, MI_ISP_IQ_SetHdrEx);
            break;
        case 0x1031:
            MI_SETALL(MI_ISP_IQ_SharpnessExType_t, MI_ISP_IQ_SetShpEx);
            break;
        case 0x1032:
            MI_SETALL(MI_ISP_IQ_Nr3dExType_t, MI_ISP_IQ_SetNr3dEx);
            break;
        case 0x1033:
            MI_SETALL(MI_ISP_IQ_DummyType_t, MI_ISP_IQ_SetDummy);
            break;
        case 0x1034:
            MI_SETALL(MI_ISP_IQ_DummyExType_t, MI_ISP_IQ_SetDummyEx);
            break;
        case 0x1035:
            MI_SETALL(MI_ISP_IQ_WdrCurveFullType_t, MI_ISP_IQ_SetWdrCurveFull);
            break;
        case 0x1036:
            MI_SETALL(MI_ISP_IQ_AdaptiveGammaType_t, MI_ISP_IQ_SetAdaptiveGamma);
            break;
        case 0x1037:
            MI_SETALL(MI_ISP_IQ_NrChromaPreType_t, MI_ISP_IQ_SetNrChromaPre);
            break;
        case 0x1038:
            MI_SETALL(MI_ISP_IQ_TempType_t, MI_ISP_IQ_SetTemp);
            break;
        case 0x103a:
            MI_SETALL(MI_ISP_IQ_DaynightDetectionType_t, MI_ISP_IQ_SetDayNightDetection);
            break;
        case 0x103e:
            MI_SETALL(MI_ISP_IQ_WdrNrType_t, MI_ISP_IQ_SetWdrNr);
            break;
        case 0x1040:
            MI_SETALL(MI_ISP_IQ_DarkShadingType_t, MI_ISP_IQ_SetDarkShading);
            break;
        case 0x1041:
            MI_SETALL(MI_ISP_IQ_WdrLtmType_t, MI_ISP_IQ_SetWdrLtm);
            break;
        case 0x1042:
            MI_SETALL(MI_ISP_IQ_CTExType_t, MI_ISP_IQ_SetColorTrans_EX);
            break;
        case 0x1043:
            MI_SETALL(MI_ISP_IQ_FpnCtrlType_t, MI_ISP_IQ_SetFpnCtrl);
            break;
        case 0x1044:
            MI_SETALL(MI_ISP_IQ_AlscRelType_t, MI_ISP_IQ_SetAlscRel);
            break;
        case 0x1045:
            MI_SETALL(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_SetALSC_ADJ);
            break;
        case 0x1063:
            MI_SETALL(MI_ISP_IQ_ROIType_t, MI_ISP_IQ_SetROI);
            break;
        case 0x1403:
            MI_SETALL(MI_ISP_AE_EvCompType_t, MI_ISP_AE_SetEvComp);
            break;
        case 0x1404:
            MI_SETALL(MI_ISP_AE_ModeType_e, MI_ISP_AE_SetExpoMode);
            break;
        case 0x1405:
            MI_SETALL(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_SetManualExpo);
            break;
        case 0x1406:
            MI_SETALL(MI_ISP_AE_SmStateType_e, MI_ISP_AE_SetState);
            break;
        case 0x1407:
            MI_SETALL(MI_ISP_AE_IntpLutType_t, MI_ISP_AE_SetTarget);
            break;
        case 0x1408:
            MI_SETALL(MI_ISP_AE_ConvConditonType_t, MI_ISP_AE_SetConverge);
            break;
        case 0x1409:
            MI_SETALL(MI_ISP_AE_ExpoLimitType_t, MI_ISP_AE_SetExposureLimit);
            break;
        case 0x140a:
            MI_SETALL(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_SetPlainLongExpoTable);
            break;
        case 0x140b:
            MI_SETALL(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_SetPlainShortExpoTable);
            break;
        case 0x140c:
            MI_SETALL(MI_ISP_AE_WinWeightModeType_e, MI_ISP_AE_SetWinWgtType);
            break;
        case 0x140d:
            MI_SETALL(MI_ISP_AE_WinWeightType_t, MI_ISP_AE_SetWinWgt);
            break;
        case 0x140e:
            MI_SETALL(MI_ISP_AE_FlickerType_e, MI_ISP_AE_SetFlicker);
            break;
        case 0x140f:
            MI_SETALL(MI_ISP_AE_StrategyType_t, MI_ISP_AE_SetStrategy);
            break;
        case 0x1410:
            MI_SETALL(MI_ISP_AE_RgbirAeType_t, MI_ISP_AE_SetRgbirAe);
            break;
        case 0x1411:
            MI_SETALL(MI_ISP_AE_HdrType_t, MI_ISP_AE_SetHdr);
            break;
        case 0x1412:
            MI_SETALL(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_SetManualShortExpo);
            break;
        case 0x1413:
            MI_SETALL(MI_ISP_AE_FlickerExType_t, MI_ISP_AE_SetFlickerEx);
            break;
        case 0x1415:
            MI_SETALL(MI_ISP_AE_StabilizerType_t, MI_ISP_AE_SetStabilizer);
            break;
        case 0x1416:
            MI_SETALL(MI_ISP_AE_StrategyExType_t, MI_ISP_AE_SetStrategyEx);
            break;
        case 0x141a:
            MI_SETALL(MI_ISP_AE_StrategyExAdvType_t, MI_ISP_AE_SetStrategyExAdv);
            break;
        case 0x141d:
            MI_SETALL(MI_ISP_AE_LumaWgtType_t, MI_ISP_AE_SetLumaWgt);
            break;
        case 0x141e:
            MI_SETALL(MI_ISP_AE_PowerLineType_t, MI_ISP_AE_SetPowerLine);
            break;
        case 0x1428:
            MI_SETALL(MI_ISP_AE_IrisAEType_t, MI_ISP_AE_SetIrisAE);
            break;
        case 0x1802:
            MI_SETALL(MI_ISP_AWB_AttrType_t, MI_ISP_AWB_SetAttr);
            break;
        case 0x1803:
            MI_SETALL(MI_ISP_AWB_AttrExType_t, MI_ISP_AWB_SetAttrEx);
            break;
        case 0x1804:
            MI_SETALL(MI_ISP_AWB_MultiLsType_t, MI_ISP_AWB_SetMultiLsAttr);
            break;
        case 0x1805:
            MI_SETALL(MI_ISP_AWB_CtWeightType_t, MI_ISP_AWB_SetCtWeight);
            break;
        case 0x1806:
            MI_SETALL(MI_ISP_AWB_CtmwbParam_t, MI_ISP_AWB_SetCtMwbAttr);
            break;
        case 0x1809:
            MI_SETALL(MI_ISP_AWB_StabilizerType_t, MI_ISP_AWB_SetStabilizer);
            break;
        case 0x180a:
            MI_SETALL(MI_ISP_AWB_SpecialCaseType_t, MI_ISP_AWB_SetSpecialCase);
            break;
        case 0x180c:
            MI_SETALL(MI_ISP_AWB_StatisFilterType_t, MI_ISP_AWB_SetStatisFilter);
            break;
        case 0x180d:
            MI_SETALL(MI_ISP_AWB_StatisNrType_t, MI_ISP_AWB_SetStatisNr);
            break;
        case 0x180e:
            MI_SETALL(MI_ISP_AWB_IncludeAreaType_t, MI_ISP_AWB_SetIncludeArea);
            break;
        case 0x180f:
            MI_SETALL(MI_ISP_AWB_ExcludeAreaType_t, MI_ISP_AWB_SetExcludeArea);
            break;
        case 0x1c02:
            MI_SETALL(MI_ISP_AF_HwWinType_t, MI_ISP_AF_SetHwWin);
            break;
        case 0x1c03:
            MI_SETALL(MI_ISP_AF_HwFilterAttrType_t, MI_ISP_AF_SetHwFilterAttr);
            break;
        case 0x1c04:
            MI_SETALL(MI_ISP_AF_HwFilterSqType_t, MI_ISP_AF_SetHwFilterSq);
            break;
        case 0x1c05:
            MI_SETALL(MI_ISP_AF_HwYParamType_t, MI_ISP_AF_SetHwYParam);
            break;
        case 0x1c06:
            MI_SETALL(MI_ISP_AF_HwSourceType_e, MI_ISP_AF_SetHwSource);
            break;
        case 0x1c07:
            MI_SETALL(MI_ISP_AF_HwPrefilterType_t, MI_ISP_AF_SetHwPreFilter);
            break;
        case 0x1c08:
            MI_SETALL(MI_ISP_AF_HwYMapType_t, MI_ISP_AF_SetHwYMap);
            break;
        case 0x1c09:
            MI_SETALL(MI_ISP_AF_HwLdgType_t, MI_ISP_AF_SetHwLdg);
            break;
        case 0x1c0a:
            MI_SETALL(MI_ISP_AF_HwBnrType_t, MI_ISP_AF_SetHwBnr);
            break;
        case 0x1c0b:
            MI_SETALL(MI_ISP_AF_HwPeakModeType_t, MI_ISP_AF_SetHwPeakMode);
            break;
        case 0x1c29:
            MI_SETALL(MI_ISP_AF_AttrType_t, MI_ISP_AF_SetAttr);
            break;
        case 0x1c2a:
            MI_SETALL(MI_ISP_AF_MotorType_t, MI_ISP_AF_SetMotor);
            break;
        case 0x1c2b:
            MI_SETALL(MI_ISP_AF_AccWeightType_t, MI_ISP_AF_SetAccWeight);
            break;
        case 0x1c2c:
            MI_SETALL(MI_ISP_AF_OneShotType_t, MI_ISP_AF_SetOneShot);
            break;
        case 0x1c2d:
            MI_SETALL(MI_ISP_AF_SceneChangeType_t, MI_ISP_AF_SetSceneChange);
            break;
        case 0x1c2e:
            MI_SETALL(MI_ISP_AF_SearchStartType_t, MI_ISP_AF_SetSearchStart);
            break;
        case 0x1c2f:
            MI_SETALL(MI_ISP_AF_SearchType_t, MI_ISP_AF_SetSearch);
            break;
        case 0x2c03:
            MI_SETALL(MI_ISP_AWB_CtCaliType_t, MI_ISP_AWB_SetCtCaliAttr);
            break;
        case 0x240f:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_AWB);
            break;
        case 0x2410:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_OBC);
            break;
        case 0x2414:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_SDC);
            break;
        case 0x2415:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_ALSC);
            break;
        case 0x2417:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_LSC);
            break;
        case 0x2419:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_NE);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_IQ_GetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case 0x1001:
            MI_GETALL(MI_ISP_IQ_VersionInfoType_t, MI_ISP_IQ_GetVersionInfo);
            break;
        case 0x1002:
            MI_GETALL(MI_ISP_IQ_ParamInitInfoType_t, MI_ISP_IQ_GetParaInitStatus);
            break;
        case 0x1004:
            MI_GETALL(MI_ISP_IQ_ColorToGrayType_t, MI_ISP_IQ_GetColorToGray);
            break;
        case 0x1005:
            MI_GETALL(MI_ISP_IQ_ContrastType_t, MI_ISP_IQ_GetContrast);
            break;
        case 0x1006:
            MI_GETALL(MI_ISP_IQ_BrightnessType_t, MI_ISP_IQ_GetBrightness);
            break;
        case 0x1007:
            MI_GETALL(MI_ISP_IQ_LightnessType_t, MI_ISP_IQ_GetLightness);
            break;
        case 0x1008:
            MI_GETALL(MI_ISP_IQ_RgbGammaType_t, MI_ISP_IQ_GetRgbGamma);
            break;
        case 0x1009:
            MI_GETALL(MI_ISP_IQ_YuvGammaType_t, MI_ISP_IQ_GetYuvGamma);
            break;
        case 0x100a:
            MI_GETALL(MI_ISP_IQ_SaturationType_t, MI_ISP_IQ_GetSaturation);
            break;
        case 0x100b:
            MI_GETALL(MI_ISP_IQ_DefogType_t, MI_ISP_IQ_GetDefog);
            break;
        case 0x100c:
            MI_GETALL(MI_ISP_IQ_RgbMatrixType_t, MI_ISP_IQ_GetRgbMatrix);
            break;
        case 0x100d:
            MI_GETALL(MI_ISP_IQ_FalseColorType_t, MI_ISP_IQ_GetFalseColor);
            break;
        case 0x100e:
            MI_GETALL(MI_ISP_IQ_Nr3dType_t, MI_ISP_IQ_GetNr3d);
            break;
        case 0x100f:
            MI_GETALL(MI_ISP_IQ_NrDespikeType_t, MI_ISP_IQ_GetNrDeSpike);
            break;
        case 0x1011:
            MI_GETALL(MI_ISP_IQ_NrChromaType_t, MI_ISP_IQ_GetNrChroma);
            break;
        case 0x1012:
            MI_GETALL(MI_ISP_IQ_SharpnessType_t, MI_ISP_IQ_GetSharpness);
            break;
        case 0x1013:
            MI_GETALL(MI_ISP_IQ_CrosstalkType_t, MI_ISP_IQ_GetCrossTalk);
            break;
        case 0x1014:
            MI_GETALL(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_GetObc);
            break;
        case 0x1015:
            MI_GETALL(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_GetObcP1);
            break;
        case 0x1016:
            MI_GETALL(MI_ISP_IQ_WdrType_t, MI_ISP_IQ_GetWdr);
            break;
        case 0x1017:
            MI_GETALL(MI_ISP_IQ_DynamicDpType_t, MI_ISP_IQ_GetDynamicDp);
            break;
        case 0x1018:
            MI_GETALL(MI_ISP_IQ_HsvType_t, MI_ISP_IQ_GetHsv);
            break;
        case 0x1019:
            MI_GETALL(MI_ISP_IQ_RgbirType_t, MI_ISP_IQ_GetRgbir);
            break;
        case 0x101a:
            MI_GETALL(MI_ISP_IQ_FpnType_t, MI_ISP_IQ_GetFpn);
            break;
        case 0x101b:
            MI_GETALL(MI_ISP_IQ_PfcType_t, MI_ISP_IQ_GetPfc);
            break;
        case 0x101c:
            MI_GETALL(MI_ISP_IQ_DemosaicType_t, MI_ISP_IQ_GetDemosaic);
            break;
        case 0x101d:
            MI_GETALL(MI_ISP_IQ_ColorTransType_t, MI_ISP_IQ_GetColorTrans);
            break;
        case 0x101e:
            MI_GETALL(MI_ISP_IQ_HdrType_t, MI_ISP_IQ_GetHdr);
            break;
        case 0x1021:
            MI_GETALL(MI_ISP_IQ_LscType_t, MI_ISP_IQ_GetLsc);
            break;
        case 0x1022:
            MI_GETALL(MI_ISP_IQ_ParamMode_e, MI_ISP_IQ_GetIqMode);
            break;
        case 0x1027:
            MI_GETALL(MI_ISP_IQ_R2YType_t, MI_ISP_IQ_GetR2Y);
            break;
        case 0x1028:
            MI_GETALL(MI_ISP_IQ_AlscType_t, MI_ISP_IQ_GetAlsc);
            break;
        case 0x1029:
            MI_GETALL(MI_ISP_IQ_LscCtrlType_t, MI_ISP_IQ_GetLscCtrl);
            break;
        case 0x102a:
            MI_GETALL(MI_ISP_IQ_AlscCtrlType_t, MI_ISP_IQ_GetAlscCtrl);
            break;
        case 0x102b:
            MI_GETALL(MI_ISP_IQ_DynamicDpClusterType_t, MI_ISP_IQ_GetDynamicDpCluster);
            break;
        case 0x102c:
            MI_GETALL(MI_ISP_IQ_CcmInfoType_t, MI_ISP_IQ_QueryCcmInfo);
            break;
        case 0x102d:
            MI_GETALL(MI_ISP_IQ_NrLumaAdvType_t, MI_ISP_IQ_GetNrLumaAdv);
            break;
        case 0x102e:
            MI_GETALL(MI_ISP_IQ_NrChromaAdvType_t, MI_ISP_IQ_GetNrChromaAdv);
            break;
        case 0x102f:
            MI_GETALL(MI_ISP_IQ_PfcExType_t, MI_ISP_IQ_GetPfcEx);
            break;
        case 0x1030:
            MI_GETALL(MI_ISP_IQ_HdrExType_t, MI_ISP_IQ_GetHdrEx);
            break;
        case 0x1031:
            MI_GETALL(MI_ISP_IQ_SharpnessExType_t, MI_ISP_IQ_GetShpEx);
            break;
        case 0x1032:
            MI_GETALL(MI_ISP_IQ_Nr3dExType_t, MI_ISP_IQ_GetNr3dEx);
            break;
        case 0x1033:
            MI_GETALL(MI_ISP_IQ_DummyType_t, MI_ISP_IQ_GetDummy);
            break;
        case 0x1034:
            MI_GETALL(MI_ISP_IQ_DummyExType_t, MI_ISP_IQ_GetDummyEx);
            break;
        case 0x1035:
            MI_GETALL(MI_ISP_IQ_WdrCurveFullType_t, MI_ISP_IQ_GetWdrCurveFull);
            break;
        case 0x1036:
            MI_GETALL(MI_ISP_IQ_AdaptiveGammaType_t, MI_ISP_IQ_GetAdaptiveGamma);
            break;
        case 0x1037:
            MI_GETALL(MI_ISP_IQ_NrChromaPreType_t, MI_ISP_IQ_GetNrChromaPre);
            break;
        case 0x1038:
            MI_GETALL(MI_ISP_IQ_TempType_t, MI_ISP_IQ_GetTemp);
            break;
        case 0x1039:
            MI_GETALL(MI_ISP_IQ_TempInfoType_t, MI_ISP_IQ_GetTempInfo);
            break;
        case 0x103a:
            MI_GETALL(MI_ISP_IQ_DaynightDetectionType_t, MI_ISP_IQ_GetDayNightDetection);
            break;
        case 0x103b:
            MI_GETALL(MI_ISP_IQ_DaynightInfoType_t, MI_ISP_IQ_QueryDayNightInfo);
            break;
        case 0x103e:
            MI_GETALL(MI_ISP_IQ_WdrNrType_t, MI_ISP_IQ_GetWdrNr);
            break;
        case 0x1040:
            MI_GETALL(MI_ISP_IQ_DarkShadingType_t, MI_ISP_IQ_GetDarkShading);
            break;
        case 0x1041:
            MI_GETALL(MI_ISP_IQ_WdrLtmType_t, MI_ISP_IQ_GetWdrLtm);
            break;
        case 0x1042:
            MI_GETALL(MI_ISP_IQ_CTExType_t, MI_ISP_IQ_GetColorTrans_EX);
            break;
        case 0x1043:
            MI_GETALL(MI_ISP_IQ_FpnCtrlType_t, MI_ISP_IQ_GetFpnCtrl);
            break;
        case 0x1044:
            MI_GETALL(MI_ISP_IQ_AlscRelType_t, MI_ISP_IQ_GetAlscRel);
            break;
        case 0x1045:
            MI_GETALL(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_GetALSC_ADJ);
            break;
        case 0x1063:
            MI_GETALL(MI_ISP_IQ_ROIType_t, MI_ISP_IQ_GetROI);
            break;
        case 0x1401:
            MI_GETALL(MI_ISP_AE_HistWeightYType_t, MI_ISP_AE_GetHistoWghtY);
            break;
        case 0x1402:
            MI_GETALL(MI_ISP_AE_ExpoInfoType_t, MI_ISP_AE_QueryExposureInfo);
            break;
        case 0x1403:
            MI_GETALL(MI_ISP_AE_EvCompType_t, MI_ISP_AE_GetEvComp);
            break;
        case 0x1404:
            MI_GETALL(MI_ISP_AE_ModeType_e, MI_ISP_AE_GetExpoMode);
            break;
        case 0x1405:
            MI_GETALL(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_GetManualExpo);
            break;
        case 0x1406:
            MI_GETALL(MI_ISP_AE_SmStateType_e, MI_ISP_AE_GetState);
            break;
        case 0x1407:
            MI_GETALL(MI_ISP_AE_IntpLutType_t, MI_ISP_AE_GetTarget);
            break;
        case 0x1408:
            MI_GETALL(MI_ISP_AE_ConvConditonType_t, MI_ISP_AE_GetConverge);
            break;
        case 0x1409:
            MI_GETALL(MI_ISP_AE_ExpoLimitType_t, MI_ISP_AE_GetExposureLimit);
            break;
        case 0x140a:
            MI_GETALL(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_GetPlainLongExpoTable);
            break;
        case 0x140b:
            MI_GETALL(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_GetPlainShortExpoTable);
            break;
        case 0x140c:
            MI_GETALL(MI_ISP_AE_WinWeightModeType_e, MI_ISP_AE_GetWinWgtType);
            break;
        case 0x140d:
            MI_GETALL(MI_ISP_AE_WinWeightType_t, MI_ISP_AE_GetWinWgt);
            break;
        case 0x140e:
            MI_GETALL(MI_ISP_AE_FlickerType_e, MI_ISP_AE_GetFlicker);
            break;
        case 0x140f:
            MI_GETALL(MI_ISP_AE_StrategyType_t, MI_ISP_AE_GetStrategy);
            break;
        case 0x1410:
            MI_GETALL(MI_ISP_AE_RgbirAeType_t, MI_ISP_AE_GetRgbirAe);
            break;
        case 0x1411:
            MI_GETALL(MI_ISP_AE_HdrType_t, MI_ISP_AE_GetHdr);
            break;
        case 0x1412:
            MI_GETALL(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_GetManualShortExpo);
            break;
        case 0x1413:
            MI_GETALL(MI_ISP_AE_FlickerExType_t, MI_ISP_AE_GetFlickerEx);
            break;
        case 0x1414:
            MI_GETALL(MI_ISP_AE_FlickerExInfoType_t, MI_ISP_AE_QueryFlickerInfo);
            break;
        case 0x1415:
            MI_GETALL(MI_ISP_AE_StabilizerType_t, MI_ISP_AE_GetStabilizer);
            break;
        case 0x1416:
            MI_GETALL(MI_ISP_AE_StrategyExType_t, MI_ISP_AE_GetStrategyEx);
            break;
        case 0x1417:
            MI_GETALL(MI_ISP_AE_StrategyExInfoType_t, MI_ISP_AE_QueryStrategyExInfo);
            break;
        case 0x1418:
            MI_GETALL(MI_ISP_AE_DaynightDetectionType_t, MI_ISP_AE_GetDayNightDetection);
            break;
        case 0x1419:
            MI_GETALL(MI_ISP_AE_DaynightInfoType_t, MI_ISP_AE_QueryDayNightInfo);
            break;
        case 0x141a:
            MI_GETALL(MI_ISP_AE_StrategyExAdvType_t, MI_ISP_AE_GetStrategyExAdv);
            break;
        case 0x141d:
            MI_GETALL(MI_ISP_AE_LumaWgtType_t, MI_ISP_AE_GetLumaWgt);
            break;
        case 0x141e:
            MI_GETALL(MI_ISP_AE_PowerLineType_t, MI_ISP_AE_GetPowerLine);
            break;
        case 0x141f:
            MI_GETALL(MI_ISP_AE_PowerLineInfoType_t, MI_ISP_AE_QueryPowerLineInfo);
            break;
        case 0x1428:
            MI_GETALL(MI_ISP_AE_IrisAEType_t, MI_ISP_AE_GetIrisAE);
            break;
        case 0x1463:
            MI_GETALL(MI_ISP_AE_VerInfoType_t, MI_ISP_AE_GetVersionInfo);
            break;
        case 0x1801:
            MI_GETALL(MI_ISP_AWB_QueryInfoType_t, MI_ISP_AWB_QueryInfo);
            break;
        case 0x1802:
            MI_GETALL(MI_ISP_AWB_AttrType_t, MI_ISP_AWB_GetAttr);
            break;
        case 0x1803:
            MI_GETALL(MI_ISP_AWB_AttrExType_t, MI_ISP_AWB_GetAttrEx);
            break;
        case 0x1804:
            MI_GETALL(MI_ISP_AWB_MultiLsType_t, MI_ISP_AWB_GetMultiLsAttr);
            break;
        case 0x1805:
            MI_GETALL(MI_ISP_AWB_CtWeightType_t, MI_ISP_AWB_GetCtWeight);
            break;
        case 0x1806:
            MI_GETALL(MI_ISP_AWB_CtmwbParam_t, MI_ISP_AWB_GetCtMwbAttr);
            break;
        case 0x1807:
            MI_GETALL(MI_ISP_AWB_DaynightDetectionType_t, MI_ISP_AWB_GetDayNightDetection);
            break;
        case 0x1808:
            MI_GETALL(MI_ISP_AWB_DaynightInfoType_t, MI_ISP_AWB_QueryDayNightInfo);
            break;
        case 0x1809:
            MI_GETALL(MI_ISP_AWB_StabilizerType_t, MI_ISP_AWB_GetStabilizer);
            break;
        case 0x180a:
            MI_GETALL(MI_ISP_AWB_SpecialCaseType_t, MI_ISP_AWB_GetSpecialCase);
            break;
        case 0x180b:
            MI_GETALL(MI_ISP_AWB_SpecialCaseInfoType_t, MI_ISP_AWB_QuerySpecialCaseInfo);
            break;
        case 0x180c:
            MI_GETALL(MI_ISP_AWB_StatisFilterType_t, MI_ISP_AWB_GetStatisFilter);
            break;
        case 0x180d:
            MI_GETALL(MI_ISP_AWB_StatisNrType_t, MI_ISP_AWB_GetStatisNr);
            break;
        case 0x180e:
            MI_GETALL(MI_ISP_AWB_IncludeAreaType_t, MI_ISP_AWB_GetIncludeArea);
            break;
        case 0x180f:
            MI_GETALL(MI_ISP_AWB_ExcludeAreaType_t, MI_ISP_AWB_GetExcludeArea);
            break;
        case 0x1810:
            MI_GETALL(MI_ISP_AWB_ProAttrInfoType_t, MI_ISP_AWB_QueryProAttrInfo);
            break;
        case 0x1863:
            MI_GETALL(MI_ISP_AWB_VerInfoType_t, MI_ISP_AWB_GetVersionInfo);
            break;
        case 0x1c02:
            MI_GETALL(MI_ISP_AF_HwWinType_t, MI_ISP_AF_GetHwWin);
            break;
        case 0x1c03:
            MI_GETALL(MI_ISP_AF_HwFilterAttrType_t, MI_ISP_AF_GetHwFilterAttr);
            break;
        case 0x1c04:
            MI_GETALL(MI_ISP_AF_HwFilterSqType_t, MI_ISP_AF_GetHwFilterSq);
            break;
        case 0x1c05:
            MI_GETALL(MI_ISP_AF_HwYParamType_t, MI_ISP_AF_GetHwYParam);
            break;
        case 0x1c06:
            MI_GETALL(MI_ISP_AF_HwSourceType_e, MI_ISP_AF_GetHwSource);
            break;
        case 0x1c07:
            MI_GETALL(MI_ISP_AF_HwPrefilterType_t, MI_ISP_AF_GetHwPreFilter);
            break;
        case 0x1c08:
            MI_GETALL(MI_ISP_AF_HwYMapType_t, MI_ISP_AF_GetHwYMap);
            break;
        case 0x1c09:
            MI_GETALL(MI_ISP_AF_HwLdgType_t, MI_ISP_AF_GetHwLdg);
            break;
        case 0x1c0a:
            MI_GETALL(MI_ISP_AF_HwBnrType_t, MI_ISP_AF_GetHwBnr);
            break;
        case 0x1c0b:
            MI_GETALL(MI_ISP_AF_HwPeakModeType_t, MI_ISP_AF_GetHwPeakMode);
            break;
        case 0x1c29:
            MI_GETALL(MI_ISP_AF_AttrType_t, MI_ISP_AF_GetAttr);
            break;
        case 0x1c2a:
            MI_GETALL(MI_ISP_AF_MotorType_t, MI_ISP_AF_GetMotor);
            break;
        case 0x1c2b:
            MI_GETALL(MI_ISP_AF_AccWeightType_t, MI_ISP_AF_GetAccWeight);
            break;
        case 0x1c2c:
            MI_GETALL(MI_ISP_AF_OneShotType_t, MI_ISP_AF_GetOneShot);
            break;
        case 0x1c2d:
            MI_GETALL(MI_ISP_AF_SceneChangeType_t, MI_ISP_AF_GetSceneChange);
            break;
        case 0x1c2e:
            MI_GETALL(MI_ISP_AF_SearchStartType_t, MI_ISP_AF_GetSearchStart);
            break;
        case 0x1c2f:
            MI_GETALL(MI_ISP_AF_SearchType_t, MI_ISP_AF_GetSearch);
            break;
        case 0x1c30:
            MI_GETALL(MI_ISP_AF_QueryInfoType_t, MI_ISP_AF_QueryInfo);
            break;
        case 0x1c63:
            MI_GETALL(MI_ISP_AF_VerInfoType_t, MI_ISP_AF_GetVersionInfo);
            break;
        case 0x2802:
            MI_GETALL(MI_ISP_IQ_Index_e, MI_ISP_IQ_GetIqInd);
            break;
        case 0x2c03:
            MI_GETALL(MI_ISP_AWB_CtCaliType_t, MI_ISP_AWB_GetCtCaliAttr);
            break;
        case 0x2c04:
            MI_GETALL(MI_ISP_AWB_CtStatisticsType_t, MI_ISP_AWB_GetCtStats);
            break;
        case 0x2c06:
            MI_GETALL(MI_ISP_AWB_CurCtCaliType_t, MI_ISP_AWB_GetCurCtCaliAttr);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_AE_SetEvCompCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EvCompType_t, MI_ISP_AE_SetEvComp);
}

MI_S32 MI_ISP_AE_SetExpoModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ModeType_e, MI_ISP_AE_SetExpoMode);
}

MI_S32 MI_ISP_AE_SetManualExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_SetManualExpo);
}

MI_S32 MI_ISP_AE_SetManualShortExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ExpoValueType_t, MI_ISP_AE_SetManualShortExpo);
}

MI_S32 MI_ISP_AE_SetStateCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_SmStateType_e, MI_ISP_AE_SetState);
}

MI_S32 MI_ISP_AE_SetTargetCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_IntpLutType_t, MI_ISP_AE_SetTarget);
}

MI_S32 MI_ISP_AE_SetConvergeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ConvConditonType_t, MI_ISP_AE_SetConverge);
}

MI_S32 MI_ISP_AE_SetExposureLimitCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ExpoLimitType_t, MI_ISP_AE_SetExposureLimit);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_SetPlainLongExpoTable);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_ExpoTableType_t, MI_ISP_AE_SetPlainShortExpoTable);
}

MI_S32 MI_ISP_AE_SetWinWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_WinWeightType_t, MI_ISP_AE_SetWinWgt);
}

MI_S32 MI_ISP_AE_SetFlickerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FlickerType_e, MI_ISP_AE_SetFlicker);
}

MI_S32 MI_ISP_AE_SetFlickerExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FlickerExType_t, MI_ISP_AE_SetFlickerEx);
}

MI_S32 MI_ISP_AE_SetRgbirAeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_RgbirAeType_t, MI_ISP_AE_SetRgbirAe);
}

MI_S32 MI_ISP_AE_SetAeHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_HdrType_t, MI_ISP_AE_SetHdr);
}

MI_S32 MI_ISP_AE_SetStrategyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_StrategyType_t, MI_ISP_AE_SetStrategy);
}

MI_S32 MI_ISP_AE_SetStrategyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_StrategyExType_t, MI_ISP_AE_SetStrategyEx);
}

MI_S32 MI_ISP_AE_SetStrategyExAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_StrategyExAdvType_t, MI_ISP_AE_SetStrategyExAdv);
}

MI_S32 MI_ISP_AE_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_StabilizerType_t, MI_ISP_AE_SetStabilizer);
}

MI_S32 MI_ISP_AE_SetPowerLineCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_PowerLineType_t, MI_ISP_AE_SetPowerLine);
}

MI_S32 MI_ISP_AE_SetLumaWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_LumaWgtType_t, MI_ISP_AE_SetLumaWgt);
}

MI_S32 MI_ISP_AE_SetIrisAECall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_IrisAEType_t, MI_ISP_AE_SetIrisAE);
}

MI_S32 MI_ISP_AWB_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_AttrType_t, MI_ISP_AWB_SetAttr);
}

MI_S32 MI_ISP_AWB_SetAttrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_AttrExType_t, MI_ISP_AWB_SetAttrEx);
}

MI_S32 MI_ISP_AWB_SetMultiLsAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_MultiLsType_t, MI_ISP_AWB_SetMultiLsAttr);
}

MI_S32 MI_ISP_AWB_SetCtCaliAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CtCaliType_t, MI_ISP_AWB_SetCtCaliAttr);
}

MI_S32 MI_ISP_AWB_SetCtMwbAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CtmwbParam_t, MI_ISP_AWB_SetCtMwbAttr);
}

MI_S32 MI_ISP_AWB_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_StabilizerType_t, MI_ISP_AWB_SetStabilizer);
}

MI_S32 MI_ISP_AWB_SetSpecialCaseCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_SpecialCaseType_t, MI_ISP_AWB_SetSpecialCase);
}

MI_S32 MI_ISP_AWB_SetStatisFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_StatisFilterType_t, MI_ISP_AWB_SetStatisFilter);
}

MI_S32 MI_ISP_AWB_SetStatisNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_StatisNrType_t, MI_ISP_AWB_SetStatisNr);
}

MI_S32 MI_ISP_AWB_SetIncludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_IncludeAreaType_t, MI_ISP_AWB_SetIncludeArea);
}

MI_S32 MI_ISP_AWB_SetExcludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ExcludeAreaType_t, MI_ISP_AWB_SetExcludeArea);
}

MI_S32 MI_ISP_AF_SetHwWinCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwWinType_t, MI_ISP_AF_SetHwWin);
}

MI_S32 MI_ISP_AF_SetHwFilterAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwFilterAttrType_t, MI_ISP_AF_SetHwFilterAttr);
}

MI_S32 MI_ISP_AF_SetHwFilterSqCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwFilterSqType_t, MI_ISP_AF_SetHwFilterSq);
}

MI_S32 MI_ISP_AF_SetHwBnrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwBnrType_t, MI_ISP_AF_SetHwBnr);
}

MI_S32 MI_ISP_AF_SetHwYParamCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwYParamType_t, MI_ISP_AF_SetHwYParam);
}

MI_S32 MI_ISP_AF_SetHwSourceCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwSourceType_e, MI_ISP_AF_SetHwSource);
}

MI_S32 MI_ISP_AF_SetHwPreFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwPrefilterType_t, MI_ISP_AF_SetHwPreFilter);
}

MI_S32 MI_ISP_AF_SetHwYMapCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwYMapType_t, MI_ISP_AF_SetHwYMap);
}

MI_S32 MI_ISP_AF_SetHwLdgCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwLdgType_t, MI_ISP_AF_SetHwLdg);
}

MI_S32 MI_ISP_AF_SetHwPeakModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HwPeakModeType_t, MI_ISP_AF_SetHwPeakMode);
}

MI_S32 MI_ISP_AF_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_AttrType_t, MI_ISP_AF_SetAttr);
}

MI_S32 MI_ISP_AF_SetMotorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_MotorType_t, MI_ISP_AF_SetMotor);
}

MI_S32 MI_ISP_AF_SetAccWeightCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_AccWeightType_t, MI_ISP_AF_SetAccWeight);
}

MI_S32 MI_ISP_AF_SetOneShotCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_OneShotType_t, MI_ISP_AF_SetOneShot);
}

MI_S32 MI_ISP_AF_SetSceneChangeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SceneChangeType_t, MI_ISP_AF_SetSceneChange);
}

MI_S32 MI_ISP_AF_SetSearchStartCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SearchStartType_t, MI_ISP_AF_SetSearchStart);
}

MI_S32 MI_ISP_AF_SetSearchCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SearchType_t, MI_ISP_AF_SetSearch);
}

MI_S32 MI_ISP_IQ_SetFpnCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FpnType_t, MI_ISP_IQ_SetFpn);
}

MI_S32 MI_ISP_IQ_SetFpnCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FpnCtrlType_t, MI_ISP_IQ_SetFpnCtrl);
}

MI_S32 MI_ISP_IQ_SetDynamicDpCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DynamicDpType_t, MI_ISP_IQ_SetDynamicDp);
}

MI_S32 MI_ISP_IQ_SetDynamicDpClusterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DynamicDpClusterType_t, MI_ISP_IQ_SetDynamicDpCluster);
}

MI_S32 MI_ISP_IQ_SetCrossTalkCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CrosstalkType_t, MI_ISP_IQ_SetCrossTalk);
}

MI_S32 MI_ISP_IQ_SetFalseColorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FalseColorType_t, MI_ISP_IQ_SetFalseColor);
}

MI_S32 MI_ISP_IQ_SetObcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObc);
}

MI_S32 MI_ISP_IQ_SetObcP1Call(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObcP1);
}

MI_S32 MI_ISP_IQ_SetNrDeSpikeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NrDespikeType_t, MI_ISP_IQ_SetNrDeSpike);
}

MI_S32 MI_ISP_IQ_SetNrChromaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NrChromaType_t, MI_ISP_IQ_SetNrChroma);
}

MI_S32 MI_ISP_IQ_SetNr3dCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_Nr3dType_t, MI_ISP_IQ_SetNr3d);
}

MI_S32 MI_ISP_IQ_SetRgbMatrixCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RgbMatrixType_t, MI_ISP_IQ_SetRgbMatrix);
}

MI_S32 MI_ISP_IQ_SetHsvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HsvType_t, MI_ISP_IQ_SetHsv);
}

MI_S32 MI_ISP_IQ_SetRgbGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RgbGammaType_t, MI_ISP_IQ_SetRgbGamma);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_AdaptiveGammaType_t, MI_ISP_IQ_SetAdaptiveGamma);
}

MI_S32 MI_ISP_IQ_SetBrightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_BrightnessType_t, MI_ISP_IQ_SetBrightness);
}

MI_S32 MI_ISP_IQ_SetLightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LightnessType_t, MI_ISP_IQ_SetLightness);
}

MI_S32 MI_ISP_IQ_SetContrastCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ContrastType_t, MI_ISP_IQ_SetContrast);
}

MI_S32 MI_ISP_IQ_SetColorToGrayCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ColorToGrayType_t, MI_ISP_IQ_SetColorToGray);
}

MI_S32 MI_ISP_IQ_SetSharpnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SharpnessType_t, MI_ISP_IQ_SetSharpness);
}

MI_S32 MI_ISP_IQ_SetSaturationCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SaturationType_t, MI_ISP_IQ_SetSaturation);
}

MI_S32 MI_ISP_IQ_SetPfcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PfcType_t, MI_ISP_IQ_SetPfc);
}

MI_S32 MI_ISP_IQ_SetYuvGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_YuvGammaType_t, MI_ISP_IQ_SetYuvGamma);
}

MI_S32 MI_ISP_IQ_SetWdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WdrType_t, MI_ISP_IQ_SetWdr);
}

MI_S32 MI_ISP_IQ_SetWdrLtmCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WdrLtmType_t, MI_ISP_IQ_SetWdrLtm);
}

MI_S32 MI_ISP_IQ_SetAlscRelCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_AlscRelType_t, MI_ISP_IQ_SetAlscRel);
}

MI_S32 MI_ISP_IQ_SetWdrNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WdrNrType_t, MI_ISP_IQ_SetWdrNr);
}

MI_S32 MI_ISP_IQ_SetWdrCurveFullCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WdrCurveFullType_t, MI_ISP_IQ_SetWdrCurveFull);
}

MI_S32 MI_ISP_IQ_SetHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HdrType_t, MI_ISP_IQ_SetHdr);
}

MI_S32 MI_ISP_IQ_SetColorTransCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ColorTransType_t, MI_ISP_IQ_SetColorTrans);
}

MI_S32 MI_ISP_IQ_SetColorTransEXCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CTExType_t, MI_ISP_IQ_SetColorTrans_EX);
}

MI_S32 MI_ISP_IQ_SetRgbirCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RgbirType_t, MI_ISP_IQ_SetRgbir);
}

MI_S32 MI_ISP_IQ_SetLscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LscType_t, MI_ISP_IQ_SetLsc);
}

MI_S32 MI_ISP_IQ_SetLscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LscCtrlType_t, MI_ISP_IQ_SetLscCtrl);
}

MI_S32 MI_ISP_IQ_SetAlscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_AlscType_t, MI_ISP_IQ_SetAlsc);
}

MI_S32 MI_ISP_IQ_SetAlscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_AlscCtrlType_t, MI_ISP_IQ_SetAlscCtrl);
}

MI_S32 MI_ISP_IQ_SetDarkShadingCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DarkShadingType_t, MI_ISP_IQ_SetDarkShading);
}

MI_S32 MI_ISP_IQ_SetDefogCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DefogType_t, MI_ISP_IQ_SetDefog);
}

MI_S32 MI_ISP_IQ_SetDeMosaicCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DemosaicType_t, MI_ISP_IQ_SetDemosaic);
}

MI_S32 MI_ISP_IQ_SetR2YCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_R2YType_t, MI_ISP_IQ_SetR2Y);
}

MI_S32 MI_ISP_IQ_SetNrLumaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NrLumaAdvType_t, MI_ISP_IQ_SetNrLumaAdv);
}

MI_S32 MI_ISP_IQ_SetNrChromaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NrChromaAdvType_t, MI_ISP_IQ_SetNrChromaAdv);
}

MI_S32 MI_ISP_IQ_SetNrChromaPreCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NrChromaPreType_t, MI_ISP_IQ_SetNrChromaPre);
}

MI_S32 MI_ISP_IQ_SetPfcExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PfcExType_t, MI_ISP_IQ_SetPfcEx);
}

MI_S32 MI_ISP_IQ_SetHdrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HdrExType_t, MI_ISP_IQ_SetHdrEx);
}

MI_S32 MI_ISP_IQ_SetShpExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SharpnessExType_t, MI_ISP_IQ_SetShpEx);
}

MI_S32 MI_ISP_IQ_SetNr3dExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_Nr3dExType_t, MI_ISP_IQ_SetNr3dEx);
}

MI_S32 MI_ISP_IQ_SetDummyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DummyType_t, MI_ISP_IQ_SetDummy);
}

MI_S32 MI_ISP_IQ_SetDummyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DummyExType_t, MI_ISP_IQ_SetDummyEx);
}

MI_S32 MI_ISP_IQ_SetTempCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_TempType_t, MI_ISP_IQ_SetTemp);
}

MI_S32 MI_ISP_IQ_SetROICall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ROIType_t, MI_ISP_IQ_SetROI);
}

MI_S32 MI_ISP_IQ_SetVersionInfoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_VersionInfoType_t, MI_ISP_IQ_SetVersionInfo);
}

MI_S32 MI_ISP_IQ_SetDayNightDetectionCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DaynightDetectionType_t, MI_ISP_IQ_SetDayNightDetection);
}

MI_S32 MI_ISP_IQ_SetALSCADJCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_SetALSC_ADJ);
}

static MI_ISP_IQ_ExcuteCmdArray_t g_ispCmdTbl[105] =
{
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1403, MI_ISP_AE_SetEvCompCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1404, MI_ISP_AE_SetExpoModeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1405, MI_ISP_AE_SetManualExpoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1406, MI_ISP_AE_SetStateCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1407, MI_ISP_AE_SetTargetCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1408, MI_ISP_AE_SetConvergeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1409, MI_ISP_AE_SetExposureLimitCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x140a, MI_ISP_AE_SetPlainLongExpoTableCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x140b, MI_ISP_AE_SetPlainShortExpoTableCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x140d, MI_ISP_AE_SetWinWgtCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x140e, MI_ISP_AE_SetFlickerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1413, MI_ISP_AE_SetFlickerExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x140f, MI_ISP_AE_SetStrategyCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1410, MI_ISP_AE_SetRgbirAeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1411, MI_ISP_AE_SetAeHdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1412, MI_ISP_AE_SetManualShortExpoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1415, MI_ISP_AE_SetStabilizerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x141e, MI_ISP_AE_SetPowerLineCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1416, MI_ISP_AE_SetStrategyExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x141a, MI_ISP_AE_SetStrategyExAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x141d, MI_ISP_AE_SetLumaWgtCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1428, MI_ISP_AE_SetIrisAECall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1802, MI_ISP_AWB_SetAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1803, MI_ISP_AWB_SetAttrExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1804, MI_ISP_AWB_SetMultiLsAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x2c03, MI_ISP_AWB_SetCtCaliAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1806, MI_ISP_AWB_SetCtMwbAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1809, MI_ISP_AWB_SetStabilizerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x180a, MI_ISP_AWB_SetSpecialCaseCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x180c, MI_ISP_AWB_SetStatisFilterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x180d, MI_ISP_AWB_SetStatisNrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x180e, MI_ISP_AWB_SetIncludeAreaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x180f, MI_ISP_AWB_SetExcludeAreaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c02, MI_ISP_AF_SetHwWinCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c03, MI_ISP_AF_SetHwFilterAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c04, MI_ISP_AF_SetHwFilterSqCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c0a, MI_ISP_AF_SetHwBnrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c05, MI_ISP_AF_SetHwYParamCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c06, MI_ISP_AF_SetHwSourceCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c07, MI_ISP_AF_SetHwPreFilterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c08, MI_ISP_AF_SetHwYMapCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c09, MI_ISP_AF_SetHwLdgCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c0b, MI_ISP_AF_SetHwPeakModeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c29, MI_ISP_AF_SetAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2a, MI_ISP_AF_SetMotorCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2b, MI_ISP_AF_SetAccWeightCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2c, MI_ISP_AF_SetOneShotCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2d, MI_ISP_AF_SetSceneChangeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2e, MI_ISP_AF_SetSearchStartCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1c2f, MI_ISP_AF_SetSearchCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1001, MI_ISP_IQ_SetVersionInfoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1004, MI_ISP_IQ_SetColorToGrayCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1005, MI_ISP_IQ_SetContrastCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1006, MI_ISP_IQ_SetBrightnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1007, MI_ISP_IQ_SetLightnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1008, MI_ISP_IQ_SetRgbGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1009, MI_ISP_IQ_SetYuvGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100a, MI_ISP_IQ_SetSaturationCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100b, MI_ISP_IQ_SetDefogCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100c, MI_ISP_IQ_SetRgbMatrixCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100d, MI_ISP_IQ_SetFalseColorCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100e, MI_ISP_IQ_SetNr3dCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x100f, MI_ISP_IQ_SetNrDeSpikeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1011, MI_ISP_IQ_SetNrChromaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1012, MI_ISP_IQ_SetSharpnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1013, MI_ISP_IQ_SetCrossTalkCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1014, MI_ISP_IQ_SetObcCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1015, MI_ISP_IQ_SetObcP1Call},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1016, MI_ISP_IQ_SetWdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1041, MI_ISP_IQ_SetWdrLtmCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x103e, MI_ISP_IQ_SetWdrNrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1017, MI_ISP_IQ_SetDynamicDpCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1018, MI_ISP_IQ_SetHsvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1019, MI_ISP_IQ_SetRgbirCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x101a, MI_ISP_IQ_SetFpnCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x101b, MI_ISP_IQ_SetPfcCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x101c, MI_ISP_IQ_SetDeMosaicCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x101d, MI_ISP_IQ_SetColorTransCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x101e, MI_ISP_IQ_SetHdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1021, MI_ISP_IQ_SetLscCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1027, MI_ISP_IQ_SetR2YCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1028, MI_ISP_IQ_SetAlscCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1029, MI_ISP_IQ_SetLscCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x102a, MI_ISP_IQ_SetAlscCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1040, MI_ISP_IQ_SetDarkShadingCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x102b, MI_ISP_IQ_SetDynamicDpClusterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x102d, MI_ISP_IQ_SetNrLumaAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x102e, MI_ISP_IQ_SetNrChromaAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x102f, MI_ISP_IQ_SetPfcExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1030, MI_ISP_IQ_SetHdrExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1031, MI_ISP_IQ_SetShpExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1032, MI_ISP_IQ_SetNr3dExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1033, MI_ISP_IQ_SetDummyCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1034, MI_ISP_IQ_SetDummyExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1035, MI_ISP_IQ_SetWdrCurveFullCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1036, MI_ISP_IQ_SetAdaptiveGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1037, MI_ISP_IQ_SetNrChromaPreCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1038, MI_ISP_IQ_SetTempCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1063, MI_ISP_IQ_SetROICall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x103a, MI_ISP_IQ_SetDayNightDetectionCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1042, MI_ISP_IQ_SetColorTransEXCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1043, MI_ISP_IQ_SetFpnCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1044, MI_ISP_IQ_SetAlscRelCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, 0x1045, MI_ISP_IQ_SetALSCADJCall},
    {0xffffffff, 0xffff, NULL},
};

inline void MI_ISP_IQ_ApiDumpParam(MI_ISP_IQ_ApiParam_t param)
{

}

MI_S32 MI_ISP_IQ_ApiExecuteCmd(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    MI_S32 ret = 0;
    MI_ISP_IQ_ExcuteCmdArray_t *sCmd;
    MI_U16 u16ApiId = *(MI_U16 *)param_buf;
    MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + sizeof(MI_U16));
    MI_U32 *pParamOffset = (MI_U32 *)(param_buf + sizeof(MI_U16) * 2);
    MI_U8 *pParamArray[6] = {0};
    MI_U16 i;

    if (u16ParamNum > ARRAY_SIZE(pParamArray))
    {
        return -1;
    }

    for (i = 0; i < u16ParamNum; i++)
    {
        pParamArray[i] = param_buf + sizeof(MI_U16) * 2 + sizeof(MI_U32) * u16ParamNum + pParamOffset[i];
    }

    for (sCmd = g_ispCmdTbl; sCmd->callback != NULL; sCmd++)
    {
        if (sCmd->u32CmdType == cmd_type && sCmd->u16APIID == u16ApiId)
        {
            ret = sCmd->callback(DevId, Channel, pParamArray, u16ParamNum);
            if (ret == -1)
            {
                ISPMID_DBG("\nFailed !! API ID = %d ret = %d\n", sCmd->u16APIID, ret);
            }
        }
    }

    return ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 ret = 0;
    MI_ISP_IQ_ApiBinFile_t sBinFile;
    MI_U8 *pPacket;
    MI_U32 magicKey;
    MI_U32 datalen;
    MI_U32 checksumVer;
    MI_U32 ispVersion;
    MI_ISP_IQ_VersionInfoType_t sISPVersion;
    MI_ISP_IQ_VersionInfoType_t sSDKVersion;
    MI_ISP_IQ_ApiParam_t sParam;

    memset(&sParam, 0, sizeof(MI_ISP_IQ_ApiParam_t));

    memcpy(&sBinFile, bindata_buf, sizeof(MI_ISP_IQ_ApiBinFile_t));
    ispVersion = sBinFile.u32ISPVer;
    sISPVersion.stParaAPI.u32Major = ispVersion >> 16;
    sISPVersion.stParaAPI.u32Minor = ispVersion & 0xFFFF;
    magicKey = sBinFile.u32MagicKey;
    datalen = sBinFile.u32DataLen;
    checksumVer = sBinFile.u32Reserved[1] & 0xFF;
    pPacket = bindata_buf + sizeof(MI_ISP_IQ_ApiBinFile_t);

    if (checksumVer != 0 && sBinFile.u32Checksum != MI_ISP_IQ_ApiCrc32(pPacket, datalen))
    {
        ISPMID_DBG("Checksum Version : 0x%2X\n", checksumVer);
        ISPMID_DBG("Failed to Compare Checksum : 0x%8X\n", sBinFile.u32Checksum);
        return -1;
    }

    ret = MI_ISP_IQ_GetVersionInfo(DevId, Channel, &sSDKVersion);
    ISPMID_DBG("[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Major, sISPVersion.stParaAPI.u32Major);
    ISPMID_DBG("[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Minor, sISPVersion.stParaAPI.u32Minor);

    if (sISPVersion.stParaAPI.u32Major != sSDKVersion.stParaAPI.u32Major)
    {
        ISPMID_DBG("ooooops,SDK & iqbinfile major version is not match.\n");
        ret = -1;
    }

    if (sISPVersion.stParaAPI.u32Minor != sSDKVersion.stParaAPI.u32Minor)
    {
        ISPMID_DBG("warning warning!!!SDK & iqbinfile minor version is not match.\n");
    }

    if (user_key != 0 && magicKey != user_key)
    {
        ISPMID_DBG("Key check failed!\n");
        ISPMID_DBG("Magic_key = 0x%x, User_key = 0x%x\n", magicKey, user_key);
        return -1;
    }

    if (ret != 0)
    {
        return ret;
    }

    while (datalen > 0)
    {
        memcpy(&sParam, pPacket, sizeof(MI_ISP_IQ_ApiParam_t));

        if (sParam.u32MagicKey == magicKey)
        {
            ret = MI_ISP_IQ_ApiExecuteCmd(DevId, Channel, sParam.sCmdheader.CmdType, pPacket + sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t));
            datalen -= sParam.sCmdheader.CmdLen + sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t);
            if (datalen == 0)
            {
                break;
            }
            pPacket += sParam.sCmdheader.CmdLen + sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t);
        }
        else
        {
            ISPMID_DBG("Failed to Compare magic key : 0x%x\n", magicKey);
            return -1;
        }
    }

    return ret;
}

MI_S32 MI_ISP_IQ_ApiReset(MI_U32 DevId, MI_U32 Channel, MI_U16 APIID)
{
    MI_S32 s32Ret;

    switch (APIID)
    {
        case E_API20_FPN:
            MI_RESETAPI(MI_ISP_IQ_FpnType_t, MI_ISP_IQ_SetFpn);
            break;
        case E_API20_CCM:
            MI_RESETAPI(MI_ISP_IQ_RgbMatrixType_t, MI_ISP_IQ_SetRgbMatrix);
            break;
        case E_API20_SAT:
            MI_RESETAPI(MI_ISP_IQ_SaturationType_t, MI_ISP_IQ_SetSaturation);
            break;
        case E_API20_OBC:
            MI_RESETAPI(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObc);
            break;
        case E_API20_OBC_P1:
            MI_RESETAPI(MI_ISP_IQ_ObcType_t, MI_ISP_IQ_SetObcP1);
            break;
        case E_API20_FCOLOR:
            MI_RESETAPI(MI_ISP_IQ_FalseColorType_t, MI_ISP_IQ_SetFalseColor);
            break;
        case E_API20_CR:
            MI_RESETAPI(MI_ISP_IQ_CrosstalkType_t, MI_ISP_IQ_SetCrossTalk);
            break;
        case E_API20_NR_DESPIKE:
            MI_RESETAPI(MI_ISP_IQ_NrDespikeType_t, MI_ISP_IQ_SetNrDeSpike);
            break;
        case E_API20_SHP:
            MI_RESETAPI(MI_ISP_IQ_SharpnessType_t, MI_ISP_IQ_SetSharpness);
            break;
        case E_API20_NR_3D:
            MI_RESETAPI(MI_ISP_IQ_Nr3dType_t, MI_ISP_IQ_SetNr3d);
            break;
        case E_API20_BRI:
            MI_RESETAPI(MI_ISP_IQ_BrightnessType_t, MI_ISP_IQ_SetBrightness);
            break;
        case E_API20_LIG:
            MI_RESETAPI(MI_ISP_IQ_LightnessType_t, MI_ISP_IQ_SetLightness);
            break;
        case E_API20_CST:
            MI_RESETAPI(MI_ISP_IQ_ContrastType_t, MI_ISP_IQ_SetContrast);
            break;
        case E_API20_GMA:
            MI_RESETAPI(MI_ISP_IQ_RgbGammaType_t, MI_ISP_IQ_SetRgbGamma);
            break;
        case E_API20_CTG:
            MI_RESETAPI(MI_ISP_IQ_ColorToGrayType_t, MI_ISP_IQ_SetColorToGray);
            break;
        case E_API20_DEFOG:
            MI_RESETAPI(MI_ISP_IQ_DefogType_t, MI_ISP_IQ_SetDefog);
            break;
        case E_API20_DPC:
            MI_RESETAPI(MI_ISP_IQ_DynamicDpType_t, MI_ISP_IQ_SetDynamicDp);
            break;
        case E_API20_HSV:
            MI_RESETAPI(MI_ISP_IQ_HsvType_t, MI_ISP_IQ_SetHsv);
            break;
        case E_API20_WDR_LOC:
            MI_RESETAPI(MI_ISP_IQ_WdrType_t, MI_ISP_IQ_SetWdr);
            break;
        case E_API20_WDR_LTM:
            MI_RESETAPI(MI_ISP_IQ_WdrLtmType_t, MI_ISP_IQ_SetWdrLtm);
            break;
        case E_API20_WDR_NR:
            MI_RESETAPI(MI_ISP_IQ_WdrNrType_t, MI_ISP_IQ_SetWdrNr);
            break;
        case E_API20_RGBIR:
            MI_RESETAPI(MI_ISP_IQ_RgbirType_t, MI_ISP_IQ_SetRgbir);
            break;
        case E_API20_YUVGMA:
            MI_RESETAPI(MI_ISP_IQ_YuvGammaType_t, MI_ISP_IQ_SetYuvGamma);
            break;
        case E_API20_COLORTRANS:
            MI_RESETAPI(MI_ISP_IQ_ColorTransType_t, MI_ISP_IQ_SetColorTrans);
            break;
        case E_API20_HDR:
            MI_RESETAPI(MI_ISP_IQ_HdrType_t, MI_ISP_IQ_SetHdr);
            break;
        case E_API20_LSC:
            MI_RESETAPI(MI_ISP_IQ_LscType_t, MI_ISP_IQ_SetLsc);
            break;
        case E_API20_LSC_CTRL:
            MI_RESETAPI(MI_ISP_IQ_LscCtrlType_t, MI_ISP_IQ_SetLscCtrl);
            break;
        case E_API20_ALSC_CTRL:
            MI_RESETAPI(MI_ISP_IQ_AlscCtrlType_t, MI_ISP_IQ_SetAlscCtrl);
            break;
        case E_API20_PFC:
            MI_RESETAPI(MI_ISP_IQ_PfcType_t, MI_ISP_IQ_SetPfc);
            break;
        case E_API20_SIIR:
            MI_RESETAPI(MI_ISP_IQ_NrChromaType_t, MI_ISP_IQ_SetNrChroma);
            break;
        case E_API20_DM:
            MI_RESETAPI(MI_ISP_IQ_DemosaicType_t, MI_ISP_IQ_SetDemosaic);
            break;
        default:
            s32Ret = -1;
            ISPMID_DBG("[%s] [Error] API ID = %3d is not support!\n", __FUNCTION__, APIID);
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_IQ_ApiDisableAll(MI_U32 DevId, MI_U32 Channel)
{
    MI_S32 s32Ret = 0;

    return s32Ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_IQ_CaliItem_e eCaliItem)
{
    MI_S32 s32Ret;
    MI_ISP_IQ_ApiCaliFile_t sCaliFile;
    MI_U8 checksumVersion;

    memcpy(&sCaliFile, bindata_buf, sizeof(MI_ISP_IQ_ApiCaliFile_t));
    checksumVersion = (sCaliFile.u32CaliVer >> 8) & 0xFF;

    if ((sCaliFile.u32CaliVer & 0xFF) < 4)
    {
        ISPMID_DBG("[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", __FUNCTION__, sCaliFile.u32CaliVer);
        ISPMID_DBG("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, Reserved[3] = 0x%08X\n", __FUNCTION__,
                   sCaliFile.u32DataSize, sCaliFile.u32Checksum, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }
    else
    {
        ISPMID_DBG("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n", __FUNCTION__,
                   sCaliFile.u32CaliVer, sCaliFile.u32DataSize, sCaliFile.u32Checksum,
                   MI_ISP_IQ_ApiCrc32(bindata_buf + sizeof(MI_ISP_IQ_ApiCaliFile_t), sCaliFile.u32DataSize - sizeof(MI_ISP_IQ_ApiCaliFile_t)));
        ISPMID_DBG("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }

    if (checksumVersion == 0 || sCaliFile.u32Checksum == MI_ISP_IQ_ApiCrc32(bindata_buf + sizeof(MI_ISP_IQ_ApiCaliFile_t), sCaliFile.u32DataSize - sizeof(MI_ISP_IQ_ApiCaliFile_t)))
    {
        ISPMID_DBG("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__,
                   (eCaliItem == E_SS_CALI_ITEM_AWB) ? " AWB" :
                   (eCaliItem == E_SS_CALI_ITEM_OBC) ? " OBC" :
                   (eCaliItem == E_SS_CALI_ITEM_SDC) ? " SDC" :
                   (eCaliItem == E_SS_CALI_ITEM_LSC) ? " LSC" :
                   (eCaliItem == E_SS_CALI_ITEM_ALSC) ? "ALSC" :
                   (eCaliItem == E_SS_CALI_ITEM_AWB_EX) ? "AWB_EX" :
                   (eCaliItem == E_SS_CALI_ITEM_FPN) ? "FPN" :
                   (eCaliItem == E_SS_CALI_ITEM_NE) ? "NE" : "UNKNOWN");

        switch (eCaliItem)
        {
            case E_SS_CALI_ITEM_AWB:
                MI_SETCALI(0x240f);
                break;
            case E_SS_CALI_ITEM_OBC:
                MI_SETCALI(0x2410);
                break;
            case E_SS_CALI_ITEM_SDC:
                MI_SETCALI(0x2414);
                break;
            case E_SS_CALI_ITEM_ALSC:
                MI_SETCALI(0x2415);
                break;
            case E_SS_CALI_ITEM_LSC:
                MI_SETCALI(0x2417);
                break;
            case E_SS_CALI_ITEM_AWB_EX:
                MI_SETCALI(0x2418);
                break;
            case E_SS_CALI_ITEM_FPN:
                MI_SETCALI(0x2416);
                break;
            case E_SS_CALI_ITEM_NE:
                MI_SETCALI(0x2419);
                break;
            default:
                ISPMID_DBG("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, 3697);
                s32Ret = -1;
                break;
        }
    }
    else
    {
        ISPMID_DBG("[%s] Input calibration data - Checksum error!\n", __FUNCTION__);
        s32Ret = -1;
    }

    return s32Ret;
}
