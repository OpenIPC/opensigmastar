#include "cam_os_wrapper.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/drv/pub/mi_isp_3a_datatype.h"
#include "../../inc/isplog.h"
#include "../../../ispalgo/hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/mi_isp_general.h"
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

MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len);
MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetOBC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetOBC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHSV(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHSV(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFPN(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFPN(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetPFC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetPFC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetEffect(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetEffect(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetALSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetALSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data);
MI_S32 MI_ISP_IQ_GetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data);
MI_S32 MI_ISP_IQ_SetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_OFFSET_t *data);
MI_S32 MI_ISP_IQ_GetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_OFFSET_t *data);
MI_S32 MI_ISP_IQ_SetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_STITCH_LPF_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_STITCH_LPF_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AwbAlign_t *data);
MI_S32 MI_ISP_IQ_GetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AwbAlign_t *data);
MI_S32 MI_ISP_IQ_SetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
MI_S32 MI_ISP_IQ_GetIQind(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_INDEX_e *data);
MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
MI_S32 MI_ISP_IQ_QueryCCMInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetTEMP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetTEMP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetTEMP_INFO(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_IQ_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetEVComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
MI_S32 MI_ISP_AE_GetEVComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
MI_S32 MI_ISP_AE_GetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
MI_S32 MI_ISP_AE_GetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
MI_S32 MI_ISP_AE_SetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_GetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryStrategyEXInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
MI_S32 MI_ISP_AE_GetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
MI_S32 MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LUMA_WGT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LUMA_WGT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_AE_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data);
MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCurCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetHWStats_Cus(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data);
MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
MI_S32 MI_ISP_AWB_GetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
MI_S32 MI_ISP_AWB_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data);
MI_S32 MI_ISP_AWB_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data);
MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data);
MI_S32 MI_ISP_AF_SetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YPARAM_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YPARAM_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_SOURCE_TYPE_e *data);
MI_S32 MI_ISP_AF_GetHWSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_SOURCE_TYPE_e *data);
MI_S32 MI_ISP_AF_SetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_PREFILTER_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_PREFILTER_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YMAP_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YMAP_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_LDG_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_LDG_TYPE_t *data);
MI_S32 MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data);
MI_S32 MI_ISP_AF_GetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data);
MI_S32 MI_ISP_AF_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_QUERY_INFO_TYPE_t *data);
MI_S32 MI_ISP_ALGO_SET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf);
MI_S32 MI_ISP_ALGO_GET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf);
MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWWin(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWSource(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetTEMP(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
inline void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param);
MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf);
MI_S32 MI_ISP_ALGO_API_CmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key);
MI_S32 MI_ISP_API_Reset(MI_U32 DevId, MI_U32 Channel, MI_U16 APIID);
MI_S32 MI_ISP_ALGO_API_DisableAllApi(MI_U32 DevId, MI_U32 Channel);
MI_S32 MI_ISP_ALGO_API_CmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem);

MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len)
{
    MI_U32 i;
    MI_U32 crc = 0xFFFFFFFF;

    for (i = 0; i < len; i++)
    {
        crc -= data[i];
    }

    return ~crc;
}

MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_SETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1002, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_SETAPI(0x1003, MI_ISP_IQ_FAST_MODE_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_GETAPI(0x1003, MI_ISP_IQ_FAST_MODE_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_SETAPI(0x1004, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_GETAPI(0x1004, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_SETAPI(0x1005, MI_ISP_IQ_CONTRAST_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_GETAPI(0x1005, MI_ISP_IQ_CONTRAST_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_SETAPI(0x1007, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1007, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_SETAPI(0x1006, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1006, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1008, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1008, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1009, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1009, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1036, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1036, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_SETAPI(0x100a, MI_ISP_IQ_SATURATION_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_GETAPI(0x100a, MI_ISP_IQ_SATURATION_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_SETAPI(0x100b, MI_ISP_IQ_DEFOG_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_GETAPI(0x100b, MI_ISP_IQ_DEFOG_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_SETAPI(0x100c, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_GETAPI(0x100c, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_SETAPI(0x100d, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_GETAPI(0x100d, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_SETAPI(0x100e, MI_ISP_IQ_NR3D_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_GETAPI(0x100e, MI_ISP_IQ_NR3D_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_SETAPI(0x1025, MI_ISP_IQ_NR3D_P1_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_GETAPI(0x1025, MI_ISP_IQ_NR3D_P1_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_SETAPI(0x100f, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_GETAPI(0x100f, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_SETAPI(0x1010, MI_ISP_IQ_NRLUMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_GETAPI(0x1010, MI_ISP_IQ_NRLUMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_SETAPI(0x1011, MI_ISP_IQ_NRChroma_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_GETAPI(0x1011, MI_ISP_IQ_NRChroma_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_SETAPI(0x1012, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_GETAPI(0x1012, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_SETAPI(0x1013, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_GETAPI(0x1013, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetOBC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_SETAPI(0x1014, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetOBC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1014, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_SETAPI(0x1015, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1015, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_SETAPI(0x1016, MI_ISP_IQ_WDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_GETAPI(0x1016, MI_ISP_IQ_WDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_SETAPI(0x1026, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_GETAPI(0x1026, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_SETAPI(0x1035, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_GETAPI(0x1035, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_SETAPI(0x1017, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_GETAPI(0x1017, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_SETAPI(0x102b, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_GETAPI(0x102b, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHSV(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_SETAPI(0x1018, MI_ISP_IQ_HSV_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHSV(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_GETAPI(0x1018, MI_ISP_IQ_HSV_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_SETAPI(0x1019, MI_ISP_IQ_RGBIR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_GETAPI(0x1019, MI_ISP_IQ_RGBIR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetFPN(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_SETAPI(0x101a, MI_ISP_IQ_FPN_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFPN(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_GETAPI(0x101a, MI_ISP_IQ_FPN_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetPFC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_SETAPI(0x101b, MI_ISP_IQ_PFC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetPFC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_GETAPI(0x101b, MI_ISP_IQ_PFC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_SETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_GETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_SETAPI(0x1027, MI_ISP_IQ_R2Y_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_GETAPI(0x1027, MI_ISP_IQ_R2Y_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_SETAPI(0x101d, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_GETAPI(0x101d, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_SETAPI(0x101e, MI_ISP_IQ_HDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_GETAPI(0x101e, MI_ISP_IQ_HDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetEffect(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_SETAPI(0x101f, MI_ISP_IQ_EFFECT_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetEffect(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_GETAPI(0x101f, MI_ISP_IQ_EFFECT_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_SETAPI(0x1020, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_GETAPI(0x1020, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_SETAPI(0x1021, MI_ISP_IQ_LSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_GETAPI(0x1021, MI_ISP_IQ_LSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_SETAPI(0x1029, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x1029, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetALSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_SETAPI(0x1028, MI_ISP_IQ_ALSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetALSC(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_GETAPI(0x1028, MI_ISP_IQ_ALSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_SETAPI(0x102a, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x102a, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_SETAPI(0x103c, MI_ISP_IQ_ALSC_ADJ_t);
}

MI_S32 MI_ISP_IQ_GetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_GETAPI(0x103c, MI_ISP_IQ_ALSC_ADJ_t);
}

MI_S32 MI_ISP_IQ_SetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_OFFSET_t *data)
{
    MI_SETAPI(0x103d, MI_ISP_IQ_ALSC_OFFSET_t);
}

MI_S32 MI_ISP_IQ_GetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_OFFSET_t *data)
{
    MI_GETAPI(0x103d, MI_ISP_IQ_ALSC_OFFSET_t);
}

MI_S32 MI_ISP_IQ_SetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_STITCH_LPF_TYPE_t *data)
{
    MI_SETAPI(0x103e, MI_ISP_IQ_STITCH_LPF_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_STITCH_LPF_TYPE_t *data)
{
    MI_GETAPI(0x103e, MI_ISP_IQ_STITCH_LPF_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AwbAlign_t *data)
{
    MI_SETAPI(0x103f, MI_ISP_IQ_AwbAlign_t);
}

MI_S32 MI_ISP_IQ_GetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AwbAlign_t *data)
{
    MI_GETAPI(0x103f, MI_ISP_IQ_AwbAlign_t);
}

MI_S32 MI_ISP_IQ_SetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_SETAPI(0x102d, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102d, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_SETAPI(0x102e, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102e, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_SETAPI(0x1037, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_GETAPI(0x1037, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_SETAPI(0x102f, MI_ISP_IQ_PFC_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_GETAPI(0x102f, MI_ISP_IQ_PFC_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_SETAPI(0x1030, MI_ISP_IQ_HDR_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1030, MI_ISP_IQ_HDR_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_SETAPI(0x1031, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_GETAPI(0x1031, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_SETAPI(0x1032, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_GETAPI(0x1032, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_SETAPI(0x1022, MI_ISP_IQ_PARAM_MODE_e);
}

MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_GETAPI(0x1022, MI_ISP_IQ_PARAM_MODE_e);
}

MI_S32 MI_ISP_IQ_GetIQind(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_INDEX_e *data)
{
    MI_GETAPI(0x2802, MI_ISP_IQ_INDEX_e);
}

MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_SETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_GETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

MI_S32 MI_ISP_IQ_QueryCCMInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data)
{
    MI_GETAPI(0x102c, MI_ISP_IQ_CCM_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_SETAPI(0x1033, MI_ISP_IQ_DUMMY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_GETAPI(0x1033, MI_ISP_IQ_DUMMY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_SETAPI(0x1034, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1034, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetTEMP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_SETAPI(0x1038, MI_ISP_IQ_TEMP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetTEMP(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_GETAPI(0x1038, MI_ISP_IQ_TEMP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetTEMP_INFO(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1039, MI_ISP_IQ_TEMP_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_S32 s32Ret;
    MI_S32 s32Ret2;

    s32Ret = MI_ISP_AE_SetDayNightDetection(DevId, Channel, data);
    s32Ret2 = MI_ISP_AWB_SetDayNightDetection(DevId, Channel, data);

    return s32Ret & s32Ret2;
}

MI_S32 MI_ISP_IQ_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_GETAPI(0x1807, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
}

MI_S32 MI_ISP_IQ_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data)
{
    MI_S32 s32Ret;
    MI_S32 s32Ret2;

    s32Ret = MI_ISP_AE_QueryDayNightInfo(DevId, Channel, data);
    s32Ret2 = MI_ISP_AWB_QueryDayNightInfo(DevId, Channel, data);

    return s32Ret & s32Ret2;
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data)
{
    MI_GETAPI(0x1401, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1402, MI_ISP_AE_EXPO_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetEVComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_SETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

MI_S32 MI_ISP_AE_GetEVComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_GETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_SETAPI(0x1404, MI_ISP_AE_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_GETAPI(0x1404, MI_ISP_AE_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_SETAPI(0x1405, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1405, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_SETAPI(0x1412, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1412, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_SETAPI(0x1406, MI_ISP_SM_STATE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_GETAPI(0x1406, MI_ISP_SM_STATE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_SETAPI(0x1407, MI_ISP_AE_INTP_LUT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_GETAPI(0x1407, MI_ISP_AE_INTP_LUT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_SETAPI(0x1408, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_GETAPI(0x1408, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_SETAPI(0x1409, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_GETAPI(0x1409, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_SETAPI(0x140a, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140a, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_SETAPI(0x140b, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140b, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_SETAPI(0x140c, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_GETAPI(0x140c, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x140d, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x140d, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_SETAPI(0x140e, MI_ISP_AE_FLICKER_TYPE_e);
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_GETAPI(0x140e, MI_ISP_AE_FLICKER_TYPE_e);
}

MI_S32 MI_ISP_AE_SetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_SETAPI(0x1413, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_GetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_GETAPI(0x1413, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1414, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_SETAPI(0x140f, MI_ISP_AE_STRATEGY_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_GETAPI(0x140f, MI_ISP_AE_STRATEGY_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_SETAPI(0x1416, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1416, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryStrategyEXInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1417, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_SETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_GETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_SETAPI(0x1411, MI_ISP_AE_HDR_TYPE_t);
}

MI_S32 MI_ISP_AE_GetHDR(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_GETAPI(0x1411, MI_ISP_AE_HDR_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_SETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_GETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

MI_S32 MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LUMA_WGT_TYPE_t *data)
{
    MI_SETAPI(0x141d, MI_ISP_AE_LUMA_WGT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LUMA_WGT_TYPE_t *data)
{
    MI_GETAPI(0x141d, MI_ISP_AE_LUMA_WGT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_SETAPI(0x1418, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
}

MI_S32 MI_ISP_AE_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_GETAPI(0x1418, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1419, MI_ISP_DAYNIGHT_INFO_TYPE_t);
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1801, MI_ISP_AWB_QUERY_INFO_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1802, MI_ISP_AWB_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1802, MI_ISP_AWB_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_SETAPI(0x1803, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1803, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_SETAPI(0x1804, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_GETAPI(0x1804, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_SETAPI(0x2c03, MI_ISP_AWB_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c03, MI_ISP_AWB_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCurCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c06, MI_ISP_AWB_CUR_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data)
{
    MI_GETAPI(0x2c04, MI_ISP_AWB_CT_STATISTICS_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetHWStats_Cus(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_GETAPI(0x2e07, MI_ISP_AWB_HW_STATISTICS_t);
}

MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data)
{
    MI_S32 s32Ret;
    MI_ISP_AWB_HW_STATISTICS_t *pAWBHWstatic;

    pAWBHWstatic = CamOsMemCalloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t), 1);

    s32Ret = MI_ISP_AWB_GetHWStats_Cus(DevId, Channel, pAWBHWstatic);

    memcpy(data, pAWBHWstatic->nAvg, sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t));

    CamOsMemRelease(pAWBHWstatic);
    return s32Ret;
}

MI_S32 MI_ISP_AWB_SetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_SETAPI(0x1806, MI_ISP_AWB_CTMWB_PARAM_t);
}

MI_S32 MI_ISP_AWB_GetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_GETAPI(0x1806, MI_ISP_AWB_CTMWB_PARAM_t);
}

MI_S32 MI_ISP_AWB_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_SETAPI(0x1807, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_DETECTION_TYPE_t *data)
{
    MI_GETAPI(0x1807, MI_ISP_DAYNIGHT_DETECTION_TYPE_t);
}

MI_S32 MI_ISP_AWB_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_DAYNIGHT_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1808, MI_ISP_DAYNIGHT_INFO_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_SETAPI(0x1809, MI_ISP_AWB_STABILIZER_PARAM_t);
}

MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_GETAPI(0x1809, MI_ISP_AWB_STABILIZER_PARAM_t);
}

MI_S32 MI_ISP_AF_SetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_SETAPI(0x1c01, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_GETAPI(0x1c01, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_SETAPI(0x1c02, MI_ISP_AF_HW_WIN_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_GETAPI(0x1c02, MI_ISP_AF_HW_WIN_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1c03, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1c03, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_SETAPI(0x1c04, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_GETAPI(0x1c04, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YPARAM_TYPE_t *data)
{
    MI_SETAPI(0x1c05, MI_ISP_AF_HW_YPARAM_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YPARAM_TYPE_t *data)
{
    MI_GETAPI(0x1c05, MI_ISP_AF_HW_YPARAM_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_SOURCE_TYPE_e *data)
{
    MI_SETAPI(0x1c06, MI_ISP_AF_HW_SOURCE_TYPE_e);
}

MI_S32 MI_ISP_AF_GetHWSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_SOURCE_TYPE_e *data)
{
    MI_GETAPI(0x1c06, MI_ISP_AF_HW_SOURCE_TYPE_e);
}

MI_S32 MI_ISP_AF_SetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_PREFILTER_TYPE_t *data)
{
    MI_SETAPI(0x1c07, MI_ISP_AF_HW_PREFILTER_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_PREFILTER_TYPE_t *data)
{
    MI_GETAPI(0x1c07, MI_ISP_AF_HW_PREFILTER_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YMAP_TYPE_t *data)
{
    MI_SETAPI(0x1c08, MI_ISP_AF_HW_YMAP_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_YMAP_TYPE_t *data)
{
    MI_GETAPI(0x1c08, MI_ISP_AF_HW_YMAP_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_LDG_TYPE_t *data)
{
    MI_SETAPI(0x1c09, MI_ISP_AF_HW_LDG_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HW_LDG_TYPE_t *data)
{
    MI_GETAPI(0x1c09, MI_ISP_AF_HW_LDG_TYPE_t);
}

MI_S32 MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1c29, MI_ISP_AF_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1c29, MI_ISP_AF_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_SETAPI(0x1c2a, MI_ISP_AF_MOTOR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_GETAPI(0x1c2a, MI_ISP_AF_MOTOR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x1c2b, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x1c2b, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_SETAPI(0x1c2c, MI_ISP_AF_ONESHOT_TYPE_t);
}

MI_S32 MI_ISP_AF_GetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_GETAPI(0x1c2c, MI_ISP_AF_ONESHOT_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_SETAPI(0x1c2d, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_GETAPI(0x1c2d, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_SETAPI(0x1c2e, MI_ISP_AF_SEARCH_START_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_GETAPI(0x1c2e, MI_ISP_AF_SEARCH_START_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_SETAPI(0x1c2f, MI_ISP_AF_SEARCH_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_GETAPI(0x1c2f, MI_ISP_AF_SEARCH_TYPE_t);
}

MI_S32 MI_ISP_AF_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_QUERY_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1c30, MI_ISP_AF_QUERY_INFO_TYPE_t);
}

MI_S32 MI_ISP_ALGO_SET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case 0x1001:
            MI_SETALL(MI_ISP_IQ_VERSION_INFO_TYPE_t, MI_ISP_IQ_SetVersionInfo);
            break;
        case 0x1003:
            MI_SETALL(MI_ISP_IQ_FAST_MODE_TYPE_t, MI_ISP_IQ_SetFastMode);
            break;
        case 0x1004:
            MI_SETALL(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_SetColorToGray);
            break;
        case 0x1005:
            MI_SETALL(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_SetContrast);
            break;
        case 0x1006:
            MI_SETALL(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_SetBrightness);
            break;
        case 0x1007:
            MI_SETALL(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_SetLightness);
            break;
        case 0x1008:
            MI_SETALL(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_SetRGBGamma);
            break;
        case 0x1009:
            MI_SETALL(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_SetYUVGamma);
            break;
        case 0x100a:
            MI_SETALL(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_SetSaturation);
            break;
        case 0x100b:
            MI_SETALL(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_SetDefog);
            break;
        case 0x100c:
            MI_SETALL(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_SetRGBMatrix);
            break;
        case 0x100d:
            MI_SETALL(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_SetFalseColor);
            break;
        case 0x100e:
            MI_SETALL(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_SetNR3D);
            break;
        case 0x100f:
            MI_SETALL(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_SetNRDeSpike);
            break;
        case 0x1010:
            MI_SETALL(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_SetNRLuma);
            break;
        case 0x1011:
            MI_SETALL(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_SetNRChroma);
            break;
        case 0x1012:
            MI_SETALL(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_SetSharpness);
            break;
        case 0x1013:
            MI_SETALL(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_SetCrossTalk);
            break;
        case 0x1014:
            MI_SETALL(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC);
            break;
        case 0x1015:
            MI_SETALL(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC_P1);
            break;
        case 0x1016:
            MI_SETALL(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_SetWDR);
            break;
        case 0x1017:
            MI_SETALL(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_SetDynamicDP);
            break;
        case 0x1018:
            MI_SETALL(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_SetHSV);
            break;
        case 0x1019:
            MI_SETALL(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_SetRGBIR);
            break;
        case 0x101a:
            MI_SETALL(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_SetFPN);
            break;
        case 0x101b:
            MI_SETALL(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_SetPFC);
            break;
        case 0x101c:
            MI_SETALL(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_SetDEMOSAIC);
            break;
        case 0x101d:
            MI_SETALL(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_SetCOLORTRANS);
            break;
        case 0x101e:
            MI_SETALL(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_SetHDR);
            break;
        case 0x101f:
            MI_SETALL(MI_ISP_IQ_EFFECT_TYPE_t, MI_ISP_IQ_SetEffect);
            break;
        case 0x1020:
            MI_SETALL(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t, MI_ISP_IQ_SetEnSysMcnrMemory);
            break;
        case 0x1021:
            MI_SETALL(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_SetLSC);
            break;
        case 0x1022:
            MI_SETALL(MI_ISP_IQ_PARAM_MODE_e, MI_ISP_IQ_SetIQMode);
            break;
        case 0x1025:
            MI_SETALL(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_SetNR3D_P1);
            break;
        case 0x1026:
            MI_SETALL(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_SetWDRCurveAdv);
            break;
        case 0x1027:
            MI_SETALL(MI_ISP_IQ_R2Y_TYPE_t, MI_ISP_IQ_SetR2Y);
            break;
        case 0x1028:
            MI_SETALL(MI_ISP_IQ_ALSC_TYPE_t, MI_ISP_IQ_SetALSC);
            break;
        case 0x1029:
            MI_SETALL(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_SetLSC_CTRL);
            break;
        case 0x102a:
            MI_SETALL(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_SetALSC_CTRL);
            break;
        case 0x103c:
            MI_SETALL(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_SetALSC_ADJ);
            break;
        case 0x103d:
            MI_SETALL(MI_ISP_IQ_ALSC_OFFSET_t, MI_ISP_IQ_SetALSC_OFFSET);
            break;
        case 0x103e:
            MI_SETALL(MI_ISP_IQ_STITCH_LPF_TYPE_t, MI_ISP_IQ_SetSTITCH_LPF);
            break;
        case 0x103f:
            MI_SETALL(MI_ISP_IQ_AwbAlign_t, MI_ISP_IQ_SetAwbAlign);
            break;
        case 0x102b:
            MI_SETALL(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, MI_ISP_IQ_SetDynamicDP_CLUSTER);
            break;
        case 0x102d:
            MI_SETALL(MI_ISP_IQ_NRLuma_Adv_TYPE_t, MI_ISP_IQ_SetNRLuma_Adv);
            break;
        case 0x102e:
            MI_SETALL(MI_ISP_IQ_NRChroma_Adv_TYPE_t, MI_ISP_IQ_SetNRChroma_Adv);
            break;
        case 0x102f:
            MI_SETALL(MI_ISP_IQ_PFC_EX_TYPE_t, MI_ISP_IQ_SetPFC_EX);
            break;
        case 0x1030:
            MI_SETALL(MI_ISP_IQ_HDR_EX_TYPE_t, MI_ISP_IQ_SetHDR_EX);
            break;
        case 0x1031:
            MI_SETALL(MI_ISP_IQ_SHARPNESS_EX_TYPE_t, MI_ISP_IQ_SetSHP_EX);
            break;
        case 0x1032:
            MI_SETALL(MI_ISP_IQ_NR3D_EX_TYPE_t, MI_ISP_IQ_SetNR3D_EX);
            break;
        case 0x1033:
            MI_SETALL(MI_ISP_IQ_DUMMY_TYPE_t, MI_ISP_IQ_SetDUMMY);
            break;
        case 0x1034:
            MI_SETALL(MI_ISP_IQ_DUMMY_EX_TYPE_t, MI_ISP_IQ_SetDUMMY_EX);
            break;
        case 0x1035:
            MI_SETALL(MI_ISP_IQ_WDRCurveFull_TYPE_t, MI_ISP_IQ_SetWDRCurveFull);
            break;
        case 0x1036:
            MI_SETALL(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, MI_ISP_IQ_SetAdaptiveGamma);
            break;
        case 0x1037:
            MI_SETALL(MI_ISP_IQ_NRChroma_Pre_TYPE_t, MI_ISP_IQ_SetNRChroma_Pre);
            break;
        case 0x1038:
            MI_SETALL(MI_ISP_IQ_TEMP_TYPE_t, MI_ISP_IQ_SetTEMP);
            break;
        case 0x103a:
            MI_SETALL(MI_ISP_DAYNIGHT_DETECTION_TYPE_t, MI_ISP_IQ_SetDayNightDetection);
            break;
        case 0x1403:
            MI_SETALL(MI_ISP_AE_EV_COMP_TYPE_t, MI_ISP_AE_SetEVComp);
            break;
        case 0x1404:
            MI_SETALL(MI_ISP_AE_MODE_TYPE_e, MI_ISP_AE_SetExpoMode);
            break;
        case 0x1405:
            MI_SETALL(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualExpo);
            break;
        case 0x1406:
            MI_SETALL(MI_ISP_SM_STATE_TYPE_e, MI_ISP_AE_SetState);
            break;
        case 0x1407:
            MI_SETALL(MI_ISP_AE_INTP_LUT_TYPE_t, MI_ISP_AE_SetTarget);
            break;
        case 0x1408:
            MI_SETALL(MI_ISP_AE_CONV_CONDITON_TYPE_t, MI_ISP_AE_SetConverge);
            break;
        case 0x1409:
            MI_SETALL(MI_ISP_AE_EXPO_LIMIT_TYPE_t, MI_ISP_AE_SetExposureLimit);
            break;
        case 0x140a:
            MI_SETALL(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainLongExpoTable);
            break;
        case 0x140b:
            MI_SETALL(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainShortExpoTable);
            break;
        case 0x140c:
            MI_SETALL(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e, MI_ISP_AE_SetWinWgtType);
            break;
        case 0x140d:
            MI_SETALL(MI_ISP_AE_WIN_WEIGHT_TYPE_t, MI_ISP_AE_SetWinWgt);
            break;
        case 0x140e:
            MI_SETALL(MI_ISP_AE_FLICKER_TYPE_e, MI_ISP_AE_SetFlicker);
            break;
        case 0x1413:
            MI_SETALL(MI_ISP_AE_FLICKER_EX_TYPE_t, MI_ISP_AE_SetFlickerEX);
            break;
        case 0x140f:
            MI_SETALL(MI_ISP_AE_STRATEGY_TYPE_t, MI_ISP_AE_SetStrategy);
            break;
        case 0x1416:
            MI_SETALL(MI_ISP_AE_STRATEGY_EX_TYPE_t, MI_ISP_AE_SetStrategyEX);
            break;
        case 0x1410:
            MI_SETALL(MI_ISP_AE_RGBIR_AE_TYPE_t, MI_ISP_AE_SetRGBIRAE);
            break;
        case 0x1411:
            MI_SETALL(MI_ISP_AE_HDR_TYPE_t, MI_ISP_AE_SetHDR);
            break;
        case 0x1412:
            MI_SETALL(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualShortExpo);
            break;
        case 0x1415:
            MI_SETALL(MI_ISP_AE_STABILIZER_TYPE_t, MI_ISP_AE_SetStabilizer);
            break;
        case 0x141d:
            MI_SETALL(MI_ISP_AE_LUMA_WGT_TYPE_t, MI_ISP_AE_SetLumaWgt);
            break;
        case 0x1802:
            MI_SETALL(MI_ISP_AWB_ATTR_TYPE_t, MI_ISP_AWB_SetAttr);
            break;
        case 0x1803:
            MI_SETALL(MI_ISP_AWB_ATTR_EX_TYPE_t, MI_ISP_AWB_SetAttrEx);
            break;
        case 0x1804:
            MI_SETALL(MI_ISP_AWB_MULTILS_LS_TYPE_t, MI_ISP_AWB_SetMultiLSAttr);
            break;
        case 0x1805:
            MI_SETALL(MI_ISP_AWB_CT_WEIGHT_TYPE_t, MI_ISP_AWB_SetCTWeight);
            break;
        case 0x1806:
            MI_SETALL(MI_ISP_AWB_CTMWB_PARAM_t, MI_ISP_AWB_SetCTMwbAttr);
            break;
        case 0x1809:
            MI_SETALL(MI_ISP_AWB_STABILIZER_PARAM_t, MI_ISP_AWB_SetStabilizer);
            break;
        case 0x1c01:
            MI_SETALL(MI_ISP_AF_HW_ROI_MODE_TYPE_t, MI_ISP_AF_SetHWRoiMode);
            break;
        case 0x1c02:
            MI_SETALL(MI_ISP_AF_HW_WIN_TYPE_t, MI_ISP_AF_SetHWWin);
            break;
        case 0x1c03:
            MI_SETALL(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, MI_ISP_AF_SetHWFilterAttr);
            break;
        case 0x1c04:
            MI_SETALL(MI_ISP_AF_HW_FILTERSQ_TYPE_t, MI_ISP_AF_SetHWFilterSq);
            break;
        case 0x1c05:
            MI_SETALL(MI_ISP_AF_HW_YPARAM_TYPE_t, MI_ISP_AF_SetHWYParam);
            break;
        case 0x1c06:
            MI_SETALL(MI_ISP_AF_HW_SOURCE_TYPE_e, MI_ISP_AF_SetHWSource);
            break;
        case 0x1c07:
            MI_SETALL(MI_ISP_AF_HW_PREFILTER_TYPE_t, MI_ISP_AF_SetHWPreFilter);
            break;
        case 0x1c08:
            MI_SETALL(MI_ISP_AF_HW_YMAP_TYPE_t, MI_ISP_AF_SetHWYMap);
            break;
        case 0x1c09:
            MI_SETALL(MI_ISP_AF_HW_LDG_TYPE_t, MI_ISP_AF_SetHWLdg);
            break;
        case 0x1c29:
            MI_SETALL(MI_ISP_AF_ATTR_TYPE_t, MI_ISP_AF_SetAttr);
            break;
        case 0x1c2a:
            MI_SETALL(MI_ISP_AF_MOTOR_TYPE_t, MI_ISP_AF_SetMotor);
            break;
        case 0x1c2b:
            MI_SETALL(MI_ISP_AF_ACC_WEIGHT_TYPE_t, MI_ISP_AF_SetAccWeight);
            break;
        case 0x1c2c:
            MI_SETALL(MI_ISP_AF_ONESHOT_TYPE_t, MI_ISP_AF_SetOneShot);
            break;
        case 0x1c2d:
            MI_SETALL(MI_ISP_AF_SCENE_CHANGE_TYPE_t, MI_ISP_AF_SetSceneChange);
            break;
        case 0x1c2e:
            MI_SETALL(MI_ISP_AF_SEARCH_START_TYPE_t, MI_ISP_AF_SetSearchStart);
            break;
        case 0x1c2f:
            MI_SETALL(MI_ISP_AF_SEARCH_TYPE_t, MI_ISP_AF_SetSearch);
            break;
        case 0x240f:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, SS_CALI_ITEM_AWB);
            break;
        case 0x2410:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, SS_CALI_ITEM_OBC);
            break;
        case 0x2414:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, SS_CALI_ITEM_SDC);
            break;
        case 0x2415:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, SS_CALI_ITEM_ALSC);
            break;
        case 0x2417:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, SS_CALI_ITEM_LSC);
            break;
        case 0x2c03:
            MI_SETALL(MI_ISP_AWB_CT_CALI_TYPE_t, MI_ISP_AWB_SetCTCaliAttr);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_ALGO_GET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case 0x1001:
            MI_GETALL(MI_ISP_IQ_VERSION_INFO_TYPE_t, MI_ISP_IQ_GetVersionInfo);
            break;
        case 0x1002:
            MI_GETALL(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t, MI_ISP_IQ_GetParaInitStatus);
            break;
        case 0x1003:
            MI_GETALL(MI_ISP_IQ_FAST_MODE_TYPE_t, MI_ISP_IQ_GetFastMode);
            break;
        case 0x1004:
            MI_GETALL(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_GetColorToGray);
            break;
        case 0x1005:
            MI_GETALL(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_GetContrast);
            break;
        case 0x1006:
            MI_GETALL(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_GetBrightness);
            break;
        case 0x1007:
            MI_GETALL(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_GetLightness);
            break;
        case 0x1008:
            MI_GETALL(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_GetRGBGamma);
            break;
        case 0x1009:
            MI_GETALL(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_GetYUVGamma);
            break;
        case 0x100a:
            MI_GETALL(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_GetSaturation);
            break;
        case 0x100b:
            MI_GETALL(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_GetDefog);
            break;
        case 0x100c:
            MI_GETALL(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_GetRGBMatrix);
            break;
        case 0x100d:
            MI_GETALL(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_GetFalseColor);
            break;
        case 0x100e:
            MI_GETALL(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_GetNR3D);
            break;
        case 0x100f:
            MI_GETALL(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_GetNRDeSpike);
            break;
        case 0x1010:
            MI_GETALL(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_GetNRLuma);
            break;
        case 0x1011:
            MI_GETALL(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_GetNRChroma);
            break;
        case 0x1012:
            MI_GETALL(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_GetSharpness);
            break;
        case 0x1013:
            MI_GETALL(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_GetCrossTalk);
            break;
        case 0x1014:
            MI_GETALL(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_GetOBC);
            break;
        case 0x1015:
            MI_GETALL(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_GetOBC_P1);
            break;
        case 0x1016:
            MI_GETALL(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_GetWDR);
            break;
        case 0x1017:
            MI_GETALL(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_GetDynamicDP);
            break;
        case 0x1018:
            MI_GETALL(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_GetHSV);
            break;
        case 0x1019:
            MI_GETALL(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_GetRGBIR);
            break;
        case 0x101a:
            MI_GETALL(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_GetFPN);
            break;
        case 0x101b:
            MI_GETALL(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_GetPFC);
            break;
        case 0x101c:
            MI_GETALL(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_GetDEMOSAIC);
            break;
        case 0x101d:
            MI_GETALL(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_GetCOLORTRANS);
            break;
        case 0x101e:
            MI_GETALL(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_GetHDR);
            break;
        case 0x101f:
            MI_GETALL(MI_ISP_IQ_EFFECT_TYPE_t, MI_ISP_IQ_GetEffect);
            break;
        case 0x1020:
            MI_GETALL(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t, MI_ISP_IQ_GetEnSysMcnrMemory);
            break;
        case 0x1021:
            MI_GETALL(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_GetLSC);
            break;
        case 0x1022:
            MI_GETALL(MI_ISP_IQ_PARAM_MODE_e, MI_ISP_IQ_GetIQMode);
            break;
        case 0x1025:
            MI_GETALL(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_GetNR3D_P1);
            break;
        case 0x1026:
            MI_GETALL(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_GetWDRCurveAdv);
            break;
        case 0x1027:
            MI_GETALL(MI_ISP_IQ_R2Y_TYPE_t, MI_ISP_IQ_GetR2Y);
            break;
        case 0x1028:
            MI_GETALL(MI_ISP_IQ_ALSC_TYPE_t, MI_ISP_IQ_GetALSC);
            break;
        case 0x1029:
            MI_GETALL(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_GetLSC_CTRL);
            break;
        case 0x102a:
            MI_GETALL(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_GetALSC_CTRL);
            break;
        case 0x103c:
            MI_GETALL(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_GetALSC_ADJ);
            break;
        case 0x103d:
            MI_GETALL(MI_ISP_IQ_ALSC_OFFSET_t, MI_ISP_IQ_GetALSC_OFFSET);
            break;
        case 0x103e:
            MI_GETALL(MI_ISP_IQ_STITCH_LPF_TYPE_t, MI_ISP_IQ_GetSTITCH_LPF);
            break;
        case 0x103f:
            MI_GETALL(MI_ISP_IQ_AwbAlign_t, MI_ISP_IQ_GetAwbAlign);
            break;
        case 0x102b:
            MI_GETALL(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, MI_ISP_IQ_GetDynamicDP_CLUSTER);
            break;
        case 0x102c:
            MI_GETALL(MI_ISP_IQ_CCM_INFO_TYPE_t, MI_ISP_IQ_QueryCCMInfo);
            break;
        case 0x102d:
            MI_GETALL(MI_ISP_IQ_NRLuma_Adv_TYPE_t, MI_ISP_IQ_GetNRLuma_Adv);
            break;
        case 0x102e:
            MI_GETALL(MI_ISP_IQ_NRChroma_Adv_TYPE_t, MI_ISP_IQ_GetNRChroma_Adv);
            break;
        case 0x102f:
            MI_GETALL(MI_ISP_IQ_PFC_EX_TYPE_t, MI_ISP_IQ_GetPFC_EX);
            break;
        case 0x1030:
            MI_GETALL(MI_ISP_IQ_HDR_EX_TYPE_t, MI_ISP_IQ_GetHDR_EX);
            break;
        case 0x1031:
            MI_GETALL(MI_ISP_IQ_SHARPNESS_EX_TYPE_t, MI_ISP_IQ_GetSHP_EX);
            break;
        case 0x1032:
            MI_GETALL(MI_ISP_IQ_NR3D_EX_TYPE_t, MI_ISP_IQ_GetNR3D_EX);
            break;
        case 0x1033:
            MI_GETALL(MI_ISP_IQ_DUMMY_TYPE_t, MI_ISP_IQ_GetDUMMY);
            break;
        case 0x1034:
            MI_GETALL(MI_ISP_IQ_DUMMY_EX_TYPE_t, MI_ISP_IQ_GetDUMMY_EX);
            break;
        case 0x1035:
            MI_GETALL(MI_ISP_IQ_WDRCurveFull_TYPE_t, MI_ISP_IQ_GetWDRCurveFull);
            break;
        case 0x1036:
            MI_GETALL(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, MI_ISP_IQ_GetAdaptiveGamma);
            break;
        case 0x1037:
            MI_GETALL(MI_ISP_IQ_NRChroma_Pre_TYPE_t, MI_ISP_IQ_GetNRChroma_Pre);
            break;
        case 0x1038:
            MI_GETALL(MI_ISP_IQ_TEMP_TYPE_t, MI_ISP_IQ_GetTEMP);
            break;
        case 0x1039:
            MI_GETALL(MI_ISP_IQ_TEMP_INFO_TYPE_t, MI_ISP_IQ_GetTEMP_INFO);
            break;
        case 0x103a:
            MI_GETALL(MI_ISP_DAYNIGHT_DETECTION_TYPE_t, MI_ISP_IQ_GetDayNightDetection);
            break;
        case 0x103b:
            MI_GETALL(MI_ISP_DAYNIGHT_INFO_TYPE_t, MI_ISP_IQ_QueryDayNightInfo);
            break;
        case 0x1401:
            MI_GETALL(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t, MI_ISP_AE_GetHistoWghtY);
            break;
        case 0x1402:
            MI_GETALL(MI_ISP_AE_EXPO_INFO_TYPE_t, MI_ISP_AE_QueryExposureInfo);
            break;
        case 0x1403:
            MI_GETALL(MI_ISP_AE_EV_COMP_TYPE_t, MI_ISP_AE_GetEVComp);
            break;
        case 0x1404:
            MI_GETALL(MI_ISP_AE_MODE_TYPE_e, MI_ISP_AE_GetExpoMode);
            break;
        case 0x1405:
            MI_GETALL(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_GetManualExpo);
            break;
        case 0x1406:
            MI_GETALL(MI_ISP_SM_STATE_TYPE_e, MI_ISP_AE_GetState);
            break;
        case 0x1407:
            MI_GETALL(MI_ISP_AE_INTP_LUT_TYPE_t, MI_ISP_AE_GetTarget);
            break;
        case 0x1408:
            MI_GETALL(MI_ISP_AE_CONV_CONDITON_TYPE_t, MI_ISP_AE_GetConverge);
            break;
        case 0x1409:
            MI_GETALL(MI_ISP_AE_EXPO_LIMIT_TYPE_t, MI_ISP_AE_GetExposureLimit);
            break;
        case 0x140a:
            MI_GETALL(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_GetPlainLongExpoTable);
            break;
        case 0x140b:
            MI_GETALL(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_GetPlainShortExpoTable);
            break;
        case 0x140c:
            MI_GETALL(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e, MI_ISP_AE_GetWinWgtType);
            break;
        case 0x140d:
            MI_GETALL(MI_ISP_AE_WIN_WEIGHT_TYPE_t, MI_ISP_AE_GetWinWgt);
            break;
        case 0x140e:
            MI_GETALL(MI_ISP_AE_FLICKER_TYPE_e, MI_ISP_AE_GetFlicker);
            break;
        case 0x1413:
            MI_GETALL(MI_ISP_AE_FLICKER_EX_TYPE_t, MI_ISP_AE_GetFlickerEX);
            break;
        case 0x1414:
            MI_GETALL(MI_ISP_AE_FLICKER_EX_INFO_TYPE_t, MI_ISP_AE_QueryFlickerInfo);
            break;
        case 0x140f:
            MI_GETALL(MI_ISP_AE_STRATEGY_TYPE_t, MI_ISP_AE_GetStrategy);
            break;
        case 0x1416:
            MI_GETALL(MI_ISP_AE_STRATEGY_EX_TYPE_t, MI_ISP_AE_GetStrategyEX);
            break;
        case 0x1417:
            MI_GETALL(MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t, MI_ISP_AE_QueryStrategyEXInfo);
            break;
        case 0x1410:
            MI_GETALL(MI_ISP_AE_RGBIR_AE_TYPE_t, MI_ISP_AE_GetRGBIRAE);
            break;
        case 0x1411:
            MI_GETALL(MI_ISP_AE_HDR_TYPE_t, MI_ISP_AE_GetHDR);
            break;
        case 0x1412:
            MI_GETALL(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_GetManualShortExpo);
            break;
        case 0x1415:
            MI_GETALL(MI_ISP_AE_STABILIZER_TYPE_t, MI_ISP_AE_GetStabilizer);
            break;
        case 0x141d:
            MI_GETALL(MI_ISP_AE_LUMA_WGT_TYPE_t, MI_ISP_AE_GetLumaWgt);
            break;
        case 0x1418:
            MI_GETALL(MI_ISP_DAYNIGHT_DETECTION_TYPE_t, MI_ISP_AE_GetDayNightDetection);
            break;
        case 0x1419:
            MI_GETALL(MI_ISP_DAYNIGHT_INFO_TYPE_t, MI_ISP_AE_QueryDayNightInfo);
            break;
        case 0x1801:
            MI_GETALL(MI_ISP_AWB_QUERY_INFO_TYPE_t, MI_ISP_AWB_QueryInfo);
            break;
        case 0x1802:
            MI_GETALL(MI_ISP_AWB_ATTR_TYPE_t, MI_ISP_AWB_GetAttr);
            break;
        case 0x1803:
            MI_GETALL(MI_ISP_AWB_ATTR_EX_TYPE_t, MI_ISP_AWB_GetAttrEx);
            break;
        case 0x1804:
            MI_GETALL(MI_ISP_AWB_MULTILS_LS_TYPE_t, MI_ISP_AWB_GetMultiLSAttr);
            break;
        case 0x1805:
            MI_GETALL(MI_ISP_AWB_CT_WEIGHT_TYPE_t, MI_ISP_AWB_GetCTWeight);
            break;
        case 0x1806:
            MI_GETALL(MI_ISP_AWB_CTMWB_PARAM_t, MI_ISP_AWB_GetCTMwbAttr);
            break;
        case 0x1807:
            MI_GETALL(MI_ISP_DAYNIGHT_DETECTION_TYPE_t, MI_ISP_AWB_GetDayNightDetection);
            break;
        case 0x1808:
            MI_GETALL(MI_ISP_DAYNIGHT_INFO_TYPE_t, MI_ISP_AWB_QueryDayNightInfo);
            break;
        case 0x1809:
            MI_GETALL(MI_ISP_AWB_STABILIZER_PARAM_t, MI_ISP_AWB_GetStabilizer);
            break;
        case 0x1c01:
            MI_GETALL(MI_ISP_AF_HW_ROI_MODE_TYPE_t, MI_ISP_AF_GetHWRoiMode);
            break;
        case 0x1c02:
            MI_GETALL(MI_ISP_AF_HW_WIN_TYPE_t, MI_ISP_AF_GetHWWin);
            break;
        case 0x1c03:
            MI_GETALL(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, MI_ISP_AF_GetHWFilterAttr);
            break;
        case 0x1c04:
            MI_GETALL(MI_ISP_AF_HW_FILTERSQ_TYPE_t, MI_ISP_AF_GetHWFilterSq);
            break;
        case 0x1c05:
            MI_GETALL(MI_ISP_AF_HW_YPARAM_TYPE_t, MI_ISP_AF_GetHWYParam);
            break;
        case 0x1c06:
            MI_GETALL(MI_ISP_AF_HW_SOURCE_TYPE_e, MI_ISP_AF_GetHWSource);
            break;
        case 0x1c07:
            MI_GETALL(MI_ISP_AF_HW_PREFILTER_TYPE_t, MI_ISP_AF_GetHWPreFilter);
            break;
        case 0x1c08:
            MI_GETALL(MI_ISP_AF_HW_YMAP_TYPE_t, MI_ISP_AF_GetHWYMap);
            break;
        case 0x1c09:
            MI_GETALL(MI_ISP_AF_HW_LDG_TYPE_t, MI_ISP_AF_GetHWLdg);
            break;
        case 0x1c29:
            MI_GETALL(MI_ISP_AF_ATTR_TYPE_t, MI_ISP_AF_GetAttr);
            break;
        case 0x1c2a:
            MI_GETALL(MI_ISP_AF_MOTOR_TYPE_t, MI_ISP_AF_GetMotor);
            break;
        case 0x1c2b:
            MI_GETALL(MI_ISP_AF_ACC_WEIGHT_TYPE_t, MI_ISP_AF_GetAccWeight);
            break;
        case 0x1c2c:
            MI_GETALL(MI_ISP_AF_ONESHOT_TYPE_t, MI_ISP_AF_GetOneShot);
            break;
        case 0x1c2d:
            MI_GETALL(MI_ISP_AF_SCENE_CHANGE_TYPE_t, MI_ISP_AF_GetSceneChange);
            break;
        case 0x1c2e:
            MI_GETALL(MI_ISP_AF_SEARCH_START_TYPE_t, MI_ISP_AF_GetSearchStart);
            break;
        case 0x1c2f:
            MI_GETALL(MI_ISP_AF_SEARCH_TYPE_t, MI_ISP_AF_GetSearch);
            break;
        case 0x1c30:
            MI_GETALL(MI_ISP_AF_QUERY_INFO_TYPE_t, MI_ISP_AF_QueryInfo);
            break;
        case 0x2c03:
            MI_GETALL(MI_ISP_AWB_CT_CALI_TYPE_t, MI_ISP_AWB_GetCTCaliAttr);
            break;
        case 0x2c06:
            MI_GETALL(MI_ISP_AWB_CUR_CT_CALI_TYPE_t, MI_ISP_AWB_GetCurCTCaliAttr);
            break;
        case 0x2c04:
            MI_GETALL(MI_ISP_AWB_CT_STATISTICS_TYPE_t, MI_ISP_AWB_GetCTStats);
            break;
        case 0x2c05:
            MI_GETALL(MI_ISP_AWB_HW_STATISTICS_TYPE_t, MI_ISP_AWB_GetHWStats);
            break;
        case 0x2802:
            MI_GETALL(MI_ISP_IQ_INDEX_e, MI_ISP_IQ_GetIQind);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EV_COMP_TYPE_t, MI_ISP_AE_SetEVComp);
}

MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_MODE_TYPE_e, MI_ISP_AE_SetExpoMode);
}

MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualExpo);
}

MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualShortExpo);
}

MI_S32 call_MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_SM_STATE_TYPE_e, MI_ISP_AE_SetState);
}

MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_INTP_LUT_TYPE_t, MI_ISP_AE_SetTarget);
}

MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_CONV_CONDITON_TYPE_t, MI_ISP_AE_SetConverge);
}

MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_LIMIT_TYPE_t, MI_ISP_AE_SetExposureLimit);
}

MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainLongExpoTable);
}

MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainShortExpoTable);
}

MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_WIN_WEIGHT_TYPE_t, MI_ISP_AE_SetWinWgt);
}

MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_TYPE_e, MI_ISP_AE_SetFlicker);
}

MI_S32 call_MI_ISP_AE_SetFlickerEX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_EX_TYPE_t, MI_ISP_AE_SetFlickerEX);
}

MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_RGBIR_AE_TYPE_t, MI_ISP_AE_SetRGBIRAE);
}

MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_HDR_TYPE_t, MI_ISP_AE_SetHDR);
}

MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_TYPE_t, MI_ISP_AE_SetStrategy);
}

MI_S32 call_MI_ISP_AE_SetStrategyEX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_EX_TYPE_t, MI_ISP_AE_SetStrategyEX);
}

MI_S32 call_MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STABILIZER_TYPE_t, MI_ISP_AE_SetStabilizer);
}

MI_S32 call_MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_LUMA_WGT_TYPE_t, MI_ISP_AE_SetLumaWgt);
}

MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_TYPE_t, MI_ISP_AWB_SetAttr);
}

MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_EX_TYPE_t, MI_ISP_AWB_SetAttrEx);
}

MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_MULTILS_LS_TYPE_t, MI_ISP_AWB_SetMultiLSAttr);
}

MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CT_CALI_TYPE_t, MI_ISP_AWB_SetCTCaliAttr);
}

MI_S32 call_MI_ISP_AWB_SetCTMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CTMWB_PARAM_t, MI_ISP_AWB_SetCTMwbAttr);
}

MI_S32 call_MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_STABILIZER_PARAM_t, MI_ISP_AWB_SetStabilizer);
}

MI_S32 call_MI_ISP_AF_SetHWRoiMode(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_ROI_MODE_TYPE_t, MI_ISP_AF_SetHWRoiMode);
}

MI_S32 call_MI_ISP_AF_SetHWWin(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_WIN_TYPE_t, MI_ISP_AF_SetHWWin);
}

MI_S32 call_MI_ISP_AF_SetHWFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, MI_ISP_AF_SetHWFilterAttr);
}

MI_S32 call_MI_ISP_AF_SetHWFilterSq(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_FILTERSQ_TYPE_t, MI_ISP_AF_SetHWFilterSq);
}

MI_S32 call_MI_ISP_AF_SetHWYParam(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_YPARAM_TYPE_t, MI_ISP_AF_SetHWYParam);
}

MI_S32 call_MI_ISP_AF_SetHWSource(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_SOURCE_TYPE_e, MI_ISP_AF_SetHWSource);
}

MI_S32 call_MI_ISP_AF_SetHWPreFilter(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_PREFILTER_TYPE_t, MI_ISP_AF_SetHWPreFilter);
}

MI_S32 call_MI_ISP_AF_SetHWYMap(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_YMAP_TYPE_t, MI_ISP_AF_SetHWYMap);
}

MI_S32 call_MI_ISP_AF_SetHWLdg(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_LDG_TYPE_t, MI_ISP_AF_SetHWLdg);
}

MI_S32 call_MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ATTR_TYPE_t, MI_ISP_AF_SetAttr);
}

MI_S32 call_MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_MOTOR_TYPE_t, MI_ISP_AF_SetMotor);
}

MI_S32 call_MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ACC_WEIGHT_TYPE_t, MI_ISP_AF_SetAccWeight);
}

MI_S32 call_MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ONESHOT_TYPE_t, MI_ISP_AF_SetOneShot);
}

MI_S32 call_MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SCENE_CHANGE_TYPE_t, MI_ISP_AF_SetSceneChange);
}

MI_S32 call_MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SEARCH_START_TYPE_t, MI_ISP_AF_SetSearchStart);
}

MI_S32 call_MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SEARCH_TYPE_t, MI_ISP_AF_SetSearch);
}

MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_SetFPN);
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_SetDynamicDP);
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, MI_ISP_IQ_SetDynamicDP_CLUSTER);
}

MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_SetCrossTalk);
}

MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_SetFalseColor);
}

MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC);
}

MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC_P1);
}

MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_SetNRDeSpike);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_SetNRLuma);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_SetNRChroma);
}

MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_SetNR3D);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_SetNR3D_P1);
}

MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_SetRGBMatrix);
}

MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_SetHSV);
}

MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_SetRGBGamma);
}

MI_S32 call_MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, MI_ISP_IQ_SetAdaptiveGamma);
}

MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_SetBrightness);
}

MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_SetLightness);
}

MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_SetContrast);
}

MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_SetColorToGray);
}

MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_SetSharpness);
}

MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_SetSaturation);
}

MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_SetPFC);
}

MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_SetYUVGamma);
}

MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_SetWDR);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_SetWDRCurveAdv);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveFull(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveFull_TYPE_t, MI_ISP_IQ_SetWDRCurveFull);
}

MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_SetHDR);
}

MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_SetCOLORTRANS);
}

MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_SetRGBIR);
}

MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_SetLSC);
}

MI_S32 call_MI_ISP_IQ_SetLSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_SetLSC_CTRL);
}

MI_S32 call_MI_ISP_IQ_SetALSC(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_TYPE_t, MI_ISP_IQ_SetALSC);
}

MI_S32 call_MI_ISP_IQ_SetALSC_CTRL(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_SetALSC_CTRL);
}

MI_S32 call_MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_ADJ_t, MI_ISP_IQ_SetALSC_ADJ);
}

MI_S32 call_MI_ISP_IQ_SetALSC_OFFSET(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_OFFSET_t, MI_ISP_IQ_SetALSC_OFFSET);
}

MI_S32 call_MI_ISP_IQ_SetSTITCH_LPF(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_STITCH_LPF_TYPE_t, MI_ISP_IQ_SetSTITCH_LPF);
}

MI_S32 call_MI_ISP_IQ_SetAwbAlign(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_AwbAlign_t, MI_ISP_IQ_SetAwbAlign);
}

MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_SetDefog);
}

MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_SetDEMOSAIC);
}

MI_S32 call_MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_R2Y_TYPE_t, MI_ISP_IQ_SetR2Y);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma_Adv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLuma_Adv_TYPE_t, MI_ISP_IQ_SetNRLuma_Adv);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Adv(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Adv_TYPE_t, MI_ISP_IQ_SetNRChroma_Adv);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Pre(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Pre_TYPE_t, MI_ISP_IQ_SetNRChroma_Pre);
}

MI_S32 call_MI_ISP_IQ_SetPFC_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_EX_TYPE_t, MI_ISP_IQ_SetPFC_EX);
}

MI_S32 call_MI_ISP_IQ_SetHDR_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_EX_TYPE_t, MI_ISP_IQ_SetHDR_EX);
}

MI_S32 call_MI_ISP_IQ_SetSHP_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_EX_TYPE_t, MI_ISP_IQ_SetSHP_EX);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_EX_TYPE_t, MI_ISP_IQ_SetNR3D_EX);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_TYPE_t, MI_ISP_IQ_SetDUMMY);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY_EX(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_EX_TYPE_t, MI_ISP_IQ_SetDUMMY_EX);
}

MI_S32 call_MI_ISP_IQ_SetTEMP(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_TEMP_TYPE_t, MI_ISP_IQ_SetTEMP);
}

