#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_ae_datatype.h"
#include "mi_isp_awb_datatype.h"
#include "mi_isp_af_datatype.h"
#include "mi_isp_iq.h"
#include "mi_isp_ae.h"
#include "mi_isp_af.h"
#include "mi_isp_awb.h"
#include "isp_api_call.h"
#include "isp/mi_isp_api_id.h"


#undef MI_ISP_SET
#undef MI_ISP_GET
#undef MI_CALL_SETAPI
#undef MI_RESET_API
#undef MI_CALI_SETAPI
#define MI_ISP_SET(func, type)                                                 \
    if (ApiLen == sizeof(type))                                                \
    {                                                                          \
        ret = func(DevId, Channel, (type *)pApiBuf);                           \
    }                                                                          \
    else                                                                       \
    {                                                                          \
        printf("[%s][%s] APIID:%d error param \n", __FILE__, __func__, ApiId); \
    }

#define MI_ISP_GET(func, type) \
    *ApiLen = sizeof(type);    \
    ret = func(DevId, Channel, (type *)pApiBuf)

#define MI_CALL_SETAPI(func, type)               \
    MI_S32 s32Ret = MI_SUCCESS;                  \
    type *stParam = calloc(1, sizeof(type));     \
                                                 \
    if (stParam == NULL)                         \
        return MI_ERR_ISP_NOMEM;                 \
                                                 \
    memcpy(stParam, param_ary[0], sizeof(type)); \
    s32Ret = func(DevId, Channel, stParam);      \
    free(stParam);                               \
    return s32Ret

#define MI_RESET_API(func, type)                 \
    do                                           \
    {                                            \
        type *stParam = calloc(1, sizeof(type)); \
                                                 \
        if (stParam == NULL)                     \
        {                                        \
            s32Ret = MI_ERR_ISP_NOMEM;           \
            break;                               \
        }                                        \
        s32Ret = func(DevId, Channel, stParam);  \
        free(stParam);                           \
    } while (0)

#define MI_CALI_SETAPI(DevId, Channel, ApiFuncId, u32Len, pData)   \
    {                                                              \
        MI_ISP_IQApiHeader_t stIspApiHeader;                       \
                                                                   \
        stIspApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t); \
        stIspApiHeader.u32DataLen = u32Len;                        \
        stIspApiHeader.u32CtrlID = ApiFuncId;                      \
        stIspApiHeader.u32DevId = DevId;                           \
        stIspApiHeader.u32Channel = Channel;                       \
        stIspApiHeader.s32Ret = 0;                                 \
        return MI_ISP_GENERAL_SetIspApiData(&stIspApiHeader, pData); \
    }

MI_U32 MI_ISP_IQ_ApiCrc32(MI_U8 *data, MI_U32 len)
{
    MI_U32 i;
    MI_U32 crc = 0xFFFFFFFF;

    for (i = 0; i < len; i++)
        crc -= data[i];

    return ~crc;
}

#ifndef CHIP_IFADO
MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_VERSION_INFO, MI_ISP_IQ_VersionInfoType_t, data);
}

MI_S32 MI_ISP_IQ_SetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_VersionInfoType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_VERSION_INFO, MI_ISP_IQ_VersionInfoType_t, data);
}

MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamInitInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_PARAM_INIT_STATUS, MI_ISP_IQ_ParamInitInfoType_t, data);
}

MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_COLORTOGRAY, MI_ISP_IQ_ColorToGrayType_t, data);
}

MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorToGrayType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_COLORTOGRAY, MI_ISP_IQ_ColorToGrayType_t, data);
}

MI_S32 MI_ISP_IQ_SetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_CONTRAST, MI_ISP_IQ_ContrastType_t, data);
}

MI_S32 MI_ISP_IQ_GetContrast(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ContrastType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_CONTRAST, MI_ISP_IQ_ContrastType_t, data);
}

MI_S32 MI_ISP_IQ_SetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_LIGHTNESS, MI_ISP_IQ_LightnessType_t, data);
}

MI_S32 MI_ISP_IQ_GetLightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LightnessType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_LIGHTNESS, MI_ISP_IQ_LightnessType_t, data);
}

MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_BRIGHTNESS, MI_ISP_IQ_BrightnessType_t, data);
}

MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_BrightnessType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_BRIGHTNESS, MI_ISP_IQ_BrightnessType_t, data);
}

MI_S32 MI_ISP_IQ_SetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_RGBGAMMA, MI_ISP_IQ_RgbGammaType_t, data);
}

MI_S32 MI_ISP_IQ_GetRgbGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbGammaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_RGBGAMMA, MI_ISP_IQ_RgbGammaType_t, data);
}

MI_S32 MI_ISP_IQ_SetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_YUVGAMMA, MI_ISP_IQ_YuvGammaType_t, data);
}

MI_S32 MI_ISP_IQ_GetYuvGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_YuvGammaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_YUVGAMMA, MI_ISP_IQ_YuvGammaType_t, data);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ADAPTIVE_GAMMA, MI_ISP_IQ_AdaptiveGammaType_t, data);
}

MI_S32 MI_ISP_IQ_GetAdaptiveGamma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AdaptiveGammaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ADAPTIVE_GAMMA, MI_ISP_IQ_AdaptiveGammaType_t, data);
}

MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_SATURATION, MI_ISP_IQ_SaturationType_t, data);
}

MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SaturationType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_SATURATION, MI_ISP_IQ_SaturationType_t, data);
}

MI_S32 MI_ISP_IQ_SetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DEFOG, MI_ISP_IQ_DefogType_t, data);
}

MI_S32 MI_ISP_IQ_GetDefog(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DefogType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DEFOG, MI_ISP_IQ_DefogType_t, data);
}

MI_S32 MI_ISP_IQ_SetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_CCM, MI_ISP_IQ_RgbMatrixType_t, data);
}

MI_S32 MI_ISP_IQ_GetRgbMatrix(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbMatrixType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_CCM, MI_ISP_IQ_RgbMatrixType_t, data);
}

MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ANTI_FALSE_COLOR, MI_ISP_IQ_FalseColorType_t, data);
}

MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FalseColorType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ANTI_FALSE_COLOR, MI_ISP_IQ_FalseColorType_t, data);
}

MI_S32 MI_ISP_IQ_SetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR3D, MI_ISP_IQ_Nr3dType_t, data);
}

MI_S32 MI_ISP_IQ_GetNr3d(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR3D, MI_ISP_IQ_Nr3dType_t, data);
}

MI_S32 MI_ISP_IQ_SetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_DESPIKE, MI_ISP_IQ_NrDespikeType_t, data);
}

MI_S32 MI_ISP_IQ_GetNrDeSpike(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrDespikeType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_DESPIKE, MI_ISP_IQ_NrDespikeType_t, data);
}

MI_S32 MI_ISP_IQ_SetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA, MI_ISP_IQ_NrChromaType_t, data);
}

MI_S32 MI_ISP_IQ_GetNrChroma(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA, MI_ISP_IQ_NrChromaType_t, data);
}

MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_SHARPNESS, MI_ISP_IQ_SharpnessType_t, data);
}

MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_SHARPNESS, MI_ISP_IQ_SharpnessType_t, data);
}

MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_CROSSTALK, MI_ISP_IQ_CrosstalkType_t, data);
}

MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CrosstalkType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_CROSSTALK, MI_ISP_IQ_CrosstalkType_t, data);
}

MI_S32 MI_ISP_IQ_SetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_BLACK_LEVEL, MI_ISP_IQ_ObcType_t, data);
}

MI_S32 MI_ISP_IQ_GetObc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_BLACK_LEVEL, MI_ISP_IQ_ObcType_t, data);
}

MI_S32 MI_ISP_IQ_SetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_BLACK_LEVEL_P1, MI_ISP_IQ_ObcType_t, data);
}

MI_S32 MI_ISP_IQ_GetObcP1(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ObcType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_BLACK_LEVEL_P1, MI_ISP_IQ_ObcType_t, data);
}

MI_S32 MI_ISP_IQ_SetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_WDR, MI_ISP_IQ_WdrType_t, data);
}

MI_S32 MI_ISP_IQ_GetWdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_WDR, MI_ISP_IQ_WdrType_t, data);
}

MI_S32 MI_ISP_IQ_SetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_LTM, MI_ISP_IQ_WdrLtmType_t, data);
}

MI_S32 MI_ISP_IQ_GetWdrLtm(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrLtmType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_LTM, MI_ISP_IQ_WdrLtmType_t, data);
}

MI_S32 MI_ISP_IQ_SetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_NR, MI_ISP_IQ_WdrNrType_t, data);
}

MI_S32 MI_ISP_IQ_GetWdrNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrNrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_NR, MI_ISP_IQ_WdrNrType_t, data);
}

MI_S32 MI_ISP_IQ_SetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_FC_CURVE_FULL, MI_ISP_IQ_WdrCurveFullType_t, data);
}

MI_S32 MI_ISP_IQ_GetWdrCurveFull(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_WdrCurveFullType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_WDR_FC_CURVE_FULL, MI_ISP_IQ_WdrCurveFullType_t, data);
}

MI_S32 MI_ISP_IQ_SetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DEFECT_PIXEL, MI_ISP_IQ_DynamicDpType_t, data);
}

MI_S32 MI_ISP_IQ_GetDynamicDp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DEFECT_PIXEL, MI_ISP_IQ_DynamicDpType_t, data);
}

MI_S32 MI_ISP_IQ_SetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, MI_ISP_IQ_DynamicDpClusterType_t, data);
}

MI_S32 MI_ISP_IQ_GetDynamicDpCluster(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DynamicDpClusterType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, MI_ISP_IQ_DynamicDpClusterType_t, data);
}

MI_S32 MI_ISP_IQ_SetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_HSV, MI_ISP_IQ_HsvType_t, data);
}

MI_S32 MI_ISP_IQ_GetHsv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HsvType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_HSV, MI_ISP_IQ_HsvType_t, data);
}

MI_S32 MI_ISP_IQ_SetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_RGBIR, MI_ISP_IQ_RgbirType_t, data);
}

MI_S32 MI_ISP_IQ_GetRgbir(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_RgbirType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_RGBIR, MI_ISP_IQ_RgbirType_t, data);
}

MI_S32 MI_ISP_IQ_SetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_FPN, MI_ISP_IQ_FpnType_t, data);
}

MI_S32 MI_ISP_IQ_GetFpn(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_FPN, MI_ISP_IQ_FpnType_t, data);
}

MI_S32 MI_ISP_IQ_SetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_FPN_CTRL, MI_ISP_IQ_FpnCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_GetFpnCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_FpnCtrlType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_FPN_CTRL, MI_ISP_IQ_FpnCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_SetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_PFC, MI_ISP_IQ_PfcType_t, data);
}

MI_S32 MI_ISP_IQ_GetPfc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_PFC, MI_ISP_IQ_PfcType_t, data);
}

MI_S32 MI_ISP_IQ_SetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DM, MI_ISP_IQ_DemosaicType_t, data);
}

MI_S32 MI_ISP_IQ_GetDemosaic(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DemosaicType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DM, MI_ISP_IQ_DemosaicType_t, data);
}

MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_R2Y, MI_ISP_IQ_R2YType_t, data);
}

MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_R2YType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_R2Y, MI_ISP_IQ_R2YType_t, data);
}

MI_S32 MI_ISP_IQ_SetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_COLOR_TRANSFORM, MI_ISP_IQ_ColorTransType_t, data);
}

MI_S32 MI_ISP_IQ_GetColorTrans(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ColorTransType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_COLOR_TRANSFORM, MI_ISP_IQ_ColorTransType_t, data);
}

MI_S32 MI_ISP_IQ_SetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_CT_EX, MI_ISP_IQ_CTExType_t, data);
}

MI_S32 MI_ISP_IQ_GetColorTrans_EX(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CTExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_CT_EX, MI_ISP_IQ_CTExType_t, data);
}

MI_S32 MI_ISP_IQ_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_HDR, MI_ISP_IQ_HdrType_t, data);
}

MI_S32 MI_ISP_IQ_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_HDR, MI_ISP_IQ_HdrType_t, data);
}

MI_S32 MI_ISP_IQ_SetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_LSC, MI_ISP_IQ_LscType_t, data);
}

MI_S32 MI_ISP_IQ_GetLsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_LSC, MI_ISP_IQ_LscType_t, data);
}

MI_S32 MI_ISP_IQ_SetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_LSC_CTRL, MI_ISP_IQ_LscCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_GetLscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_LscCtrlType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_LSC_CTRL, MI_ISP_IQ_LscCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_SetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC, MI_ISP_IQ_AlscType_t, data);
}

MI_S32 MI_ISP_IQ_GetAlsc(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC, MI_ISP_IQ_AlscType_t, data);
}

MI_S32 MI_ISP_IQ_SetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_CTRL, MI_ISP_IQ_AlscCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_GetAlscCtrl(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscCtrlType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_CTRL, MI_ISP_IQ_AlscCtrlType_t, data);
}

MI_S32 MI_ISP_IQ_SetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_REL, MI_ISP_IQ_AlscRelType_t, data);
}

MI_S32 MI_ISP_IQ_GetAlscRel(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_AlscRelType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_REL, MI_ISP_IQ_AlscRelType_t, data);
}

