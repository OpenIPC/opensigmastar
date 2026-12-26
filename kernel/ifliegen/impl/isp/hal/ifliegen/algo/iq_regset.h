#ifndef _IQ_REGSET_H_
#define _IQ_REGSET_H_

typedef struct IqStitchLpfType_s IqStitchLpfType_t;
typedef struct MI_ISP_IQ_AdaptiveGammaType_s MI_ISP_IQ_AdaptiveGammaType_t;
typedef struct MI_ISP_IQ_AiBnrCtrlType_s MI_ISP_IQ_AiBnrCtrlType_t;
typedef struct MI_ISP_IQ_AiBnrExType_s MI_ISP_IQ_AiBnrExType_t;
typedef struct MI_ISP_IQ_AiBnrInfoType_s MI_ISP_IQ_AiBnrInfoType_t;
typedef struct MI_ISP_IQ_AiBnrObcType_s MI_ISP_IQ_AiBnrObcType_t;
typedef struct MI_ISP_IQ_AiBnrType_s MI_ISP_IQ_AiBnrType_t;
typedef struct MI_ISP_IQ_AiWdrCoarseType_s MI_ISP_IQ_AiWdrCoarseType_t;
typedef struct MI_ISP_IQ_AiWdrFineInfoType_s MI_ISP_IQ_AiWdrFineInfoType_t;
typedef struct MI_ISP_IQ_AiWdrFineType_s MI_ISP_IQ_AiWdrFineType_t;
typedef struct MI_ISP_IQ_AlscAdjType_s MI_ISP_IQ_AlscAdjType_t;
typedef struct MI_ISP_IQ_AlscCtrlType_s MI_ISP_IQ_AlscCtrlType_t;
typedef struct MI_ISP_IQ_AlscRelType_s MI_ISP_IQ_AlscRelType_t;
typedef struct MI_ISP_IQ_AlscType_s MI_ISP_IQ_AlscType_t;
typedef struct MI_ISP_IQ_ApiBypassType_s MI_ISP_IQ_ApiBypassType_t;
typedef struct MI_ISP_IQ_AwbAlign_s MI_ISP_IQ_AwbAlign_t;
typedef struct MI_ISP_IQ_BrightnessType_s MI_ISP_IQ_BrightnessType_t;
typedef struct MI_ISP_IQ_CTExType_s MI_ISP_IQ_CTExType_t;
typedef struct MI_ISP_IQ_ColorToGrayType_s MI_ISP_IQ_ColorToGrayType_t;
typedef struct MI_ISP_IQ_ColorTransType_s MI_ISP_IQ_ColorTransType_t;
typedef struct MI_ISP_IQ_ContrastType_s MI_ISP_IQ_ContrastType_t;
typedef struct MI_ISP_IQ_CrosstalkType_s MI_ISP_IQ_CrosstalkType_t;
typedef struct MI_ISP_IQ_CsaType_s MI_ISP_IQ_CsaType_t;
typedef struct MI_ISP_IQ_CustomAiBnrType_s MI_ISP_IQ_CustomAiBnrType_t;
typedef struct MI_ISP_IQ_DarkFrameType_s MI_ISP_IQ_DarkFrameType_t;
typedef struct MI_ISP_IQ_DarkShadingType_s MI_ISP_IQ_DarkShadingType_t;
typedef struct MI_ISP_IQ_DefogInfoType_s MI_ISP_IQ_DefogInfoType_t;
typedef struct MI_ISP_IQ_DefogType_s MI_ISP_IQ_DefogType_t;
typedef struct MI_ISP_IQ_DemosaicType_s MI_ISP_IQ_DemosaicType_t;
typedef struct MI_ISP_IQ_DobcType_s MI_ISP_IQ_DobcType_t;
typedef struct MI_ISP_IQ_DummyExType_s MI_ISP_IQ_DummyExType_t;
typedef struct MI_ISP_IQ_DummyType_s MI_ISP_IQ_DummyType_t;
typedef struct MI_ISP_IQ_DynamicDpClusterType_s MI_ISP_IQ_DynamicDpClusterType_t;
typedef struct MI_ISP_IQ_DynamicDpType_s MI_ISP_IQ_DynamicDpType_t;
typedef struct MI_ISP_IQ_EffectType_s MI_ISP_IQ_EffectType_t;
typedef struct MI_ISP_IQ_FalseColorType_s MI_ISP_IQ_FalseColorType_t;
typedef struct MI_ISP_IQ_FpnCtrlType_s MI_ISP_IQ_FpnCtrlType_t;
typedef struct MI_ISP_IQ_FpnType_s MI_ISP_IQ_FpnType_t;
typedef struct MI_ISP_IQ_HdrExType_s MI_ISP_IQ_HdrExType_t;
typedef struct MI_ISP_IQ_HdrType_s MI_ISP_IQ_HdrType_t;
typedef struct MI_ISP_IQ_HsvType_s MI_ISP_IQ_HsvType_t;
typedef struct MI_ISP_IQ_HueType_s MI_ISP_IQ_HueType_t;
typedef struct MI_ISP_IQ_LightnessType_s MI_ISP_IQ_LightnessType_t;
typedef struct MI_ISP_IQ_LscCtrlType_s MI_ISP_IQ_LscCtrlType_t;
typedef struct MI_ISP_IQ_LscType_s MI_ISP_IQ_LscType_t;
typedef struct MI_ISP_IQ_Nr3dExType_s MI_ISP_IQ_Nr3dExType_t;
typedef struct MI_ISP_IQ_Nr3dP1Type_s MI_ISP_IQ_Nr3dP1Type_t;
typedef struct MI_ISP_IQ_Nr3dType_s MI_ISP_IQ_Nr3dType_t;
typedef struct MI_ISP_IQ_NrChromaAdvType_s MI_ISP_IQ_NrChromaAdvType_t;
typedef struct MI_ISP_IQ_NrChromaPreType_s MI_ISP_IQ_NrChromaPreType_t;
typedef struct MI_ISP_IQ_NrChromaType_s MI_ISP_IQ_NrChromaType_t;
typedef struct MI_ISP_IQ_NrDespikeType_s MI_ISP_IQ_NrDespikeType_t;
typedef struct MI_ISP_IQ_NrLumaAdvType_s MI_ISP_IQ_NrLumaAdvType_t;
typedef struct MI_ISP_IQ_NrLumaType_s MI_ISP_IQ_NrLumaType_t;
typedef struct MI_ISP_IQ_ObcType_s MI_ISP_IQ_ObcType_t;
typedef struct MI_ISP_IQ_PfcExType_s MI_ISP_IQ_PfcExType_t;
typedef struct MI_ISP_IQ_PfcType_s MI_ISP_IQ_PfcType_t;
typedef struct MI_ISP_IQ_R2YType_s MI_ISP_IQ_R2YType_t;
typedef struct MI_ISP_IQ_ROIType_s MI_ISP_IQ_ROIType_t;
typedef struct MI_ISP_IQ_RgbGammaType_s MI_ISP_IQ_RgbGammaType_t;
typedef struct MI_ISP_IQ_RgbMatrixType_s MI_ISP_IQ_RgbMatrixType_t;
typedef struct MI_ISP_IQ_RgbirType_s MI_ISP_IQ_RgbirType_t;
typedef struct MI_ISP_IQ_STITCH_LPF_TYPE_s MI_ISP_IQ_STITCH_LPF_TYPE_t;
typedef struct MI_ISP_IQ_SaturationType_s MI_ISP_IQ_SaturationType_t;
typedef struct MI_ISP_IQ_SharpnessExType_s MI_ISP_IQ_SharpnessExType_t;
typedef struct MI_ISP_IQ_SharpnessType_s MI_ISP_IQ_SharpnessType_t;
typedef struct MI_ISP_IQ_SysMcnrMemoryType_s MI_ISP_IQ_SysMcnrMemoryType_t;
typedef struct MI_ISP_IQ_TempInfoType_s MI_ISP_IQ_TempInfoType_t;
typedef struct MI_ISP_IQ_TempType_s MI_ISP_IQ_TempType_t;
typedef struct MI_ISP_IQ_ThermalIRType_s MI_ISP_IQ_ThermalIRType_t;
typedef struct MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_s MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t;
typedef struct MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_s MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t;
typedef struct MI_ISP_IQ_WDRCurveParam_TYPE_s MI_ISP_IQ_WDRCurveParam_TYPE_t;
typedef struct MI_ISP_IQ_WdrCurveAdvType_s MI_ISP_IQ_WdrCurveAdvType_t;
typedef struct MI_ISP_IQ_WdrCurveFullType_s MI_ISP_IQ_WdrCurveFullType_t;
typedef struct MI_ISP_IQ_WdrLceType_s MI_ISP_IQ_WdrLceType_t;
typedef struct MI_ISP_IQ_WdrLtmType_s MI_ISP_IQ_WdrLtmType_t;
typedef struct MI_ISP_IQ_WdrNrType_s MI_ISP_IQ_WdrNrType_t;
typedef struct MI_ISP_IQ_WdrType_s MI_ISP_IQ_WdrType_t;
typedef struct MI_ISP_IQ_YclpfType_s MI_ISP_IQ_YclpfType_t;
typedef struct MI_ISP_IQ_YuvGammaType_s MI_ISP_IQ_YuvGammaType_t;
typedef struct IQ_REGSET_HANDLE_s iq_handle_t;

