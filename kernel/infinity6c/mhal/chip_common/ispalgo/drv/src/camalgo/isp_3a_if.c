#include "../../common/ispalgo_types.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_struct.h"
#include "../../../../isp/hal/infinity6c/pub/hal_isp_af.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../pub/mi_isp_af_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../../hal/infinity6c/inc/camalgo/calibration_api.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_autofocus.h"

#define SUCCESS 0

#define ISP_ERR_NOT_SUPPORT 0xA0212201
#define ISP_ERR_NULL_HANDLE 0xA0212202
#define ISP_ERR_NULL_PTR 0xA0212206
#define ISP_ERR_SIZE_MISMATCH 0xA0212208
#define ISP_ERR_INVALID_ID 0xA0212209

#define ID_API_ISP_IQ_VERSION_INFO 0x1001
#define ID_API_ISP_IQ_PARAM_INIT_STATUS 0x1002
#define ID_API_ISP_IQ_FAST_MODE 0x1003
#define ID_API_ISP_IQ_COLORTOGRAY 0x1004
#define ID_API_ISP_IQ_CONTRAST 0x1005
#define ID_API_ISP_IQ_BRIGHTNESS 0x1006
#define ID_API_ISP_IQ_LIGHTNESS 0x1007
#define ID_API_ISP_IQ_RGBGAMMA 0x1008
#define ID_API_ISP_IQ_YUVGAMMA 0x1009
#define ID_API_ISP_IQ_SATURATION 0x100A
#define ID_API_ISP_IQ_DEFOG 0x100B
#define ID_API_ISP_IQ_CCM 0x100C
#define ID_API_ISP_IQ_ANTI_FALSE_COLOR 0x100D
#define ID_API_ISP_IQ_NR3D 0x100E
#define ID_API_ISP_IQ_NR2D_DESPIKE 0x100F
#define ID_API_ISP_IQ_SHARPNESS 0x1012
#define ID_API_ISP_IQ_CROSSTALK 0x1013
#define ID_API_ISP_IQ_BLACK_LEVEL 0x1014
#define ID_API_ISP_IQ_BLACK_LEVEL_P1 0x1015
#define ID_API_ISP_IQ_WDR 0x1016
#define ID_API_ISP_IQ_DEFECT_PIXEL 0x1017
#define ID_API_ISP_IQ_HSV 0x1018
#define ID_API_ISP_IQ_RGBIR 0x1019
#define ID_API_ISP_IQ_FPN 0x101A
#define ID_API_ISP_IQ_PFC 0x101B
#define ID_API_ISP_IQ_DM 0x101C
#define ID_API_ISP_IQ_COLOR_TRANSFORM 0x101D
#define ID_API_ISP_IQ_HDR 0x101E
#define ID_API_ISP_IQ_EFFECT 0x101F
#define ID_API_ISP_IQ_LSC 0x1021
#define ID_API_ISP_IQ_PARAM_MODE 0x1022
#define ID_API_ISP_IQ_OBCCALIB 0x1024
#define ID_API_ISP_IQ_R2Y 0x1027
#define ID_API_ISP_IQ_ALSC 0x1028
#define ID_API_ISP_IQ_LSC_CTRL 0x1029
#define ID_API_ISP_IQ_ALSC_CTRL 0x102A
#define ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER 0x102B
#define ID_API_ISP_IQ_QUERY_CCM_INFO 0x102C
#define ID_API_ISP_IQ_NR2D_LUMA_ADV 0x102D
#define ID_API_ISP_IQ_NR2D_CHROMA_ADV 0x102E
#define ID_API_ISP_IQ_PFC_EX 0x102F
#define ID_API_ISP_IQ_HDR_EX 0x1030
#define ID_API_ISP_IQ_SHP_EX 0x1031
#define ID_API_ISP_IQ_NR_3D_EX 0x1032
#define ID_API_ISP_IQ_DUMMY 0x1033
#define ID_API_ISP_IQ_DUMMY_EX 0x1034
#define ID_API_ISP_IQ_WDR_FC_CURVE_FULL 0x1035
#define ID_API_ISP_IQ_ADAPTIVE_GAMMA 0x1036
#define ID_API_ISP_IQ_NR2D_CHROMA_PRE 0x1037
#define ID_API_ISP_IQ_TEMP 0x1038
#define ID_API_ISP_IQ_TEMP_INFO 0x1039
#define ID_API_ISP_IQ_CSA 0x103C
#define ID_API_ISP_IQ_WDR_NR 0x103E
#define ID_API_ISP_IQ_DARKSHADING 0x1040
#define ID_API_ISP_IQ_WDR_LTM 0x1041
#define ID_API_ISP_IQ_CT_EX 0x1042
#define ID_API_ISP_IQ_FPN_CTRL 0x1043
#define ID_API_ISP_IQ_ALSC_REL 0x1044
#define ID_API_ISP_IQ_ALSC_ADJ 0x1045
#define ID_API_ISP_IQ_ROI 0x1063
#define ID_API_ISP_AF_HW_WIN 0x1C02
#define ID_API_ISP_AF_HW_FILTER_ATTR 0x1C03
#define ID_API_ISP_AF_HW_FILTERSQ 0x1C04
#define ID_API_ISP_AF_HW_YPARAM 0x1C05
#define ID_API_ISP_AF_HW_SOURCE 0x1C06
#define ID_API_ISP_AF_HW_PREFILTER 0x1C07
#define ID_API_ISP_AF_HW_YMAP 0x1C08
#define ID_API_ISP_AF_HW_LDG 0x1C09
#define ID_API_ISP_AF_HW_BNR 0x1C0A
#define ID_API_ISP_AF_HW_PEAK_MODE 0x1C0B
#define ID_API_ISP_AF_ATTR 0x1C29
#define ID_API_ISP_AF_MOTOR 0x1C2A
#define ID_API_ISP_AF_ACC_WEIGHT 0x1C2B
#define ID_API_ISP_AF_ONESHOT 0x1C2C
#define ID_API_ISP_AF_SCENE_CHANGE 0x1C2D
#define ID_API_ISP_AF_SEARCH_START 0x1C2E
#define ID_API_ISP_AF_SEARCH 0x1C2F
#define ID_API_ISP_AF_QUERY_FOCUS_INFO 0x1C30
#define ID_API_ISP_AF_VERSION_INFO 0x1C63
#define ID_API_CALIBRATION_30_ApplyOBC 0x2410
#define ID_API_CALIBRATION_30_ApplySDC 0x2414
#define ID_API_CALIBRATION_30_ApplyALSC 0x2415
#define ID_API_CALIBRATION_30_ApplyFPN 0x2416
#define ID_API_CALIBRATION_30_ApplyLSC 0x2417
#define ID_API_CALIBRATION_40_ApplyAWB 0x2418
#define ID_API_CALIBRATION_30_ApplyNE 0x2419
#define ID_API_MAINTOOL_IQ_INDEX 0x2802
#define ID_API_MAINTOOL_BYPASS 0x2803