MI_S32 MI_ISP_IQ_SetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DARKSHADING, MI_ISP_IQ_DarkShadingType_t, data);
}

MI_S32 MI_ISP_IQ_GetDarkShading(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DarkShadingType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DARKSHADING, MI_ISP_IQ_DarkShadingType_t, data);
}

MI_S32 MI_ISP_IQ_SetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_LUMA_ADV, MI_ISP_IQ_NrLumaAdvType_t, data);
}

MI_S32 MI_ISP_IQ_GetNrLumaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrLumaAdvType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_LUMA_ADV, MI_ISP_IQ_NrLumaAdvType_t, data);
}

MI_S32 MI_ISP_IQ_SetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA_ADV, MI_ISP_IQ_NrChromaAdvType_t, data);
}

MI_S32 MI_ISP_IQ_GetNrChromaAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaAdvType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA_ADV, MI_ISP_IQ_NrChromaAdvType_t, data);
}

MI_S32 MI_ISP_IQ_SetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA_PRE, MI_ISP_IQ_NrChromaPreType_t, data);
}

MI_S32 MI_ISP_IQ_GetNrChromaPre(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_NrChromaPreType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR2D_CHROMA_PRE, MI_ISP_IQ_NrChromaPreType_t, data);
}

MI_S32 MI_ISP_IQ_SetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_PFC_EX, MI_ISP_IQ_PfcExType_t, data);
}

MI_S32 MI_ISP_IQ_GetPfcEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_PfcExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_PFC_EX, MI_ISP_IQ_PfcExType_t, data);
}

MI_S32 MI_ISP_IQ_SetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_HDR_EX, MI_ISP_IQ_HdrExType_t, data);
}

MI_S32 MI_ISP_IQ_GetHdrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_HdrExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_HDR_EX, MI_ISP_IQ_HdrExType_t, data);
}

MI_S32 MI_ISP_IQ_SetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_SHP_EX, MI_ISP_IQ_SharpnessExType_t, data);
}

MI_S32 MI_ISP_IQ_GetShpEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_SharpnessExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_SHP_EX, MI_ISP_IQ_SharpnessExType_t, data);
}

MI_S32 MI_ISP_IQ_SetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_NR_3D_EX, MI_ISP_IQ_Nr3dExType_t, data);
}

MI_S32 MI_ISP_IQ_GetNr3dEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Nr3dExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_NR_3D_EX, MI_ISP_IQ_Nr3dExType_t, data);
}

MI_S32 MI_ISP_IQ_SetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_PARAM_MODE, MI_ISP_IQ_ParamMode_e, data);
}

MI_S32 MI_ISP_IQ_GetIqMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ParamMode_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_PARAM_MODE, MI_ISP_IQ_ParamMode_e, data);
}

MI_S32 MI_ISP_IQ_GetIqInd(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_Index_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_MAINTOOL_IQ_INDEX, MI_ISP_IQ_Index_e, data);
}

MI_S32 MI_ISP_IQ_SetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_MAINTOOL_BYPASS, MI_ISP_IQ_ApiBypassType_t, data);
}

MI_S32 MI_ISP_IQ_GetApiBypassMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ApiBypassType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_MAINTOOL_BYPASS, MI_ISP_IQ_ApiBypassType_t, data);
}

MI_S32 MI_ISP_IQ_QueryCcmInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CcmInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_QUERY_CCM_INFO, MI_ISP_IQ_CcmInfoType_t, data);
}

MI_S32 MI_ISP_IQ_SetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DUMMY, MI_ISP_IQ_DummyType_t, data);
}

MI_S32 MI_ISP_IQ_GetDummy(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DUMMY, MI_ISP_IQ_DummyType_t, data);
}

MI_S32 MI_ISP_IQ_SetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_DUMMY_EX, MI_ISP_IQ_DummyExType_t, data);
}

MI_S32 MI_ISP_IQ_GetDummyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DummyExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_DUMMY_EX, MI_ISP_IQ_DummyExType_t, data);
}

MI_S32 MI_ISP_IQ_SetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_TEMP, MI_ISP_IQ_TempType_t, data);
}

MI_S32 MI_ISP_IQ_GetTemp(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_TEMP, MI_ISP_IQ_TempType_t, data);
}

MI_S32 MI_ISP_IQ_SetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ROI, MI_ISP_IQ_ROIType_t, data);
}

MI_S32 MI_ISP_IQ_GetROI(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ROIType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ROI, MI_ISP_IQ_ROIType_t, data);
}

MI_S32 MI_ISP_IQ_GetTempInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_TempInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_TEMP_INFO, MI_ISP_IQ_TempInfoType_t, data);
}

MI_S32 MI_ISP_IQ_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data)
{
    MI_S32 s32Ret1;
    MI_S32 s32Ret2;

    s32Ret1 = MI_ISP_AE_SetDayNightDetection(DevId, Channel, (MI_ISP_AE_DaynightDetectionType_t *)data);
    s32Ret2 = MI_ISP_AWB_SetDayNightDetection(DevId, Channel, (MI_ISP_AWB_DaynightDetectionType_t *)data);

    return s32Ret1 != MI_SUCCESS ? s32Ret1 : s32Ret2;
}

MI_S32 MI_ISP_IQ_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightDetectionType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_DAYNIGHT_DETECTION, MI_ISP_IQ_DaynightDetectionType_t, data);
}

MI_S32 MI_ISP_IQ_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_DaynightInfoType_t *data)
{
    MI_S32 s32Ret1;
    MI_S32 s32Ret2;

    s32Ret1 = MI_ISP_AE_QueryDayNightInfo(DevId, Channel, (MI_ISP_AE_DaynightInfoType_t *)data);
    s32Ret2 = MI_ISP_AWB_QueryDayNightInfo(DevId, Channel, (MI_ISP_AWB_DaynightInfoType_t *)data);

    return s32Ret1 != MI_SUCCESS ? s32Ret1 : s32Ret2;
}

MI_S32 MI_ISP_IQ_SetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_ADJ, MI_ISP_IQ_ALSC_ADJ_t, data);
}

MI_S32 MI_ISP_IQ_GetALSC_ADJ(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_ALSC_ADJ_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_IQ_ALSC_ADJ, MI_ISP_IQ_ALSC_ADJ_t, data);
}

MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HistWeightYType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_HIST_WEIGHT_Y, MI_ISP_AE_HistWeightYType_t, data);
}

MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_QUERY_EXPOSURE_INFO, MI_ISP_AE_ExpoInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_EV_COMP, MI_ISP_AE_EvCompType_t, data);
}

MI_S32 MI_ISP_AE_GetEvComp(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_EvCompType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_EV_COMP, MI_ISP_AE_EvCompType_t, data);
}

MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_EXPO_MODE, MI_ISP_AE_ModeType_e, data);
}

MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ModeType_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_EXPO_MODE, MI_ISP_AE_ModeType_e, data);
}

MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_MANUAL_EXPO, MI_ISP_AE_ExpoValueType_t, data);
}

MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_MANUAL_EXPO, MI_ISP_AE_ExpoValueType_t, data);
}

MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_MANUAL_EXPO_SHORT, MI_ISP_AE_ExpoValueType_t, data);
}

MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoValueType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_MANUAL_EXPO_SHORT, MI_ISP_AE_ExpoValueType_t, data);
}

MI_S32 MI_ISP_AE_SetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_STATE, MI_ISP_AE_SmStateType_e, data);
}

MI_S32 MI_ISP_AE_GetState(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_SmStateType_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_STATE, MI_ISP_AE_SmStateType_e, data);
}

MI_S32 MI_ISP_AE_SetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_TARGET, MI_ISP_AE_IntpLutType_t, data);
}

MI_S32 MI_ISP_AE_GetTarget(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IntpLutType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_TARGET, MI_ISP_AE_IntpLutType_t, data);
}

MI_S32 MI_ISP_AE_SetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_CONVERGE, MI_ISP_AE_ConvConditonType_t, data);
}

MI_S32 MI_ISP_AE_GetConverge(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ConvConditonType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_CONVERGE, MI_ISP_AE_ConvConditonType_t, data);
}

MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_EXPOSURE_LIMIT, MI_ISP_AE_ExpoLimitType_t, data);
}

MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoLimitType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_EXPOSURE_LIMIT, MI_ISP_AE_ExpoLimitType_t, data);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, MI_ISP_AE_ExpoTableType_t, data);
}

MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, MI_ISP_AE_ExpoTableType_t, data);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, MI_ISP_AE_ExpoTableType_t, data);
}

MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_ExpoTableType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, MI_ISP_AE_ExpoTableType_t, data);
}

MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_WINDOW_WGT_MODE, MI_ISP_AE_WinWeightModeType_e, data);
}

MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_WINDOW_WGT_MODE, MI_ISP_AE_WinWeightModeType_e, data);
}

MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_WINDOW_WGT, MI_ISP_AE_WinWeightType_t, data);
}

MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_WinWeightType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_WINDOW_WGT, MI_ISP_AE_WinWeightType_t, data);
}

MI_S32 MI_ISP_AE_SetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_FLICKER, MI_ISP_AE_FlickerType_e, data);
}

MI_S32 MI_ISP_AE_GetFlicker(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerType_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_FLICKER, MI_ISP_AE_FlickerType_e, data);
}

MI_S32 MI_ISP_AE_SetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_FLICKER_EX, MI_ISP_AE_FlickerExType_t, data);
}

MI_S32 MI_ISP_AE_GetFlickerEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_FLICKER_EX, MI_ISP_AE_FlickerExType_t, data);
}

MI_S32 MI_ISP_AE_QueryFlickerInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_FlickerExInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_QUERY_FLICKER_EX_INFO, MI_ISP_AE_FlickerExInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY, MI_ISP_AE_StrategyType_t, data);
}

MI_S32 MI_ISP_AE_GetStrategy(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY, MI_ISP_AE_StrategyType_t, data);
}

MI_S32 MI_ISP_AE_SetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY_EX, MI_ISP_AE_StrategyExType_t, data);
}

MI_S32 MI_ISP_AE_GetStrategyEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY_EX, MI_ISP_AE_StrategyExType_t, data);
}

MI_S32 MI_ISP_AE_SetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY_EX_ADV, MI_ISP_AE_StrategyExAdvType_t, data);
}

MI_S32 MI_ISP_AE_GetStrategyExAdv(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExAdvType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_STRATEGY_EX_ADV, MI_ISP_AE_StrategyExAdvType_t, data);
}

MI_S32 MI_ISP_AE_QueryStrategyExInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StrategyExInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO, MI_ISP_AE_StrategyExInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_RGBIRExposureAttr, MI_ISP_AE_RgbirAeType_t, data);
}

MI_S32 MI_ISP_AE_GetRgbirAe(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_RgbirAeType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_RGBIRExposureAttr, MI_ISP_AE_RgbirAeType_t, data);
}

MI_S32 MI_ISP_AE_SetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_HDR, MI_ISP_AE_HdrType_t, data);
}

MI_S32 MI_ISP_AE_GetHdr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HdrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_HDR, MI_ISP_AE_HdrType_t, data);
}

MI_S32 MI_ISP_AE_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_STABILIZER, MI_ISP_AE_StabilizerType_t, data);
}

MI_S32 MI_ISP_AE_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_StabilizerType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_STABILIZER, MI_ISP_AE_StabilizerType_t, data);
}

MI_S32 MI_ISP_AE_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_DAYNIGHT_DETECTION, MI_ISP_AE_DaynightDetectionType_t, data);
}

MI_S32 MI_ISP_AE_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightDetectionType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_DAYNIGHT_DETECTION, MI_ISP_AE_DaynightDetectionType_t, data);
}

MI_S32 MI_ISP_AE_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_DaynightInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_QUERY_DAYNIGHT_INFO, MI_ISP_AE_DaynightInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_POWERLINE, MI_ISP_AE_PowerLineType_t, data);
}

MI_S32 MI_ISP_AE_GetPowerLine(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_POWERLINE, MI_ISP_AE_PowerLineType_t, data);
}

MI_S32 MI_ISP_AE_QueryPowerLineInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_PowerLineInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_QUERY_POWERLINE_INFO, MI_ISP_AE_PowerLineInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_LUMA_WGT, MI_ISP_AE_LumaWgtType_t, data);
}

MI_S32 MI_ISP_AE_GetLumaWgt(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_LumaWgtType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_LUMA_WGT, MI_ISP_AE_LumaWgtType_t, data);
}

MI_S32 MI_ISP_AE_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_VerInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_VERSION_INFO, MI_ISP_AE_VerInfoType_t, data);
}

MI_S32 MI_ISP_AE_SetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AE_IRISAE, MI_ISP_AE_IrisAEType_t, data);
}

MI_S32 MI_ISP_AE_GetIrisAE(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_IrisAEType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AE_IRISAE, MI_ISP_AE_IrisAEType_t, data);
}

MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_QueryInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO, MI_ISP_AWB_QueryInfoType_t, data);
}

MI_S32 MI_ISP_AWB_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_ATTR, MI_ISP_AWB_AttrType_t, data);
}