MI_S32 call_MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_VERSION_INFO_TYPE_t, MI_ISP_IQ_SetVersionInfo);
}

MI_S32 call_MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_DAYNIGHT_DETECTION_TYPE_t, MI_ISP_IQ_SetDayNightDetection);
}

static MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[] =
{
    {MI_ISP_CAMERA_CMD_SET_API, 0x1403, call_MI_ISP_AE_SetEVComp},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1404, call_MI_ISP_AE_SetExpoMode},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1405, call_MI_ISP_AE_SetManualExpo},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1406, call_MI_ISP_AE_SetState},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1407, call_MI_ISP_AE_SetTarget},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1408, call_MI_ISP_AE_SetConverge},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1409, call_MI_ISP_AE_SetExposureLimit},
    {MI_ISP_CAMERA_CMD_SET_API, 0x140a, call_MI_ISP_AE_SetPlainLongExpoTable},
    {MI_ISP_CAMERA_CMD_SET_API, 0x140b, call_MI_ISP_AE_SetPlainShortExpoTable},
    {MI_ISP_CAMERA_CMD_SET_API, 0x140d, call_MI_ISP_AE_SetWinWgt},
    {MI_ISP_CAMERA_CMD_SET_API, 0x140e, call_MI_ISP_AE_SetFlicker},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1413, call_MI_ISP_AE_SetFlickerEX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x140f, call_MI_ISP_AE_SetStrategy},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1410, call_MI_ISP_AE_SetRGBIRAE},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1411, call_MI_ISP_AE_SetAEHDR},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1412, call_MI_ISP_AE_SetManualShortExpo},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1415, call_MI_ISP_AE_SetStabilizer},
    {MI_ISP_CAMERA_CMD_SET_API, 0x141d, call_MI_ISP_AE_SetLumaWgt},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1416, call_MI_ISP_AE_SetStrategyEX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1802, call_MI_ISP_AWB_SetAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1803, call_MI_ISP_AWB_SetAttrEx},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1804, call_MI_ISP_AWB_SetMultiLSAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x2c03, call_MI_ISP_AWB_SetCTCaliAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1806, call_MI_ISP_AWB_SetCTMwbAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1809, call_MI_ISP_AWB_SetStabilizer},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c01, call_MI_ISP_AF_SetHWRoiMode},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c02, call_MI_ISP_AF_SetHWWin},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c03, call_MI_ISP_AF_SetHWFilterAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c04, call_MI_ISP_AF_SetHWFilterSq},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c05, call_MI_ISP_AF_SetHWYParam},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c06, call_MI_ISP_AF_SetHWSource},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c07, call_MI_ISP_AF_SetHWPreFilter},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c08, call_MI_ISP_AF_SetHWYMap},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c09, call_MI_ISP_AF_SetHWLdg},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c29, call_MI_ISP_AF_SetAttr},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2a, call_MI_ISP_AF_SetMotor},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2b, call_MI_ISP_AF_SetAccWeight},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2c, call_MI_ISP_AF_SetOneShot},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2d, call_MI_ISP_AF_SetSceneChange},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2e, call_MI_ISP_AF_SetSearchStart},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1c2f, call_MI_ISP_AF_SetSearch},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1001, call_MI_ISP_IQ_SetVersionInfo},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1004, call_MI_ISP_IQ_SetColorToGray},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1005, call_MI_ISP_IQ_SetContrast},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1006, call_MI_ISP_IQ_SetBrightness},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1007, call_MI_ISP_IQ_SetLightness},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1008, call_MI_ISP_IQ_SetRGBGamma},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1009, call_MI_ISP_IQ_SetYUVGamma},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100a, call_MI_ISP_IQ_SetSaturation},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100b, call_MI_ISP_IQ_SetDefog},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100c, call_MI_ISP_IQ_SetRGBMatrix},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100d, call_MI_ISP_IQ_SetFalseColor},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100e, call_MI_ISP_IQ_SetNR3D},
    {MI_ISP_CAMERA_CMD_SET_API, 0x100f, call_MI_ISP_IQ_SetNRDeSpike},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1010, call_MI_ISP_IQ_SetNRLuma},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1011, call_MI_ISP_IQ_SetNRChroma},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1012, call_MI_ISP_IQ_SetSharpness},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1013, call_MI_ISP_IQ_SetCrossTalk},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1014, call_MI_ISP_IQ_SetOBC},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1015, call_MI_ISP_IQ_SetOBC_P1},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1016, call_MI_ISP_IQ_SetWDR},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1017, call_MI_ISP_IQ_SetDynamicDP},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1018, call_MI_ISP_IQ_SetHSV},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1019, call_MI_ISP_IQ_SetRGBIR},
    {MI_ISP_CAMERA_CMD_SET_API, 0x101a, call_MI_ISP_IQ_SetFPN},
    {MI_ISP_CAMERA_CMD_SET_API, 0x101b, call_MI_ISP_IQ_SetPFC},
    {MI_ISP_CAMERA_CMD_SET_API, 0x101c, call_MI_ISP_IQ_SetDeMosaic},
    {MI_ISP_CAMERA_CMD_SET_API, 0x101d, call_MI_ISP_IQ_SetCOLORTRANS},
    {MI_ISP_CAMERA_CMD_SET_API, 0x101e, call_MI_ISP_IQ_SetHDR},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1021, call_MI_ISP_IQ_SetLSC},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1025, call_MI_ISP_IQ_SetNR3D_P1},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1026, call_MI_ISP_IQ_SetWDRCurveAdv},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1027, call_MI_ISP_IQ_SetR2Y},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1028, call_MI_ISP_IQ_SetALSC},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1029, call_MI_ISP_IQ_SetLSC_CTRL},
    {MI_ISP_CAMERA_CMD_SET_API, 0x102a, call_MI_ISP_IQ_SetALSC_CTRL},
    {MI_ISP_CAMERA_CMD_SET_API, 0x103c, call_MI_ISP_IQ_SetALSC_ADJ},
    {MI_ISP_CAMERA_CMD_SET_API, 0x103d, call_MI_ISP_IQ_SetALSC_OFFSET},
    {MI_ISP_CAMERA_CMD_SET_API, 0x103e, call_MI_ISP_IQ_SetSTITCH_LPF},
    {MI_ISP_CAMERA_CMD_SET_API, 0x103f, call_MI_ISP_IQ_SetAwbAlign},
    {MI_ISP_CAMERA_CMD_SET_API, 0x102b, call_MI_ISP_IQ_SetDynamicDP_CLUSTER},
    {MI_ISP_CAMERA_CMD_SET_API, 0x102d, call_MI_ISP_IQ_SetNRLuma_Adv},
    {MI_ISP_CAMERA_CMD_SET_API, 0x102e, call_MI_ISP_IQ_SetNRChroma_Adv},
    {MI_ISP_CAMERA_CMD_SET_API, 0x102f, call_MI_ISP_IQ_SetPFC_EX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1030, call_MI_ISP_IQ_SetHDR_EX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1031, call_MI_ISP_IQ_SetSHP_EX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1032, call_MI_ISP_IQ_SetNR3D_EX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1033, call_MI_ISP_IQ_SetDUMMY},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1034, call_MI_ISP_IQ_SetDUMMY_EX},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1035, call_MI_ISP_IQ_SetWDRCurveFull},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1036, call_MI_ISP_IQ_SetAdaptiveGamma},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1037, call_MI_ISP_IQ_SetNRChroma_Pre},
    {MI_ISP_CAMERA_CMD_SET_API, 0x1038, call_MI_ISP_IQ_SetTEMP},
    {MI_ISP_CAMERA_CMD_SET_API, 0x103a, call_MI_ISP_IQ_SetDayNightDetection},
    {0xFFFFFFFF, 0xFFFF, NULL},
};

