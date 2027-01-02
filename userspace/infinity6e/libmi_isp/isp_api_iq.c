#define MI_MODULE_NAME "isp"

#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_3a_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_vpe_datatype.h"
#include "mi_isp.h"
#include "mi_isp_general.h"
#include "mi_isp_iq.h"
#include "mi_isp_api_id.h"
#include "mi_syscall.h"

#define MI_ISP_SETAPI(ApiFuncId, type, data)                                    \
    MI_S32                s32Ret = MI_SUCCESS;                                \
    MI_VPE_IspApiHeader_t stIspApiHeader;                                     \
                                                                              \
    stIspApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);               \
    stIspApiHeader.u32DataLen  = sizeof(type);                                \
    stIspApiHeader.u32CtrlID   = ApiFuncId;                                   \
    stIspApiHeader.u32Channel  = Channel;                                     \
    stIspApiHeader.s32Ret      = 0;                                           \
    stIspApiHeader.s32Ret      = _MI_ISP_SetIspApiData(&stIspApiHeader, data); \
    s32Ret                     = stIspApiHeader.s32Ret;                       \
    return s32Ret

#define MI_ISP_GETAPI(ApiFuncId, type, data)                                    \
    MI_S32                s32Ret = MI_SUCCESS;                                \
    MI_VPE_IspApiHeader_t stIspApiHeader;                                     \
                                                                              \
    stIspApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);               \
    stIspApiHeader.u32DataLen  = sizeof(type);                                \
    stIspApiHeader.u32CtrlID   = ApiFuncId;                                   \
    stIspApiHeader.u32Channel  = Channel;                                     \
    stIspApiHeader.s32Ret      = 0;                                           \
    stIspApiHeader.s32Ret      = _MI_ISP_GetIspApiData(&stIspApiHeader, data); \
    s32Ret                     = stIspApiHeader.s32Ret;                       \
    return s32Ret

#define MI_ISP_CALL_SETAPI(func, type)           \
    MI_S32 s32Ret  = MI_SUCCESS;                 \
    type  *stParam = calloc(1, sizeof(type));    \
                                                 \
    memcpy(stParam, *param_ary, sizeof(type));   \
    s32Ret = func(Channel, stParam);             \
    free(stParam);                               \
    return s32Ret

#define MI_ISP_SET_PARAM(func, type)                                                \
    if (ApiLen != sizeof(type))                                               \
    {                                                                         \
        printf("[%s][%s] APIID:%d error param \n", "pudding/isp_api_iq.c", __FUNCTION__, ApiId); \
        break;                                                                \
    }                                                                         \
    ret = func(Channel, (type *)pApiBuf)

#define MI_ISP_GET_PARAM(func, type) \
    *ApiLen = sizeof(type);    \
    ret     = func(Channel, (type *)pApiBuf)

MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len)
{
    MI_U32 i = 0;
    MI_U32 crc = -1;

    for (i = 0; i < len; i++)
    {
        crc -= data[i];
    }
    return ~crc;
}

MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_VERSION_INFO, MI_ISP_IQ_VERSION_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_VERSION_INFO, MI_ISP_IQ_VERSION_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_PARAM_INIT_STATUS, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_FAST_MODE, MI_ISP_IQ_FAST_MODE_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_FAST_MODE, MI_ISP_IQ_FAST_MODE_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_COLORTOGRAY, MI_ISP_IQ_COLORTOGRAY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_COLORTOGRAY, MI_ISP_IQ_COLORTOGRAY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_CONTRAST, MI_ISP_IQ_CONTRAST_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_CONTRAST, MI_ISP_IQ_CONTRAST_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_LIGHTNESS, MI_ISP_IQ_LIGHTNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_LIGHTNESS, MI_ISP_IQ_LIGHTNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_BRIGHTNESS, MI_ISP_IQ_BRIGHTNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_BRIGHTNESS, MI_ISP_IQ_BRIGHTNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_RGBGAMMA, MI_ISP_IQ_RGBGAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_RGBGAMMA, MI_ISP_IQ_RGBGAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_YUVGAMMA, MI_ISP_IQ_YUVGAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_YUVGAMMA, MI_ISP_IQ_YUVGAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_ADAPTIVE_GAMMA, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 Channel, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_ADAPTIVE_GAMMA, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_SATURATION, MI_ISP_IQ_SATURATION_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_SATURATION, MI_ISP_IQ_SATURATION_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DEFOG, MI_ISP_IQ_DEFOG_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DEFOG, MI_ISP_IQ_DEFOG_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_CCM, MI_ISP_IQ_RGBMATRIX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_CCM, MI_ISP_IQ_RGBMATRIX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_ANTI_FALSE_COLOR, MI_ISP_IQ_FALSECOLOR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_ANTI_FALSE_COLOR, MI_ISP_IQ_FALSECOLOR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR3D, MI_ISP_IQ_NR3D_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR3D, MI_ISP_IQ_NR3D_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR3D_P1, MI_ISP_IQ_NR3D_P1_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR3D_P1, MI_ISP_IQ_NR3D_P1_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_DESPIKE, MI_ISP_IQ_NRDESPIKE_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_DESPIKE, MI_ISP_IQ_NRDESPIKE_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_LUMA, MI_ISP_IQ_NRLUMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_LUMA, MI_ISP_IQ_NRLUMA_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_CHROMA, MI_ISP_IQ_NRChroma_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_CHROMA, MI_ISP_IQ_NRChroma_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_SHARPNESS, MI_ISP_IQ_SHARPNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_SHARPNESS, MI_ISP_IQ_SHARPNESS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_CROSSTALK, MI_ISP_IQ_CROSSTALK_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_CROSSTALK, MI_ISP_IQ_CROSSTALK_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_BLACK_LEVEL, MI_ISP_IQ_OBC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_BLACK_LEVEL, MI_ISP_IQ_OBC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_BLACK_LEVEL_P1, MI_ISP_IQ_OBC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_BLACK_LEVEL_P1, MI_ISP_IQ_OBC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_WDR, MI_ISP_IQ_WDR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_WDR, MI_ISP_IQ_WDR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_WDR_FC_CURVE, MI_ISP_IQ_WDRCurveAdv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_WDR_FC_CURVE, MI_ISP_IQ_WDRCurveAdv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_WDR_FC_CURVE_FULL, MI_ISP_IQ_WDRCurveFull_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetWDRCurveFull(MI_U32 Channel, MI_ISP_IQ_WDRCurveFull_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_WDR_FC_CURVE_FULL, MI_ISP_IQ_WDRCurveFull_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DEFECT_PIXEL, MI_ISP_IQ_DYNAMIC_DP_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DEFECT_PIXEL, MI_ISP_IQ_DYNAMIC_DP_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDynamicDP_CLUSTER(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_HSV, MI_ISP_IQ_HSV_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_HSV, MI_ISP_IQ_HSV_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_RGBIR, MI_ISP_IQ_RGBIR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_RGBIR, MI_ISP_IQ_RGBIR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_FPN, MI_ISP_IQ_FPN_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_FPN, MI_ISP_IQ_FPN_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_PFC, MI_ISP_IQ_PFC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_PFC, MI_ISP_IQ_PFC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DM, MI_ISP_IQ_DEMOSAIC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DM, MI_ISP_IQ_DEMOSAIC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_R2Y, MI_ISP_IQ_R2Y_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_R2Y, MI_ISP_IQ_R2Y_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_COLOR_TRANSFORM, MI_ISP_IQ_COLORTRANS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_COLOR_TRANSFORM, MI_ISP_IQ_COLORTRANS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_HDR, MI_ISP_IQ_HDR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_HDR, MI_ISP_IQ_HDR_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_EFFECT, MI_ISP_IQ_EFFECT_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_EFFECT, MI_ISP_IQ_EFFECT_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_SYS_MCNR_MEMORY, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_SYS_MCNR_MEMORY, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_LSC, MI_ISP_IQ_LSC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_LSC, MI_ISP_IQ_LSC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_LSC_CTRL, MI_ISP_IQ_LSC_CTRL_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetLSC_CTRL(MI_U32 Channel, MI_ISP_IQ_LSC_CTRL_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_LSC_CTRL, MI_ISP_IQ_LSC_CTRL_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_ALSC, MI_ISP_IQ_ALSC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetALSC(MI_U32 Channel, MI_ISP_IQ_ALSC_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_ALSC, MI_ISP_IQ_ALSC_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_ALSC_CTRL, MI_ISP_IQ_ALSC_CTRL_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetALSC_CTRL(MI_U32 Channel, MI_ISP_IQ_ALSC_CTRL_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_ALSC_CTRL, MI_ISP_IQ_ALSC_CTRL_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_LUMA_ADV, MI_ISP_IQ_NRLuma_Adv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRLuma_Adv(MI_U32 Channel, MI_ISP_IQ_NRLuma_Adv_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_LUMA_ADV, MI_ISP_IQ_NRLuma_Adv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_CHROMA_ADV, MI_ISP_IQ_NRChroma_Adv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Adv(MI_U32 Channel, MI_ISP_IQ_NRChroma_Adv_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_CHROMA_ADV, MI_ISP_IQ_NRChroma_Adv_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR2D_CHROMA_PRE, MI_ISP_IQ_NRChroma_Pre_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNRChroma_Pre(MI_U32 Channel, MI_ISP_IQ_NRChroma_Pre_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR2D_CHROMA_PRE, MI_ISP_IQ_NRChroma_Pre_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_PFC_EX, MI_ISP_IQ_PFC_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetPFC_EX(MI_U32 Channel, MI_ISP_IQ_PFC_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_PFC_EX, MI_ISP_IQ_PFC_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_HDR_EX, MI_ISP_IQ_HDR_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetHDR_EX(MI_U32 Channel, MI_ISP_IQ_HDR_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_HDR_EX, MI_ISP_IQ_HDR_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_SHP_EX, MI_ISP_IQ_SHARPNESS_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetSHP_EX(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_SHP_EX, MI_ISP_IQ_SHARPNESS_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_NR_3D_EX, MI_ISP_IQ_NR3D_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetNR3D_EX(MI_U32 Channel, MI_ISP_IQ_NR3D_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_NR_3D_EX, MI_ISP_IQ_NR3D_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_PARAM_MODE, MI_ISP_IQ_PARAM_MODE_e, data);
}

MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_PARAM_MODE, MI_ISP_IQ_PARAM_MODE_e, data);
}

MI_S32 MI_ISP_IQ_GetIQind(MI_U32 Channel, MI_ISP_IQ_INDEX_e *data)
{
    MI_ISP_GETAPI(ID_API_MAINTOOL_IQ_INDEX, MI_ISP_IQ_INDEX_e, data);
}

MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_MAINTOOL_BYPASS, MI_ISP_API_BYPASS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_MAINTOOL_BYPASS, MI_ISP_API_BYPASS_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_QueryCCMInfo(MI_U32 Channel, MI_ISP_IQ_CCM_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_QUERY_CCM_INFO, MI_ISP_IQ_CCM_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DUMMY, MI_ISP_IQ_DUMMY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDUMMY(MI_U32 Channel, MI_ISP_IQ_DUMMY_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DUMMY, MI_ISP_IQ_DUMMY_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_DUMMY_EX, MI_ISP_IQ_DUMMY_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetDUMMY_EX(MI_U32 Channel, MI_ISP_IQ_DUMMY_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_DUMMY_EX, MI_ISP_IQ_DUMMY_EX_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_IQ_TEMP, MI_ISP_IQ_TEMP_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetTEMP(MI_U32 Channel, MI_ISP_IQ_TEMP_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_TEMP, MI_ISP_IQ_TEMP_TYPE_t, data);
}

MI_S32 MI_ISP_IQ_GetTEMP_INFO(MI_U32 Channel, MI_ISP_IQ_TEMP_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_IQ_TEMP_INFO, MI_ISP_IQ_TEMP_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_HIST_WEIGHT_Y, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t, data);
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_QUERY_EXPOSURE_INFO, MI_ISP_AE_EXPO_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_EV_COMP, MI_ISP_AE_EV_COMP_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_EV_COMP, MI_ISP_AE_EV_COMP_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_EXPO_MODE, MI_ISP_AE_MODE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_EXPO_MODE, MI_ISP_AE_MODE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_MANUAL_EXPO, MI_ISP_AE_EXPO_VALUE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_MANUAL_EXPO, MI_ISP_AE_EXPO_VALUE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_MANUAL_EXPO_SHORT, MI_ISP_AE_EXPO_VALUE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_MANUAL_EXPO_SHORT, MI_ISP_AE_EXPO_VALUE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_STATE, MI_ISP_SM_STATE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_GetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_STATE, MI_ISP_SM_STATE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_TARGET, MI_ISP_AE_INTP_LUT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_TARGET, MI_ISP_AE_INTP_LUT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_CONVERGE, MI_ISP_AE_CONV_CONDITON_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_CONVERGE, MI_ISP_AE_CONV_CONDITON_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_EXPOSURE_LIMIT, MI_ISP_AE_EXPO_LIMIT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_EXPOSURE_LIMIT, MI_ISP_AE_EXPO_LIMIT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, MI_ISP_AE_EXPO_TABLE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, MI_ISP_AE_EXPO_TABLE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, MI_ISP_AE_EXPO_TABLE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, MI_ISP_AE_EXPO_TABLE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_WINDOW_WGT_MODE, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_WINDOW_WGT_MODE, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e, data);
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_WINDOW_WGT, MI_ISP_AE_WIN_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_WINDOW_WGT, MI_ISP_AE_WIN_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_FLICKER, MI_ISP_AE_FLICKER_TYPE_e, data);
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_FLICKER, MI_ISP_AE_FLICKER_TYPE_e, data);
}

MI_S32 MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_FLICKER_EX, MI_ISP_AE_FLICKER_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetFlickerEX(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_FLICKER_EX, MI_ISP_AE_FLICKER_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 Channel, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_QUERY_FLICKER_EX_INFO, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_STRATEGY, MI_ISP_AE_STRATEGY_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_STRATEGY, MI_ISP_AE_STRATEGY_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_STRATEGY_EX, MI_ISP_AE_STRATEGY_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetStrategyEX(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_STRATEGY_EX, MI_ISP_AE_STRATEGY_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AE_QueryStrategyEXInfo(MI_U32 Channel, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_RGBIRExposureAttr, MI_ISP_AE_RGBIR_AE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_RGBIRExposureAttr, MI_ISP_AE_RGBIR_AE_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_HDR, MI_ISP_AE_HDR_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_HDR, MI_ISP_AE_HDR_TYPE_t, data);
}

MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AE_STABILIZER, MI_ISP_AE_STABILIZER_TYPE_t, data);
}

MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 Channel, MI_ISP_AE_STABILIZER_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AE_STABILIZER, MI_ISP_AE_STABILIZER_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO, MI_ISP_AWB_QUERY_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_ATTR, MI_ISP_AWB_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_ATTR, MI_ISP_AWB_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_ATTR_EX, MI_ISP_AWB_ATTR_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_ATTR_EX, MI_ISP_AWB_ATTR_EX_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_MULTI_LS_ATTR, MI_ISP_AWB_MULTILS_LS_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_MULTI_LS_ATTR, MI_ISP_AWB_MULTILS_LS_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_CT_WEIGHT, MI_ISP_AWB_CT_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_CT_WEIGHT, MI_ISP_AWB_CT_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_PLUGIN_WBCT, MI_ISP_AWB_CT_CALI_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_PLUGIN_WBCT, MI_ISP_AWB_CT_CALI_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetCurCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_PLUGIN_CUR_WBCT, MI_ISP_AWB_CUR_CT_CALI_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_PLUGIN_AWBCTStats, MI_ISP_AWB_CT_STATISTICS_TYPE_t, data);
}

MI_S32 MI_ISP_AWB_GetHWStats_Cus(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AWB_HW_AVG_STATS, MI_ISP_AWB_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_AWB_HW_STATISTICS_t *pAWBHWstatic = NULL;

    pAWBHWstatic = calloc(34568, 1);
    s32Ret = MI_ISP_AWB_GetHWStats_Cus(Channel, pAWBHWstatic);
    memcpy(data, pAWBHWstatic->nAvg, sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t));
    free(pAWBHWstatic);
    return s32Ret;
}

MI_S32 MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_CTMWB, MI_ISP_AWB_CTMWB_PARAM_t, data);
}

MI_S32 MI_ISP_AWB_GetCTMwbAttr(MI_U32 Channel, MI_ISP_AWB_CTMWB_PARAM_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_CTMWB, MI_ISP_AWB_CTMWB_PARAM_t, data);
}

MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_SPECIALCASE, MI_ISP_AWB_SpecialCaseType_t, data);
}

MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_SPECIALCASE, MI_ISP_AWB_SpecialCaseType_t, data);
}

MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO, MI_ISP_AWB_SpecialCaseInfoType_t, data);
}

MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AWB_STABILIZER, MI_ISP_AWB_STABILIZER_PARAM_t, data);
}

MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 Channel, MI_ISP_AWB_STABILIZER_PARAM_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_STABILIZER, MI_ISP_AWB_STABILIZER_PARAM_t, data);
}

MI_S32 MI_ISP_AWB_GetStabilizerInfo(MI_U32 Channel, MI_ISP_AWB_STABILIZER_INFO_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AWB_STABILIZER_INFO, MI_ISP_AWB_STABILIZER_INFO_t, data);
}