MI_S32 MI_ISP_AWB_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_ATTR, MI_ISP_AWB_AttrType_t, data);
}

MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_ATTR_EX, MI_ISP_AWB_AttrExType_t, data);
}

MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_AttrExType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_ATTR_EX, MI_ISP_AWB_AttrExType_t, data);
}

MI_S32 MI_ISP_AWB_SetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_MULTI_LS_ATTR, MI_ISP_AWB_MultiLsType_t, data);
}

MI_S32 MI_ISP_AWB_GetMultiLsAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_MultiLsType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_MULTI_LS_ATTR, MI_ISP_AWB_MultiLsType_t, data);
}

MI_S32 MI_ISP_AWB_SetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_CT_WEIGHT, MI_ISP_AWB_CtWeightType_t, data);
}

MI_S32 MI_ISP_AWB_GetCtWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtWeightType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_CT_WEIGHT, MI_ISP_AWB_CtWeightType_t, data);
}

MI_S32 MI_ISP_AWB_SetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_PLUGIN_WBCT, MI_ISP_AWB_CtCaliType_t, data);
}

MI_S32 MI_ISP_AWB_GetCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtCaliType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_PLUGIN_WBCT, MI_ISP_AWB_CtCaliType_t, data);
}

MI_S32 MI_ISP_AWB_GetCurCtCaliAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CurCtCaliType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_PLUGIN_CUR_WBCT, MI_ISP_AWB_CurCtCaliType_t, data);
}

MI_S32 MI_ISP_AWB_GetCtStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtStatisticsType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_PLUGIN_AWBCTStats, MI_ISP_AWB_CtStatisticsType_t, data);
}

MI_S32 MI_ISP_AWB_SetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_CTMWB, MI_ISP_AWB_CtmwbParam_t, data);
}

MI_S32 MI_ISP_AWB_GetCtMwbAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_CtmwbParam_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_CTMWB, MI_ISP_AWB_CtmwbParam_t, data);
}

MI_S32 MI_ISP_AWB_SetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_DAYNIGHT_DETECTION, MI_ISP_AWB_DaynightDetectionType_t, data);
}

MI_S32 MI_ISP_AWB_GetDayNightDetection(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightDetectionType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_DAYNIGHT_DETECTION, MI_ISP_AWB_DaynightDetectionType_t, data);
}

MI_S32 MI_ISP_AWB_QueryDayNightInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_DaynightInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_QUERY_DAYNIGHT_INFO, MI_ISP_AWB_DaynightInfoType_t, data);
}

MI_S32 MI_ISP_AWB_SetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_STABILIZER, MI_ISP_AWB_StabilizerType_t, data);
}

MI_S32 MI_ISP_AWB_GetStabilizer(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StabilizerType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_STABILIZER, MI_ISP_AWB_StabilizerType_t, data);
}

MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_SPECIALCASE, MI_ISP_AWB_SpecialCaseType_t, data);
}

MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_SPECIALCASE, MI_ISP_AWB_SpecialCaseType_t, data);
}

MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO, MI_ISP_AWB_SpecialCaseInfoType_t, data);
}

MI_S32 MI_ISP_AWB_SetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_STATIS_FILTER, MI_ISP_AWB_StatisFilterType_t, data);
}

MI_S32 MI_ISP_AWB_GetStatisFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisFilterType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_STATIS_FILTER, MI_ISP_AWB_StatisFilterType_t, data);
}

MI_S32 MI_ISP_AWB_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_VerInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_VERSION_INFO, MI_ISP_AWB_VerInfoType_t, data);
}

MI_S32 MI_ISP_AWB_SetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_STATIS_NR, MI_ISP_AWB_StatisNrType_t, data);
}

MI_S32 MI_ISP_AWB_GetStatisNr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_StatisNrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_STATIS_NR, MI_ISP_AWB_StatisNrType_t, data);
}

MI_S32 MI_ISP_AWB_SetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_INCLUDE_AREA, MI_ISP_AWB_IncludeAreaType_t, data);
}

MI_S32 MI_ISP_AWB_GetIncludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_IncludeAreaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_INCLUDE_AREA, MI_ISP_AWB_IncludeAreaType_t, data);
}

MI_S32 MI_ISP_AWB_SetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AWB_EXCLUDE_AREA, MI_ISP_AWB_ExcludeAreaType_t, data);
}

MI_S32 MI_ISP_AWB_GetExcludeArea(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ExcludeAreaType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_EXCLUDE_AREA, MI_ISP_AWB_ExcludeAreaType_t, data);
}

MI_S32 MI_ISP_AWB_QueryProAttrInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_ProAttrInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AWB_QUERY_PROATTR_INFO, MI_ISP_AWB_ProAttrInfoType_t, data);
}

MI_S32 MI_ISP_AF_QueryInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_QueryInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_QUERY_FOCUS_INFO, MI_ISP_AF_QueryInfoType_t, data);
}

MI_S32 MI_ISP_AF_SetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_WIN, MI_ISP_AF_HwWinType_t, data);
}

MI_S32 MI_ISP_AF_GetHwWin(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwWinType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_WIN, MI_ISP_AF_HwWinType_t, data);
}

MI_S32 MI_ISP_AF_SetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_FILTER_ATTR, MI_ISP_AF_HwFilterAttrType_t, data);
}

MI_S32 MI_ISP_AF_GetHwFilterAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterAttrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_FILTER_ATTR, MI_ISP_AF_HwFilterAttrType_t, data);
}

MI_S32 MI_ISP_AF_SetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_FILTERSQ, MI_ISP_AF_HwFilterSqType_t, data);
}

MI_S32 MI_ISP_AF_GetHwFilterSq(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwFilterSqType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_FILTERSQ, MI_ISP_AF_HwFilterSqType_t, data);
}

MI_S32 MI_ISP_AF_SetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_BNR, MI_ISP_AF_HwBnrType_t, data);
}

MI_S32 MI_ISP_AF_GetHwBnr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwBnrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_BNR, MI_ISP_AF_HwBnrType_t, data);
}

MI_S32 MI_ISP_AF_SetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_YPARAM, MI_ISP_AF_HwYParamType_t, data);
}

MI_S32 MI_ISP_AF_GetHwYParam(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYParamType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_YPARAM, MI_ISP_AF_HwYParamType_t, data);
}

MI_S32 MI_ISP_AF_SetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_SOURCE, MI_ISP_AF_HwSourceType_e, data);
}

MI_S32 MI_ISP_AF_GetHwSource(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwSourceType_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_SOURCE, MI_ISP_AF_HwSourceType_e, data);
}

MI_S32 MI_ISP_AF_SetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_PREFILTER, MI_ISP_AF_HwPrefilterType_t, data);
}

MI_S32 MI_ISP_AF_GetHwPreFilter(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPrefilterType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_PREFILTER, MI_ISP_AF_HwPrefilterType_t, data);
}

MI_S32 MI_ISP_AF_SetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_YMAP, MI_ISP_AF_HwYMapType_t, data);
}

MI_S32 MI_ISP_AF_GetHwYMap(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwYMapType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_YMAP, MI_ISP_AF_HwYMapType_t, data);
}

MI_S32 MI_ISP_AF_SetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_LDG, MI_ISP_AF_HwLdgType_t, data);
}

MI_S32 MI_ISP_AF_GetHwLdg(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwLdgType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_LDG, MI_ISP_AF_HwLdgType_t, data);
}

MI_S32 MI_ISP_AF_SetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_HW_PEAK_MODE, MI_ISP_AF_HwPeakModeType_t, data);
}

MI_S32 MI_ISP_AF_GetHwPeakMode(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_HwPeakModeType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_HW_PEAK_MODE, MI_ISP_AF_HwPeakModeType_t, data);
}

MI_S32 MI_ISP_AF_SetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_ATTR, MI_ISP_AF_AttrType_t, data);
}

MI_S32 MI_ISP_AF_GetAttr(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AttrType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_ATTR, MI_ISP_AF_AttrType_t, data);
}

MI_S32 MI_ISP_AF_SetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_MOTOR, MI_ISP_AF_MotorType_t, data);
}

MI_S32 MI_ISP_AF_GetMotor(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_MotorType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_MOTOR, MI_ISP_AF_MotorType_t, data);
}

MI_S32 MI_ISP_AF_SetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_ACC_WEIGHT, MI_ISP_AF_AccWeightType_t, data);
}

MI_S32 MI_ISP_AF_GetAccWeight(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_AccWeightType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_ACC_WEIGHT, MI_ISP_AF_AccWeightType_t, data);
}

MI_S32 MI_ISP_AF_SetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_ONESHOT, MI_ISP_AF_OneShotType_t, data);
}

MI_S32 MI_ISP_AF_GetOneShot(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_OneShotType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_ONESHOT, MI_ISP_AF_OneShotType_t, data);
}

MI_S32 MI_ISP_AF_SetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_SCENE_CHANGE, MI_ISP_AF_SceneChangeType_t, data);
}

MI_S32 MI_ISP_AF_GetSceneChange(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SceneChangeType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_SCENE_CHANGE, MI_ISP_AF_SceneChangeType_t, data);
}

MI_S32 MI_ISP_AF_SetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_SEARCH_START, MI_ISP_AF_SearchStartType_t, data);
}

MI_S32 MI_ISP_AF_GetSearchStart(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchStartType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_SEARCH_START, MI_ISP_AF_SearchStartType_t, data);
}

MI_S32 MI_ISP_AF_SetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_AF_SEARCH, MI_ISP_AF_SearchType_t, data);
}

MI_S32 MI_ISP_AF_GetSearch(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_SearchType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_SEARCH, MI_ISP_AF_SearchType_t, data);
}

MI_S32 MI_ISP_AF_GetVersionInfo(MI_U32 DevId, MI_U32 Channel, MI_ISP_AF_VerInfoType_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_AF_VERSION_INFO, MI_ISP_AF_VerInfoType_t, data);
}