inline void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param)
{
}

MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    MI_S32 ret = 0;
    MI_ISP_EXCUTE_CMD_ARRAY_t *sCmd;
    MI_U16 u16ApiId = *(MI_U16 *)param_buf;
    MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + sizeof(MI_U16));
    MI_U32 *pParamOffset = (MI_U32 *)(param_buf + sizeof(MI_U16) * 2);
    MI_U8 *pParamArray[6] = {0};
    MI_U16 i;

    if (u16ParamNum > 6)
    {
        return -1;
    }

    for (i = 0; i < u16ParamNum; i++)
    {
        pParamArray[i] = param_buf + sizeof(MI_U16) * 2 + sizeof(MI_U32) * u16ParamNum + pParamOffset[i];
    }

    for (sCmd = isp_cmd_tbl; sCmd->callback != NULL; sCmd++)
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

MI_S32 MI_ISP_ALGO_API_CmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 ret = 0;
    MI_ISP_API_BIN_FILE_t sBinFile;
    MI_U8 *p_packet;
    MI_U32 magic_key;
    MI_U32 datalen;
    MI_U32 _checksumVer;
    MI_U32 ISPVersion;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sISPVersion;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sSDKVersion;
    MI_ISP_API_PARAM_t sParam;

    memset(&sParam, 0, sizeof(MI_ISP_API_PARAM_t));

    memcpy(&sBinFile, bindata_buf, sizeof(MI_ISP_API_BIN_FILE_t));
    ISPVersion = sBinFile.u32ISPVer;
    sISPVersion.stParaAPI.u32Major = ISPVersion >> 16;
    sISPVersion.stParaAPI.u32Minor = ISPVersion & 0xFFFF;
    magic_key = sBinFile.u32MagicKey;
    datalen = sBinFile.u32DataLen;
    _checksumVer = sBinFile.u32Reserved[1] & 0xFF;
    p_packet = bindata_buf + sizeof(MI_ISP_API_BIN_FILE_t);

    if (_checksumVer != 0 && sBinFile.u32Checksum != MI_ISP_API_CRC32(p_packet, datalen))
    {
        ISPMID_DBG("Checksum Version : 0x%2X\n", _checksumVer);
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

    if (user_key != 0 && magic_key != user_key)
    {
        ISPMID_DBG("Key check failed!\n");
        ISPMID_DBG("Magic_key = 0x%x, User_key = 0x%x\n", magic_key, user_key);
        return -1;
    }

    if (ret != 0)
    {
        return ret;
    }

    while (datalen > 0)
    {
        memcpy(&sParam, p_packet, sizeof(MI_ISP_API_PARAM_t));

        if (sParam.u32MagicKey == magic_key)
        {
            if (datalen < sizeof(MI_U32) + sizeof(MI_ISP_CMD_HEADER_t)
                || (MI_U32)sParam.sCmdheader.CmdLen > datalen - sizeof(MI_U32) - sizeof(MI_ISP_CMD_HEADER_t))
            {
                return -1;
            }
            ret = MI_ISP_API_EXCUTE_CMD(DevId, Channel, sParam.sCmdheader.CmdType, p_packet + sizeof(MI_U32) + sizeof(MI_ISP_CMD_HEADER_t));
            datalen -= sParam.sCmdheader.CmdLen + sizeof(MI_U32) + sizeof(MI_ISP_CMD_HEADER_t);
            if (datalen == 0)
            {
                break;
            }
            p_packet += sParam.sCmdheader.CmdLen + sizeof(MI_U32) + sizeof(MI_ISP_CMD_HEADER_t);
        }
        else
        {
            ISPMID_DBG("Failed to Compare magic key : 0x%x\n", magic_key);
            return -1;
        }
    }

    return ret;
}