MI_S32 MI_ISP_AF_QueryInfo(MI_U32 Channel, MI_ISP_AF_QUERY_INFO_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_QUERY_FOCUS_INFO, MI_ISP_AF_QUERY_INFO_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_HW_ROI_MODE, MI_ISP_AF_HW_ROI_MODE_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetHWRoiMode(MI_U32 Channel, MI_ISP_AF_HW_ROI_MODE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_HW_ROI_MODE, MI_ISP_AF_HW_ROI_MODE_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_HW_WIN, MI_ISP_AF_HW_WIN_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetHWWin(MI_U32 Channel, MI_ISP_AF_HW_WIN_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_HW_WIN, MI_ISP_AF_HW_WIN_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_HW_FILTER_ATTR, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetHWFilterAttr(MI_U32 Channel, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_HW_FILTER_ATTR, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_HW_FILTERSQ, MI_ISP_AF_HW_FILTERSQ_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetHWFilterSq(MI_U32 Channel, MI_ISP_AF_HW_FILTERSQ_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_HW_FILTERSQ, MI_ISP_AF_HW_FILTERSQ_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_ATTR, MI_ISP_AF_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetAttr(MI_U32 Channel, MI_ISP_AF_ATTR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_ATTR, MI_ISP_AF_ATTR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_MOTOR, MI_ISP_AF_MOTOR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetMotor(MI_U32 Channel, MI_ISP_AF_MOTOR_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_MOTOR, MI_ISP_AF_MOTOR_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_ACC_WEIGHT, MI_ISP_AF_ACC_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 Channel, MI_ISP_AF_ACC_WEIGHT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_ACC_WEIGHT, MI_ISP_AF_ACC_WEIGHT_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_ONESHOT, MI_ISP_AF_ONESHOT_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetOneShot(MI_U32 Channel, MI_ISP_AF_ONESHOT_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_ONESHOT, MI_ISP_AF_ONESHOT_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_SCENE_CHANGE, MI_ISP_AF_SCENE_CHANGE_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 Channel, MI_ISP_AF_SCENE_CHANGE_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_SCENE_CHANGE, MI_ISP_AF_SCENE_CHANGE_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_SEARCH_START, MI_ISP_AF_SEARCH_START_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 Channel, MI_ISP_AF_SEARCH_START_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_SEARCH_START, MI_ISP_AF_SEARCH_START_TYPE_t, data);
}

MI_S32 MI_ISP_AF_SetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_ISP_SETAPI(ID_API_ISP_AF_SEARCH, MI_ISP_AF_SEARCH_TYPE_t, data);
}

MI_S32 MI_ISP_AF_GetSearch(MI_U32 Channel, MI_ISP_AF_SEARCH_TYPE_t *data)
{
    MI_ISP_GETAPI(ID_API_ISP_AF_SEARCH, MI_ISP_AF_SEARCH_TYPE_t, data);
}

MI_S32 MI_ISP_ALGO_SET_ALL(int Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetVersionInfo, MI_ISP_IQ_VERSION_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetFastMode, MI_ISP_IQ_FAST_MODE_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetColorToGray, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetContrast, MI_ISP_IQ_CONTRAST_TYPE_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetBrightness, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetLightness, MI_ISP_IQ_LIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetRGBGamma, MI_ISP_IQ_RGBGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetYUVGamma, MI_ISP_IQ_YUVGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetSaturation, MI_ISP_IQ_SATURATION_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDefog, MI_ISP_IQ_DEFOG_TYPE_t);
            break;
        case ID_API_ISP_IQ_CCM:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetRGBMatrix, MI_ISP_IQ_RGBMATRIX_TYPE_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetFalseColor, MI_ISP_IQ_FALSECOLOR_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNR3D, MI_ISP_IQ_NR3D_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRDeSpike, MI_ISP_IQ_NRDESPIKE_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRLuma, MI_ISP_IQ_NRLUMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRChroma, MI_ISP_IQ_NRChroma_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetSharpness, MI_ISP_IQ_SHARPNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetCrossTalk, MI_ISP_IQ_CROSSTALK_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetOBC, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetOBC_P1, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetWDR, MI_ISP_IQ_WDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDynamicDP, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
            break;
        case ID_API_ISP_IQ_HSV:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetHSV, MI_ISP_IQ_HSV_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetRGBIR, MI_ISP_IQ_RGBIR_TYPE_t);
            break;
        case ID_API_ISP_IQ_FPN:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetFPN, MI_ISP_IQ_FPN_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetPFC, MI_ISP_IQ_PFC_TYPE_t);
            break;
        case ID_API_ISP_IQ_DM:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDEMOSAIC, MI_ISP_IQ_DEMOSAIC_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetCOLORTRANS, MI_ISP_IQ_COLORTRANS_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetHDR, MI_ISP_IQ_HDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_EFFECT:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetEffect, MI_ISP_IQ_EFFECT_TYPE_t);
            break;
        case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetEnSysMcnrMemory, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetLSC, MI_ISP_IQ_LSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetIQMode, MI_ISP_IQ_PARAM_MODE_e);
            break;
        case ID_API_ISP_IQ_NR3D_P1:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNR3D_P1, MI_ISP_IQ_NR3D_P1_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetWDRCurveAdv, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
            break;
        case ID_API_ISP_IQ_R2Y:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetR2Y, MI_ISP_IQ_R2Y_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetALSC, MI_ISP_IQ_ALSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetLSC_CTRL, MI_ISP_IQ_LSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetALSC_CTRL, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDynamicDP_CLUSTER, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRLuma_Adv, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRChroma_Adv, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetPFC_EX, MI_ISP_IQ_PFC_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetHDR_EX, MI_ISP_IQ_HDR_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetSHP_EX, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNR3D_EX, MI_ISP_IQ_NR3D_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDUMMY, MI_ISP_IQ_DUMMY_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetDUMMY_EX, MI_ISP_IQ_DUMMY_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetWDRCurveFull, MI_ISP_IQ_WDRCurveFull_TYPE_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetAdaptiveGamma, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetNRChroma_Pre, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            MI_ISP_SET_PARAM(MI_ISP_IQ_SetTEMP, MI_ISP_IQ_TEMP_TYPE_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetEVComp, MI_ISP_AE_EV_COMP_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetExpoMode, MI_ISP_AE_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetManualExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STATE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetState, MI_ISP_SM_STATE_TYPE_e);
            break;
        case ID_API_ISP_AE_TARGET:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetTarget, MI_ISP_AE_INTP_LUT_TYPE_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetConverge, MI_ISP_AE_CONV_CONDITON_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetExposureLimit, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetPlainLongExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetPlainShortExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetWinWgtType, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetWinWgt, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetFlicker, MI_ISP_AE_FLICKER_TYPE_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetFlickerEX, MI_ISP_AE_FLICKER_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetStrategy, MI_ISP_AE_STRATEGY_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetStrategyEX, MI_ISP_AE_STRATEGY_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetRGBIRAE, MI_ISP_AE_RGBIR_AE_TYPE_t);
            break;
        case ID_API_ISP_AE_HDR:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetHDR, MI_ISP_AE_HDR_TYPE_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetManualShortExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            MI_ISP_SET_PARAM(MI_ISP_AE_SetStabilizer, MI_ISP_AE_STABILIZER_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetAttr, MI_ISP_AWB_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetAttrEx, MI_ISP_AWB_ATTR_EX_TYPE_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetMultiLSAttr, MI_ISP_AWB_MULTILS_LS_TYPE_t);
            break;
        case ID_API_ISP_AWB_CT_WEIGHT:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetCTWeight, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetCTMwbAttr, MI_ISP_AWB_CTMWB_PARAM_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetStabilizer, MI_ISP_AWB_STABILIZER_PARAM_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AF_HW_ROI_MODE:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetHWRoiMode, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetHWWin, MI_ISP_AF_HW_WIN_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetHWFilterAttr, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetHWFilterSq, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
            break;
        case ID_API_ISP_AF_ATTR:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetAttr, MI_ISP_AF_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetMotor, MI_ISP_AF_MOTOR_TYPE_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetAccWeight, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetOneShot, MI_ISP_AF_ONESHOT_TYPE_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetSceneChange, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetSearchStart, MI_ISP_AF_SEARCH_START_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            MI_ISP_SET_PARAM(MI_ISP_AF_SetSearch, MI_ISP_AF_SEARCH_TYPE_t);
            break;
        case ID_API_CALIBRATION_30_ApplyAWB:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_AWB);
            break;
        case ID_API_CALIBRATION_30_ApplyOBC:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_OBC);
            break;
        case ID_API_CALIBRATION_30_ApplySDC:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_SDC);
            break;
        case ID_API_CALIBRATION_30_ApplyALSC:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_ALSC);
            break;
        case ID_API_CALIBRATION_30_ApplyLSC:
            ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, pApiBuf, ApiLen, SS_CALI_ITEM_LSC);
            break;
        case ID_API_PLUGIN_WBCT:
            MI_ISP_SET_PARAM(MI_ISP_AWB_SetCTCaliAttr, MI_ISP_AWB_CT_CALI_TYPE_t);
            break;
        case ID_API_MAINTOOL_BYPASS:
            break;
        default:
            break;
    }
    return ret;
}