MI_S32 MI_ISP_IQ_SetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    switch (ApiId)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            MI_ISP_SET(MI_ISP_IQ_SetVersionInfo, MI_ISP_IQ_VersionInfoType_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            MI_ISP_SET(MI_ISP_IQ_SetColorToGray, MI_ISP_IQ_ColorToGrayType_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            MI_ISP_SET(MI_ISP_IQ_SetContrast, MI_ISP_IQ_ContrastType_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            MI_ISP_SET(MI_ISP_IQ_SetBrightness, MI_ISP_IQ_BrightnessType_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            MI_ISP_SET(MI_ISP_IQ_SetLightness, MI_ISP_IQ_LightnessType_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            MI_ISP_SET(MI_ISP_IQ_SetRgbGamma, MI_ISP_IQ_RgbGammaType_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            MI_ISP_SET(MI_ISP_IQ_SetYuvGamma, MI_ISP_IQ_YuvGammaType_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            MI_ISP_SET(MI_ISP_IQ_SetSaturation, MI_ISP_IQ_SaturationType_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            MI_ISP_SET(MI_ISP_IQ_SetDefog, MI_ISP_IQ_DefogType_t);
            break;
        case ID_API_ISP_IQ_CCM:
            MI_ISP_SET(MI_ISP_IQ_SetRgbMatrix, MI_ISP_IQ_RgbMatrixType_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            MI_ISP_SET(MI_ISP_IQ_SetFalseColor, MI_ISP_IQ_FalseColorType_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            MI_ISP_SET(MI_ISP_IQ_SetNr3d, MI_ISP_IQ_Nr3dType_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            MI_ISP_SET(MI_ISP_IQ_SetNrDeSpike, MI_ISP_IQ_NrDespikeType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            MI_ISP_SET(MI_ISP_IQ_SetNrChroma, MI_ISP_IQ_NrChromaType_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            MI_ISP_SET(MI_ISP_IQ_SetSharpness, MI_ISP_IQ_SharpnessType_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            MI_ISP_SET(MI_ISP_IQ_SetCrossTalk, MI_ISP_IQ_CrosstalkType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            MI_ISP_SET(MI_ISP_IQ_SetObc, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            MI_ISP_SET(MI_ISP_IQ_SetObcP1, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_WDR:
            MI_ISP_SET(MI_ISP_IQ_SetWdr, MI_ISP_IQ_WdrType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            MI_ISP_SET(MI_ISP_IQ_SetDynamicDp, MI_ISP_IQ_DynamicDpType_t);
            break;
        case ID_API_ISP_IQ_HSV:
            MI_ISP_SET(MI_ISP_IQ_SetHsv, MI_ISP_IQ_HsvType_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            MI_ISP_SET(MI_ISP_IQ_SetRgbir, MI_ISP_IQ_RgbirType_t);
            break;
        case ID_API_ISP_IQ_FPN:
            MI_ISP_SET(MI_ISP_IQ_SetFpn, MI_ISP_IQ_FpnType_t);
            break;
        case ID_API_ISP_IQ_PFC:
            MI_ISP_SET(MI_ISP_IQ_SetPfc, MI_ISP_IQ_PfcType_t);
            break;
        case ID_API_ISP_IQ_DM:
            MI_ISP_SET(MI_ISP_IQ_SetDemosaic, MI_ISP_IQ_DemosaicType_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            MI_ISP_SET(MI_ISP_IQ_SetColorTrans, MI_ISP_IQ_ColorTransType_t);
            break;
        case ID_API_ISP_IQ_HDR:
            MI_ISP_SET(MI_ISP_IQ_SetHdr, MI_ISP_IQ_HdrType_t);
            break;
        case ID_API_ISP_IQ_LSC:
            MI_ISP_SET(MI_ISP_IQ_SetLsc, MI_ISP_IQ_LscType_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            MI_ISP_SET(MI_ISP_IQ_SetIqMode, MI_ISP_IQ_ParamMode_e);
            break;
        case ID_API_ISP_IQ_R2Y:
            MI_ISP_SET(MI_ISP_IQ_SetR2Y, MI_ISP_IQ_R2YType_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            MI_ISP_SET(MI_ISP_IQ_SetAlsc, MI_ISP_IQ_AlscType_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            MI_ISP_SET(MI_ISP_IQ_SetLscCtrl, MI_ISP_IQ_LscCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            MI_ISP_SET(MI_ISP_IQ_SetAlscCtrl, MI_ISP_IQ_AlscCtrlType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            MI_ISP_SET(MI_ISP_IQ_SetDynamicDpCluster, MI_ISP_IQ_DynamicDpClusterType_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            MI_ISP_SET(MI_ISP_IQ_SetNrLumaAdv, MI_ISP_IQ_NrLumaAdvType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            MI_ISP_SET(MI_ISP_IQ_SetNrChromaAdv, MI_ISP_IQ_NrChromaAdvType_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            MI_ISP_SET(MI_ISP_IQ_SetPfcEx, MI_ISP_IQ_PfcExType_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            MI_ISP_SET(MI_ISP_IQ_SetHdrEx, MI_ISP_IQ_HdrExType_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            MI_ISP_SET(MI_ISP_IQ_SetShpEx, MI_ISP_IQ_SharpnessExType_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            MI_ISP_SET(MI_ISP_IQ_SetNr3dEx, MI_ISP_IQ_Nr3dExType_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            MI_ISP_SET(MI_ISP_IQ_SetDummy, MI_ISP_IQ_DummyType_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            MI_ISP_SET(MI_ISP_IQ_SetDummyEx, MI_ISP_IQ_DummyExType_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            MI_ISP_SET(MI_ISP_IQ_SetWdrCurveFull, MI_ISP_IQ_WdrCurveFullType_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            MI_ISP_SET(MI_ISP_IQ_SetAdaptiveGamma, MI_ISP_IQ_AdaptiveGammaType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            MI_ISP_SET(MI_ISP_IQ_SetNrChromaPre, MI_ISP_IQ_NrChromaPreType_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            MI_ISP_SET(MI_ISP_IQ_SetTemp, MI_ISP_IQ_TempType_t);
            break;
        case ID_API_ISP_IQ_DAYNIGHT_DETECTION:
            MI_ISP_SET(MI_ISP_IQ_SetDayNightDetection, MI_ISP_IQ_DaynightDetectionType_t);
            break;
        case ID_API_ISP_IQ_WDR_NR:
            MI_ISP_SET(MI_ISP_IQ_SetWdrNr, MI_ISP_IQ_WdrNrType_t);
            break;
        case ID_API_ISP_IQ_DARKSHADING:
            MI_ISP_SET(MI_ISP_IQ_SetDarkShading, MI_ISP_IQ_DarkShadingType_t);
            break;
        case ID_API_ISP_IQ_WDR_LTM:
            MI_ISP_SET(MI_ISP_IQ_SetWdrLtm, MI_ISP_IQ_WdrLtmType_t);
            break;
        case ID_API_ISP_IQ_CT_EX:
            MI_ISP_SET(MI_ISP_IQ_SetColorTrans_EX, MI_ISP_IQ_CTExType_t);
            break;
        case ID_API_ISP_IQ_FPN_CTRL:
            MI_ISP_SET(MI_ISP_IQ_SetFpnCtrl, MI_ISP_IQ_FpnCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_REL:
            MI_ISP_SET(MI_ISP_IQ_SetAlscRel, MI_ISP_IQ_AlscRelType_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            MI_ISP_SET(MI_ISP_IQ_SetALSC_ADJ, MI_ISP_IQ_ALSC_ADJ_t);
            break;
        case ID_API_ISP_IQ_ROI:
            MI_ISP_SET(MI_ISP_IQ_SetROI, MI_ISP_IQ_ROIType_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            MI_ISP_SET(MI_ISP_AE_SetEvComp, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            MI_ISP_SET(MI_ISP_AE_SetExpoMode, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            MI_ISP_SET(MI_ISP_AE_SetManualExpo, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            MI_ISP_SET(MI_ISP_AE_SetState, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            MI_ISP_SET(MI_ISP_AE_SetTarget, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            MI_ISP_SET(MI_ISP_AE_SetConverge, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            MI_ISP_SET(MI_ISP_AE_SetExposureLimit, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            MI_ISP_SET(MI_ISP_AE_SetPlainLongExpoTable, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            MI_ISP_SET(MI_ISP_AE_SetPlainShortExpoTable, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            MI_ISP_SET(MI_ISP_AE_SetWinWgtType, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            MI_ISP_SET(MI_ISP_AE_SetWinWgt, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            MI_ISP_SET(MI_ISP_AE_SetFlicker, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_STRATEGY:
            MI_ISP_SET(MI_ISP_AE_SetStrategy, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            MI_ISP_SET(MI_ISP_AE_SetRgbirAe, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            MI_ISP_SET(MI_ISP_AE_SetHdr, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            MI_ISP_SET(MI_ISP_AE_SetManualShortExpo, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            MI_ISP_SET(MI_ISP_AE_SetFlickerEx, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            MI_ISP_SET(MI_ISP_AE_SetStabilizer, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            MI_ISP_SET(MI_ISP_AE_SetStrategyEx, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            MI_ISP_SET(MI_ISP_AE_SetStrategyExAdv, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            MI_ISP_SET(MI_ISP_AE_SetLumaWgt, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            MI_ISP_SET(MI_ISP_AE_SetPowerLine, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AE_IRISAE:
            MI_ISP_SET(MI_ISP_AE_SetIrisAE, MI_ISP_AE_IrisAEType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            MI_ISP_SET(MI_ISP_AWB_SetAttr, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            MI_ISP_SET(MI_ISP_AWB_SetAttrEx, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            MI_ISP_SET(MI_ISP_AWB_SetMultiLsAttr, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CT_WEIGHT:
            MI_ISP_SET(MI_ISP_AWB_SetCtWeight, MI_ISP_AWB_CtWeightType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            MI_ISP_SET(MI_ISP_AWB_SetCtMwbAttr, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            MI_ISP_SET(MI_ISP_AWB_SetStabilizer, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            MI_ISP_SET(MI_ISP_AWB_SetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            MI_ISP_SET(MI_ISP_AWB_SetStatisFilter, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            MI_ISP_SET(MI_ISP_AWB_SetStatisNr, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AWB_INCLUDE_AREA:
            MI_ISP_SET(MI_ISP_AWB_SetIncludeArea, MI_ISP_AWB_IncludeAreaType_t);
            break;
        case ID_API_ISP_AWB_EXCLUDE_AREA:
            MI_ISP_SET(MI_ISP_AWB_SetExcludeArea, MI_ISP_AWB_ExcludeAreaType_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            MI_ISP_SET(MI_ISP_AF_SetHwWin, MI_ISP_AF_HwWinType_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            MI_ISP_SET(MI_ISP_AF_SetHwFilterAttr, MI_ISP_AF_HwFilterAttrType_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            MI_ISP_SET(MI_ISP_AF_SetHwFilterSq, MI_ISP_AF_HwFilterSqType_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            MI_ISP_SET(MI_ISP_AF_SetHwYParam, MI_ISP_AF_HwYParamType_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            MI_ISP_SET(MI_ISP_AF_SetHwSource, MI_ISP_AF_HwSourceType_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            MI_ISP_SET(MI_ISP_AF_SetHwPreFilter, MI_ISP_AF_HwPrefilterType_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            MI_ISP_SET(MI_ISP_AF_SetHwYMap, MI_ISP_AF_HwYMapType_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            MI_ISP_SET(MI_ISP_AF_SetHwLdg, MI_ISP_AF_HwLdgType_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            MI_ISP_SET(MI_ISP_AF_SetHwBnr, MI_ISP_AF_HwBnrType_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            MI_ISP_SET(MI_ISP_AF_SetHwPeakMode, MI_ISP_AF_HwPeakModeType_t);
            break;
        case ID_API_ISP_AF_ATTR:
            MI_ISP_SET(MI_ISP_AF_SetAttr, MI_ISP_AF_AttrType_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            MI_ISP_SET(MI_ISP_AF_SetMotor, MI_ISP_AF_MotorType_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            MI_ISP_SET(MI_ISP_AF_SetAccWeight, MI_ISP_AF_AccWeightType_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            MI_ISP_SET(MI_ISP_AF_SetOneShot, MI_ISP_AF_OneShotType_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            MI_ISP_SET(MI_ISP_AF_SetSceneChange, MI_ISP_AF_SceneChangeType_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            MI_ISP_SET(MI_ISP_AF_SetSearchStart, MI_ISP_AF_SearchStartType_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            MI_ISP_SET(MI_ISP_AF_SetSearch, MI_ISP_AF_SearchType_t);
            break;
        case ID_API_CALIBRATION_30_ApplyAWB:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_AWB);
            break;
        case ID_API_CALIBRATION_30_ApplyOBC:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_OBC);
            break;
        case ID_API_CALIBRATION_30_ApplySDC:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_SDC);
            break;
        case ID_API_CALIBRATION_30_ApplyALSC:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_ALSC);
            break;
        case ID_API_CALIBRATION_30_ApplyLSC:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_LSC);
            break;
        case ID_API_CALIBRATION_30_ApplyNE:
            ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, pApiBuf, ApiLen, E_SS_CALI_ITEM_NE);
            break;
        case ID_API_PLUGIN_WBCT:
            MI_ISP_SET(MI_ISP_AWB_SetCtCaliAttr, MI_ISP_AWB_CtCaliType_t);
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
        case ID_API_ISP_IQ_VERSION_INFO:
            MI_ISP_GET(MI_ISP_IQ_GetVersionInfo, MI_ISP_IQ_VersionInfoType_t);
            break;
        case ID_API_ISP_IQ_PARAM_INIT_STATUS:
            MI_ISP_GET(MI_ISP_IQ_GetParaInitStatus, MI_ISP_IQ_ParamInitInfoType_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            MI_ISP_GET(MI_ISP_IQ_GetColorToGray, MI_ISP_IQ_ColorToGrayType_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            MI_ISP_GET(MI_ISP_IQ_GetContrast, MI_ISP_IQ_ContrastType_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            MI_ISP_GET(MI_ISP_IQ_GetBrightness, MI_ISP_IQ_BrightnessType_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            MI_ISP_GET(MI_ISP_IQ_GetLightness, MI_ISP_IQ_LightnessType_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            MI_ISP_GET(MI_ISP_IQ_GetRgbGamma, MI_ISP_IQ_RgbGammaType_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            MI_ISP_GET(MI_ISP_IQ_GetYuvGamma, MI_ISP_IQ_YuvGammaType_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            MI_ISP_GET(MI_ISP_IQ_GetSaturation, MI_ISP_IQ_SaturationType_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            MI_ISP_GET(MI_ISP_IQ_GetDefog, MI_ISP_IQ_DefogType_t);
            break;
        case ID_API_ISP_IQ_CCM:
            MI_ISP_GET(MI_ISP_IQ_GetRgbMatrix, MI_ISP_IQ_RgbMatrixType_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            MI_ISP_GET(MI_ISP_IQ_GetFalseColor, MI_ISP_IQ_FalseColorType_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            MI_ISP_GET(MI_ISP_IQ_GetNr3d, MI_ISP_IQ_Nr3dType_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            MI_ISP_GET(MI_ISP_IQ_GetNrDeSpike, MI_ISP_IQ_NrDespikeType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            MI_ISP_GET(MI_ISP_IQ_GetNrChroma, MI_ISP_IQ_NrChromaType_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            MI_ISP_GET(MI_ISP_IQ_GetSharpness, MI_ISP_IQ_SharpnessType_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            MI_ISP_GET(MI_ISP_IQ_GetCrossTalk, MI_ISP_IQ_CrosstalkType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            MI_ISP_GET(MI_ISP_IQ_GetObc, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            MI_ISP_GET(MI_ISP_IQ_GetObcP1, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_WDR:
            MI_ISP_GET(MI_ISP_IQ_GetWdr, MI_ISP_IQ_WdrType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            MI_ISP_GET(MI_ISP_IQ_GetDynamicDp, MI_ISP_IQ_DynamicDpType_t);
            break;
        case ID_API_ISP_IQ_HSV:
            MI_ISP_GET(MI_ISP_IQ_GetHsv, MI_ISP_IQ_HsvType_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            MI_ISP_GET(MI_ISP_IQ_GetRgbir, MI_ISP_IQ_RgbirType_t);
            break;
        case ID_API_ISP_IQ_FPN:
            MI_ISP_GET(MI_ISP_IQ_GetFpn, MI_ISP_IQ_FpnType_t);
            break;
        case ID_API_ISP_IQ_PFC:
            MI_ISP_GET(MI_ISP_IQ_GetPfc, MI_ISP_IQ_PfcType_t);
            break;
        case ID_API_ISP_IQ_DM:
            MI_ISP_GET(MI_ISP_IQ_GetDemosaic, MI_ISP_IQ_DemosaicType_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            MI_ISP_GET(MI_ISP_IQ_GetColorTrans, MI_ISP_IQ_ColorTransType_t);
            break;
        case ID_API_ISP_IQ_HDR:
            MI_ISP_GET(MI_ISP_IQ_GetHdr, MI_ISP_IQ_HdrType_t);
            break;
        case ID_API_ISP_IQ_LSC:
            MI_ISP_GET(MI_ISP_IQ_GetLsc, MI_ISP_IQ_LscType_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            MI_ISP_GET(MI_ISP_IQ_GetIqMode, MI_ISP_IQ_ParamMode_e);
            break;
        case ID_API_ISP_IQ_R2Y:
            MI_ISP_GET(MI_ISP_IQ_GetR2Y, MI_ISP_IQ_R2YType_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            MI_ISP_GET(MI_ISP_IQ_GetAlsc, MI_ISP_IQ_AlscType_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            MI_ISP_GET(MI_ISP_IQ_GetLscCtrl, MI_ISP_IQ_LscCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            MI_ISP_GET(MI_ISP_IQ_GetAlscCtrl, MI_ISP_IQ_AlscCtrlType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            MI_ISP_GET(MI_ISP_IQ_GetDynamicDpCluster, MI_ISP_IQ_DynamicDpClusterType_t);
            break;
        case ID_API_ISP_IQ_QUERY_CCM_INFO:
            MI_ISP_GET(MI_ISP_IQ_QueryCcmInfo, MI_ISP_IQ_CcmInfoType_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            MI_ISP_GET(MI_ISP_IQ_GetNrLumaAdv, MI_ISP_IQ_NrLumaAdvType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            MI_ISP_GET(MI_ISP_IQ_GetNrChromaAdv, MI_ISP_IQ_NrChromaAdvType_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            MI_ISP_GET(MI_ISP_IQ_GetPfcEx, MI_ISP_IQ_PfcExType_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            MI_ISP_GET(MI_ISP_IQ_GetHdrEx, MI_ISP_IQ_HdrExType_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            MI_ISP_GET(MI_ISP_IQ_GetShpEx, MI_ISP_IQ_SharpnessExType_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            MI_ISP_GET(MI_ISP_IQ_GetNr3dEx, MI_ISP_IQ_Nr3dExType_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            MI_ISP_GET(MI_ISP_IQ_GetDummy, MI_ISP_IQ_DummyType_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            MI_ISP_GET(MI_ISP_IQ_GetDummyEx, MI_ISP_IQ_DummyExType_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            MI_ISP_GET(MI_ISP_IQ_GetWdrCurveFull, MI_ISP_IQ_WdrCurveFullType_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            MI_ISP_GET(MI_ISP_IQ_GetAdaptiveGamma, MI_ISP_IQ_AdaptiveGammaType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            MI_ISP_GET(MI_ISP_IQ_GetNrChromaPre, MI_ISP_IQ_NrChromaPreType_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            MI_ISP_GET(MI_ISP_IQ_GetTemp, MI_ISP_IQ_TempType_t);
            break;
        case ID_API_ISP_IQ_TEMP_INFO:
            MI_ISP_GET(MI_ISP_IQ_GetTempInfo, MI_ISP_IQ_TempInfoType_t);
            break;
        case ID_API_ISP_IQ_DAYNIGHT_DETECTION:
            MI_ISP_GET(MI_ISP_IQ_GetDayNightDetection, MI_ISP_IQ_DaynightDetectionType_t);
            break;
        case ID_API_ISP_IQ_QUERY_DAYNIGHT_INFO:
            MI_ISP_GET(MI_ISP_IQ_QueryDayNightInfo, MI_ISP_IQ_DaynightInfoType_t);
            break;
        case ID_API_ISP_IQ_WDR_NR:
            MI_ISP_GET(MI_ISP_IQ_GetWdrNr, MI_ISP_IQ_WdrNrType_t);
            break;
        case ID_API_ISP_IQ_DARKSHADING:
            MI_ISP_GET(MI_ISP_IQ_GetDarkShading, MI_ISP_IQ_DarkShadingType_t);
            break;
        case ID_API_ISP_IQ_WDR_LTM:
            MI_ISP_GET(MI_ISP_IQ_GetWdrLtm, MI_ISP_IQ_WdrLtmType_t);
            break;
        case ID_API_ISP_IQ_CT_EX:
            MI_ISP_GET(MI_ISP_IQ_GetColorTrans_EX, MI_ISP_IQ_CTExType_t);
            break;
        case ID_API_ISP_IQ_FPN_CTRL:
            MI_ISP_GET(MI_ISP_IQ_GetFpnCtrl, MI_ISP_IQ_FpnCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_REL:
            MI_ISP_GET(MI_ISP_IQ_GetAlscRel, MI_ISP_IQ_AlscRelType_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            MI_ISP_GET(MI_ISP_IQ_GetALSC_ADJ, MI_ISP_IQ_ALSC_ADJ_t);
            break;
        case ID_API_ISP_IQ_ROI:
            MI_ISP_GET(MI_ISP_IQ_GetROI, MI_ISP_IQ_ROIType_t);
            break;
        case ID_API_ISP_AE_HIST_WEIGHT_Y:
            MI_ISP_GET(MI_ISP_AE_GetHistoWghtY, MI_ISP_AE_HistWeightYType_t);
            break;
        case ID_API_ISP_AE_QUERY_EXPOSURE_INFO:
            MI_ISP_GET(MI_ISP_AE_QueryExposureInfo, MI_ISP_AE_ExpoInfoType_t);
            break;
        case ID_API_ISP_AE_EV_COMP:
            MI_ISP_GET(MI_ISP_AE_GetEvComp, MI_ISP_AE_EvCompType_t);
            break;
        case ID_API_ISP_AE_EXPO_MODE:
            MI_ISP_GET(MI_ISP_AE_GetExpoMode, MI_ISP_AE_ModeType_e);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO:
            MI_ISP_GET(MI_ISP_AE_GetManualExpo, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_STATE:
            MI_ISP_GET(MI_ISP_AE_GetState, MI_ISP_AE_SmStateType_e);
            break;
        case ID_API_ISP_AE_TARGET:
            MI_ISP_GET(MI_ISP_AE_GetTarget, MI_ISP_AE_IntpLutType_t);
            break;
        case ID_API_ISP_AE_CONVERGE:
            MI_ISP_GET(MI_ISP_AE_GetConverge, MI_ISP_AE_ConvConditonType_t);
            break;
        case ID_API_ISP_AE_EXPOSURE_LIMIT:
            MI_ISP_GET(MI_ISP_AE_GetExposureLimit, MI_ISP_AE_ExpoLimitType_t);
            break;
        case ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE:
            MI_ISP_GET(MI_ISP_AE_GetPlainLongExpoTable, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE:
            MI_ISP_GET(MI_ISP_AE_GetPlainShortExpoTable, MI_ISP_AE_ExpoTableType_t);
            break;
        case ID_API_ISP_AE_WINDOW_WGT_MODE:
            MI_ISP_GET(MI_ISP_AE_GetWinWgtType, MI_ISP_AE_WinWeightModeType_e);
            break;
        case ID_API_ISP_AE_WINDOW_WGT:
            MI_ISP_GET(MI_ISP_AE_GetWinWgt, MI_ISP_AE_WinWeightType_t);
            break;
        case ID_API_ISP_AE_FLICKER:
            MI_ISP_GET(MI_ISP_AE_GetFlicker, MI_ISP_AE_FlickerType_e);
            break;
        case ID_API_ISP_AE_STRATEGY:
            MI_ISP_GET(MI_ISP_AE_GetStrategy, MI_ISP_AE_StrategyType_t);
            break;
        case ID_API_ISP_AE_RGBIRExposureAttr:
            MI_ISP_GET(MI_ISP_AE_GetRgbirAe, MI_ISP_AE_RgbirAeType_t);
            break;
        case ID_API_ISP_AE_HDR:
            MI_ISP_GET(MI_ISP_AE_GetHdr, MI_ISP_AE_HdrType_t);
            break;
        case ID_API_ISP_AE_MANUAL_EXPO_SHORT:
            MI_ISP_GET(MI_ISP_AE_GetManualShortExpo, MI_ISP_AE_ExpoValueType_t);
            break;
        case ID_API_ISP_AE_FLICKER_EX:
            MI_ISP_GET(MI_ISP_AE_GetFlickerEx, MI_ISP_AE_FlickerExType_t);
            break;
        case ID_API_ISP_AE_QUERY_FLICKER_EX_INFO:
            MI_ISP_GET(MI_ISP_AE_QueryFlickerInfo, MI_ISP_AE_FlickerExInfoType_t);
            break;
        case ID_API_ISP_AE_STABILIZER:
            MI_ISP_GET(MI_ISP_AE_GetStabilizer, MI_ISP_AE_StabilizerType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX:
            MI_ISP_GET(MI_ISP_AE_GetStrategyEx, MI_ISP_AE_StrategyExType_t);
            break;
        case ID_API_ISP_AE_QUERY_STRATEGY_EX_INFO:
            MI_ISP_GET(MI_ISP_AE_QueryStrategyExInfo, MI_ISP_AE_StrategyExInfoType_t);
            break;
        case ID_API_ISP_AE_DAYNIGHT_DETECTION:
            MI_ISP_GET(MI_ISP_AE_GetDayNightDetection, MI_ISP_AE_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AE_QUERY_DAYNIGHT_INFO:
            MI_ISP_GET(MI_ISP_AE_QueryDayNightInfo, MI_ISP_AE_DaynightInfoType_t);
            break;
        case ID_API_ISP_AE_STRATEGY_EX_ADV:
            MI_ISP_GET(MI_ISP_AE_GetStrategyExAdv, MI_ISP_AE_StrategyExAdvType_t);
            break;
        case ID_API_ISP_AE_LUMA_WGT:
            MI_ISP_GET(MI_ISP_AE_GetLumaWgt, MI_ISP_AE_LumaWgtType_t);
            break;
        case ID_API_ISP_AE_POWERLINE:
            MI_ISP_GET(MI_ISP_AE_GetPowerLine, MI_ISP_AE_PowerLineType_t);
            break;
        case ID_API_ISP_AE_QUERY_POWERLINE_INFO:
            MI_ISP_GET(MI_ISP_AE_QueryPowerLineInfo, MI_ISP_AE_PowerLineInfoType_t);
            break;
        case ID_API_ISP_AE_IRISAE:
            MI_ISP_GET(MI_ISP_AE_GetIrisAE, MI_ISP_AE_IrisAEType_t);
            break;
        case ID_API_ISP_AE_VERSION_INFO:
            MI_ISP_GET(MI_ISP_AE_GetVersionInfo, MI_ISP_AE_VerInfoType_t);
            break;
        case ID_API_ISP_AWB_QUERY_WHITE_BALANCE_INFO:
            MI_ISP_GET(MI_ISP_AWB_QueryInfo, MI_ISP_AWB_QueryInfoType_t);
            break;
        case ID_API_ISP_AWB_ATTR:
            MI_ISP_GET(MI_ISP_AWB_GetAttr, MI_ISP_AWB_AttrType_t);
            break;
        case ID_API_ISP_AWB_ATTR_EX:
            MI_ISP_GET(MI_ISP_AWB_GetAttrEx, MI_ISP_AWB_AttrExType_t);
            break;
        case ID_API_ISP_AWB_MULTI_LS_ATTR:
            MI_ISP_GET(MI_ISP_AWB_GetMultiLsAttr, MI_ISP_AWB_MultiLsType_t);
            break;
        case ID_API_ISP_AWB_CT_WEIGHT:
            MI_ISP_GET(MI_ISP_AWB_GetCtWeight, MI_ISP_AWB_CtWeightType_t);
            break;
        case ID_API_ISP_AWB_CTMWB:
            MI_ISP_GET(MI_ISP_AWB_GetCtMwbAttr, MI_ISP_AWB_CtmwbParam_t);
            break;
        case ID_API_ISP_AWB_DAYNIGHT_DETECTION:
            MI_ISP_GET(MI_ISP_AWB_GetDayNightDetection, MI_ISP_AWB_DaynightDetectionType_t);
            break;
        case ID_API_ISP_AWB_QUERY_DAYNIGHT_INFO:
            MI_ISP_GET(MI_ISP_AWB_QueryDayNightInfo, MI_ISP_AWB_DaynightInfoType_t);
            break;
        case ID_API_ISP_AWB_STABILIZER:
            MI_ISP_GET(MI_ISP_AWB_GetStabilizer, MI_ISP_AWB_StabilizerType_t);
            break;
        case ID_API_ISP_AWB_SPECIALCASE:
            MI_ISP_GET(MI_ISP_AWB_GetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
            break;
        case ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO:
            MI_ISP_GET(MI_ISP_AWB_QuerySpecialCaseInfo, MI_ISP_AWB_SpecialCaseInfoType_t);
            break;
        case ID_API_ISP_AWB_STATIS_FILTER:
            MI_ISP_GET(MI_ISP_AWB_GetStatisFilter, MI_ISP_AWB_StatisFilterType_t);
            break;
        case ID_API_ISP_AWB_STATIS_NR:
            MI_ISP_GET(MI_ISP_AWB_GetStatisNr, MI_ISP_AWB_StatisNrType_t);
            break;
        case ID_API_ISP_AWB_INCLUDE_AREA:
            MI_ISP_GET(MI_ISP_AWB_GetIncludeArea, MI_ISP_AWB_IncludeAreaType_t);
            break;
        case ID_API_ISP_AWB_EXCLUDE_AREA:
            MI_ISP_GET(MI_ISP_AWB_GetExcludeArea, MI_ISP_AWB_ExcludeAreaType_t);
            break;
        case ID_API_ISP_AWB_QUERY_PROATTR_INFO:
            MI_ISP_GET(MI_ISP_AWB_QueryProAttrInfo, MI_ISP_AWB_ProAttrInfoType_t);
            break;
        case ID_API_ISP_AWB_VERSION_INFO:
            MI_ISP_GET(MI_ISP_AWB_GetVersionInfo, MI_ISP_AWB_VerInfoType_t);
            break;
        case ID_API_ISP_AF_HW_WIN:
            MI_ISP_GET(MI_ISP_AF_GetHwWin, MI_ISP_AF_HwWinType_t);
            break;
        case ID_API_ISP_AF_HW_FILTER_ATTR:
            MI_ISP_GET(MI_ISP_AF_GetHwFilterAttr, MI_ISP_AF_HwFilterAttrType_t);
            break;
        case ID_API_ISP_AF_HW_FILTERSQ:
            MI_ISP_GET(MI_ISP_AF_GetHwFilterSq, MI_ISP_AF_HwFilterSqType_t);
            break;
        case ID_API_ISP_AF_HW_YPARAM:
            MI_ISP_GET(MI_ISP_AF_GetHwYParam, MI_ISP_AF_HwYParamType_t);
            break;
        case ID_API_ISP_AF_HW_SOURCE:
            MI_ISP_GET(MI_ISP_AF_GetHwSource, MI_ISP_AF_HwSourceType_e);
            break;
        case ID_API_ISP_AF_HW_PREFILTER:
            MI_ISP_GET(MI_ISP_AF_GetHwPreFilter, MI_ISP_AF_HwPrefilterType_t);
            break;
        case ID_API_ISP_AF_HW_YMAP:
            MI_ISP_GET(MI_ISP_AF_GetHwYMap, MI_ISP_AF_HwYMapType_t);
            break;
        case ID_API_ISP_AF_HW_LDG:
            MI_ISP_GET(MI_ISP_AF_GetHwLdg, MI_ISP_AF_HwLdgType_t);
            break;
        case ID_API_ISP_AF_HW_BNR:
            MI_ISP_GET(MI_ISP_AF_GetHwBnr, MI_ISP_AF_HwBnrType_t);
            break;
        case ID_API_ISP_AF_HW_PEAK_MODE:
            MI_ISP_GET(MI_ISP_AF_GetHwPeakMode, MI_ISP_AF_HwPeakModeType_t);
            break;
        case ID_API_ISP_AF_ATTR:
            MI_ISP_GET(MI_ISP_AF_GetAttr, MI_ISP_AF_AttrType_t);
            break;
        case ID_API_ISP_AF_MOTOR:
            MI_ISP_GET(MI_ISP_AF_GetMotor, MI_ISP_AF_MotorType_t);
            break;
        case ID_API_ISP_AF_ACC_WEIGHT:
            MI_ISP_GET(MI_ISP_AF_GetAccWeight, MI_ISP_AF_AccWeightType_t);
            break;
        case ID_API_ISP_AF_ONESHOT:
            MI_ISP_GET(MI_ISP_AF_GetOneShot, MI_ISP_AF_OneShotType_t);
            break;
        case ID_API_ISP_AF_SCENE_CHANGE:
            MI_ISP_GET(MI_ISP_AF_GetSceneChange, MI_ISP_AF_SceneChangeType_t);
            break;
        case ID_API_ISP_AF_SEARCH_START:
            MI_ISP_GET(MI_ISP_AF_GetSearchStart, MI_ISP_AF_SearchStartType_t);
            break;
        case ID_API_ISP_AF_SEARCH:
            MI_ISP_GET(MI_ISP_AF_GetSearch, MI_ISP_AF_SearchType_t);
            break;
        case ID_API_ISP_AF_QUERY_FOCUS_INFO:
            MI_ISP_GET(MI_ISP_AF_QueryInfo, MI_ISP_AF_QueryInfoType_t);
            break;
        case ID_API_ISP_AF_VERSION_INFO:
            MI_ISP_GET(MI_ISP_AF_GetVersionInfo, MI_ISP_AF_VerInfoType_t);
            break;
        case ID_API_MAINTOOL_IQ_INDEX:
            MI_ISP_GET(MI_ISP_IQ_GetIqInd, MI_ISP_IQ_Index_e);
            break;
        case ID_API_PLUGIN_WBCT:
            MI_ISP_GET(MI_ISP_AWB_GetCtCaliAttr, MI_ISP_AWB_CtCaliType_t);
            break;
        case ID_API_PLUGIN_AWBCTStats:
            MI_ISP_GET(MI_ISP_AWB_GetCtStats, MI_ISP_AWB_CtStatisticsType_t);
            break;
        case ID_API_PLUGIN_CUR_WBCT:
            MI_ISP_GET(MI_ISP_AWB_GetCurCtCaliAttr, MI_ISP_AWB_CurCtCaliType_t);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_AE_SetEvCompCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetEvComp, MI_ISP_AE_EvCompType_t);
}

MI_S32 MI_ISP_AE_SetExpoModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetExpoMode, MI_ISP_AE_ModeType_e);
}

MI_S32 MI_ISP_AE_SetManualExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetManualExpo, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_SetManualShortExpoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetManualShortExpo, MI_ISP_AE_ExpoValueType_t);
}

MI_S32 MI_ISP_AE_SetStateCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetState, MI_ISP_AE_SmStateType_e);
}

MI_S32 MI_ISP_AE_SetTargetCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetTarget, MI_ISP_AE_IntpLutType_t);
}

MI_S32 MI_ISP_AE_SetConvergeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetConverge, MI_ISP_AE_ConvConditonType_t);
}

MI_S32 MI_ISP_AE_SetExposureLimitCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetExposureLimit, MI_ISP_AE_ExpoLimitType_t);
}

MI_S32 MI_ISP_AE_SetPlainLongExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetPlainLongExpoTable, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_SetPlainShortExpoTableCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetPlainShortExpoTable, MI_ISP_AE_ExpoTableType_t);
}

MI_S32 MI_ISP_AE_SetWinWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetWinWgt, MI_ISP_AE_WinWeightType_t);
}

MI_S32 MI_ISP_AE_SetFlickerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetFlicker, MI_ISP_AE_FlickerType_e);
}

MI_S32 MI_ISP_AE_SetFlickerExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetFlickerEx, MI_ISP_AE_FlickerExType_t);
}

MI_S32 MI_ISP_AE_SetRgbirAeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetRgbirAe, MI_ISP_AE_RgbirAeType_t);
}

MI_S32 MI_ISP_AE_SetAeHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetHdr, MI_ISP_AE_HdrType_t);
}

MI_S32 MI_ISP_AE_SetStrategyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetStrategy, MI_ISP_AE_StrategyType_t);
}

MI_S32 MI_ISP_AE_SetStrategyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetStrategyEx, MI_ISP_AE_StrategyExType_t);
}

MI_S32 MI_ISP_AE_SetStrategyExAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetStrategyExAdv, MI_ISP_AE_StrategyExAdvType_t);
}

MI_S32 MI_ISP_AE_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetStabilizer, MI_ISP_AE_StabilizerType_t);
}

MI_S32 MI_ISP_AE_SetPowerLineCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetPowerLine, MI_ISP_AE_PowerLineType_t);
}

MI_S32 MI_ISP_AE_SetLumaWgtCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetLumaWgt, MI_ISP_AE_LumaWgtType_t);
}

MI_S32 MI_ISP_AE_SetIrisAECall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AE_SetIrisAE, MI_ISP_AE_IrisAEType_t);
}

MI_S32 MI_ISP_AWB_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetAttr, MI_ISP_AWB_AttrType_t);
}

MI_S32 MI_ISP_AWB_SetAttrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetAttrEx, MI_ISP_AWB_AttrExType_t);
}

MI_S32 MI_ISP_AWB_SetMultiLsAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetMultiLsAttr, MI_ISP_AWB_MultiLsType_t);
}

MI_S32 MI_ISP_AWB_SetCtCaliAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetCtCaliAttr, MI_ISP_AWB_CtCaliType_t);
}

MI_S32 MI_ISP_AWB_SetCtMwbAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetCtMwbAttr, MI_ISP_AWB_CtmwbParam_t);
}

MI_S32 MI_ISP_AWB_SetStabilizerCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetStabilizer, MI_ISP_AWB_StabilizerType_t);
}

MI_S32 MI_ISP_AWB_SetSpecialCaseCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetSpecialCase, MI_ISP_AWB_SpecialCaseType_t);
}

MI_S32 MI_ISP_AWB_SetStatisFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetStatisFilter, MI_ISP_AWB_StatisFilterType_t);
}

MI_S32 MI_ISP_AWB_SetStatisNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetStatisNr, MI_ISP_AWB_StatisNrType_t);
}

MI_S32 MI_ISP_AWB_SetIncludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetIncludeArea, MI_ISP_AWB_IncludeAreaType_t);
}

MI_S32 MI_ISP_AWB_SetExcludeAreaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AWB_SetExcludeArea, MI_ISP_AWB_ExcludeAreaType_t);
}

MI_S32 MI_ISP_AF_SetHwWinCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwWin, MI_ISP_AF_HwWinType_t);
}

MI_S32 MI_ISP_AF_SetHwFilterAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwFilterAttr, MI_ISP_AF_HwFilterAttrType_t);
}

MI_S32 MI_ISP_AF_SetHwFilterSqCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwFilterSq, MI_ISP_AF_HwFilterSqType_t);
}

MI_S32 MI_ISP_AF_SetHwBnrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwBnr, MI_ISP_AF_HwBnrType_t);
}

MI_S32 MI_ISP_AF_SetHwYParamCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwYParam, MI_ISP_AF_HwYParamType_t);
}

MI_S32 MI_ISP_AF_SetHwSourceCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwSource, MI_ISP_AF_HwSourceType_e);
}

MI_S32 MI_ISP_AF_SetHwPreFilterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwPreFilter, MI_ISP_AF_HwPrefilterType_t);
}

MI_S32 MI_ISP_AF_SetHwYMapCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwYMap, MI_ISP_AF_HwYMapType_t);
}

MI_S32 MI_ISP_AF_SetHwLdgCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwLdg, MI_ISP_AF_HwLdgType_t);
}

MI_S32 MI_ISP_AF_SetHwPeakModeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetHwPeakMode, MI_ISP_AF_HwPeakModeType_t);
}

MI_S32 MI_ISP_AF_SetAttrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetAttr, MI_ISP_AF_AttrType_t);
}

MI_S32 MI_ISP_AF_SetMotorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetMotor, MI_ISP_AF_MotorType_t);
}

MI_S32 MI_ISP_AF_SetAccWeightCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetAccWeight, MI_ISP_AF_AccWeightType_t);
}

MI_S32 MI_ISP_AF_SetOneShotCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetOneShot, MI_ISP_AF_OneShotType_t);
}

MI_S32 MI_ISP_AF_SetSceneChangeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetSceneChange, MI_ISP_AF_SceneChangeType_t);
}

MI_S32 MI_ISP_AF_SetSearchStartCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetSearchStart, MI_ISP_AF_SearchStartType_t);
}

MI_S32 MI_ISP_AF_SetSearchCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_AF_SetSearch, MI_ISP_AF_SearchType_t);
}

MI_S32 MI_ISP_IQ_SetFpnCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetFpn, MI_ISP_IQ_FpnType_t);
}

MI_S32 MI_ISP_IQ_SetFpnCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetFpnCtrl, MI_ISP_IQ_FpnCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDpCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDynamicDp, MI_ISP_IQ_DynamicDpType_t);
}

MI_S32 MI_ISP_IQ_SetDynamicDpClusterCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDynamicDpCluster, MI_ISP_IQ_DynamicDpClusterType_t);
}

MI_S32 MI_ISP_IQ_SetCrossTalkCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetCrossTalk, MI_ISP_IQ_CrosstalkType_t);
}

MI_S32 MI_ISP_IQ_SetFalseColorCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetFalseColor, MI_ISP_IQ_FalseColorType_t);
}

MI_S32 MI_ISP_IQ_SetObcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetObc, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_SetObcP1Call(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetObcP1, MI_ISP_IQ_ObcType_t);
}

MI_S32 MI_ISP_IQ_SetNrDeSpikeCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNrDeSpike, MI_ISP_IQ_NrDespikeType_t);
}

MI_S32 MI_ISP_IQ_SetNrChromaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNrChroma, MI_ISP_IQ_NrChromaType_t);
}

MI_S32 MI_ISP_IQ_SetNr3dCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNr3d, MI_ISP_IQ_Nr3dType_t);
}

MI_S32 MI_ISP_IQ_SetRgbMatrixCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetRgbMatrix, MI_ISP_IQ_RgbMatrixType_t);
}

MI_S32 MI_ISP_IQ_SetHsvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetHsv, MI_ISP_IQ_HsvType_t);
}

MI_S32 MI_ISP_IQ_SetRgbGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetRgbGamma, MI_ISP_IQ_RgbGammaType_t);
}

MI_S32 MI_ISP_IQ_SetAdaptiveGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetAdaptiveGamma, MI_ISP_IQ_AdaptiveGammaType_t);
}

MI_S32 MI_ISP_IQ_SetBrightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetBrightness, MI_ISP_IQ_BrightnessType_t);
}

MI_S32 MI_ISP_IQ_SetLightnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetLightness, MI_ISP_IQ_LightnessType_t);
}

MI_S32 MI_ISP_IQ_SetContrastCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetContrast, MI_ISP_IQ_ContrastType_t);
}

