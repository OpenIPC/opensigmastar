#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/drv/pub/mi_isp_3a_datatype.h"
#include "../../inc/isplog.h"
#include "../../../ispalgo/hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/mi_isp_general.h"
#include "../../pub/mi_isp_iq.h"
#include "cam_os_wrapper.h"
#include "../../pub/libcamera_io.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../inc/libcamera_private.h"

#define ISP_API_IQ_FILE "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c"

#define MI_GETAPI(ApiId, Type) \
    return MS_CAM_IspApiGet(Channel, ApiId, sizeof(Type), data)

#define MI_SETAPI(ApiId, Type)                                                \
    MI_S32 s32Ret;                                                            \
    MI_U32 *pData = CamOsMemCalloc(1, sizeof(Type) + sizeof(MI_U32));         \
    MI_U32 *pParam = pData;                                                   \
    *pParam++ = sizeof(Type);                                                 \
    memcpy(pParam, data, sizeof(Type));                                       \
    s32Ret = MS_CAM_IspApiSet(Channel, ApiId, sizeof(Type), (MI_U8 *)pParam); \
    CamOsMemRelease(pData);                                                   \
    return s32Ret

#define MI_CALLAPI(Type, Func)                        \
    MI_S32 s32Ret;                                    \
    Type *stParam = CamOsMemCalloc(1, sizeof(Type));  \
    memcpy(stParam, param_ary[0], sizeof(Type));      \
    s32Ret = Func(Channel, stParam);                  \
    CamOsMemRelease(stParam);                         \
    return s32Ret

MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len);
MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
MI_S32 MI_ISP_IQ_GetIQind(MI_U32 Channel, MI_ISP_IQ_INDEX_e *data);
MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
MI_S32 MI_ISP_IQ_QueryCCMInfo(MI_U32 Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
MI_S32 MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
MI_S32 MI_ISP_IQ_GetTEMP_INFO(MI_U32 Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
MI_S32 MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_GetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
MI_S32 MI_ISP_AE_QueryStrategyEXInfo(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data);
MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
MI_S32 MI_ISP_AE_SetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCurCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data);
MI_S32 MI_ISP_AWB_GetHWStats_Cus(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data);
MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data);
MI_S32 MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
MI_S32 MI_ISP_AWB_GetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data);
MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data);
MI_S32 MI_ISP_AWB_GetStabilizerInfo(MI_U32 Channel, MI_ISP_AWB_STABILIZER_INFO_t *data);
MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data);
MI_S32 MI_ISP_AF_QueryInfo(MI_U32 Channel, MI_ISP_AF_QUERY_INFO_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data);
MI_S32 MI_ISP_AF_GetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data);
MI_S32 MI_ISP_AF_SetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data);
MI_S32 MI_ISP_AF_GetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data);
MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data);
MI_S32 MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data);
MI_S32 MI_ISP_AF_GetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data);
MI_S32 MI_ISP_AF_SetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data);
MI_S32 MI_ISP_AF_GetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data);
MI_S32 MI_ISP_ALGO_SET_ALL(int Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf);
MI_S32 MI_ISP_ALGO_GET_ALL(int Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf);
MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetState(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetMotor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_AF_SetSearch(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
MI_S32 call_MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param);
MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf);
MI_S32 MI_ISP_ALGO_API_CmdLoadBinFile(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key);
MI_S32 MI_ISP_API_Reset(MI_U32 Channel, MI_U16 APIID);
MI_S32 MI_ISP_ALGO_API_DisableAllApi(MI_U32 Channel);
MI_S32 MI_ISP_ALGO_API_CmdLoadCaliData(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem);

void CameraOS_MutexLock(void);
void CameraOS_MutexUnlock(void);
s32 MS_CAM_ISP_GetAwbHwAvgStats(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_GetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen);
s32 MS_CAM_ISP_GetAeHwAvgStats(u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetHistoHwStats(u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel);
s32 MS_CAM_ISP_GetAeInitStatus(u32 nChannel, CusAeInitParam_t *pStatus);
s32 MS_CAM_ISP_GetAeStatus(u32 nChannel, CusAEInfo_t *pStatus);
s32 MS_CAM_ISP_GetAwbStatus(u32 nChannel, CusAWBInfo_t *pStatus);
s32 MS_CAM_ISP_GetAWBSampling(u32 nChannel, MS_AWB_Sample_t *data);
s32 MS_CAM_ISP_GetAfHwStats(u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id);
int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraGetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq);
int CameraGetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data);
int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
s32 MS_CAM_GetImageResolution(u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data);
s32 MS_CAM_EnableISPOutImage(u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data);
int CameraISP_ImageStoreGetCounter(u32 u32Channel, u32 *pu32IspImageStoreCounter);
s32 MS_CAM_ISP_GetFrameMetaInfo(u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus);
s32 MS_CAM_ISP_ReadSensorData(u32 nChannel, CusSensorI2cParam *pParam);
s32 MS_CAM_ISP_GetAwbHwAvgStatsShort(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_CaptureRawImage(u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage);
s32 MS_CAM_ISP_GetRgbIrHistoHwStats(u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAfStatus(u32 nChannel, CusAFInfo_t *pStatus);
int CameraGetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata);
int CameraGetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata);

extern IspMidHandle_t g_tIspMidHandler;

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

MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_SETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data)
{
    s32 sVar1;

    sVar1 = MS_CAM_IspApiGet(Channel,0x1002,4,data);
    return sVar1;
}

MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_SETAPI(0x1003, MI_ISP_IQ_FAST_MODE_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_GETAPI(0x1003, MI_ISP_IQ_FAST_MODE_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_SETAPI(0x1004, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_GETAPI(0x1004, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_SETAPI(0x1005, MI_ISP_IQ_CONTRAST_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_GETAPI(0x1005, MI_ISP_IQ_CONTRAST_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_SETAPI(0x1007, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1007, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_SETAPI(0x1006, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1006, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1008, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1008, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1009, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1009, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_SETAPI(0x1036, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1036, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_SETAPI(0x100a, MI_ISP_IQ_SATURATION_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_GETAPI(0x100a, MI_ISP_IQ_SATURATION_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_SETAPI(0x100b, MI_ISP_IQ_DEFOG_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_GETAPI(0x100b, MI_ISP_IQ_DEFOG_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_SETAPI(0x100c, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_GETAPI(0x100c, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_SETAPI(0x100d, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_GETAPI(0x100d, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_SETAPI(0x100e, MI_ISP_IQ_NR3D_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_GETAPI(0x100e, MI_ISP_IQ_NR3D_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_SETAPI(0x1025, MI_ISP_IQ_NR3D_P1_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_GETAPI(0x1025, MI_ISP_IQ_NR3D_P1_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_SETAPI(0x100f, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_GETAPI(0x100f, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_SETAPI(0x1010, MI_ISP_IQ_NRLUMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_GETAPI(0x1010, MI_ISP_IQ_NRLUMA_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_SETAPI(0x1011, MI_ISP_IQ_NRChroma_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_GETAPI(0x1011, MI_ISP_IQ_NRChroma_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_SETAPI(0x1012, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_GETAPI(0x1012, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_SETAPI(0x1013, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_GETAPI(0x1013, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_SETAPI(0x1014, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1014, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_SETAPI(0x1015, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1015, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_SETAPI(0x1016, MI_ISP_IQ_WDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_GETAPI(0x1016, MI_ISP_IQ_WDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_SETAPI(0x1026, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_GETAPI(0x1026, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_SETAPI(0x1035, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_GETAPI(0x1035, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_SETAPI(0x1017, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_GETAPI(0x1017, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_SETAPI(0x102b, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_GETAPI(0x102b, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_SETAPI(0x1018, MI_ISP_IQ_HSV_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_GETAPI(0x1018, MI_ISP_IQ_HSV_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_SETAPI(0x1019, MI_ISP_IQ_RGBIR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_GETAPI(0x1019, MI_ISP_IQ_RGBIR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_SETAPI(0x101a, MI_ISP_IQ_FPN_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_GETAPI(0x101a, MI_ISP_IQ_FPN_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_SETAPI(0x101b, MI_ISP_IQ_PFC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_GETAPI(0x101b, MI_ISP_IQ_PFC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_SETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_GETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_SETAPI(0x1027, MI_ISP_IQ_R2Y_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_GETAPI(0x1027, MI_ISP_IQ_R2Y_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_SETAPI(0x101d, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_GETAPI(0x101d, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_SETAPI(0x101e, MI_ISP_IQ_HDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_GETAPI(0x101e, MI_ISP_IQ_HDR_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_SETAPI(0x101f, MI_ISP_IQ_EFFECT_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_GETAPI(0x101f, MI_ISP_IQ_EFFECT_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_SETAPI(0x1020, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_GETAPI(0x1020, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_SETAPI(0x1021, MI_ISP_IQ_LSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_GETAPI(0x1021, MI_ISP_IQ_LSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_SETAPI(0x1029, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x1029, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_SETAPI(0x1028, MI_ISP_IQ_ALSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_GETAPI(0x1028, MI_ISP_IQ_ALSC_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_SETAPI(0x102a, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x102a, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_SETAPI(0x102d, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102d, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_SETAPI(0x102e, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102e, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_SETAPI(0x1037, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_GETAPI(0x1037, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_SETAPI(0x102f, MI_ISP_IQ_PFC_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_GETAPI(0x102f, MI_ISP_IQ_PFC_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_SETAPI(0x1030, MI_ISP_IQ_HDR_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1030, MI_ISP_IQ_HDR_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_SETAPI(0x1031, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_GETAPI(0x1031, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_SETAPI(0x1032, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_GETAPI(0x1032, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_SETAPI(0x1022, MI_ISP_IQ_PARAM_MODE_e);
}

MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_GETAPI(0x1022, MI_ISP_IQ_PARAM_MODE_e);
}

MI_S32 MI_ISP_IQ_GetIQind(MI_U32 Channel, MI_ISP_IQ_INDEX_e *data)
{
    MI_GETAPI(0x2802, MI_ISP_IQ_INDEX_e);
}

MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_SETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_GETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

MI_S32 MI_ISP_IQ_QueryCCMInfo(MI_U32 Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data)
{
    MI_GETAPI(0x102c, MI_ISP_IQ_CCM_INFO_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_SETAPI(0x1033, MI_ISP_IQ_DUMMY_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_GETAPI(0x1033, MI_ISP_IQ_DUMMY_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_SETAPI(0x1034, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1034, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

MI_S32 MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_SETAPI(0x1038, MI_ISP_IQ_TEMP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_GETAPI(0x1038, MI_ISP_IQ_TEMP_TYPE_t);
}

MI_S32 MI_ISP_IQ_GetTEMP_INFO(MI_U32 Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1039, MI_ISP_IQ_TEMP_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data)
{
    MI_GETAPI(0x1401, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1402, MI_ISP_AE_EXPO_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_SETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_GETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_SETAPI(0x1404, MI_ISP_AE_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_GETAPI(0x1404, MI_ISP_AE_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_SETAPI(0x1405, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1405, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_SETAPI(0x1412, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1412, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_SETAPI(0x1406, MI_ISP_SM_STATE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_GETAPI(0x1406, MI_ISP_SM_STATE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_SETAPI(0x1407, MI_ISP_AE_INTP_LUT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_GETAPI(0x1407, MI_ISP_AE_INTP_LUT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_SETAPI(0x1408, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_GETAPI(0x1408, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_SETAPI(0x1409, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_GETAPI(0x1409, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_SETAPI(0x140a, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140a, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_SETAPI(0x140b, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140b, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_SETAPI(0x140c, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_GETAPI(0x140c, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x140d, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x140d, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_SETAPI(0x140e, MI_ISP_AE_FLICKER_TYPE_e);
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_GETAPI(0x140e, MI_ISP_AE_FLICKER_TYPE_e);
}

MI_S32 MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_SETAPI(0x1413, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_GetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_GETAPI(0x1413, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1414, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_SETAPI(0x140f, MI_ISP_AE_STRATEGY_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_GETAPI(0x140f, MI_ISP_AE_STRATEGY_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_SETAPI(0x1416, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1416, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

MI_S32 MI_ISP_AE_QueryStrategyEXInfo(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1417, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t);
}

MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_SETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_GETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

MI_S32 MI_ISP_AE_SetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_SETAPI(0x1411, MI_ISP_AE_HDR_TYPE_t);
}

MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_GETAPI(0x1411, MI_ISP_AE_HDR_TYPE_t);
}

MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_SETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_GETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1801, MI_ISP_AWB_QUERY_INFO_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1802, MI_ISP_AWB_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1802, MI_ISP_AWB_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_SETAPI(0x1803, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1803, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_SETAPI(0x1804, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_GETAPI(0x1804, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_SETAPI(0x2c03, MI_ISP_AWB_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c03, MI_ISP_AWB_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCurCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c06, MI_ISP_AWB_CUR_CT_CALI_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data)
{
    MI_GETAPI(0x2c04, MI_ISP_AWB_CT_STATISTICS_TYPE_t);
}

MI_S32 MI_ISP_AWB_GetHWStats_Cus(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_GETAPI(0x2e07, MI_ISP_AWB_HW_STATISTICS_t);
}

MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data)
{
    MI_ISP_AWB_HW_STATISTICS_t *data_00;
    MI_S32 MVar1;

    data_00 = (MI_ISP_AWB_HW_STATISTICS_t *)CamOsMemCalloc(0x8708,1);
    MVar1 = MI_ISP_AWB_GetHWStats_Cus(Channel,data_00);
    memcpy(data,data_00->nAvg,0x8700);
    CamOsMemRelease(data_00);
    return MVar1;
}

MI_S32 MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_SETAPI(0x1806, MI_ISP_AWB_CTMWB_PARAM_t);
}

MI_S32 MI_ISP_AWB_GetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_GETAPI(0x1806, MI_ISP_AWB_CTMWB_PARAM_t);
}

MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_SETAPI(0x1809, MI_ISP_AWB_STABILIZER_PARAM_t);
}

MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_GETAPI(0x1809, MI_ISP_AWB_STABILIZER_PARAM_t);
}

MI_S32 MI_ISP_AWB_GetStabilizerInfo(MI_U32 Channel, MI_ISP_AWB_STABILIZER_INFO_t *data)
{
    MI_GETAPI(0x180a, MI_ISP_AWB_STABILIZER_INFO_t);
}

MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_SETAPI(0x180b, MI_ISP_AWB_SpecialCaseType_t);
}

MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_GETAPI(0x180b, MI_ISP_AWB_SpecialCaseType_t);
}

MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data)
{
    MI_GETAPI(0x180c, MI_ISP_AWB_SpecialCaseInfoType_t);
}

MI_S32 MI_ISP_AF_QueryInfo(MI_U32 Channel, MI_ISP_AF_QUERY_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1c30, MI_ISP_AF_QUERY_INFO_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_SETAPI(0x1c01, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_GETAPI(0x1c01, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_SETAPI(0x1c02, MI_ISP_AF_HW_WIN_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_GETAPI(0x1c02, MI_ISP_AF_HW_WIN_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1c03, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1c03, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_SETAPI(0x1c04, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
}

MI_S32 MI_ISP_AF_GetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_GETAPI(0x1c04, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
}

MI_S32 MI_ISP_AF_SetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_SETAPI(0x1c29, MI_ISP_AF_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1c29, MI_ISP_AF_ATTR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_SETAPI(0x1c2a, MI_ISP_AF_MOTOR_TYPE_t);
}

MI_S32 MI_ISP_AF_GetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_GETAPI(0x1c2a, MI_ISP_AF_MOTOR_TYPE_t);
}

MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x1c2b, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x1c2b, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
}

MI_S32 MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_SETAPI(0x1c2c, MI_ISP_AF_ONESHOT_TYPE_t);
}

MI_S32 MI_ISP_AF_GetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_GETAPI(0x1c2c, MI_ISP_AF_ONESHOT_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_SETAPI(0x1c2d, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_GETAPI(0x1c2d, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_SETAPI(0x1c2e, MI_ISP_AF_SEARCH_START_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_GETAPI(0x1c2e, MI_ISP_AF_SEARCH_START_TYPE_t);
}

MI_S32 MI_ISP_AF_SetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_SETAPI(0x1c2f, MI_ISP_AF_SEARCH_TYPE_t);
}

MI_S32 MI_ISP_AF_GetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_GETAPI(0x1c2f, MI_ISP_AF_SEARCH_TYPE_t);
}

MI_S32 MI_ISP_ALGO_SET_ALL(int Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    switch (ApiId)
    {
        case 0x1001:
            if (ApiLen != sizeof(MI_ISP_IQ_VERSION_INFO_TYPE_t))
                break;
            return MI_ISP_IQ_SetVersionInfo(Channel, (MI_ISP_IQ_VERSION_INFO_TYPE_t *)pApiBuf);
        case 0x1003:
            if (ApiLen != sizeof(MI_ISP_IQ_FAST_MODE_TYPE_t))
                break;
            return MI_ISP_IQ_SetFastMode(Channel, (MI_ISP_IQ_FAST_MODE_TYPE_t *)pApiBuf);
        case 0x1004:
            if (ApiLen != sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t))
                break;
            return MI_ISP_IQ_SetColorToGray(Channel, (MI_ISP_IQ_COLORTOGRAY_TYPE_t *)pApiBuf);
        case 0x1005:
            if (ApiLen != sizeof(MI_ISP_IQ_CONTRAST_TYPE_t))
                break;
            return MI_ISP_IQ_SetContrast(Channel, (MI_ISP_IQ_CONTRAST_TYPE_t *)pApiBuf);
        case 0x1006:
            if (ApiLen != sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t))
                break;
            return MI_ISP_IQ_SetBrightness(Channel, (MI_ISP_IQ_BRIGHTNESS_TYPE_t *)pApiBuf);
        case 0x1007:
            if (ApiLen != sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t))
                break;
            return MI_ISP_IQ_SetLightness(Channel, (MI_ISP_IQ_LIGHTNESS_TYPE_t *)pApiBuf);
        case 0x1008:
            if (ApiLen != sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t))
                break;
            return MI_ISP_IQ_SetRGBGamma(Channel, (MI_ISP_IQ_RGBGAMMA_TYPE_t *)pApiBuf);
        case 0x1009:
            if (ApiLen != sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t))
                break;
            return MI_ISP_IQ_SetYUVGamma(Channel, (MI_ISP_IQ_YUVGAMMA_TYPE_t *)pApiBuf);
        case 0x100a:
            if (ApiLen != sizeof(MI_ISP_IQ_SATURATION_TYPE_t))
                break;
            return MI_ISP_IQ_SetSaturation(Channel, (MI_ISP_IQ_SATURATION_TYPE_t *)pApiBuf);
        case 0x100b:
            if (ApiLen != sizeof(MI_ISP_IQ_DEFOG_TYPE_t))
                break;
            return MI_ISP_IQ_SetDefog(Channel, (MI_ISP_IQ_DEFOG_TYPE_t *)pApiBuf);
        case 0x100c:
            if (ApiLen != sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t))
                break;
            return MI_ISP_IQ_SetRGBMatrix(Channel, (MI_ISP_IQ_RGBMATRIX_TYPE_t *)pApiBuf);
        case 0x100d:
            if (ApiLen != sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t))
                break;
            return MI_ISP_IQ_SetFalseColor(Channel, (MI_ISP_IQ_FALSECOLOR_TYPE_t *)pApiBuf);
        case 0x100e:
            if (ApiLen != sizeof(MI_ISP_IQ_NR3D_TYPE_t))
                break;
            return MI_ISP_IQ_SetNR3D(Channel, (MI_ISP_IQ_NR3D_TYPE_t *)pApiBuf);
        case 0x100f:
            if (ApiLen != sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRDeSpike(Channel, (MI_ISP_IQ_NRDESPIKE_TYPE_t *)pApiBuf);
        case 0x1010:
            if (ApiLen != sizeof(MI_ISP_IQ_NRLUMA_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRLuma(Channel, (MI_ISP_IQ_NRLUMA_TYPE_t *)pApiBuf);
        case 0x1011:
            if (ApiLen != sizeof(MI_ISP_IQ_NRChroma_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRChroma(Channel, (MI_ISP_IQ_NRChroma_TYPE_t *)pApiBuf);
        case 0x1012:
            if (ApiLen != sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t))
                break;
            return MI_ISP_IQ_SetSharpness(Channel, (MI_ISP_IQ_SHARPNESS_TYPE_t *)pApiBuf);
        case 0x1013:
            if (ApiLen != sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t))
                break;
            return MI_ISP_IQ_SetCrossTalk(Channel, (MI_ISP_IQ_CROSSTALK_TYPE_t *)pApiBuf);
        case 0x1014:
            if (ApiLen != sizeof(MI_ISP_IQ_OBC_TYPE_t))
                break;
            return MI_ISP_IQ_SetOBC(Channel, (MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
        case 0x1015:
            if (ApiLen != sizeof(MI_ISP_IQ_OBC_TYPE_t))
                break;
            return MI_ISP_IQ_SetOBC_P1(Channel, (MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
        case 0x1016:
            if (ApiLen != sizeof(MI_ISP_IQ_WDR_TYPE_t))
                break;
            return MI_ISP_IQ_SetWDR(Channel, (MI_ISP_IQ_WDR_TYPE_t *)pApiBuf);
        case 0x1017:
            if (ApiLen != sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t))
                break;
            return MI_ISP_IQ_SetDynamicDP(Channel, (MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)pApiBuf);
        case 0x1018:
            if (ApiLen != sizeof(MI_ISP_IQ_HSV_TYPE_t))
                break;
            return MI_ISP_IQ_SetHSV(Channel, (MI_ISP_IQ_HSV_TYPE_t *)pApiBuf);
        case 0x1019:
            if (ApiLen != sizeof(MI_ISP_IQ_RGBIR_TYPE_t))
                break;
            return MI_ISP_IQ_SetRGBIR(Channel, (MI_ISP_IQ_RGBIR_TYPE_t *)pApiBuf);
        case 0x101a:
            if (ApiLen != sizeof(MI_ISP_IQ_FPN_TYPE_t))
                break;
            return MI_ISP_IQ_SetFPN(Channel, (MI_ISP_IQ_FPN_TYPE_t *)pApiBuf);
        case 0x101b:
            if (ApiLen != sizeof(MI_ISP_IQ_PFC_TYPE_t))
                break;
            return MI_ISP_IQ_SetPFC(Channel, (MI_ISP_IQ_PFC_TYPE_t *)pApiBuf);
        case 0x101c:
            if (ApiLen != sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t))
                break;
            return MI_ISP_IQ_SetDEMOSAIC(Channel, (MI_ISP_IQ_DEMOSAIC_TYPE_t *)pApiBuf);
        case 0x101d:
            if (ApiLen != sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t))
                break;
            return MI_ISP_IQ_SetCOLORTRANS(Channel, (MI_ISP_IQ_COLORTRANS_TYPE_t *)pApiBuf);
        case 0x101e:
            if (ApiLen != sizeof(MI_ISP_IQ_HDR_TYPE_t))
                break;
            return MI_ISP_IQ_SetHDR(Channel, (MI_ISP_IQ_HDR_TYPE_t *)pApiBuf);
        case 0x101f:
            if (ApiLen != sizeof(MI_ISP_IQ_EFFECT_TYPE_t))
                break;
            return MI_ISP_IQ_SetEffect(Channel, (MI_ISP_IQ_EFFECT_TYPE_t *)pApiBuf);
        case 0x1020:
            if (ApiLen != sizeof(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t))
                break;
            return MI_ISP_IQ_SetEnSysMcnrMemory(Channel, (MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *)pApiBuf);
        case 0x1021:
            if (ApiLen != sizeof(MI_ISP_IQ_LSC_TYPE_t))
                break;
            return MI_ISP_IQ_SetLSC(Channel, (MI_ISP_IQ_LSC_TYPE_t *)pApiBuf);
        case 0x1022:
            if (ApiLen != sizeof(MI_ISP_IQ_PARAM_MODE_e))
                break;
            return MI_ISP_IQ_SetIQMode(Channel, (MI_ISP_IQ_PARAM_MODE_e *)pApiBuf);
        case 0x1025:
            if (ApiLen != sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t))
                break;
            return MI_ISP_IQ_SetNR3D_P1(Channel, (MI_ISP_IQ_NR3D_P1_TYPE_t *)pApiBuf);
        case 0x1026:
            if (ApiLen != sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t))
                break;
            return MI_ISP_IQ_SetWDRCurveAdv(Channel, (MI_ISP_IQ_WDRCurveAdv_TYPE_t *)pApiBuf);
        case 0x1027:
            if (ApiLen != sizeof(MI_ISP_IQ_R2Y_TYPE_t))
                break;
            return MI_ISP_IQ_SetR2Y(Channel, (MI_ISP_IQ_R2Y_TYPE_t *)pApiBuf);
        case 0x1028:
            if (ApiLen != sizeof(MI_ISP_IQ_ALSC_TYPE_t))
                break;
            return MI_ISP_IQ_SetALSC(Channel, (MI_ISP_IQ_ALSC_TYPE_t *)pApiBuf);
        case 0x1029:
            if (ApiLen != sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t))
                break;
            return MI_ISP_IQ_SetLSC_CTRL(Channel, (MI_ISP_IQ_LSC_CTRL_TYPE_t *)pApiBuf);
        case 0x102a:
            if (ApiLen != sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t))
                break;
            return MI_ISP_IQ_SetALSC_CTRL(Channel, (MI_ISP_IQ_ALSC_CTRL_TYPE_t *)pApiBuf);
        case 0x102b:
            if (ApiLen != sizeof(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t))
                break;
            return MI_ISP_IQ_SetDynamicDP_CLUSTER(Channel, (MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *)pApiBuf);
        case 0x102d:
            if (ApiLen != sizeof(MI_ISP_IQ_NRLuma_Adv_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRLuma_Adv(Channel, (MI_ISP_IQ_NRLuma_Adv_TYPE_t *)pApiBuf);
        case 0x102e:
            if (ApiLen != sizeof(MI_ISP_IQ_NRChroma_Adv_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRChroma_Adv(Channel, (MI_ISP_IQ_NRChroma_Adv_TYPE_t *)pApiBuf);
        case 0x102f:
            if (ApiLen != sizeof(MI_ISP_IQ_PFC_EX_TYPE_t))
                break;
            return MI_ISP_IQ_SetPFC_EX(Channel, (MI_ISP_IQ_PFC_EX_TYPE_t *)pApiBuf);
        case 0x1030:
            if (ApiLen != sizeof(MI_ISP_IQ_HDR_EX_TYPE_t))
                break;
            return MI_ISP_IQ_SetHDR_EX(Channel, (MI_ISP_IQ_HDR_EX_TYPE_t *)pApiBuf);
        case 0x1031:
            if (ApiLen != sizeof(MI_ISP_IQ_SHARPNESS_EX_TYPE_t))
                break;
            return MI_ISP_IQ_SetSHP_EX(Channel, (MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pApiBuf);
        case 0x1032:
            if (ApiLen != sizeof(MI_ISP_IQ_NR3D_EX_TYPE_t))
                break;
            return MI_ISP_IQ_SetNR3D_EX(Channel, (MI_ISP_IQ_NR3D_EX_TYPE_t *)pApiBuf);
        case 0x1033:
            if (ApiLen != sizeof(MI_ISP_IQ_DUMMY_TYPE_t))
                break;
            return MI_ISP_IQ_SetDUMMY(Channel, (MI_ISP_IQ_DUMMY_TYPE_t *)pApiBuf);
        case 0x1034:
            if (ApiLen != sizeof(MI_ISP_IQ_DUMMY_EX_TYPE_t))
                break;
            return MI_ISP_IQ_SetDUMMY_EX(Channel, (MI_ISP_IQ_DUMMY_EX_TYPE_t *)pApiBuf);
        case 0x1035:
            if (ApiLen != sizeof(MI_ISP_IQ_WDRCurveFull_TYPE_t))
                break;
            return MI_ISP_IQ_SetWDRCurveFull(Channel, (MI_ISP_IQ_WDRCurveFull_TYPE_t *)pApiBuf);
        case 0x1036:
            if (ApiLen != sizeof(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t))
                break;
            return MI_ISP_IQ_SetAdaptiveGamma(Channel, (MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *)pApiBuf);
        case 0x1037:
            if (ApiLen != sizeof(MI_ISP_IQ_NRChroma_Pre_TYPE_t))
                break;
            return MI_ISP_IQ_SetNRChroma_Pre(Channel, (MI_ISP_IQ_NRChroma_Pre_TYPE_t *)pApiBuf);
        case 0x1038:
            if (ApiLen != sizeof(MI_ISP_IQ_TEMP_TYPE_t))
                break;
            return MI_ISP_IQ_SetTEMP(Channel, (MI_ISP_IQ_TEMP_TYPE_t *)pApiBuf);
        case 0x1403:
            if (ApiLen != sizeof(MI_ISP_AE_EV_COMP_TYPE_t))
                break;
            return MI_ISP_AE_SetEVComp(Channel, (MI_ISP_AE_EV_COMP_TYPE_t *)pApiBuf);
        case 0x1404:
            if (ApiLen != sizeof(MI_ISP_AE_MODE_TYPE_e))
                break;
            return MI_ISP_AE_SetExpoMode(Channel, (MI_ISP_AE_MODE_TYPE_e *)pApiBuf);
        case 0x1405:
            if (ApiLen != sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t))
                break;
            return MI_ISP_AE_SetManualExpo(Channel, (MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
        case 0x1406:
            if (ApiLen != sizeof(MI_ISP_SM_STATE_TYPE_e))
                break;
            return MI_ISP_AE_SetState(Channel, (MI_ISP_SM_STATE_TYPE_e *)pApiBuf);
        case 0x1407:
            if (ApiLen != sizeof(MI_ISP_AE_INTP_LUT_TYPE_t))
                break;
            return MI_ISP_AE_SetTarget(Channel, (MI_ISP_AE_INTP_LUT_TYPE_t *)pApiBuf);
        case 0x1408:
            if (ApiLen != sizeof(MI_ISP_AE_CONV_CONDITON_TYPE_t))
                break;
            return MI_ISP_AE_SetConverge(Channel, (MI_ISP_AE_CONV_CONDITON_TYPE_t *)pApiBuf);
        case 0x1409:
            if (ApiLen != sizeof(MI_ISP_AE_EXPO_LIMIT_TYPE_t))
                break;
            return MI_ISP_AE_SetExposureLimit(Channel, (MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pApiBuf);
        case 0x140a:
            if (ApiLen != sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t))
                break;
            return MI_ISP_AE_SetPlainLongExpoTable(Channel, (MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
        case 0x140b:
            if (ApiLen != sizeof(MI_ISP_AE_EXPO_TABLE_TYPE_t))
                break;
            return MI_ISP_AE_SetPlainShortExpoTable(Channel, (MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
        case 0x140c:
            if (ApiLen != sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e))
                break;
            return MI_ISP_AE_SetWinWgtType(Channel, (MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *)pApiBuf);
        case 0x140d:
            if (ApiLen != sizeof(MI_ISP_AE_WIN_WEIGHT_TYPE_t))
                break;
            return MI_ISP_AE_SetWinWgt(Channel, (MI_ISP_AE_WIN_WEIGHT_TYPE_t *)pApiBuf);
        case 0x140e:
            if (ApiLen != sizeof(MI_ISP_AE_FLICKER_TYPE_e))
                break;
            return MI_ISP_AE_SetFlicker(Channel, (MI_ISP_AE_FLICKER_TYPE_e *)pApiBuf);
        case 0x140f:
            if (ApiLen != sizeof(MI_ISP_AE_STRATEGY_TYPE_t))
                break;
            return MI_ISP_AE_SetStrategy(Channel, (MI_ISP_AE_STRATEGY_TYPE_t *)pApiBuf);
        case 0x1410:
            if (ApiLen != sizeof(MI_ISP_AE_RGBIR_AE_TYPE_t))
                break;
            return MI_ISP_AE_SetRGBIRAE(Channel, (MI_ISP_AE_RGBIR_AE_TYPE_t *)pApiBuf);
        case 0x1411:
            if (ApiLen != sizeof(MI_ISP_AE_HDR_TYPE_t))
                break;
            return MI_ISP_AE_SetHDR(Channel, (MI_ISP_AE_HDR_TYPE_t *)pApiBuf);
        case 0x1412:
            if (ApiLen != sizeof(MI_ISP_AE_EXPO_VALUE_TYPE_t))
                break;
            return MI_ISP_AE_SetManualShortExpo(Channel, (MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
        case 0x1413:
            if (ApiLen != sizeof(MI_ISP_AE_FLICKER_EX_TYPE_t))
                break;
            return MI_ISP_AE_SetFlickerEX(Channel, (MI_ISP_AE_FLICKER_EX_TYPE_t *)pApiBuf);
        case 0x1415:
            if (ApiLen != sizeof(MI_ISP_AE_STABILIZER_TYPE_t))
                break;
            return MI_ISP_AE_SetStabilizer(Channel, (MI_ISP_AE_STABILIZER_TYPE_t *)pApiBuf);
        case 0x1416:
            if (ApiLen != sizeof(MI_ISP_AE_STRATEGY_EX_TYPE_t))
                break;
            return MI_ISP_AE_SetStrategyEX(Channel, (MI_ISP_AE_STRATEGY_EX_TYPE_t *)pApiBuf);
        case 0x1802:
            if (ApiLen != sizeof(MI_ISP_AWB_ATTR_TYPE_t))
                break;
            return MI_ISP_AWB_SetAttr(Channel, (MI_ISP_AWB_ATTR_TYPE_t *)pApiBuf);
        case 0x1803:
            if (ApiLen != sizeof(MI_ISP_AWB_ATTR_EX_TYPE_t))
                break;
            return MI_ISP_AWB_SetAttrEx(Channel, (MI_ISP_AWB_ATTR_EX_TYPE_t *)pApiBuf);
        case 0x1804:
            if (ApiLen != sizeof(MI_ISP_AWB_MULTILS_LS_TYPE_t))
                break;
            return MI_ISP_AWB_SetMultiLSAttr(Channel, (MI_ISP_AWB_MULTILS_LS_TYPE_t *)pApiBuf);
        case 0x1805:
            if (ApiLen != sizeof(MI_ISP_AWB_CT_WEIGHT_TYPE_t))
                break;
            return MI_ISP_AWB_SetCTWeight(Channel, (MI_ISP_AWB_CT_WEIGHT_TYPE_t *)pApiBuf);
        case 0x1806:
            if (ApiLen != sizeof(MI_ISP_AWB_CTMWB_PARAM_t))
                break;
            return MI_ISP_AWB_SetCTMwbAttr(Channel, (MI_ISP_AWB_CTMWB_PARAM_t *)pApiBuf);
        case 0x1809:
            if (ApiLen != sizeof(MI_ISP_AWB_STABILIZER_PARAM_t))
                break;
            return MI_ISP_AWB_SetStabilizer(Channel, (MI_ISP_AWB_STABILIZER_PARAM_t *)pApiBuf);
        case 0x180b:
            if (ApiLen != sizeof(MI_ISP_AWB_SpecialCaseType_t))
                break;
            return MI_ISP_AWB_SetSpecialCase(Channel, (MI_ISP_AWB_SpecialCaseType_t *)pApiBuf);
        case 0x1c01:
            if (ApiLen != sizeof(MI_ISP_AF_HW_ROI_MODE_TYPE_t))
                break;
            return MI_ISP_AF_SetHWRoiMode(Channel, (MI_ISP_AF_HW_ROI_MODE_TYPE_t *)pApiBuf);
        case 0x1c02:
            if (ApiLen != sizeof(MI_ISP_AF_HW_WIN_TYPE_t))
                break;
            return MI_ISP_AF_SetHWWin(Channel, (MI_ISP_AF_HW_WIN_TYPE_t *)pApiBuf);
        case 0x1c03:
            if (ApiLen != sizeof(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t))
                break;
            return MI_ISP_AF_SetHWFilterAttr(Channel, (MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *)pApiBuf);
        case 0x1c04:
            if (ApiLen != sizeof(MI_ISP_AF_HW_FILTERSQ_TYPE_t))
                break;
            return MI_ISP_AF_SetHWFilterSq(Channel, (MI_ISP_AF_HW_FILTERSQ_TYPE_t *)pApiBuf);
        case 0x1c29:
            if (ApiLen != sizeof(MI_ISP_AF_ATTR_TYPE_t))
                break;
            return MI_ISP_AF_SetAttr(Channel, (MI_ISP_AF_ATTR_TYPE_t *)pApiBuf);
        case 0x1c2a:
            if (ApiLen != sizeof(MI_ISP_AF_MOTOR_TYPE_t))
                break;
            return MI_ISP_AF_SetMotor(Channel, (MI_ISP_AF_MOTOR_TYPE_t *)pApiBuf);
        case 0x1c2b:
            if (ApiLen != sizeof(MI_ISP_AF_ACC_WEIGHT_TYPE_t))
                break;
            return MI_ISP_AF_SetAccWeight(Channel, (MI_ISP_AF_ACC_WEIGHT_TYPE_t *)pApiBuf);
        case 0x1c2c:
            if (ApiLen != sizeof(MI_ISP_AF_ONESHOT_TYPE_t))
                break;
            return MI_ISP_AF_SetOneShot(Channel, (MI_ISP_AF_ONESHOT_TYPE_t *)pApiBuf);
        case 0x1c2d:
            if (ApiLen != sizeof(MI_ISP_AF_SCENE_CHANGE_TYPE_t))
                break;
            return MI_ISP_AF_SetSceneChange(Channel, (MI_ISP_AF_SCENE_CHANGE_TYPE_t *)pApiBuf);
        case 0x1c2e:
            if (ApiLen != sizeof(MI_ISP_AF_SEARCH_START_TYPE_t))
                break;
            return MI_ISP_AF_SetSearchStart(Channel, (MI_ISP_AF_SEARCH_START_TYPE_t *)pApiBuf);
        case 0x1c2f:
            if (ApiLen != sizeof(MI_ISP_AF_SEARCH_TYPE_t))
                break;
            return MI_ISP_AF_SetSearch(Channel, (MI_ISP_AF_SEARCH_TYPE_t *)pApiBuf);
        case 0x2c03:
            if (ApiLen != sizeof(MI_ISP_AWB_CT_CALI_TYPE_t))
                break;
            return MI_ISP_AWB_SetCTCaliAttr(Channel, (MI_ISP_AWB_CT_CALI_TYPE_t *)pApiBuf);
        case 0x240F:
            return MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_AWB);
        case 0x2410:
            return MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_OBC);
        case 0x2414:
            return MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_SDC);
        case 0x2415:
            return MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_ALSC);
        case 0x2417:
            return MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_LSC);
        default:
            return -1;
    }
    ISPMID_LOG(ISP_LOG_DBG, "[%s][%s] APIID:%d error param \n", __FILE__, __FUNCTION__, ApiId);
    return -1;
}

MI_S32 MI_ISP_ALGO_GET_ALL(int Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    if ((ApiId) < 0x103a)
    {
        if (0x1000 < (ApiId))
        {
            switch ((ApiId))
            {
                case 0x1001:
                    *ApiLen = 0xc;
                    return MI_ISP_IQ_GetVersionInfo(Channel,(MI_ISP_IQ_VERSION_INFO_TYPE_t *)pApiBuf);
                case 0x1002:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetParaInitStatus(Channel,(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *)pApiBuf);
                case 0x1003:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetFastMode(Channel,(MI_ISP_IQ_FAST_MODE_TYPE_t *)pApiBuf);
                case 0x1004:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetColorToGray(Channel,(MI_ISP_IQ_COLORTOGRAY_TYPE_t *)pApiBuf);
                case 0x1005:
                    *ApiLen = 0x4c;
                    return MI_ISP_IQ_GetContrast(Channel,(MI_ISP_IQ_CONTRAST_TYPE_t *)pApiBuf);
                case 0x1006:
                    *ApiLen = 0x4c;
                    return MI_ISP_IQ_GetBrightness(Channel,(MI_ISP_IQ_BRIGHTNESS_TYPE_t *)pApiBuf);
                case 0x1007:
                    *ApiLen = 0x4c;
                    return MI_ISP_IQ_GetLightness(Channel,(MI_ISP_IQ_LIGHTNESS_TYPE_t *)pApiBuf);
                case 0x1008:
                    *ApiLen = 0x6608;
                    return MI_ISP_IQ_GetRGBGamma(Channel,(MI_ISP_IQ_RGBGAMMA_TYPE_t *)pApiBuf);
                case 0x1009:
                    *ApiLen = 0x4408;
                    return MI_ISP_IQ_GetYUVGamma(Channel,(MI_ISP_IQ_YUVGAMMA_TYPE_t *)pApiBuf);
                case 0x100a:
                    *ApiLen = 0x1a0;
                    return MI_ISP_IQ_GetSaturation(Channel,(MI_ISP_IQ_SATURATION_TYPE_t *)pApiBuf);
                case 0x100b:
                    *ApiLen = 0x1c;
                    return MI_ISP_IQ_GetDefog(Channel,(MI_ISP_IQ_DEFOG_TYPE_t *)pApiBuf);
                case 0x100c:
                    *ApiLen = 0x1e8;
                    return MI_ISP_IQ_GetRGBMatrix(Channel,(MI_ISP_IQ_RGBMATRIX_TYPE_t *)pApiBuf);
                case 0x100d:
                    *ApiLen = 0x80;
                    return MI_ISP_IQ_GetFalseColor(Channel,(MI_ISP_IQ_FALSECOLOR_TYPE_t *)pApiBuf);
                case 0x100e:
                    *ApiLen = 0x6f0;
                    return MI_ISP_IQ_GetNR3D(Channel,(MI_ISP_IQ_NR3D_TYPE_t *)pApiBuf);
                case 0x100f:
                    *ApiLen = 0x24c;
                    return MI_ISP_IQ_GetNRDeSpike(Channel,(MI_ISP_IQ_NRDESPIKE_TYPE_t *)pApiBuf);
                case 0x1010:
                    *ApiLen = 0x70;
                    return MI_ISP_IQ_GetNRLuma(Channel,(MI_ISP_IQ_NRLUMA_TYPE_t *)pApiBuf);
                case 0x1011:
                    *ApiLen = 0x118;
                    return MI_ISP_IQ_GetNRChroma(Channel,(MI_ISP_IQ_NRChroma_TYPE_t *)pApiBuf);
                case 0x1012:
                    *ApiLen = 0x4f4;
                    return MI_ISP_IQ_GetSharpness(Channel,(MI_ISP_IQ_SHARPNESS_TYPE_t *)pApiBuf);
                case 0x1013:
                    *ApiLen = 0x15c;
                    return MI_ISP_IQ_GetCrossTalk(Channel,(MI_ISP_IQ_CROSSTALK_TYPE_t *)pApiBuf);
                case 0x1014:
                    *ApiLen = 0x90;
                    return MI_ISP_IQ_GetOBC(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                case 0x1015:
                    *ApiLen = 0x90;
                    return MI_ISP_IQ_GetOBC_P1(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                case 0x1016:
                    *ApiLen = 0x37c;
                    return MI_ISP_IQ_GetWDR(Channel,(MI_ISP_IQ_WDR_TYPE_t *)pApiBuf);
                case 0x1017:
                    *ApiLen = 0x2f4;
                    return MI_ISP_IQ_GetDynamicDP(Channel,(MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)pApiBuf);
                case 0x1018:
                    *ApiLen = 0xcec;
                    return MI_ISP_IQ_GetHSV(Channel,(MI_ISP_IQ_HSV_TYPE_t *)pApiBuf);
                case 0x1019:
                    *ApiLen = 0x2f4;
                    return MI_ISP_IQ_GetRGBIR(Channel,(MI_ISP_IQ_RGBIR_TYPE_t *)pApiBuf);
                case 0x101a:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetFPN(Channel,(MI_ISP_IQ_FPN_TYPE_t *)pApiBuf);
                case 0x101b:
                    *ApiLen = 400;
                    return MI_ISP_IQ_GetPFC(Channel,(MI_ISP_IQ_PFC_TYPE_t *)pApiBuf);
                case 0x101c:
                    *ApiLen = 8;
                    return MI_ISP_IQ_GetDEMOSAIC(Channel,(MI_ISP_IQ_DEMOSAIC_TYPE_t *)pApiBuf);
                case 0x101d:
                    *ApiLen = 0x1c;
                    return MI_ISP_IQ_GetCOLORTRANS(Channel,(MI_ISP_IQ_COLORTRANS_TYPE_t *)pApiBuf);
                case 0x101e:
                    *ApiLen = 0x3c0;
                    return MI_ISP_IQ_GetHDR(Channel,(MI_ISP_IQ_HDR_TYPE_t *)pApiBuf);
                case 0x101f:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetEffect(Channel,(MI_ISP_IQ_EFFECT_TYPE_t *)pApiBuf);
                case 0x1020:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetEnSysMcnrMemory(Channel,(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *)pApiBuf);
                case 0x1021:
                    *ApiLen = 0x24c;
                    return MI_ISP_IQ_GetLSC(Channel,(MI_ISP_IQ_LSC_TYPE_t *)pApiBuf);
                case 0x1022:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetIQMode(Channel,(MI_ISP_IQ_PARAM_MODE_e *)pApiBuf);
                case 0x1025:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetNR3D_P1(Channel,(MI_ISP_IQ_NR3D_P1_TYPE_t *)pApiBuf);
                case 0x1026:
                    *ApiLen = 0x70;
                    return MI_ISP_IQ_GetWDRCurveAdv(Channel,(MI_ISP_IQ_WDRCurveAdv_TYPE_t *)pApiBuf);
                case 0x1027:
                    *ApiLen = 0x18;
                    return MI_ISP_IQ_GetR2Y(Channel,(MI_ISP_IQ_R2Y_TYPE_t *)pApiBuf);
                case 0x1028:
                    *ApiLen = 0x2090;
                    return MI_ISP_IQ_GetALSC(Channel,(MI_ISP_IQ_ALSC_TYPE_t *)pApiBuf);
                case 0x1029:
                    *ApiLen = 0x94;
                    return MI_ISP_IQ_GetLSC_CTRL(Channel,(MI_ISP_IQ_LSC_CTRL_TYPE_t *)pApiBuf);
                case 0x102a:
                    *ApiLen = 0x94;
                    return MI_ISP_IQ_GetALSC_CTRL(Channel,(MI_ISP_IQ_ALSC_CTRL_TYPE_t *)pApiBuf);
                case 0x102b:
                    *ApiLen = 0x48c;
                    return MI_ISP_IQ_GetDynamicDP_CLUSTER (Channel,(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *)pApiBuf);
                case 0x102c:
                    *ApiLen = 0x1a;
                    return MI_ISP_IQ_QueryCCMInfo(Channel,(MI_ISP_IQ_CCM_INFO_TYPE_t *)pApiBuf);
                case 0x102d:
                    *ApiLen = 0x59c;
                    return MI_ISP_IQ_GetNRLuma_Adv(Channel,(MI_ISP_IQ_NRLuma_Adv_TYPE_t *)pApiBuf);
                case 0x102e:
                    *ApiLen = 0x208;
                    return MI_ISP_IQ_GetNRChroma_Adv(Channel,(MI_ISP_IQ_NRChroma_Adv_TYPE_t *)pApiBuf);
                case 0x102f:
                    *ApiLen = 0x20;
                    return MI_ISP_IQ_GetPFC_EX(Channel,(MI_ISP_IQ_PFC_EX_TYPE_t *)pApiBuf);
                case 0x1030:
                    *ApiLen = 0x18;
                    return MI_ISP_IQ_GetHDR_EX(Channel,(MI_ISP_IQ_HDR_EX_TYPE_t *)pApiBuf);
                case 0x1031:
                    *ApiLen = 0x30;
                    return MI_ISP_IQ_GetSHP_EX(Channel,(MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pApiBuf);
                case 0x1032:
                    *ApiLen = 0x1c;
                    return MI_ISP_IQ_GetNR3D_EX(Channel,(MI_ISP_IQ_NR3D_EX_TYPE_t *)pApiBuf);
                case 0x1033:
                    *ApiLen = 0x664c;
                    return MI_ISP_IQ_GetDUMMY(Channel,(MI_ISP_IQ_DUMMY_TYPE_t *)pApiBuf);
                case 0x1034:
                    *ApiLen = 0x608;
                    return MI_ISP_IQ_GetDUMMY_EX(Channel,(MI_ISP_IQ_DUMMY_EX_TYPE_t *)pApiBuf);
                case 0x1035:
                    *ApiLen = 0x2208;
                    return MI_ISP_IQ_GetWDRCurveFull(Channel,(MI_ISP_IQ_WDRCurveFull_TYPE_t *)pApiBuf);
                case 0x1036:
                    *ApiLen = 0x404;
                    return MI_ISP_IQ_GetAdaptiveGamma(Channel,(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *)pApiBuf);
                case 0x1037:
                    *ApiLen = 4;
                    return MI_ISP_IQ_GetNRChroma_Pre(Channel,(MI_ISP_IQ_NRChroma_Pre_TYPE_t *)pApiBuf);
                case 0x1038:
                    *ApiLen = 0x108;
                    return MI_ISP_IQ_GetTEMP(Channel,(MI_ISP_IQ_TEMP_TYPE_t *)pApiBuf);
                case 0x1039:
                    *ApiLen = 1;
                    return MI_ISP_IQ_GetTEMP_INFO(Channel,(MI_ISP_IQ_TEMP_INFO_TYPE_t *)pApiBuf);
            }
        }
    }
    else if ((ApiId) < 0x180d)
    {
        if ((ApiId) < 0x1801)
        {
            if (((ApiId) + 0xebff & 0xffff) < 0x17)
            {
                switch ((ApiId))
                {
                    case 0x1401:
                        *ApiLen = 0x208;
                        return MI_ISP_AE_GetHistoWghtY(Channel,(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *)pApiBuf);
                    case 0x1402:
                        *ApiLen = 0x23c;
                        return MI_ISP_AE_QueryExposureInfo(Channel,(MI_ISP_AE_EXPO_INFO_TYPE_t *)pApiBuf);
                    case 0x1403:
                        *ApiLen = 8;
                        return MI_ISP_AE_GetEVComp(Channel,(MI_ISP_AE_EV_COMP_TYPE_t *)pApiBuf);
                    case 0x1404:
                        *ApiLen = 4;
                        return MI_ISP_AE_GetExpoMode(Channel,(MI_ISP_AE_MODE_TYPE_e *)pApiBuf);
                    case 0x1405:
                        *ApiLen = 0x10;
                        return MI_ISP_AE_GetManualExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                    case 0x1406:
                        *ApiLen = 4;
                        return MI_ISP_AE_GetState(Channel,(MI_ISP_SM_STATE_TYPE_e *)pApiBuf);
                    case 0x1407:
                        *ApiLen = 0x84;
                        return MI_ISP_AE_GetTarget(Channel,(MI_ISP_AE_INTP_LUT_TYPE_t *)pApiBuf);
                    case 0x1408:
                        *ApiLen = 0x28;
                        return MI_ISP_AE_GetConverge(Channel,(MI_ISP_AE_CONV_CONDITON_TYPE_t *)pApiBuf);
                    case 0x1409:
                        *ApiLen = 0x20;
                        return MI_ISP_AE_GetExposureLimit(Channel,(MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pApiBuf);
                    case 0x140a:
                        *ApiLen = 0x104;
                        return MI_ISP_AE_GetPlainLongExpoTable(Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                    case 0x140b:
                        *ApiLen = 0x104;
                        return MI_ISP_AE_GetPlainShortExpoTable(Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                    case 0x140c:
                        *ApiLen = 4;
                        return MI_ISP_AE_GetWinWgtType(Channel,(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *)pApiBuf);
                    case 0x140d:
                        *ApiLen = 0xc04;
                        return MI_ISP_AE_GetWinWgt(Channel,(MI_ISP_AE_WIN_WEIGHT_TYPE_t *)pApiBuf);
                    case 0x140e:
                        *ApiLen = 4;
                        return MI_ISP_AE_GetFlicker(Channel,(MI_ISP_AE_FLICKER_TYPE_e *)pApiBuf);
                    case 0x140f:
                        *ApiLen = 0x128;
                        return MI_ISP_AE_GetStrategy(Channel,(MI_ISP_AE_STRATEGY_TYPE_t *)pApiBuf);
                    case 0x1410:
                        *ApiLen = 8;
                        return MI_ISP_AE_GetRGBIRAE(Channel,(MI_ISP_AE_RGBIR_AE_TYPE_t *)pApiBuf);
                    case 0x1411:
                        *ApiLen = 0x84;
                        return MI_ISP_AE_GetHDR(Channel,(MI_ISP_AE_HDR_TYPE_t *)pApiBuf);
                    case 0x1412:
                        *ApiLen = 0x10;
                        return MI_ISP_AE_GetManualShortExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                    case 0x1413:
                        *ApiLen = 0x10;
                        return MI_ISP_AE_GetFlickerEX(Channel,(MI_ISP_AE_FLICKER_EX_TYPE_t *)pApiBuf);
                    case 0x1414:
                        *ApiLen = 0xc;
                        return MI_ISP_AE_QueryFlickerInfo(Channel,(MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *)pApiBuf);
                    case 0x1415:
                        *ApiLen = 8;
                        return MI_ISP_AE_GetStabilizer(Channel,(MI_ISP_AE_STABILIZER_TYPE_t *)pApiBuf);
                    case 0x1416:
                        *ApiLen = 0x294;
                        return MI_ISP_AE_GetStrategyEX(Channel,(MI_ISP_AE_STRATEGY_EX_TYPE_t *)pApiBuf);
                    case 0x1417:
                        *ApiLen = 0xe;
                        return MI_ISP_AE_QueryStrategyEXInfo (Channel,(MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *)pApiBuf);
                }
            }
        }
        else
        {
            switch ((ApiId))
            {
                case 0x1801:
                    *ApiLen = 0x18;
                    return MI_ISP_AWB_QueryInfo(Channel,(MI_ISP_AWB_QUERY_INFO_TYPE_t *)pApiBuf);
                case 0x1802:
                    *ApiLen = 0x5b8;
                    return MI_ISP_AWB_GetAttr(Channel,(MI_ISP_AWB_ATTR_TYPE_t *)pApiBuf);
                case 0x1803:
                    *ApiLen = 0x34;
                    return MI_ISP_AWB_GetAttrEx(Channel,(MI_ISP_AWB_ATTR_EX_TYPE_t *)pApiBuf);
                case 0x1804:
                    *ApiLen = 0x2c;
                    return MI_ISP_AWB_GetMultiLSAttr(Channel,(MI_ISP_AWB_MULTILS_LS_TYPE_t *)pApiBuf);
                case 0x1805:
                    *ApiLen = 0x16;
                    return MI_ISP_AWB_GetCTWeight(Channel,(MI_ISP_AWB_CT_WEIGHT_TYPE_t *)pApiBuf);
                case 0x1806:
                    *ApiLen = 4;
                    return MI_ISP_AWB_GetCTMwbAttr(Channel,(MI_ISP_AWB_CTMWB_PARAM_t *)pApiBuf);
                case 0x1809:
                    *ApiLen = 0xc;
                    return MI_ISP_AWB_GetStabilizer(Channel,(MI_ISP_AWB_STABILIZER_PARAM_t *)pApiBuf);
                case 0x180a:
                    *ApiLen = 0x10;
                    return MI_ISP_AWB_GetStabilizerInfo(Channel,(MI_ISP_AWB_STABILIZER_INFO_t *)pApiBuf);
                case 0x180b:
                    *ApiLen = sizeof(MI_ISP_AWB_SpecialCaseType_t);
                    return MI_ISP_AWB_GetSpecialCase(Channel, (MI_ISP_AWB_SpecialCaseType_t *)pApiBuf);
                case 0x180c:
                    *ApiLen = sizeof(MI_ISP_AWB_SpecialCaseInfoType_t);
                    return MI_ISP_AWB_QuerySpecialCaseInfo(Channel, (MI_ISP_AWB_SpecialCaseInfoType_t *)pApiBuf);
            }
        }
    }
    else if ((ApiId) < 0x1c31)
    {
        if (0x1c28 < (ApiId))
        {
            switch ((ApiId))
            {
                case 0x1c2a:
                    *ApiLen = 8;
                    return MI_ISP_AF_GetMotor(Channel,(MI_ISP_AF_MOTOR_TYPE_t *)pApiBuf);
                case 0x1c2b:
                    *ApiLen = 0x110;
                    return MI_ISP_AF_GetAccWeight(Channel,(MI_ISP_AF_ACC_WEIGHT_TYPE_t *)pApiBuf);
                case 0x1c2c:
                    *ApiLen = 8;
                    return MI_ISP_AF_GetOneShot(Channel,(MI_ISP_AF_ONESHOT_TYPE_t *)pApiBuf);
                case 0x1c2d:
                    *ApiLen = 0x18;
                    return MI_ISP_AF_GetSceneChange(Channel,(MI_ISP_AF_SCENE_CHANGE_TYPE_t *)pApiBuf);
                case 0x1c2e:
                    *ApiLen = 8;
                    return MI_ISP_AF_GetSearchStart(Channel,(MI_ISP_AF_SEARCH_START_TYPE_t *)pApiBuf);
                case 0x1c2f:
                    *ApiLen = 6;
                    return MI_ISP_AF_GetSearch(Channel,(MI_ISP_AF_SEARCH_TYPE_t *)pApiBuf);
                case 0x1c30:
                    *ApiLen = 4;
                    return MI_ISP_AF_QueryInfo(Channel,(MI_ISP_AF_QUERY_INFO_TYPE_t *)pApiBuf);
                default:
                    *ApiLen = 0x10;
                    return MI_ISP_AF_GetAttr(Channel,(MI_ISP_AF_ATTR_TYPE_t *)pApiBuf);
            }
        }
        if (((ApiId) + 0xe3ff & 0xffff) < 4)
        {
            switch ((ApiId))
            {
                case 0x1c01:
                    *ApiLen = 8;
                    return MI_ISP_AF_GetHWRoiMode(Channel,(MI_ISP_AF_HW_ROI_MODE_TYPE_t *)pApiBuf);
                case 0x1c02:
                    *ApiLen = 0x80;
                    return MI_ISP_AF_GetHWWin(Channel,(MI_ISP_AF_HW_WIN_TYPE_t *)pApiBuf);
                case 0x1c03:
                    *ApiLen = 0x54;
                    return MI_ISP_AF_GetHWFilterAttr(Channel,(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *)pApiBuf);
                case 0x1c04:
                    *ApiLen = 0x34;
                    return MI_ISP_AF_GetHWFilterSq(Channel,(MI_ISP_AF_HW_FILTERSQ_TYPE_t *)pApiBuf);
            }
        }
    }
    else
    {
        if ((ApiId) == 0x2802)
        {
            *ApiLen = 4;
            return MI_ISP_IQ_GetIQind(Channel,(MI_ISP_IQ_INDEX_e *)pApiBuf);
        }
        if (((ApiId) - 0x2c03 & 0xffff) < 4)
        {
            switch ((ApiId) - 0x2c03)
            {
                case 0:
                    *ApiLen = 0x54;
                    return MI_ISP_AWB_GetCTCaliAttr(Channel,(MI_ISP_AWB_CT_CALI_TYPE_t *)pApiBuf);
                case 1:
                    *ApiLen = 0x5a04;
                    return MI_ISP_AWB_GetCTStats(Channel,(MI_ISP_AWB_CT_STATISTICS_TYPE_t *)pApiBuf);
                case 2:
                    *ApiLen = 0x8700;
                    return MI_ISP_AWB_GetHWStats(Channel,(MI_ISP_AWB_HW_STATISTICS_TYPE_t *)pApiBuf);
                case 3:
                    *ApiLen = 0x50;
                    return MI_ISP_AWB_GetCurCTCaliAttr(Channel,(MI_ISP_AWB_CUR_CT_CALI_TYPE_t *)pApiBuf);
            }
        }
    }
    return -1;
}

MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EV_COMP_TYPE_t, MI_ISP_AE_SetEVComp);
}

MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_MODE_TYPE_e, MI_ISP_AE_SetExpoMode);
}

MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualExpo);
}

MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualShortExpo);
}

MI_S32 call_MI_ISP_AE_SetState(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_SM_STATE_TYPE_e, MI_ISP_AE_SetState);
}

MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_INTP_LUT_TYPE_t, MI_ISP_AE_SetTarget);
}

MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_CONV_CONDITON_TYPE_t, MI_ISP_AE_SetConverge);
}

MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_LIMIT_TYPE_t, MI_ISP_AE_SetExposureLimit);
}

MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainLongExpoTable);
}

MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainShortExpoTable);
}

MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_WIN_WEIGHT_TYPE_t, MI_ISP_AE_SetWinWgt);
}

MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_TYPE_e, MI_ISP_AE_SetFlicker);
}

MI_S32 call_MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_EX_TYPE_t, MI_ISP_AE_SetFlickerEX);
}

MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_RGBIR_AE_TYPE_t, MI_ISP_AE_SetRGBIRAE);
}

MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_HDR_TYPE_t, MI_ISP_AE_SetHDR);
}

MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_TYPE_t, MI_ISP_AE_SetStrategy);
}

MI_S32 call_MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_EX_TYPE_t, MI_ISP_AE_SetStrategyEX);
}

MI_S32 call_MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AE_STABILIZER_TYPE_t, MI_ISP_AE_SetStabilizer);
}

MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_TYPE_t, MI_ISP_AWB_SetAttr);
}

MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_EX_TYPE_t, MI_ISP_AWB_SetAttrEx);
}

MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_MULTILS_LS_TYPE_t, MI_ISP_AWB_SetMultiLSAttr);
}

MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CT_CALI_TYPE_t, MI_ISP_AWB_SetCTCaliAttr);
}

MI_S32 call_MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CTMWB_PARAM_t, MI_ISP_AWB_SetCTMwbAttr);
}

MI_S32 call_MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_STABILIZER_PARAM_t, MI_ISP_AWB_SetStabilizer);
}

MI_S32 call_MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AWB_SpecialCaseType_t, MI_ISP_AWB_SetSpecialCase);
}

MI_S32 call_MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_ROI_MODE_TYPE_t, MI_ISP_AF_SetHWRoiMode);
}

MI_S32 call_MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_WIN_TYPE_t, MI_ISP_AF_SetHWWin);
}

MI_S32 call_MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, MI_ISP_AF_SetHWFilterAttr);
}

MI_S32 call_MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_HW_FILTERSQ_TYPE_t, MI_ISP_AF_SetHWFilterSq);
}

MI_S32 call_MI_ISP_AF_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ATTR_TYPE_t, MI_ISP_AF_SetAttr);
}

MI_S32 call_MI_ISP_AF_SetMotor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_MOTOR_TYPE_t, MI_ISP_AF_SetMotor);
}

MI_S32 call_MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ACC_WEIGHT_TYPE_t, MI_ISP_AF_SetAccWeight);
}

MI_S32 call_MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_ONESHOT_TYPE_t, MI_ISP_AF_SetOneShot);
}

MI_S32 call_MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SCENE_CHANGE_TYPE_t, MI_ISP_AF_SetSceneChange);
}

MI_S32 call_MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SEARCH_START_TYPE_t, MI_ISP_AF_SetSearchStart);
}

MI_S32 call_MI_ISP_AF_SetSearch(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_AF_SEARCH_TYPE_t, MI_ISP_AF_SetSearch);
}

MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_SetFPN);
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_SetDynamicDP);
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, MI_ISP_IQ_SetDynamicDP_CLUSTER);
}

MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_SetCrossTalk);
}

MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_SetFalseColor);
}

MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC);
}

MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC_P1);
}

MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_SetNRDeSpike);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_SetNRLuma);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_SetNRChroma);
}

MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_SetNR3D);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_SetNR3D_P1);
}

MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_SetRGBMatrix);
}

MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_SetHSV);
}

MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_SetRGBGamma);
}

MI_S32 call_MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, MI_ISP_IQ_SetAdaptiveGamma);
}

MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_SetBrightness);
}

MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_SetLightness);
}

MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_SetContrast);
}

MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_SetColorToGray);
}

MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_SetSharpness);
}

MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_SetSaturation);
}

MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_SetPFC);
}

MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_SetYUVGamma);
}

MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_SetWDR);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_SetWDRCurveAdv);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveFull_TYPE_t, MI_ISP_IQ_SetWDRCurveFull);
}

MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_SetHDR);
}

MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_SetCOLORTRANS);
}

MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_SetRGBIR);
}

MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_SetLSC);
}

MI_S32 call_MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_SetLSC_CTRL);
}

MI_S32 call_MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_TYPE_t, MI_ISP_IQ_SetALSC);
}

MI_S32 call_MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_SetALSC_CTRL);
}

MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_SetDefog);
}

MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_SetDEMOSAIC);
}

MI_S32 call_MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_R2Y_TYPE_t, MI_ISP_IQ_SetR2Y);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLuma_Adv_TYPE_t, MI_ISP_IQ_SetNRLuma_Adv);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Adv_TYPE_t, MI_ISP_IQ_SetNRChroma_Adv);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Pre_TYPE_t, MI_ISP_IQ_SetNRChroma_Pre);
}

MI_S32 call_MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_EX_TYPE_t, MI_ISP_IQ_SetPFC_EX);
}

MI_S32 call_MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_EX_TYPE_t, MI_ISP_IQ_SetHDR_EX);
}