MI_S32 MI_ISP_ALGO_GET_ALL(int Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetVersionInfo, MI_ISP_IQ_VERSION_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_INIT_STATUS:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetParaInitStatus, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetFastMode, MI_ISP_IQ_FAST_MODE_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetColorToGray, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetContrast, MI_ISP_IQ_CONTRAST_TYPE_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetBrightness, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetLightness, MI_ISP_IQ_LIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetRGBGamma, MI_ISP_IQ_RGBGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetYUVGamma, MI_ISP_IQ_YUVGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetSaturation, MI_ISP_IQ_SATURATION_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDefog, MI_ISP_IQ_DEFOG_TYPE_t);
            break;
        case ID_API_ISP_IQ_CCM:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetRGBMatrix, MI_ISP_IQ_RGBMATRIX_TYPE_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetFalseColor, MI_ISP_IQ_FALSECOLOR_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNR3D, MI_ISP_IQ_NR3D_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRDeSpike, MI_ISP_IQ_NRDESPIKE_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRLuma, MI_ISP_IQ_NRLUMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRChroma, MI_ISP_IQ_NRChroma_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetSharpness, MI_ISP_IQ_SHARPNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetCrossTalk, MI_ISP_IQ_CROSSTALK_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetOBC, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetOBC_P1, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetWDR, MI_ISP_IQ_WDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDynamicDP, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
            break;
        case ID_API_ISP_IQ_HSV:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetHSV, MI_ISP_IQ_HSV_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetRGBIR, MI_ISP_IQ_RGBIR_TYPE_t);
            break;
        case ID_API_ISP_IQ_FPN:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetFPN, MI_ISP_IQ_FPN_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetPFC, MI_ISP_IQ_PFC_TYPE_t);
            break;
        case ID_API_ISP_IQ_DM:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDEMOSAIC, MI_ISP_IQ_DEMOSAIC_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetCOLORTRANS, MI_ISP_IQ_COLORTRANS_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetHDR, MI_ISP_IQ_HDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_EFFECT:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetEffect, MI_ISP_IQ_EFFECT_TYPE_t);
            break;
        case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetEnSysMcnrMemory, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetLSC, MI_ISP_IQ_LSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetIQMode, MI_ISP_IQ_PARAM_MODE_e);
            break;
        case ID_API_ISP_IQ_NR3D_P1:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNR3D_P1, MI_ISP_IQ_NR3D_P1_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetWDRCurveAdv, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
            break;
        case ID_API_ISP_IQ_R2Y:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetR2Y, MI_ISP_IQ_R2Y_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetALSC, MI_ISP_IQ_ALSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetLSC_CTRL, MI_ISP_IQ_LSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetALSC_CTRL, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDynamicDP_CLUSTER, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
            break;
        case ID_API_ISP_IQ_QUERY_CCM_INFO:
            MI_ISP_GET_PARAM(MI_ISP_IQ_QueryCCMInfo, MI_ISP_IQ_CCM_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRLuma_Adv, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRChroma_Adv, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetPFC_EX, MI_ISP_IQ_PFC_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetHDR_EX, MI_ISP_IQ_HDR_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetSHP_EX, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNR3D_EX, MI_ISP_IQ_NR3D_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDUMMY, MI_ISP_IQ_DUMMY_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetDUMMY_EX, MI_ISP_IQ_DUMMY_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetWDRCurveFull, MI_ISP_IQ_WDRCurveFull_TYPE_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetAdaptiveGamma, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetNRChroma_Pre, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetTEMP, MI_ISP_IQ_TEMP_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP_INFO:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetTEMP_INFO, MI_ISP_IQ_TEMP_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_HIST_WEIGHT_Y:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetHistoWghtY, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_EXPOSURE_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AE_QueryExposureInfo, MI_ISP_AE_EXPO_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetEVComp, MI_ISP_AE_EV_COMP_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetExpoMode, MI_ISP_AE_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetManualExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STATE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetState, MI_ISP_SM_STATE_TYPE_e);
            break;
        case ID_API_ISP_AE_TARGET:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetTarget, MI_ISP_AE_INTP_LUT_TYPE_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetConverge, MI_ISP_AE_CONV_CONDITON_TYPE_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetExposureLimit, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetPlainLongExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetPlainShortExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetWinWgtType, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetWinWgt, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetFlicker, MI_ISP_AE_FLICKER_TYPE_e);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetFlickerEX, MI_ISP_AE_FLICKER_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_FLICKER_EX_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AE_QueryFlickerInfo, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetStrategy, MI_ISP_AE_STRATEGY_TYPE_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetStrategyEX, MI_ISP_AE_STRATEGY_EX_TYPE_t);
            break;
        case ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AE_QueryStrategyEXInfo, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetRGBIRAE, MI_ISP_AE_RGBIR_AE_TYPE_t);
            break;
        case ID_API_ISP_AE_HDR:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetHDR, MI_ISP_AE_HDR_TYPE_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetManualShortExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            MI_ISP_GET_PARAM(MI_ISP_AE_GetStabilizer, MI_ISP_AE_STABILIZER_TYPE_t);
            break;
        case ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AWB_QueryInfo, MI_ISP_AWB_QUERY_INFO_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetAttr, MI_ISP_AWB_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetAttrEx, MI_ISP_AWB_ATTR_EX_TYPE_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetMultiLSAttr, MI_ISP_AWB_MULTILS_LS_TYPE_t);
            break;
        case ID_API_ISP_AWB_CT_WEIGHT:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetCTWeight, MI_ISP_AWB_CT_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetCTMwbAttr, MI_ISP_AWB_CTMWB_PARAM_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetStabilizer, MI_ISP_AWB_STABILIZER_PARAM_t);
            break;
        case ID_API_ISP_AWB_STABILIZER_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetStabilizerInfo, MI_ISP_AWB_STABILIZER_INFO_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AWB_QuerySpecialCaseInfo, MI_ISP_AWB_SpecialCaseInfoType_t);
            break;
        case ID_API_ISP_AF_QUERY_FOCUS_INFO:
            MI_ISP_GET_PARAM(MI_ISP_AF_QueryInfo, MI_ISP_AF_QUERY_INFO_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_ROI_MODE:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetHWRoiMode, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetHWWin, MI_ISP_AF_HW_WIN_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetHWFilterAttr, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetHWFilterSq, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
            break;
        case ID_API_ISP_AF_ATTR:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetAttr, MI_ISP_AF_ATTR_TYPE_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetMotor, MI_ISP_AF_MOTOR_TYPE_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetAccWeight, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetOneShot, MI_ISP_AF_ONESHOT_TYPE_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetSceneChange, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetSearchStart, MI_ISP_AF_SEARCH_START_TYPE_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            MI_ISP_GET_PARAM(MI_ISP_AF_GetSearch, MI_ISP_AF_SEARCH_TYPE_t);
            break;
        case ID_API_PLUGIN_WBCT:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetCTCaliAttr, MI_ISP_AWB_CT_CALI_TYPE_t);
            break;
        case ID_API_PLUGIN_CUR_WBCT:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetCurCTCaliAttr, MI_ISP_AWB_CUR_CT_CALI_TYPE_t);
            break;
        case ID_API_PLUGIN_AWBCTStats:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetCTStats, MI_ISP_AWB_CT_STATISTICS_TYPE_t);
            break;
        case ID_API_PLUGIN_AWBHWStats:
            MI_ISP_GET_PARAM(MI_ISP_AWB_GetHWStats, MI_ISP_AWB_HW_STATISTICS_TYPE_t);
            break;
        case ID_API_MAINTOOL_IQ_INDEX:
            MI_ISP_GET_PARAM(MI_ISP_IQ_GetIQind, MI_ISP_IQ_INDEX_e);
        default:
            break;
    }
    return ret;
}

MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetEVComp, MI_ISP_AE_EV_COMP_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_AE_MODE_TYPE_e *stParam = calloc(1, 4);

    *stParam = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_AE_SetExpoMode(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetManualExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetManualShortExpo, MI_ISP_AE_EXPO_VALUE_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetState(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_SM_STATE_TYPE_e *stParam = calloc(1, 4);

    *stParam = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_AE_SetState(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetTarget, MI_ISP_AE_INTP_LUT_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetConverge, MI_ISP_AE_CONV_CONDITON_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetExposureLimit, MI_ISP_AE_EXPO_LIMIT_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetPlainLongExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetPlainShortExpoTable, MI_ISP_AE_EXPO_TABLE_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetWinWgt, MI_ISP_AE_WIN_WEIGHT_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_AE_FLICKER_TYPE_e *stParam = calloc(1, 4);

    *stParam = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_AE_SetFlicker(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_AE_SetFlickerEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetFlickerEX, MI_ISP_AE_FLICKER_EX_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetRGBIRAE, MI_ISP_AE_RGBIR_AE_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetHDR, MI_ISP_AE_HDR_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetStrategy, MI_ISP_AE_STRATEGY_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetStrategyEX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetStrategyEX, MI_ISP_AE_STRATEGY_EX_TYPE_t);
}

MI_S32 call_MI_ISP_AE_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AE_SetStabilizer, MI_ISP_AE_STABILIZER_TYPE_t);
}

MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetAttr, MI_ISP_AWB_ATTR_TYPE_t);
}

MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetAttrEx, MI_ISP_AWB_ATTR_EX_TYPE_t);
}

MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetMultiLSAttr, MI_ISP_AWB_MULTILS_LS_TYPE_t);
}

MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetCTCaliAttr, MI_ISP_AWB_CT_CALI_TYPE_t);
}

