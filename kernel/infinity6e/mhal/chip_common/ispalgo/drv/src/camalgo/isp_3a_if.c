#include "../../common/ispalgo_types.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_struct.h"
#include "../../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr2.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr3.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr4.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr5.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_alsc.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bnr.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bpfc.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ci.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ct_spk.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_decomp.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_dpc.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_hdr.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_log.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_lsc.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_rgbir.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_shp.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_sta.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee0.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee1.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee2.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yuv.h"
#include "../../../../isp/hal/infinity6e/pub/infinity6e_reg_isp0.h"
#include "../../../../isp/hal/infinity6e/pub/hal_isp.h"
#include "../../../../isp/hal/infinity6e/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "../../../hal/infinity6e/inc/camalgo/calibration_api.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../inc/camalgo/drv_cam_autofocus.h"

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
MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem);
MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType);
MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_OBC4Ch_TYPE_t *sOBC);
MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo);
MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR3D_P1(IqCfgHandle hIq, MI_ISP_IQ_NR3D_P1_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDRCurveAdv(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveAdv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FPN_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData);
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
MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
MS_S32 DrvAlgo_IF_AE_GetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState);
MS_S32 DrvAlgo_IF_AE_SetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_GetTarget(AeHandle hAe, MI_ISP_AE_INTP_LUT_TYPE_t *sAETarget);
MS_S32 DrvAlgo_IF_AE_SetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_GetConverge(AeHandle hAe, MI_ISP_AE_CONV_CONDITON_TYPE_t *sConvConditoin);
MS_S32 DrvAlgo_IF_AE_SetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit);
MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_GetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl);
MS_S32 DrvAlgo_IF_AE_SetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_GetWinWgtType(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *eSetAeWinWgtType);
MS_S32 DrvAlgo_IF_AE_SetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
MS_S32 DrvAlgo_IF_AE_GetWinWgt(AeHandle hAe, MI_ISP_AE_WIN_WEIGHT_TYPE_t *sAeWinWgt);
MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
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
MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr);
MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx);
MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo);
MS_S32 DrvAlgo_IF_AWB_SetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr);
MS_S32 DrvAlgo_IF_AWB_GetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr);
MS_S32 DrvAlgo_IF_AWB_GetCurCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sCtAttr);
MS_S32 DrvAlgo_IF_AWB_SetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
MS_S32 DrvAlgo_IF_AWB_GetCTWeight(AwbHandle hAwb, MS_U16 uLvIndex, CT_WEIGHT_PARAM_t *sCtWeight);
MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis);
MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis);
MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr);
MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb);
MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb);
MS_S32 DrvAlgo_IF_AWB_SetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer);
MS_S32 DrvAlgo_IF_AWB_GetStabilizer(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_PARAM_t *sStabilizer);
MS_S32 DrvAlgo_IF_AWB_GetStabilizerInfo(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_INFO_t *sStbInfo);
MS_S32 DrvAlgo_IF_AWB_SetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecialCase);
MS_S32 DrvAlgo_IF_AWB_GetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecialCase);
MS_S32 DrvAlgo_IF_AWB_QuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sInfo);
MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData);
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
        ret = 6;
    if (ret != SUCCESS)
        return ret;
    return pIqHandle->pIQ_SetFastMode(hIq, &bFastMdoe);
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

MS_S32 DrvAlgo_IF_IQ_SetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

MS_S32 DrvAlgo_IF_IQ_GetEnSysMcnrMemory(IqCfgHandle hIq, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *sSysMcnrMem)
{
    return 5;
}

MS_S32 DrvAlgo_IF_IQ_GetLinearityLUT(IqCfgHandle hIq, MI_ISP_IQ_GAMMA_LUT_TYPE_t *GamaLutType)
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

MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CCM_INFO_TYPE_t *sCCMInfo)
{
    MS_S32 ret = SUCCESS;
    MS_U8 i;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
        return 6;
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

MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DEMOSAIC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_COLORTOGRAY_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LIGHTNESS_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_CONTRAST_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BRIGHTNESS_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RGBGAMMA_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YUVGAMMA_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SATURATION_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DEFOG_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RGBMATRIX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FALSECOLOR_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_NR3D_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NRDESPIKE_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRLuma(IqCfgHandle hIq, MI_ISP_IQ_NRLUMA_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRChroma(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CROSSTALK_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_OBC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WDR_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WDRCurveFull_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HSV_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RGBIR_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PFC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_COLORTRANS_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HDR_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EFFECT_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LSC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LSC_CTRL_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_ALSC_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_ALSC_CTRL_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2Y_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRLuma_Adv_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Adv_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NRChroma_Pre_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PFC_EX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HDR_EX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SHARPNESS_EX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_NR3D_EX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DUMMY_EX_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TEMP_TYPE_t *pData)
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

MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TEMP_INFO_TYPE_t *pData)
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

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetManualExpo(hAe, (MS_U16 *)&sManualExp->u32FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);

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

    if (pAeHandle == NULL)
    {
        return 6;
    }

    ret = pAeHandle->pAE_GetManualExpoShort(hAe, (MS_U16 *)&sManualExp->u32FNx10, &sManualExp->u32SensorGain, &sManualExp->u32ISPGain, &sManualExp->u32US);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetState(AeHandle hAe, MI_ISP_SM_STATE_TYPE_e *eState)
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
    u32 uVar2;
    u32 uVar3;
    MI_U32 MVar4;

    if (hAe == (AeHandle)0x0)
        return 6;
    uVar2 = sExpLimit->u32MinShutterUS;
    uVar3 = sExpLimit->u32MaxShutterUS;
    if (uVar2 == 0)
        uVar2 = 1;
    if (*(u32 *)((int)hAe + 0xa74) <= uVar2)
        uVar2 = *(u32 *)((int)hAe + 0xa74);
    sExpLimit->u32MinShutterUS = uVar2;
    if (uVar3 == 0)
        uVar3 = 1;
    if (*(u32 *)((int)hAe + 0xa74) <= uVar3)
        uVar3 = *(u32 *)((int)hAe + 0xa74);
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
    ((int (*)())*(void **)((int)hAe + 0xdc))(hAe,sExpLimit->u32MinShutterUS,sExpLimit->u32MaxShutterUS);
    ((int (*)())*(void **)((int)hAe + 0xe4))(hAe,(short)sExpLimit->u32MinFNx10,(short)sExpLimit->u32MaxFNx10);
    ((int (*)())*(void **)((int)hAe + 0xf4))(hAe,sExpLimit->u32MinISPGain,sExpLimit->u32MinSensorGain);
    return ((int (*)())*(void **)((int)hAe + 0xec))(hAe,sExpLimit->u32MaxISPGain,sExpLimit->u32MaxSensorGain) ;
}