MI_S32 MI_ISP_API_Reset(MI_U32 DevId, MI_U32 Channel, MI_U16 APIID)
{
    MI_S32 s32Ret;

    switch (APIID)
    {
        case API20_FPN:
            MI_RESETAPI(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_SetFPN);
            break;
        case API20_CCM:
            MI_RESETAPI(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_SetRGBMatrix);
            break;
        case API20_SAT:
            MI_RESETAPI(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_SetSaturation);
            break;
        case API20_OBC:
            MI_RESETAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC);
            break;
        case API20_OBC_P1:
            MI_RESETAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC_P1);
            break;
        case API20_FCOLOR:
            MI_RESETAPI(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_SetFalseColor);
            break;
        case API20_CR:
            MI_RESETAPI(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_SetCrossTalk);
            break;
        case API20_NR_DeSpike:
            MI_RESETAPI(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_SetNRDeSpike);
            break;
        case API20_SHP:
            MI_RESETAPI(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_SetSharpness);
            break;
        case API20_NR_3D:
            MI_RESETAPI(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_SetNR3D);
            break;
        case API20_NR_3D_P1:
            MI_RESETAPI(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_SetNR3D_P1);
            break;
        case API20_BRI:
            MI_RESETAPI(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_SetBrightness);
            break;
        case API20_LIG:
            MI_RESETAPI(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_SetLightness);
            break;
        case API20_CST:
            MI_RESETAPI(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_SetContrast);
            break;
        case API20_GMA:
            MI_RESETAPI(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_SetRGBGamma);
            break;
        case API20_CTG:
            MI_RESETAPI(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_SetColorToGray);
            break;
        case API20_NR_NLM:
            MI_RESETAPI(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_SetNRLuma);
            break;
        case API20_DEFOG:
            MI_RESETAPI(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_SetDefog);
            break;
        case API20_DPC:
            MI_RESETAPI(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_SetDynamicDP);
            break;
        case API20_HSV:
            MI_RESETAPI(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_SetHSV);
            break;
        case API20_WDR_LOC:
            MI_RESETAPI(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_SetWDR);
            break;
        case API20_WDRCurveAdv:
            MI_RESETAPI(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_SetWDRCurveAdv);
            break;
        case API20_RGBIR:
            MI_RESETAPI(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_SetRGBIR);
            break;
        case API20_YUVGMA:
            MI_RESETAPI(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_SetYUVGamma);
            break;
        case API20_COLORTRANS:
            MI_RESETAPI(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_SetCOLORTRANS);
            break;
        case API20_HDR:
            MI_RESETAPI(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_SetHDR);
            break;
        case API20_LSC:
            MI_RESETAPI(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_SetLSC);
            break;
        case API20_LSC_CTRL:
            MI_RESETAPI(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_SetLSC_CTRL);
            break;
        case API20_ALSC_CTRL:
            MI_RESETAPI(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_SetALSC_CTRL);
            break;
        case API20_EFFECT:
            MI_RESETAPI(MI_ISP_IQ_EFFECT_TYPE_t, MI_ISP_IQ_SetEffect);
            break;
        case API20_PFC:
            MI_RESETAPI(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_SetPFC);
            break;
        case API20_SIIR:
            MI_RESETAPI(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_SetNRChroma);
            break;
        case API20_DM:
            MI_RESETAPI(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_SetDEMOSAIC);
            break;
        case API20_STITCH_LPF:
            MI_RESETAPI(MI_ISP_IQ_STITCH_LPF_TYPE_t, MI_ISP_IQ_SetSTITCH_LPF);
            break;
        default:
            s32Ret = -1;
            ISPMID_DBG("[%s] [Error] API ID = %3d is not support!\n", __FUNCTION__, APIID);
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_ALGO_API_DisableAllApi(MI_U32 DevId, MI_U32 Channel)
{
    MI_S32 s32Ret = 0;

    return s32Ret;
}