#define ISP_API_CALL(func, handle, type)     \
    if (nSize != sizeof(type))               \
    {                                        \
        return ISP_ERR_SIZE_MISMATCH;        \
    }                                        \
    ret = func(handle, (type *)pData)

#define AF_API_CALL(func, type)                                      \
    if (nSize != sizeof(type))                                       \
    {                                                                \
        return ISP_ERR_SIZE_MISMATCH;                                \
    }                                                                \
    if (pAFHandle != NULL)                                           \
    {                                                                \
        ret = ((cam_af_handle_t *)pAFHandle)->func(pAFHandle, (type *)pData); \
    }                                                                \
    else                                                             \
    {                                                                \
        memset((void *)pData, 0, sizeof(type));                      \
        ret = ISP_ERR_NULL_HANDLE;                                   \
    }

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);
MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);
MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo);
MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_ParamInitInfoType_t *Flag);
MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe);
MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd);
MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_Index_e *iqind);
MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass);
MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass);
MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_Obc4ChType_t *sOBC);
inline MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CcmInfoType_t *sCCMInfo);
MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData);
inline MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TempInfoType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData);
MS_S32 DrvAlgo_IF_IQ_SetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData);
MS_S32 DrvAlgo_IF_IQ_GetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData);
MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv40_AWB_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_FPN_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_CALIv30_NE_CaliApply(IqCfgHandle hIq, void *pData);
MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);
MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_IQTrigger(hIq, mode, block);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetMirrorFlip(hIq, MirrorFlip->eMirrorFlip);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetVersionInfo(IqCfgHandle hIq, MI_ISP_IQ_VersionInfoType_t *IQVersionInfo)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetIQVersion(hIq, &IQVersionInfo->stParaAPI.u32Vendor, &IQVersionInfo->stParaAPI.u32Major, &IQVersionInfo->stParaAPI.u32Minor);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetParaInitStatus(IqCfgHandle hIq, MI_ISP_IQ_ParamInitInfoType_t *Flag)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFlag = 0;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }
    else
    {
        ret = pIqHandle->pIQ_GetIQParaInitStatus(hIq, &bFlag);
    }

    Flag->stParaAPI.bFlag = bFlag;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }

    bFastMdoe = FastMdoe->stParaAPI.bFastMode;

    if (ret == SUCCESS)
    {
        ret = pIqHandle->pIQ_SetFastMode(hIq, &bFastMdoe);
    }

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetFastMdoe(IqCfgHandle hIq, MI_ISP_IQ_FastModeType_t *FastMdoe)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_BOOL bFastMdoe = 0;

    if (pIqHandle == NULL)
    {
        ret = ISP_ERR_NULL_HANDLE;
    }
    else
    {
        ret = pIqHandle->pIQ_GetFastMode(hIq, &bFastMdoe);
    }

    FastMdoe->stParaAPI.bFastMode = bFastMdoe;

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_SetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_GetMode(IqCfgHandle hIq, MI_ISP_IQ_ParamMode_e *ParaModInd)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetParaMode(hIq, (IQ_PARA_MODE *)ParaModInd);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_Getind(IqCfgHandle hIq, MI_ISP_IQ_Index_e *iqind)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    ret = pIqHandle->pIQ_GetIsoInd(hIq, (IQ_ISO *)iqind);

    return ret;
}