MS_S32 DrvAlgo_IF_AE_GetExposureLimit(AeHandle hAe, MI_ISP_AE_EXPO_LIMIT_TYPE_t *sExpLimit)
{
    MS_S32 ret = SUCCESS;
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;

    if (pAeHandle == NULL)
    {
        return 6;
    }

    pAeHandle->pAE_GetMinMaxShutterUS(hAe, &sExpLimit->u32MinShutterUS, &sExpLimit->u32MaxShutterUS);
    pAeHandle->pAE_GetMinMaxAperture(hAe, (MS_U16 *)&sExpLimit->u32MinFNx10, (MS_U16 *)&sExpLimit->u32MaxFNx10);
    pAeHandle->pAE_GetMinGains(hAe, &sExpLimit->u32MinISPGain, &sExpLimit->u32MinSensorGain);
    ret = pAeHandle->pAE_GetMaxGains(hAe, &sExpLimit->u32MaxISPGain, &sExpLimit->u32MaxSensorGain);

    return ret;
}

MS_S32 DrvAlgo_IF_AE_SetPlainExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    AE_EXPO_TBL strTBL;

    if (hAe == (AeHandle)0x0)
        return 6;

    memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
    strTBL.u2NumPoints = sExpTbl->u32NumPoints;
    return pAeHandle->pAE_SetPlainExpTbl(pAeHandle, &strTBL);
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

MS_S32 DrvAlgo_IF_AE_SetPlainShortExpTbl(AeHandle hAe, MI_ISP_AE_EXPO_TABLE_TYPE_t *sExpTbl)
{
    cam_ae_handle_t *pAeHandle = (cam_ae_handle_t *)hAe;
    AE_EXPO_TBL strTBL;

    if (hAe == (AeHandle)0x0)
        return 6;

    memcpy(strTBL.ExpoTbl, sExpTbl->stExpoTbl, sizeof(strTBL.ExpoTbl));
    strTBL.u2NumPoints = sExpTbl->u32NumPoints;
    return pAeHandle->pAE_SetPlainShortExpTbl(pAeHandle, &strTBL);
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

MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker)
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

MS_S32 DrvAlgo_IF_AWB_SetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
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
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetApiState)(hAwb,sWBAttr->eState);
    pCVar9 = (sWBAttr->stAutoParaAPI).stLvWeight;
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetApiMode)(hAwb,sWBAttr->eOpType);
    uVar10 = 0;
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetConvergeSpeed)(hAwb,(sWBAttr->stAutoParaAPI).u8Speed);
    *p0 = *(u32 *)&sWBAttr->stManualParaAPI;
    p0[1] = *(u32 *)&(sWBAttr->stManualParaAPI).u16Gbgain;
    iVar3 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetMwbAttr) (hAwb,p0,&sWBAttr->stManualParaAPI,((cam_awb_handle_t *)hAwb)->pAWB_SetMwbAttr,hAwb,sWBAttr);
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetAwbAdvMode)(hAwb,(short)(sWBAttr->stAutoParaAPI).eAdvType);
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetConvergeThd) (hAwb,(sWBAttr->stAutoParaAPI).u8ConvInThd,(sWBAttr->stAutoParaAPI).u8ConvOutThd);
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetGainStrength) (hAwb,(sWBAttr->stAutoParaAPI).u8RGStrength,(sWBAttr->stAutoParaAPI).u8BGStrength);
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetAwbAlgMode)(hAwb,(sWBAttr->stAutoParaAPI).eAlgType);
    *(u16 *)((char *)&uVar1 + 0) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxRgain;
    *(u16 *)((char *)&uVar1 + 2) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MinRgain;
    *(u16 *)((char *)&uVar2 + 0) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxBgain;
    *(u16 *)((char *)&uVar2 + 2) = (sWBAttr->stAutoParaAPI).stCTLimit.u16MinBgain;
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetCtLimit)(hAwb,uVar1,uVar2);
    do
    {
        uVar11 = uVar10 & 0xffff;
        uVar10 = uVar10 + 1;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetLvColorTempWeight)(hAwb,uVar11,pCVar9);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetPreferRRatio)(hAwb,uVar11,(CT_RATIO_PARAM_t *)(pCVar9 + 0x12));
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetPreferBRatio)(hAwb,uVar11,(CT_RATIO_PARAM_t *)(pCVar9 + 0x24));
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
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetWpWeight)(hAwb,pMVar6);
    ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetWeightWin)(hAwb,(sWBAttr->stAutoParaAPI).u32WeightWin);
    CamOsMemRelease(p0);
    ((cam_awb_handle_t *)hAwb)->bForceUpdate = 1;
    return (iVar3 == 0) ? 0 : 7;
}

MS_S32 DrvAlgo_IF_AWB_GetAttr(AwbHandle hAwb, MI_ISP_AWB_ATTR_TYPE_t *sWBAttr)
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
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetApiState)(hAwb,&local_30);
        pCVar4 = (sWBAttr->stAutoParaAPI).stLvWeight;
        sWBAttr->eState = local_30;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetApiMode)(hAwb,&local_2c);
        sWBAttr->eOpType = local_2c;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetConvergeSpeed)(hAwb,&sWBAttr->stAutoParaAPI);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetMwbAttr)(hAwb,p0);
        uVar2 = *p0;
        (sWBAttr->stManualParaAPI).u16Rgain = (short)uVar2;
        (sWBAttr->stManualParaAPI).u16Grgain = (short)(uVar2 >> 0x10);
        uVar2 = p0[1];
        (sWBAttr->stManualParaAPI).u16Gbgain = (short)uVar2;
        (sWBAttr->stManualParaAPI).u16Bgain = (short)(uVar2 >> 0x10);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetAwbAdvMode)(hAwb,&local_34);
        (sWBAttr->stAutoParaAPI).eAdvType = local_34;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetConvergeThd) (hAwb,&(sWBAttr->stAutoParaAPI).u8ConvInThd,&(sWBAttr->stAutoParaAPI).u8ConvOutThd);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetGainStrength) (hAwb,&(sWBAttr->stAutoParaAPI).u8RGStrength,&(sWBAttr->stAutoParaAPI).u8BGStrength);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetAwbAlgMode)(hAwb,&local_32);
        (sWBAttr->stAutoParaAPI).eAlgType = local_32;
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetCtLimit)(hAwb,&sCTLimit);
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxRgain = sCTLimit.u2MaxRgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MinRgain = sCTLimit.u2MinRgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MaxBgain = sCTLimit.u2MaxBgain;
        (sWBAttr->stAutoParaAPI).stCTLimit.u16MinBgain = sCTLimit.u2MinBgain;
        do
        {
            uVar5 = uVar3 & 0xffff;
            uVar3 = uVar3 + 1;
            ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetLvColorTempWeight)(hAwb,uVar5,pCVar4);
            ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetPreferRRatio)(hAwb,uVar5,(CT_RATIO_PARAM_t *)(pCVar4 + 0x12));
            ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetPreferBRatio)(hAwb,uVar5,(CT_RATIO_PARAM_t *)(pCVar4 + 0x24));
            pCVar4 = pCVar4 + 1;
        } while (uVar3 != 0x12);
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetWpWeight)(hAwb,(sWBAttr->stAutoParaAPI).u16WpWeight);
        ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetWeightWin)(hAwb,(sWBAttr->stAutoParaAPI).u32WeightWin);
        CamOsMemRelease(p0);
        return MVar1;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_SetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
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
    MVar2 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetUserExtraArea) (hAwb,*p0,p0[1],p0[2],p0[3],p0[4],p0[5],p0[6],p0[7],p0[8],p0[9],p0[10],p0[0xb] ,p0[0xc]);
    CamOsMemRelease(p0);
    return MVar2;
}

