#include "../../common/ispalgo_types.h"
#include "../../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../../hal/mercury6/inc/camalgo/iq_struct.h"
#include "../../../../isp/hal/mercury6/pub/hal_isp_af.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../../hal/mercury6/inc/camalgo/calibration_api.h"
#include "../../../hal/mercury6/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../inc/camalgo/drv_cam_autofocus.h"
#include "mi_isp_api_id.h"
#include "../../../../ispmid/pub/libcamera_error_code.h"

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

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);
MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);
MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *Flag);
MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_INDEX_e *iqind);
MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass);
MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass);
inline MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
inline MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType);
MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_OBC4Ch_TYPE_t *sOBC);
inline MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo);
inline MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetALSC_OFFSET(IqCfgHandle hIq, MI_ISP_IQ_ALSC_OFFSET_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_OFFSET(IqCfgHandle hIq, MI_ISP_IQ_ALSC_OFFSET_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData);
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
inline MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData);
inline MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData);
inline MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData);
inline MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);
MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_IQTrigger(hIq, mode, block);

    if (pIqHandle->IQ_Debug_Log_ID == 0x200)
    {
        CamOsPrintf("[%s] \n", __FUNCTION__);
    }
    if (pIqHandle->IQ_Debug_Log_ID == 0x201)
    {
        CamOsPrintf("[%s] mode = %d, block = %d \n", __FUNCTION__, mode, block);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_SetMirrorFlip(hIq, MirrorFlip->eMirrorFlip);

    if (pIqHandle->IQ_Debug_Log_ID == 0x200)
    {
        CamOsPrintf("[%s] \n", __FUNCTION__);
    }
    if (pIqHandle->IQ_Debug_Log_ID == 0x201)
    {
        CamOsPrintf("[%s] MirrorFlip = %d \n", __FUNCTION__, MirrorFlip->eMirrorFlip);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_GetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_SetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *Flag)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFlag = FALSE;

    if (pIqHandle == NULL)
    {
        ret = 6;
    }
    else
    {
        ret = pIqHandle->pIQ_GetIQParaInitStatus(hIq, &bFlag);
    }

    Flag->stParaAPI.bFlag = bFlag;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe = FastMdoe->stParaAPI.bFastMode;

    if (pIqHandle == NULL)
    {
        ret = 6;
    }

    if (ret == SUCCESS)
    {
        ret = pIqHandle->pIQ_SetFastMode(hIq, &bFastMdoe);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe = FALSE;

    if (pIqHandle == NULL)
    {
        ret = 6;
    }
    else
    {
        ret = pIqHandle->pIQ_GetFastMode(hIq, &bFastMdoe);
    }

    FastMdoe->stParaAPI.bFastMode = bFastMdoe;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_SetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_GetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_INDEX_e *iqind)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    ret = pIqHandle->pIQ_GetIsoInd(hIq, (IQ_ISO *)iqind);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MI_ISP_API_ID_e apiID;
    MI_ISP_BYPASS_MODE_e bMode;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    bMode = sBypass->bEnable;
    apiID = sBypass->eAPIIndex;

    if (apiID >= API20_MAX)
    {
        CamOsPrintf("[%s] Error - array index overflow (input, max) = (%d,%d)\n", __FUNCTION__, apiID, API20_MAX);
        return -1;
    }

    pIqHandle->IQAPI20.APITrigger.APICHK[apiID] = 1;
    pIqHandle->IQAPI20.BYPASS.BypassCHK[apiID] = bMode;
    ret = SUCCESS;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MI_ISP_API_ID_e apiID;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    apiID = sBypass->eAPIIndex;

    if (apiID >= API20_MAX)
    {
        CamOsPrintf("[%s] Error - array index overflow (input, max) = (%d,%d)\n", __FUNCTION__, apiID, API20_MAX);
        return -1;
    }

    sBypass->bEnable = pIqHandle->IQAPI20.BYPASS.BypassCHK[apiID];
    ret = SUCCESS;

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

inline MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType)
{
    return 5;
}

MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_OBC4Ch_TYPE_t *sOBC)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    sOBC->u16OBC4Ch[0] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
    sOBC->u16OBC4Ch[1] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
    sOBC->u16OBC4Ch[2] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
    sOBC->u16OBC4Ch[3] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo)
{
    MS_S32 ret = SUCCESS;
    MS_U8 i;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    for (i = 0; i < 9; i++)
    {
        sCCMInfo->u16CCM[i + i / 3] = ((MS_U16 *)pIqHandle->iq_sub.IQ_CCM.data)[i + 3];
    }

    {
        MS_U16 u16CCM_Coef;
        MS_S16 s16CCM_Sum = 0;

        for (i = 0; i < 12; i++)
        {
            if ((i & 3) == 3)
            {
                sCCMInfo->u16CCM[i] = s16CCM_Sum;
                s16CCM_Sum = 0;
            }
            else
            {
                u16CCM_Coef = sCCMInfo->u16CCM[i];
                if (u16CCM_Coef >= 0x1000)
                {
                    s16CCM_Sum += (MS_S16)(u16CCM_Coef - 0x2000);
                }
                else
                {
                    s16CCM_Sum += (MS_S16)u16CCM_Coef;
                }
            }
        }
    }

    sCCMInfo->u16CCT = pIqHandle->iq_info3a.cct_smo;

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DM, pData, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DM] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DM, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.CTG, pData, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CTG] = 1;

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.CTG, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.LIG, pData, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LIG] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.LIG, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.CST, pData, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CST] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.CST, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.BRI, pData, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_BRI] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.BRI, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.GMA, pData, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GMA] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.GMA, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.YUVGMA, pData, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_YUVGMA] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.YUVGMA, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.ADAPT_GMA, pData, sizeof(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GMA] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.ADAPT_GMA, sizeof(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.SAT, pData, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SAT] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.SAT, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DEFOG, pData, sizeof(MI_ISP_IQ_DEFOG_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DEFOG] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DEFOG, sizeof(MI_ISP_IQ_DEFOG_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.CCM, pData, sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CCM] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.CCM, sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.FCOLOR, pData, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_FCOLOR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.FCOLOR, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.NR3D, pData, sizeof(MI_ISP_IQ_NR3D_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.NR3D, sizeof(MI_ISP_IQ_NR3D_TYPE_t));

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.NR3D_P1, pData, sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D_P1] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.NR3D_P1, sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.NRDeSpike, pData, sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_DeSpike] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.NRDeSpike, sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.NRNlm, pData, sizeof(MI_ISP_IQ_NRLUMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_NLM] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.NRNlm, sizeof(MI_ISP_IQ_NRLUMA_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.MXNR, pData, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_MXNR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.MXNR, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.SHP, pData, sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SHP] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.SHP, sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.CR, pData, sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.CR, sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.OBC, pData, sizeof(MI_ISP_IQ_OBC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_OBC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.OBC, sizeof(MI_ISP_IQ_OBC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.OBC_P1, pData, sizeof(MI_ISP_IQ_OBC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_OBC_P1] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.OBC_P1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.WDR, pData, sizeof(MI_ISP_IQ_WDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDR_LOC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.WDR, sizeof(MI_ISP_IQ_WDR_TYPE_t));

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.WDRCurveAdv, pData, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDRCurveAdv] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.WDRCurveAdv, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.WDRCurveFull, pData, sizeof(MI_ISP_IQ_WDRCurveFull_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDRCurveFull] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.WDRCurveFull, sizeof(MI_ISP_IQ_WDRCurveFull_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DPC, pData, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DPC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DPC, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DPC_CLUSTER, pData, sizeof(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DPC_CLUSTER] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DPC_CLUSTER, sizeof(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.HSV, pData, sizeof(MI_ISP_IQ_HSV_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HSV] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.HSV, sizeof(MI_ISP_IQ_HSV_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.RGBIR, pData, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_RGBIR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.RGBIR, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.FPN, pData, sizeof(MI_ISP_IQ_FPN_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_FPN] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.FPN, sizeof(MI_ISP_IQ_FPN_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.PFC, pData, sizeof(MI_ISP_IQ_PFC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_PFC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.PFC, sizeof(MI_ISP_IQ_PFC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.COLORTRANS, pData, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_COLORTRANS] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.COLORTRANS, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.HDR, pData, sizeof(MI_ISP_IQ_HDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HDR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.HDR, sizeof(MI_ISP_IQ_HDR_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.EFFECT, pData, sizeof(MI_ISP_IQ_EFFECT_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_EFFECT] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.EFFECT, sizeof(MI_ISP_IQ_EFFECT_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.LSC, pData, sizeof(MI_ISP_IQ_LSC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LSC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.LSC, sizeof(MI_ISP_IQ_LSC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.LSC_CTRL, pData, sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LSC_CTRL] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.LSC_CTRL, sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.ALSC, pData, sizeof(MI_ISP_IQ_ALSC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.ALSC, sizeof(MI_ISP_IQ_ALSC_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.ALSC_CTRL, pData, sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC_CTRL] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.ALSC_CTRL, sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.ALSC_ADJ, pData, sizeof(MI_ISP_IQ_ALSC_ADJ_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC_ADJ] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.ALSC_ADJ, sizeof(MI_ISP_IQ_ALSC_ADJ_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetALSC_OFFSET(IqCfgHandle hIq, MI_ISP_IQ_ALSC_OFFSET_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.ALSC_OFFSET, pData, sizeof(MI_ISP_IQ_ALSC_OFFSET_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC_OFFSET] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_OFFSET(IqCfgHandle hIq, MI_ISP_IQ_ALSC_OFFSET_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.ALSC_OFFSET, sizeof(MI_ISP_IQ_ALSC_OFFSET_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.STITCH_LPF, pData, sizeof(MI_ISP_IQ_STITCH_LPF_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_STITCH_LPF] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetSTITCH_LPF(IqCfgHandle hIq, MI_ISP_IQ_STITCH_LPF_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.STITCH_LPF, sizeof(MI_ISP_IQ_STITCH_LPF_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.AWBALIGN, pData, sizeof(MI_ISP_IQ_AwbAlign_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_AWBALIGN] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetAwbAlign(IqCfgHandle hIq, MI_ISP_IQ_AwbAlign_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.AWBALIGN, sizeof(MI_ISP_IQ_AwbAlign_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.R2Y, pData, sizeof(MI_ISP_IQ_R2Y_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_R2Y] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.R2Y, sizeof(MI_ISP_IQ_R2Y_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.GNR, pData, sizeof(MI_ISP_IQ_NRLuma_Adv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GNR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.GNR, sizeof(MI_ISP_IQ_NRLuma_Adv_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.SIIR, pData, sizeof(MI_ISP_IQ_NRChroma_Adv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SIIR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.SIIR, sizeof(MI_ISP_IQ_NRChroma_Adv_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.XNR, pData, sizeof(MI_ISP_IQ_NRChroma_Pre_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_XNR] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.XNR, sizeof(MI_ISP_IQ_NRChroma_Pre_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.PFC_EX, pData, sizeof(MI_ISP_IQ_PFC_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_PFC_EX] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.PFC_EX, sizeof(MI_ISP_IQ_PFC_EX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.HDR_EX, pData, sizeof(MI_ISP_IQ_HDR_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HDR_EX] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.HDR_EX, sizeof(MI_ISP_IQ_HDR_EX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.SHP_EX, pData, sizeof(MI_ISP_IQ_SHARPNESS_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SHP_EX] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.SHP_EX, sizeof(MI_ISP_IQ_SHARPNESS_EX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.NR3D_EX, pData, sizeof(MI_ISP_IQ_NR3D_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D_EX] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.NR3D_EX, sizeof(MI_ISP_IQ_NR3D_EX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DUMMY, pData, sizeof(MI_ISP_IQ_DUMMY_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DUMMY] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DUMMY, sizeof(MI_ISP_IQ_DUMMY_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.DUMMY_EX, pData, sizeof(MI_ISP_IQ_DUMMY_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DUMMY_EX] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.DUMMY_EX, sizeof(MI_ISP_IQ_DUMMY_EX_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(&pIqHandle->IQAPI20.TEMP, pData, sizeof(MI_ISP_IQ_TEMP_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_TEMP] = 1;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    memcpy(pData, &pIqHandle->IQAPI20.TEMP, sizeof(MI_ISP_IQ_TEMP_TYPE_t));

    return ret;
}

inline MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return 6;
    }

    pData->u8Temperature = pIqHandle->IQAPI20.TEMP_INFO.u8Temperature;

    return ret;
}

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

inline MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        CamOsPrintf("[%s] Failure!! \n", __FUNCTION__);
        return 12;
    }

    ret = pIqHandle->pIQ_API_Cali_OBC_Apply(hIq, pData);

    return ret;
}

inline MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        CamOsPrintf("[%s] Failure!! \n", __FUNCTION__);
        return 12;
    }

    ret = pIqHandle->pIQ_API_Cali_LSC_Apply(hIq, pData);

    return ret;
}

inline MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        CamOsPrintf("[%s] Failure!! \n", __FUNCTION__);
        return 12;
    }

    ret = pIqHandle->pIQ_API_Cali_ALSC_Apply(hIq, pData);

    return ret;
}

inline MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pIqHandle == NULL || pHeader == NULL)
    {
        CamOsPrintf("[%s] Failure!! \n", __FUNCTION__);
        return 12;
    }

    ret = pIqHandle->pIQ_API_Cali_SDC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    ISP_API_DEBUG();

    switch (nCtlID)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetVersionInfo, pIQHandle, MI_ISP_IQ_VERSION_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetFastMdoe, pIQHandle, MI_ISP_IQ_FAST_MODE_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetColorToGray, pIQHandle, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetContrast, pIQHandle, MI_ISP_IQ_CONTRAST_TYPE_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetBrightness, pIQHandle, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLightness, pIQHandle, MI_ISP_IQ_LIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetGammaLUT, pIQHandle, MI_ISP_IQ_RGBGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YUVGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSaturation, pIQHandle, MI_ISP_IQ_SATURATION_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDefog, pIQHandle, MI_ISP_IQ_DEFOG_TYPE_t);
            break;
        case ID_API_ISP_IQ_CCM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetRGBmatrix, pIQHandle, MI_ISP_IQ_RGBMATRIX_TYPE_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetFalseColor, pIQHandle, MI_ISP_IQ_FALSECOLOR_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNR3D, pIQHandle, MI_ISP_IQ_NR3D_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRDeSpike, pIQHandle, MI_ISP_IQ_NRDESPIKE_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRLuma, pIQHandle, MI_ISP_IQ_NRLUMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma, pIQHandle, MI_ISP_IQ_NRChroma_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSharpness, pIQHandle, MI_ISP_IQ_SHARPNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetCrossTalk, pIQHandle, MI_ISP_IQ_CROSSTALK_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetOBC, pIQHandle, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetOBC_P1, pIQHandle, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR, pIQHandle, MI_ISP_IQ_WDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP, pIQHandle, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
            break;
        case ID_API_ISP_IQ_HSV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHSV, pIQHandle, MI_ISP_IQ_HSV_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetRGBIR, pIQHandle, MI_ISP_IQ_RGBIR_TYPE_t);
            break;
        case ID_API_ISP_IQ_FPN:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_PFC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetPFC, pIQHandle, MI_ISP_IQ_PFC_TYPE_t);
            break;
        case ID_API_ISP_IQ_DM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDEMOSAIC, pIQHandle, MI_ISP_IQ_DEMOSAIC_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetCOLORTRANS, pIQHandle, MI_ISP_IQ_COLORTRANS_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHDR, pIQHandle, MI_ISP_IQ_HDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_EFFECT:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetEffect, pIQHandle, MI_ISP_IQ_EFFECT_TYPE_t);
            break;
        case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_LSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC, pIQHandle, MI_ISP_IQ_LSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetMode, pIQHandle, MI_ISP_IQ_PARAM_MODE_e);
            break;
        case ID_API_ISP_IQ_NR3D_P1:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_R2Y:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetR2Y, pIQHandle, MI_ISP_IQ_R2Y_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC, pIQHandle, MI_ISP_IQ_ALSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC_CTRL, pIQHandle, MI_ISP_IQ_LSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_CTRL, pIQHandle, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_ADJ, pIQHandle, MI_ISP_IQ_ALSC_ADJ_t);
            break;
        case ID_API_ISP_IQ_ALSC_OFFSET:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_OFFSET, pIQHandle, MI_ISP_IQ_ALSC_OFFSET_t);
            break;
        case ID_API_ISP_IQ_STITCH_LPF:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSTITCH_LPF, pIQHandle, MI_ISP_IQ_STITCH_LPF_TYPE_t);
            break;
        case ID_API_ISP_IQ_AWBALIGN:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAwbAlign, pIQHandle, MI_ISP_IQ_AwbAlign_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetPFC_EX, pIQHandle, MI_ISP_IQ_PFC_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHDR_EX, pIQHandle, MI_ISP_IQ_HDR_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSHP_EX, pIQHandle, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNR_3D_EX, pIQHandle, MI_ISP_IQ_NR3D_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY, pIQHandle, MI_ISP_IQ_DUMMY_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY_EX, pIQHandle, MI_ISP_IQ_DUMMY_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDRCurveFull, pIQHandle, MI_ISP_IQ_WDRCurveFull_TYPE_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAdaptiveGamma, pIQHandle, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetTEMP, pIQHandle, MI_ISP_IQ_TEMP_TYPE_t);
            break;
        case ID_API_MAINTOOL_BYPASS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAPIBypassMode, pIQHandle, MI_ISP_API_BYPASS_TYPE_t);
            break;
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
        case ID_API_CALIBRATION_30_ApplyFPN:
            ret = 5;
            CamOsPrintf("[%s] - [ERROR] FPN_CaliApply API not support.\n", __FUNCTION__);
            break;
        case ID_API_CALIBRATION_30_ApplyOBC:
            ret = DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplySDC:
            ret = DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyLSC:
            ret = DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyALSC:
            ret = DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle, (void *)pData);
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

    ISP_API_DEBUG();

    switch (nCtlID)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetVersionInfo, pIQHandle, MI_ISP_IQ_VERSION_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_INIT_STATUS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetParaInitStatus, pIQHandle, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetFastMdoe, pIQHandle, MI_ISP_IQ_FAST_MODE_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetColorToGray, pIQHandle, MI_ISP_IQ_COLORTOGRAY_TYPE_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetContrast, pIQHandle, MI_ISP_IQ_CONTRAST_TYPE_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetBrightness, pIQHandle, MI_ISP_IQ_BRIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLightness, pIQHandle, MI_ISP_IQ_LIGHTNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetGammaLUT, pIQHandle, MI_ISP_IQ_RGBGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YUVGAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSaturation, pIQHandle, MI_ISP_IQ_SATURATION_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDefog, pIQHandle, MI_ISP_IQ_DEFOG_TYPE_t);
            break;
        case ID_API_ISP_IQ_CCM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetRGBmatrix, pIQHandle, MI_ISP_IQ_RGBMATRIX_TYPE_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetFalseColor, pIQHandle, MI_ISP_IQ_FALSECOLOR_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNR3D, pIQHandle, MI_ISP_IQ_NR3D_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRDeSpike, pIQHandle, MI_ISP_IQ_NRDESPIKE_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRLuma, pIQHandle, MI_ISP_IQ_NRLUMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma, pIQHandle, MI_ISP_IQ_NRChroma_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSharpness, pIQHandle, MI_ISP_IQ_SHARPNESS_TYPE_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCrossTalk, pIQHandle, MI_ISP_IQ_CROSSTALK_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBC, pIQHandle, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBC_P1, pIQHandle, MI_ISP_IQ_OBC_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR, pIQHandle, MI_ISP_IQ_WDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP, pIQHandle, MI_ISP_IQ_DYNAMIC_DP_TYPE_t);
            break;
        case ID_API_ISP_IQ_HSV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHSV, pIQHandle, MI_ISP_IQ_HSV_TYPE_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetRGBIR, pIQHandle, MI_ISP_IQ_RGBIR_TYPE_t);
            break;
        case ID_API_ISP_IQ_FPN:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_PFC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetPFC, pIQHandle, MI_ISP_IQ_PFC_TYPE_t);
            break;
        case ID_API_ISP_IQ_DM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDEMOSAIC, pIQHandle, MI_ISP_IQ_DEMOSAIC_TYPE_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCOLORTRANS, pIQHandle, MI_ISP_IQ_COLORTRANS_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHDR, pIQHandle, MI_ISP_IQ_HDR_TYPE_t);
            break;
        case ID_API_ISP_IQ_EFFECT:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetEffect, pIQHandle, MI_ISP_IQ_EFFECT_TYPE_t);
            break;
        case ID_API_ISP_IQ_SYS_MCNR_MEMORY:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_LSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC, pIQHandle, MI_ISP_IQ_LSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetMode, pIQHandle, MI_ISP_IQ_PARAM_MODE_e);
            break;
        case ID_API_ISP_IQ_LinearityLUT:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLinearityLUT, pIQHandle, MI_ISP_IQ_GAMMA_LUT_TYPE_t);
            break;
        case ID_API_ISP_IQ_OBCCALIB:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBCCALIB, pIQHandle, MI_ISP_IQ_OBC4Ch_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR3D_P1:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE:
            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", nCtlID);
            break;
        case ID_API_ISP_IQ_R2Y:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetR2Y, pIQHandle, MI_ISP_IQ_R2Y_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC, pIQHandle, MI_ISP_IQ_ALSC_TYPE_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC_CTRL, pIQHandle, MI_ISP_IQ_LSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_CTRL, pIQHandle, MI_ISP_IQ_ALSC_CTRL_TYPE_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_ADJ, pIQHandle, MI_ISP_IQ_ALSC_ADJ_t);
            break;
        case ID_API_ISP_IQ_ALSC_OFFSET:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_OFFSET, pIQHandle, MI_ISP_IQ_ALSC_OFFSET_t);
            break;
        case ID_API_ISP_IQ_STITCH_LPF:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSTITCH_LPF, pIQHandle, MI_ISP_IQ_STITCH_LPF_TYPE_t);
            break;
        case ID_API_ISP_IQ_AWBALIGN:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAwbAlign, pIQHandle, MI_ISP_IQ_AwbAlign_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t);
            break;
        case ID_API_ISP_IQ_QUERY_CCM_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCCMInfo, pIQHandle, MI_ISP_IQ_CCM_INFO_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NRLuma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NRChroma_Adv_TYPE_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetPFC_EX, pIQHandle, MI_ISP_IQ_PFC_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHDR_EX, pIQHandle, MI_ISP_IQ_HDR_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSHP_EX, pIQHandle, MI_ISP_IQ_SHARPNESS_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNR_3D_EX, pIQHandle, MI_ISP_IQ_NR3D_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY, pIQHandle, MI_ISP_IQ_DUMMY_TYPE_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY_EX, pIQHandle, MI_ISP_IQ_DUMMY_EX_TYPE_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDRCurveFull, pIQHandle, MI_ISP_IQ_WDRCurveFull_TYPE_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAdaptiveGamma, pIQHandle, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NRChroma_Pre_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP, pIQHandle, MI_ISP_IQ_TEMP_TYPE_t);
            break;
        case ID_API_ISP_IQ_TEMP_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP_INFO, pIQHandle, MI_ISP_IQ_TEMP_INFO_TYPE_t);
            break;
        case ID_API_MAINTOOL_IQ_INDEX:
            ISP_API_CALL(DrvAlgo_IF_IQ_Getind, pIQHandle, MI_ISP_IQ_INDEX_e);
            break;
        case ID_API_MAINTOOL_BYPASS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAPIBypassMode, pIQHandle, MI_ISP_API_BYPASS_TYPE_t);
            break;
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