MI_S32 MI_ISP_IQ_SetColorToGrayCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetColorToGray, MI_ISP_IQ_ColorToGrayType_t);
}

MI_S32 MI_ISP_IQ_SetSharpnessCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetSharpness, MI_ISP_IQ_SharpnessType_t);
}

MI_S32 MI_ISP_IQ_SetSaturationCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetSaturation, MI_ISP_IQ_SaturationType_t);
}

MI_S32 MI_ISP_IQ_SetPfcCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetPfc, MI_ISP_IQ_PfcType_t);
}

MI_S32 MI_ISP_IQ_SetYuvGammaCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetYuvGamma, MI_ISP_IQ_YuvGammaType_t);
}

MI_S32 MI_ISP_IQ_SetWdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetWdr, MI_ISP_IQ_WdrType_t);
}

MI_S32 MI_ISP_IQ_SetWdrLtmCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetWdrLtm, MI_ISP_IQ_WdrLtmType_t);
}

MI_S32 MI_ISP_IQ_SetAlscRelCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetAlscRel, MI_ISP_IQ_AlscRelType_t);
}

MI_S32 MI_ISP_IQ_SetWdrNrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetWdrNr, MI_ISP_IQ_WdrNrType_t);
}

MI_S32 MI_ISP_IQ_SetWdrCurveFullCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetWdrCurveFull, MI_ISP_IQ_WdrCurveFullType_t);
}