MI_S32 call_MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_EX_TYPE_t, MI_ISP_IQ_SetSHP_EX);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_EX_TYPE_t, MI_ISP_IQ_SetNR3D_EX);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_TYPE_t, MI_ISP_IQ_SetDUMMY);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_EX_TYPE_t, MI_ISP_IQ_SetDUMMY_EX);
}

MI_S32 call_MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_TEMP_TYPE_t, MI_ISP_IQ_SetTEMP);
}

MI_S32 call_MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALLAPI(MI_ISP_IQ_VERSION_INFO_TYPE_t, MI_ISP_IQ_SetVersionInfo);
}

static MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[85] = {
    {5, 0x1403, call_MI_ISP_AE_SetEVComp},
    {5, 0x1404, call_MI_ISP_AE_SetExpoMode},
    {5, 0x1405, call_MI_ISP_AE_SetManualExpo},
    {5, 0x1406, call_MI_ISP_AE_SetState},
    {5, 0x1407, call_MI_ISP_AE_SetTarget},
    {5, 0x1408, call_MI_ISP_AE_SetConverge},
    {5, 0x1409, call_MI_ISP_AE_SetExposureLimit},
    {5, 0x140A, call_MI_ISP_AE_SetPlainLongExpoTable},
    {5, 0x140B, call_MI_ISP_AE_SetPlainShortExpoTable},
    {5, 0x140D, call_MI_ISP_AE_SetWinWgt},
    {5, 0x140E, call_MI_ISP_AE_SetFlicker},
    {5, 0x1413, call_MI_ISP_AE_SetFlickerEX},
    {5, 0x140F, call_MI_ISP_AE_SetStrategy},
    {5, 0x1410, call_MI_ISP_AE_SetRGBIRAE},
    {5, 0x1411, call_MI_ISP_AE_SetAEHDR},
    {5, 0x1412, call_MI_ISP_AE_SetManualShortExpo},
    {5, 0x1415, call_MI_ISP_AE_SetStabilizer},
    {5, 0x1416, call_MI_ISP_AE_SetStrategyEX},
    {5, 0x1802, call_MI_ISP_AWB_SetAttr},
    {5, 0x1803, call_MI_ISP_AWB_SetAttrEx},
    {5, 0x1804, call_MI_ISP_AWB_SetMultiLSAttr},
    {5, 0x2C03, call_MI_ISP_AWB_SetCTCaliAttr},
    {5, 0x1806, call_MI_ISP_AWB_SetCTMwbAttr},
    {5, 0x1809, call_MI_ISP_AWB_SetStabilizer},
    {5, 0x180b, call_MI_ISP_AWB_SetSpecialCase},
    {5, 0x1C01, call_MI_ISP_AF_SetHWRoiMode},
    {5, 0x1C02, call_MI_ISP_AF_SetHWWin},
    {5, 0x1C03, call_MI_ISP_AF_SetHWFilterAttr},
    {5, 0x1C04, call_MI_ISP_AF_SetHWFilterSq},
    {5, 0x1C29, call_MI_ISP_AF_SetAttr},
    {5, 0x1C2A, call_MI_ISP_AF_SetMotor},
    {5, 0x1C2B, call_MI_ISP_AF_SetAccWeight},
    {5, 0x1C2C, call_MI_ISP_AF_SetOneShot},
    {5, 0x1C2D, call_MI_ISP_AF_SetSceneChange},
    {5, 0x1C2E, call_MI_ISP_AF_SetSearchStart},
    {5, 0x1C2F, call_MI_ISP_AF_SetSearch},
    {5, 0x1001, call_MI_ISP_IQ_SetVersionInfo},
    {5, 0x1004, call_MI_ISP_IQ_SetColorToGray},
    {5, 0x1005, call_MI_ISP_IQ_SetContrast},
    {5, 0x1006, call_MI_ISP_IQ_SetBrightness},
    {5, 0x1007, call_MI_ISP_IQ_SetLightness},
    {5, 0x1008, call_MI_ISP_IQ_SetRGBGamma},
    {5, 0x1009, call_MI_ISP_IQ_SetYUVGamma},
    {5, 0x100A, call_MI_ISP_IQ_SetSaturation},
    {5, 0x100B, call_MI_ISP_IQ_SetDefog},
    {5, 0x100C, call_MI_ISP_IQ_SetRGBMatrix},
    {5, 0x100D, call_MI_ISP_IQ_SetFalseColor},
    {5, 0x100E, call_MI_ISP_IQ_SetNR3D},
    {5, 0x100F, call_MI_ISP_IQ_SetNRDeSpike},
    {5, 0x1010, call_MI_ISP_IQ_SetNRLuma},
    {5, 0x1011, call_MI_ISP_IQ_SetNRChroma},
    {5, 0x1012, call_MI_ISP_IQ_SetSharpness},
    {5, 0x1013, call_MI_ISP_IQ_SetCrossTalk},
    {5, 0x1014, call_MI_ISP_IQ_SetOBC},
    {5, 0x1015, call_MI_ISP_IQ_SetOBC_P1},
    {5, 0x1016, call_MI_ISP_IQ_SetWDR},
    {5, 0x1017, call_MI_ISP_IQ_SetDynamicDP},
    {5, 0x1018, call_MI_ISP_IQ_SetHSV},
    {5, 0x1019, call_MI_ISP_IQ_SetRGBIR},
    {5, 0x101A, call_MI_ISP_IQ_SetFPN},
    {5, 0x101B, call_MI_ISP_IQ_SetPFC},
    {5, 0x101C, call_MI_ISP_IQ_SetDeMosaic},
    {5, 0x101D, call_MI_ISP_IQ_SetCOLORTRANS},
    {5, 0x101E, call_MI_ISP_IQ_SetHDR},
    {5, 0x1021, call_MI_ISP_IQ_SetLSC},
    {5, 0x1025, call_MI_ISP_IQ_SetNR3D_P1},
    {5, 0x1026, call_MI_ISP_IQ_SetWDRCurveAdv},
    {5, 0x1027, call_MI_ISP_IQ_SetR2Y},
    {5, 0x1028, call_MI_ISP_IQ_SetALSC},
    {5, 0x1029, call_MI_ISP_IQ_SetLSC_CTRL},
    {5, 0x102A, call_MI_ISP_IQ_SetALSC_CTRL},
    {5, 0x102B, call_MI_ISP_IQ_SetDynamicDP_CLUSTER},
    {5, 0x102D, call_MI_ISP_IQ_SetNRLuma_Adv},
    {5, 0x102E, call_MI_ISP_IQ_SetNRChroma_Adv},
    {5, 0x102F, call_MI_ISP_IQ_SetPFC_EX},
    {5, 0x1030, call_MI_ISP_IQ_SetHDR_EX},
    {5, 0x1031, call_MI_ISP_IQ_SetSHP_EX},
    {5, 0x1032, call_MI_ISP_IQ_SetNR3D_EX},
    {5, 0x1033, call_MI_ISP_IQ_SetDUMMY},
    {5, 0x1034, call_MI_ISP_IQ_SetDUMMY_EX},
    {5, 0x1035, call_MI_ISP_IQ_SetWDRCurveFull},
    {5, 0x1036, call_MI_ISP_IQ_SetAdaptiveGamma},
    {5, 0x1037, call_MI_ISP_IQ_SetNRChroma_Pre},
    {5, 0x1038, call_MI_ISP_IQ_SetTEMP},
    {0xFFFFFFFF, 0xFFFF},
};