MS_S32 DrvAlgo_IF_AWB_GetAttrEx(AwbHandle hAwb, MI_ISP_AWB_ATTR_EX_TYPE_t *sWBAttrEx)
{
    MI_ISP_BOOL_e *p0;
    MS_S32 MVar1;
    MI_ISP_BOOL_e *pMVar2;

    if (hAwb == (AwbHandle)0x0)
        return 6;
    p0 = CamOsMemCalloc(1,0x34);
    MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetUserExtraArea)(hAwb,p0);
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

MS_S32 DrvAlgo_IF_AWB_QueryInfo(AwbHandle hAwb, MI_ISP_AWB_QUERY_INFO_TYPE_t *sWBInfo)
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

MS_S32 DrvAlgo_IF_AWB_SetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetGoldenLightArea)(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_GetCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetGoldenLightArea)(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_GetCurCTCaliAttr(AwbHandle hAwb, MI_ISP_AWB_CUR_CT_CALI_TYPE_t *sCtAttr)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetCurLightArea)(hAwb,sCtAttr);
        return MVar1;
    }
    return 6;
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
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle != NULL)
    {
        if (sCtWeight != NULL)
        {
            if (uLvIndex < 18)
                return pAwbHandle->pAWB_GetLvColorTempWeight(hAwb, uLvIndex, sCtWeight->u16Weight);
            CamOsPrintf("[%s] LvIndex = %02d error\n", __FUNCTION__, uLvIndex);
            return 10;
        }
        CamOsPrintf("[%s] address is empty\n", __FUNCTION__);
        return 6;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_GetHWStats(AwbHandle hAwb, MI_ISP_AWB_HW_STATISTICS_TYPE_t *sHWStatis)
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

MS_S32 DrvAlgo_IF_AWB_GetCTStats(AwbHandle hAwb, MI_ISP_AWB_CT_STATISTICS_TYPE_t *pCtStatis)
{
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        return 6;
    if (pCtStatis != NULL)
        return pAwbHandle->pAWB_GetCTStatistics(hAwb, &pCtStatis->u16Width, &pCtStatis->u16Height, pCtStatis->u16StatisX, pCtStatis->u16StatisY);
    CamOsPrintf("[%s] buffer is empty\n", __FUNCTION__);
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_SetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    u16 *puVar2;
    u8 bVar3;
    MI_U16 *pMVar4;
    MI_U16 *pMVar5;
    u16 uVar6;

    if (hAwb != (AwbHandle)0x0)
    {
        ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.bEnable = (u32)(sWBMultiLSAttr->bEnable != SS_FALSE);
        bVar3 = sWBMultiLSAttr->u8Sensitive;
        if (9 < bVar3)
            bVar3 = 10;
        if (bVar3 == 0)
            bVar3 = 1;
        ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uSensitive = bVar3;
        bVar3 = sWBMultiLSAttr->u8CaliStrength;
        if (99 < bVar3)
            bVar3 = 100;
        ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uCaliStrength = bVar3;
        puVar2 = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.u2CcmForLow;
        pMVar4 = sWBMultiLSAttr->u16CcmForLow;
        do
        {
            uVar6 = pMVar4[9];
            pMVar5 = pMVar4 + 1;
            if (0x1ffe < uVar6)
                uVar6 = 0x1fff;
            puVar2[9] = uVar6;
            uVar6 = *pMVar4;
            if (0x1ffe < uVar6)
                uVar6 = 0x1fff;
            *puVar2 = uVar6;
            puVar2 = puVar2 + 1;
            pMVar4 = pMVar5;
        } while (pMVar5 != sWBMultiLSAttr->u16CcmForHigh);
        ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.bApiCcmUpdate = 1;
        return 0;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_GetMultiLSAttr(AwbHandle hAwb, MI_ISP_AWB_MULTILS_LS_TYPE_t *sWBMultiLSAttr)
{
    MI_U16 *pMVar2;
    MI_U16 *pMVar3;
    MI_U16 *pMVar4;

    if (hAwb == (AwbHandle)0x0)
        return 6;
    if (sWBMultiLSAttr != NULL)
    {
        sWBMultiLSAttr->bEnable = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.bEnable;
        sWBMultiLSAttr->u8Sensitive = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uSensitive;
        sWBMultiLSAttr->u8CaliStrength = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.uCaliStrength;
        pMVar2 = sWBMultiLSAttr->u16CcmForLow;
        pMVar3 = ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.u2CcmForLow;
        do
        {
            pMVar2[9] = pMVar3[9];
            pMVar4 = pMVar3 + 1;
            *pMVar2 = *pMVar3;
            pMVar2 = pMVar2 + 1;
            pMVar3 = pMVar4;
        } while (pMVar4 != ((cam_awb_handle_t *)hAwb)->sMultiLSAttr.u2CcmForHigh);
        return 0;
    }
    CamOsPrintf("[%s] WBMultiLSAttr is empty\n", __FUNCTION__);
    return 0xc;
}

MS_S32 DrvAlgo_IF_AWB_SetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *sCTMwb)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_SetCTMwb)(hAwb,sCTMwb);
        return MVar1;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_GetCTMwb(AwbHandle hAwb, MI_ISP_AWB_CTMWB_PARAM_t *pCTMwb)
{
    MS_S32 MVar1;

    if (hAwb != (AwbHandle)0x0)
    {
        MVar1 = ((int (*)())((cam_awb_handle_t *)hAwb)->pAWB_GetCTMwb)(hAwb,pCTMwb);
        return MVar1;
    }
    return 6;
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

MS_S32 DrvAlgo_IF_AWB_GetStabilizerInfo(AwbHandle hAwb, MI_ISP_AWB_STABILIZER_INFO_t *sStbInfo)
{
    if (hAwb != (AwbHandle)0x0)
    {
        sStbInfo->u32RefEnvRgain = ((cam_awb_handle_t *)hAwb)->sStabilizer.strInfo.RefGW.Rgain;
        sStbInfo->u32RefEnvBgain = ((cam_awb_handle_t *)hAwb)->sStabilizer.strInfo.RefGW.Bgain;
        sStbInfo->u32CurEnvRgain = ((cam_awb_handle_t *)hAwb)->sStabilizer.strInfo.CurGW.Rgain;
        sStbInfo->u32CurEnvBgain = ((cam_awb_handle_t *)hAwb)->sStabilizer.strInfo.CurGW.Bgain;
        return 0;
    }
    return 6;
}

MS_S32 DrvAlgo_IF_AWB_SetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecialCase)
{
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        return 6;
    return pAwbHandle->pAWB_SetSpecialCase(pAwbHandle, (AWB_SPECIAL_CASE_S *)sSpecialCase);
}

MS_S32 DrvAlgo_IF_AWB_GetSpecialCase(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseType_t *sSpecialCase)
{
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        return 6;
    return pAwbHandle->pAWB_GetSpecialCase(pAwbHandle, (AWB_SPECIAL_CASE_S *)sSpecialCase);
}

MS_S32 DrvAlgo_IF_AWB_QuerySpecialCaseInfo(AwbHandle hAwb, MI_ISP_AWB_SpecialCaseInfoType_t *sInfo)
{
    cam_awb_handle_t *pAwbHandle = (cam_awb_handle_t *)hAwb;

    if (pAwbHandle == NULL)
        return 6;
    return pAwbHandle->pAWB_GetSpecialCaseInfo(pAwbHandle, (AWB_SPECIAL_CASE_INFO_S *)sInfo);
}

MS_S32 DrvAlgo_IF_CALIv30_AWB_CaliApply(AwbHandle hAwb, void *pData)
{
    MS_S32 ret = SUCCESS;
    MS_U8 _calibration_version;
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)hAwb;
    AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (awb_handle == NULL)
        return 6;
    if (pData != NULL)
    {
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
            CamOsPrintf("Wrong Awb unit calibratoin data!!\n");
        return ret;
    }
    return 12;
}

MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData)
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

MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData)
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

MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData)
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

MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData)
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
    MS_S32 MVar1;
    u8 *puVar3;
    int (*pfnCall)();
    u8 *puVar4;
    u8 *puVar6;

    if (pIQHandle != (IqCfgHandle)0x0)
    {
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x200)
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x201)
        {
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);
            CamOsPrintf("[%s] nSize = %d \n", __FUNCTION__, nSize);
            CamOsPrintf("[%s] (MS_U8*)pData[] = ", __FUNCTION__);
            puVar3 = (u8 *)(nSize + (int)pData);
            for (puVar4 = pData; puVar4 != puVar3; puVar4 = puVar4 + 1)
            {
                CamOsPrintf("%x, ", *puVar4);
                puVar6 = puVar3;
            }
        }
    }
    if (nCtlID < 0x1039)
    {
        if (0x1000 < nCtlID)
        {
            switch (nCtlID - 0x1001)
            {
                case 0:
                    if (nSize != 0xc)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1001);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetVersionInfo(pIQHandle,pData);
                case 2:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1003);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetFastMdoe(pIQHandle,pData);
                case 3:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1004);
                        return 0xe;
                    }
                    if (pIQHandle != (IqCfgHandle)0x0)
                    {
                        *(u32 *)((int)pIQHandle + 0x441bc) = *(u32 *)pData;
                        *(u32 *)((int)pIQHandle + 0x529c4) = 1;
                        return 0;
                    }
                    return 6;
                case 4:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1005);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetContrast(pIQHandle,pData);
                case 5:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1006);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetBrightness(pIQHandle,pData);
                case 6:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1007);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetLightness(pIQHandle,pData);
                case 7:
                    if (nSize != 0x6608)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1008);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetGammaLUT(pIQHandle,pData);
                case 8:
                    if (nSize != 0x4408)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1009);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetYUVGammaLUT(pIQHandle,pData);
                case 9:
                    if (nSize != 0x1a0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetSaturation(pIQHandle,pData);
                case 10:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDefog(pIQHandle,pData);
                case 0xb:
                    if (nSize != 0x1e8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetRGBmatrix(pIQHandle,pData);
                case 0xc:
                    if (nSize != 0x80)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetFalseColor(pIQHandle,pData);
                case 0xd:
                    if (nSize != 0x6f0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNR3D(pIQHandle,pData);
                case 0xe:
                    if (nSize != 0x24c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNRDeSpike(pIQHandle,pData);
                case 0xf:
                    if (nSize != 0x70)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1010);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNRLuma(pIQHandle,pData);
                case 0x10:
                    if (nSize != 0x118)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1011);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNRChroma(pIQHandle,pData);
                case 0x11:
                    if (nSize != 0x4f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1012);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetSharpness(pIQHandle,pData);
                case 0x12:
                    if (nSize != 0x15c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1013);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetCrossTalk(pIQHandle,pData);
                case 0x13:
                    if (nSize != 0x90)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1014);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetOBC(pIQHandle,pData);
                case 0x14:
                    if (nSize != 0x90)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1015);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetOBC_P1(pIQHandle,pData);
                case 0x15:
                    if (nSize != 0x37c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1016);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetWDR(pIQHandle,pData);
                case 0x16:
                    if (nSize != 0x2f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1017);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDynamicDP(pIQHandle,pData);
                case 0x17:
                    if (nSize != 0xcec)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1018);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetHSV(pIQHandle,pData);
                case 0x18:
                    if (nSize != 0x2f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1019);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetRGBIR(pIQHandle,pData);
                case 0x19:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x101a);
                    return 0;
                case 0x1a:
                    if (nSize != 400)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetPFC(pIQHandle,pData);
                case 0x1b:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDEMOSAIC(pIQHandle,pData);
                case 0x1c:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetCOLORTRANS(pIQHandle,pData);
                case 0x1d:
                    if (nSize != 0x3c0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetHDR(pIQHandle,pData);
                case 0x1e:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x101f);
                    return 0;
                case 0x1f:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1020);
                    return 0;
                case 0x20:
                    if (nSize != 0x24c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1021);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetLSC(pIQHandle,pData);
                case 0x21:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1022);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetMode(pIQHandle,pData);
                case 0x24:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1025);
                    return 0;
                case 0x25:
                    if (nSize != 0x70)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1026);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetWDRCurveAdv(pIQHandle,pData);
                case 0x26:
                    if (nSize != 0x18)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1027);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetR2Y(pIQHandle,pData);
                case 0x27:
                    if (nSize != 0x2090)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1028);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetALSC(pIQHandle,pData);
                case 0x28:
                    if (nSize != 0x94)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1029);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetLSC_CTRL(pIQHandle,pData);
                case 0x29:
                    if (nSize != 0x94)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetALSC_CTRL(pIQHandle,pData);
                case 0x2a:
                    if (nSize != 0x48c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(pIQHandle,pData);
                case 0x2c:
                    if (nSize != 0x59c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNRLuma_Adv(pIQHandle,pData);
                case 0x2d:
                    if (nSize != 0x208)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNRChroma_Adv(pIQHandle,pData);
                case 0x2e:
                    if (nSize != 0x20)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetPFC_EX(pIQHandle,pData);
                case 0x2f:
                    if (nSize != 0x18)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1030);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetHDR_EX(pIQHandle,pData);
                case 0x30:
                    if (nSize != 0x30)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1031);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetSHP_EX(pIQHandle,pData);
                case 0x31:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1032);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetNR_3D_EX(pIQHandle,pData);
                case 0x32:
                    if (nSize != 0x664c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1033);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDUMMY(pIQHandle,pData);
                case 0x33:
                    if (nSize != 0x608)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1034);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetDUMMY_EX(pIQHandle,pData);
                case 0x34:
                    if (nSize != 0x2208)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1035);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetWDRCurveFull(pIQHandle,pData);
                case 0x35:
                    if (nSize != 0x404)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1036);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetAdaptiveGamma(pIQHandle,pData);
                case 0x36:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1037);
                    return 0;
                case 0x37:
                    if (nSize != 0x108)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1038);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_SetTEMP(pIQHandle,pData);
            }
        }
        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    if (nCtlID < 0x180c)
    {
        if (nCtlID < 0x1802)
        {
            switch (nCtlID - 0x1403)
            {
                case 0:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1403);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetEVComp(pAEHandle,pData);
                case 1:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1404);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetExpMode(pAEHandle,pData);
                case 2:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1405);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetManualExpo(pAEHandle,pData);
                case 3:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1406);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetState(pAEHandle,pData);
                case 4:
                    if (nSize != 0x84)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1407);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetTarget(pAEHandle,pData);
                case 5:
                    if (nSize != 0x28)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1408);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetConverge(pAEHandle,pData);
                case 6:
                    if (nSize != 0x20)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1409);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetExposureLimit(pAEHandle,pData);
                case 7:
                    if (nSize != 0x104)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetPlainExpTbl(pAEHandle,pData);
                case 8:
                    if (nSize != 0x104)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetPlainShortExpTbl(pAEHandle,pData);
                case 9:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetWinWgtType(pAEHandle,pData);
                case 10:
                    if (nSize != 0xc04)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetWinWgt(pAEHandle,pData);
                case 0xb:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetFlicker(pAEHandle,pData);
                case 0xc:
                    if (nSize != 0x128)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetStrategy(pAEHandle,pData);
                case 0xd:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1410);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetRGBIRAE(pAEHandle,pData);
                case 0xe:
                    if (nSize != 0x84)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1411);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetAEHDR(pAEHandle,pData);
                case 0xf:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1412);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetManualExpoShort(pAEHandle,pData);
                case 0x10:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1413);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetFlickerEX(pAEHandle,pData);
                case 0x12:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1415);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetStabilizer(pAEHandle,pData);
                case 0x13:
                    if (nSize != 0x294)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1416);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_SetStrategyEX(pAEHandle,pData);
            }
        }
        else
        {
            switch (nCtlID - 0x1802)
            {
                case 0:
                    if (nSize != 0x5b8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1802);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetAttr(pAWBHandle,pData);
                case 1:
                    if (nSize != 0x34)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1803);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetAttrEx(pAWBHandle,pData);
                case 2:
                    if (nSize != 0x2c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1804);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetMultiLSAttr(pAWBHandle,pData);
                case 4:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1806);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetCTMwb(pAWBHandle,pData);
                case 7:
                    if (nSize != 0xc)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1809);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetStabilizer(pAWBHandle,pData);
                case 9:
                    if (nSize != sizeof(MI_ISP_AWB_SpecialCaseType_t))
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x180b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_SetSpecialCase(pAWBHandle,pData);
            }
        }
        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    if (0x1c2f < nCtlID)
    {
        if (nCtlID < 0x2418)
        {
            if (0x240e < nCtlID)
            {
                switch (nCtlID - 0x240f)
                {
                    case 0:
                        return DrvAlgo_IF_CALIv30_AWB_CaliApply(pAWBHandle,pData);
                    case 1:
                        return DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle,pData);
                    case 5:
                        return DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle,pData);
                    case 6:
                        return DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle,pData);
                    case 7:
                        CamOsPrintf("[%s] - [ERROR] FPN_CaliApply API not support.\n", __FUNCTION__);
                        return 5;
                    case 8:
                        return DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle,pData);
                }
            }
        }
        else
        {
            if (nCtlID == 0x2803)
            {
                if (nSize == 8)
                    return DrvAlgo_IF_IQ_SetAPIBypassMode(pIQHandle,pData);
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2803);
                return 0xe;
            }
            if (nCtlID == 0x2c03)
            {
                if (nSize == 0x54)
                    return DrvAlgo_IF_AWB_SetCTCaliAttr(pAWBHandle,pData);
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2c03);
                return 0xe;
            }
        }
        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    if (nCtlID < 0x1c29)
    {
        switch (nCtlID)
        {
            case 0x1c01:
                if (nSize != 8)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c01);
                    return 0xe;
                }
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0xc);
                    break;
                }
                goto LAB_00099238;
            case 0x1c02:
                if (nSize != 0x80)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c02);
                    return 0xe;
                }
                if (pAFHandle == (AfHandle)0x0)
                {
                    memset(pData,0,0x80);
                    return 6;
                }
                pfnCall = *(void **)((int)pAFHandle + 0x14);
                break;
            case 0x1c03:
                if (nSize != 0x54)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c03);
                    return 0xe;
                }
                if (pAFHandle == (AfHandle)0x0)
                {
                    memset(pData,0,0x54);
                    return 6;
                }
                pfnCall = *(void **)((int)pAFHandle + 0x1c);
                break;
            case 0x1c04:
                if (nSize != 0x34)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c04);
                    return 0xe;
                }
                if (pAFHandle == (AfHandle)0x0)
                {
                    memset(pData,0,0x34);
                    return 6;
                }
                pfnCall = *(void **)((int)pAFHandle + 0x24);
                break;
            default:
                CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
                return 0xf;
        }
        return (*pfnCall)(pAFHandle,pData);
    }
    switch (nCtlID)
    {
        case 0x1c2a:
            if (nSize != 8)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2a);
                return 0xe;
            }
            if (pAFHandle != (AfHandle)0x0)
            {
                pfnCall = *(void **)((int)pAFHandle + 0x34);
                return (*pfnCall)(pAFHandle,pData);
            }
            goto LAB_00099238;
        case 0x1c2b:
            if (nSize != 0x110)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2b);
                MVar1 = 0xe;
            }
            else
            {
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x3c);
                    return (*pfnCall)(pAFHandle,pData);
                }
                memset(pData,0,0x110);
                MVar1 = 6;
            }
            break;
        case 0x1c2c:
            if (nSize != 8)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2c);
                return 0xe;
            }
            if (pAFHandle != (AfHandle)0x0)
            {
                pfnCall = *(void **)((int)pAFHandle + 0x44);
                return (*pfnCall)(pAFHandle,pData);
            }
            goto LAB_00099238;
        case 0x1c2d:
            if (nSize != 0x18)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2d);
                MVar1 = 0xe;
            }
            else
            {
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x4c);
                    return (*pfnCall)(pAFHandle,pData);
                }
                memset(pData,0,0x18);
                MVar1 = 6;
            }
            break;
        case 0x1c2e:
            if (nSize != 8)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2e);
                return 0xe;
            }
            if (pAFHandle != (AfHandle)0x0)
            {
                pfnCall = *(void **)((int)pAFHandle + 0x54);
                return (*pfnCall)(pAFHandle,pData);
            }
        LAB_00099238:
            MVar1 = 6;
            *(u32 *)pData = 0;
            *(u32 *)((int)pData + 4) = 0;
            break;
        case 0x1c2f:
            if (nSize != 6)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2f);
                MVar1 = 0xe;
            }
            else
            {
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x5c);
                    return (*pfnCall)(pAFHandle,pData);
                }
                *(u32 *)pData = 0;
                *(u16 *)((int)pData + 4) = 0;
                MVar1 = 6;
            }
            break;
        default:
            if (nSize == 0x10)
            {
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x2c);
                    return (*pfnCall)(pAFHandle,pData);
                }
                memset(pData,0,0x10);
                MVar1 = 6;
            }
            else
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c29);
                MVar1 = 0xe;
            }
    }
    return MVar1;
}

MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 MVar1;
    u8 *puVar4;
    int (*pfnCall)();
    u8 *puVar5;
    u8 *puVar7;

    if (pIQHandle != (IqCfgHandle)0x0)
    {
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x200)
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);
        if (*(short *)((int)pIQHandle + 0x54caa) == 0x201)
        {
            CamOsPrintf("[%s] nCtlID = %d \n", __FUNCTION__, nCtlID);
            CamOsPrintf("[%s] nSize = %d \n", __FUNCTION__, nSize);
            CamOsPrintf("[%s] (MS_U8*)pData[] = ", __FUNCTION__);
            puVar4 = (u8 *)(nSize + (int)pData);
            for (puVar5 = pData; puVar5 != puVar4; puVar5 = puVar5 + 1)
            {
                CamOsPrintf("%x, ", *puVar5);
                puVar7 = puVar4;
            }
        }
    }
    if (nCtlID < 0x103a)
    {
        if (0x1000 < nCtlID)
        {
            switch (nCtlID)
            {
                case 0x1002:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1002);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetParaInitStatus(pIQHandle,pData);
                case 0x1003:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1003);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetFastMdoe(pIQHandle,pData);
                case 0x1004:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1004);
                        return 0xe;
                    }
                    if (pIQHandle != (IqCfgHandle)0x0)
                    {
                        *(u32 *)pData = *(u32 *)((int)pIQHandle + 0x441bc);
                        return 0;
                    }
                    return 6;
                case 0x1005:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1005);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetContrast(pIQHandle,pData);
                case 0x1006:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1006);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetBrightness(pIQHandle,pData);
                case 0x1007:
                    if (nSize != 0x4c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1007);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetLightness(pIQHandle,pData);
                case 0x1008:
                    if (nSize != 0x6608)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1008);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetGammaLUT(pIQHandle,pData);
                case 0x1009:
                    if (nSize != 0x4408)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1009);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetYUVGammaLUT(pIQHandle,pData);
                case 0x100a:
                    if (nSize != 0x1a0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetSaturation(pIQHandle,pData);
                case 0x100b:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDefog(pIQHandle,pData);
                case 0x100c:
                    if (nSize != 0x1e8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetRGBmatrix(pIQHandle,pData);
                case 0x100d:
                    if (nSize != 0x80)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetFalseColor(pIQHandle,pData);
                case 0x100e:
                    if (nSize != 0x6f0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNR3D(pIQHandle,pData);
                case 0x100f:
                    if (nSize != 0x24c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x100f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNRDeSpike(pIQHandle,pData);
                case 0x1010:
                    if (nSize != 0x70)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1010);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNRLuma(pIQHandle,pData);
                case 0x1011:
                    if (nSize != 0x118)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1011);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNRChroma(pIQHandle,pData);
                case 0x1012:
                    if (nSize != 0x4f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1012);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetSharpness(pIQHandle,pData);
                case 0x1013:
                    if (nSize != 0x15c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1013);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetCrossTalk(pIQHandle,pData);
                case 0x1014:
                    if (nSize != 0x90)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1014);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetOBC(pIQHandle,pData);
                case 0x1015:
                    if (nSize != 0x90)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1015);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetOBC_P1(pIQHandle,pData);
                case 0x1016:
                    if (nSize != 0x37c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1016);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetWDR(pIQHandle,pData);
                case 0x1017:
                    if (nSize != 0x2f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1017);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDynamicDP(pIQHandle,pData);
                case 0x1018:
                    if (nSize != 0xcec)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1018);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetHSV(pIQHandle,pData);
                case 0x1019:
                    if (nSize != 0x2f4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1019);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetRGBIR(pIQHandle,pData);
                case 0x101a:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x101a);
                    return 0;
                case 0x101b:
                    if (nSize != 400)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetPFC(pIQHandle,pData);
                case 0x101c:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDEMOSAIC(pIQHandle,pData);
                case 0x101d:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetCOLORTRANS(pIQHandle,pData);
                case 0x101e:
                    if (nSize != 0x3c0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x101e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetHDR(pIQHandle,pData);
                case 0x101f:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x101f);
                    return 0;
                case 0x1020:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1020);
                    return 0;
                case 0x1021:
                    if (nSize != 0x24c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1021);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetLSC(pIQHandle,pData);
                case 0x1022:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1022);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetMode(pIQHandle,pData);
                case 0x1023:
                    if (nSize != 0x600)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1023);
                        return 0xe;
                    }
                    return 5;
                case 0x1024:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1024);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetOBCCALIB(pIQHandle,pData);
                case 0x1025:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1025);
                    return 0;
                case 0x1026:
                    if (nSize != 0x70)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1026);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetWDRCurveAdv(pIQHandle,pData);
                case 0x1027:
                    if (nSize != 0x18)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1027);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetR2Y(pIQHandle,pData);
                case 0x1028:
                    if (nSize != 0x2090)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1028);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetALSC(pIQHandle,pData);
                case 0x1029:
                    if (nSize != 0x94)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1029);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetLSC_CTRL(pIQHandle,pData);
                case 0x102a:
                    if (nSize != 0x94)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetALSC_CTRL(pIQHandle,pData);
                case 0x102b:
                    if (nSize != 0x48c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(pIQHandle,pData);
                case 0x102c:
                    if (nSize != 0x1a)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetCCMInfo(pIQHandle,pData);
                case 0x102d:
                    if (nSize != 0x59c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNRLuma_Adv(pIQHandle,pData);
                case 0x102e:
                    if (nSize != 0x208)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNRChroma_Adv(pIQHandle,pData);
                case 0x102f:
                    if (nSize != 0x20)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x102f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetPFC_EX(pIQHandle,pData);
                case 0x1030:
                    if (nSize != 0x18)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1030);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetHDR_EX(pIQHandle,pData);
                case 0x1031:
                    if (nSize != 0x30)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1031);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetSHP_EX(pIQHandle,pData);
                case 0x1032:
                    if (nSize != 0x1c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1032);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetNR_3D_EX(pIQHandle,pData);
                case 0x1033:
                    if (nSize != 0x664c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1033);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDUMMY(pIQHandle,pData);
                case 0x1034:
                    if (nSize != 0x608)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1034);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetDUMMY_EX(pIQHandle,pData);
                case 0x1035:
                    if (nSize != 0x2208)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1035);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetWDRCurveFull(pIQHandle,pData);
                case 0x1036:
                    if (nSize != 0x404)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1036);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetAdaptiveGamma(pIQHandle,pData);
                case 0x1037:
                    CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d \n", 0x1037);
                    return 0;
                case 0x1038:
                    if (nSize != 0x108)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1038);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetTEMP(pIQHandle,pData);
                case 0x1039:
                    if (nSize != 1)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1039);
                        return 0xe;
                    }
                    if (pIQHandle != (IqCfgHandle)0x0)
                    {
                        *(u8 *)pData = *(u8 *)((int)pIQHandle + 0x52984);
                        return 0;
                    }
                    return 6;
                default:
                    if (nSize != 0xc)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1001);
                        return 0xe;
                    }
                    return DrvAlgo_IF_IQ_GetVersionInfo(pIQHandle,pData);
            }
        }
        CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    if (nCtlID < 0x180d)
    {
        if (nCtlID < 0x1801)
        {
            switch (nCtlID)
            {
                case 0x1401:
                    if (nSize != 0x208)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1401);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetHistWghtY(pAEHandle,pData);
                case 0x1402:
                    if (nSize != 0x23c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1402);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_QueryExposureInfo(pAEHandle,pData);
                case 0x1403:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1403);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetEVComp(pAEHandle,pData);
                case 0x1404:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1404);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetExpMode(pAEHandle,pData);
                case 0x1405:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1405);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetManualExpo(pAEHandle,pData);
                case 0x1406:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1406);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetState(pAEHandle,pData);
                case 0x1407:
                    if (nSize != 0x84)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1407);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetTarget(pAEHandle,pData);
                case 0x1408:
                    if (nSize != 0x28)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1408);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetConverge(pAEHandle,pData);
                case 0x1409:
                    if (nSize != 0x20)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1409);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetExposureLimit(pAEHandle,pData);
                case 0x140a:
                    if (nSize != 0x104)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140a);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetPlainExpTbl(pAEHandle,pData);
                case 0x140b:
                    if (nSize != 0x104)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetPlainShortExpTbl(pAEHandle,pData);
                case 0x140c:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetWinWgtType(pAEHandle,pData);
                case 0x140d:
                    if (nSize != 0xc04)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140d);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetWinWgt(pAEHandle,pData);
                case 0x140e:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140e);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetFlicker(pAEHandle,pData);
                case 0x140f:
                    if (nSize != 0x128)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x140f);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetStrategy(pAEHandle,pData);
                case 0x1410:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1410);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetRGBIRAE(pAEHandle,pData);
                case 0x1411:
                    if (nSize != 0x84)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1411);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetAEHDR(pAEHandle,pData);
                case 0x1412:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1412);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetManualExpoShort(pAEHandle,pData);
                case 0x1413:
                    if (nSize != 0x10)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1413);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetFlickerEX(pAEHandle,pData);
                case 0x1414:
                    if (nSize != 0xc)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1414);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetFlickerInfo(pAEHandle,pData);
                case 0x1415:
                    if (nSize != 8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1415);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetStabilizer(pAEHandle,pData);
                case 0x1416:
                    if (nSize != 0x294)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1416);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetStrategyEX(pAEHandle,pData);
                case 0x1417:
                    if (nSize != 0xe)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1417);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AE_GetStrategyEXInfo(pAEHandle,pData);
            }
        }
        else
        {
            switch (nCtlID - 0x1801)
            {
                case 0:
                    if (nSize != 0x18)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1801);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_QueryInfo(pAWBHandle,pData);
                case 1:
                    if (nSize != 0x5b8)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1802);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetAttr(pAWBHandle,pData);
                case 2:
                    if (nSize != 0x34)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1803);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetAttrEx(pAWBHandle,pData);
                case 3:
                    if (nSize != 0x2c)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1804);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetMultiLSAttr(pAWBHandle,pData);
                case 5:
                    if (nSize != 4)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1806);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetCTMwb(pAWBHandle,pData);
                case 8:
                    if (nSize != 0xc)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1809);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetStabilizer(pAWBHandle,pData);
                case 9:
                    if (nSize == 0x10)
                        return DrvAlgo_IF_AWB_GetStabilizerInfo(pAWBHandle,pData);
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x180a);
                    return 0xe;
                case 10:
                    if (nSize != sizeof(MI_ISP_AWB_SpecialCaseType_t))
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x180b);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetSpecialCase(pAWBHandle,pData);
                case 11:
                    if (nSize != sizeof(MI_ISP_AWB_SpecialCaseInfoType_t))
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x180c);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_QuerySpecialCaseInfo(pAWBHandle,pData);
            }
        }
        CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    if (0x1c30 >= nCtlID)
    {
        if (nCtlID < 0x1c29)
        {
            if (3 >= (nCtlID - 0x1c01))
            {
                switch (nCtlID - 0x1c01)
                {
                    case 0:
                        if (nSize != 8)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c01);
                            return 0xe;
                        }
                        if (pAFHandle != (AfHandle)0x0)
                        {
                            pfnCall = *(void **)((int)pAFHandle + 0x10);
                            break;
                        }
                        goto LAB_0009a232;
                    case 1:
                        if (nSize != 0x80)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c02);
                            return 0xe;
                        }
                        if (pAFHandle == (AfHandle)0x0)
                        {
                            memset(pData,0,0x80);
                            return 6;
                        }
                        pfnCall = *(void **)((int)pAFHandle + 0x18);
                        break;
                    case 2:
                        if (nSize != 0x54)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c03);
                            return 0xe;
                        }
                        if (pAFHandle == (AfHandle)0x0)
                        {
                            memset(pData,0,0x54);
                            return 6;
                        }
                        pfnCall = *(void **)((int)pAFHandle + 0x20);
                        break;
                    case 3:
                        if (nSize != 0x34)
                        {
                            CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c04);
                            return 0xe;
                        }
                        if (pAFHandle == (AfHandle)0x0)
                        {
                            memset(pData,0,0x34);
                            return 6;
                        }
                        pfnCall = *(void **)((int)pAFHandle + 0x28);
                        break;
                    default:
                        CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
                        return 0xf;
                }
                return (*pfnCall)(pAFHandle,pData);
            }
            CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
            return 0xf;
        }
        switch (nCtlID)
        {
            case 0x1c2a:
                if (nSize != 8)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2a);
                    return 0xe;
                }
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x38);
                    return (*pfnCall)(pAFHandle,pData);
                }
                goto LAB_0009a232;
            case 0x1c2b:
                if (nSize != 0x110)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2b);
                    MVar1 = 0xe;
                }
                else
                {
                    if (pAFHandle != (AfHandle)0x0)
                    {
                        pfnCall = *(void **)((int)pAFHandle + 0x40);
                        return (*pfnCall)(pAFHandle,pData);
                    }
                    memset(pData,0,0x110);
                    MVar1 = 6;
                }
                break;
            case 0x1c2c:
                if (nSize != 8)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2c);
                    return 0xe;
                }
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x48);
                    return (*pfnCall)(pAFHandle,pData);
                }
                goto LAB_0009a232;
            case 0x1c2d:
                if (nSize != 0x18)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2d);
                    MVar1 = 0xe;
                }
                else
                {
                    if (pAFHandle != (AfHandle)0x0)
                    {
                        pfnCall = *(void **)((int)pAFHandle + 0x50);
                        return (*pfnCall)(pAFHandle,pData);
                    }
                    memset(pData,0,0x18);
                    MVar1 = 6;
                }
                break;
            case 0x1c2e:
                if (nSize != 8)
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2e);
                    return 0xe;
                }
                if (pAFHandle != (AfHandle)0x0)
                {
                    pfnCall = *(void **)((int)pAFHandle + 0x58);
                    return (*pfnCall)(pAFHandle,pData);
                }
            LAB_0009a232:
                MVar1 = 6;
                *(u32 *)pData = 0;
                *(u32 *)((int)pData + 4) = 0;
                break;
            case 0x1c2f:
                if (nSize == 6)
                {
                    if (pAFHandle != (AfHandle)0x0)
                    {
                        pfnCall = *(void **)((int)pAFHandle + 0x60);
                        return (*pfnCall)(pAFHandle,pData);
                    }
                    *(u32 *)pData = 0;
                    *(u16 *)((int)pData + 4) = 0;
                    MVar1 = 6;
                }
                else
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c2f);
                    MVar1 = 0xe;
                }
                break;
            case 0x1c30:
                if (nSize == 4)
                {
                    if (pAFHandle != (AfHandle)0x0)
                    {
                        pfnCall = *(void **)pAFHandle;
                        return (*pfnCall)(pAFHandle,pData);
                    }
                    MVar1 = 6;
                    *(u32 *)pData = 0;
                }
                else
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c30);
                    MVar1 = 0xe;
                }
                break;
            default:
                if (nSize == 0x10)
                {
                    if (pAFHandle != (AfHandle)0x0)
                    {
                        pfnCall = *(void **)((int)pAFHandle + 0x30);
                        return (*pfnCall)(pAFHandle,pData);
                    }
                    memset(pData,0,0x10);
                    MVar1 = 6;
                }
                else
                {
                    CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x1c29);
                    MVar1 = 0xe;
                }
        }
        return MVar1;
    }
    if (nCtlID < 0x2c07)
    {
        if (0x2c02 < nCtlID)
        {
            switch (nCtlID)
            {
                case 0x2c04:
                    if (nSize != 0x5a04)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2c04);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetCTStats(pAWBHandle,pData);
                case 0x2c05:
                    if (nSize != 0x8700)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2c05);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetHWStats(pAWBHandle,pData);
                case 0x2c06:
                    if (nSize != 0x50)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2c06);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetCurCTCaliAttr(pAWBHandle,pData);
                default:
                    if (nSize != 0x54)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2c03);
                        return 0xe;
                    }
                    return DrvAlgo_IF_AWB_GetCTCaliAttr(pAWBHandle,pData);
            }
        }
        if (nCtlID == 0x2802)
        {
            if (nSize != 4)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2802);
                return 0xe;
            }
            return DrvAlgo_IF_IQ_Getind(pIQHandle,pData);
        }
        if (nCtlID == 0x2803)
        {
            if (nSize != 8)
            {
                CamOsPrintf("[ERROR - ISP API SET] Structure mismatch - Ctrl ID = %d \n", 0x2803);
                return 0xe;
            }
            return DrvAlgo_IF_IQ_GetAPIBypassMode(pIQHandle,pData);
        }
        CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
        return 0xf;
    }
    CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
    return 0xf;
}