MI_S32 call_MI_ISP_AWB_SetCTMwbAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_AWB_CTMWB_PARAM_t *stParam = calloc(1, 4);

    stParam->u32CT = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_AWB_SetCTMwbAttr(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_AWB_SetStabilizer(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetStabilizer, MI_ISP_AWB_STABILIZER_PARAM_t);
}

MI_S32 call_MI_ISP_AF_SetHWRoiMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetHWRoiMode, MI_ISP_AF_HW_ROI_MODE_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetHWWin(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetHWWin, MI_ISP_AF_HW_WIN_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetHWFilterAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetHWFilterAttr, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetHWFilterSq(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetHWFilterSq, MI_ISP_AF_HW_FILTERSQ_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetAttr, MI_ISP_AF_ATTR_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetMotor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetMotor, MI_ISP_AF_MOTOR_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetAccWeight(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetAccWeight, MI_ISP_AF_ACC_WEIGHT_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetOneShot(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetOneShot, MI_ISP_AF_ONESHOT_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetSceneChange(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetSceneChange, MI_ISP_AF_SCENE_CHANGE_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetSearchStart(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetSearchStart, MI_ISP_AF_SEARCH_START_TYPE_t);
}

MI_S32 call_MI_ISP_AF_SetSearch(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AF_SetSearch, MI_ISP_AF_SEARCH_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_FPN_TYPE_t *stParam = calloc(1, 4);

    stParam->bEnable = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_IQ_SetFPN(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDynamicDP, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetDynamicDP_CLUSTER(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDynamicDP_CLUSTER, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetCrossTalk, MI_ISP_IQ_CROSSTALK_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetFalseColor, MI_ISP_IQ_FALSECOLOR_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetOBC, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetOBC_P1, MI_ISP_IQ_OBC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNRDeSpike, MI_ISP_IQ_NRDESPIKE_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNRLuma, MI_ISP_IQ_NRLUMA_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNRChroma, MI_ISP_IQ_NRChroma_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNR3D, MI_ISP_IQ_NR3D_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_NR3D_P1_TYPE_t *stParam = calloc(1, 4);

    stParam->bEnable = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_IQ_SetNR3D_P1(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetRGBMatrix, MI_ISP_IQ_RGBMATRIX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetHSV, MI_ISP_IQ_HSV_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetRGBGamma, MI_ISP_IQ_RGBGAMMA_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetAdaptiveGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetAdaptiveGamma, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetBrightness, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetLightness, MI_ISP_IQ_LIGHTNESS_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetContrast, MI_ISP_IQ_CONTRAST_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_COLORTOGRAY_TYPE_t *stParam = calloc(1, 4);

    stParam->bEnable = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_IQ_SetColorToGray(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetSharpness, MI_ISP_IQ_SHARPNESS_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetSaturation, MI_ISP_IQ_SATURATION_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetPFC, MI_ISP_IQ_PFC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetYUVGamma, MI_ISP_IQ_YUVGAMMA_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetWDR, MI_ISP_IQ_WDR_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetWDRCurveAdv, MI_ISP_IQ_WDRCurveAdv_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetWDRCurveFull(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetWDRCurveFull, MI_ISP_IQ_WDRCurveFull_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetHDR, MI_ISP_IQ_HDR_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetCOLORTRANS, MI_ISP_IQ_COLORTRANS_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetRGBIR, MI_ISP_IQ_RGBIR_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetLSC, MI_ISP_IQ_LSC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetLSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetLSC_CTRL, MI_ISP_IQ_LSC_CTRL_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetALSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetALSC, MI_ISP_IQ_ALSC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetALSC_CTRL(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetALSC_CTRL, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDefog, MI_ISP_IQ_DEFOG_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDEMOSAIC, MI_ISP_IQ_DEMOSAIC_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetR2Y, MI_ISP_IQ_R2Y_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRLuma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNRLuma_Adv, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Adv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNRChroma_Adv, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNRChroma_Pre(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_NRChroma_Pre_TYPE_t *stParam = calloc(1, 4);

    stParam->bEnable = *(MI_U32 *)((*param_ary));
    s32Ret = MI_ISP_IQ_SetNRChroma_Pre(Channel, stParam);
    free(stParam);
    return s32Ret;
}

MI_S32 call_MI_ISP_IQ_SetPFC_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetPFC_EX, MI_ISP_IQ_PFC_EX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetHDR_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetHDR_EX, MI_ISP_IQ_HDR_EX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetSHP_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetSHP_EX, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetNR3D_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetNR3D_EX, MI_ISP_IQ_NR3D_EX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDUMMY, MI_ISP_IQ_DUMMY_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetDUMMY_EX(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetDUMMY_EX, MI_ISP_IQ_DUMMY_EX_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetTEMP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetTEMP, MI_ISP_IQ_TEMP_TYPE_t);
}

MI_S32 call_MI_ISP_IQ_SetVersionInfo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_IQ_SetVersionInfo, MI_ISP_IQ_VERSION_INFO_TYPE_t);
}

void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param)
{
}

MI_S32 call_MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_ISP_CALL_SETAPI(MI_ISP_AWB_SetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
}

static MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[] = {
    {5, ID_API_ISP_AE_EV_COMP, call_MI_ISP_AE_SetEVComp},
    {5, ID_API_ISP_AE_EXPO_MODE, call_MI_ISP_AE_SetExpoMode},
    {5, ID_API_ISP_AE_MANUAL_EXPO, call_MI_ISP_AE_SetManualExpo},
    {5, ID_API_ISP_AE_STATE, call_MI_ISP_AE_SetState},
    {5, ID_API_ISP_AE_TARGET, call_MI_ISP_AE_SetTarget},
    {5, ID_API_ISP_AE_CONVERGE, call_MI_ISP_AE_SetConverge},
    {5, ID_API_ISP_AE_EXPOSURE_LIMIT, call_MI_ISP_AE_SetExposureLimit},
    {5, ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, call_MI_ISP_AE_SetPlainLongExpoTable},
    {5, ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, call_MI_ISP_AE_SetPlainShortExpoTable},
    {5, ID_API_ISP_AE_WINDOW_WGT, call_MI_ISP_AE_SetWinWgt},
    {5, ID_API_ISP_AE_FLICKER, call_MI_ISP_AE_SetFlicker},
    {5, ID_API_ISP_AE_FLICKER_EX, call_MI_ISP_AE_SetFlickerEX},
    {5, ID_API_ISP_AE_STRATEGY, call_MI_ISP_AE_SetStrategy},
    {5, ID_API_ISP_AE_RGBIRExposureAttr, call_MI_ISP_AE_SetRGBIRAE},
    {5, ID_API_ISP_AE_HDR, call_MI_ISP_AE_SetAEHDR},
    {5, ID_API_ISP_AE_MANUAL_EXPO_SHORT, call_MI_ISP_AE_SetManualShortExpo},
    {5, ID_API_ISP_AE_STABILIZER, call_MI_ISP_AE_SetStabilizer},
    {5, ID_API_ISP_AE_STRATEGY_EX, call_MI_ISP_AE_SetStrategyEX},
    {5, ID_API_ISP_AWB_ATTR, call_MI_ISP_AWB_SetAttr},
    {5, ID_API_ISP_AWB_ATTR_EX, call_MI_ISP_AWB_SetAttrEx},
    {5, ID_API_ISP_AWB_MULTI_LS_ATTR, call_MI_ISP_AWB_SetMultiLSAttr},
    {5, ID_API_PLUGIN_WBCT, call_MI_ISP_AWB_SetCTCaliAttr},
    {5, ID_API_ISP_AWB_CTMWB, call_MI_ISP_AWB_SetCTMwbAttr},
    {5, ID_API_ISP_AWB_STABILIZER, call_MI_ISP_AWB_SetStabilizer},
    {5, ID_API_ISP_AWB_SPECIALCASE, call_MI_ISP_AWB_SetSpecialCase},
    {5, ID_API_ISP_AF_HW_ROI_MODE, call_MI_ISP_AF_SetHWRoiMode},
    {5, ID_API_ISP_AF_HW_WIN, call_MI_ISP_AF_SetHWWin},
    {5, ID_API_ISP_AF_HW_FILTER_ATTR, call_MI_ISP_AF_SetHWFilterAttr},
    {5, ID_API_ISP_AF_HW_FILTERSQ, call_MI_ISP_AF_SetHWFilterSq},
    {5, ID_API_ISP_AF_ATTR, call_MI_ISP_AF_SetAttr},
    {5, ID_API_ISP_AF_MOTOR, call_MI_ISP_AF_SetMotor},
    {5, ID_API_ISP_AF_ACC_WEIGHT, call_MI_ISP_AF_SetAccWeight},
    {5, ID_API_ISP_AF_ONESHOT, call_MI_ISP_AF_SetOneShot},
    {5, ID_API_ISP_AF_SCENE_CHANGE, call_MI_ISP_AF_SetSceneChange},
    {5, ID_API_ISP_AF_SEARCH_START, call_MI_ISP_AF_SetSearchStart},
    {5, ID_API_ISP_AF_SEARCH, call_MI_ISP_AF_SetSearch},
    {5, ID_API_ISP_IQ_VERSION_INFO, call_MI_ISP_IQ_SetVersionInfo},
    {5, ID_API_ISP_IQ_COLORTOGRAY, call_MI_ISP_IQ_SetColorToGray},
    {5, ID_API_ISP_IQ_CONTRAST, call_MI_ISP_IQ_SetContrast},
    {5, ID_API_ISP_IQ_BRIGHTNESS, call_MI_ISP_IQ_SetBrightness},
    {5, ID_API_ISP_IQ_LIGHTNESS, call_MI_ISP_IQ_SetLightness},
    {5, ID_API_ISP_IQ_RGBGAMMA, call_MI_ISP_IQ_SetRGBGamma},
    {5, ID_API_ISP_IQ_YUVGAMMA, call_MI_ISP_IQ_SetYUVGamma},
    {5, ID_API_ISP_IQ_SATURATION, call_MI_ISP_IQ_SetSaturation},
    {5, ID_API_ISP_IQ_DEFOG, call_MI_ISP_IQ_SetDefog},
    {5, ID_API_ISP_IQ_CCM, call_MI_ISP_IQ_SetRGBMatrix},
    {5, ID_API_ISP_IQ_ANTI_FALSE_COLOR, call_MI_ISP_IQ_SetFalseColor},
    {5, ID_API_ISP_IQ_NR3D, call_MI_ISP_IQ_SetNR3D},
    {5, ID_API_ISP_IQ_NR2D_DESPIKE, call_MI_ISP_IQ_SetNRDeSpike},
    {5, ID_API_ISP_IQ_NR2D_LUMA, call_MI_ISP_IQ_SetNRLuma},
    {5, ID_API_ISP_IQ_NR2D_CHROMA, call_MI_ISP_IQ_SetNRChroma},
    {5, ID_API_ISP_IQ_SHARPNESS, call_MI_ISP_IQ_SetSharpness},
    {5, ID_API_ISP_IQ_CROSSTALK, call_MI_ISP_IQ_SetCrossTalk},
    {5, ID_API_ISP_IQ_BLACK_LEVEL, call_MI_ISP_IQ_SetOBC},
    {5, ID_API_ISP_IQ_BLACK_LEVEL_P1, call_MI_ISP_IQ_SetOBC_P1},
    {5, ID_API_ISP_IQ_WDR, call_MI_ISP_IQ_SetWDR},
    {5, ID_API_ISP_IQ_DEFECT_PIXEL, call_MI_ISP_IQ_SetDynamicDP},
    {5, ID_API_ISP_IQ_HSV, call_MI_ISP_IQ_SetHSV},
    {5, ID_API_ISP_IQ_RGBIR, call_MI_ISP_IQ_SetRGBIR},
    {5, ID_API_ISP_IQ_FPN, call_MI_ISP_IQ_SetFPN},
    {5, ID_API_ISP_IQ_PFC, call_MI_ISP_IQ_SetPFC},
    {5, ID_API_ISP_IQ_DM, call_MI_ISP_IQ_SetDeMosaic},
    {5, ID_API_ISP_IQ_COLOR_TRANSFORM, call_MI_ISP_IQ_SetCOLORTRANS},
    {5, ID_API_ISP_IQ_HDR, call_MI_ISP_IQ_SetHDR},
    {5, ID_API_ISP_IQ_LSC, call_MI_ISP_IQ_SetLSC},
    {5, ID_API_ISP_IQ_NR3D_P1, call_MI_ISP_IQ_SetNR3D_P1},
    {5, ID_API_ISP_IQ_WDR_FC_CURVE, call_MI_ISP_IQ_SetWDRCurveAdv},
    {5, ID_API_ISP_IQ_R2Y, call_MI_ISP_IQ_SetR2Y},
    {5, ID_API_ISP_IQ_ALSC, call_MI_ISP_IQ_SetALSC},
    {5, ID_API_ISP_IQ_LSC_CTRL, call_MI_ISP_IQ_SetLSC_CTRL},
    {5, ID_API_ISP_IQ_ALSC_CTRL, call_MI_ISP_IQ_SetALSC_CTRL},
    {5, ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, call_MI_ISP_IQ_SetDynamicDP_CLUSTER},
    {5, ID_API_ISP_IQ_NR2D_LUMA_ADV, call_MI_ISP_IQ_SetNRLuma_Adv},
    {5, ID_API_ISP_IQ_NR2D_CHROMA_ADV, call_MI_ISP_IQ_SetNRChroma_Adv},
    {5, ID_API_ISP_IQ_PFC_EX, call_MI_ISP_IQ_SetPFC_EX},
    {5, ID_API_ISP_IQ_HDR_EX, call_MI_ISP_IQ_SetHDR_EX},
    {5, ID_API_ISP_IQ_SHP_EX, call_MI_ISP_IQ_SetSHP_EX},
    {5, ID_API_ISP_IQ_NR_3D_EX, call_MI_ISP_IQ_SetNR3D_EX},
    {5, ID_API_ISP_IQ_DUMMY, call_MI_ISP_IQ_SetDUMMY},
    {5, ID_API_ISP_IQ_DUMMY_EX, call_MI_ISP_IQ_SetDUMMY_EX},
    {5, ID_API_ISP_IQ_WDR_FC_CURVE_FULL, call_MI_ISP_IQ_SetWDRCurveFull},
    {5, ID_API_ISP_IQ_ADAPTIVE_GAMMA, call_MI_ISP_IQ_SetAdaptiveGamma},
    {5, ID_API_ISP_IQ_NR2D_CHROMA_PRE, call_MI_ISP_IQ_SetNRChroma_Pre},
    {5, ID_API_ISP_IQ_TEMP, call_MI_ISP_IQ_SetTEMP},
    {0, 0, NULL},
};

MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_ISP_EXCUTE_CMD_ARRAY_t *sCmd;
    MI_U16 u16ApiId = *(MI_U16 *)(param_buf);
    MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + 2);
    MI_U32 *pParamOffset = (MI_U32 *)(param_buf + 4);
    MI_U8 *pParamArray[6] = {0};
    MI_U16 i = 0;

    if (u16ParamNum == 0 || u16ParamNum > 6)
    {
        printf("\nFailed !! API ID = %d has %d parameters\n", u16ApiId, u16ParamNum);
        return -1;
    }

    for (i = 0; i < u16ParamNum; i++)
    {
        pParamArray[i] = &param_buf[u16ParamNum * 4 + pParamOffset[i] + 4];
    }
    for (sCmd = isp_cmd_tbl; sCmd->callback != NULL; sCmd++)
    {
        if (cmd_type == sCmd->u32CmdType && u16ApiId == sCmd->u16APIID)
        {
            ret = sCmd->callback(Channel, &pParamArray[0], u16ParamNum);
            if (ret == -1)
            {
                printf("\nFailed !! API ID = %d ret = %d\n", sCmd->u16APIID, ret);
            }
        }
    }
    return ret;
}

/* Do the parameters of a packet start inside it? */
static MI_BOOL _MI_ISP_CheckPacket(const MI_U8 *param_buf, MI_U32 u32Len)
{
    MI_U32 u32Head;
    MI_U32 i;

    if (u32Len < 4)
    {
        return FALSE;
    }
    u32Head = *(MI_U16 *)(param_buf + 2) * 4 + 4;
    if (u32Head > u32Len)
    {
        return FALSE;
    }
    for (i = 4; i < u32Head; i += 4)
    {
        if (*(MI_U32 *)(param_buf + i) >= u32Len - u32Head)
        {
            return FALSE;
        }
    }
    return TRUE;
}

MI_S32 MI_ISP_ALGO_API_CmdLoadBinFile(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 ret = MI_SUCCESS;
    MI_ISP_API_BIN_FILE_t sBinFile;
    MI_U8 *p_packet = NULL;
    MI_U32 magic_key;
    MI_U32 datalen;
    MI_U32 _checksumVer;
    MI_U32 ISPVersion;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sISPVersion;
    MI_ISP_IQ_VERSION_INFO_TYPE_t sSDKVersion;
    MI_ISP_API_PARAM_t sParam;

    memset(&sParam, 0, sizeof(MI_ISP_API_PARAM_t));
    memset(&sBinFile, 0, sizeof(MI_ISP_API_BIN_FILE_t));
    memcpy(&sBinFile, bindata_buf, sizeof(MI_ISP_API_BIN_FILE_t));
    ISPVersion = sBinFile.u32ISPVer;
    sISPVersion.stParaAPI.u32Major = ISPVersion >> 16;
    sISPVersion.stParaAPI.u32Minor = (MI_U16)ISPVersion;
    magic_key = sBinFile.u32MagicKey;
    datalen = sBinFile.u32DataLen;
    _checksumVer = (MI_U8)sBinFile.u32Reserved[1];
    p_packet = (bindata_buf + 32);
    if (_checksumVer != 0 && sBinFile.u32Checksum != MI_ISP_API_CRC32(p_packet, sBinFile.u32DataLen))
    {
        printf("Checksum Version : 0x%2X\n", _checksumVer);
        printf("Failed to Compare Checksum : 0x%8X\n", sBinFile.u32Checksum);
        ret = -1;
    }
    else
    {
        ret = MI_ISP_IQ_GetVersionInfo(Channel, &sSDKVersion);
        printf("[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Major, sISPVersion.stParaAPI.u32Major);
        printf("[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Minor, sISPVersion.stParaAPI.u32Minor);
        if (sSDKVersion.stParaAPI.u32Major != sISPVersion.stParaAPI.u32Major)
        {
            puts("ooooops,SDK & iqbinfile major version is not match.");
            ret = -1;
        }
        if (sSDKVersion.stParaAPI.u32Minor != sISPVersion.stParaAPI.u32Minor)
        {
            puts("warning warning!!!SDK & iqbinfile minor version is not match.");
        }
        if (user_key != 0 && user_key != magic_key)
        {
            puts("Key check failed!");
            printf("Magic_key = 0x%x, User_key = 0x%x\n", magic_key, user_key);
            ret = -1;
        }
        if (ret == MI_SUCCESS)
        {
            while (datalen != 0)
            {
                if (datalen < sizeof(MI_ISP_API_PARAM_t))
                {
                    printf("%d bytes too many at the end\n", datalen);
                    ret = -1;
                    break;
                }
                memcpy(&sParam, p_packet, sizeof(MI_ISP_API_PARAM_t));
                MI_ISP_API_DUMP_PARAM(sParam);
                if (magic_key == sParam.u32MagicKey)
                {
                    if ((MI_U32)sParam.sCmdheader.CmdLen > datalen - 12 || !_MI_ISP_CheckPacket(p_packet + 12, sParam.sCmdheader.CmdLen))
                    {
                        printf("API ID = %d : wrong length %d\n", sParam.u16APIID, sParam.sCmdheader.CmdLen);
                        ret = -1;
                        break;
                    }
                    ret = MI_ISP_API_EXCUTE_CMD(Channel, sParam.sCmdheader.CmdType, (p_packet + 12));
                    datalen = (datalen - sParam.sCmdheader.CmdLen) - 12;
                    if (datalen != 0)
                    {
                        p_packet = &p_packet[sParam.sCmdheader.CmdLen + 12];
                    }
                }
                else
                {
                    printf("Failed to Compare magic key : 0x%x\n", magic_key);
                    ret = -1;
                    break;
                }
            }
        }
    }
    return ret;
}

MI_S32 MI_ISP_API_Reset(MI_U32 Channel, MI_U16 APIID)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (APIID)
    {
        case 1:
            {
                MI_ISP_IQ_FPN_TYPE_t *stParam = calloc(1, 4);
                memset(stParam, 0, sizeof(MI_ISP_IQ_FPN_TYPE_t));
                s32Ret = MI_ISP_IQ_SetFPN(Channel, stParam);
                free(stParam);
            }
            break;
        case 2:
            {
                MI_ISP_IQ_RGBMATRIX_TYPE_t *stParam = calloc(1, 488);
                memset(stParam, 0, sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t));
                s32Ret = MI_ISP_IQ_SetRGBMatrix(Channel, stParam);
                free(stParam);
            }
            break;
        case 3:
            {
                MI_ISP_IQ_SATURATION_TYPE_t *stParam = calloc(1, 416);
                memset(stParam, 0, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));
                s32Ret = MI_ISP_IQ_SetSaturation(Channel, stParam);
                free(stParam);
            }
            break;
        case 4:
            {
                MI_ISP_IQ_OBC_TYPE_t *stParam = calloc(1, 144);
                memset(stParam, 0, sizeof(MI_ISP_IQ_OBC_TYPE_t));
                s32Ret = MI_ISP_IQ_SetOBC(Channel, stParam);
                free(stParam);
            }
            break;
        case 5:
            {
                MI_ISP_IQ_OBC_TYPE_t *stParam = calloc(1, 144);
                memset(stParam, 0, sizeof(MI_ISP_IQ_OBC_TYPE_t));
                s32Ret = MI_ISP_IQ_SetOBC_P1(Channel, stParam);
                free(stParam);
            }
            break;
        case 6:
            {
                MI_ISP_IQ_FALSECOLOR_TYPE_t *stParam = calloc(1, 128);
                memset(stParam, 0, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));
                s32Ret = MI_ISP_IQ_SetFalseColor(Channel, stParam);
                free(stParam);
            }
            break;
        case 7:
            {
                MI_ISP_IQ_CROSSTALK_TYPE_t *stParam = calloc(1, 348);
                memset(stParam, 0, sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t));
                s32Ret = MI_ISP_IQ_SetCrossTalk(Channel, stParam);
                free(stParam);
            }
            break;
        case 8:
            {
                MI_ISP_IQ_NRDESPIKE_TYPE_t *stParam = calloc(1, 588);
                memset(stParam, 0, sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t));
                s32Ret = MI_ISP_IQ_SetNRDeSpike(Channel, stParam);
                free(stParam);
            }
            break;
        case 9:
            {
                MI_ISP_IQ_SHARPNESS_TYPE_t *stParam = calloc(1, 1268);
                memset(stParam, 0, sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t));
                s32Ret = MI_ISP_IQ_SetSharpness(Channel, stParam);
                free(stParam);
            }
            break;
        case 10:
            {
                MI_ISP_IQ_NR3D_TYPE_t *stParam = calloc(1, 1776);
                memset(stParam, 0, sizeof(MI_ISP_IQ_NR3D_TYPE_t));
                s32Ret = MI_ISP_IQ_SetNR3D(Channel, stParam);
                free(stParam);
            }
            break;
        case 31:
            {
                MI_ISP_IQ_NR3D_P1_TYPE_t *stParam = calloc(1, 4);
                memset(stParam, 0, sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t));
                s32Ret = MI_ISP_IQ_SetNR3D_P1(Channel, stParam);
                free(stParam);
            }
            break;
        case 11:
            {
                MI_ISP_IQ_BRIGHTNESS_TYPE_t *stParam = calloc(1, 76);
                memset(stParam, 0, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));
                s32Ret = MI_ISP_IQ_SetBrightness(Channel, stParam);
                free(stParam);
            }
            break;
        case 12:
            {
                MI_ISP_IQ_LIGHTNESS_TYPE_t *stParam = calloc(1, 76);
                memset(stParam, 0, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));
                s32Ret = MI_ISP_IQ_SetLightness(Channel, stParam);
                free(stParam);
            }
            break;
        case 13:
            {
                MI_ISP_IQ_CONTRAST_TYPE_t *stParam = calloc(1, 76);
                memset(stParam, 0, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));
                s32Ret = MI_ISP_IQ_SetContrast(Channel, stParam);
                free(stParam);
            }
            break;
        case 14:
            {
                MI_ISP_IQ_RGBGAMMA_TYPE_t *stParam = calloc(1, 26120);
                memset(stParam, 0, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));
                s32Ret = MI_ISP_IQ_SetRGBGamma(Channel, stParam);
                free(stParam);
            }
            break;
        case 15:
            {
                MI_ISP_IQ_COLORTOGRAY_TYPE_t *stParam = calloc(1, 4);
                memset(stParam, 0, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));
                s32Ret = MI_ISP_IQ_SetColorToGray(Channel, stParam);
                free(stParam);
            }
            break;
        case 16:
            {
                MI_ISP_IQ_NRLUMA_TYPE_t *stParam = calloc(1, 112);
                memset(stParam, 0, sizeof(MI_ISP_IQ_NRLUMA_TYPE_t));
                s32Ret = MI_ISP_IQ_SetNRLuma(Channel, stParam);
                free(stParam);
            }
            break;
        case 17:
            {
                MI_ISP_IQ_DEFOG_TYPE_t *stParam = calloc(1, 28);
                memset(stParam, 0, sizeof(MI_ISP_IQ_DEFOG_TYPE_t));
                s32Ret = MI_ISP_IQ_SetDefog(Channel, stParam);
                free(stParam);
            }
            break;
        case 19:
            {
                MI_ISP_IQ_DYNAMIC_DP_TYPE_t *stParam = calloc(1, 756);
                memset(stParam, 0, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));
                s32Ret = MI_ISP_IQ_SetDynamicDP(Channel, stParam);
                free(stParam);
            }
            break;
        case 20:
            {
                MI_ISP_IQ_HSV_TYPE_t *stParam = calloc(1, 3308);
                memset(stParam, 0, sizeof(MI_ISP_IQ_HSV_TYPE_t));
                s32Ret = MI_ISP_IQ_SetHSV(Channel, stParam);
                free(stParam);
            }
            break;
        case 21:
            {
                MI_ISP_IQ_WDR_TYPE_t *stParam = calloc(1, 892);
                memset(stParam, 0, sizeof(MI_ISP_IQ_WDR_TYPE_t));
                s32Ret = MI_ISP_IQ_SetWDR(Channel, stParam);
                free(stParam);
            }
            break;
        case ID_API_COMMON_I2C_ACCESS:
            {
                MI_ISP_IQ_WDRCurveAdv_TYPE_t *stParam = calloc(1, 112);
                memset(stParam, 0, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));
                s32Ret = MI_ISP_IQ_SetWDRCurveAdv(Channel, stParam);
                free(stParam);
            }
            break;
        case 22:
            {
                MI_ISP_IQ_RGBIR_TYPE_t *stParam = calloc(1, 756);
                memset(stParam, 0, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));
                s32Ret = MI_ISP_IQ_SetRGBIR(Channel, stParam);
                free(stParam);
            }
            break;
        case 23:
            {
                MI_ISP_IQ_YUVGAMMA_TYPE_t *stParam = calloc(1, 17416);
                memset(stParam, 0, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));
                s32Ret = MI_ISP_IQ_SetYUVGamma(Channel, stParam);
                free(stParam);
            }
            break;
        case 25:
            {
                MI_ISP_IQ_COLORTRANS_TYPE_t *stParam = calloc(1, 28);
                memset(stParam, 0, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));
                s32Ret = MI_ISP_IQ_SetCOLORTRANS(Channel, stParam);
                free(stParam);
            }
            break;
        case 26:
            {
                MI_ISP_IQ_HDR_TYPE_t *stParam = calloc(1, 960);
                memset(stParam, 0, sizeof(MI_ISP_IQ_HDR_TYPE_t));
                s32Ret = MI_ISP_IQ_SetHDR(Channel, stParam);
                free(stParam);
            }
            break;
        case ID_API_COMMON_ROTATE:
            {
                MI_ISP_IQ_LSC_TYPE_t *stParam = calloc(1, 588);
                memset(stParam, 0, sizeof(MI_ISP_IQ_LSC_TYPE_t));
                s32Ret = MI_ISP_IQ_SetLSC(Channel, stParam);
                free(stParam);
            }
            break;
        case ID_API_COMMON_SENSOR_ID:
            {
                MI_ISP_IQ_LSC_CTRL_TYPE_t *stParam = calloc(1, 148);
                memset(stParam, 0, sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t));
                s32Ret = MI_ISP_IQ_SetLSC_CTRL(Channel, stParam);
                free(stParam);
            }
            break;
        case 38:
            {
                MI_ISP_IQ_ALSC_CTRL_TYPE_t *stParam = calloc(1, 148);
                memset(stParam, 0, sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t));
                s32Ret = MI_ISP_IQ_SetALSC_CTRL(Channel, stParam);
                free(stParam);
            }
            break;
        case 27:
            {
                MI_ISP_IQ_EFFECT_TYPE_t *stParam = calloc(1, 4);
                memset(stParam, 0, sizeof(MI_ISP_IQ_EFFECT_TYPE_t));
                s32Ret = MI_ISP_IQ_SetEffect(Channel, stParam);
                free(stParam);
            }
            break;
        case 28:
            {
                MI_ISP_IQ_PFC_TYPE_t *stParam = calloc(1, 400);
                memset(stParam, 0, sizeof(MI_ISP_IQ_PFC_TYPE_t));
                s32Ret = MI_ISP_IQ_SetPFC(Channel, stParam);
                free(stParam);
            }
            break;
        case 29:
            {
                MI_ISP_IQ_NRChroma_TYPE_t *stParam = calloc(1, 280);
                memset(stParam, 0, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));
                s32Ret = MI_ISP_IQ_SetNRChroma(Channel, stParam);
                free(stParam);
            }
            break;
        case 30:
            {
                MI_ISP_IQ_DEMOSAIC_TYPE_t *stParam = calloc(1, 8);
                memset(stParam, 0, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));
                s32Ret = MI_ISP_IQ_SetDEMOSAIC(Channel, stParam);
                free(stParam);
            }
            break;
        case 18:
        case 24:
        case 33:
        case ID_API_COMMON_MIRROR:
        case 37:
        default:
            s32Ret = -1;
            printf("[%s] [Error] API ID = %3d is not support!\n", __FUNCTION__, APIID);
    }
    return s32Ret;
}