void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param)
{
}

MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    u16 uVar1;
    MI_U16 MVar2;
    MI_U8 **ppMVar3;
    int *piVar5;
    int iVar6;
    MI_S32 MVar7;
    MI_ISP_EXCUTE_CMD_ARRAY_t *pMVar8;
    MI_U8 *pParamArray[6];

    uVar1 = *(u16 *)(param_buf + 2);
    MVar2 = *(MI_U16 *)param_buf;
    if (uVar1 > 6)
    {
        ISPMID_LOG(ISP_LOG_DBG, "\nFailed !! API ID = %d has %d parameters\n",MVar2,uVar1);
        return -1;
    }
    memset(pParamArray,0,0x18);
    iVar6 = uVar1 * 4;
    ppMVar3 = pParamArray;
    piVar5 = (int *)param_buf;
    while (piVar5 != (int *)(param_buf + iVar6))
    {
        piVar5 = piVar5 + 1;
        *ppMVar3 = param_buf + *piVar5 + iVar6 + 4;
        ppMVar3 = ppMVar3 + 1;
    }
    MVar7 = 0;
    for (pMVar8 = isp_cmd_tbl; pMVar8->callback != NULL; pMVar8 = pMVar8 + 1)
    {
        if (((pMVar8->u32CmdType == cmd_type) && (pMVar8->u16APIID == MVar2)) && (MVar7 = (*pMVar8->callback)(Channel,pParamArray,(MI_U8)uVar1), MVar7 == -1))
            ISPMID_LOG(ISP_LOG_DBG, "\nFailed !! API ID = %d ret = %d\n",pMVar8->u16APIID,0xffffffff);
    }
    return MVar7;
}