MS_S32 DrvAlgo_IF_IQ_SetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_U32 bEnable;
    MS_U32 apiID;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    bEnable = sBypass->bEnable;
    apiID = sBypass->eAPIIndex;

    if (apiID >= E_API20_MAX)
    {
        return -1;
    }

    pIqHandle->IQAPI20.APITrigger.APICHK[apiID] = 1;

    if (apiID == E_API20_WDR_LOC)
    {
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LCE] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_NR] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_CURVE_FULL] = 1;
        pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LTM] = 1;
    }

    pIqHandle->IQAPI20.BYPASS.BypassCHK[apiID] = bEnable;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetAPIBypassMode(IqCfgHandle hIq, MI_ISP_IQ_ApiBypassType_t *sBypass)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    if (sBypass->eAPIIndex >= E_API20_MAX)
    {
        return -1;
    }

    sBypass->bEnable = pIqHandle->IQAPI20.BYPASS.BypassCHK[sBypass->eAPIIndex];

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetOBCCALIB(IqCfgHandle hIq, MI_ISP_IQ_Obc4ChType_t *sOBC)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    sOBC->u16OBC4Ch[0] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
    sOBC->u16OBC4Ch[1] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
    sOBC->u16OBC4Ch[2] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
    sOBC->u16OBC4Ch[3] = pIqHandle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;

    return SUCCESS;
}

inline MS_S32 DrvAlgo_IF_IQ_GetCCMInfo(IqCfgHandle hIq, MI_ISP_IQ_CcmInfoType_t *sCCMInfo)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;
    MS_U16 u16Coef;
    MS_S16 s16Sum = 0;
    MS_U8 i;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    for (i = 0; i < 9; i++)
    {
        sCCMInfo->u16CCM[i + i / 3] = ((MS_U16 *)pIqHandle->iq_sub.IQ_CCM.data)[i + 1];
    }

    for (i = 0; i < 12; i++)
    {
        if ((i & 3) == 3)
        {
            sCCMInfo->u16CCM[i] = s16Sum;
            s16Sum = 0;
        }
        else
        {
            u16Coef = sCCMInfo->u16CCM[i];
            if (u16Coef >= 0x1000)
            {
                s16Sum += (MS_S16)(u16Coef - 0x2000);
            }
            else
            {
                s16Sum += (MS_S16)u16Coef;
            }
        }
    }

    sCCMInfo->u16CCT = pIqHandle->iq_info3a.cct_smo;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DM = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DM] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDEMOSAIC(IqCfgHandle hIq, MI_ISP_IQ_DemosaicType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DM;

    return SUCCESS;
}

inline MS_S32 DrvAlgo_IF_IQ_SetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.CTG = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CTG] = 1;

    return SUCCESS;
}