#include "iq_struct.h"
#include "iq_utility.h"
#include "isp_3a_if.h"
#include "ispalgo_types.h"
#include "mhal_common.h"
#include "mi_isp_iq_datatype.h"
#include "sgs_isp_general.h"

typedef enum
{
    E_DECOMP = 0,
    E_BNR = 1,
    E_NR3D = 2,
    E_NR3D_P1 = 3,
    E_FPN = 4,
    E_FPN_P1 = 5,
    E_OBC = 6,
    E_OBC_P1 = 7,
    E_GAMA_16TO16_ISP = 8,
    E_GAMA_C2C_P1_ISP = 9,
    E_LSC = 10,
    E_LSC_P1 = 11,
    E_ALSC = 12,
    E_ALSC_P1 = 13,
    E_HDR = 14,
    E_GAMA_16TO12 = 15,
    E_DPC = 16,
    E_GE = 17,
    E_ANTICT = 18,
    E_RGBIR = 19,
    E_GAMA_12TO16 = 20,
    E_WDRLOC = 21,
    E_SPIKENR = 22,
    E_SDC = 23,
    E_DM = 24,
    E_CCM = 25,
    E_HSV = 26,
    E_GAMA_C2A_ISP = 27,
    E_R2Y = 28,
    E_NLM = 29,
    E_XNR = 30,
    E_YEE = 31,
    E_SIIR = 32,
    E_ACLUT = 33,
    E_PFC = 34,
    E_GNR = 35,
    E_UVM = 36,
    E_WDRGBL = 37,
    E_LCE = 38,
    E_DLC = 39,
    E_UVC = 40,
    E_IXC = 41,
    E_FCC = 42,
    E_ACK = 43,
    E_ADJUV = 44,
    E_MXNR = 45,
    E_YUVGAMA = 46,
    E_YCUVM10 = 47,
    E_COLORTRANS = 48,
    E_ITP = 49,
    E_IQINFO = 50,
    E_SHOWLUT = 51,
    E_INDTBL = 52,
    E_TEMPTURE = 53,
    E_PARAINTER = 54,
    E_EFFECT = 55,
    E_DUMMY = 56,
    E_YEE1 = 57,
    E_DARK_SHADING = 58,
    E_YC_CT = 59,
    E_ROI = 60,
    E_DEFOG = 61,
    E_OBC_P2 = 62,
    E_LOG = 63,
    E_DOBC = 64,
    E_STITCH_LPF = 65,
    E_OGO = 66,
    E_AIBNR = 67,
    E_DECOMP_P1 = 68,
    E_BLKMAX = 69,
} IQ_BLK_ENUM;