MI_S32 MI_ISP_ALGO_API_CmdLoadBinFile(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 MVar2;
    MI_U32 MVar3;
    MI_U32 *data;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sSDKVersion;
    MI_ISP_API_PARAM_t sParam;
    MI_ISP_API_BIN_FILE_t sBinFile;

    memset(&sParam,0,0x10);
    sBinFile = *(MI_ISP_API_BIN_FILE_t *)bindata_buf;
    data = (MI_U32 *)(bindata_buf + sizeof(sBinFile));
    if ((s8)sBinFile.u32Reserved[1] != 0 && (MVar3 = MI_ISP_API_CRC32((MI_U8 *)data,sBinFile.u32DataLen), sBinFile.u32Checksum != MVar3))
    {
        ISPMID_LOG(ISP_LOG_DBG, "Checksum Version : 0x%2X\n",(s8)sBinFile.u32Reserved[1]);
        ISPMID_LOG(ISP_LOG_DBG, "Failed to Compare Checksum : 0x%8X\n", sBinFile.u32Checksum);
    }
    else
    {
        MVar2 = MI_ISP_IQ_GetVersionInfo(Channel,&sSDKVersion);
        ISPMID_LOG(ISP_LOG_DBG, "[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Major,sBinFile.u32ISPVer >> 0x10);
        ISPMID_LOG(ISP_LOG_DBG, "[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Minor, sBinFile.u32ISPVer & 0xffff);
        if (sBinFile.u32ISPVer >> 0x10 != sSDKVersion.stParaAPI.u32Major)
        {
            ISPMID_LOG(ISP_LOG_DBG, "ooooops,SDK & iqbinfile major version is not match.\n");
            MVar2 = -1;
        }
        if (((sBinFile.u32ISPVer & 0xffff) != sSDKVersion.stParaAPI.u32Minor) && (IspLogGetEn() & 0x1) != 0)
            CamOsPrintf("warning warning!!!SDK & iqbinfile minor version is not match.\n");
        if ((user_key == 0) || (sBinFile.u32MagicKey == user_key))
        {
            MVar3 = sBinFile.u32DataLen;
            if (MVar2 != 0)
                return MVar2;
            while ( true )
            {
                while ( true )
                {
                    if (MVar3 == 0)
                        return MVar2;
                    sParam = *(MI_ISP_API_PARAM_t *)data;
                    if (sParam.u32MagicKey == sBinFile.u32MagicKey)
                        break;
                    ISPMID_LOG(ISP_LOG_DBG, "Failed to Compare magic key : 0x%x\n",sBinFile.u32MagicKey);
                }
                MVar2 = MI_ISP_API_EXCUTE_CMD(Channel,sParam.sCmdheader.CmdType,(MI_U8 *)(data + 3));
                MVar3 = MVar3 + (-0xc - sParam.sCmdheader.CmdLen);
                if (MVar3 == 0)
                    break;
                data = (MI_U32 *)((int)data + sParam.sCmdheader.CmdLen + 0xc);
            }
            return MVar2;
        }
        ISPMID_LOG(ISP_LOG_DBG, "Key check failed!\n");
        ISPMID_LOG(ISP_LOG_DBG, "Magic_key = 0x%x, User_key = 0x%x\n", sBinFile.u32MagicKey, user_key);
    }
    return -1;
}

MI_S32 MI_ISP_API_Reset(MI_U32 Channel, MI_U16 APIID)
{
    MI_ISP_IQ_RGBGAMMA_TYPE_t *data;
    MI_S32 MVar1;

    switch (APIID)
    {
        case 1:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,4);
            data->bEnable = SS_FALSE;
            MVar1 = MI_ISP_IQ_SetFPN(Channel,(MI_ISP_IQ_FPN_TYPE_t *)data);
            break;
        case 2:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x1e8);
            memset(data,0,0x1e8);
            MVar1 = MI_ISP_IQ_SetRGBMatrix(Channel,(MI_ISP_IQ_RGBMATRIX_TYPE_t *)data);
            break;
        case 3:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x1a0);
            memset(data,0,0x1a0);
            MVar1 = MI_ISP_IQ_SetSaturation(Channel,(MI_ISP_IQ_SATURATION_TYPE_t *)data);
            break;
        case 4:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x90);
            memset(data,0,0x90);
            MVar1 = MI_ISP_IQ_SetOBC(Channel,(MI_ISP_IQ_OBC_TYPE_t *)data);
            break;
        case 5:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x90);
            memset(data,0,0x90);
            MVar1 = MI_ISP_IQ_SetOBC_P1(Channel,(MI_ISP_IQ_OBC_TYPE_t *)data);
            break;
        case 6:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x80);
            memset(data,0,0x80);
            MVar1 = MI_ISP_IQ_SetFalseColor(Channel,(MI_ISP_IQ_FALSECOLOR_TYPE_t *)data);
            break;
        case 7:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x15c);
            memset(data,0,0x15c);
            MVar1 = MI_ISP_IQ_SetCrossTalk(Channel,(MI_ISP_IQ_CROSSTALK_TYPE_t *)data);
            break;
        case 8:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x24c);
            memset(data,0,0x24c);
            MVar1 = MI_ISP_IQ_SetNRDeSpike(Channel,(MI_ISP_IQ_NRDESPIKE_TYPE_t *)data);
            break;
        case 9:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x4f4);
            memset(data,0,0x4f4);
            MVar1 = MI_ISP_IQ_SetSharpness(Channel,(MI_ISP_IQ_SHARPNESS_TYPE_t *)data);
            break;
        case 10:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x6f0);
            memset(data,0,0x6f0);
            MVar1 = MI_ISP_IQ_SetNR3D(Channel,(MI_ISP_IQ_NR3D_TYPE_t *)data);
            break;
        case 0xb:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x4c);
            memset(data,0,0x4c);
            MVar1 = MI_ISP_IQ_SetBrightness(Channel,(MI_ISP_IQ_BRIGHTNESS_TYPE_t *)data);
            break;
        case 0xc:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x4c);
            memset(data,0,0x4c);
            MVar1 = MI_ISP_IQ_SetLightness(Channel,(MI_ISP_IQ_LIGHTNESS_TYPE_t *)data);
            break;
        case 0xd:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x4c);
            memset(data,0,0x4c);
            MVar1 = MI_ISP_IQ_SetContrast(Channel,(MI_ISP_IQ_CONTRAST_TYPE_t *)data);
            break;
        case 0xe:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x6608);
            memset(data,0,0x6608);
            MVar1 = MI_ISP_IQ_SetRGBGamma(Channel,data);
            break;
        case 0xf:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,4);
            data->bEnable = SS_FALSE;
            MVar1 = MI_ISP_IQ_SetColorToGray(Channel,(MI_ISP_IQ_COLORTOGRAY_TYPE_t *)data);
            break;
        case 0x10:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x70);
            memset(data,0,0x70);
            MVar1 = MI_ISP_IQ_SetNRLuma(Channel,(MI_ISP_IQ_NRLUMA_TYPE_t *)data);
            break;
        case 0x11:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x1c);
            memset(data,0,0x1c);
            MVar1 = MI_ISP_IQ_SetDefog(Channel,(MI_ISP_IQ_DEFOG_TYPE_t *)data);
            break;
        case 0x13:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x2f4);
            memset(data,0,0x2f4);
            MVar1 = MI_ISP_IQ_SetDynamicDP(Channel,(MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)data);
            break;
        case 0x14:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0xcec);
            memset(data,0,0xcec);
            MVar1 = MI_ISP_IQ_SetHSV(Channel,(MI_ISP_IQ_HSV_TYPE_t *)data);
            break;
        case 0x15:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x37c);
            memset(data,0,0x37c);
            MVar1 = MI_ISP_IQ_SetWDR(Channel,(MI_ISP_IQ_WDR_TYPE_t *)data);
            break;
        case 0x16:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x2f4);
            memset(data,0,0x2f4);
            MVar1 = MI_ISP_IQ_SetRGBIR(Channel,(MI_ISP_IQ_RGBIR_TYPE_t *)data);
            break;
        case 0x17:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x4408);
            memset(data,0,0x4408);
            MVar1 = MI_ISP_IQ_SetYUVGamma(Channel,(MI_ISP_IQ_YUVGAMMA_TYPE_t *)data);
            break;
        case 0x19:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x1c);
            memset(data,0,0x1c);
            MVar1 = MI_ISP_IQ_SetCOLORTRANS(Channel,(MI_ISP_IQ_COLORTRANS_TYPE_t *)data);
            break;
        case 0x1a:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x3c0);
            memset(data,0,0x3c0);
            MVar1 = MI_ISP_IQ_SetHDR(Channel,(MI_ISP_IQ_HDR_TYPE_t *)data);
            break;
        case 0x1b:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,4);
            data->bEnable = SS_FALSE;
            MVar1 = MI_ISP_IQ_SetEffect(Channel,(MI_ISP_IQ_EFFECT_TYPE_t *)data);
            break;
        case 0x1c:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,400);
            memset(data,0,400);
            MVar1 = MI_ISP_IQ_SetPFC(Channel,(MI_ISP_IQ_PFC_TYPE_t *)data);
            break;
        case 0x1d:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x118);
            memset(data,0,0x118);
            MVar1 = MI_ISP_IQ_SetNRChroma(Channel,(MI_ISP_IQ_NRChroma_TYPE_t *)data);
            break;
        case 0x1e:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,8);
            data->bEnable = SS_FALSE;
            data->enOpType = SS_OP_TYP_AUTO;
            MVar1 = MI_ISP_IQ_SetDEMOSAIC(Channel,(MI_ISP_IQ_DEMOSAIC_TYPE_t *)data);
            break;
        case 0x1f:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,4);
            data->bEnable = SS_FALSE;
            MVar1 = MI_ISP_IQ_SetNR3D_P1(Channel,(MI_ISP_IQ_NR3D_P1_TYPE_t *)data);
            break;
        case 0x20:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x70);
            memset(data,0,0x70);
            MVar1 = MI_ISP_IQ_SetWDRCurveAdv(Channel,(MI_ISP_IQ_WDRCurveAdv_TYPE_t *)data);
            break;
        case 0x23:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x24c);
            memset(data,0,0x24c);
            MVar1 = MI_ISP_IQ_SetLSC(Channel,(MI_ISP_IQ_LSC_TYPE_t *)data);
            break;
        case 0x24:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x94);
            memset(data,0,0x94);
            MVar1 = MI_ISP_IQ_SetLSC_CTRL(Channel,(MI_ISP_IQ_LSC_CTRL_TYPE_t *)data);
            break;
        case 0x26:
            data = (MI_ISP_IQ_RGBGAMMA_TYPE_t *)CamOsMemCalloc(1,0x94);
            memset(data,0,0x94);
            MVar1 = MI_ISP_IQ_SetALSC_CTRL(Channel,(MI_ISP_IQ_ALSC_CTRL_TYPE_t *)data);
            break;
        default:
            ISPMID_LOG(ISP_LOG_DBG, "[%s] [Error] API ID = %3d is not support!\n",__FUNCTION__,APIID);
            return -1;
    }
    CamOsMemRelease(data);
    return MVar1;
}