inline MS_S32 DrvAlgo_IF_IQ_GetColorToGray(IqCfgHandle hIq, MI_ISP_IQ_ColorToGrayType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.CTG;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.LIG = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LIG] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetLightness(IqCfgHandle hIq, MI_ISP_IQ_LightnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.LIG;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.CST = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CST] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetContrast(IqCfgHandle hIq, MI_ISP_IQ_ContrastType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.CST;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.BRI = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_BRI] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetBrightness(IqCfgHandle hIq, MI_ISP_IQ_BrightnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.BRI;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.GMA = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GMA] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_RgbGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.GMA;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.YUVGMA = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_YUVGMA] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetYUVGammaLUT(IqCfgHandle hIq, MI_ISP_IQ_YuvGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.YUVGMA;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ADAPT_GMA = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GMA] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetAdaptiveGamma(IqCfgHandle hIq, MI_ISP_IQ_AdaptiveGammaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ADAPT_GMA;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.SAT = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SAT] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetSaturation(IqCfgHandle hIq, MI_ISP_IQ_SaturationType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.SAT;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DEFOG = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DEFOG] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDefog(IqCfgHandle hIq, MI_ISP_IQ_DefogType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DEFOG;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.CCM = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CCM] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBmatrix(IqCfgHandle hIq, MI_ISP_IQ_RgbMatrixType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.CCM;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.FCOLOR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FCOLOR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetFalseColor(IqCfgHandle hIq, MI_ISP_IQ_FalseColorType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.FCOLOR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.NR3D = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNR3D(IqCfgHandle hIq, MI_ISP_IQ_Nr3dType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.NR3D;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.NRDeSpike = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_DESPIKE] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNRDeSpike(IqCfgHandle hIq, MI_ISP_IQ_NrDespikeType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.NRDeSpike;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.SHP = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SHP] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetSharpness(IqCfgHandle hIq, MI_ISP_IQ_SharpnessType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.SHP;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.CR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetCrossTalk(IqCfgHandle hIq, MI_ISP_IQ_CrosstalkType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.CR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.OBC = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_OBC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.OBC;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.OBC_P1 = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_OBC_P1] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetOBC_P1(IqCfgHandle hIq, MI_ISP_IQ_ObcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.OBC_P1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.WDR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LOC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR(IqCfgHandle hIq, MI_ISP_IQ_WdrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.WDR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.WDR_LTM = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_LTM] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR_LTM(IqCfgHandle hIq, MI_ISP_IQ_WdrLtmType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.WDR_LTM;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.WDR_NR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_NR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetWDR_NR(IqCfgHandle hIq, MI_ISP_IQ_WdrNrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.WDR_NR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.WDRCurveFull = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_WDR_CURVE_FULL] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetWDRCurveFull(IqCfgHandle hIq, MI_ISP_IQ_WdrCurveFullType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.WDRCurveFull;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DPC = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DPC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DPC;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DPC_CLUSTER = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DPC_CLUSTER] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER(IqCfgHandle hIq, MI_ISP_IQ_DynamicDpClusterType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DPC_CLUSTER;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.HSV = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HSV] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetHSV(IqCfgHandle hIq, MI_ISP_IQ_HsvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.HSV;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.RGBIR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_RGBIR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetRGBIR(IqCfgHandle hIq, MI_ISP_IQ_RgbirType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.RGBIR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.FPN = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetFPN(IqCfgHandle hIq, MI_ISP_IQ_FpnType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.FPN;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.FPN_CTRL = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_FPN_CTRL] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetFPN_CTRL(IqCfgHandle hIq, MI_ISP_IQ_FpnCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.FPN_CTRL;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.PFC = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_PFC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC(IqCfgHandle hIq, MI_ISP_IQ_PfcType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.PFC;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.COLORTRANS = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_COLORTRANS] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS(IqCfgHandle hIq, MI_ISP_IQ_ColorTransType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.COLORTRANS;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.COLORTRANS_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_COLORTRANS_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetCOLORTRANS_EX(IqCfgHandle hIq, MI_ISP_IQ_CTExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.COLORTRANS_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.HDR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HDR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR(IqCfgHandle hIq, MI_ISP_IQ_HdrType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.HDR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.EFFECT = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_EFFECT] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetEffect(IqCfgHandle hIq, MI_ISP_IQ_EffectType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.EFFECT;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.LSC = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LSC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC(IqCfgHandle hIq, MI_ISP_IQ_LscType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.LSC;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.LSC_CTRL = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_LSC_CTRL] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetLSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_LscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.LSC_CTRL;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ALSC = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC(IqCfgHandle hIq, MI_ISP_IQ_AlscType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ALSC;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ALSC_CTRL = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_CTRL] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_CTRL(IqCfgHandle hIq, MI_ISP_IQ_AlscCtrlType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ALSC_CTRL;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DARK_SHADING = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DARKSHADING] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDKSHAD(IqCfgHandle hIq, MI_ISP_IQ_DarkShadingType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DARK_SHADING;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.R2Y = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_R2Y] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetR2Y(IqCfgHandle hIq, MI_ISP_IQ_R2YType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.R2Y;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.GNR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_GNR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNRLuma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrLumaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.GNR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ALSC_REL = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_REL] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetAlscRel(IqCfgHandle hIq, MI_ISP_IQ_AlscRelType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ALSC_REL;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.SIIR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SIIR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Adv(IqCfgHandle hIq, MI_ISP_IQ_NrChromaAdvType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.SIIR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.XNR = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_XNR] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNRChroma_Pre(IqCfgHandle hIq, MI_ISP_IQ_NrChromaPreType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.XNR;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.PFC_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_PFC_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetPFC_EX(IqCfgHandle hIq, MI_ISP_IQ_PfcExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.PFC_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.HDR_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_HDR_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetHDR_EX(IqCfgHandle hIq, MI_ISP_IQ_HdrExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.HDR_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.SHP_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_SHP_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetSHP_EX(IqCfgHandle hIq, MI_ISP_IQ_SharpnessExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.SHP_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.NR3D_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetNR_3D_EX(IqCfgHandle hIq, MI_ISP_IQ_Nr3dExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.NR3D_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DUMMY = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DUMMY] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY(IqCfgHandle hIq, MI_ISP_IQ_DummyType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DUMMY;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.DUMMY_EX = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_DUMMY_EX] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetDUMMY_EX(IqCfgHandle hIq, MI_ISP_IQ_DummyExType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.DUMMY_EX;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ROI = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ROI] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetROI(IqCfgHandle hIq, MI_ISP_IQ_ROIType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ROI;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.TEMP = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_TEMP] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetTEMP(IqCfgHandle hIq, MI_ISP_IQ_TempType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.TEMP;

    return SUCCESS;
}

inline MS_S32 DrvAlgo_IF_IQ_GetTEMP_INFO(IqCfgHandle hIq, MI_ISP_IQ_TempInfoType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.TEMP_INFO;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.CSA = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_CSA] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetCSA(IqCfgHandle hIq, MI_ISP_IQ_CsaType_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.CSA;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_SetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    pIqHandle->IQAPI20.ALSC_ADJ = *pData;
    pIqHandle->IQAPI20.APITrigger.APICHK[E_API20_ALSC_ADJ] = 1;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_IQ_GetALSC_ADJ(IqCfgHandle hIq, MI_ISP_IQ_ALSC_ADJ_t *pData)
{
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL)
    {
        return ISP_ERR_NULL_HANDLE;
    }

    *pData = pIqHandle->IQAPI20.ALSC_ADJ;

    return SUCCESS;
}

MS_S32 DrvAlgo_IF_CALIv30_OB_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_OBC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_LSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_LSC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_ALSC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_ALSC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_SDC_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_SDC_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv40_AWB_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_AWB_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_FPN_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_FPN_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_CALIv30_NE_CaliApply(IqCfgHandle hIq, void *pData)
{
    MS_S32 ret = SUCCESS;
    iq_handle_t *pIqHandle = (iq_handle_t *)hIq;

    if (pIqHandle == NULL || pData == NULL)
    {
        return ISP_ERR_NULL_PTR;
    }

    ret = pIqHandle->pIQ_API_Cali_NE_Apply(hIq, pData);

    return ret;
}

MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetVersionInfo, pIQHandle, MI_ISP_IQ_VersionInfoType_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetFastMdoe, pIQHandle, MI_ISP_IQ_FastModeType_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetColorToGray, pIQHandle, MI_ISP_IQ_ColorToGrayType_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetContrast, pIQHandle, MI_ISP_IQ_ContrastType_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetBrightness, pIQHandle, MI_ISP_IQ_BrightnessType_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLightness, pIQHandle, MI_ISP_IQ_LightnessType_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetGammaLUT, pIQHandle, MI_ISP_IQ_RgbGammaType_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YuvGammaType_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSaturation, pIQHandle, MI_ISP_IQ_SaturationType_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDefog, pIQHandle, MI_ISP_IQ_DefogType_t);
            break;
        case ID_API_ISP_IQ_CCM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetRGBmatrix, pIQHandle, MI_ISP_IQ_RgbMatrixType_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetFalseColor, pIQHandle, MI_ISP_IQ_FalseColorType_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNR3D, pIQHandle, MI_ISP_IQ_Nr3dType_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRDeSpike, pIQHandle, MI_ISP_IQ_NrDespikeType_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSharpness, pIQHandle, MI_ISP_IQ_SharpnessType_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetCrossTalk, pIQHandle, MI_ISP_IQ_CrosstalkType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetOBC, pIQHandle, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetOBC_P1, pIQHandle, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_WDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR, pIQHandle, MI_ISP_IQ_WdrType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP, pIQHandle, MI_ISP_IQ_DynamicDpType_t);
            break;
        case ID_API_ISP_IQ_HSV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHSV, pIQHandle, MI_ISP_IQ_HsvType_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetRGBIR, pIQHandle, MI_ISP_IQ_RgbirType_t);
            break;
        case ID_API_ISP_IQ_PFC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetPFC, pIQHandle, MI_ISP_IQ_PfcType_t);
            break;
        case ID_API_ISP_IQ_DM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDEMOSAIC, pIQHandle, MI_ISP_IQ_DemosaicType_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetCOLORTRANS, pIQHandle, MI_ISP_IQ_ColorTransType_t);
            break;
        case ID_API_ISP_IQ_HDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHDR, pIQHandle, MI_ISP_IQ_HdrType_t);
            break;
        case ID_API_ISP_IQ_LSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC, pIQHandle, MI_ISP_IQ_LscType_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetMode, pIQHandle, MI_ISP_IQ_ParamMode_e);
            break;
        case ID_API_ISP_IQ_R2Y:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetR2Y, pIQHandle, MI_ISP_IQ_R2YType_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC, pIQHandle, MI_ISP_IQ_AlscType_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetLSC_CTRL, pIQHandle, MI_ISP_IQ_LscCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_CTRL, pIQHandle, MI_ISP_IQ_AlscCtrlType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DynamicDpClusterType_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NrLumaAdvType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NrChromaAdvType_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetPFC_EX, pIQHandle, MI_ISP_IQ_PfcExType_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetHDR_EX, pIQHandle, MI_ISP_IQ_HdrExType_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetSHP_EX, pIQHandle, MI_ISP_IQ_SharpnessExType_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNR_3D_EX, pIQHandle, MI_ISP_IQ_Nr3dExType_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY, pIQHandle, MI_ISP_IQ_DummyType_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDUMMY_EX, pIQHandle, MI_ISP_IQ_DummyExType_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDRCurveFull, pIQHandle, MI_ISP_IQ_WdrCurveFullType_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAdaptiveGamma, pIQHandle, MI_ISP_IQ_AdaptiveGammaType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NrChromaPreType_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetTEMP, pIQHandle, MI_ISP_IQ_TempType_t);
            break;
        case ID_API_ISP_IQ_WDR_NR:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR_NR, pIQHandle, MI_ISP_IQ_WdrNrType_t);
            break;
        case ID_API_ISP_IQ_DARKSHADING:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetDKSHAD, pIQHandle, MI_ISP_IQ_DarkShadingType_t);
            break;
        case ID_API_ISP_IQ_WDR_LTM:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetWDR_LTM, pIQHandle, MI_ISP_IQ_WdrLtmType_t);
            break;
        case ID_API_ISP_IQ_CT_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetCOLORTRANS_EX, pIQHandle, MI_ISP_IQ_CTExType_t);
            break;
        case ID_API_ISP_IQ_ALSC_REL:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAlscRel, pIQHandle, MI_ISP_IQ_AlscRelType_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetALSC_ADJ, pIQHandle, MI_ISP_IQ_ALSC_ADJ_t);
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
        case ID_API_CALIBRATION_30_ApplyOBC:
            ret = DrvAlgo_IF_CALIv30_OB_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplySDC:
            ret = DrvAlgo_IF_CALIv30_SDC_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyALSC:
            ret = DrvAlgo_IF_CALIv30_ALSC_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyFPN:
            ret = DrvAlgo_IF_CALIv30_FPN_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyLSC:
            ret = DrvAlgo_IF_CALIv30_LSC_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_40_ApplyAWB:
            ret = DrvAlgo_IF_CALIv40_AWB_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_CALIBRATION_30_ApplyNE:
            ret = DrvAlgo_IF_CALIv30_NE_CaliApply(pIQHandle, (void *)pData);
            break;
        case ID_API_MAINTOOL_BYPASS:
            ISP_API_CALL(DrvAlgo_IF_IQ_SetAPIBypassMode, pIQHandle, MI_ISP_IQ_ApiBypassType_t);
            break;
        case ID_API_ISP_IQ_FPN:
        case ID_API_ISP_IQ_EFFECT:
        case ID_API_ISP_IQ_CSA:
        case ID_API_ISP_IQ_FPN_CTRL:
        case ID_API_ISP_IQ_ROI:
            ret = ISP_ERR_NOT_SUPPORT;
            break;
        default:
            ret = ISP_ERR_INVALID_ID;
            break;
    }

    return ret;
}

MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData)
{
    MS_S32 ret = SUCCESS;

    switch (nCtlID)
    {
        case ID_API_ISP_IQ_VERSION_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetVersionInfo, pIQHandle, MI_ISP_IQ_VersionInfoType_t);
            break;
        case ID_API_ISP_IQ_PARAM_INIT_STATUS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetParaInitStatus, pIQHandle, MI_ISP_IQ_ParamInitInfoType_t);
            break;
        case ID_API_ISP_IQ_FAST_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetFastMdoe, pIQHandle, MI_ISP_IQ_FastModeType_t);
            break;
        case ID_API_ISP_IQ_COLORTOGRAY:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetColorToGray, pIQHandle, MI_ISP_IQ_ColorToGrayType_t);
            break;
        case ID_API_ISP_IQ_CONTRAST:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetContrast, pIQHandle, MI_ISP_IQ_ContrastType_t);
            break;
        case ID_API_ISP_IQ_BRIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetBrightness, pIQHandle, MI_ISP_IQ_BrightnessType_t);
            break;
        case ID_API_ISP_IQ_LIGHTNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLightness, pIQHandle, MI_ISP_IQ_LightnessType_t);
            break;
        case ID_API_ISP_IQ_RGBGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetGammaLUT, pIQHandle, MI_ISP_IQ_RgbGammaType_t);
            break;
        case ID_API_ISP_IQ_YUVGAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetYUVGammaLUT, pIQHandle, MI_ISP_IQ_YuvGammaType_t);
            break;
        case ID_API_ISP_IQ_SATURATION:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSaturation, pIQHandle, MI_ISP_IQ_SaturationType_t);
            break;
        case ID_API_ISP_IQ_DEFOG:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDefog, pIQHandle, MI_ISP_IQ_DefogType_t);
            break;
        case ID_API_ISP_IQ_CCM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetRGBmatrix, pIQHandle, MI_ISP_IQ_RgbMatrixType_t);
            break;
        case ID_API_ISP_IQ_ANTI_FALSE_COLOR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetFalseColor, pIQHandle, MI_ISP_IQ_FalseColorType_t);
            break;
        case ID_API_ISP_IQ_NR3D:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNR3D, pIQHandle, MI_ISP_IQ_Nr3dType_t);
            break;
        case ID_API_ISP_IQ_NR2D_DESPIKE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRDeSpike, pIQHandle, MI_ISP_IQ_NrDespikeType_t);
            break;
        case ID_API_ISP_IQ_SHARPNESS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSharpness, pIQHandle, MI_ISP_IQ_SharpnessType_t);
            break;
        case ID_API_ISP_IQ_CROSSTALK:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCrossTalk, pIQHandle, MI_ISP_IQ_CrosstalkType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBC, pIQHandle, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_BLACK_LEVEL_P1:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBC_P1, pIQHandle, MI_ISP_IQ_ObcType_t);
            break;
        case ID_API_ISP_IQ_WDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR, pIQHandle, MI_ISP_IQ_WdrType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP, pIQHandle, MI_ISP_IQ_DynamicDpType_t);
            break;
        case ID_API_ISP_IQ_HSV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHSV, pIQHandle, MI_ISP_IQ_HsvType_t);
            break;
        case ID_API_ISP_IQ_RGBIR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetRGBIR, pIQHandle, MI_ISP_IQ_RgbirType_t);
            break;
        case ID_API_ISP_IQ_PFC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetPFC, pIQHandle, MI_ISP_IQ_PfcType_t);
            break;
        case ID_API_ISP_IQ_DM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDEMOSAIC, pIQHandle, MI_ISP_IQ_DemosaicType_t);
            break;
        case ID_API_ISP_IQ_COLOR_TRANSFORM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCOLORTRANS, pIQHandle, MI_ISP_IQ_ColorTransType_t);
            break;
        case ID_API_ISP_IQ_HDR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHDR, pIQHandle, MI_ISP_IQ_HdrType_t);
            break;
        case ID_API_ISP_IQ_LSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC, pIQHandle, MI_ISP_IQ_LscType_t);
            break;
        case ID_API_ISP_IQ_PARAM_MODE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetMode, pIQHandle, MI_ISP_IQ_ParamMode_e);
            break;
        case ID_API_ISP_IQ_OBCCALIB:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetOBCCALIB, pIQHandle, MI_ISP_IQ_Obc4ChType_t);
            break;
        case ID_API_ISP_IQ_R2Y:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetR2Y, pIQHandle, MI_ISP_IQ_R2YType_t);
            break;
        case ID_API_ISP_IQ_ALSC:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC, pIQHandle, MI_ISP_IQ_AlscType_t);
            break;
        case ID_API_ISP_IQ_LSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetLSC_CTRL, pIQHandle, MI_ISP_IQ_LscCtrlType_t);
            break;
        case ID_API_ISP_IQ_ALSC_CTRL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_CTRL, pIQHandle, MI_ISP_IQ_AlscCtrlType_t);
            break;
        case ID_API_ISP_IQ_DEFECT_PIXEL_CLUSTER:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDynamicDP_CLUSTER, pIQHandle, MI_ISP_IQ_DynamicDpClusterType_t);
            break;
        case ID_API_ISP_IQ_QUERY_CCM_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCCMInfo, pIQHandle, MI_ISP_IQ_CcmInfoType_t);
            break;
        case ID_API_ISP_IQ_NR2D_LUMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRLuma_Adv, pIQHandle, MI_ISP_IQ_NrLumaAdvType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_ADV:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Adv, pIQHandle, MI_ISP_IQ_NrChromaAdvType_t);
            break;
        case ID_API_ISP_IQ_PFC_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetPFC_EX, pIQHandle, MI_ISP_IQ_PfcExType_t);
            break;
        case ID_API_ISP_IQ_HDR_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetHDR_EX, pIQHandle, MI_ISP_IQ_HdrExType_t);
            break;
        case ID_API_ISP_IQ_SHP_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetSHP_EX, pIQHandle, MI_ISP_IQ_SharpnessExType_t);
            break;
        case ID_API_ISP_IQ_NR_3D_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNR_3D_EX, pIQHandle, MI_ISP_IQ_Nr3dExType_t);
            break;
        case ID_API_ISP_IQ_DUMMY:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY, pIQHandle, MI_ISP_IQ_DummyType_t);
            break;
        case ID_API_ISP_IQ_DUMMY_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDUMMY_EX, pIQHandle, MI_ISP_IQ_DummyExType_t);
            break;
        case ID_API_ISP_IQ_WDR_FC_CURVE_FULL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDRCurveFull, pIQHandle, MI_ISP_IQ_WdrCurveFullType_t);
            break;
        case ID_API_ISP_IQ_ADAPTIVE_GAMMA:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAdaptiveGamma, pIQHandle, MI_ISP_IQ_AdaptiveGammaType_t);
            break;
        case ID_API_ISP_IQ_NR2D_CHROMA_PRE:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetNRChroma_Pre, pIQHandle, MI_ISP_IQ_NrChromaPreType_t);
            break;
        case ID_API_ISP_IQ_TEMP:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP, pIQHandle, MI_ISP_IQ_TempType_t);
            break;
        case ID_API_ISP_IQ_TEMP_INFO:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetTEMP_INFO, pIQHandle, MI_ISP_IQ_TempInfoType_t);
            break;
        case ID_API_ISP_IQ_WDR_NR:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR_NR, pIQHandle, MI_ISP_IQ_WdrNrType_t);
            break;
        case ID_API_ISP_IQ_DARKSHADING:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetDKSHAD, pIQHandle, MI_ISP_IQ_DarkShadingType_t);
            break;
        case ID_API_ISP_IQ_WDR_LTM:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetWDR_LTM, pIQHandle, MI_ISP_IQ_WdrLtmType_t);
            break;
        case ID_API_ISP_IQ_CT_EX:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetCOLORTRANS_EX, pIQHandle, MI_ISP_IQ_CTExType_t);
            break;
        case ID_API_ISP_IQ_ALSC_REL:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAlscRel, pIQHandle, MI_ISP_IQ_AlscRelType_t);
            break;
        case ID_API_ISP_IQ_ALSC_ADJ:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetALSC_ADJ, pIQHandle, MI_ISP_IQ_ALSC_ADJ_t);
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
        case ID_API_ISP_AF_VERSION_INFO:
            AF_API_CALL(pAF_GetVersionInfo, MI_ISP_AF_VerInfoType_t);
            break;
        case ID_API_MAINTOOL_IQ_INDEX:
            ISP_API_CALL(DrvAlgo_IF_IQ_Getind, pIQHandle, MI_ISP_IQ_Index_e);
            break;
        case ID_API_MAINTOOL_BYPASS:
            ISP_API_CALL(DrvAlgo_IF_IQ_GetAPIBypassMode, pIQHandle, MI_ISP_IQ_ApiBypassType_t);
            break;
        case ID_API_ISP_IQ_FPN:
        case ID_API_ISP_IQ_EFFECT:
        case ID_API_ISP_IQ_CSA:
        case ID_API_ISP_IQ_FPN_CTRL:
        case ID_API_ISP_IQ_ROI:
            ret = ISP_ERR_NOT_SUPPORT;
            break;
        default:
            ret = ISP_ERR_INVALID_ID;
            break;
    }

    return ret;
}