MI_S32 MI_ISP_ALGO_API_CmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem)
{
    MI_S32 s32Ret;
    MI_ISP_API_CALI_FILE_t sCaliFile;
    MI_U8 _checksum_version;

    memcpy(&sCaliFile, bindata_buf, sizeof(MI_ISP_API_CALI_FILE_t));
    _checksum_version = (sCaliFile.u32CaliVer >> 8) & 0xFF;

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
                   MI_ISP_API_CRC32(bindata_buf + sizeof(MI_ISP_API_CALI_FILE_t), sCaliFile.u32DataSize - sizeof(MI_ISP_API_CALI_FILE_t)));
        ISPMID_DBG("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }

    if (_checksum_version == 0 || sCaliFile.u32Checksum == MI_ISP_API_CRC32(bindata_buf + sizeof(MI_ISP_API_CALI_FILE_t), sCaliFile.u32DataSize - sizeof(MI_ISP_API_CALI_FILE_t)))
    {
        ISPMID_DBG("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__,
                   (eCaliItem == SS_CALI_ITEM_AWB) ? " AWB" :
                   (eCaliItem == SS_CALI_ITEM_OBC) ? " OBC" :
                   (eCaliItem == SS_CALI_ITEM_SDC) ? " SDC" :
                   (eCaliItem == SS_CALI_ITEM_LSC) ? " LSC" :
                   (eCaliItem == SS_CALI_ITEM_ALSC) ? "ALSC" : "UNKNOWN");

        switch (eCaliItem)
        {
            case SS_CALI_ITEM_AWB:
                MI_SETCALI(0x240f);
                break;
            case SS_CALI_ITEM_OBC:
                MI_SETCALI(0x2410);
                break;
            case SS_CALI_ITEM_SDC:
                MI_SETCALI(0x2414);
                break;
            case SS_CALI_ITEM_ALSC:
                MI_SETCALI(0x2415);
                break;
            case SS_CALI_ITEM_LSC:
                MI_SETCALI(0x2417);
                break;
            default:
                ISPMID_DBG("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, 3266);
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