MI_S32 MI_ISP_IQ_SetHdrCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetHdr, MI_ISP_IQ_HdrType_t);
}

MI_S32 MI_ISP_IQ_SetColorTransCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetColorTrans, MI_ISP_IQ_ColorTransType_t);
}

MI_S32 MI_ISP_IQ_SetColorTransEXCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetColorTrans_EX, MI_ISP_IQ_CTExType_t);
}

MI_S32 MI_ISP_IQ_SetRgbirCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetRgbir, MI_ISP_IQ_RgbirType_t);
}

MI_S32 MI_ISP_IQ_SetLscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetLsc, MI_ISP_IQ_LscType_t);
}

MI_S32 MI_ISP_IQ_SetLscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetLscCtrl, MI_ISP_IQ_LscCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetAlscCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetAlsc, MI_ISP_IQ_AlscType_t);
}

MI_S32 MI_ISP_IQ_SetAlscCtrlCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetAlscCtrl, MI_ISP_IQ_AlscCtrlType_t);
}

MI_S32 MI_ISP_IQ_SetDarkShadingCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDarkShading, MI_ISP_IQ_DarkShadingType_t);
}

MI_S32 MI_ISP_IQ_SetDefogCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDefog, MI_ISP_IQ_DefogType_t);
}

MI_S32 MI_ISP_IQ_SetDeMosaicCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDemosaic, MI_ISP_IQ_DemosaicType_t);
}

