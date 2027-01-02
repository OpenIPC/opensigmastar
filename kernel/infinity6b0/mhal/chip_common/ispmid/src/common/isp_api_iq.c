#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/drv/pub/mi_isp_3a_datatype.h"
#include "../../inc/isplog.h"
#include "../../../ispalgo/hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "../../pub/mi_isp_general.h"
#include "../../pub/mi_isp_iq.h"
#include "../../pub/libcamera_io.h"
#include "cam_os_wrapper.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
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

unsigned int MI_ISP_API_CRC32(unsigned char *data, unsigned int len);
int MI_ISP_IQ_GetVersionInfo(unsigned int Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
int MI_ISP_IQ_SetVersionInfo(unsigned int Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
int MI_ISP_IQ_GetParaInitStatus(unsigned int Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data);
int MI_ISP_IQ_SetFastMode(unsigned int Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
int MI_ISP_IQ_GetFastMode(unsigned int Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
int MI_ISP_IQ_SetColorToGray(unsigned int Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
int MI_ISP_IQ_GetColorToGray(unsigned int Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
int MI_ISP_IQ_SetContrast(unsigned int Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
int MI_ISP_IQ_GetContrast(unsigned int Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
int MI_ISP_IQ_SetLightness(unsigned int Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
int MI_ISP_IQ_GetLightness(unsigned int Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
int MI_ISP_IQ_SetBrightness(unsigned int Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
int MI_ISP_IQ_GetBrightness(unsigned int Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
int MI_ISP_IQ_SetRGBGamma(unsigned int Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
int MI_ISP_IQ_GetRGBGamma(unsigned int Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
int MI_ISP_IQ_SetYUVGamma(unsigned int Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
int MI_ISP_IQ_GetYUVGamma(unsigned int Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
int MI_ISP_IQ_SetAdaptiveGamma(unsigned int Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
int MI_ISP_IQ_GetAdaptiveGamma(unsigned int Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data);
int MI_ISP_IQ_SetSaturation(unsigned int Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
int MI_ISP_IQ_GetSaturation(unsigned int Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
int MI_ISP_IQ_SetDefog(unsigned int Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
int MI_ISP_IQ_GetDefog(unsigned int Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
int MI_ISP_IQ_SetRGBMatrix(unsigned int Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
int MI_ISP_IQ_GetRGBMatrix(unsigned int Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
int MI_ISP_IQ_SetFalseColor(unsigned int Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
int MI_ISP_IQ_GetFalseColor(unsigned int Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
int MI_ISP_IQ_SetNR3D(unsigned int Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
int MI_ISP_IQ_GetNR3D(unsigned int Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
int MI_ISP_IQ_SetNR3D_P1(unsigned int Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
int MI_ISP_IQ_GetNR3D_P1(unsigned int Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
int MI_ISP_IQ_SetNRDeSpike(unsigned int Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
int MI_ISP_IQ_GetNRDeSpike(unsigned int Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
int MI_ISP_IQ_SetNRLuma(unsigned int Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
int MI_ISP_IQ_GetNRLuma(unsigned int Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
int MI_ISP_IQ_SetNRChroma(unsigned int Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
int MI_ISP_IQ_GetNRChroma(unsigned int Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
int MI_ISP_IQ_SetSharpness(unsigned int Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
int MI_ISP_IQ_GetSharpness(unsigned int Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
int MI_ISP_IQ_SetCrossTalk(unsigned int Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
int MI_ISP_IQ_GetCrossTalk(unsigned int Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
int MI_ISP_IQ_SetOBC(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data);
int MI_ISP_IQ_GetOBC(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data);
int MI_ISP_IQ_SetOBC_P1(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data);
int MI_ISP_IQ_GetOBC_P1(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data);
int MI_ISP_IQ_SetWDR(unsigned int Channel, MI_ISP_IQ_WDR_TYPE_t *data);
int MI_ISP_IQ_GetWDR(unsigned int Channel, MI_ISP_IQ_WDR_TYPE_t *data);
int MI_ISP_IQ_SetWDRCurveAdv(unsigned int Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
int MI_ISP_IQ_GetWDRCurveAdv(unsigned int Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
int MI_ISP_IQ_SetWDRCurveFull(unsigned int Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
int MI_ISP_IQ_GetWDRCurveFull(unsigned int Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data);
int MI_ISP_IQ_SetDynamicDP(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
int MI_ISP_IQ_GetDynamicDP(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
int MI_ISP_IQ_SetDynamicDP_CLUSTER(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
int MI_ISP_IQ_GetDynamicDP_CLUSTER(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data);
int MI_ISP_IQ_SetHSV(unsigned int Channel, MI_ISP_IQ_HSV_TYPE_t *data);
int MI_ISP_IQ_GetHSV(unsigned int Channel, MI_ISP_IQ_HSV_TYPE_t *data);
int MI_ISP_IQ_SetRGBIR(unsigned int Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
int MI_ISP_IQ_GetRGBIR(unsigned int Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
int MI_ISP_IQ_SetFPN(unsigned int Channel, MI_ISP_IQ_FPN_TYPE_t *data);
int MI_ISP_IQ_GetFPN(unsigned int Channel, MI_ISP_IQ_FPN_TYPE_t *data);
int MI_ISP_IQ_SetPFC(unsigned int Channel, MI_ISP_IQ_PFC_TYPE_t *data);
int MI_ISP_IQ_GetPFC(unsigned int Channel, MI_ISP_IQ_PFC_TYPE_t *data);
int MI_ISP_IQ_SetDEMOSAIC(unsigned int Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
int MI_ISP_IQ_GetDEMOSAIC(unsigned int Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
int MI_ISP_IQ_SetR2Y(unsigned int Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
int MI_ISP_IQ_GetR2Y(unsigned int Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
int MI_ISP_IQ_SetCOLORTRANS(unsigned int Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
int MI_ISP_IQ_GetCOLORTRANS(unsigned int Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
int MI_ISP_IQ_SetHDR(unsigned int Channel, MI_ISP_IQ_HDR_TYPE_t *data);
int MI_ISP_IQ_GetHDR(unsigned int Channel, MI_ISP_IQ_HDR_TYPE_t *data);
int MI_ISP_IQ_SetEffect(unsigned int Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
int MI_ISP_IQ_GetEffect(unsigned int Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
int MI_ISP_IQ_SetEnSysMcnrMemory(unsigned int Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
int MI_ISP_IQ_GetEnSysMcnrMemory(unsigned int Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
int MI_ISP_IQ_SetLSC(unsigned int Channel, MI_ISP_IQ_LSC_TYPE_t *data);
int MI_ISP_IQ_GetLSC(unsigned int Channel, MI_ISP_IQ_LSC_TYPE_t *data);
int MI_ISP_IQ_SetLSC_CTRL(unsigned int Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
int MI_ISP_IQ_GetLSC_CTRL(unsigned int Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data);
int MI_ISP_IQ_SetALSC(unsigned int Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
int MI_ISP_IQ_GetALSC(unsigned int Channel, MI_ISP_IQ_ALSC_TYPE_t *data);
int MI_ISP_IQ_SetALSC_CTRL(unsigned int Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
int MI_ISP_IQ_GetALSC_CTRL(unsigned int Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data);
int MI_ISP_IQ_SetNRLuma_Adv(unsigned int Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
int MI_ISP_IQ_GetNRLuma_Adv(unsigned int Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data);
int MI_ISP_IQ_SetNRChroma_Adv(unsigned int Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
int MI_ISP_IQ_GetNRChroma_Adv(unsigned int Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data);
int MI_ISP_IQ_SetNRChroma_Pre(unsigned int Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
int MI_ISP_IQ_GetNRChroma_Pre(unsigned int Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data);
int MI_ISP_IQ_SetPFC_EX(unsigned int Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
int MI_ISP_IQ_GetPFC_EX(unsigned int Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data);
int MI_ISP_IQ_SetHDR_EX(unsigned int Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
int MI_ISP_IQ_GetHDR_EX(unsigned int Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data);
int MI_ISP_IQ_SetSHP_EX(unsigned int Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
int MI_ISP_IQ_GetSHP_EX(unsigned int Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data);
int MI_ISP_IQ_SetNR3D_EX(unsigned int Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
int MI_ISP_IQ_GetNR3D_EX(unsigned int Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data);
int MI_ISP_IQ_SetIQMode(unsigned int Channel, MI_ISP_IQ_PARAM_MODE_e *data);
int MI_ISP_IQ_GetIQMode(unsigned int Channel, MI_ISP_IQ_PARAM_MODE_e *data);
int MI_ISP_IQ_GetIQind(unsigned int Channel, MI_ISP_IQ_INDEX_e *data);
int MI_ISP_IQ_SetAPIBypassMode(unsigned int Channel, MI_ISP_API_BYPASS_TYPE_t *data);
int MI_ISP_IQ_GetAPIBypassMode(unsigned int Channel, MI_ISP_API_BYPASS_TYPE_t *data);
int MI_ISP_IQ_QueryCCMInfo(unsigned int Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data);
int MI_ISP_IQ_SetDUMMY(unsigned int Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
int MI_ISP_IQ_GetDUMMY(unsigned int Channel, MI_ISP_IQ_DUMMY_TYPE_t *data);
int MI_ISP_IQ_SetDUMMY_EX(unsigned int Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
int MI_ISP_IQ_GetDUMMY_EX(unsigned int Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data);
int MI_ISP_IQ_SetTEMP(unsigned int Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
int MI_ISP_IQ_GetTEMP(unsigned int Channel, MI_ISP_IQ_TEMP_TYPE_t *data);
int MI_ISP_IQ_GetTEMP_INFO(unsigned int Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data);
int MI_ISP_AE_GetHistoWghtY(unsigned int Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data);
int MI_ISP_AE_QueryExposureInfo(unsigned int Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data);
int MI_ISP_AE_SetEVComp(unsigned int Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
int MI_ISP_AE_GetEVComp(unsigned int Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
int MI_ISP_AE_SetExpoMode(unsigned int Channel, MI_ISP_AE_MODE_TYPE_e *data);
int MI_ISP_AE_GetExpoMode(unsigned int Channel, MI_ISP_AE_MODE_TYPE_e *data);
int MI_ISP_AE_SetManualExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
int MI_ISP_AE_GetManualExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
int MI_ISP_AE_SetManualShortExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
int MI_ISP_AE_GetManualShortExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
int MI_ISP_AE_SetState(unsigned int Channel, MI_ISP_SM_STATE_TYPE_e *data);
int MI_ISP_AE_GetState(unsigned int Channel, MI_ISP_SM_STATE_TYPE_e *data);
int MI_ISP_AE_SetTarget(unsigned int Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
int MI_ISP_AE_GetTarget(unsigned int Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
int MI_ISP_AE_SetConverge(unsigned int Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
int MI_ISP_AE_GetConverge(unsigned int Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
int MI_ISP_AE_SetExposureLimit(unsigned int Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
int MI_ISP_AE_GetExposureLimit(unsigned int Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
int MI_ISP_AE_SetPlainLongExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
int MI_ISP_AE_GetPlainLongExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
int MI_ISP_AE_SetPlainShortExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
int MI_ISP_AE_GetPlainShortExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
int MI_ISP_AE_SetWinWgtType(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
int MI_ISP_AE_GetWinWgtType(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
int MI_ISP_AE_SetWinWgt(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
int MI_ISP_AE_GetWinWgt(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
int MI_ISP_AE_SetFlicker(unsigned int Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
int MI_ISP_AE_GetFlicker(unsigned int Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
int MI_ISP_AE_SetFlickerEX(unsigned int Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
int MI_ISP_AE_GetFlickerEX(unsigned int Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data);
int MI_ISP_AE_QueryFlickerInfo(unsigned int Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data);
int MI_ISP_AE_SetStrategy(unsigned int Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
int MI_ISP_AE_GetStrategy(unsigned int Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
int MI_ISP_AE_SetStrategyEX(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
int MI_ISP_AE_GetStrategyEX(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data);
int MI_ISP_AE_QueryStrategyEXInfo(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data);
int MI_ISP_AE_SetRGBIRAE(unsigned int Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
int MI_ISP_AE_GetRGBIRAE(unsigned int Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
int MI_ISP_AE_SetHDR(unsigned int Channel, MI_ISP_AE_HDR_TYPE_t *data);
int MI_ISP_AE_GetHDR(unsigned int Channel, MI_ISP_AE_HDR_TYPE_t *data);
int MI_ISP_AE_SetStabilizer(unsigned int Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
int MI_ISP_AE_GetStabilizer(unsigned int Channel, MI_ISP_AE_STABILIZER_TYPE_t *data);
int MI_ISP_AWB_QueryInfo(unsigned int Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data);
int MI_ISP_AWB_SetAttr(unsigned int Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
int MI_ISP_AWB_GetAttr(unsigned int Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
int MI_ISP_AWB_SetAttrEx(unsigned int Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
int MI_ISP_AWB_GetAttrEx(unsigned int Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
int MI_ISP_AWB_SetMultiLSAttr(unsigned int Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
int MI_ISP_AWB_GetMultiLSAttr(unsigned int Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
int MI_ISP_AWB_SetCTWeight(unsigned int Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
int MI_ISP_AWB_GetCTWeight(unsigned int Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
int MI_ISP_AWB_SetCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
int MI_ISP_AWB_GetCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
int MI_ISP_AWB_GetCurCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data);
int MI_ISP_AWB_GetCTStats(unsigned int Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data);
int MI_ISP_AWB_GetHWStats_Cus(unsigned int Channel, MI_ISP_AWB_HW_STATISTICS_t *data);
int MI_ISP_AWB_GetHWStats(unsigned int Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data);
int MI_ISP_AWB_SetCTMwbAttr(unsigned int Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
int MI_ISP_AWB_GetCTMwbAttr(unsigned int Channel, MI_ISP_AWB_CTMWB_PARAM_t *data);
int MI_ISP_ALGO_SET_ALL(int Channel, short unsigned int ApiId, unsigned int ApiLen, unsigned char *pApiBuf);
int MI_ISP_ALGO_GET_ALL(int Channel, short unsigned int ApiId, unsigned int *ApiLen, unsigned char *pApiBuf);
int call_MI_ISP_AE_SetEVComp(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetExpoMode(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetManualExpo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetManualShortExpo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetState(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetTarget(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetConverge(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetExposureLimit(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetPlainLongExpoTable(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetPlainShortExpoTable(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetWinWgt(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetFlicker(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetFlickerEX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetRGBIRAE(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetAEHDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetStrategy(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetStrategyEX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AE_SetStabilizer(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AWB_SetAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AWB_SetAttrEx(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AWB_SetMultiLSAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AWB_SetCTCaliAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_AWB_SetCTMwbAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetFPN(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDynamicDP(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDynamicDP_CLUSTER(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetCrossTalk(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetFalseColor(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetOBC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetOBC_P1(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRDeSpike(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRLuma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRChroma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNR3D(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNR3D_P1(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetRGBMatrix(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetHSV(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetRGBGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetAdaptiveGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetBrightness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetLightness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetContrast(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetColorToGray(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetSharpness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetSaturation(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetPFC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetYUVGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetWDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetWDRCurveAdv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetWDRCurveFull(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetHDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetCOLORTRANS(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetRGBIR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetLSC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetLSC_CTRL(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetALSC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetALSC_CTRL(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDefog(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDeMosaic(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetR2Y(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRLuma_Adv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRChroma_Adv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNRChroma_Pre(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetPFC_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetHDR_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetSHP_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetNR3D_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDUMMY(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetDUMMY_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetTEMP(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
int call_MI_ISP_IQ_SetVersionInfo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num);
inline void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param);
int MI_ISP_API_EXCUTE_CMD(unsigned int Channel, unsigned int cmd_type, unsigned char *param_buf);
int MI_ISP_ALGO_API_CmdLoadBinFile(unsigned int Channel, unsigned char *bindata_buf, unsigned int user_key);
int MI_ISP_API_Reset(unsigned int Channel, short unsigned int APIID);
int MI_ISP_ALGO_API_DisableAllApi(unsigned int Channel);
int MI_ISP_ALGO_API_CmdLoadCaliData(unsigned int Channel, unsigned char *bindata_buf, unsigned int BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem);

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

extern IspMidHandle_t g_tIspMidHandler;

unsigned int MI_ISP_API_CRC32(unsigned char *data, unsigned int len)
{
    MI_U32 i;
    MI_U32 crc = 0xFFFFFFFF;

    for (i = 0; i < len; i++)
    {
        crc -= data[i];
    }

    return ~crc;
}

int MI_ISP_IQ_GetVersionInfo(unsigned int Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

int MI_ISP_IQ_SetVersionInfo(unsigned int Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_SETAPI(0x1001, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

int MI_ISP_IQ_GetParaInitStatus(unsigned int Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data)
{
    s32 sVar1;

    sVar1 = MS_CAM_IspApiGet(Channel,0x1002,4,data);
    return sVar1;
}

int MI_ISP_IQ_SetFastMode(unsigned int Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = (data->stParaAPI).bFastMode;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1003,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetFastMode(unsigned int Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_GETAPI(0x1003, MI_ISP_IQ_FAST_MODE_TYPE_t);
}

int MI_ISP_IQ_SetColorToGray(unsigned int Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1004,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetColorToGray(unsigned int Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_GETAPI(0x1004, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
}

int MI_ISP_IQ_SetContrast(unsigned int Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x50);
    *p0 = 0x4c;
    pData = memcpy(p0 + 1,data,0x4c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1005,0x4c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetContrast(unsigned int Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_GETAPI(0x1005, MI_ISP_IQ_CONTRAST_TYPE_t);
}

int MI_ISP_IQ_SetLightness(unsigned int Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x50);
    *p0 = 0x4c;
    pData = memcpy(p0 + 1,data,0x4c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1007,0x4c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetLightness(unsigned int Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1007, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

int MI_ISP_IQ_SetBrightness(unsigned int Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x50);
    *p0 = 0x4c;
    pData = memcpy(p0 + 1,data,0x4c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1006,0x4c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetBrightness(unsigned int Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_GETAPI(0x1006, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

int MI_ISP_IQ_SetRGBGamma(unsigned int Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x660c);
    *p0 = 0x6608;
    pData = memcpy(p0 + 1,data,0x6608);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1008,0x6608,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetRGBGamma(unsigned int Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1008, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

int MI_ISP_IQ_SetYUVGamma(unsigned int Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x440c);
    *p0 = 0x4408;
    pData = memcpy(p0 + 1,data,0x4408);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1009,0x4408,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetYUVGamma(unsigned int Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1009, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

int MI_ISP_IQ_SetAdaptiveGamma(unsigned int Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x408);
    *p0 = 0x404;
    pData = memcpy(p0 + 1,data,0x404);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1036,0x404,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetAdaptiveGamma(unsigned int Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_GETAPI(0x1036, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

int MI_ISP_IQ_SetSaturation(unsigned int Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x1a4);
    *p0 = 0x1a0;
    pData = memcpy(p0 + 1,data,0x1a0);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100a,0x1a0,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetSaturation(unsigned int Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_GETAPI(0x100a, MI_ISP_IQ_SATURATION_TYPE_t);
}

int MI_ISP_IQ_SetDefog(unsigned int Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_DEFOG_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    MI_ISP_OP_TYPE_e *pMVar3;

    p0 = CamOsMemCalloc(1,0x20);
    *p0 = 0x1c;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->enOpType;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_DEFOG_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_DEFOG_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100b,0x1c,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetDefog(unsigned int Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_GETAPI(0x100b, MI_ISP_IQ_DEFOG_TYPE_t);
}

int MI_ISP_IQ_SetRGBMatrix(unsigned int Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x1ec);
    *p0 = 0x1e8;
    pData = memcpy(p0 + 1,data,0x1e8);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100c,0x1e8,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetRGBMatrix(unsigned int Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_GETAPI(0x100c, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

int MI_ISP_IQ_SetFalseColor(unsigned int Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x84);
    *p0 = 0x80;
    pData = memcpy(p0 + 1,data,0x80);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100d,0x80,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetFalseColor(unsigned int Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_GETAPI(0x100d, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

int MI_ISP_IQ_SetNR3D(unsigned int Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x6f4);
    *p0 = 0x6f0;
    pData = memcpy(p0 + 1,data,0x6f0);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100e,0x6f0,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNR3D(unsigned int Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_GETAPI(0x100e, MI_ISP_IQ_NR3D_TYPE_t);
}

int MI_ISP_IQ_SetNR3D_P1(unsigned int Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1025,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNR3D_P1(unsigned int Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_GETAPI(0x1025, MI_ISP_IQ_NR3D_P1_TYPE_t);
}

int MI_ISP_IQ_SetNRDeSpike(unsigned int Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x250);
    *p0 = 0x24c;
    pData = memcpy(p0 + 1,data,0x24c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x100f,0x24c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRDeSpike(unsigned int Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_GETAPI(0x100f, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

int MI_ISP_IQ_SetNRLuma(unsigned int Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x74);
    *p0 = 0x70;
    pData = memcpy(p0 + 1,data,0x70);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1010,0x70,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRLuma(unsigned int Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_GETAPI(0x1010, MI_ISP_IQ_NRLUMA_TYPE_t);
}

int MI_ISP_IQ_SetNRChroma(unsigned int Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x11c);
    *p0 = 0x118;
    pData = memcpy(p0 + 1,data,0x118);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1011,0x118,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRChroma(unsigned int Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_GETAPI(0x1011, MI_ISP_IQ_NRChroma_TYPE_t);
}

int MI_ISP_IQ_SetSharpness(unsigned int Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x4f8);
    *p0 = 0x4f4;
    pData = memcpy(p0 + 1,data,0x4f4);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1012,0x4f4,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetSharpness(unsigned int Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_GETAPI(0x1012, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

int MI_ISP_IQ_SetCrossTalk(unsigned int Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x160);
    *p0 = 0x15c;
    pData = memcpy(p0 + 1,data,0x15c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1013,0x15c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetCrossTalk(unsigned int Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_GETAPI(0x1013, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

int MI_ISP_IQ_SetOBC(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x94);
    *p0 = 0x90;
    pData = memcpy(p0 + 1,data,0x90);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1014,0x90,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetOBC(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1014, MI_ISP_IQ_OBC_TYPE_t);
}

int MI_ISP_IQ_SetOBC_P1(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x94);
    *p0 = 0x90;
    pData = memcpy(p0 + 1,data,0x90);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1015,0x90,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetOBC_P1(unsigned int Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_GETAPI(0x1015, MI_ISP_IQ_OBC_TYPE_t);
}

int MI_ISP_IQ_SetWDR(unsigned int Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x380);
    *p0 = 0x37c;
    pData = memcpy(p0 + 1,data,0x37c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1016,0x37c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetWDR(unsigned int Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_GETAPI(0x1016, MI_ISP_IQ_WDR_TYPE_t);
}

int MI_ISP_IQ_SetWDRCurveAdv(unsigned int Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x74);
    *p0 = 0x70;
    pData = memcpy(p0 + 1,data,0x70);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1026,0x70,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetWDRCurveAdv(unsigned int Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_GETAPI(0x1026, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

int MI_ISP_IQ_SetWDRCurveFull(unsigned int Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x220c);
    *p0 = 0x2208;
    pData = memcpy(p0 + 1,data,0x2208);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1035,0x2208,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetWDRCurveFull(unsigned int Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_GETAPI(0x1035, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

int MI_ISP_IQ_SetDynamicDP(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x2f8);
    *p0 = 0x2f4;
    pData = memcpy(p0 + 1,data,0x2f4);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1017,0x2f4,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetDynamicDP(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_GETAPI(0x1017, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

int MI_ISP_IQ_SetDynamicDP_CLUSTER(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x490);
    *p0 = 0x48c;
    pData = memcpy(p0 + 1,data,0x48c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x102b,0x48c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetDynamicDP_CLUSTER(unsigned int Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_GETAPI(0x102b, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

int MI_ISP_IQ_SetHSV(unsigned int Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0xcf0);
    *p0 = 0xcec;
    pData = memcpy(p0 + 1,data,0xcec);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1018,0xcec,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetHSV(unsigned int Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_GETAPI(0x1018, MI_ISP_IQ_HSV_TYPE_t);
}

int MI_ISP_IQ_SetRGBIR(unsigned int Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x2f8);
    *p0 = 0x2f4;
    pData = memcpy(p0 + 1,data,0x2f4);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1019,0x2f4,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetRGBIR(unsigned int Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_GETAPI(0x1019, MI_ISP_IQ_RGBIR_TYPE_t);
}

int MI_ISP_IQ_SetFPN(unsigned int Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x101a,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetFPN(unsigned int Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_GETAPI(0x101a, MI_ISP_IQ_FPN_TYPE_t);
}

int MI_ISP_IQ_SetPFC(unsigned int Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x194);
    *p0 = 400;
    pData = memcpy(p0 + 1,data,400);
    iVar1 = MS_CAM_IspApiSet(Channel,0x101b,400,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetPFC(unsigned int Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_GETAPI(0x101b, MI_ISP_IQ_PFC_TYPE_t);
}

int MI_ISP_IQ_SetDEMOSAIC(unsigned int Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_SETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

int MI_ISP_IQ_GetDEMOSAIC(unsigned int Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_GETAPI(0x101c, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

int MI_ISP_IQ_SetR2Y(unsigned int Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_R2Y_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    R2Y_MANUAL_ATTR_t *pRVar3;

    p0 = CamOsMemCalloc(1,0x1c);
    *p0 = 0x18;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pRVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_R2Y_TYPE_t *)pRVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_R2Y_TYPE_t *)pRVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1027,0x18,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetR2Y(unsigned int Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_GETAPI(0x1027, MI_ISP_IQ_R2Y_TYPE_t);
}

int MI_ISP_IQ_SetCOLORTRANS(unsigned int Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_COLORTRANS_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    COLORTRANS_MANUAL_ATTR_t *pCVar3;

    p0 = CamOsMemCalloc(1,0x20);
    *p0 = 0x1c;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pCVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_COLORTRANS_TYPE_t *)pCVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_COLORTRANS_TYPE_t *)pCVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x101d,0x1c,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetCOLORTRANS(unsigned int Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_GETAPI(0x101d, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

int MI_ISP_IQ_SetHDR(unsigned int Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x3c4);
    *p0 = 0x3c0;
    pData = memcpy(p0 + 1,data,0x3c0);
    iVar1 = MS_CAM_IspApiSet(Channel,0x101e,0x3c0,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetHDR(unsigned int Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_GETAPI(0x101e, MI_ISP_IQ_HDR_TYPE_t);
}

int MI_ISP_IQ_SetEffect(unsigned int Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x101f,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetEffect(unsigned int Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_GETAPI(0x101f, MI_ISP_IQ_EFFECT_TYPE_t);
}

int MI_ISP_IQ_SetEnSysMcnrMemory(unsigned int Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1020,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetEnSysMcnrMemory(unsigned int Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_GETAPI(0x1020, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
}

int MI_ISP_IQ_SetLSC(unsigned int Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x250);
    *p0 = 0x24c;
    pData = memcpy(p0 + 1,data,0x24c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1021,0x24c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetLSC(unsigned int Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_GETAPI(0x1021, MI_ISP_IQ_LSC_TYPE_t);
}

int MI_ISP_IQ_SetLSC_CTRL(unsigned int Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x98);
    *p0 = 0x94;
    pData = memcpy(p0 + 1,data,0x94);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1029,0x94,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetLSC_CTRL(unsigned int Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x1029, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

int MI_ISP_IQ_SetALSC(unsigned int Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x2094);
    *p0 = 0x2090;
    pData = memcpy(p0 + 1,data,0x2090);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1028,0x2090,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetALSC(unsigned int Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_GETAPI(0x1028, MI_ISP_IQ_ALSC_TYPE_t);
}

int MI_ISP_IQ_SetALSC_CTRL(unsigned int Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x98);
    *p0 = 0x94;
    pData = memcpy(p0 + 1,data,0x94);
    iVar1 = MS_CAM_IspApiSet(Channel,0x102a,0x94,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetALSC_CTRL(unsigned int Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_GETAPI(0x102a, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

int MI_ISP_IQ_SetNRLuma_Adv(unsigned int Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x5a0);
    *p0 = 0x59c;
    pData = memcpy(p0 + 1,data,0x59c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x102d,0x59c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRLuma_Adv(unsigned int Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102d, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

int MI_ISP_IQ_SetNRChroma_Adv(unsigned int Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x20c);
    *p0 = 0x208;
    pData = memcpy(p0 + 1,data,0x208);
    iVar1 = MS_CAM_IspApiSet(Channel,0x102e,0x208,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRChroma_Adv(unsigned int Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_GETAPI(0x102e, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

int MI_ISP_IQ_SetNRChroma_Pre(unsigned int Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->bEnable;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1037,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNRChroma_Pre(unsigned int Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_GETAPI(0x1037, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
}

int MI_ISP_IQ_SetPFC_EX(unsigned int Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_PFC_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    PFC_EX_MANUAL_ATTR_t *pPVar3;

    p0 = CamOsMemCalloc(1,0x24);
    *p0 = 0x20;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pPVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_PFC_EX_TYPE_t *)pPVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_PFC_EX_TYPE_t *)pPVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x102f,0x20,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetPFC_EX(unsigned int Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_GETAPI(0x102f, MI_ISP_IQ_PFC_EX_TYPE_t);
}

int MI_ISP_IQ_SetHDR_EX(unsigned int Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_HDR_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    HDR_EX_MANUAL_ATTR_t *pHVar3;

    p0 = CamOsMemCalloc(1,0x1c);
    *p0 = 0x18;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pHVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_HDR_EX_TYPE_t *)pHVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_HDR_EX_TYPE_t *)pHVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1030,0x18,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetHDR_EX(unsigned int Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1030, MI_ISP_IQ_HDR_EX_TYPE_t);
}

int MI_ISP_IQ_SetSHP_EX(unsigned int Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    SHARPNESS_EX_MANUAL_ATTR_t *pSVar3;

    p0 = CamOsMemCalloc(1,0x34);
    *p0 = 0x30;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pSVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pSVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pSVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1031,0x30,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetSHP_EX(unsigned int Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_GETAPI(0x1031, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

int MI_ISP_IQ_SetNR3D_EX(unsigned int Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_IQ_NR3D_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    NR3D_EX_MANUAL_ATTR_t *pNVar3;

    p0 = CamOsMemCalloc(1,0x20);
    *p0 = 0x1c;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pNVar3 = &pMVar2->stManual;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_IQ_NR3D_EX_TYPE_t *)pNVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_IQ_NR3D_EX_TYPE_t *)pNVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1032,0x1c,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetNR3D_EX(unsigned int Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_GETAPI(0x1032, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

int MI_ISP_IQ_SetIQMode(unsigned int Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = *data;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1022,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetIQMode(unsigned int Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_GETAPI(0x1022, MI_ISP_IQ_PARAM_MODE_e);
}

int MI_ISP_IQ_GetIQind(unsigned int Channel, MI_ISP_IQ_INDEX_e *data)
{
    MI_GETAPI(0x2802, MI_ISP_IQ_INDEX_e);
}

int MI_ISP_IQ_SetAPIBypassMode(unsigned int Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_SETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

int MI_ISP_IQ_GetAPIBypassMode(unsigned int Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_GETAPI(0x2803, MI_ISP_API_BYPASS_TYPE_t);
}

int MI_ISP_IQ_QueryCCMInfo(unsigned int Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data)
{
    MI_GETAPI(0x102c, MI_ISP_IQ_CCM_INFO_TYPE_t);
}

int MI_ISP_IQ_SetDUMMY(unsigned int Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x6650);
    *p0 = 0x664c;
    pData = memcpy(p0 + 1,data,0x664c);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1033,0x664c,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetDUMMY(unsigned int Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_GETAPI(0x1033, MI_ISP_IQ_DUMMY_TYPE_t);
}

int MI_ISP_IQ_SetDUMMY_EX(unsigned int Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x60c);
    *p0 = 0x608;
    pData = memcpy(p0 + 1,data,0x608);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1034,0x608,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetDUMMY_EX(unsigned int Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1034, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

int MI_ISP_IQ_SetTEMP(unsigned int Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x10c);
    *p0 = 0x108;
    pData = memcpy(p0 + 1,data,0x108);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1038,0x108,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_IQ_GetTEMP(unsigned int Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_GETAPI(0x1038, MI_ISP_IQ_TEMP_TYPE_t);
}

int MI_ISP_IQ_GetTEMP_INFO(unsigned int Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1039, MI_ISP_IQ_TEMP_INFO_TYPE_t);
}

int MI_ISP_AE_GetHistoWghtY(unsigned int Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data)
{
    MI_GETAPI(0x1401, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
}

int MI_ISP_AE_QueryExposureInfo(unsigned int Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1402, MI_ISP_AE_EXPO_INFO_TYPE_t);
}

int MI_ISP_AE_SetEVComp(unsigned int Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_SETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

int MI_ISP_AE_GetEVComp(unsigned int Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_GETAPI(0x1403, MI_ISP_AE_EV_COMP_TYPE_t);
}

int MI_ISP_AE_SetExpoMode(unsigned int Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = *data;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1404,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetExpoMode(unsigned int Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_GETAPI(0x1404, MI_ISP_AE_MODE_TYPE_e);
}

int MI_ISP_AE_SetManualExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AE_EXPO_VALUE_TYPE_t *pMVar2;
    MI_U32 *pMVar4;
    MI_U32 *pMVar3;

    p0 = CamOsMemCalloc(1,0x14);
    *p0 = 0x10;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->u32SensorGain;
        *pMVar4 = pMVar2->u32FNx10;
        pMVar2 = (MI_ISP_AE_EXPO_VALUE_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AE_EXPO_VALUE_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1405,0x10,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetManualExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1405, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

int MI_ISP_AE_SetManualShortExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AE_EXPO_VALUE_TYPE_t *pMVar2;
    MI_U32 *pMVar4;
    MI_U32 *pMVar3;

    p0 = CamOsMemCalloc(1,0x14);
    *p0 = 0x10;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->u32SensorGain;
        *pMVar4 = pMVar2->u32FNx10;
        pMVar2 = (MI_ISP_AE_EXPO_VALUE_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AE_EXPO_VALUE_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1412,0x10,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetManualShortExpo(unsigned int Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_GETAPI(0x1412, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

int MI_ISP_AE_SetState(unsigned int Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = *data;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1406,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetState(unsigned int Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_GETAPI(0x1406, MI_ISP_SM_STATE_TYPE_e);
}

int MI_ISP_AE_SetTarget(unsigned int Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x88);
    *p0 = 0x84;
    pData = memcpy(p0 + 1,data,0x84);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1407,0x84,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetTarget(unsigned int Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_GETAPI(0x1407, MI_ISP_AE_INTP_LUT_TYPE_t);
}

int MI_ISP_AE_SetConverge(unsigned int Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AE_CONV_CONDITON_TYPE_t *pMVar2;
    MI_U32 *pMVar4;
    MI_U32 *pMVar3;

    p0 = CamOsMemCalloc(1,0x2c);
    *p0 = 0x28;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &(pMVar2->stConvThrd).u32OutThd;
        *pMVar4 = (pMVar2->stConvThrd).u32InThd;
        pMVar2 = (MI_ISP_AE_CONV_CONDITON_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AE_CONV_CONDITON_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1408,0x28,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetConverge(unsigned int Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_GETAPI(0x1408, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

int MI_ISP_AE_SetExposureLimit(unsigned int Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AE_EXPO_LIMIT_TYPE_t *pMVar2;
    MI_U32 *pMVar4;
    MI_U32 *pMVar3;

    p0 = CamOsMemCalloc(1,0x24);
    *p0 = 0x20;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->u32MaxShutterUS;
        *pMVar4 = pMVar2->u32MinShutterUS;
        pMVar2 = (MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1409,0x20,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetExposureLimit(unsigned int Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_GETAPI(0x1409, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

int MI_ISP_AE_SetPlainLongExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x108);
    *p0 = 0x104;
    pData = memcpy(p0 + 1,data,0x104);
    iVar1 = MS_CAM_IspApiSet(Channel,0x140a,0x104,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetPlainLongExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140a, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

int MI_ISP_AE_SetPlainShortExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x108);
    *p0 = 0x104;
    pData = memcpy(p0 + 1,data,0x104);
    iVar1 = MS_CAM_IspApiSet(Channel,0x140b,0x104,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetPlainShortExpoTable(unsigned int Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_GETAPI(0x140b, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

int MI_ISP_AE_SetWinWgtType(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = *data;
    iVar1 = MS_CAM_IspApiSet(Channel,0x140c,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetWinWgtType(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_GETAPI(0x140c, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
}

int MI_ISP_AE_SetWinWgt(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0xc08);
    *p0 = 0xc04;
    pData = memcpy(p0 + 1,data,0xc04);
    iVar1 = MS_CAM_IspApiSet(Channel,0x140d,0xc04,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetWinWgt(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x140d, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

int MI_ISP_AE_SetFlicker(unsigned int Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = *data;
    iVar1 = MS_CAM_IspApiSet(Channel,0x140e,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetFlicker(unsigned int Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_GETAPI(0x140e, MI_ISP_AE_FLICKER_TYPE_e);
}

int MI_ISP_AE_SetFlickerEX(unsigned int Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AE_FLICKER_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    MI_ISP_OP_TYPE_e *pMVar3;

    p0 = CamOsMemCalloc(1,0x14);
    *p0 = 0x10;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->enOpType;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_AE_FLICKER_EX_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AE_FLICKER_EX_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1413,0x10,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetFlickerEX(unsigned int Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_GETAPI(0x1413, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

int MI_ISP_AE_QueryFlickerInfo(unsigned int Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1414, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t);
}

int MI_ISP_AE_SetStrategy(unsigned int Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,300);
    *p0 = 0x128;
    pData = memcpy(p0 + 1,data,0x128);
    iVar1 = MS_CAM_IspApiSet(Channel,0x140f,0x128,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetStrategy(unsigned int Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_GETAPI(0x140f, MI_ISP_AE_STRATEGY_TYPE_t);
}

int MI_ISP_AE_SetStrategyEX(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x298);
    *p0 = 0x294;
    pData = memcpy(p0 + 1,data,0x294);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1416,0x294,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetStrategyEX(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_GETAPI(0x1416, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

int MI_ISP_AE_QueryStrategyEXInfo(unsigned int Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1417, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t);
}

int MI_ISP_AE_SetRGBIRAE(unsigned int Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_SETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

int MI_ISP_AE_GetRGBIRAE(unsigned int Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_GETAPI(0x1410, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

int MI_ISP_AE_SetHDR(unsigned int Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x88);
    *p0 = 0x84;
    pData = memcpy(p0 + 1,data,0x84);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1411,0x84,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AE_GetHDR(unsigned int Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_GETAPI(0x1411, MI_ISP_AE_HDR_TYPE_t);
}

int MI_ISP_AE_SetStabilizer(unsigned int Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_SETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

int MI_ISP_AE_GetStabilizer(unsigned int Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_GETAPI(0x1415, MI_ISP_AE_STABILIZER_TYPE_t);
}

int MI_ISP_AWB_QueryInfo(unsigned int Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data)
{
    MI_GETAPI(0x1801, MI_ISP_AWB_QUERY_INFO_TYPE_t);
}

int MI_ISP_AWB_SetAttr(unsigned int Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x5bc);
    *p0 = 0x5b8;
    pData = memcpy(p0 + 1,data,0x5b8);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1802,0x5b8,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AWB_GetAttr(unsigned int Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_GETAPI(0x1802, MI_ISP_AWB_ATTR_TYPE_t);
}

int MI_ISP_AWB_SetAttrEx(unsigned int Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AWB_ATTR_EX_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t *pAVar3;

    p0 = CamOsMemCalloc(1,0x38);
    *p0 = 0x34;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pAVar3 = pMVar2->stLightInfo;
        *pMVar4 = pMVar2->bExtraLightEn;
        pMVar2 = (MI_ISP_AWB_ATTR_EX_TYPE_t *)pAVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AWB_ATTR_EX_TYPE_t *)pAVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1803,0x34,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AWB_GetAttrEx(unsigned int Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_GETAPI(0x1803, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

int MI_ISP_AWB_SetMultiLSAttr(unsigned int Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    u32 *p0;
    int iVar1;
    MI_ISP_AWB_MULTILS_LS_TYPE_t *pMVar2;
    MI_ISP_BOOL_e *pMVar4;
    MI_U8 *pMVar3;

    p0 = CamOsMemCalloc(1,0x30);
    *p0 = 0x2c;
    pMVar2 = data;
    pMVar4 = p0 + 1;
    do
    {
        pMVar3 = &pMVar2->u8Sensitive;
        *pMVar4 = pMVar2->bEnable;
        pMVar2 = (MI_ISP_AWB_MULTILS_LS_TYPE_t *)pMVar3;
        pMVar4 = pMVar4 + 1;
    } while ((MI_ISP_AWB_MULTILS_LS_TYPE_t *)pMVar3 != data + 1);
    iVar1 = MS_CAM_IspApiSet(Channel,0x1804,0x2c,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AWB_GetMultiLSAttr(unsigned int Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_GETAPI(0x1804, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

int MI_ISP_AWB_SetCTWeight(unsigned int Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_SETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

int MI_ISP_AWB_GetCTWeight(unsigned int Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_GETAPI(0x1805, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
}

int MI_ISP_AWB_SetCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    u32 *p0;
    void *pData;
    int iVar1;

    p0 = CamOsMemCalloc(1,0x58);
    *p0 = 0x54;
    pData = memcpy(p0 + 1,data,0x54);
    iVar1 = MS_CAM_IspApiSet(Channel,0x2c03,0x54,pData);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AWB_GetCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c03, MI_ISP_AWB_CT_CALI_TYPE_t);
}

int MI_ISP_AWB_GetCurCTCaliAttr(unsigned int Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data)
{
    MI_GETAPI(0x2c06, MI_ISP_AWB_CUR_CT_CALI_TYPE_t);
}

int MI_ISP_AWB_GetCTStats(unsigned int Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data)
{
    MI_GETAPI(0x2c04, MI_ISP_AWB_CT_STATISTICS_TYPE_t);
}

int MI_ISP_AWB_GetHWStats_Cus(unsigned int Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_GETAPI(0x2e07, MI_ISP_AWB_HW_STATISTICS_t);
}

int MI_ISP_AWB_GetHWStats(unsigned int Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data)
{
    MI_ISP_AWB_HW_STATISTICS_t *data_00;
    MI_S32 MVar1;

    data_00 = (MI_ISP_AWB_HW_STATISTICS_t *)CamOsMemCalloc(0x8708,1);
    MVar1 = MI_ISP_AWB_GetHWStats_Cus(Channel,data_00);
    memcpy(data,data_00->nAvg,0x8700);
    CamOsMemRelease(data_00);
    return MVar1;
}

int MI_ISP_AWB_SetCTMwbAttr(unsigned int Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    u32 *p0;
    int iVar1;

    p0 = CamOsMemCalloc(1,8);
    *p0 = 4;
    p0[1] = data->u32CT;
    iVar1 = MS_CAM_IspApiSet(Channel,0x1806,4,p0 + 1);
    CamOsMemRelease(p0);
    return iVar1;
}

int MI_ISP_AWB_GetCTMwbAttr(unsigned int Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_GETAPI(0x1806, MI_ISP_AWB_CTMWB_PARAM_t);
}

int MI_ISP_ALGO_SET_ALL(int Channel, short unsigned int ApiId, unsigned int ApiLen, unsigned char *pApiBuf)
{
    u32 uVar1;
    int iVar2;
    MI_ISP_CALI_ITEM_e eCaliItem;

    if (ApiId == 0x102d)
    {
        if (ApiLen == 0x59c)
        {
            iVar2 = MI_ISP_IQ_SetNRLuma_Adv(Channel,(MI_ISP_IQ_NRLuma_Adv_TYPE_t *)pApiBuf);
            return iVar2;
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x102d);
        }
    }
    else if (ApiId < 0x102e)
    {
        if (ApiId == 0x1015)
        {
            if (ApiLen == 0x90)
            {
                iVar2 = MI_ISP_IQ_SetOBC_P1(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1015);
            }
        }
        else if (ApiId < 0x1016)
        {
            if (ApiId == 0x100b)
            {
                if (ApiLen == 0x1c)
                {
                    iVar2 = MI_ISP_IQ_SetDefog(Channel,(MI_ISP_IQ_DEFOG_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100b);
                }
            }
            else if (ApiId < 0x100c)
            {
                if (ApiId == 0x1006)
                {
                    if (ApiLen == 0x4c)
                    {
                        iVar2 = MI_ISP_IQ_SetBrightness(Channel,(MI_ISP_IQ_BRIGHTNESS_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1006);
                    }
                }
                else if (ApiId < 0x1007)
                {
                    if (ApiId == 0x1003)
                    {
                        if (ApiLen == 4)
                        {
                            iVar2 = MI_ISP_IQ_SetFastMode(Channel,(MI_ISP_IQ_FAST_MODE_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1f) < 0)
                        {
                            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1003);
                        }
                    }
                    else if (ApiId < 0x1004)
                    {
                        if (ApiId == 0x1001)
                        {
                            if (ApiLen == 0xc)
                            {
                                iVar2 = MI_ISP_IQ_SetVersionInfo(Channel,(MI_ISP_IQ_VERSION_INFO_TYPE_t *)pApiBuf);
                                return iVar2;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1f) < 0)
                            {
                                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1001);
                            }
                        }
                    }
                    else if (ApiId == 0x1004)
                    {
                        if (ApiLen == 4)
                        {
                            iVar2 = MI_ISP_IQ_SetColorToGray(Channel,(MI_ISP_IQ_COLORTOGRAY_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1f) < 0)
                        {
                            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1004);
                        }
                    }
                    else if (ApiId == 0x1005)
                    {
                        if (ApiLen == 0x4c)
                        {
                            iVar2 = MI_ISP_IQ_SetContrast(Channel,(MI_ISP_IQ_CONTRAST_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1f) < 0)
                        {
                            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1005);
                        }
                    }
                }
                else if (ApiId == 0x1008)
                {
                    if (ApiLen == 0x6608)
                    {
                        iVar2 = MI_ISP_IQ_SetRGBGamma(Channel,(MI_ISP_IQ_RGBGAMMA_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1008);
                    }
                }
                else if (ApiId < 0x1008)
                {
                    if (ApiLen == 0x4c)
                    {
                        iVar2 = MI_ISP_IQ_SetLightness(Channel,(MI_ISP_IQ_LIGHTNESS_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1007);
                    }
                }
                else if (ApiId == 0x1009)
                {
                    if (ApiLen == 0x4408)
                    {
                        iVar2 = MI_ISP_IQ_SetYUVGamma(Channel,(MI_ISP_IQ_YUVGAMMA_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1009);
                    }
                }
                else if (ApiId == 0x100a)
                {
                    if (ApiLen == 0x1a0)
                    {
                        iVar2 = MI_ISP_IQ_SetSaturation(Channel,(MI_ISP_IQ_SATURATION_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100a);
                    }
                }
            }
            else if (ApiId == 0x1010)
            {
                if (ApiLen == 0x70)
                {
                    iVar2 = MI_ISP_IQ_SetNRLuma(Channel,(MI_ISP_IQ_NRLUMA_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1010);
                }
            }
            else if (ApiId < 0x1011)
            {
                if (ApiId == 0x100d)
                {
                    if (ApiLen == 0x80)
                    {
                        iVar2 = MI_ISP_IQ_SetFalseColor(Channel,(MI_ISP_IQ_FALSECOLOR_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100d);
                    }
                }
                else if (ApiId < 0x100d)
                {
                    if (ApiLen == 0x1e8)
                    {
                        iVar2 = MI_ISP_IQ_SetRGBMatrix(Channel,(MI_ISP_IQ_RGBMATRIX_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100c);
                    }
                }
                else if (ApiId == 0x100e)
                {
                    if (ApiLen == 0x6f0)
                    {
                        iVar2 = MI_ISP_IQ_SetNR3D(Channel,(MI_ISP_IQ_NR3D_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100e);
                    }
                }
                else if (ApiId == 0x100f)
                {
                    if (ApiLen == 0x24c)
                    {
                        iVar2 = MI_ISP_IQ_SetNRDeSpike(Channel,(MI_ISP_IQ_NRDESPIKE_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x100f);
                    }
                }
            }
            else if (ApiId == 0x1012)
            {
                if (ApiLen == 0x4f4)
                {
                    iVar2 = MI_ISP_IQ_SetSharpness(Channel,(MI_ISP_IQ_SHARPNESS_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1012);
                }
            }
            else if (ApiId < 0x1012)
            {
                if (ApiLen == 0x118)
                {
                    iVar2 = MI_ISP_IQ_SetNRChroma(Channel,(MI_ISP_IQ_NRChroma_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1011);
                }
            }
            else if (ApiId == 0x1013)
            {
                if (ApiLen == 0x15c)
                {
                    iVar2 = MI_ISP_IQ_SetCrossTalk(Channel,(MI_ISP_IQ_CROSSTALK_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1013);
                }
            }
            else if (ApiId == 0x1014)
            {
                if (ApiLen == 0x90)
                {
                    iVar2 = MI_ISP_IQ_SetOBC(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1014);
                }
            }
        }
        else if (ApiId == 0x101f)
        {
            if (ApiLen == 4)
            {
                iVar2 = MI_ISP_IQ_SetEffect(Channel,(MI_ISP_IQ_EFFECT_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101f);
            }
        }
        else if (ApiId < 0x1020)
        {
            if (ApiId == 0x101a)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_IQ_SetFPN(Channel,(MI_ISP_IQ_FPN_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101a);
                }
            }
            else if (ApiId < 0x101b)
            {
                if (ApiId == 0x1017)
                {
                    if (ApiLen == 0x2f4)
                    {
                        iVar2 = MI_ISP_IQ_SetDynamicDP(Channel,(MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1017);
                    }
                }
                else if (ApiId < 0x1017)
                {
                    if (ApiLen == 0x37c)
                    {
                        iVar2 = MI_ISP_IQ_SetWDR(Channel,(MI_ISP_IQ_WDR_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1016);
                    }
                }
                else if (ApiId == 0x1018)
                {
                    if (ApiLen == 0xcec)
                    {
                        iVar2 = MI_ISP_IQ_SetHSV(Channel,(MI_ISP_IQ_HSV_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1018);
                    }
                }
                else if (ApiId == 0x1019)
                {
                    if (ApiLen == 0x2f4)
                    {
                        iVar2 = MI_ISP_IQ_SetRGBIR(Channel,(MI_ISP_IQ_RGBIR_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1019);
                    }
                }
            }
            else if (ApiId == 0x101c)
            {
                if (ApiLen == 8)
                {
                    iVar2 = MI_ISP_IQ_SetDEMOSAIC(Channel,(MI_ISP_IQ_DEMOSAIC_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101c);
                }
            }
            else if (ApiId < 0x101c)
            {
                if (ApiLen == 400)
                {
                    iVar2 = MI_ISP_IQ_SetPFC(Channel,(MI_ISP_IQ_PFC_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101b);
                }
            }
            else if (ApiId == 0x101d)
            {
                if (ApiLen == 0x1c)
                {
                    iVar2 = MI_ISP_IQ_SetCOLORTRANS(Channel,(MI_ISP_IQ_COLORTRANS_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101d);
                }
            }
            else if (ApiId == 0x101e)
            {
                if (ApiLen == 0x3c0)
                {
                    iVar2 = MI_ISP_IQ_SetHDR(Channel,(MI_ISP_IQ_HDR_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x101e);
                }
            }
        }
        else if (ApiId == 0x1026)
        {
            if (ApiLen == 0x70)
            {
                iVar2 = MI_ISP_IQ_SetWDRCurveAdv(Channel,(MI_ISP_IQ_WDRCurveAdv_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1026);
            }
        }
        else if (ApiId < 0x1027)
        {
            if (ApiId == 0x1021)
            {
                if (ApiLen == 0x24c)
                {
                    iVar2 = MI_ISP_IQ_SetLSC(Channel,(MI_ISP_IQ_LSC_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1021);
                }
            }
            else if (ApiId < 0x1021)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_IQ_SetEnSysMcnrMemory(Channel,(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1020);
                }
            }
            else if (ApiId == 0x1022)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_IQ_SetIQMode(Channel,(MI_ISP_IQ_PARAM_MODE_e *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1022);
                }
            }
            else if (ApiId == 0x1025)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_IQ_SetNR3D_P1(Channel,(MI_ISP_IQ_NR3D_P1_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1025);
                }
            }
        }
        else if (ApiId == 0x1029)
        {
            if (ApiLen == 0x94)
            {
                iVar2 = MI_ISP_IQ_SetLSC_CTRL(Channel,(MI_ISP_IQ_LSC_CTRL_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1029);
            }
        }
        else if (ApiId < 0x102a)
        {
            if (ApiId == 0x1027)
            {
                if (ApiLen == 0x18)
                {
                    iVar2 = MI_ISP_IQ_SetR2Y(Channel,(MI_ISP_IQ_R2Y_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1027);
                }
            }
            else if (ApiId == 0x1028)
            {
                if (ApiLen == 0x2090)
                {
                    iVar2 = MI_ISP_IQ_SetALSC(Channel,(MI_ISP_IQ_ALSC_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1028);
                }
            }
        }
        else if (ApiId == 0x102a)
        {
            if (ApiLen == 0x94)
            {
                iVar2 = MI_ISP_IQ_SetALSC_CTRL(Channel,(MI_ISP_IQ_ALSC_CTRL_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x102a);
            }
        }
        else if (ApiId == 0x102b)
        {
            if (ApiLen == 0x48c)
            {
                iVar2 = MI_ISP_IQ_SetDynamicDP_CLUSTER (Channel,(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x102b);
            }
        }
    }
    else if (ApiId == 0x140c)
    {
        if (ApiLen == 4)
        {
            iVar2 = MI_ISP_AE_SetWinWgtType(Channel,(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *)pApiBuf);
            return iVar2;
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140c);
        }
    }
    else if (ApiId < 0x140d)
    {
        if (ApiId == 0x1037)
        {
            if (ApiLen == 4)
            {
                iVar2 = MI_ISP_IQ_SetNRChroma_Pre(Channel,(MI_ISP_IQ_NRChroma_Pre_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1037);
            }
        }
        else if (ApiId < 0x1038)
        {
            if (ApiId == 0x1032)
            {
                if (ApiLen == 0x1c)
                {
                    iVar2 = MI_ISP_IQ_SetNR3D_EX(Channel,(MI_ISP_IQ_NR3D_EX_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1032);
                }
            }
            else if (ApiId < 0x1033)
            {
                if (ApiId == 0x102f)
                {
                    if (ApiLen == 0x20)
                    {
                        iVar2 = MI_ISP_IQ_SetPFC_EX(Channel,(MI_ISP_IQ_PFC_EX_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x102f);
                    }
                }
                else if (ApiId < 0x102f)
                {
                    if (ApiLen == 0x208)
                    {
                        iVar2 = MI_ISP_IQ_SetNRChroma_Adv(Channel,(MI_ISP_IQ_NRChroma_Adv_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x102e);
                    }
                }
                else if (ApiId == 0x1030)
                {
                    if (ApiLen == 0x18)
                    {
                        iVar2 = MI_ISP_IQ_SetHDR_EX(Channel,(MI_ISP_IQ_HDR_EX_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1030);
                    }
                }
                else if (ApiId == 0x1031)
                {
                    if (ApiLen == 0x30)
                    {
                        iVar2 = MI_ISP_IQ_SetSHP_EX(Channel,(MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1031);
                    }
                }
            }
            else if (ApiId == 0x1034)
            {
                if (ApiLen == 0x608)
                {
                    iVar2 = MI_ISP_IQ_SetDUMMY_EX(Channel,(MI_ISP_IQ_DUMMY_EX_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1034);
                }
            }
            else if (ApiId < 0x1034)
            {
                if (ApiLen == 0x664c)
                {
                    iVar2 = MI_ISP_IQ_SetDUMMY(Channel,(MI_ISP_IQ_DUMMY_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1033);
                }
            }
            else if (ApiId == 0x1035)
            {
                if (ApiLen == 0x2208)
                {
                    iVar2 = MI_ISP_IQ_SetWDRCurveFull(Channel,(MI_ISP_IQ_WDRCurveFull_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1035);
                }
            }
            else if (ApiId == 0x1036)
            {
                if (ApiLen == 0x404)
                {
                    iVar2 = MI_ISP_IQ_SetAdaptiveGamma(Channel,(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1036);
                }
            }
        }
        else if (ApiId == 0x1406)
        {
            if (ApiLen == 4)
            {
                iVar2 = MI_ISP_AE_SetState(Channel,(MI_ISP_SM_STATE_TYPE_e *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1406);
            }
        }
        else if (ApiId < 0x1407)
        {
            if (ApiId == 0x1403)
            {
                if (ApiLen == 8)
                {
                    iVar2 = MI_ISP_AE_SetEVComp(Channel,(MI_ISP_AE_EV_COMP_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1403);
                }
            }
            else if (ApiId < 0x1404)
            {
                if (ApiId == 0x1038)
                {
                    if (ApiLen == 0x108)
                    {
                        iVar2 = MI_ISP_IQ_SetTEMP(Channel,(MI_ISP_IQ_TEMP_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1f) < 0)
                    {
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1038);
                    }
                }
            }
            else if (ApiId == 0x1404)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_AE_SetExpoMode(Channel,(MI_ISP_AE_MODE_TYPE_e *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1404);
                }
            }
            else if (ApiId == 0x1405)
            {
                if (ApiLen == 0x10)
                {
                    iVar2 = MI_ISP_AE_SetManualExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1405);
                }
            }
        }
        else if (ApiId == 0x1409)
        {
            if (ApiLen == 0x20)
            {
                iVar2 = MI_ISP_AE_SetExposureLimit(Channel,(MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1409);
            }
        }
        else if (ApiId < 0x140a)
        {
            if (ApiId == 0x1407)
            {
                if (ApiLen == 0x84)
                {
                    iVar2 = MI_ISP_AE_SetTarget(Channel,(MI_ISP_AE_INTP_LUT_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1407);
                }
            }
            else if (ApiId == 0x1408)
            {
                if (ApiLen == 0x28)
                {
                    iVar2 = MI_ISP_AE_SetConverge(Channel,(MI_ISP_AE_CONV_CONDITON_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1408);
                }
            }
        }
        else if (ApiId == 0x140a)
        {
            if (ApiLen == 0x104)
            {
                iVar2 = MI_ISP_AE_SetPlainLongExpoTable(Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140a);
            }
        }
        else if (ApiId == 0x140b)
        {
            if (ApiLen == 0x104)
            {
                iVar2 = MI_ISP_AE_SetPlainShortExpoTable(Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140b);
            }
        }
    }
    else if (ApiId == 0x1802)
    {
        if (ApiLen == 0x5b8)
        {
            iVar2 = MI_ISP_AWB_SetAttr(Channel,(MI_ISP_AWB_ATTR_TYPE_t *)pApiBuf);
            return iVar2;
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1802);
        }
    }
    else
    {
        if (0x1802 < ApiId)
        {
            if (ApiId == 0x240f)
            {
                eCaliItem = SS_CALI_ITEM_AWB;
            }
            else
            {
                if (ApiId < 0x2410)
                {
                    if (ApiId == 0x1804)
                    {
                        if (ApiLen == 0x2c)
                        {
                            iVar2 = MI_ISP_AWB_SetMultiLSAttr(Channel,(MI_ISP_AWB_MULTILS_LS_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if (-1 < (int)(uVar1 << 0x1f))
                        {
                            return -1;
                        }
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1804);
                        return -1;
                    }
                    if (ApiId < 0x1804)
                    {
                        if (ApiLen == 0x34)
                        {
                            iVar2 = MI_ISP_AWB_SetAttrEx(Channel,(MI_ISP_AWB_ATTR_EX_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if (-1 < (int)(uVar1 << 0x1f))
                        {
                            return -1;
                        }
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1803);
                        return -1;
                    }
                    if (ApiId == 0x1805)
                    {
                        if (ApiLen == 0x16)
                        {
                            iVar2 = MI_ISP_AWB_SetCTWeight(Channel,(MI_ISP_AWB_CT_WEIGHT_TYPE_t *)pApiBuf);
                            return iVar2;
                        }
                        uVar1 = IspLogGetEn();
                        if (-1 < (int)(uVar1 << 0x1f))
                        {
                            return -1;
                        }
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1805);
                        return -1;
                    }
                    if (ApiId != 0x1806)
                    {
                        return -1;
                    }
                    if (ApiLen != 4)
                    {
                        uVar1 = IspLogGetEn();
                        if (-1 < (int)(uVar1 << 0x1f))
                        {
                            return -1;
                        }
                        CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1806);
                        return -1;
                    }
                    iVar2 = MI_ISP_AWB_SetCTMwbAttr(Channel,(MI_ISP_AWB_CTMWB_PARAM_t *)pApiBuf);
                    return iVar2;
                }
                if (ApiId == 0x2415)
                {
                    eCaliItem = SS_CALI_ITEM_ALSC;
                }
                else if (ApiId < 0x2416)
                {
                    if (ApiId == 0x2410)
                    {
                        eCaliItem = SS_CALI_ITEM_OBC;
                    }
                    else
                    {
                        if (ApiId != 0x2414)
                        {
                            return -1;
                        }
                        eCaliItem = SS_CALI_ITEM_SDC;
                    }
                }
                else
                {
                    if (ApiId != 0x2417)
                    {
                        if (ApiId != 0x2c03)
                        {
                            return -1;
                        }
                        if (ApiLen != 0x54)
                        {
                            uVar1 = IspLogGetEn();
                            if (-1 < (int)(uVar1 << 0x1f))
                            {
                                return -1;
                            }
                            CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x2c03);
                            return -1;
                        }
                        iVar2 = MI_ISP_AWB_SetCTCaliAttr(Channel,(MI_ISP_AWB_CT_CALI_TYPE_t *)pApiBuf);
                        return iVar2;
                    }
                    eCaliItem = SS_CALI_ITEM_LSC;
                }
            }
            iVar2 = MI_ISP_ALGO_API_CmdLoadCaliData(Channel,pApiBuf,ApiLen,eCaliItem);
            return iVar2;
        }
        if (ApiId == 0x1411)
        {
            if (ApiLen == 0x84)
            {
                iVar2 = MI_ISP_AE_SetHDR(Channel,(MI_ISP_AE_HDR_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1411);
            }
        }
        else if (ApiId < 0x1412)
        {
            if (ApiId == 0x140e)
            {
                if (ApiLen == 4)
                {
                    iVar2 = MI_ISP_AE_SetFlicker(Channel,(MI_ISP_AE_FLICKER_TYPE_e *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140e);
                }
            }
            else if (ApiId < 0x140e)
            {
                if (ApiLen == 0xc04)
                {
                    iVar2 = MI_ISP_AE_SetWinWgt(Channel,(MI_ISP_AE_WIN_WEIGHT_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140d);
                }
            }
            else if (ApiId == 0x140f)
            {
                if (ApiLen == 0x128)
                {
                    iVar2 = MI_ISP_AE_SetStrategy(Channel,(MI_ISP_AE_STRATEGY_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x140f);
                }
            }
            else if (ApiId == 0x1410)
            {
                if (ApiLen == 8)
                {
                    iVar2 = MI_ISP_AE_SetRGBIRAE(Channel,(MI_ISP_AE_RGBIR_AE_TYPE_t *)pApiBuf);
                    return iVar2;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1f) < 0)
                {
                    CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1410);
                }
            }
        }
        else if (ApiId == 0x1413)
        {
            if (ApiLen == 0x10)
            {
                iVar2 = MI_ISP_AE_SetFlickerEX(Channel,(MI_ISP_AE_FLICKER_EX_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1413);
            }
        }
        else if (ApiId < 0x1413)
        {
            if (ApiLen == 0x10)
            {
                iVar2 = MI_ISP_AE_SetManualShortExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1412);
            }
        }
        else if (ApiId == 0x1415)
        {
            if (ApiLen == 8)
            {
                iVar2 = MI_ISP_AE_SetStabilizer(Channel,(MI_ISP_AE_STABILIZER_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1415);
            }
        }
        else if (ApiId == 0x1416)
        {
            if (ApiLen == 0x294)
            {
                iVar2 = MI_ISP_AE_SetStrategyEX(Channel,(MI_ISP_AE_STRATEGY_EX_TYPE_t *)pApiBuf);
                return iVar2;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("[%s][%s] APIID:%d error param \n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ispmid/drv/../src/common/isp_api_iq.c" ,__func__,0x1416);
            }
        }
    }
    return -1;
}

int MI_ISP_ALGO_GET_ALL(int Channel, short unsigned int ApiId, unsigned int *ApiLen, unsigned char *pApiBuf)
{
    int iVar1;

    if (ApiId == 0x102f)
    {
        *ApiLen = 0x20;
        iVar1 = MI_ISP_IQ_GetPFC_EX(Channel,(MI_ISP_IQ_PFC_EX_TYPE_t *)pApiBuf);
        return iVar1;
    }
    if (ApiId < 0x1030)
    {
        if (ApiId == 0x1016)
        {
            *ApiLen = 0x37c;
            iVar1 = MI_ISP_IQ_GetWDR(Channel,(MI_ISP_IQ_WDR_TYPE_t *)pApiBuf);
            return iVar1;
        }
        if (ApiId < 0x1017)
        {
            if (ApiId == 0x100b)
            {
                *ApiLen = 0x1c;
                iVar1 = MI_ISP_IQ_GetDefog(Channel,(MI_ISP_IQ_DEFOG_TYPE_t *)pApiBuf);
                return iVar1;
            }
            if (ApiId < 0x100c)
            {
                if (ApiId == 0x1005)
                {
                    *ApiLen = 0x4c;
                    iVar1 = MI_ISP_IQ_GetContrast(Channel,(MI_ISP_IQ_CONTRAST_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1006)
                {
                    if (ApiId == 0x1002)
                    {
                        *ApiLen = 4;
                        iVar1 = MI_ISP_IQ_GetParaInitStatus(Channel,(MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *)pApiBuf) ;
                        return iVar1;
                    }
                    if (ApiId < 0x1003)
                    {
                        if (ApiId == 0x1001)
                        {
                            *ApiLen = 0xc;
                            iVar1 = MI_ISP_IQ_GetVersionInfo(Channel,(MI_ISP_IQ_VERSION_INFO_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1003)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetFastMode(Channel,(MI_ISP_IQ_FAST_MODE_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1004)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetColorToGray(Channel,(MI_ISP_IQ_COLORTOGRAY_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
                else
                {
                    if (ApiId == 0x1008)
                    {
                        *ApiLen = 0x6608;
                        iVar1 = MI_ISP_IQ_GetRGBGamma(Channel,(MI_ISP_IQ_RGBGAMMA_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1009)
                    {
                        if (ApiId == 0x1006)
                        {
                            *ApiLen = 0x4c;
                            iVar1 = MI_ISP_IQ_GetBrightness(Channel,(MI_ISP_IQ_BRIGHTNESS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1007)
                        {
                            *ApiLen = 0x4c;
                            iVar1 = MI_ISP_IQ_GetLightness(Channel,(MI_ISP_IQ_LIGHTNESS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1009)
                        {
                            *ApiLen = 0x4408;
                            iVar1 = MI_ISP_IQ_GetYUVGamma(Channel,(MI_ISP_IQ_YUVGAMMA_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x100a)
                        {
                            *ApiLen = 0x1a0;
                            iVar1 = MI_ISP_IQ_GetSaturation(Channel,(MI_ISP_IQ_SATURATION_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
            else
            {
                if (ApiId == 0x1010)
                {
                    *ApiLen = 0x70;
                    iVar1 = MI_ISP_IQ_GetNRLuma(Channel,(MI_ISP_IQ_NRLUMA_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1011)
                {
                    if (ApiId == 0x100d)
                    {
                        *ApiLen = 0x80;
                        iVar1 = MI_ISP_IQ_GetFalseColor(Channel,(MI_ISP_IQ_FALSECOLOR_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x100d)
                    {
                        *ApiLen = 0x1e8;
                        iVar1 = MI_ISP_IQ_GetRGBMatrix(Channel,(MI_ISP_IQ_RGBMATRIX_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x100e)
                    {
                        *ApiLen = 0x6f0;
                        iVar1 = MI_ISP_IQ_GetNR3D(Channel,(MI_ISP_IQ_NR3D_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x100f)
                    {
                        *ApiLen = 0x24c;
                        iVar1 = MI_ISP_IQ_GetNRDeSpike(Channel,(MI_ISP_IQ_NRDESPIKE_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                }
                else
                {
                    if (ApiId == 0x1013)
                    {
                        *ApiLen = 0x15c;
                        iVar1 = MI_ISP_IQ_GetCrossTalk(Channel,(MI_ISP_IQ_CROSSTALK_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1014)
                    {
                        if (ApiId == 0x1011)
                        {
                            *ApiLen = 0x118;
                            iVar1 = MI_ISP_IQ_GetNRChroma(Channel,(MI_ISP_IQ_NRChroma_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1012)
                        {
                            *ApiLen = 0x4f4;
                            iVar1 = MI_ISP_IQ_GetSharpness(Channel,(MI_ISP_IQ_SHARPNESS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1014)
                        {
                            *ApiLen = 0x90;
                            iVar1 = MI_ISP_IQ_GetOBC(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1015)
                        {
                            *ApiLen = 0x90;
                            iVar1 = MI_ISP_IQ_GetOBC_P1(Channel,(MI_ISP_IQ_OBC_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
        }
        else
        {
            if (ApiId == 0x1021)
            {
                *ApiLen = 0x24c;
                iVar1 = MI_ISP_IQ_GetLSC(Channel,(MI_ISP_IQ_LSC_TYPE_t *)pApiBuf);
                return iVar1;
            }
            if (ApiId < 0x1022)
            {
                if (ApiId == 0x101b)
                {
                    *ApiLen = 400;
                    iVar1 = MI_ISP_IQ_GetPFC(Channel,(MI_ISP_IQ_PFC_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x101c)
                {
                    if (ApiId == 0x1018)
                    {
                        *ApiLen = 0xcec;
                        iVar1 = MI_ISP_IQ_GetHSV(Channel,(MI_ISP_IQ_HSV_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1018)
                    {
                        *ApiLen = 0x2f4;
                        iVar1 = MI_ISP_IQ_GetDynamicDP(Channel,(MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1019)
                    {
                        *ApiLen = 0x2f4;
                        iVar1 = MI_ISP_IQ_GetRGBIR(Channel,(MI_ISP_IQ_RGBIR_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x101a)
                    {
                        *ApiLen = 4;
                        iVar1 = MI_ISP_IQ_GetFPN(Channel,(MI_ISP_IQ_FPN_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                }
                else
                {
                    if (ApiId == 0x101e)
                    {
                        *ApiLen = 0x3c0;
                        iVar1 = MI_ISP_IQ_GetHDR(Channel,(MI_ISP_IQ_HDR_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x101f)
                    {
                        if (ApiId == 0x101c)
                        {
                            *ApiLen = 8;
                            iVar1 = MI_ISP_IQ_GetDEMOSAIC(Channel,(MI_ISP_IQ_DEMOSAIC_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x101d)
                        {
                            *ApiLen = 0x1c;
                            iVar1 = MI_ISP_IQ_GetCOLORTRANS(Channel,(MI_ISP_IQ_COLORTRANS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x101f)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetEffect(Channel,(MI_ISP_IQ_EFFECT_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1020)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetEnSysMcnrMemory (Channel,(MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
            else
            {
                if (ApiId == 0x1029)
                {
                    *ApiLen = 0x94;
                    iVar1 = MI_ISP_IQ_GetLSC_CTRL(Channel,(MI_ISP_IQ_LSC_CTRL_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x102a)
                {
                    if (ApiId == 0x1026)
                    {
                        *ApiLen = 0x70;
                        iVar1 = MI_ISP_IQ_GetWDRCurveAdv(Channel,(MI_ISP_IQ_WDRCurveAdv_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1027)
                    {
                        if (ApiId == 0x1022)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetIQMode(Channel,(MI_ISP_IQ_PARAM_MODE_e *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1025)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetNR3D_P1(Channel,(MI_ISP_IQ_NR3D_P1_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1027)
                        {
                            *ApiLen = 0x18;
                            iVar1 = MI_ISP_IQ_GetR2Y(Channel,(MI_ISP_IQ_R2Y_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1028)
                        {
                            *ApiLen = 0x2090;
                            iVar1 = MI_ISP_IQ_GetALSC(Channel,(MI_ISP_IQ_ALSC_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
                else
                {
                    if (ApiId == 0x102c)
                    {
                        *ApiLen = 0x1a;
                        iVar1 = MI_ISP_IQ_QueryCCMInfo(Channel,(MI_ISP_IQ_CCM_INFO_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x102d)
                    {
                        if (ApiId == 0x102a)
                        {
                            *ApiLen = 0x94;
                            iVar1 = MI_ISP_IQ_GetALSC_CTRL(Channel,(MI_ISP_IQ_ALSC_CTRL_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x102b)
                        {
                            *ApiLen = 0x48c;
                            iVar1 = MI_ISP_IQ_GetDynamicDP_CLUSTER (Channel,(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x102d)
                        {
                            *ApiLen = 0x59c;
                            iVar1 = MI_ISP_IQ_GetNRLuma_Adv(Channel,(MI_ISP_IQ_NRLuma_Adv_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x102e)
                        {
                            *ApiLen = 0x208;
                            iVar1 = MI_ISP_IQ_GetNRChroma_Adv(Channel,(MI_ISP_IQ_NRChroma_Adv_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
        }
    }
    else
    {
        if (ApiId == 0x140c)
        {
            *ApiLen = 4;
            iVar1 = MI_ISP_AE_GetWinWgtType(Channel,(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *)pApiBuf);
            return iVar1;
        }
        if (ApiId < 0x140d)
        {
            if (ApiId == 0x1401)
            {
                *ApiLen = 0x208;
                iVar1 = MI_ISP_AE_GetHistoWghtY(Channel,(MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *)pApiBuf);
                return iVar1;
            }
            if (ApiId < 0x1402)
            {
                if (ApiId == 0x1034)
                {
                    *ApiLen = 0x608;
                    iVar1 = MI_ISP_IQ_GetDUMMY_EX(Channel,(MI_ISP_IQ_DUMMY_EX_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1035)
                {
                    if (ApiId == 0x1031)
                    {
                        *ApiLen = 0x30;
                        iVar1 = MI_ISP_IQ_GetSHP_EX(Channel,(MI_ISP_IQ_SHARPNESS_EX_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1031)
                    {
                        *ApiLen = 0x18;
                        iVar1 = MI_ISP_IQ_GetHDR_EX(Channel,(MI_ISP_IQ_HDR_EX_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1032)
                    {
                        *ApiLen = 0x1c;
                        iVar1 = MI_ISP_IQ_GetNR3D_EX(Channel,(MI_ISP_IQ_NR3D_EX_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1033)
                    {
                        *ApiLen = 0x664c;
                        iVar1 = MI_ISP_IQ_GetDUMMY(Channel,(MI_ISP_IQ_DUMMY_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                }
                else
                {
                    if (ApiId == 0x1037)
                    {
                        *ApiLen = 4;
                        iVar1 = MI_ISP_IQ_GetNRChroma_Pre(Channel,(MI_ISP_IQ_NRChroma_Pre_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1038)
                    {
                        if (ApiId == 0x1035)
                        {
                            *ApiLen = 0x2208;
                            iVar1 = MI_ISP_IQ_GetWDRCurveFull(Channel,(MI_ISP_IQ_WDRCurveFull_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1036)
                        {
                            *ApiLen = 0x404;
                            iVar1 = MI_ISP_IQ_GetAdaptiveGamma(Channel,(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *)pApiBuf) ;
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1038)
                        {
                            *ApiLen = 0x108;
                            iVar1 = MI_ISP_IQ_GetTEMP(Channel,(MI_ISP_IQ_TEMP_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1039)
                        {
                            *ApiLen = 1;
                            iVar1 = MI_ISP_IQ_GetTEMP_INFO(Channel,(MI_ISP_IQ_TEMP_INFO_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
            else
            {
                if (ApiId == 0x1406)
                {
                    *ApiLen = 4;
                    iVar1 = MI_ISP_AE_GetState(Channel,(MI_ISP_SM_STATE_TYPE_e *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1407)
                {
                    if (ApiId == 0x1403)
                    {
                        *ApiLen = 8;
                        iVar1 = MI_ISP_AE_GetEVComp(Channel,(MI_ISP_AE_EV_COMP_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1403)
                    {
                        *ApiLen = 0x23c;
                        iVar1 = MI_ISP_AE_QueryExposureInfo(Channel,(MI_ISP_AE_EXPO_INFO_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1404)
                    {
                        *ApiLen = 4;
                        iVar1 = MI_ISP_AE_GetExpoMode(Channel,(MI_ISP_AE_MODE_TYPE_e *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1405)
                    {
                        *ApiLen = 0x10;
                        iVar1 = MI_ISP_AE_GetManualExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                }
                else
                {
                    if (ApiId == 0x1409)
                    {
                        *ApiLen = 0x20;
                        iVar1 = MI_ISP_AE_GetExposureLimit(Channel,(MI_ISP_AE_EXPO_LIMIT_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x140a)
                    {
                        if (ApiId == 0x1407)
                        {
                            *ApiLen = 0x84;
                            iVar1 = MI_ISP_AE_GetTarget(Channel,(MI_ISP_AE_INTP_LUT_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1408)
                        {
                            *ApiLen = 0x28;
                            iVar1 = MI_ISP_AE_GetConverge(Channel,(MI_ISP_AE_CONV_CONDITON_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x140a)
                        {
                            *ApiLen = 0x104;
                            iVar1 = MI_ISP_AE_GetPlainLongExpoTable (Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x140b)
                        {
                            *ApiLen = 0x104;
                            iVar1 = MI_ISP_AE_GetPlainShortExpoTable (Channel,(MI_ISP_AE_EXPO_TABLE_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
        }
        else
        {
            if (ApiId == 0x1417)
            {
                *ApiLen = 0xe;
                iVar1 = MI_ISP_AE_QueryStrategyEXInfo(Channel,(MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *)pApiBuf);
                return iVar1;
            }
            if (ApiId < 0x1418)
            {
                if (ApiId == 0x1411)
                {
                    *ApiLen = 0x84;
                    iVar1 = MI_ISP_AE_GetHDR(Channel,(MI_ISP_AE_HDR_TYPE_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1412)
                {
                    if (ApiId == 0x140e)
                    {
                        *ApiLen = 4;
                        iVar1 = MI_ISP_AE_GetFlicker(Channel,(MI_ISP_AE_FLICKER_TYPE_e *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x140e)
                    {
                        *ApiLen = 0xc04;
                        iVar1 = MI_ISP_AE_GetWinWgt(Channel,(MI_ISP_AE_WIN_WEIGHT_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x140f)
                    {
                        *ApiLen = 0x128;
                        iVar1 = MI_ISP_AE_GetStrategy(Channel,(MI_ISP_AE_STRATEGY_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId == 0x1410)
                    {
                        *ApiLen = 8;
                        iVar1 = MI_ISP_AE_GetRGBIRAE(Channel,(MI_ISP_AE_RGBIR_AE_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                }
                else
                {
                    if (ApiId == 0x1414)
                    {
                        *ApiLen = 0xc;
                        iVar1 = MI_ISP_AE_QueryFlickerInfo(Channel,(MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1415)
                    {
                        if (ApiId == 0x1412)
                        {
                            *ApiLen = 0x10;
                            iVar1 = MI_ISP_AE_GetManualShortExpo(Channel,(MI_ISP_AE_EXPO_VALUE_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1413)
                        {
                            *ApiLen = 0x10;
                            iVar1 = MI_ISP_AE_GetFlickerEX(Channel,(MI_ISP_AE_FLICKER_EX_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1415)
                        {
                            *ApiLen = 8;
                            iVar1 = MI_ISP_AE_GetStabilizer(Channel,(MI_ISP_AE_STABILIZER_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1416)
                        {
                            *ApiLen = 0x294;
                            iVar1 = MI_ISP_AE_GetStrategyEX(Channel,(MI_ISP_AE_STRATEGY_EX_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
            else
            {
                if (ApiId == 0x1806)
                {
                    *ApiLen = 4;
                    iVar1 = MI_ISP_AWB_GetCTMwbAttr(Channel,(MI_ISP_AWB_CTMWB_PARAM_t *)pApiBuf);
                    return iVar1;
                }
                if (ApiId < 0x1807)
                {
                    if (ApiId == 0x1803)
                    {
                        *ApiLen = 0x34;
                        iVar1 = MI_ISP_AWB_GetAttrEx(Channel,(MI_ISP_AWB_ATTR_EX_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x1804)
                    {
                        if (ApiId == 0x1801)
                        {
                            *ApiLen = 0x18;
                            iVar1 = MI_ISP_AWB_QueryInfo(Channel,(MI_ISP_AWB_QUERY_INFO_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1802)
                        {
                            *ApiLen = 0x5b8;
                            iVar1 = MI_ISP_AWB_GetAttr(Channel,(MI_ISP_AWB_ATTR_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x1804)
                        {
                            *ApiLen = 0x2c;
                            iVar1 = MI_ISP_AWB_GetMultiLSAttr(Channel,(MI_ISP_AWB_MULTILS_LS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x1805)
                        {
                            *ApiLen = 0x16;
                            iVar1 = MI_ISP_AWB_GetCTWeight(Channel,(MI_ISP_AWB_CT_WEIGHT_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
                else
                {
                    if (ApiId == 0x2c04)
                    {
                        *ApiLen = 0x5a04;
                        iVar1 = MI_ISP_AWB_GetCTStats(Channel,(MI_ISP_AWB_CT_STATISTICS_TYPE_t *)pApiBuf);
                        return iVar1;
                    }
                    if (ApiId < 0x2c05)
                    {
                        if (ApiId == 0x2802)
                        {
                            *ApiLen = 4;
                            iVar1 = MI_ISP_IQ_GetIQind(Channel,(MI_ISP_IQ_INDEX_e *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x2c03)
                        {
                            *ApiLen = 0x54;
                            iVar1 = MI_ISP_AWB_GetCTCaliAttr(Channel,(MI_ISP_AWB_CT_CALI_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                    else
                    {
                        if (ApiId == 0x2c05)
                        {
                            *ApiLen = 0x8700;
                            iVar1 = MI_ISP_AWB_GetHWStats(Channel,(MI_ISP_AWB_HW_STATISTICS_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                        if (ApiId == 0x2c06)
                        {
                            *ApiLen = 0x50;
                            iVar1 = MI_ISP_AWB_GetCurCTCaliAttr(Channel,(MI_ISP_AWB_CUR_CT_CALI_TYPE_t *)pApiBuf);
                            return iVar1;
                        }
                    }
                }
            }
        }
    }
    return -1;
}

int call_MI_ISP_AE_SetEVComp(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EV_COMP_TYPE_t, MI_ISP_AE_SetEVComp);
}

int call_MI_ISP_AE_SetExpoMode(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_MODE_TYPE_e, MI_ISP_AE_SetExpoMode);
}

int call_MI_ISP_AE_SetManualExpo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualExpo);
}

int call_MI_ISP_AE_SetManualShortExpo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_VALUE_TYPE_t, MI_ISP_AE_SetManualShortExpo);
}

int call_MI_ISP_AE_SetState(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_SM_STATE_TYPE_e, MI_ISP_AE_SetState);
}

int call_MI_ISP_AE_SetTarget(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_INTP_LUT_TYPE_t, MI_ISP_AE_SetTarget);
}

int call_MI_ISP_AE_SetConverge(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_CONV_CONDITON_TYPE_t, MI_ISP_AE_SetConverge);
}

int call_MI_ISP_AE_SetExposureLimit(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_LIMIT_TYPE_t, MI_ISP_AE_SetExposureLimit);
}

int call_MI_ISP_AE_SetPlainLongExpoTable(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainLongExpoTable);
}

int call_MI_ISP_AE_SetPlainShortExpoTable(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_EXPO_TABLE_TYPE_t, MI_ISP_AE_SetPlainShortExpoTable);
}

int call_MI_ISP_AE_SetWinWgt(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_WIN_WEIGHT_TYPE_t, MI_ISP_AE_SetWinWgt);
}

int call_MI_ISP_AE_SetFlicker(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_TYPE_e, MI_ISP_AE_SetFlicker);
}

int call_MI_ISP_AE_SetFlickerEX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_FLICKER_EX_TYPE_t, MI_ISP_AE_SetFlickerEX);
}

int call_MI_ISP_AE_SetRGBIRAE(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_RGBIR_AE_TYPE_t, MI_ISP_AE_SetRGBIRAE);
}

int call_MI_ISP_AE_SetAEHDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_HDR_TYPE_t, MI_ISP_AE_SetHDR);
}

int call_MI_ISP_AE_SetStrategy(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_TYPE_t, MI_ISP_AE_SetStrategy);
}

int call_MI_ISP_AE_SetStrategyEX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_STRATEGY_EX_TYPE_t, MI_ISP_AE_SetStrategyEX);
}

int call_MI_ISP_AE_SetStabilizer(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AE_STABILIZER_TYPE_t, MI_ISP_AE_SetStabilizer);
}

int call_MI_ISP_AWB_SetAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_TYPE_t, MI_ISP_AWB_SetAttr);
}

int call_MI_ISP_AWB_SetAttrEx(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AWB_ATTR_EX_TYPE_t, MI_ISP_AWB_SetAttrEx);
}

int call_MI_ISP_AWB_SetMultiLSAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AWB_MULTILS_LS_TYPE_t, MI_ISP_AWB_SetMultiLSAttr);
}

int call_MI_ISP_AWB_SetCTCaliAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CT_CALI_TYPE_t, MI_ISP_AWB_SetCTCaliAttr);
}

int call_MI_ISP_AWB_SetCTMwbAttr(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_AWB_CTMWB_PARAM_t, MI_ISP_AWB_SetCTMwbAttr);
}

int call_MI_ISP_IQ_SetFPN(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FPN_TYPE_t, MI_ISP_IQ_SetFPN);
}

int call_MI_ISP_IQ_SetDynamicDP(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_TYPE_t, MI_ISP_IQ_SetDynamicDP);
}

int call_MI_ISP_IQ_SetDynamicDP_CLUSTER(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, MI_ISP_IQ_SetDynamicDP_CLUSTER);
}

int call_MI_ISP_IQ_SetCrossTalk(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CROSSTALK_TYPE_t, MI_ISP_IQ_SetCrossTalk);
}

int call_MI_ISP_IQ_SetFalseColor(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_FALSECOLOR_TYPE_t, MI_ISP_IQ_SetFalseColor);
}

int call_MI_ISP_IQ_SetOBC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC);
}

int call_MI_ISP_IQ_SetOBC_P1(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_OBC_TYPE_t, MI_ISP_IQ_SetOBC_P1);
}

int call_MI_ISP_IQ_SetNRDeSpike(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRDESPIKE_TYPE_t, MI_ISP_IQ_SetNRDeSpike);
}

int call_MI_ISP_IQ_SetNRLuma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLUMA_TYPE_t, MI_ISP_IQ_SetNRLuma);
}

int call_MI_ISP_IQ_SetNRChroma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_TYPE_t, MI_ISP_IQ_SetNRChroma);
}

int call_MI_ISP_IQ_SetNR3D(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_TYPE_t, MI_ISP_IQ_SetNR3D);
}

int call_MI_ISP_IQ_SetNR3D_P1(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_P1_TYPE_t, MI_ISP_IQ_SetNR3D_P1);
}

int call_MI_ISP_IQ_SetRGBMatrix(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBMATRIX_TYPE_t, MI_ISP_IQ_SetRGBMatrix);
}

int call_MI_ISP_IQ_SetHSV(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HSV_TYPE_t, MI_ISP_IQ_SetHSV);
}

int call_MI_ISP_IQ_SetRGBGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBGAMMA_TYPE_t, MI_ISP_IQ_SetRGBGamma);
}

int call_MI_ISP_IQ_SetAdaptiveGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, MI_ISP_IQ_SetAdaptiveGamma);
}

int call_MI_ISP_IQ_SetBrightness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_BRIGHTNESS_TYPE_t, MI_ISP_IQ_SetBrightness);
}

int call_MI_ISP_IQ_SetLightness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LIGHTNESS_TYPE_t, MI_ISP_IQ_SetLightness);
}

int call_MI_ISP_IQ_SetContrast(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_CONTRAST_TYPE_t, MI_ISP_IQ_SetContrast);
}

int call_MI_ISP_IQ_SetColorToGray(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTOGRAY_TYPE_t, MI_ISP_IQ_SetColorToGray);
}

int call_MI_ISP_IQ_SetSharpness(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_TYPE_t, MI_ISP_IQ_SetSharpness);
}

int call_MI_ISP_IQ_SetSaturation(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SATURATION_TYPE_t, MI_ISP_IQ_SetSaturation);
}

int call_MI_ISP_IQ_SetPFC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_TYPE_t, MI_ISP_IQ_SetPFC);
}

int call_MI_ISP_IQ_SetYUVGamma(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_YUVGAMMA_TYPE_t, MI_ISP_IQ_SetYUVGamma);
}

int call_MI_ISP_IQ_SetWDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDR_TYPE_t, MI_ISP_IQ_SetWDR);
}

int call_MI_ISP_IQ_SetWDRCurveAdv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveAdv_TYPE_t, MI_ISP_IQ_SetWDRCurveAdv);
}

int call_MI_ISP_IQ_SetWDRCurveFull(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_WDRCurveFull_TYPE_t, MI_ISP_IQ_SetWDRCurveFull);
}

int call_MI_ISP_IQ_SetHDR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_TYPE_t, MI_ISP_IQ_SetHDR);
}

int call_MI_ISP_IQ_SetCOLORTRANS(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_COLORTRANS_TYPE_t, MI_ISP_IQ_SetCOLORTRANS);
}

int call_MI_ISP_IQ_SetRGBIR(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_RGBIR_TYPE_t, MI_ISP_IQ_SetRGBIR);
}

int call_MI_ISP_IQ_SetLSC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_TYPE_t, MI_ISP_IQ_SetLSC);
}

int call_MI_ISP_IQ_SetLSC_CTRL(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_LSC_CTRL_TYPE_t, MI_ISP_IQ_SetLSC_CTRL);
}

int call_MI_ISP_IQ_SetALSC(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_TYPE_t, MI_ISP_IQ_SetALSC);
}

int call_MI_ISP_IQ_SetALSC_CTRL(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_ALSC_CTRL_TYPE_t, MI_ISP_IQ_SetALSC_CTRL);
}

int call_MI_ISP_IQ_SetDefog(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEFOG_TYPE_t, MI_ISP_IQ_SetDefog);
}

int call_MI_ISP_IQ_SetDeMosaic(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DEMOSAIC_TYPE_t, MI_ISP_IQ_SetDEMOSAIC);
}

int call_MI_ISP_IQ_SetR2Y(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_R2Y_TYPE_t, MI_ISP_IQ_SetR2Y);
}

int call_MI_ISP_IQ_SetNRLuma_Adv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRLuma_Adv_TYPE_t, MI_ISP_IQ_SetNRLuma_Adv);
}

int call_MI_ISP_IQ_SetNRChroma_Adv(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Adv_TYPE_t, MI_ISP_IQ_SetNRChroma_Adv);
}

int call_MI_ISP_IQ_SetNRChroma_Pre(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NRChroma_Pre_TYPE_t, MI_ISP_IQ_SetNRChroma_Pre);
}

int call_MI_ISP_IQ_SetPFC_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_PFC_EX_TYPE_t, MI_ISP_IQ_SetPFC_EX);
}

int call_MI_ISP_IQ_SetHDR_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_HDR_EX_TYPE_t, MI_ISP_IQ_SetHDR_EX);
}

int call_MI_ISP_IQ_SetSHP_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_SHARPNESS_EX_TYPE_t, MI_ISP_IQ_SetSHP_EX);
}

int call_MI_ISP_IQ_SetNR3D_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_NR3D_EX_TYPE_t, MI_ISP_IQ_SetNR3D_EX);
}

int call_MI_ISP_IQ_SetDUMMY(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_TYPE_t, MI_ISP_IQ_SetDUMMY);
}

int call_MI_ISP_IQ_SetDUMMY_EX(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_DUMMY_EX_TYPE_t, MI_ISP_IQ_SetDUMMY_EX);
}

int call_MI_ISP_IQ_SetTEMP(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_TEMP_TYPE_t, MI_ISP_IQ_SetTEMP);
}

int call_MI_ISP_IQ_SetVersionInfo(unsigned int Channel, unsigned char **param_ary, unsigned char param_num)
{
    MI_CALLAPI(MI_ISP_IQ_VERSION_INFO_TYPE_t, MI_ISP_IQ_SetVersionInfo);
}

static MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[72] = {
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

inline void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param)
{
}

int MI_ISP_API_EXCUTE_CMD(unsigned int Channel, unsigned int cmd_type, unsigned char *param_buf)
{
    u16 uVar1;
    short sVar2;
    int *piVar3;
    u32 uVar4;
    int iVar5;
    int iVar6;
    u8 *pParamArray[6];

    uVar1 = *(u16 *)(param_buf + 2);
    sVar2 = *(short *)param_buf;
    if (uVar1 > 6)
        return -1;
    memset(pParamArray,0,0x18);
    piVar3 = (int *)param_buf;
    for (uVar4 = 0; (uVar4 & 0xffff) < (u32)uVar1; uVar4 = uVar4 + 1)
    {
        piVar3 = piVar3 + 1;
        pParamArray[uVar4] = param_buf + *piVar3 + (u32)uVar1 * 4 + 4;
    }
    iVar6 = 0;
    for (iVar5 = &isp_cmd_tbl[1]; *(void **)(iVar5 + -4) != NULL; iVar5 = iVar5 + 0xc)
    {
        if (((*(u32 *)(iVar5 + -0xc) == cmd_type) && (*(short *)(iVar5 + -8) == sVar2)) && (iVar6 = ((int (*)())*(void **)(iVar5 + -4))(Channel,pParamArray,(char)uVar1), iVar6 == -1))
        {
            uVar4 = IspLogGetEn();
            if ((int)(uVar4 << 0x1f) < 0)
            {
                CamOsPrintf("\nFailed !! API ID = %d ret = %d\n",*(u16 *)(iVar5 + -8),0xffffffff);
            }
        }
    }
    return iVar6;
}

int MI_ISP_ALGO_API_CmdLoadBinFile(unsigned int Channel, unsigned char *bindata_buf, unsigned int user_key)
{
    MI_S32 MVar2;
    MI_U32 MVar3;
    MI_U32 *data;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sSDKVersion;
    MI_ISP_API_PARAM_t sParam;
    MI_ISP_API_BIN_FILE_t sBinFile;

    u8 _checksumVer;
    memset(&sParam,0,0x10);
    memset(&sBinFile, 0, sizeof(sBinFile));
    sBinFile = *(MI_ISP_API_BIN_FILE_t *)bindata_buf;
    data = (MI_U32 *)(bindata_buf + sizeof(sBinFile));
    _checksumVer = (u8)sBinFile.u32Reserved[1];
    if (_checksumVer != 0 && (MVar3 = MI_ISP_API_CRC32((MI_U8 *)data,sBinFile.u32DataLen), sBinFile.u32Checksum != MVar3))
    {
        ISPMID_LOG(ISP_LOG_DBG, "Checksum Version : 0x%2X\n",_checksumVer);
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
                    return -1;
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

int MI_ISP_API_Reset(unsigned int Channel, short unsigned int APIID)
{
    MI_ISP_IQ_RGBGAMMA_TYPE_t *data;
    int iVar1;
    u32 uVar2;

    switch(APIID)
    {
        case 1:
        data = CamOsMemCalloc(1,4);
        __memzero(data,4);
        iVar1 = MI_ISP_IQ_SetFPN(Channel,(MI_ISP_IQ_FPN_TYPE_t *)data);
        break;
        case 2:
        data = CamOsMemCalloc(1,0x1e8);
        __memzero(data,0x1e8);
        iVar1 = MI_ISP_IQ_SetRGBMatrix(Channel,(MI_ISP_IQ_RGBMATRIX_TYPE_t *)data);
        break;
        case 3:
        data = CamOsMemCalloc(1,0x1a0);
        __memzero(data,0x1a0);
        iVar1 = MI_ISP_IQ_SetSaturation(Channel,(MI_ISP_IQ_SATURATION_TYPE_t *)data);
        break;
        case 4:
        data = CamOsMemCalloc(1,0x90);
        __memzero(data,0x90);
        iVar1 = MI_ISP_IQ_SetOBC(Channel,(MI_ISP_IQ_OBC_TYPE_t *)data);
        break;
        case 5:
        data = CamOsMemCalloc(1,0x90);
        __memzero(data,0x90);
        iVar1 = MI_ISP_IQ_SetOBC_P1(Channel,(MI_ISP_IQ_OBC_TYPE_t *)data);
        break;
        case 6:
        data = CamOsMemCalloc(1,0x80);
        __memzero(data,0x80);
        iVar1 = MI_ISP_IQ_SetFalseColor(Channel,(MI_ISP_IQ_FALSECOLOR_TYPE_t *)data);
        break;
        case 7:
        data = CamOsMemCalloc(1,0x15c);
        __memzero(data,0x15c);
        iVar1 = MI_ISP_IQ_SetCrossTalk(Channel,(MI_ISP_IQ_CROSSTALK_TYPE_t *)data);
        break;
        case 8:
        data = CamOsMemCalloc(1,0x24c);
        __memzero(data,0x24c);
        iVar1 = MI_ISP_IQ_SetNRDeSpike(Channel,(MI_ISP_IQ_NRDESPIKE_TYPE_t *)data);
        break;
        case 9:
        data = CamOsMemCalloc(1,0x4f4);
        __memzero(data,0x4f4);
        iVar1 = MI_ISP_IQ_SetSharpness(Channel,(MI_ISP_IQ_SHARPNESS_TYPE_t *)data);
        break;
        case 10:
        data = CamOsMemCalloc(1,0x6f0);
        __memzero(data,0x6f0);
        iVar1 = MI_ISP_IQ_SetNR3D(Channel,(MI_ISP_IQ_NR3D_TYPE_t *)data);
        break;
        case 0xb:
        data = CamOsMemCalloc(1,0x4c);
        __memzero(data,0x4c);
        iVar1 = MI_ISP_IQ_SetBrightness(Channel,(MI_ISP_IQ_BRIGHTNESS_TYPE_t *)data);
        break;
        case 0xc:
        data = CamOsMemCalloc(1,0x4c);
        __memzero(data,0x4c);
        iVar1 = MI_ISP_IQ_SetLightness(Channel,(MI_ISP_IQ_LIGHTNESS_TYPE_t *)data);
        break;
        case 0xd:
        data = CamOsMemCalloc(1,0x4c);
        __memzero(data,0x4c);
        iVar1 = MI_ISP_IQ_SetContrast(Channel,(MI_ISP_IQ_CONTRAST_TYPE_t *)data);
        break;
        case 0xe:
        data = CamOsMemCalloc(1,0x6608);
        __memzero(data,0x6608);
        iVar1 = MI_ISP_IQ_SetRGBGamma(Channel,data);
        break;
        case 0xf:
        data = CamOsMemCalloc(1,4);
        __memzero(data,4);
        iVar1 = MI_ISP_IQ_SetColorToGray(Channel,(MI_ISP_IQ_COLORTOGRAY_TYPE_t *)data);
        break;
        case 0x10:
        data = CamOsMemCalloc(1,0x70);
        __memzero(data,0x70);
        iVar1 = MI_ISP_IQ_SetNRLuma(Channel,(MI_ISP_IQ_NRLUMA_TYPE_t *)data);
        break;
        case 0x11:
        data = CamOsMemCalloc(1,0x1c);
        __memzero(data,0x1c);
        iVar1 = MI_ISP_IQ_SetDefog(Channel,(MI_ISP_IQ_DEFOG_TYPE_t *)data);
        break;
        default:
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("[%s] [Error] API ID = %3d is not support!\n",__FUNCTION__,APIID);
        }
        return -1;
        case 0x13:
        data = CamOsMemCalloc(1,0x2f4);
        __memzero(data,0x2f4);
        iVar1 = MI_ISP_IQ_SetDynamicDP(Channel,(MI_ISP_IQ_DYNAMIC_DP_TYPE_t *)data);
        break;
        case 0x14:
        data = CamOsMemCalloc(1,0xcec);
        __memzero(data,0xcec);
        iVar1 = MI_ISP_IQ_SetHSV(Channel,(MI_ISP_IQ_HSV_TYPE_t *)data);
        break;
        case 0x15:
        data = CamOsMemCalloc(1,0x37c);
        __memzero(data,0x37c);
        iVar1 = MI_ISP_IQ_SetWDR(Channel,(MI_ISP_IQ_WDR_TYPE_t *)data);
        break;
        case 0x16:
        data = CamOsMemCalloc(1,0x2f4);
        __memzero(data,0x2f4);
        iVar1 = MI_ISP_IQ_SetRGBIR(Channel,(MI_ISP_IQ_RGBIR_TYPE_t *)data);
        break;
        case 0x17:
        data = CamOsMemCalloc(1,0x4408);
        __memzero(data,0x4408);
        iVar1 = MI_ISP_IQ_SetYUVGamma(Channel,(MI_ISP_IQ_YUVGAMMA_TYPE_t *)data);
        break;
        case 0x19:
        data = CamOsMemCalloc(1,0x1c);
        __memzero(data,0x1c);
        iVar1 = MI_ISP_IQ_SetCOLORTRANS(Channel,(MI_ISP_IQ_COLORTRANS_TYPE_t *)data);
        break;
        case 0x1a:
        data = CamOsMemCalloc(1,0x3c0);
        __memzero(data,0x3c0);
        iVar1 = MI_ISP_IQ_SetHDR(Channel,(MI_ISP_IQ_HDR_TYPE_t *)data);
        break;
        case 0x1b:
        data = CamOsMemCalloc(1,4);
        __memzero(data,4);
        iVar1 = MI_ISP_IQ_SetEffect(Channel,(MI_ISP_IQ_EFFECT_TYPE_t *)data);
        break;
        case 0x1c:
        data = CamOsMemCalloc(1,400);
        __memzero(data,400);
        iVar1 = MI_ISP_IQ_SetPFC(Channel,(MI_ISP_IQ_PFC_TYPE_t *)data);
        break;
        case 0x1d:
        data = CamOsMemCalloc(1,0x118);
        __memzero(data,0x118);
        iVar1 = MI_ISP_IQ_SetNRChroma(Channel,(MI_ISP_IQ_NRChroma_TYPE_t *)data);
        break;
        case 0x1e:
        data = CamOsMemCalloc(1,8);
        __memzero(data,8);
        iVar1 = MI_ISP_IQ_SetDEMOSAIC(Channel,(MI_ISP_IQ_DEMOSAIC_TYPE_t *)data);
        break;
        case 0x1f:
        data = CamOsMemCalloc(1,4);
        __memzero(data,4);
        iVar1 = MI_ISP_IQ_SetNR3D_P1(Channel,(MI_ISP_IQ_NR3D_P1_TYPE_t *)data);
        break;
        case 0x20:
        data = CamOsMemCalloc(1,0x70);
        __memzero(data,0x70);
        iVar1 = MI_ISP_IQ_SetWDRCurveAdv(Channel,(MI_ISP_IQ_WDRCurveAdv_TYPE_t *)data);
        break;
        case 0x23:
        data = CamOsMemCalloc(1,0x24c);
        __memzero(data,0x24c);
        iVar1 = MI_ISP_IQ_SetLSC(Channel,(MI_ISP_IQ_LSC_TYPE_t *)data);
        break;
        case 0x24:
        data = CamOsMemCalloc(1,0x94);
        __memzero(data,0x94);
        iVar1 = MI_ISP_IQ_SetLSC_CTRL(Channel,(MI_ISP_IQ_LSC_CTRL_TYPE_t *)data);
        break;
        case 0x26:
        data = CamOsMemCalloc(1,0x94);
        __memzero(data,0x94);
        iVar1 = MI_ISP_IQ_SetALSC_CTRL(Channel,(MI_ISP_IQ_ALSC_CTRL_TYPE_t *)data);
    }
    CamOsMemRelease(data);
    return iVar1;
}

int MI_ISP_ALGO_API_DisableAllApi(unsigned int Channel)
{
    MI_S32 s32Ret = 0;

    return s32Ret;
}

int MI_ISP_ALGO_API_CmdLoadCaliData(unsigned int Channel, unsigned char *bindata_buf, unsigned int BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 *puVar4;
    void *pData;
    u32 uVar5;
    char *pcVar7;
    int iVar9;
    MI_ISP_API_CALI_FILE_t sCaliFile;

    __memzero(&sCaliFile,0x14);
    sCaliFile = *(MI_ISP_API_CALI_FILE_t *)bindata_buf;
    uVar5 = sCaliFile.u32CaliVer & 0xffff;
    if ((sCaliFile.u32CaliVer & 0xff) < 4)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", __FUNCTION__,sCaliFile.u32CaliVer);
        }
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, Reserved[3] = 0x%08X\n" ,__FUNCTION__,sCaliFile.u32DataSize,sCaliFile.u32Checksum, sCaliFile.u32Reserved[0],sCaliFile.u32Reserved[1]);
        }
    }
    else
    {
        uVar3 = IspLogGetEn();
        uVar1 = sCaliFile.u32Checksum;
        uVar2 = sCaliFile.u32DataSize;
        if ((int)(uVar3 << 0x1f) < 0)
        {
            uVar3 = MI_ISP_API_CRC32(bindata_buf + 0x14,sCaliFile.u32DataSize - 0x14);
            CamOsPrintf("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n" ,__FUNCTION__,sCaliFile.u32CaliVer,uVar2,uVar1,uVar3);
        }
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__,sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
        }
    }
    if ((uVar5 >> 8 == 0) || (uVar5 = MI_ISP_API_CRC32(bindata_buf + 0x14,sCaliFile.u32DataSize - 0x14), sCaliFile.u32Checksum == uVar5))
    {
        uVar5 = IspLogGetEn();
        if ((int)(uVar5 << 0x1f) < 0)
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
            else if (eCaliItem == SS_CALI_ITEM_LSC)
            {
                pcVar7 = " LSC";
            }
            else
            {
                pcVar7 = "UNKNOWN";
                if (eCaliItem == SS_CALI_ITEM_ALSC)
                {
                    pcVar7 = "ALSC";
                }
            }
            CamOsPrintf("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__,pcVar7);
        }
        switch(eCaliItem)
        {
            case SS_CALI_ITEM_AWB:
            puVar4 = CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
            *puVar4 = BIN_BUF_MAX_LEN;
            pData = memcpy(puVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
            uVar5 = 0x240f;
            break;
            case SS_CALI_ITEM_OBC:
            puVar4 = CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
            *puVar4 = BIN_BUF_MAX_LEN;
            pData = memcpy(puVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
            uVar5 = 0x2410;
            break;
            case SS_CALI_ITEM_SDC:
            puVar4 = CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
            *puVar4 = BIN_BUF_MAX_LEN;
            pData = memcpy(puVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
            uVar5 = 0x2414;
            break;
            case SS_CALI_ITEM_ALSC:
            puVar4 = CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
            *puVar4 = BIN_BUF_MAX_LEN;
            pData = memcpy(puVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
            uVar5 = 0x2415;
            break;
            case SS_CALI_ITEM_LSC:
            puVar4 = CamOsMemCalloc(1,BIN_BUF_MAX_LEN + 4);
            *puVar4 = BIN_BUF_MAX_LEN;
            pData = memcpy(puVar4 + 1,bindata_buf,BIN_BUF_MAX_LEN);
            uVar5 = 0x2417;
            break;
            default:
            uVar5 = IspLogGetEn();
            if ((int)(uVar5 << 0x1f) < 0)
            {
                CamOsPrintf("[%s:%d] eCaliItem is not support!\n",__FUNCTION__,0xaab);
            }
            goto LAB_00032f4c;
        }
        iVar9 = MS_CAM_IspApiSet(Channel,uVar5,BIN_BUF_MAX_LEN,pData);
        CamOsMemRelease(puVar4);
    }
    else
    {
        uVar5 = IspLogGetEn();
        if ((int)(uVar5 << 0x1f) < 0)
        {
            CamOsPrintf("[%s] Input calibration data - Checksum error!\n", __FUNCTION__);
        }
LAB_00032f4c:
        iVar9 = -1;
    }
    return iVar9;
}