MI_S32 MI_ISP_ALGO_API_DisableAllApi(MI_U32 Channel)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 index = 0;

    for (index = 0; index <= 51; index++)
    {
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ISP_API_Reset(Channel, index);
        }
    }
    return s32Ret;
}

MI_S32 MI_ISP_ALGO_API_CmdLoadCaliData(MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN, MI_ISP_CALI_ITEM_e eCaliItem)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_API_CALI_FILE_t sCaliFile;
    MI_U8 _checksum_version = 0;

    if (BIN_BUF_MAX_LEN <= 19)
    {
        printf("[%s] Calibration data size not correct \n", __FUNCTION__);
        return -1;
    }
    memset(&sCaliFile, 0, sizeof(MI_ISP_API_CALI_FILE_t));
    memcpy(&sCaliFile, bindata_buf, BIN_BUF_MAX_LEN < sizeof(MI_ISP_API_CALI_FILE_t) ? BIN_BUF_MAX_LEN : sizeof(MI_ISP_API_CALI_FILE_t));
    _checksum_version = sCaliFile.u32CaliVer >> 8;
    if (sCaliFile.u32DataSize <= 19)
    {
        printf("[%s] Calibration data size not correct \n", __FUNCTION__);
        return -1;
    }
    if (BIN_BUF_MAX_LEN != sCaliFile.u32DataSize)
    {
        printf("[%s] Calibration data size not correct \n", __FUNCTION__);
        return -1;
    }
    if ((sCaliFile.u32CaliVer & 252) == 0)
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", __FUNCTION__, sCaliFile.u32CaliVer);
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, Reserved[3] = 0x%08X\n", __FUNCTION__, sCaliFile.u32DataSize, sCaliFile.u32Checksum, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }
    else if ((sCaliFile.u32CaliVer & 252) != 0)
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n", __FUNCTION__, sCaliFile.u32CaliVer, sCaliFile.u32DataSize, sCaliFile.u32Checksum, MI_ISP_API_CRC32((bindata_buf + 20), sCaliFile.u32DataSize - 20));
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__, sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }
    if (_checksum_version == 0 || sCaliFile.u32Checksum == MI_ISP_API_CRC32((bindata_buf + 20), sCaliFile.u32DataSize - 20))
    {
        printf("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__, eCaliItem != SS_CALI_ITEM_AWB ? (eCaliItem != SS_CALI_ITEM_OBC ? (eCaliItem != SS_CALI_ITEM_SDC ? (eCaliItem != SS_CALI_ITEM_LSC ? (eCaliItem == SS_CALI_ITEM_ALSC ? "ALSC" : "UNKNOWN") : " LSC") : " SDC") : " OBC") : " AWB");
        switch (eCaliItem)
        {
            case SS_CALI_ITEM_AWB:
            {
                MI_VPE_IspApiHeader_t stIspApiHeader;
                stIspApiHeader.u32HeadSize = 20;
                stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
                stIspApiHeader.u32CtrlID = 9231;
                stIspApiHeader.u32Channel = Channel;
                stIspApiHeader.s32Ret = 0;
                stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, bindata_buf);
                s32Ret = stIspApiHeader.s32Ret;
            }
                break;
            case SS_CALI_ITEM_OBC:
                {
                    MI_VPE_IspApiHeader_t stIspApiHeader;
                    stIspApiHeader.u32HeadSize = 20;
                    stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
                    stIspApiHeader.u32CtrlID = 9232;
                    stIspApiHeader.u32Channel = Channel;
                    stIspApiHeader.s32Ret = 0;
                    stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, bindata_buf);
                    s32Ret = stIspApiHeader.s32Ret;
                }
                break;
            case SS_CALI_ITEM_SDC:
                {
                    MI_VPE_IspApiHeader_t stIspApiHeader;
                    stIspApiHeader.u32HeadSize = 20;
                    stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
                    stIspApiHeader.u32CtrlID = 9236;
                    stIspApiHeader.u32Channel = Channel;
                    stIspApiHeader.s32Ret = 0;
                    stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, bindata_buf);
                    s32Ret = stIspApiHeader.s32Ret;
                }
                break;
            case SS_CALI_ITEM_ALSC:
                {
                    MI_VPE_IspApiHeader_t stIspApiHeader;
                    stIspApiHeader.u32HeadSize = 20;
                    stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
                    stIspApiHeader.u32CtrlID = 9237;
                    stIspApiHeader.u32Channel = Channel;
                    stIspApiHeader.s32Ret = 0;
                    stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, bindata_buf);
                    s32Ret = stIspApiHeader.s32Ret;
                }
                break;
            case SS_CALI_ITEM_LSC:
                {
                    MI_VPE_IspApiHeader_t stIspApiHeader;
                    stIspApiHeader.u32HeadSize = 20;
                    stIspApiHeader.u32DataLen = BIN_BUF_MAX_LEN;
                    stIspApiHeader.u32CtrlID = 9239;
                    stIspApiHeader.u32Channel = Channel;
                    stIspApiHeader.s32Ret = 0;
                    stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, bindata_buf);
                    s32Ret = stIspApiHeader.s32Ret;
                }
                break;
            default:
                printf("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, 3113);
                s32Ret = -1;
        }
    }
    else
    {
        s32Ret = -1;
        printf("[%s] Input calibration data - Checksum error!\n", __FUNCTION__);
    }
    return s32Ret;
}