MI_S32 MI_ISP_IQ_SetR2YCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetR2Y, MI_ISP_IQ_R2YType_t);
}

MI_S32 MI_ISP_IQ_SetNrLumaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNrLumaAdv, MI_ISP_IQ_NrLumaAdvType_t);
}

MI_S32 MI_ISP_IQ_SetNrChromaAdvCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNrChromaAdv, MI_ISP_IQ_NrChromaAdvType_t);
}

MI_S32 MI_ISP_IQ_SetNrChromaPreCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNrChromaPre, MI_ISP_IQ_NrChromaPreType_t);
}

MI_S32 MI_ISP_IQ_SetPfcExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetPfcEx, MI_ISP_IQ_PfcExType_t);
}

MI_S32 MI_ISP_IQ_SetHdrExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetHdrEx, MI_ISP_IQ_HdrExType_t);
}

MI_S32 MI_ISP_IQ_SetShpExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetShpEx, MI_ISP_IQ_SharpnessExType_t);
}

MI_S32 MI_ISP_IQ_SetNr3dExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetNr3dEx, MI_ISP_IQ_Nr3dExType_t);
}

MI_S32 MI_ISP_IQ_SetDummyCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDummy, MI_ISP_IQ_DummyType_t);
}

MI_S32 MI_ISP_IQ_SetDummyExCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDummyEx, MI_ISP_IQ_DummyExType_t);
}

MI_S32 MI_ISP_IQ_SetTempCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetTemp, MI_ISP_IQ_TempType_t);
}

MI_S32 MI_ISP_IQ_SetROICall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetROI, MI_ISP_IQ_ROIType_t);
}

MI_S32 MI_ISP_IQ_SetVersionInfoCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetVersionInfo, MI_ISP_IQ_VersionInfoType_t);
}

MI_S32 MI_ISP_IQ_SetDayNightDetectionCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetDayNightDetection, MI_ISP_IQ_DaynightDetectionType_t);
}

MI_S32 MI_ISP_IQ_SetALSCADJCall(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)
{
    MI_CALL_SETAPI(MI_ISP_IQ_SetALSC_ADJ, MI_ISP_IQ_ALSC_ADJ_t);
}

static MI_ISP_IQ_ExcuteCmdArray_t g_ispCmdTbl[] = {
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_EV_COMP, MI_ISP_AE_SetEvCompCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_EXPO_MODE, MI_ISP_AE_SetExpoModeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_MANUAL_EXPO, MI_ISP_AE_SetManualExpoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_STATE, MI_ISP_AE_SetStateCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_TARGET, MI_ISP_AE_SetTargetCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_CONVERGE, MI_ISP_AE_SetConvergeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_EXPOSURE_LIMIT, MI_ISP_AE_SetExposureLimitCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_PLAIN_LONG_EXPO_TABLE, MI_ISP_AE_SetPlainLongExpoTableCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_PLAIN_SHORT_EXPO_TABLE, MI_ISP_AE_SetPlainShortExpoTableCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_WINDOW_WGT, MI_ISP_AE_SetWinWgtCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_FLICKER, MI_ISP_AE_SetFlickerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_FLICKER_EX, MI_ISP_AE_SetFlickerExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_STRATEGY, MI_ISP_AE_SetStrategyCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_RGBIRExposureAttr, MI_ISP_AE_SetRgbirAeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_HDR, MI_ISP_AE_SetAeHdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_MANUAL_EXPO_SHORT, MI_ISP_AE_SetManualShortExpoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_STABILIZER, MI_ISP_AE_SetStabilizerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_POWERLINE, MI_ISP_AE_SetPowerLineCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_STRATEGY_EX, MI_ISP_AE_SetStrategyExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_STRATEGY_EX_ADV, MI_ISP_AE_SetStrategyExAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_LUMA_WGT, MI_ISP_AE_SetLumaWgtCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AE_IRISAE, MI_ISP_AE_SetIrisAECall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_ATTR, MI_ISP_AWB_SetAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_ATTR_EX, MI_ISP_AWB_SetAttrExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_MULTI_LS_ATTR, MI_ISP_AWB_SetMultiLsAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_PLUGIN_WBCT, MI_ISP_AWB_SetCtCaliAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_CTMWB, MI_ISP_AWB_SetCtMwbAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_STABILIZER, MI_ISP_AWB_SetStabilizerCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_SPECIALCASE, MI_ISP_AWB_SetSpecialCaseCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_STATIS_FILTER, MI_ISP_AWB_SetStatisFilterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_STATIS_NR, MI_ISP_AWB_SetStatisNrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_INCLUDE_AREA, MI_ISP_AWB_SetIncludeAreaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AWB_EXCLUDE_AREA, MI_ISP_AWB_SetExcludeAreaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_WIN, MI_ISP_AF_SetHwWinCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_FILTER_ATTR, MI_ISP_AF_SetHwFilterAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_FILTERSQ, MI_ISP_AF_SetHwFilterSqCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_BNR, MI_ISP_AF_SetHwBnrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_YPARAM, MI_ISP_AF_SetHwYParamCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_SOURCE, MI_ISP_AF_SetHwSourceCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_PREFILTER, MI_ISP_AF_SetHwPreFilterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_YMAP, MI_ISP_AF_SetHwYMapCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_LDG, MI_ISP_AF_SetHwLdgCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_HW_PEAK_MODE, MI_ISP_AF_SetHwPeakModeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_ATTR, MI_ISP_AF_SetAttrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_MOTOR, MI_ISP_AF_SetMotorCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_ACC_WEIGHT, MI_ISP_AF_SetAccWeightCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_ONESHOT, MI_ISP_AF_SetOneShotCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_SCENE_CHANGE, MI_ISP_AF_SetSceneChangeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_SEARCH_START, MI_ISP_AF_SetSearchStartCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_AF_SEARCH, MI_ISP_AF_SetSearchCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_VERSION_INFO, MI_ISP_IQ_SetVersionInfoCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_COLORTOGRAY, MI_ISP_IQ_SetColorToGrayCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_CONTRAST, MI_ISP_IQ_SetContrastCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_BRIGHTNESS, MI_ISP_IQ_SetBrightnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_LIGHTNESS, MI_ISP_IQ_SetLightnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_RGBGAMMA, MI_ISP_IQ_SetRgbGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_YUVGAMMA, MI_ISP_IQ_SetYuvGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_SATURATION, MI_ISP_IQ_SetSaturationCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DEFOG, MI_ISP_IQ_SetDefogCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_CCM, MI_ISP_IQ_SetRgbMatrixCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ANTI_FALSE_COLOR, MI_ISP_IQ_SetFalseColorCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR3D, MI_ISP_IQ_SetNr3dCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR2D_DESPIKE, MI_ISP_IQ_SetNrDeSpikeCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR2D_CHROMA, MI_ISP_IQ_SetNrChromaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_SHARPNESS, MI_ISP_IQ_SetSharpnessCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_CROSSTALK, MI_ISP_IQ_SetCrossTalkCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_BLACK_LEVEL, MI_ISP_IQ_SetObcCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_BLACK_LEVEL_P1, MI_ISP_IQ_SetObcP1Call},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_WDR, MI_ISP_IQ_SetWdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_WDR_LTM, MI_ISP_IQ_SetWdrLtmCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_WDR_NR, MI_ISP_IQ_SetWdrNrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DEFECT_PIXEL, MI_ISP_IQ_SetDynamicDpCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_HSV, MI_ISP_IQ_SetHsvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_RGBIR, MI_ISP_IQ_SetRgbirCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_FPN, MI_ISP_IQ_SetFpnCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_PFC, MI_ISP_IQ_SetPfcCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DM, MI_ISP_IQ_SetDeMosaicCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_COLOR_TRANSFORM, MI_ISP_IQ_SetColorTransCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_HDR, MI_ISP_IQ_SetHdrCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_LSC, MI_ISP_IQ_SetLscCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_R2Y, MI_ISP_IQ_SetR2YCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ALSC, MI_ISP_IQ_SetAlscCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_LSC_CTRL, MI_ISP_IQ_SetLscCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ALSC_CTRL, MI_ISP_IQ_SetAlscCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DARKSHADING, MI_ISP_IQ_SetDarkShadingCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER, MI_ISP_IQ_SetDynamicDpClusterCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR2D_LUMA_ADV, MI_ISP_IQ_SetNrLumaAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR2D_CHROMA_ADV, MI_ISP_IQ_SetNrChromaAdvCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_PFC_EX, MI_ISP_IQ_SetPfcExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_HDR_EX, MI_ISP_IQ_SetHdrExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_SHP_EX, MI_ISP_IQ_SetShpExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR_3D_EX, MI_ISP_IQ_SetNr3dExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DUMMY, MI_ISP_IQ_SetDummyCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DUMMY_EX, MI_ISP_IQ_SetDummyExCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_WDR_FC_CURVE_FULL, MI_ISP_IQ_SetWdrCurveFullCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ADAPTIVE_GAMMA, MI_ISP_IQ_SetAdaptiveGammaCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_NR2D_CHROMA_PRE, MI_ISP_IQ_SetNrChromaPreCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_TEMP, MI_ISP_IQ_SetTempCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ROI, MI_ISP_IQ_SetROICall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_DAYNIGHT_DETECTION, MI_ISP_IQ_SetDayNightDetectionCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_CT_EX, MI_ISP_IQ_SetColorTransEXCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_FPN_CTRL, MI_ISP_IQ_SetFpnCtrlCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ALSC_REL, MI_ISP_IQ_SetAlscRelCall},
    {E_MI_ISP_CAMERA_CMD_SET_API, ID_API_ISP_IQ_ALSC_ADJ, MI_ISP_IQ_SetALSCADJCall},
    {0xFFFFFFFF, 0xFFFF, NULL},
};

