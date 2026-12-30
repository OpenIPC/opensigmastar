#include "../../common/ispalgo_types.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_struct.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../../../ispmid/pub/libcamera_error_code.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "../../../hal/infinity6b0/inc/camalgo/calibration_api.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "cam_os_wrapper.h"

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

int DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);
int DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);
int DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo);
int DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo);
int DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *Flag);
int DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe);
int DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe);
int DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd);
int DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd);
int DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_INDEX_e *iqind);
int DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass);
int DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass);
int DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
int DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
inline int DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType);
int DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_OBC4Ch_TYPE_t *sOBC);
int DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo);
int DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
int DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
int DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData);
int DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *eAeHistWghtY);
int DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_EXPO_INFO_TYPE_t *sExpInfo);
int DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp);
int DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp);
int DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode);
int DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode);
int DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
int DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
int DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
int DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp);
int DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
int DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
int DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
int DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
int DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
int DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
int DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
int DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
int DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
int DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
int DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
int DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
int DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
int DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
int DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
int DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
int DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
int DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
int DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker);
int DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker);
int DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *sFlickerInfo);
int DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy);
int DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy);
int DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy);
int DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy);
int DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *sStrategyInfo);
int DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE);
int DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE);
int DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr);
int DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr);
int DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer);
int DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer);
int DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
int DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
int DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
int DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
int DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo);
int DrvAlgo_IF_AWB_SetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr);
int DrvAlgo_IF_AWB_GetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr);
int DrvAlgo_IF_AWB_GetCurCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sCtAttr);
int DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, short unsigned int uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
int DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, short unsigned int uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
int DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis);
int DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis);
int DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
int DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
int DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb);
int DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb);
int DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData);
int DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData);
int DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData);
int DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData);
int DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData);
int DrvAlgo_IF_ApiSet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData);
int DrvAlgo_IF_ApiGet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData);

int DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block)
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

int DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip)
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

int DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo)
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

int DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VERSION_INFO_TYPE_t *IQVersionInfo)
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

int DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *Flag)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFlag = FALSE;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret == SUCCESS)
        ret = pIqHandle->pIQ_GetIQParaInitStatus(hIq, &bFlag);

    Flag->stParaAPI.bFlag = bFlag;

    return ret;
}

int DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe;

    if (pIqHandle == NULL)
        ret = 6;

    bFastMdoe = FastMdoe->stParaAPI.bFastMode;

    if (ret == SUCCESS)
        ret = pIqHandle->pIQ_SetFastMode(hIq, &bFastMdoe);

    return ret;
}

int DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FAST_MODE_TYPE_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe = FALSE;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret == SUCCESS)
        ret = pIqHandle->pIQ_GetFastMode(hIq, &bFastMdoe);

    FastMdoe->stParaAPI.bFastMode = bFastMdoe;

    return ret;
}

int DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd)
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

int DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_PARAM_MODE_e *ParaModInd)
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

int DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_INDEX_e *iqind)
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

int DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MI_ISP_API_ID_e apiID;
    MI_ISP_BYPASS_MODE_e bMode;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_API_BYPASS_TYPE_t *sBypass)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MI_ISP_API_ID_e apiID;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

int DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

inline int DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType)
{
    return 5;
}

int DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_OBC4Ch_TYPE_t *sOBC)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    sOBC->u16OBC4Ch[0] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
    sOBC->u16OBC4Ch[1] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
    sOBC->u16OBC4Ch[2] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
    sOBC->u16OBC4Ch[3] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;

    return ret;
}

int DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo)
{
    MS_S32 ret = SUCCESS;
    MS_U8 i;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;
    for (i = 0; i < 9; i++)
        sCCMInfo->u16CCM[i + i / 3] = ((MS_U16 *)pIqHandle->iq_sub.IQ_CCM.data)[i + 3];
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
                if (u16CCM_Coef < 0x1000)
                {
                    s16CCM_Sum += (MS_S16)u16CCM_Coef;
                }
                else
                    s16CCM_Sum += (MS_S16)(u16CCM_Coef - 0x2000);
            }
        }
    }
    sCCMInfo->u16CCT = pIqHandle->iq_info3a.cct_smo;
    return ret;
}

int DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DM, pData, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DM] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DM, sizeof(MI_ISP_IQ_DEMOSAIC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.CTG, pData, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CTG] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.CTG, sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.LIG, pData, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LIG] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.LIG, sizeof(MI_ISP_IQ_LIGHTNESS_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.CST, pData, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CST] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.CST, sizeof(MI_ISP_IQ_CONTRAST_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.BRI, pData, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_BRI] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.BRI, sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.GMA, pData, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GMA] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.GMA, sizeof(MI_ISP_IQ_RGBGAMMA_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.YUVGMA, pData, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_YUVGMA] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.YUVGMA, sizeof(MI_ISP_IQ_YUVGAMMA_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.ADAPT_GMA, pData, sizeof(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GMA] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.ADAPT_GMA, sizeof(MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.SAT, pData, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SAT] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.SAT, sizeof(MI_ISP_IQ_SATURATION_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DEFOG, pData, sizeof(MI_ISP_IQ_DEFOG_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DEFOG] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DEFOG, sizeof(MI_ISP_IQ_DEFOG_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.CCM, pData, sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CCM] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.CCM, sizeof(MI_ISP_IQ_RGBMATRIX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.FCOLOR, pData, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_FCOLOR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.FCOLOR, sizeof(MI_ISP_IQ_FALSECOLOR_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.NR3D, pData, sizeof(MI_ISP_IQ_NR3D_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.NR3D, sizeof(MI_ISP_IQ_NR3D_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.NR3D_P1, pData, sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D_P1] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.NR3D_P1, sizeof(MI_ISP_IQ_NR3D_P1_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.NRDeSpike, pData, sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_DeSpike] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.NRDeSpike, sizeof(MI_ISP_IQ_NRDESPIKE_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.NRNlm, pData, sizeof(MI_ISP_IQ_NRLUMA_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_NLM] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.NRNlm, sizeof(MI_ISP_IQ_NRLUMA_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.MXNR, pData, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_MXNR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.MXNR, sizeof(MI_ISP_IQ_NRChroma_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.SHP, pData, sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SHP] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.SHP, sizeof(MI_ISP_IQ_SHARPNESS_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.CR, pData, sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_CR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.CR, sizeof(MI_ISP_IQ_CROSSTALK_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.OBC, pData, sizeof(MI_ISP_IQ_OBC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_OBC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.OBC, sizeof(MI_ISP_IQ_OBC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.OBC_P1, pData, sizeof(MI_ISP_IQ_OBC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_OBC_P1] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.OBC_P1, sizeof(MI_ISP_IQ_OBC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.WDR, pData, sizeof(MI_ISP_IQ_WDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDR_LOC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.WDR, sizeof(MI_ISP_IQ_WDR_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.WDRCurveAdv, pData, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDRCurveAdv] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.WDRCurveAdv, sizeof(MI_ISP_IQ_WDRCurveAdv_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.WDRCurveFull, pData, sizeof(MI_ISP_IQ_WDRCurveFull_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_WDRCurveFull] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.WDRCurveFull, sizeof(MI_ISP_IQ_WDRCurveFull_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DPC, pData, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DPC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DPC, sizeof(MI_ISP_IQ_DYNAMIC_DP_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DPC_CLUSTER, pData, sizeof(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DPC_CLUSTER] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DPC_CLUSTER, sizeof(MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.HSV, pData, sizeof(MI_ISP_IQ_HSV_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HSV] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.HSV, sizeof(MI_ISP_IQ_HSV_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.RGBIR, pData, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_RGBIR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.RGBIR, sizeof(MI_ISP_IQ_RGBIR_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.FPN, pData, sizeof(MI_ISP_IQ_FPN_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_FPN] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.FPN, sizeof(MI_ISP_IQ_FPN_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.PFC, pData, sizeof(MI_ISP_IQ_PFC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_PFC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.PFC, sizeof(MI_ISP_IQ_PFC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.COLORTRANS, pData, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_COLORTRANS] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.COLORTRANS, sizeof(MI_ISP_IQ_COLORTRANS_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.HDR, pData, sizeof(MI_ISP_IQ_HDR_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HDR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.HDR, sizeof(MI_ISP_IQ_HDR_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.EFFECT, pData, sizeof(MI_ISP_IQ_EFFECT_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_EFFECT] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.EFFECT, sizeof(MI_ISP_IQ_EFFECT_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.LSC, pData, sizeof(MI_ISP_IQ_LSC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LSC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.LSC, sizeof(MI_ISP_IQ_LSC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.LSC_CTRL, pData, sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_LSC_CTRL] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.LSC_CTRL, sizeof(MI_ISP_IQ_LSC_CTRL_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.ALSC, pData, sizeof(MI_ISP_IQ_ALSC_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.ALSC, sizeof(MI_ISP_IQ_ALSC_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.ALSC_CTRL, pData, sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_ALSC_CTRL] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.ALSC_CTRL, sizeof(MI_ISP_IQ_ALSC_CTRL_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.R2Y, pData, sizeof(MI_ISP_IQ_R2Y_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_R2Y] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.R2Y, sizeof(MI_ISP_IQ_R2Y_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.GNR, pData, sizeof(MI_ISP_IQ_NRLuma_Adv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_GNR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.GNR, sizeof(MI_ISP_IQ_NRLuma_Adv_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.SIIR, pData, sizeof(MI_ISP_IQ_NRChroma_Adv_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SIIR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.SIIR, sizeof(MI_ISP_IQ_NRChroma_Adv_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.XNR, pData, sizeof(MI_ISP_IQ_NRChroma_Pre_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_XNR] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.XNR, sizeof(MI_ISP_IQ_NRChroma_Pre_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.PFC_EX, pData, sizeof(MI_ISP_IQ_PFC_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_PFC_EX] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.PFC_EX, sizeof(MI_ISP_IQ_PFC_EX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.HDR_EX, pData, sizeof(MI_ISP_IQ_HDR_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_HDR_EX] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.HDR_EX, sizeof(MI_ISP_IQ_HDR_EX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.SHP_EX, pData, sizeof(MI_ISP_IQ_SHARPNESS_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_SHP_EX] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.SHP_EX, sizeof(MI_ISP_IQ_SHARPNESS_EX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.NR3D_EX, pData, sizeof(MI_ISP_IQ_NR3D_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_NR_3D_EX] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.NR3D_EX, sizeof(MI_ISP_IQ_NR3D_EX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DUMMY, pData, sizeof(MI_ISP_IQ_DUMMY_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DUMMY] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DUMMY, sizeof(MI_ISP_IQ_DUMMY_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.DUMMY_EX, pData, sizeof(MI_ISP_IQ_DUMMY_EX_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_DUMMY_EX] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.DUMMY_EX, sizeof(MI_ISP_IQ_DUMMY_EX_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(&pIqHandle->IQAPI20.TEMP, pData, sizeof(MI_ISP_IQ_TEMP_TYPE_t));
    pIqHandle->IQAPI20.APITrigger.APICHK[API20_TEMP] = 1;

    return ret;
}

int DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(pData, &pIqHandle->IQAPI20.TEMP, sizeof(MI_ISP_IQ_TEMP_TYPE_t));

    return ret;
}

int DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    pData->u8Temperature = pIqHandle->IQAPI20.TEMP_INFO.u8Temperature;

    return ret;
}

int DrvAlgo_IF_AE_GetHistWghtY(AeHandle hAe, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *eAeHistWghtY)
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

int DrvAlgo_IF_AE_QueryExposureInfo(AeHandle hAe, MI_ISP_AE_EXPO_INFO_TYPE_t *sExpInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AE_SetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp)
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

int DrvAlgo_IF_AE_GetEVComp(AeHandle hAe, MI_ISP_AE_EV_COMP_TYPE_t *sAeEvComp)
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

int DrvAlgo_IF_AE_SetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode)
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

int DrvAlgo_IF_AE_GetExpMode(AeHandle hAe, MI_ISP_AE_MODE_TYPE_e *mode)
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

int DrvAlgo_IF_AE_SetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    ret = pAeHandle->pAE_SetManualExpo(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

int DrvAlgo_IF_AE_GetManualExpo(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    ret = pAeHandle->pAE_GetManualExpo(hAe, (MS_U16 *)&sManualExp->u32FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);

    return ret;
}

int DrvAlgo_IF_AE_SetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    ret = pAeHandle->pAE_SetManualExpoShort(hAe, sManualExp->u32FNx10, sManualExp->u32SensorGain, sManualExp->u32ISPGain, sManualExp->u32US);

    return ret;
}

int DrvAlgo_IF_AE_GetManualExpoShort(AeHandle hAe, MI_ISP_AE_EXPO_VALUE_TYPE_t *sManualExp)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    ret = pAeHandle->pAE_GetManualExpoShort(hAe, (MS_U16 *)&sManualExp->u32FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);

    return ret;
}

int DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget)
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

int DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    pAeHandle->pAE_GetTarget(hAe, (INTP_LUT *)sAETarget);

    return ret;
}

int DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin)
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

int DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin)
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

int DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit)
{
    u32 uVar2;
    u32 uVar3;
    MI_U32 MVar4;

    if (hAe == (AeHandle)0x0)
        return 6;
    uVar2 = sExpLimit->u32MinShutterUS;
    uVar3 = sExpLimit->u32MaxShutterUS;
    if (uVar2 == 0)
        uVar2 = 1;
    if (*(u32 *)((int)hAe + 0xa5c) <= uVar2)
        uVar2 = *(u32 *)((int)hAe + 0xa5c);
    sExpLimit->u32MinShutterUS = uVar2;
    if (uVar3 == 0)
        uVar3 = 1;
    if (*(u32 *)((int)hAe + 0xa5c) <= uVar3)
        uVar3 = *(u32 *)((int)hAe + 0xa5c);
    MVar4 = sExpLimit->u32MinFNx10;
    sExpLimit->u32MaxShutterUS = uVar3;
    if (MVar4 < 10)
        MVar4 = 10;
    if (0xdb < MVar4)
        MVar4 = 0xdc;
    sExpLimit->u32MinFNx10 = MVar4;
    MVar4 = sExpLimit->u32MaxFNx10;
    if (MVar4 < 10)
        MVar4 = 10;
    if (0xdb < MVar4)
        MVar4 = 0xdc;
    sExpLimit->u32MaxFNx10 = MVar4;
    MVar4 = sExpLimit->u32MinISPGain;
    if (MVar4 < 0x400)
        MVar4 = 0x400;
    sExpLimit->u32MinISPGain = MVar4;
    MVar4 = sExpLimit->u32MinSensorGain;
    if (MVar4 < 0x400)
        MVar4 = 0x400;
    sExpLimit->u32MinSensorGain = MVar4;
    MVar4 = sExpLimit->u32MaxISPGain;
    if (MVar4 < 0x400)
        MVar4 = 0x400;
    sExpLimit->u32MaxISPGain = MVar4;
    MVar4 = sExpLimit->u32MaxSensorGain;
    if (MVar4 < 0x400)
        MVar4 = 0x400;
    sExpLimit->u32MaxSensorGain = MVar4;
    ((int (*)())*(void **)((int)hAe + 0xdc))(hAe,uVar2 & 0xffff,uVar3);
    ((int (*)())*(void **)((int)hAe + 0xe4))(hAe,(u16)sExpLimit->u32MinFNx10,(u16)sExpLimit->u32MaxFNx10);
    ((int (*)())*(void **)((int)hAe + 0xf4))(hAe,(u16)sExpLimit->u32MinISPGain,(u16)sExpLimit->u32MinSensorGain);
    return ((int (*)())*(void **)((int)hAe + 0xec))(hAe,sExpLimit->u32MaxISPGain,sExpLimit->u32MaxSensorGain) ;
}

int DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetMinMaxShutterUS(hAe, (MS_U16 *)&sExpLimit->u32MinShutterUS, &sExpLimit->u32MaxShutterUS);
    pAeHandle->pAE_GetMinMaxAperture(hAe, (MS_U16 *)&sExpLimit->u32MinFNx10, (MS_U16 *)&sExpLimit->u32MaxFNx10);
    pAeHandle->pAE_GetMinGains(hAe, (MS_U16 *)&sExpLimit->u32MinISPGain, (MS_U16 *)&sExpLimit->u32MinSensorGain);
    ret = pAeHandle->pAE_GetMaxGains(hAe, &sExpLimit->u32MaxISPGain, &sExpLimit->u32MaxSensorGain);

    return ret;
}

int DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    int iVar1;
    AE_EXPO_TBL strTBL;

    if (hAe == (AeHandle)0x0)
        return 6;

    memcpy(strTBL.ExpoTbl,sExpTbl->stExpoTbl,0x100);
    strTBL.u2NumPoints = (u16)sExpTbl->u32NumPoints;
    iVar1 = ((int (*)())*(void **)((int)hAe + 0xfc))(hAe,&strTBL);
    return iVar1;
}

int DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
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

int DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    AE_EXPO_TBL strTBL;

    if (hAe == (AeHandle)0x0)
        return 6;

    memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
    strTBL.u2NumPoints = sExpTbl->u32NumPoints;
    return pAeHandle->pAE_SetPlainShortExpTbl(pAeHandle, &strTBL);
}

int DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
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

int DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType)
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

int DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType)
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

int DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt)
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

int DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt)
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

int DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    switch (*eFlicker)
    {
        case SS_AE_FLICKER_TYPE_DISABLE:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_DISABLE);
            break;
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
        default:
            ret = pAeHandle->pAE_SetFlickerMode(hAe, AE_FLICKER_DISABLE);
            break;
    }

    return ret;
}

int DrvAlgo_IF_AE_GetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AE_SetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    pAeHandle->pAE_SetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

int DrvAlgo_IF_AE_GetFlickerEX(AeHandle hAe, MI_ISP_AE_FLICKER_EX_TYPE_t *strFlicker)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    pAeHandle->pAE_GetFlickerModeEX(hAe, (AE_FLICKER_DETECT_TYPE_t *)strFlicker);

    return ret;
}

int DrvAlgo_IF_AE_GetFlickerInfo(AeHandle hAe, MI_ISP_AE_FLICKER_EX_INFO_TYPE_t *sFlickerInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    sFlickerInfo->bIsEffective = pAeHandle->strFlickerEx.bScoreEffective;
    sFlickerInfo->eFlickerType = pAeHandle->strFlickerEx.strParam.eFlickerType;
    sFlickerInfo->u16Score = pAeHandle->strFlickerEx.u2Score;

    return ret;
}

int DrvAlgo_IF_AE_SetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy)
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

int DrvAlgo_IF_AE_GetStrategy(AeHandle hAe, MI_ISP_AE_STRATEGY_TYPE_t *sSetAeStrategy)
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

int DrvAlgo_IF_AE_SetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy)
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

int DrvAlgo_IF_AE_GetStrategyEX(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_TYPE_t *sStrategy)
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

int DrvAlgo_IF_AE_GetStrategyEXInfo(AeHandle hAe, MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t *sStrategyInfo)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    sStrategyInfo->u16GMBlendRatio = pAeHandle->strStrategyEx.strInfo.u2GMBlendRatio;
    sStrategyInfo->u16UpperLimitTargetx10 = pAeHandle->strStrategyEx.strInfo.u2UpperLimitTargetx10;
    sStrategyInfo->u16LowerLimitTargetx10 = pAeHandle->strStrategyEx.strInfo.u2LowerLimitTargetx10;
    sStrategyInfo->u16BTCntPcntx10 = pAeHandle->strStrategyEx.strInfo.u2BTCntPcntx10;
    sStrategyInfo->u16DTCntPcntx10 = pAeHandle->strStrategyEx.strInfo.u2DTCntPcntx10;
    sStrategyInfo->u16BTYx10 = pAeHandle->strStrategyEx.strInfo.u2BTYx10;
    sStrategyInfo->u16DTYx10 = pAeHandle->strStrategyEx.strInfo.u2DTYx10;

    return ret;
}

int DrvAlgo_IF_AE_SetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE)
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

int DrvAlgo_IF_AE_GetRGBIRAE(AeHandle hAe, MI_ISP_AE_RGBIR_AE_TYPE_t *sRGBIRAE)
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

int DrvAlgo_IF_AE_SetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr)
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

int DrvAlgo_IF_AE_GetAEHDR(AeHandle hAe, MI_ISP_AE_HDR_TYPE_t *AeHdr)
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

int DrvAlgo_IF_AE_SetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer)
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

int DrvAlgo_IF_AE_GetStabilizer(AeHandle hAe, MI_ISP_AE_STABILIZER_TYPE_t *sStabilizer)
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

int DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
{
    u32 uVar1;
    u32 uVar2;
    u32 *p0;
    int iVar3;
    u16 uVar5;
    MI_U16 *pMVar6;
    MI_U16 *pMVar7;
    MI_U16 *pMVar8;
    CT_WEIGHT_PARAM_t *pCVar9;
    u32 uVar10;
    u32 uVar11;

    if (hAwb == (AwbHandle)0x0)
        return 6;
    p0 = CamOsMemCalloc(1,8);
    ((int (*)())*(void **)((int)hAwb + 4))(hAwb,sWBAttr->eState);
    pCVar9 = (sWBAttr->stAutoParaAPI).stLvWeight;
    ((int (*)())*(void **)((int)hAwb + 0xc))(hAwb,sWBAttr->eOpType);
    uVar10 = 0;
    ((int (*)())*(void **)((int)hAwb + 0x28))(hAwb,(sWBAttr->stAutoParaAPI).u8Speed);
    *p0 = *(u32 *)&sWBAttr->stManualParaAPI;
    p0[1] = *(u32 *)&(sWBAttr->stManualParaAPI).u16Gbgain;
    iVar3 = ((int (*)())*(void **)((int)hAwb + 0x9c))(hAwb,p0);
    ((int (*)())*(void **)((int)hAwb + 0xbc))(hAwb,(u16)(sWBAttr->stAutoParaAPI).eAdvType);
    ((int (*)())*(void **)((int)hAwb + 0x80)) (hAwb,(sWBAttr->stAutoParaAPI).u8ConvInThd,(sWBAttr->stAutoParaAPI).u8ConvOutThd);
    ((int (*)())*(void **)((int)hAwb + 0xa8)) (hAwb,(sWBAttr->stAutoParaAPI).u8RGStrength,(sWBAttr->stAutoParaAPI).u8BGStrength);
    ((int (*)())*(void **)((int)hAwb + 0x1c))(hAwb,(sWBAttr->stAutoParaAPI).eAlgType);
    *(u16 *)((char *)&uVar1 + 0) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxRgain;
    *(u16 *)((char *)&uVar1 + 2) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MinRgain;
    *(u16 *)((char *)&uVar2 + 0) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxBgain;
    *(u16 *)((char *)&uVar2 + 2) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MinBgain;
    ((int (*)())*(void **)((int)hAwb + 0xc4))(hAwb,uVar1,uVar2);
    do
    {
        uVar11 = uVar10 & 0xffff;
        uVar10 = uVar10 + 1;
        ((int (*)())*(void **)((int)hAwb + 0xf4))(hAwb,uVar11,pCVar9);
        ((int (*)())*(void **)((int)hAwb + 0xfc))(hAwb,uVar11,(CT_RATIO_PARAM_t *)(pCVar9 + 0x12));
        ((int (*)())*(void **)((int)hAwb + 0x104))(hAwb,uVar11,(CT_RATIO_PARAM_t *)(pCVar9 + 0x24));
        pCVar9 = pCVar9 + 1;
    } while (uVar10 != 0x12);
    pMVar6 = (sWBAttr->stAutoParaAPI).u16WpWeight;
    pMVar7 = pMVar6;
    do
    {
        uVar5 = *pMVar7;
        if (399 < uVar5)
            uVar5 = 400;
        if (uVar5 == 0)
            uVar5 = 1;
        pMVar8 = pMVar7 + 1;
        *pMVar7 = uVar5;
        pMVar7 = pMVar8;
    } while ((MI_U16 *)((u8 *)&(sWBAttr->stAutoParaAPI) + 0x462) != pMVar8);
    ((int (*)())*(void **)((int)hAwb + 0x10c))(hAwb,pMVar6);
    ((int (*)())*(void **)((int)hAwb + 0x114))(hAwb,(sWBAttr->stAutoParaAPI).u32WeightWin);
    CamOsMemRelease(p0);
    *(u32 *)((int)hAwb + 0xc1c) = 1;
    return (iVar3 == 0) ? 0 : 7;
}

int DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
{
    u32 *p0;
    MS_S32 MVar1;
    u32 uVar2;
    u32 uVar3;
    CT_WEIGHT_PARAM_t *pCVar4;
    u32 uVar5;
    u16 local_34;
    u16 local_32;
    MI_ISP_SM_STATE_TYPE_e local_30;
    MI_ISP_AWB_MODE_TYPE_e local_2c;
    AWB_CT_LIMIT_ATTR_S sCTLimit;

    uVar3 = 0;
    local_34 = 0;
    local_32 = 0;
    if (hAwb != (AwbHandle)0x0)
    {
        p0 = CamOsMemCalloc(1,8);
        ((int (*)())*(void **)((int)hAwb + 8))(hAwb,&local_30);
        pCVar4 = (sWBAttr->stAutoParaAPI).stLvWeight;
        sWBAttr->eState = local_30;
        ((int (*)())*(void **)((int)hAwb + 0x10))(hAwb,&local_2c);
        sWBAttr->eOpType = local_2c;
        ((int (*)())*(void **)((int)hAwb + 0x2c))(hAwb,&sWBAttr->stAutoParaAPI);
        ((int (*)())*(void **)((int)hAwb + 0x98))(hAwb,p0);
        uVar2 = *p0;
        (sWBAttr->stManualParaAPI).u16Rgain = (short)uVar2;
        (sWBAttr->stManualParaAPI).u16Grgain = (short)(uVar2 >> 0x10);
        uVar2 = p0[1];
        (sWBAttr->stManualParaAPI).u16Gbgain = (short)uVar2;
        (sWBAttr->stManualParaAPI).u16Bgain = (short)(uVar2 >> 0x10);
        ((int (*)())*(void **)((int)hAwb + 0xb8))(hAwb,&local_34);
        (sWBAttr->stAutoParaAPI).eAdvType = local_34;
        ((int (*)())*(void **)((int)hAwb + 0x7c)) (hAwb,&(sWBAttr->stAutoParaAPI).u8ConvInThd,&(sWBAttr->stAutoParaAPI).u8ConvOutThd);
        ((int (*)())*(void **)((int)hAwb + 0xa4)) (hAwb,&(sWBAttr->stAutoParaAPI).u8RGStrength,&(sWBAttr->stAutoParaAPI).u8BGStrength);
        ((int (*)())*(void **)((int)hAwb + 0x18))(hAwb,&local_32);
        (sWBAttr->stAutoParaAPI).eAlgType = local_32;
        ((int (*)())*(void **)((int)hAwb + 0xc0))(hAwb,&sCTLimit);
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxRgain = sCTLimit.u2MaxRgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MinRgain = sCTLimit.u2MinRgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxBgain = sCTLimit.u2MaxBgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MinBgain = sCTLimit.u2MinBgain;
        do
        {
            uVar5 = uVar3 & 0xffff;
            uVar3 = uVar3 + 1;
            ((int (*)())*(void **)((int)hAwb + 0xf0))(hAwb,uVar5,pCVar4);
            ((int (*)())*(void **)((int)hAwb + 0xf8))(hAwb,uVar5,(CT_RATIO_PARAM_t *)(pCVar4 + 0x12));
            ((int (*)())*(void **)((int)hAwb + 0x100))(hAwb,uVar5,(CT_RATIO_PARAM_t *)(pCVar4 + 0x24));
            pCVar4 = pCVar4 + 1;
        } while (uVar3 != 0x12);
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0x108))(hAwb,(sWBAttr->stAutoParaAPI).u16WpWeight);
        ((int (*)())*(void **)((int)hAwb + 0x110))(hAwb,(sWBAttr->stAutoParaAPI).u32WeightWin);
        CamOsMemRelease(p0);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
{
    AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t *pAVar1;
    MI_ISP_BOOL_e *p0;
    MS_S32 MVar2;
    MI_ISP_BOOL_e *pMVar3;

    if (hAwb == (AwbHandle)0x0)
        return 6;
    p0 = CamOsMemCalloc(1,0x34);
    pAVar1 = sWBAttrEx->stLightInfo;
    *p0 = sWBAttrEx->bExtraLightEn;
    pMVar3 = p0;
    do
    {
        *(MI_U16 *)(pMVar3 + 1) = sWBAttrEx->stLightInfo[0].u16WhiteRgain;
        *(MI_U16 *)((int)pMVar3 + 6) = sWBAttrEx->stLightInfo[0].u16WhiteBgain;
        *(MI_U8 *)((int)pMVar3 + 10) = sWBAttrEx->stLightInfo[0].u8AreaSize;
        sWBAttrEx = (MI_ISP_AWB_ATTR_EX_TYPE_t *)&sWBAttrEx->stLightInfo[0].bExclude;
        pMVar3 = pMVar3 + 3;
        *pMVar3 = *(MI_ISP_BOOL_e *)sWBAttrEx;
    } while (sWBAttrEx != (MI_ISP_AWB_ATTR_EX_TYPE_t *)&pAVar1[3].bExclude);
    MVar2 = ((int (*)())*(void **)((int)hAwb + 0xb4)) (hAwb,*p0,p0[1],p0[2],p0[3],p0[4],p0[5],p0[6],p0[7],p0[8],p0[9],p0[10],p0[0xb] ,p0[0xc]);
    CamOsMemRelease(p0);
    return MVar2;
}

int DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
{
    MI_ISP_BOOL_e *p0;
    MS_S32 MVar1;
    MI_ISP_BOOL_e *pMVar2;

    if (hAwb == (AwbHandle)0x0)
        return 6;
    p0 = CamOsMemCalloc(1,0x34);
    MVar1 = ((int (*)())*(void **)((int)hAwb + 0xb0))(hAwb,p0);
    sWBAttrEx->bExtraLightEn = *p0;
    pMVar2 = p0;
    do
    {
        sWBAttrEx->stLightInfo[0].u16WhiteRgain = (short)pMVar2[1];
        sWBAttrEx->stLightInfo[0].u16WhiteBgain = *(MI_U16 *)((int)pMVar2 + 6);
        sWBAttrEx->stLightInfo[0].u8AreaSize = *(u8 *)((int)pMVar2 + 10);
        pMVar2 = pMVar2 + 3;
        sWBAttrEx = (MI_ISP_AWB_ATTR_EX_TYPE_t *)&sWBAttrEx->stLightInfo[0].bExclude;
        *(MI_ISP_BOOL_e *)sWBAttrEx = *pMVar2;
    } while (pMVar2 != p0 + 0xc);
    CamOsMemRelease(p0);
    return MVar1;
}

int DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo)
{
    u32 *p0;
    MI_ISP_BOOL_e MVar1;
    MS_S32 MVar2;

    if (hAwb == (AwbHandle)0x0)
    {
        MVar2 = 6;
    }
    else
    {
        p0 = CamOsMemCalloc(1,0x10);
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_IsStable)(hAwb);
        sWBInfo->bIsStable = MVar1;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetColorTemp)(hAwb,&sWBInfo->u16ColorTemp);
        MVar2 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetWBIspGain)(hAwb,p0);
        sWBInfo->u16Rgain = (MI_U16)*p0;
        sWBInfo->u16Grgain = (MI_U16)p0[1];
        sWBInfo->u16Gbgain = (MI_U16)p0[2];
        sWBInfo->u16Bgain = (MI_U16)p0[3];
        sWBInfo->u8WPInd = ((cam_awb_handle_t *)hAwb)->uRefWPInd;
        sWBInfo->bMultiLSDetected = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.bMultiLSDetected;
        sWBInfo->u8FirstLSInd = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uFisrtLSInd;
        sWBInfo->u8SecondLSInd = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uSecondLSInd;
        CamOsMemRelease(p0);
    }
    return MVar2;
}

int DrvAlgo_IF_AWB_SetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0xd4))(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_AWB_GetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0xd0))(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_AWB_GetCurCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0xd8))(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, short unsigned int uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, short unsigned int uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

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

int DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    memcpy(sHWStatis, pAwbHandle->AwbInputParameter->pAwbStatis, sizeof(MI_ISP_AWB_HW_STATISTICS_TYPE_t));

    return ret;
}

int DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis)
{
    MS_S32 ret = SUCCESS;
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        ret = 6;

    if (ret != SUCCESS)
        return ret;

    if (pCtStatis != NULL)
        ret = pAwbHandle->pAWB_GetCTStatistics(hAwb, &pCtStatis->u16Width, &pCtStatis->u16Height, pCtStatis->u16StatisX, pCtStatis->u16StatisY);
    else
    {
        CamOsPrintf("[%s] buffer is empty\n", __FUNCTION__);
        ret = 6;
    }

    return ret;
}

int DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    MI_U16 *pMVar1;
    u16 uVar2;
    u8 bVar3;
    int iVar4;
    u16 *puVar5;
    u16 *puVar6;
    MI_U16 *pMVar7;

    if (hAwb == (AwbHandle)0x0)
    {
        return 6;
    }
    *(u32 *)((int)hAwb + 0xb7c) = (u32)(sWBMultiLSAttr->bEnable != SS_FALSE);
    bVar3 = sWBMultiLSAttr->u8Sensitive;
    if (bVar3 == 0)
    {
        bVar3 = 1;
    }
    else if (9 < bVar3)
    {
        bVar3 = 10;
    }
    *(u8 *)((int)hAwb + 0xb80) = bVar3;
    pMVar7 = sWBMultiLSAttr->u16CcmForLow + 8;
    bVar3 = sWBMultiLSAttr->u8CaliStrength;
    puVar6 = (u16 *)((int)hAwb + 0xb92);
    pMVar1 = (MI_U16 *)&sWBMultiLSAttr->u8Sensitive;
    puVar5 = (u16 *)((int)hAwb + 0xb80);
    if (99 < bVar3)
    {
        bVar3 = 100;
    }
    *(u8 *)((int)hAwb + 0xb81) = bVar3;
    iVar4 = 0;
    do
    {
        pMVar7 = pMVar7 + 1;
        uVar2 = *pMVar7;
        iVar4 = iVar4 + 2;
        if (0x1ffe < uVar2)
        {
            uVar2 = 0x1fff;
        }
        puVar6 = puVar6 + 1;
        *puVar6 = uVar2;
        pMVar1 = pMVar1 + 1;
        uVar2 = *pMVar1;
        if (0x1ffe < uVar2)
        {
            uVar2 = 0x1fff;
        }
        puVar5 = puVar5 + 1;
        *puVar5 = uVar2;
    } while (iVar4 != 0x12);
    *(u32 *)((int)hAwb + 0xbac) = 1;
    return 0;
}

int DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    MI_U16 *pMVar1;
    MI_U16 *pMVar2;
    MI_U16 *pMVar3;
    int iVar4;
    MI_U16 *pMVar5;

    if (hAwb == (AwbHandle)0x0)
    {
        return 6;
    }
    if (sWBMultiLSAttr != NULL)
    {
        pMVar5 = (MI_U16 *)((int)hAwb + 0xb92);
        pMVar3 = sWBMultiLSAttr->u16CcmForLow + 8;
        pMVar1 = (MI_U16 *)((int)hAwb + 0xb80);
        pMVar2 = (MI_U16 *)&sWBMultiLSAttr->u8Sensitive;
        sWBMultiLSAttr->bEnable = *(MI_ISP_BOOL_e *)((int)hAwb + 0xb7c);
        *(MI_U8 *)pMVar2 = *(MI_U8 *)pMVar1;
        sWBMultiLSAttr->u8CaliStrength = *(MI_U8 *)((int)hAwb + 0xb81);
        iVar4 = 0;
        do
        {
            pMVar5 = pMVar5 + 1;
            iVar4 = iVar4 + 2;
            pMVar3 = pMVar3 + 1;
            *pMVar3 = *pMVar5;
            pMVar1 = pMVar1 + 1;
            pMVar2 = pMVar2 + 1;
            *pMVar2 = *pMVar1;
        } while (iVar4 != 0x12);
        return 0;
    }
    CamOsPrintf("[%s] WBMultiLSAttr is empty\n",__FUNCTION__);
    return 0xc;
}

int DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0x8c))(hAwb,sCTMwb);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())*(void **)((int)hAwb + 0x88))(hAwb,pCTMwb);
        return MVar1;
    }
    return 6;
}

int DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData)
{
    int iVar1;
    AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;

    if (hAwb == (AwbHandle)0x0)
    {
        iVar1 = 6;
    }
    else if (pData == NULL)
    {
        iVar1 = 0xc;
    }
    else
    {
        if (*(char *)pData == 3)
        {
            sAwbUnitCalib.u4HighCT = *(u32 *)((int)pData + 0x20);
            sAwbUnitCalib.u4LowCT = *(u32 *)((int)pData + 0x24);
            sAwbUnitCalib.u4CaliNum = (u32)*(u8 *)((int)pData + 0x1c);
            sAwbUnitCalib.sGolden.u2HighRg = *(u16 *)((int)pData + 0x38);
            sAwbUnitCalib.sGolden.u2HighBg = *(u16 *)((int)pData + 0x3a);
            sAwbUnitCalib.sGolden.u2LowRg = *(u16 *)((int)pData + 0x3c);
            sAwbUnitCalib.sGolden.u2LowBg = *(u16 *)((int)pData + 0x3e);
            sAwbUnitCalib.sModule.u2HighRg = *(u16 *)((int)pData + 0x40);
            sAwbUnitCalib.sModule.u2HighBg = *(u16 *)((int)pData + 0x42);
            sAwbUnitCalib.sModule.u2LowRg = *(u16 *)((int)pData + 0x44);
            sAwbUnitCalib.sModule.u2LowBg = *(u16 *)((int)pData + 0x46);
            iVar1 = ((int (*)())*(void **)((int)hAwb + 0xe4))(hAwb,&sAwbUnitCalib);
            *(u32 *)((int)pData + 0x20) = sAwbUnitCalib.u4HighCT;
            *(u32 *)((int)pData + 0x24) = sAwbUnitCalib.u4LowCT;
            *(char *)((int)pData + 0x1c) = (char)sAwbUnitCalib.u4CaliNum;
            *(u16 *)((int)pData + 0x38) = sAwbUnitCalib.sGolden.u2HighRg;
            *(u16 *)((int)pData + 0x3a) = sAwbUnitCalib.sGolden.u2HighBg;
            *(u16 *)((int)pData + 0x3c) = sAwbUnitCalib.sGolden.u2LowRg;
            *(u16 *)((int)pData + 0x3e) = sAwbUnitCalib.sGolden.u2LowBg;
            *(u16 *)((int)pData + 0x40) = sAwbUnitCalib.sModule.u2HighRg;
            *(u16 *)((int)pData + 0x42) = sAwbUnitCalib.sModule.u2HighBg;
            *(u16 *)((int)pData + 0x44) = sAwbUnitCalib.sModule.u2LowRg;
            *(u16 *)((int)pData + 0x46) = sAwbUnitCalib.sModule.u2LowBg;
        }
        else
        {
            if (*(char *)pData != 4)
            {
                CamOsPrintf("Wrong Awb unit calibratoin version!!\n");
                return 0xd;
            }
            sAwbUnitCalib.u4HighCT = *(u32 *)((int)pData + 0x20);
            sAwbUnitCalib.u4LowCT = *(u32 *)((int)pData + 0x24);
            sAwbUnitCalib.u4CaliNum = (u32)*(u8 *)((int)pData + 0x1c);
            sAwbUnitCalib.sGolden.u2HighRg = *(u16 *)((int)pData + 0x30);
            sAwbUnitCalib.sGolden.u2HighBg = *(u16 *)((int)pData + 0x32);
            sAwbUnitCalib.sGolden.u2LowRg = *(u16 *)((int)pData + 0x34);
            sAwbUnitCalib.sGolden.u2LowBg = *(u16 *)((int)pData + 0x36);
            sAwbUnitCalib.sModule.u2HighRg = *(u16 *)((int)pData + 0x38);
            sAwbUnitCalib.sModule.u2HighBg = *(u16 *)((int)pData + 0x3a);
            sAwbUnitCalib.sModule.u2LowRg = *(u16 *)((int)pData + 0x3c);
            sAwbUnitCalib.sModule.u2LowBg = *(u16 *)((int)pData + 0x3e);
            iVar1 = ((int (*)())*(void **)((int)hAwb + 0xe4))(hAwb,&sAwbUnitCalib);
            *(u32 *)((int)pData + 0x20) = sAwbUnitCalib.u4HighCT;
            *(u32 *)((int)pData + 0x24) = sAwbUnitCalib.u4LowCT;
            *(char *)((int)pData + 0x1c) = (char)sAwbUnitCalib.u4CaliNum;
            *(u16 *)((int)pData + 0x30) = sAwbUnitCalib.sGolden.u2HighRg;
            *(u16 *)((int)pData + 0x32) = sAwbUnitCalib.sGolden.u2HighBg;
            *(u16 *)((int)pData + 0x34) = sAwbUnitCalib.sGolden.u2LowRg;
            *(u16 *)((int)pData + 0x36) = sAwbUnitCalib.sGolden.u2LowBg;
            *(u16 *)((int)pData + 0x38) = sAwbUnitCalib.sModule.u2HighRg;
            *(u16 *)((int)pData + 0x3a) = sAwbUnitCalib.sModule.u2HighBg;
            *(u16 *)((int)pData + 0x3c) = sAwbUnitCalib.sModule.u2LowRg;
            *(u16 *)((int)pData + 0x3e) = sAwbUnitCalib.sModule.u2LowBg;
        }
        if (iVar1 == -1)
        {
            CamOsPrintf("Wrong Awb unit calibratoin data!!\n");
        }
    }
    return iVar1;
}

int DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData)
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

int DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData)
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

int DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData)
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

int DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pIqHandle == NULL)
        ret = 6;

    if (pHeader == NULL || ret != SUCCESS)
    {
        CamOsPrintf("[%s] Failure!! \n", __FUNCTION__);
        return 12;
    }

    ret = pIqHandle->pIQ_API_Cali_SDC_Apply(hIq, pData);

    return ret;
}

int DrvAlgo_IF_ApiSet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData)
{
    int iVar1;
    u8 *pbVar2;

    if (pIQHandle != (IqCfgHandle)0x0)
    {
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x200)
        {
            CamOsPrintf("[%s] nCtlID = %d \n",__FUNCTION__,nCtlID);
        }
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x201)
        {
            CamOsPrintf("[%s] nCtlID = %d \n",__FUNCTION__,nCtlID);
            CamOsPrintf("[%s] nSize = %d \n",__FUNCTION__,nSize);
            CamOsPrintf("[%s] (MS_U8*)pData[] = ",__FUNCTION__);
            for (pbVar2 = pData; pbVar2 != (u8 *)((int)pData + nSize); pbVar2 = pbVar2 + 1)
            {
                CamOsPrintf("%x, ",(u32)*pbVar2);
            }
        }
    }
    if (nCtlID == 0x102e)
    {
        if (nSize == 0x208)
        {
            iVar1 = DrvAlgo_IF_IQ_SetNRChroma_Adv(pIQHandle,pData);
            return iVar1;
        }
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102e);
        return 0xe;
    }
    if (nCtlID < 0x102f)
    {
        if (nCtlID == 0x1016)
        {
            if (nSize == 0x37c)
            {
                iVar1 = DrvAlgo_IF_IQ_SetWDR(pIQHandle,pData);
                return iVar1;
            }
            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1016);
            return 0xe;
        }
        if (nCtlID < 0x1017)
        {
            if (nCtlID == 0x100b)
            {
                if (nSize == 0x1c)
                {
                    iVar1 = DrvAlgo_IF_IQ_SetDefog(pIQHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100b);
                return 0xe;
            }
            if (nCtlID < 0x100c)
            {
                if (nCtlID == 0x1006)
                {
                    if (nSize == 0x4c)
                    {
                        iVar1 = DrvAlgo_IF_IQ_SetBrightness(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1006);
                    return 0xe;
                }
                if (nCtlID < 0x1007)
                {
                    if (nCtlID == 0x1003)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetFastMdoe(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1003);
                        return 0xe;
                    }
                    if (nCtlID < 0x1004)
                    {
                        if (nCtlID == 0x1001)
                        {
                            if (nSize == 0xc)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetVersionInfo(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1001);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1004)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetColorToGray(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1004);
                            return 0xe;
                        }
                        if (nCtlID == 0x1005)
                        {
                            if (nSize == 0x4c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetContrast(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1005);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x1008)
                    {
                        if (nSize == 0x6608)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetGammaLUT(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1008);
                        return 0xe;
                    }
                    if (nCtlID < 0x1008)
                    {
                        if (nSize == 0x4c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetLightness(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1007);
                        return 0xe;
                    }
                    if (nCtlID == 0x1009)
                    {
                        if (nSize == 0x4408)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetYUVGammaLUT(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1009);
                        return 0xe;
                    }
                    if (nCtlID == 0x100a)
                    {
                        if (nSize == 0x1a0)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetSaturation(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100a);
                        return 0xe;
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1010)
                {
                    if (nSize == 0x70)
                    {
                        iVar1 = DrvAlgo_IF_IQ_SetNRLuma(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1010);
                    return 0xe;
                }
                if (nCtlID < 0x1011)
                {
                    if (nCtlID == 0x100d)
                    {
                        if (nSize == 0x80)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetFalseColor(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100d);
                        return 0xe;
                    }
                    if (nCtlID < 0x100d)
                    {
                        if (nSize == 0x1e8)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetRGBmatrix(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100c);
                        return 0xe;
                    }
                    if (nCtlID == 0x100e)
                    {
                        if (nSize == 0x6f0)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetNR3D(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100e);
                        return 0xe;
                    }
                    if (nCtlID == 0x100f)
                    {
                        if (nSize == 0x24c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetNRDeSpike(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100f);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x1013)
                    {
                        if (nSize == 0x15c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetCrossTalk(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1013);
                        return 0xe;
                    }
                    if (nCtlID < 0x1014)
                    {
                        if (nCtlID == 0x1011)
                        {
                            if (nSize == 0x118)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetNRChroma(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1011);
                            return 0xe;
                        }
                        if (nCtlID == 0x1012)
                        {
                            if (nSize == 0x4f4)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetSharpness(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1012);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1014)
                        {
                            if (nSize == 0x90)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetOBC(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1014);
                            return 0xe;
                        }
                        if (nCtlID == 0x1015)
                        {
                            if (nSize == 0x90)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetOBC_P1(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1015);
                            return 0xe;
                        }
                    }
                }
            }
        }
        else
        {
            if (nCtlID == 0x1020)
            {
                CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1020);
                return 0;
            }
            if (nCtlID < 0x1021)
            {
                if (nCtlID == 0x101b)
                {
                    if (nSize == 400)
                    {
                        iVar1 = DrvAlgo_IF_IQ_SetPFC(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101b);
                    return 0xe;
                }
                if (nCtlID < 0x101c)
                {
                    if (nCtlID == 0x1018)
                    {
                        if (nSize == 0xcec)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetHSV(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1018);
                        return 0xe;
                    }
                    if (nCtlID < 0x1018)
                    {
                        if (nSize == 0x2f4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetDynamicDP(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1017);
                        return 0xe;
                    }
                    if (nCtlID == 0x1019)
                    {
                        if (nSize == 0x2f4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetRGBIR(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1019);
                        return 0xe;
                    }
                    if (nCtlID == 0x101a)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x101a);
                        return 0;
                    }
                }
                else
                {
                    if (nCtlID == 0x101d)
                    {
                        if (nSize == 0x1c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetCOLORTRANS(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101d);
                        return 0xe;
                    }
                    if (nCtlID < 0x101d)
                    {
                        if (nSize == 8)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetDEMOSAIC(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101c);
                        return 0xe;
                    }
                    if (nCtlID == 0x101e)
                    {
                        if (nSize == 0x3c0)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetHDR(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101e);
                        return 0xe;
                    }
                    if (nCtlID == 0x101f)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x101f);
                        return 0;
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1027)
                {
                    if (nSize == 0x18)
                    {
                        iVar1 = DrvAlgo_IF_IQ_SetR2Y(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1027);
                    return 0xe;
                }
                if (nCtlID < 0x1028)
                {
                    if (nCtlID == 0x1022)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetMode(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1022);
                        return 0xe;
                    }
                    if (nCtlID < 0x1022)
                    {
                        if (nSize == 0x24c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetLSC(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1021);
                        return 0xe;
                    }
                    if (nCtlID == 0x1025)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1025);
                        return 0;
                    }
                    if (nCtlID == 0x1026)
                    {
                        if (nSize == 0x70)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetWDRCurveAdv(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1026);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x102a)
                    {
                        if (nSize == 0x94)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetALSC_CTRL(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102a);
                        return 0xe;
                    }
                    if (nCtlID < 0x102b)
                    {
                        if (nCtlID == 0x1028)
                        {
                            if (nSize == 0x2090)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetALSC(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1028);
                            return 0xe;
                        }
                        if (nCtlID == 0x1029)
                        {
                            if (nSize == 0x94)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetLSC_CTRL(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1029);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x102b)
                        {
                            if (nSize == 0x48c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102b);
                            return 0xe;
                        }
                        if (nCtlID == 0x102d)
                        {
                            if (nSize == 0x59c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetNRLuma_Adv(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102d);
                            return 0xe;
                        }
                    }
                }
            }
        }
    }
    else
    {
        if (nCtlID == 0x140d)
        {
            if (nSize == 0xc04)
            {
                iVar1 = DrvAlgo_IF_AE_SetWinWgt(pAEHandle,pData);
                return iVar1;
            }
            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140d);
            return 0xe;
        }
        if (nCtlID < 0x140e)
        {
            if (nCtlID == 0x1038)
            {
                if (nSize == 0x108)
                {
                    iVar1 = DrvAlgo_IF_IQ_SetTEMP(pIQHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1038);
                return 0xe;
            }
            if (nCtlID < 0x1039)
            {
                if (nCtlID == 0x1033)
                {
                    if (nSize == 0x664c)
                    {
                        iVar1 = DrvAlgo_IF_IQ_SetDUMMY(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1033);
                    return 0xe;
                }
                if (nCtlID < 0x1034)
                {
                    if (nCtlID == 0x1030)
                    {
                        if (nSize == 0x18)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetHDR_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1030);
                        return 0xe;
                    }
                    if (nCtlID < 0x1030)
                    {
                        if (nSize == 0x20)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetPFC_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102f);
                        return 0xe;
                    }
                    if (nCtlID == 0x1031)
                    {
                        if (nSize == 0x30)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetSHP_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1031);
                        return 0xe;
                    }
                    if (nCtlID == 0x1032)
                    {
                        if (nSize == 0x1c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetNR_3D_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1032);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x1035)
                    {
                        if (nSize == 0x2208)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetWDRCurveFull(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1035);
                        return 0xe;
                    }
                    if (nCtlID < 0x1035)
                    {
                        if (nSize == 0x608)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetDUMMY_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1034);
                        return 0xe;
                    }
                    if (nCtlID == 0x1036)
                    {
                        if (nSize == 0x404)
                        {
                            iVar1 = DrvAlgo_IF_IQ_SetAdaptiveGamma(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1036);
                        return 0xe;
                    }
                    if (nCtlID == 0x1037)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1037);
                        return 0;
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1407)
                {
                    if (nSize == 0x84)
                    {
                        iVar1 = DrvAlgo_IF_AE_SetTarget(pAEHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1407);
                    return 0xe;
                }
                if (nCtlID < 0x1408)
                {
                    if (nCtlID == 0x1404)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetExpMode(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1404);
                        return 0xe;
                    }
                    if (nCtlID < 0x1405)
                    {
                        if (nCtlID == 0x1403)
                        {
                            if (nSize == 8)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetEVComp(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1403);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1405)
                        {
                            if (nSize == 0x10)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetManualExpo(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1405);
                            return 0xe;
                        }
                        if (nCtlID == 0x1406)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetState(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1406);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x140a)
                    {
                        if (nSize == 0x104)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetPlainExpTbl(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140a);
                        return 0xe;
                    }
                    if (nCtlID < 0x140b)
                    {
                        if (nCtlID == 0x1408)
                        {
                            if (nSize == 0x28)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetConverge(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1408);
                            return 0xe;
                        }
                        if (nCtlID == 0x1409)
                        {
                            if (nSize == 0x20)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetExposureLimit(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1409);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x140b)
                        {
                            if (nSize == 0x104)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetPlainShortExpTbl(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140b);
                            return 0xe;
                        }
                        if (nCtlID == 0x140c)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetWinWgtType(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140c);
                            return 0xe;
                        }
                    }
                }
            }
        }
        else
        {
            if (nCtlID == 0x1803)
            {
                if (nSize == 0x34)
                {
                    iVar1 = DrvAlgo_IF_AWB_SetAttrEx(pAWBHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1803);
                return 0xe;
            }
            if (nCtlID < 0x1804)
            {
                if (nCtlID == 0x1412)
                {
                    if (nSize == 0x10)
                    {
                        iVar1 = DrvAlgo_IF_AE_SetManualExpoShort(pAEHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1412);
                    return 0xe;
                }
                if (nCtlID < 0x1413)
                {
                    if (nCtlID == 0x140f)
                    {
                        if (nSize == 0x128)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetStrategy(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140f);
                        return 0xe;
                    }
                    if (nCtlID < 0x140f)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetFlicker(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140e);
                        return 0xe;
                    }
                    if (nCtlID == 0x1410)
                    {
                        if (nSize == 8)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetRGBIRAE(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1410);
                        return 0xe;
                    }
                    if (nCtlID == 0x1411)
                    {
                        if (nSize == 0x84)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetAEHDR(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1411);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x1415)
                    {
                        if (nSize == 8)
                        {
                            iVar1 = DrvAlgo_IF_AE_SetStabilizer(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1415);
                        return 0xe;
                    }
                    if (nCtlID < 0x1416)
                    {
                        if (nCtlID == 0x1413)
                        {
                            if (nSize == 0x10)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetFlickerEX(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1413);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1416)
                        {
                            if (nSize == 0x294)
                            {
                                iVar1 = DrvAlgo_IF_AE_SetStrategyEX(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1416);
                            return 0xe;
                        }
                        if (nCtlID == 0x1802)
                        {
                            if (nSize == 0x5b8)
                            {
                                iVar1 = DrvAlgo_IF_AWB_SetAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1802);
                            return 0xe;
                        }
                    }
                }
            }
            else
            {
                if (nCtlID == 0x2414)
                {
                    iVar1 = DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle,pData);
                    return iVar1;
                }
                if (nCtlID < 0x2415)
                {
                    if (nCtlID == 0x1806)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_AWB_SetCTMwb(pAWBHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1806);
                        return 0xe;
                    }
                    if (nCtlID < 0x1807)
                    {
                        if (nCtlID == 0x1804)
                        {
                            if (nSize == 0x2c)
                            {
                                iVar1 = DrvAlgo_IF_AWB_SetMultiLSAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1804);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x240f)
                        {
                            iVar1 = DrvAlgo_IF_CALIv30_AWB_CaliApply(pAWBHandle,pData);
                            return iVar1;
                        }
                        if (nCtlID == 0x2410)
                        {
                            iVar1 = DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle,pData);
                            return iVar1;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x2417)
                    {
                        iVar1 = DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle,pData);
                        return iVar1;
                    }
                    if (nCtlID < 0x2418)
                    {
                        if (nCtlID == 0x2415)
                        {
                            iVar1 = DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle,pData);
                            return iVar1;
                        }
                        if (nCtlID == 0x2416)
                        {
                            CamOsPrintf("[%s] - [ERROR] FPN_CaliApply API not support.\n",__FUNCTION__);
                            return 5;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x2803)
                        {
                            if (nSize == 8)
                            {
                                iVar1 = DrvAlgo_IF_IQ_SetAPIBypassMode(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2803);
                            return 0xe;
                        }
                        if (nCtlID == 0x2c03)
                        {
                            if (nSize == 0x54)
                            {
                                iVar1 = DrvAlgo_IF_AWB_SetCTCaliAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2c03);
                            return 0xe;
                        }
                    }
                }
            }
        }
    }
    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n",nCtlID);
    return 0xf;
}

int DrvAlgo_IF_ApiGet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData)
{
    int iVar1;
    u8 *pbVar2;

    if (pIQHandle != (IqCfgHandle)0x0)
    {
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x200)
        {
            CamOsPrintf("[%s] nCtlID = %d \n",__FUNCTION__,nCtlID);
        }
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x201)
        {
            CamOsPrintf("[%s] nCtlID = %d \n",__FUNCTION__,nCtlID);
            CamOsPrintf("[%s] nSize = %d \n",__FUNCTION__,nSize);
            CamOsPrintf("[%s] (MS_U8*)pData[] = ",__FUNCTION__);
            for (pbVar2 = pData; pbVar2 != (u8 *)((int)pData + nSize); pbVar2 = pbVar2 + 1)
            {
                CamOsPrintf("%x, ",(u32)*pbVar2);
            }
        }
    }
    if (nCtlID == 0x102e)
    {
        if (nSize == 0x208)
        {
            iVar1 = DrvAlgo_IF_IQ_GetNRChroma_Adv(pIQHandle,pData);
            return iVar1;
        }
        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102e);
        return 0xe;
    }
    if (nCtlID < 0x102f)
    {
        if (nCtlID == 0x1017)
        {
            if (nSize == 0x2f4)
            {
                iVar1 = DrvAlgo_IF_IQ_GetDynamicDP(pIQHandle,pData);
                return iVar1;
            }
            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1017);
            return 0xe;
        }
        if (nCtlID < 0x1018)
        {
            if (nCtlID == 0x100b)
            {
                if (nSize == 0x1c)
                {
                    iVar1 = DrvAlgo_IF_IQ_GetDefog(pIQHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100b);
                return 0xe;
            }
            if (nCtlID < 0x100c)
            {
                if (nCtlID == 0x1005)
                {
                    if (nSize == 0x4c)
                    {
                        iVar1 = DrvAlgo_IF_IQ_GetContrast(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1005);
                    return 0xe;
                }
                if (nCtlID < 0x1006)
                {
                    if (nCtlID == 0x1002)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetParaInitStatus(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1002);
                        return 0xe;
                    }
                    if (nCtlID < 0x1003)
                    {
                        if (nCtlID == 0x1001)
                        {
                            if (nSize == 0xc)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetVersionInfo(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1001);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1003)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetFastMdoe(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1003);
                            return 0xe;
                        }
                        if (nCtlID == 0x1004)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetColorToGray(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1004);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x1008)
                    {
                        if (nSize == 0x6608)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetGammaLUT(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1008);
                        return 0xe;
                    }
                    if (nCtlID < 0x1009)
                    {
                        if (nCtlID == 0x1006)
                        {
                            if (nSize == 0x4c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetBrightness(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1006);
                            return 0xe;
                        }
                        if (nCtlID == 0x1007)
                        {
                            if (nSize == 0x4c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetLightness(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1007);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1009)
                        {
                            if (nSize == 0x4408)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetYUVGammaLUT(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1009);
                            return 0xe;
                        }
                        if (nCtlID == 0x100a)
                        {
                            if (nSize == 0x1a0)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetSaturation(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100a);
                            return 0xe;
                        }
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1011)
                {
                    if (nSize == 0x118)
                    {
                        iVar1 = DrvAlgo_IF_IQ_GetNRChroma(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1011);
                    return 0xe;
                }
                if (nCtlID < 0x1012)
                {
                    if (nCtlID == 0x100e)
                    {
                        if (nSize == 0x6f0)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetNR3D(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100e);
                        return 0xe;
                    }
                    if (nCtlID < 0x100f)
                    {
                        if (nCtlID == 0x100c)
                        {
                            if (nSize == 0x1e8)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetRGBmatrix(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100c);
                            return 0xe;
                        }
                        if (nCtlID == 0x100d)
                        {
                            if (nSize == 0x80)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetFalseColor(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100d);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x100f)
                        {
                            if (nSize == 0x24c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetNRDeSpike(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x100f);
                            return 0xe;
                        }
                        if (nCtlID == 0x1010)
                        {
                            if (nSize == 0x70)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetNRLuma(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1010);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x1014)
                    {
                        if (nSize == 0x90)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetOBC(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1014);
                        return 0xe;
                    }
                    if (nCtlID < 0x1015)
                    {
                        if (nCtlID == 0x1012)
                        {
                            if (nSize == 0x4f4)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetSharpness(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1012);
                            return 0xe;
                        }
                        if (nCtlID == 0x1013)
                        {
                            if (nSize == 0x15c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetCrossTalk(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1013);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1015)
                        {
                            if (nSize == 0x90)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetOBC_P1(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1015);
                            return 0xe;
                        }
                        if (nCtlID == 0x1016)
                        {
                            if (nSize == 0x37c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetWDR(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1016);
                            return 0xe;
                        }
                    }
                }
            }
        }
        else
        {
            if (nCtlID == 0x1022)
            {
                if (nSize == 4)
                {
                    iVar1 = DrvAlgo_IF_IQ_GetMode(pIQHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1022);
                return 0xe;
            }
            if (nCtlID < 0x1023)
            {
                if (nCtlID == 0x101c)
                {
                    if (nSize == 8)
                    {
                        iVar1 = DrvAlgo_IF_IQ_GetDEMOSAIC(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101c);
                    return 0xe;
                }
                if (nCtlID < 0x101d)
                {
                    if (nCtlID == 0x1019)
                    {
                        if (nSize == 0x2f4)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetRGBIR(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1019);
                        return 0xe;
                    }
                    if (nCtlID < 0x1019)
                    {
                        if (nSize == 0xcec)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetHSV(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1018);
                        return 0xe;
                    }
                    if (nCtlID == 0x101a)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x101a);
                        return 0;
                    }
                    if (nCtlID == 0x101b)
                    {
                        if (nSize == 400)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetPFC(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101b);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x101f)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x101f);
                        return 0;
                    }
                    if (nCtlID < 0x1020)
                    {
                        if (nCtlID == 0x101d)
                        {
                            if (nSize == 0x1c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetCOLORTRANS(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101d);
                            return 0xe;
                        }
                        if (nCtlID == 0x101e)
                        {
                            if (nSize == 0x3c0)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetHDR(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x101e);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1020)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1020);
                            return 0;
                        }
                        if (nCtlID == 0x1021)
                        {
                            if (nSize == 0x24c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetLSC(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1021);
                            return 0xe;
                        }
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1028)
                {
                    if (nSize == 0x2090)
                    {
                        iVar1 = DrvAlgo_IF_IQ_GetALSC(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1028);
                    return 0xe;
                }
                if (nCtlID < 0x1029)
                {
                    if (nCtlID == 0x1025)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1025);
                        return 0;
                    }
                    if (nCtlID < 0x1026)
                    {
                        if (nCtlID == 0x1023)
                        {
                            if (nSize == 0x600)
                            {
                                return 5;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1023);
                            return 0xe;
                        }
                        if (nCtlID == 0x1024)
                        {
                            if (nSize == 8)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetOBCCALIB(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1024);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1026)
                        {
                            if (nSize == 0x70)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetWDRCurveAdv(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1026);
                            return 0xe;
                        }
                        if (nCtlID == 0x1027)
                        {
                            if (nSize == 0x18)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetR2Y(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1027);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x102b)
                    {
                        if (nSize == 0x48c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102b);
                        return 0xe;
                    }
                    if (nCtlID < 0x102c)
                    {
                        if (nCtlID == 0x1029)
                        {
                            if (nSize == 0x94)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetLSC_CTRL(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1029);
                            return 0xe;
                        }
                        if (nCtlID == 0x102a)
                        {
                            if (nSize == 0x94)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetALSC_CTRL(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102a);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x102c)
                        {
                            if (nSize == 0x1a)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetCCMInfo(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102c);
                            return 0xe;
                        }
                        if (nCtlID == 0x102d)
                        {
                            if (nSize == 0x59c)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetNRLuma_Adv(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102d);
                            return 0xe;
                        }
                    }
                }
            }
        }
    }
    else
    {
        if (nCtlID == 0x140c)
        {
            if (nSize == 4)
            {
                iVar1 = DrvAlgo_IF_AE_GetWinWgtType(pAEHandle,pData);
                return iVar1;
            }
            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140c);
            return 0xe;
        }
        if (nCtlID < 0x140d)
        {
            if (nCtlID == 0x1039)
            {
                if (nSize == 1)
                {
                    iVar1 = DrvAlgo_IF_IQ_GetTEMP_INFO(pIQHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1039);
                return 0xe;
            }
            if (nCtlID < 0x103a)
            {
                if (nCtlID == 0x1033)
                {
                    if (nSize == 0x664c)
                    {
                        iVar1 = DrvAlgo_IF_IQ_GetDUMMY(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1033);
                    return 0xe;
                }
                if (nCtlID < 0x1034)
                {
                    if (nCtlID == 0x1030)
                    {
                        if (nSize == 0x18)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetHDR_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1030);
                        return 0xe;
                    }
                    if (nCtlID < 0x1030)
                    {
                        if (nSize == 0x20)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetPFC_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x102f);
                        return 0xe;
                    }
                    if (nCtlID == 0x1031)
                    {
                        if (nSize == 0x30)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetSHP_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1031);
                        return 0xe;
                    }
                    if (nCtlID == 0x1032)
                    {
                        if (nSize == 0x1c)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetNR_3D_EX(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1032);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x1036)
                    {
                        if (nSize == 0x404)
                        {
                            iVar1 = DrvAlgo_IF_IQ_GetAdaptiveGamma(pIQHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1036);
                        return 0xe;
                    }
                    if (nCtlID < 0x1037)
                    {
                        if (nCtlID == 0x1034)
                        {
                            if (nSize == 0x608)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetDUMMY_EX(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1034);
                            return 0xe;
                        }
                        if (nCtlID == 0x1035)
                        {
                            if (nSize == 0x2208)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetWDRCurveFull(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1035);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1037)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n",0x1037);
                            return 0;
                        }
                        if (nCtlID == 0x1038)
                        {
                            if (nSize == 0x108)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetTEMP(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1038);
                            return 0xe;
                        }
                    }
                }
            }
            else
            {
                if (nCtlID == 0x1406)
                {
                    if (nSize == 4)
                    {
                        iVar1 = DrvAlgo_IF_AE_GetState(pAEHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1406);
                    return 0xe;
                }
                if (nCtlID < 0x1407)
                {
                    if (nCtlID == 0x1403)
                    {
                        if (nSize == 8)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetEVComp(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1403);
                        return 0xe;
                    }
                    if (nCtlID < 0x1404)
                    {
                        if (nCtlID == 0x1401)
                        {
                            if (nSize == 0x208)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetHistWghtY(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1401);
                            return 0xe;
                        }
                        if (nCtlID == 0x1402)
                        {
                            if (nSize == 0x23c)
                            {
                                iVar1 = DrvAlgo_IF_AE_QueryExposureInfo(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1402);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1404)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetExpMode(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1404);
                            return 0xe;
                        }
                        if (nCtlID == 0x1405)
                        {
                            if (nSize == 0x10)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetManualExpo(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1405);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x1409)
                    {
                        if (nSize == 0x20)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetExposureLimit(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1409);
                        return 0xe;
                    }
                    if (nCtlID < 0x140a)
                    {
                        if (nCtlID == 0x1407)
                        {
                            if (nSize == 0x84)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetTarget(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1407);
                            return 0xe;
                        }
                        if (nCtlID == 0x1408)
                        {
                            if (nSize == 0x28)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetConverge(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1408);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x140a)
                        {
                            if (nSize == 0x104)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetPlainExpTbl(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140a);
                            return 0xe;
                        }
                        if (nCtlID == 0x140b)
                        {
                            if (nSize == 0x104)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetPlainShortExpTbl(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140b);
                            return 0xe;
                        }
                    }
                }
            }
        }
        else
        {
            if (nCtlID == 0x1417)
            {
                if (nSize == 0xe)
                {
                    iVar1 = DrvAlgo_IF_AE_GetStrategyEXInfo(pAEHandle,pData);
                    return iVar1;
                }
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1417);
                return 0xe;
            }
            if (nCtlID < 0x1418)
            {
                if (nCtlID == 0x1411)
                {
                    if (nSize == 0x84)
                    {
                        iVar1 = DrvAlgo_IF_AE_GetAEHDR(pAEHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1411);
                    return 0xe;
                }
                if (nCtlID < 0x1412)
                {
                    if (nCtlID == 0x140e)
                    {
                        if (nSize == 4)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetFlicker(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140e);
                        return 0xe;
                    }
                    if (nCtlID < 0x140e)
                    {
                        if (nSize == 0xc04)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetWinWgt(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140d);
                        return 0xe;
                    }
                    if (nCtlID == 0x140f)
                    {
                        if (nSize == 0x128)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetStrategy(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x140f);
                        return 0xe;
                    }
                    if (nCtlID == 0x1410)
                    {
                        if (nSize == 8)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetRGBIRAE(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1410);
                        return 0xe;
                    }
                }
                else
                {
                    if (nCtlID == 0x1414)
                    {
                        if (nSize == 0xc)
                        {
                            iVar1 = DrvAlgo_IF_AE_GetFlickerInfo(pAEHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1414);
                        return 0xe;
                    }
                    if (nCtlID < 0x1415)
                    {
                        if (nCtlID == 0x1412)
                        {
                            if (nSize == 0x10)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetManualExpoShort(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1412);
                            return 0xe;
                        }
                        if (nCtlID == 0x1413)
                        {
                            if (nSize == 0x10)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetFlickerEX(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1413);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1415)
                        {
                            if (nSize == 8)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetStabilizer(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1415);
                            return 0xe;
                        }
                        if (nCtlID == 0x1416)
                        {
                            if (nSize == 0x294)
                            {
                                iVar1 = DrvAlgo_IF_AE_GetStrategyEX(pAEHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1416);
                            return 0xe;
                        }
                    }
                }
            }
            else
            {
                if (nCtlID == 0x2802)
                {
                    if (nSize == 4)
                    {
                        iVar1 = DrvAlgo_IF_IQ_Getind(pIQHandle,pData);
                        return iVar1;
                    }
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2802);
                    return 0xe;
                }
                if (nCtlID < 0x2803)
                {
                    if (nCtlID == 0x1803)
                    {
                        if (nSize == 0x34)
                        {
                            iVar1 = DrvAlgo_IF_AWB_GetAttrEx(pAWBHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1803);
                        return 0xe;
                    }
                    if (nCtlID < 0x1804)
                    {
                        if (nCtlID == 0x1801)
                        {
                            if (nSize == 0x18)
                            {
                                iVar1 = DrvAlgo_IF_AWB_QueryInfo(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1801);
                            return 0xe;
                        }
                        if (nCtlID == 0x1802)
                        {
                            if (nSize == 0x5b8)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1802);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x1804)
                        {
                            if (nSize == 0x2c)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetMultiLSAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1804);
                            return 0xe;
                        }
                        if (nCtlID == 0x1806)
                        {
                            if (nSize == 4)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetCTMwb(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x1806);
                            return 0xe;
                        }
                    }
                }
                else
                {
                    if (nCtlID == 0x2c04)
                    {
                        if (nSize == 0x5a04)
                        {
                            iVar1 = DrvAlgo_IF_AWB_GetCTStats(pAWBHandle,pData);
                            return iVar1;
                        }
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2c04);
                        return 0xe;
                    }
                    if (nCtlID < 0x2c05)
                    {
                        if (nCtlID == 0x2803)
                        {
                            if (nSize == 8)
                            {
                                iVar1 = DrvAlgo_IF_IQ_GetAPIBypassMode(pIQHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2803);
                            return 0xe;
                        }
                        if (nCtlID == 0x2c03)
                        {
                            if (nSize == 0x54)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetCTCaliAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2c03);
                            return 0xe;
                        }
                    }
                    else
                    {
                        if (nCtlID == 0x2c05)
                        {
                            if (nSize == 0x8700)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetHWStats(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2c05);
                            return 0xe;
                        }
                        if (nCtlID == 0x2c06)
                        {
                            if (nSize == 0x50)
                            {
                                iVar1 = DrvAlgo_IF_AWB_GetCurCTCaliAttr(pAWBHandle,pData);
                                return iVar1;
                            }
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n",0x2c06);
                            return 0xe;
                        }
                    }
                }
            }
        }
    }
    CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n",nCtlID);
    return 0xf;
}