typedef enum
{
    E_ISO_IND0 = 0,
    E_ISO_IND1 = 1,
    E_ISO_IND2 = 2,
    E_ISO_IND3 = 3,
    E_ISO_IND4 = 4,
    E_ISO_IND5 = 5,
    E_ISO_IND6 = 6,
    E_ISO_IND7 = 7,
    E_ISO_IND8 = 8,
    E_ISO_IND9 = 9,
    E_ISO_IND10 = 10,
    E_ISO_IND11 = 11,
    E_ISO_IND12 = 12,
    E_ISO_IND13 = 13,
    E_ISO_IND14 = 14,
    E_ISO_IND15 = 15,
    E_ISO_INDMAX = 16,
} IQ_ISO;

typedef enum
{
    E_IQ_ORIT_M0F0R0 = 0,
    E_IQ_ORIT_M1F0R0 = 1,
    E_IQ_ORIT_M0F1R0 = 2,
    E_IQ_ORIT_M1F1R0 = 3,
    E_IQ_ORIT_M0F0R1 = 4,
    E_IQ_ORIT_M1F0R1 = 5,
    E_IQ_ORIT_M0F1R1 = 6,
    E_IQ_ORIT_M1F1R1 = 7,
} IQ_ORIT;

typedef struct
{
    MS_U16 chip_version;
    MS_U8 IRISOTbl[16][16];
    MS_U32 GainTbl0[16];
    MS_U32 GainTbl1[16];
    MS_U8 Use_extend_iso_ind;
    MS_U8 present_ind;
    IQ_INIT_CFG IQ_INIT[1];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_DECOMP_P1_CFG IQ_DECOMP_P1[1];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_FPN_CFG IQ_FPN[16];
    IQ_FPN_P1_CFG IQ_FPN_P1[16];
    IQ_AIBNR_CFG IQ_AIBNR[16];
    IQ_DOBC_CFG IQ_DOBC[16];
    IQ_OGO_CFG IQ_OGO[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_LOG_CFG IQ_LOG[16];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SPIKENR_CFG IQ_SPIKENR[16];
    IQ_SDC_CFG IQ_SDC[1];
    IQ_DM_CFG IQ_DM[16];
    IQ_CCM_CFG IQ_CCM[16];
    IQ_HSV_CFG IQ_HSV[16];
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP[16];
    IQ_R2Y_CFG IQ_R2Y[1];
    IQ_XNR_CFG IQ_XNR[16];
    IQ_YEE_CFG IQ_YEE[16];
    IQ_YEE1_CFG IQ_YEE1[16];
    IQ_DARK_SHADING_CFG IQ_DARK_SHADING[1];
    IQ_SIIR_CFG IQ_SIIR[16];
    IQ_PFC_CFG IQ_PFC[16];
    IQ_GNR_CFG IQ_GNR[16];
    IQ_ADJUV_CFG IQ_ADJUV[16];
    IQ_YUVGAMA_CFG IQ_YUVGAMA[16];
    IQ_YCUVM10_CFG IQ_YCUVM10[16];
    IQ_COLORTRANS_CFG IQ_COLORTRANS[1];
    IQ_YC_CT_CFG IQ_YC_CT[1];
    IQ_DEFOG_CFG IQ_DEFOG[16];
} SGS_IQ;

typedef struct
{
    MS_U16 chip_version;
    MS_U32 GainTbl;
    IQ_DECOMP_CFG IQ_DECOMP;
    IQ_DECOMP_P1_CFG IQ_DECOMP_P1;
    IQ_NR3D_CFG IQ_NR3D;
    IQ_FPN_CFG IQ_FPN;
    IQ_FPN_P1_CFG IQ_FPN_P1;
    IQ_AIBNR_CFG IQ_AIBNR;
    IQ_OGO_CFG IQ_OGO;
    IQ_DOBC_CFG IQ_DOBC;
    IQ_OBC_P1_CFG IQ_OBC_P1;
    IQ_LSC_CFG IQ_LSC;
    IQ_ALSC_CFG IQ_ALSC;
    IQ_HDR_CFG IQ_HDR;
    IQ_LOG_CFG IQ_LOG;
    IQ_DPC_CFG IQ_DPC;
    IQ_ANTICT_CFG IQ_ANTICT;
    IQ_RGBIR_CFG IQ_RGBIR;
    IQ_WDRLOC_CFG IQ_WDRLOC;
    IQ_SPIKENR_CFG IQ_SPIKENR;
    IQ_SDC_CFG IQ_SDC;
    IQ_DM_CFG IQ_DM;
    IQ_CCM_CFG IQ_CCM;
    IQ_HSV_CFG IQ_HSV;
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP;
    IQ_R2Y_CFG IQ_R2Y;
    IQ_XNR_CFG IQ_XNR;
    IQ_YEE_CFG IQ_YEE;
    IQ_YEE1_CFG IQ_YEE1;
    IQ_DARK_SHADING_CFG IQ_DARK_SHADING;
    IQ_SIIR_CFG IQ_SIIR;
    IQ_PFC_CFG IQ_PFC;
    IQ_GNR_CFG IQ_GNR;
    IQ_ADJUV_CFG IQ_ADJUV;
    IQ_YUVGAMA_CFG IQ_YUVGAMA;
    IQ_YCUVM10_CFG IQ_YCUVM10;
    IQ_COLORTRANS_CFG IQ_COLORTRANS;
    IQ_YC_CT_CFG IQ_YC_CT;
    IQ_DEFOG_CFG IQ_DEFOG;
} SGS_IQ_SUB;

typedef struct
{
    MS_U32 IQ_LEV_BRI[16];
    MS_U32 IQ_LEV_LIG[16];
    MS_U32 IQ_LEV_CST[16];
    MS_U8 IQ_CCM_CCMSat[16];
    IQ_HSV_CFG IQ_HSV_UnitCCM[16];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_DECOMP_P1_CFG IQ_DECOMP_P1[1];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_FPN_CFG IQ_FPN[16];
    IQ_FPN_P1_CFG IQ_FPN_P1[16];
    IQ_DOBC_CFG IQ_DOBC[16];
    IQ_OGO_CFG IQ_OGO[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_AIBNR_CFG IQ_AIBNR[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SPIKENR_CFG IQ_SPIKENR[16];
    IQ_SDC_CFG IQ_SDC[1];
    IQ_DM_CFG IQ_DM[16];
    IQ_CCM_CFG IQ_CCM[16];
    IQ_HSV_CFG IQ_HSV[16];
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP[16];
    IQ_R2Y_CFG IQ_R2Y[1];
    IQ_XNR_CFG IQ_XNR[16];
    IQ_YEE_CFG IQ_YEE[16];
    IQ_YEE1_CFG IQ_YEE1[16];
    IQ_DARK_SHADING_CFG IQ_DARK_SHADING[1];
    IQ_SIIR_CFG IQ_SIIR[16];
    IQ_PFC_CFG IQ_PFC[16];
    IQ_GNR_CFG IQ_GNR[16];
    IQ_ADJUV_CFG IQ_ADJUV[16];
    IQ_YUVGAMA_CFG IQ_YUVGAMA[16];
    IQ_YCUVM10_CFG IQ_YCUVM10[16];
    IQ_COLORTRANS_CFG IQ_COLORTRANS[1];
    IQ_YC_CT_CFG IQ_YC_CT[1];
    IQ_DEFOG_CFG IQ_DEFOG[16];
    IQ_LOG_CFG IQ_LOG[1];
} API20_IQ_CFG;

typedef struct
{
    MS_U32 APICHK[82];
} IQAPI20_TRIGGER;

typedef struct
{
    MS_U32 BypassCHK[82];
} IQAPI_BYPASS;

typedef struct
{
    MS_U8 uEnable_pre;
    MS_U8 uGrayToColor;
    MS_U8 uColorToGray;
    MS_U8 uKeepColor;
    MS_U8 uKeepGray;
} IQAPI20_CTG_FLAG;

typedef struct
{
    MI_ISP_IQ_DemosaicType_t DM;
    MI_ISP_IQ_NrDespikeType_t NRDeSpike;
    MI_ISP_IQ_NrLumaType_t NRNlm;
    MI_ISP_IQ_NrLumaAdvType_t GNR;
    MI_ISP_IQ_Nr3dType_t NR3D;
    MI_ISP_IQ_Nr3dExType_t NR3D_EX;
    MI_ISP_IQ_Nr3dP1Type_t NR3D_P1;
    MI_ISP_IQ_RgbMatrixType_t CCM;
    MI_ISP_IQ_SaturationType_t SAT;
    MI_ISP_IQ_HueType_t HUE;
    MI_ISP_IQ_DobcType_t DOBC;
    MI_ISP_IQ_ObcType_t OBC;
    MI_ISP_IQ_ObcType_t OBC_P1;
    MI_ISP_IQ_ObcType_t OBC_P2;
    MI_ISP_IQ_FalseColorType_t FCOLOR;
    MI_ISP_IQ_CrosstalkType_t CR;
    MI_ISP_IQ_SharpnessType_t SHP;
    MI_ISP_IQ_SharpnessExType_t SHP_EX;
    MI_ISP_IQ_DarkShadingType_t DARK_SHADING;
    MI_ISP_IQ_BrightnessType_t BRI;
    MI_ISP_IQ_LightnessType_t LIG;
    MI_ISP_IQ_ContrastType_t CST;
    MI_ISP_IQ_RgbGammaType_t GMA;
    MI_ISP_IQ_YuvGammaType_t YUVGMA;
    MI_ISP_IQ_AdaptiveGammaType_t ADAPT_GMA;
    MI_ISP_IQ_ColorToGrayType_t CTG;
    MI_ISP_IQ_DynamicDpType_t DPC;
    MI_ISP_IQ_DynamicDpClusterType_t DPC_CLUSTER;
    MI_ISP_IQ_HsvType_t HSV;
    MI_ISP_IQ_WdrType_t WDR;
    MI_ISP_IQ_WdrLtmType_t WDR_LTM;
    MI_ISP_IQ_WdrNrType_t WDR_NR;
    MI_ISP_IQ_WdrCurveAdvType_t WDRCurveAdv;
    MI_ISP_IQ_WdrCurveFullType_t WDRCurveFull;
    MI_ISP_IQ_AiWdrFineType_t AIWDR_FINE;
    MI_ISP_IQ_AiWdrCoarseType_t AIWDR_COARSE;
    MI_ISP_IQ_RgbirType_t RGBIR;
    MI_ISP_IQ_FpnType_t FPN;
    MI_ISP_IQ_FpnType_t FPN_P1;
    MI_ISP_IQ_FpnCtrlType_t FPN_CTRL;
    MI_ISP_IQ_FpnCtrlType_t FPN_P1_CTRL;
    MI_ISP_IQ_DarkFrameType_t DARK_FRAME;
    MI_ISP_IQ_PfcType_t PFC;
    MI_ISP_IQ_PfcExType_t PFC_EX;
    MI_ISP_IQ_DefogType_t DEFOG;
    MI_ISP_IQ_DefogInfoType_t DEFOG_INFO;
    MI_ISP_IQ_NrChromaType_t MXNR;
    MI_ISP_IQ_NrChromaAdvType_t SIIR;
    MI_ISP_IQ_NrChromaPreType_t XNR;
    MI_ISP_IQ_R2YType_t R2Y;
    MI_ISP_IQ_ColorTransType_t COLORTRANS;
    MI_ISP_IQ_HdrType_t HDR;
    MI_ISP_IQ_HdrExType_t HDR_EX;
    MI_ISP_IQ_LscType_t LSC;
    MI_ISP_IQ_LscCtrlType_t LSC_CTRL;
    MI_ISP_IQ_AlscType_t ALSC;
    MI_ISP_IQ_AlscCtrlType_t ALSC_CTRL;
    MI_ISP_IQ_AlscRelType_t ALSC_REL;
    MI_ISP_IQ_EffectType_t EFFECT;
    MI_ISP_IQ_ApiBypassType_t BYPASSMODE;
    MI_ISP_IQ_SysMcnrMemoryType_t SYS_MCNR;
    MI_ISP_IQ_DummyType_t DUMMY;
    MI_ISP_IQ_DummyExType_t DUMMY_EX;
    MI_ISP_IQ_TempType_t TEMP;
    MI_ISP_IQ_TempInfoType_t TEMP_INFO;
    MI_ISP_IQ_CsaType_t CSA;
    MI_ISP_IQ_WdrLceType_t WDR_LCE;
    MI_ISP_IQ_YclpfType_t YCLPF;
    MI_ISP_IQ_CTExType_t COLORTRANS_EX;
    MI_ISP_IQ_ROIType_t ROI;
    MI_ISP_IQ_AlscAdjType_t ALSC_ADJ;
    MI_ISP_IQ_ThermalIRType_t ThermalIR;
    MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t WDRCurveAlignHDRtoLDR;
    MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t WDRCurveAlignLDRtoHDR;
    MI_ISP_IQ_STITCH_LPF_TYPE_t STITCH;
    MI_ISP_IQ_WDRCurveParam_TYPE_t WDRCurveParam;
    MI_ISP_IQ_AwbAlign_t AWBALIGN;
    MI_ISP_IQ_AiBnrType_t AIBNR;
    MI_ISP_IQ_AiBnrExType_t AIBNR_EX;
    MI_ISP_IQ_AiBnrInfoType_t AIBNR_INFO;
    MI_ISP_IQ_AiBnrCtrlType_t AIBNR_CTRL;
    MI_ISP_IQ_AiWdrFineInfoType_t AIWDR_FINE_INFO;
    MI_ISP_IQ_AiBnrObcType_t AIBNR_OBC;
    MI_ISP_IQ_CustomAiBnrType_t AIBNR_CUST_PARAM;
    IQAPI20_TRIGGER APITrigger;
    IQAPI_BYPASS BYPASS;
    IQAPI20_CTG_FLAG CTG_Flag;
    MS_U8 u8LevelDefStr[17][4];
    MS_U8 u8CoaseTMDefStr[17][4];
    MS_U16 u16FineTMDefStr[17][4];
} IQAPI20_t;

typedef enum
{
    E_IQ_PMOD_NOR = 0,
    E_IQ_PMOD_NIG = 1,
    E_IQ_PMOD_MAX = 2,
} IQ_PARA_MODE;

typedef enum
{
    E_IQ_API_10 = 0,
    E_IQ_API_20 = 1,
    E_IQ_API_MAX = 2,
} IQ_API_MODE;

typedef struct
{
    MS_U8 (*IRISOTbl)[16];
    MS_U32 *GainTbl;
    MS_U32 iq_ind_now;
    MS_U32 iq_step_now;
    MS_U32 iq_ind_past1;
    MS_U32 ir_ind_now;
    MS_U32 iso_ind_now;
    MS_U32 iriso_ind_now;
    MS_U32 cct_ind_now;
    MS_U32 cct_ind_alsc_pre;
    MS_U32 cct_ind_alsc_now;
    MS_U32 cct_pre;
    MS_U32 cct_smo;
    MS_U32 cct_now;
    MS_U32 cct_now_WB;
    MS_U32 cct_thr[16];
    MS_U32 cct_thr_alsc[3];
    MS_U32 cct_indm[16];
    MS_U32 cct_newLow;
    MS_S32 cct_smooth[32];
    MS_BOOL cct_doCheck;
    MS_BOOL cct_CheckDn;
    MS_U8 fog_th[16];
    MS_U8 fog_th_now;
    MS_U8 fog_th_past;
    MS_U8 fog_indx;
    MS_U8 fog_indx_past;
    MS_U32 AEGain_past1;
    MS_U32 AEGain_now;
    MS_U16 IRRef;
    MS_U32 IQ_OpMode;
    MS_BOOL IQ_FastMode;
    MS_U8 ForceISO;
    MS_U8 ForceISOind;
    MS_U8 ForceTrig;
    MS_U8 ForceTrigId;
    MS_U32 WDRSmooth;
    IQ_PARA_MODE IQ_ParaMode;
    IQ_API_MODE IQ_ApiMode;
} IQ_AAA_INFO;

typedef struct
{
    IQ_ITP_CFG interEn;
    MS_U32 inter3a;
    MS_U32 inter3a_step;
} IQPARA_INTERP;

typedef enum
{
    E_IQ_OP_RUN = 0,
    E_IQ_OP_TUN = 1,
    E_IQ_OP_API10 = 2,
    E_IQ_OP_API20 = 3,
    E_IQ_OP_STOP = 4,
} IQ_OP;

typedef enum
{
    E_IQ_IP_TRIG_KEEP = 0,
    E_IQ_IP_TRIG_ALL = 1,
    E_IQ_IP_TRIG_ISO = 2,
    E_IQ_IP_TRIG_CCT = 4,
    E_IQ_IP_TRIG_SEL = 8,
    E_IQ_IP_TRIG_API = 16,
    E_IQ_IP_TRIG_INIT = 32,
    E_IQ_IP_TRIG_FROCE = 64,
    E_IQ_IP_TRIG_MAX = 65,
} IQ_TG;

typedef struct
{
    MS_U8 cal_motion_gain[16][12];
    MS_U8 cal_motion_th[16][12];
} ISPNoiseEst_t;

typedef struct
{
    MS_U16 CstMAXI3[256];
    MS_U16 CstMINI3[256];
} GAMA_C2A_API_BUFFER;

typedef struct
{
    MS_BOOL bIsApplied;
    MS_U8 uBrightnessCaliMode;
    MS_U32 u32RRatio;
    MS_U32 u32GRatio;
    MS_U32 u32BRatio;
} AWB_CALI_DATA;

typedef enum
{
    E_IQ_LOG_MODE_DISABLE = 0,
    E_IQ_LOG_MODE_TRUNCATE_ALL = 1,
    E_IQ_LOG_MODE_NORMALIZE_ALL = 2,
    E_IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE = 3,
    E_IQ_LOG_MODE_MAX = 4,
} IQ_LOG_MODE;

typedef int (*IQ_GET_IQ_VERSION)(struct IQ_REGSET_HANDLE_s *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef int (*IQ_SET_IQ_VERSION)(struct IQ_REGSET_HANDLE_s *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef int (*IQ_GET_IQ_PARA_INIT_STATUS)(struct IQ_REGSET_HANDLE_s *, MS_BOOL *);

typedef int (*IQ_GET_ISO_IND)(struct IQ_REGSET_HANDLE_s *, IQ_ISO *);

typedef int (*IQ_TRIGGER)(struct IQ_REGSET_HANDLE_s *, MS_U8, MS_U8);

typedef int (*IQ_SET_PARA_MODE)(struct IQ_REGSET_HANDLE_s *, IQ_PARA_MODE *);

typedef int (*IQ_GET_PARA_MODE)(struct IQ_REGSET_HANDLE_s *, IQ_PARA_MODE *);

typedef int (*IQ_SET_FAST_MODE)(struct IQ_REGSET_HANDLE_s *, MS_BOOL *);

typedef int (*IQ_GET_FAST_MODE)(struct IQ_REGSET_HANDLE_s *, MS_BOOL *);

typedef int (*IQ_SET_MIRROR_FLIP)(struct IQ_REGSET_HANDLE_s *, char);

typedef int (*IQ_CALI_OBC_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_ALSC_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_LSC_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_SDC_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_AWB_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_NE_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_AIBNR_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

typedef int (*IQ_CALI_FPN_APPLY)(struct IQ_REGSET_HANDLE_s *, void *, MS_U32);

struct IQ_REGSET_HANDLE_s
{
    SGS_IQ iq;
    SGS_IQ_SUB iq_sub;
    API20_IQ_CFG iq_api20;
    IQAPI20_t IQAPI20;
    IQ_AAA_INFO iq_info3a;
    IQPARA_INTERP iq_interp;
    IqInput_t *IqInput;
    IqStitchInput_t *IqStitchInput;
    DrvIspShd_t *IspRegShd;
    DrvMloadShd_t *MloadShd;
    ISP_CFG_BUF_HANDLE IqDbgBuf;
    IQ_GET_IQ_VERSION pIQ_GetIQVersion;
    IQ_SET_IQ_VERSION pIQ_SetIQVersion;
    IQ_GET_IQ_PARA_INIT_STATUS pIQ_GetIQParaInitStatus;
    IQ_GET_ISO_IND pIQ_GetIsoInd;
    IQ_TRIGGER pIQ_IQTrigger;
    IQ_SET_PARA_MODE pIQ_SetParaMode;
    IQ_GET_PARA_MODE pIQ_GetParaMode;
    IQ_SET_FAST_MODE pIQ_SetFastMode;
    IQ_GET_FAST_MODE pIQ_GetFastMode;
    IQ_SET_MIRROR_FLIP pIQ_SetMirrorFlip;
    IQ_CALI_OBC_APPLY pIQ_API_Cali_OBC_Apply;
    IQ_CALI_ALSC_APPLY pIQ_API_Cali_ALSC_Apply;
    IQ_CALI_LSC_APPLY pIQ_API_Cali_LSC_Apply;
    IQ_CALI_SDC_APPLY pIQ_API_Cali_SDC_Apply;
    IQ_CALI_AWB_APPLY pIQ_API_Cali_AWB_Apply;
    IQ_CALI_NE_APPLY pIQ_API_Cali_NE_Apply;
    IQ_CALI_AIBNR_APPLY pIQ_API_Cali_AIBNR_Apply;
    IQ_CALI_FPN_APPLY pIQ_API_Cali_FPN_Apply;
    MS_BOOL bAIBNR_INFO_Changed;
    MS_U8 uAIBNR_KSCurveIndex_Pre;
    IQ_OP iq_op;
    ISPNoiseEst_t ne0;
    GAMA_C2A_API_BUFFER GAMA_BUFF;
    MS_U8 *pInter;
    MS_U8 *pCfgdata;
    IQ_PARA_CODE doIP[69];
    MS_U8 doALL[69];
    MS_U8 doISO[69];
    MS_U8 doCCT[69];
    MS_U8 doALLCnt;
    MS_U8 doISOCnt;
    MS_U8 doCCTCnt;
    IQ_EN doIPEn[69];
    MS_U8 doIP1st[69];
    IQ_OP doIPMode[69];
    IQ_EN doIPForce[69];
    IQ_TG doIPTrig[69];
    MS_U32 doIPStatus[69];
    IQ_EN doIPInterp[1425];
    IQ_ORIT orit_cur;
    IQ_ORIT orit_pre;
    IQ_EN IspRotate_En;
    MS_U16 InputWidth_pre;
    MS_U16 InputHeight_pre;
    MS_U32 frameCnt;
    MS_U32 PreTotalGain;
    MS_U32 PreShutter;
    MS_S32 PreBV;
    IQ_EN bCheckISPInit;
    MS_U8 *pColorToGrayFlag;
    MS_U8 *pGrayToColorFlag;
    MS_U16 GammaIn[16];
    MS_U16 GammaOut[16];
    MS_U8 uALSCTblW;
    MS_U8 uALSCTblH;
    MS_U16 IQ_Debug_Log_ID;
    MS_U16 IQ_Debug_Log_ID_pre;
    MS_U8 ChipTemp_pre;
    MS_U8 ChipTemp_ind_now;
    MS_U8 ChipTemp_ind_L;
    MS_U16 *pBlkDC;
    MS_U16 *pBlkDR;
    MS_U16 *pBlkMeanDC;
    MS_U16 *pBlkMean;
    MS_U16 *m_pDC;
    MS_U16 *m_pDR;
    MS_U16 *m_pDM;
    MS_U16 *pBlkVar;
    MS_U16 *fog_hist;
    IQ_EN NR3D_CALI_NE_ENABLE;
    IQ_EN NR3D_CALI_NE_LOADED;
    MS_BOOL bIsRetrigger;
    MS_BOOL bIsYEEDbg;
    MS_BOOL bIsHSVDbg;
    MS_U32 VerInfo_Vendor;
    MS_U8 uAIBNRDbg;
    MS_U16 bg1_boxnum;
    MS_U16 bg2_ly2boxnum;
    MS_U16 bg2_ly3boxnum;
    MS_U8 *pISPPosition;
    AWB_CALI_DATA AWBCalidata;
    MS_U16 u2WDRCurveSkipCnt;
    MS_U16 u2WDRStrIncreaseCnt;
    MS_U16 u2WDRKeepLocalStr;
    MS_BOOL bIsUpdateHDRRatio;
    MS_U32 u4CurHDRRatioVal[2];
    MS_U32 u4PreHDRRatioVal[2];
    MS_U32 u4CurTotalHDRRatioVal;
    MS_U32 u4KeepTotalHDRRatioVal;
    MS_U16 u2HDRStrIncreaseCnt;
    MS_U16 u2HDRStrDecreaseCnt;
    MS_U8 uWDRBg1NumW;
    MS_U8 uWDRBg1NumH;
    MS_U8 uWDRBg2Ly2NumW;
    MS_U8 uWDRBg2Ly2NumH;
    MS_U8 uWDRBg2Ly3NumW;
    MS_U8 uWDRBg2Ly3NumH;
    IqStitchLpfType_t StitchParam;
    MS_U16 u16AIBNR_OB_OFST;
    MS_U32 nIspPreGain_past;
    MS_U32 nPreGain;
    MS_U32 nPostGain;
    MS_U32 YEE_FLT[81];
    MS_BOOL YEE_Copied;
    IQ_LOG_MODE uLogOutputMode;
    MS_U8 uEnLogDebugMsg;
    MS_U8 uNEHdrIsoIndexEn;
    MS_S16 u2LogOutputRatioBase;
    MS_U8 uEnInsideWDRCurve2;
    MS_U8 uFCurveSmoEnInit;
    MS_U8 uFCurveSmoVaildP2;
    MS_U8 uFCurveSmoIndexP0;
    MS_U8 uFCurveSmoIndexP1;
    MS_U8 uFCurveSmoIndexP2;
    MS_U32 u4FCurveMaxRatio;
    MS_U32 nTotalGain_past;
    MS_U32 nIspGain_past;
    MS_U32 nIspGainHDR_past;
    MS_U32 nShutter_past;
    IQ_EN bYUVGammaEnInit;
    MS_BOOL bEnTNRIncrease;
    MS_BOOL bEnTNRIncreaseDebugMsg;
    MS_S8 uTNRIncreaseCnt;
    MS_S8 uTNRIncreaseCntThr;
    MS_S8 uTNRMotLutIncreaseCnt;
    MS_S8 uTNRMotLutIncreaseCntThr;
    MS_U8 uTNRMotLutIdx;
    MS_S8 uHistwM2SSmoCnt;
    MS_U32 u4HistwM2S[16];
    MS_U32 u4WDRCurveKeepLuma;
    INTP_LUT_IQ strWDRCurveKeepLumaLUT;
    INTP_LUT_IQ strWDRCurveKeepLumaInitLUT;
    MS_U8 D3DCount;
    MS_U8 D3DCounterThr;
    MS_U8 uEnWBGCheckTNRReconverge;
    MS_S32 D3DPercentValue;
    MS_S32 D3DPercentLUTInit[16];
    MS_S32 D3DPercentLUT[16];
    MS_U16 AwbStableRGain;
    MS_U16 AwbStableGGain;
    MS_U16 AwbStableBGain;
    MS_U32 IP2API[69][3];
    IQ_AUTOSHADING_CTRL ALSC_adj;
    IQ_AUTOSHADING R_V[64];
    IQ_AUTOSHADING B_V[64];
    IQ_AUTOSHADING R_H[64];
    IQ_AUTOSHADING B_H[64];
    IQ_AUTOSHADING_FITTING UlineRatio[128];
    MS_BOOL IQGroupHold;
    MS_U8 u8AIWDR_Scope;
    MS_U8 u8AIWDR_Sigma_6;
    MS_U8 u8AIWDR_Sigma_1;
};

typedef struct IQ_REGSET_HANDLE_s iq_handle_t;

typedef struct
{
    IQ_CCM_CFG ccmL;
    IQ_CCM_CFG ccmR;
    MS_U8 isoind;
    MS_U8 cctind;
    MS_U8 cctindNew;
    MS_U32 GainArr[3];
    MS_U32 CctArr[3];
} INTERPA_CCM_t;

typedef struct
{
    IQ_HSV_CFG paraL;
    IQ_HSV_CFG paraR;
    MS_U8 isoind;
    MS_U32 GainArr[3];
    MS_U32 CctArr[3];
} INTERPA_HSV_t;

int IQ_REGSET_InitTriggerMode(iq_handle_t *handle);

int IQ_REGSET_InitIPstatus(iq_handle_t *handle);

int IQ_REGSET_InitParameters(iq_handle_t *handle);

int IQ_REGSET_IqSetInit(iq_handle_t *handle);

int IQ_REGSET_IqSetAll(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod);

int IQ_REGSET_IqSetNeMode(iq_handle_t *handle);

int IQ_REGSET_DoIQ(iq_handle_t *handle);

int IQ_REGSET_DoIQPerFrame(iq_handle_t *handle);

#endif