#else
extern __attribute__((visibility("hidden"))) MI_ISP_IQ_ExcuteCmdArray_t g_ispCmdTbl[];
#endif

void MI_ISP_IQ_ApiDumpParam(MI_ISP_IQ_ApiParam_t param)
{
}

MI_S32 MI_ISP_IQ_ApiExecuteCmd(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_ISP_IQ_ExcuteCmdArray_t *sCmd = g_ispCmdTbl;
    MI_U16 u16ApiId = *(MI_U16 *)param_buf;
    MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + sizeof(MI_U16));
    MI_U32 *pParamOffset = (MI_U32 *)(param_buf + sizeof(MI_U16) * 2);
    MI_U8 *pParamArray[6] = {NULL};
    MI_U16 i;

    if (u16ParamNum > 6)
        return -1;

    for (i = 0; i < u16ParamNum; i++)
        pParamArray[i] = param_buf + (4 + 4 * u16ParamNum) + pParamOffset[i];

    while (sCmd->callback != NULL)
    {
        if (sCmd->u32CmdType == cmd_type && sCmd->u16APIID == u16ApiId)
        {
            ret = sCmd->callback(DevId, Channel, pParamArray, u16ParamNum);
            if (ret == -1)
                printf("\nFailed !! API ID = %d ret = %d\n", sCmd->u16APIID, ret);
        }
        sCmd++;
    }

    return ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 ret = MI_SUCCESS;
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
        printf("Checksum Version : 0x%2X\n", checksumVer);
        printf("Failed to Compare Checksum : 0x%8X\n", sBinFile.u32Checksum);
        return -1;
    }

    ret = MI_ISP_IQ_GetVersionInfo(DevId, Channel, &sSDKVersion);
    printf("[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Major,
           sISPVersion.stParaAPI.u32Major);
    printf("[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Minor,
           sISPVersion.stParaAPI.u32Minor);

    if (sISPVersion.stParaAPI.u32Major != sSDKVersion.stParaAPI.u32Major)
    {
        printf("ooooops,SDK & iqbinfile major version is not match.\n");
        ret = -1;
    }

    if (sISPVersion.stParaAPI.u32Minor != sSDKVersion.stParaAPI.u32Minor)
        printf("warning warning!!!SDK & iqbinfile minor version is not match.\n");

    if (user_key != 0 && magicKey != user_key)
    {
        printf("Key check failed!\n");
        printf("Magic_key = 0x%x, User_key = 0x%x\n", magicKey, user_key);
        ret = -1;
    }

    if (ret == MI_SUCCESS)
    {
#ifdef CHIP_IFADO
        MI_ISP_IQ_Bool_e GroupHold = E_SS_IQ_TRUE;

        MI_ISP_IQ_SetGroupHold(DevId, Channel, &GroupHold);
#endif
        while (datalen > 0)
        {
            memcpy(&sParam, pPacket, sizeof(MI_ISP_IQ_ApiParam_t));
            MI_ISP_IQ_ApiDumpParam(sParam);

            if (sParam.u32MagicKey != magicKey)
            {
                printf("Failed to Compare magic key : 0x%x\n", magicKey);
                ret = -1;
                break;
            }
            else
            {
                if (datalen < sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t)
                    || (MI_U32)sParam.sCmdheader.CmdLen > datalen - sizeof(MI_U32) - sizeof(MI_ISP_IQ_CmdHeader_t))
                {
                    ret = -1;
                    break;
                }

                ret = MI_ISP_IQ_ApiExecuteCmd(DevId, Channel, sParam.sCmdheader.CmdType,
                                              pPacket + sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t));
                datalen -= sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t) + sParam.sCmdheader.CmdLen;
                pPacket += sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t) + sParam.sCmdheader.CmdLen;
            }
        }
#ifdef CHIP_IFADO
        GroupHold = E_SS_IQ_FALSE;
        MI_ISP_IQ_SetGroupHold(DevId, Channel, &GroupHold);
#endif
    }

    return ret;
}

#ifndef CHIP_IFADO
MI_S32 MI_ISP_IQ_ApiReset(MI_U32 DevId, MI_U32 Channel, MI_U16 APIID)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (APIID)
    {
        case E_API20_FPN:
            MI_RESET_API(MI_ISP_IQ_SetFpn, MI_ISP_IQ_FpnType_t);
            break;
        case E_API20_CCM:
            MI_RESET_API(MI_ISP_IQ_SetRgbMatrix, MI_ISP_IQ_RgbMatrixType_t);
            break;
        case E_API20_SAT:
            MI_RESET_API(MI_ISP_IQ_SetSaturation, MI_ISP_IQ_SaturationType_t);
            break;
        case E_API20_OBC:
            MI_RESET_API(MI_ISP_IQ_SetObc, MI_ISP_IQ_ObcType_t);
            break;
        case E_API20_OBC_P1:
            MI_RESET_API(MI_ISP_IQ_SetObcP1, MI_ISP_IQ_ObcType_t);
            break;
        case E_API20_FCOLOR:
            MI_RESET_API(MI_ISP_IQ_SetFalseColor, MI_ISP_IQ_FalseColorType_t);
            break;
        case E_API20_CR:
            MI_RESET_API(MI_ISP_IQ_SetCrossTalk, MI_ISP_IQ_CrosstalkType_t);
            break;
        case E_API20_NR_DESPIKE:
            MI_RESET_API(MI_ISP_IQ_SetNrDeSpike, MI_ISP_IQ_NrDespikeType_t);
            break;
        case E_API20_SHP:
            MI_RESET_API(MI_ISP_IQ_SetSharpness, MI_ISP_IQ_SharpnessType_t);
            break;
        case E_API20_NR_3D:
            MI_RESET_API(MI_ISP_IQ_SetNr3d, MI_ISP_IQ_Nr3dType_t);
            break;
        case E_API20_BRI:
            MI_RESET_API(MI_ISP_IQ_SetBrightness, MI_ISP_IQ_BrightnessType_t);
            break;
        case E_API20_LIG:
            MI_RESET_API(MI_ISP_IQ_SetLightness, MI_ISP_IQ_LightnessType_t);
            break;
        case E_API20_CST:
            MI_RESET_API(MI_ISP_IQ_SetContrast, MI_ISP_IQ_ContrastType_t);
            break;
        case E_API20_GMA:
            MI_RESET_API(MI_ISP_IQ_SetRgbGamma, MI_ISP_IQ_RgbGammaType_t);
            break;
        case E_API20_CTG:
            MI_RESET_API(MI_ISP_IQ_SetColorToGray, MI_ISP_IQ_ColorToGrayType_t);
            break;
        case E_API20_DEFOG:
            MI_RESET_API(MI_ISP_IQ_SetDefog, MI_ISP_IQ_DefogType_t);
            break;
        case E_API20_DPC:
            MI_RESET_API(MI_ISP_IQ_SetDynamicDp, MI_ISP_IQ_DynamicDpType_t);
            break;
        case E_API20_HSV:
            MI_RESET_API(MI_ISP_IQ_SetHsv, MI_ISP_IQ_HsvType_t);
            break;
        case E_API20_WDR_LOC:
            MI_RESET_API(MI_ISP_IQ_SetWdr, MI_ISP_IQ_WdrType_t);
            break;
        case E_API20_RGBIR:
            MI_RESET_API(MI_ISP_IQ_SetRgbir, MI_ISP_IQ_RgbirType_t);
            break;
        case E_API20_YUVGMA:
            MI_RESET_API(MI_ISP_IQ_SetYuvGamma, MI_ISP_IQ_YuvGammaType_t);
            break;
        case E_API20_COLORTRANS:
            MI_RESET_API(MI_ISP_IQ_SetColorTrans, MI_ISP_IQ_ColorTransType_t);
            break;
        case E_API20_HDR:
            MI_RESET_API(MI_ISP_IQ_SetHdr, MI_ISP_IQ_HdrType_t);
            break;
        case E_API20_PFC:
            MI_RESET_API(MI_ISP_IQ_SetPfc, MI_ISP_IQ_PfcType_t);
            break;
        case E_API20_SIIR:
            MI_RESET_API(MI_ISP_IQ_SetNrChroma, MI_ISP_IQ_NrChromaType_t);
            break;
        case E_API20_DM:
            MI_RESET_API(MI_ISP_IQ_SetDemosaic, MI_ISP_IQ_DemosaicType_t);
            break;
        case E_API20_LSC:
            MI_RESET_API(MI_ISP_IQ_SetLsc, MI_ISP_IQ_LscType_t);
            break;
        case E_API20_LSC_CTRL:
            MI_RESET_API(MI_ISP_IQ_SetLscCtrl, MI_ISP_IQ_LscCtrlType_t);
            break;
        case E_API20_ALSC_CTRL:
            MI_RESET_API(MI_ISP_IQ_SetAlscCtrl, MI_ISP_IQ_AlscCtrlType_t);
            break;
        case E_API20_WDR_NR:
            MI_RESET_API(MI_ISP_IQ_SetWdrNr, MI_ISP_IQ_WdrNrType_t);
            break;
        case E_API20_WDR_LTM:
            MI_RESET_API(MI_ISP_IQ_SetWdrLtm, MI_ISP_IQ_WdrLtmType_t);
            break;
        default:
            printf("[%s] [Error] API ID = %3d is not support!\n", __FUNCTION__, APIID);
            s32Ret = -1;
            break;
    }

    return s32Ret;
}

#endif

MI_S32 MI_ISP_IQ_ApiDisableAll(MI_U32 DevId, MI_U32 Channel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN,
                                    MI_ISP_IQ_CaliItem_e eCaliItem)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_ApiCaliFile_t sCaliFile;
    MI_U8 checksumVersion;
    MI_U32 u32Crc = 0;
    MI_BOOL bSizeValid;

    if (BIN_BUF_MAX_LEN < sizeof(MI_ISP_IQ_ApiCaliFile_t))
        return -1;

    memcpy(&sCaliFile, bindata_buf, sizeof(MI_ISP_IQ_ApiCaliFile_t));
    checksumVersion = (sCaliFile.u32CaliVer >> 8) & 0xFF;
    bSizeValid =
        sCaliFile.u32DataSize >= sizeof(MI_ISP_IQ_ApiCaliFile_t) && sCaliFile.u32DataSize <= BIN_BUF_MAX_LEN;
    if (bSizeValid)
        u32Crc = MI_ISP_IQ_ApiCrc32(bindata_buf + sizeof(MI_ISP_IQ_ApiCaliFile_t),
                                    sCaliFile.u32DataSize - sizeof(MI_ISP_IQ_ApiCaliFile_t));

    if ((sCaliFile.u32CaliVer & 0xFF) < 4)
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", __FUNCTION__,
               sCaliFile.u32CaliVer);
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, "
               "Reserved[3] = 0x%08X\n",
               __FUNCTION__, sCaliFile.u32DataSize, sCaliFile.u32Checksum, sCaliFile.u32Reserved[0],
               sCaliFile.u32Reserved[1]);
    }
    else
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n",
               __FUNCTION__, sCaliFile.u32CaliVer, sCaliFile.u32DataSize, sCaliFile.u32Checksum, u32Crc);
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__,
               sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }

    if (checksumVersion == 0 || (bSizeValid && u32Crc == sCaliFile.u32Checksum))
    {
        printf("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__,
               (eCaliItem == E_SS_CALI_ITEM_AWB)      ? " AWB"
               : (eCaliItem == E_SS_CALI_ITEM_OBC)    ? " OBC"
               : (eCaliItem == E_SS_CALI_ITEM_SDC)    ? " SDC"
               : (eCaliItem == E_SS_CALI_ITEM_LSC)    ? " LSC"
               : (eCaliItem == E_SS_CALI_ITEM_ALSC)   ? "ALSC"
               : (eCaliItem == E_SS_CALI_ITEM_AWB_EX) ? "AWB_EX"
               : (eCaliItem == E_SS_CALI_ITEM_FPN)    ? "FPN"
               : (eCaliItem == E_SS_CALI_ITEM_NE)     ? "NE"
                                                      : "UNKNOWN");

        switch (eCaliItem)
        {
            case E_SS_CALI_ITEM_AWB:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyAWB, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_OBC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyOBC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_SDC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplySDC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_ALSC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyALSC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_LSC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyLSC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_AWB_EX:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_40_ApplyAWB, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_FPN:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyFPN, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_NE:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyNE, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            default:
                printf("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, __LINE__);
                return -1;
        }
    }
    else
    {
        s32Ret = -1;
        printf("[%s] Input calibration data - Checksum error!\n", __FUNCTION__);
    }

    return s32Ret;
}