MI_S32 MI_ISP_ALGO_API_DisableAllApi(MI_U32 Channel)
{
    MI_S32 s32Ret = 0;

    return s32Ret;
}

MI_S32 MI_ISP_ALGO_API_CmdLoadCaliData(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem)
{
    u32 uVar1;
    s32 sVar3;
    MI_U32 *pMVar4;
    void *pData;
    MI_U32 MVar5;
    u32 nCtlID;
    char *pcVar7;
    MI_ISP_API_CALI_FILE_t sCaliFile;

    sCaliFile = *(MI_ISP_API_CALI_FILE_t *)bindata_buf;
    if ((BIN_BUF_MAX_LEN < sizeof(MI_ISP_API_CALI_FILE_t)) || (sCaliFile.u32DataSize < sizeof(MI_ISP_API_CALI_FILE_t)) || (sCaliFile.u32DataSize != BIN_BUF_MAX_LEN))
    {
        ISPMID_LOG(ISP_LOG_DBG, "[%s] Calibration data size not correct \n", "MI_ISP_ALGO_API_CmdLoadCaliData");
        return -1;
    }
    if (!(sCaliFile.u32CaliVer & 0xfc))
    {
        ISPMID_LOG(ISP_LOG_DBG, "[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", "MI_ISP_ALGO_API_CmdLoadCaliData",sCaliFile.u32CaliVer);
        ISPMID_LOG(ISP_LOG_DBG, "[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, Reserved[3] = 0x%08X\n", __FUNCTION__, sCaliFile.u32DataSize, sCaliFile.u32Checksum, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }
    else
    {
        uVar1 = IspLogGetEn();
        MVar5 = sCaliFile.u32DataSize;
        if (uVar1 & 0x1)
            CamOsPrintf("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n", __FUNCTION__, sCaliFile.u32CaliVer, MVar5, sCaliFile.u32Checksum, MI_ISP_API_CRC32(bindata_buf + 0x14,sCaliFile.u32DataSize - 0x14));
        ISPMID_LOG(ISP_LOG_DBG, "[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", "MI_ISP_ALGO_API_CmdLoadCaliData",sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }
    if (((sCaliFile.u32CaliVer & 0xffff) >> 8 == 0) || (MVar5 = MI_ISP_API_CRC32(bindata_buf + 0x14,sCaliFile.u32DataSize - 0x14), sCaliFile.u32Checksum == MVar5))
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x1)
        {
            if (eCaliItem == SS_CALI_ITEM_AWB)
            {
                pcVar7 = " AWB";
            }
            else if (eCaliItem == SS_CALI_ITEM_OBC)
            {
                pcVar7 = " OBC";
            }
            else if (eCaliItem == SS_CALI_ITEM_SDC)
            {
                pcVar7 = " SDC";
            }
            else if (eCaliItem != SS_CALI_ITEM_LSC)
            {
                pcVar7 = "ALSC";
                if (eCaliItem != SS_CALI_ITEM_ALSC)
                    pcVar7 = "UNKNOWN";
            }
            else
                pcVar7 = " LSC";
            CamOsPrintf("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__, pcVar7);
        }
        switch (eCaliItem)
        {
            case SS_CALI_ITEM_AWB:
                pMVar4 = (MI_U32 *)CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
                *pMVar4 = BIN_BUF_MAX_LEN;
                pData = memcpy(pMVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
                nCtlID = 0x240f;
                break;
            case SS_CALI_ITEM_OBC:
                pMVar4 = (MI_U32 *)CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
                *pMVar4 = BIN_BUF_MAX_LEN;
                pData = memcpy(pMVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
                nCtlID = 0x2410;
                break;
            case SS_CALI_ITEM_SDC:
                pMVar4 = (MI_U32 *)CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
                *pMVar4 = BIN_BUF_MAX_LEN;
                pData = memcpy(pMVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
                nCtlID = 0x2414;
                break;
            case SS_CALI_ITEM_ALSC:
                pMVar4 = (MI_U32 *)CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
                *pMVar4 = BIN_BUF_MAX_LEN;
                pData = memcpy(pMVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
                nCtlID = 0x2415;
                break;
            case SS_CALI_ITEM_LSC:
                pMVar4 = (MI_U32 *)CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
                *pMVar4 = BIN_BUF_MAX_LEN;
                pData = memcpy(pMVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
                nCtlID = 0x2417;
                break;
            default:
                ISPMID_LOG(ISP_LOG_DBG, "[%s:%d] eCaliItem is not support!\n","MI_ISP_ALGO_API_CmdLoadCaliData",3113);
                return -1;
        }
        sVar3 = MS_CAM_IspApiSet(Channel,nCtlID,BIN_BUF_MAX_LEN,pData);
        CamOsMemRelease(pMVar4);
        return sVar3;
    }
    ISPMID_LOG(ISP_LOG_DBG, "[%s] Input calibration data - Checksum error!\n", "MI_ISP_ALGO_API_CmdLoadCaliData");
    return -1;
}
