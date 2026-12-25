#ifndef _IMPL_ISP_HAL_COMMON_IFADO_IQ_REGSET_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_IQ_REGSET_H_

#include "../../../common/hal_common/mhal_common.h"
#include "../drv_isp_shadow.h"
#include "../drv_ms_rwcfg.h"
#include "../iq_utility.h"
#include "../isp_3a_if.h"
#include "../ispalgo_types.h"
#include "iq_struct.h"
#include "mi_isp_iq_datatype.h"

struct __iq_handle_t;

typedef enum
{
    ENU_DECOMP = 0,
    ENU_BNR = 1,
    ENU_NR3D = 2,
    ENU_NR3D_P1 = 3,
    ENU_FPN = 4,
    ENU_FPN_P1 = 5,
    ENU_OBC = 6,
    ENU_OBC_P1 = 7,
    ENU_GAMA_16to16_ISP = 8,
    ENU_GAMA_C2C_P1_ISP = 9,
    ENU_LSC = 10,
    ENU_LSC_P1 = 11,
    ENU_ALSC = 12,
    ENU_ALSC_P1 = 13,
    ENU_HDR = 14,
    ENU_GAMA_16to12 = 15,
    ENU_DPC = 16,
    ENU_GE = 17,
    ENU_ANTICT = 18,
    ENU_RGBIR = 19,
    ENU_GAMA_12to16 = 20,
    ENU_WDRLOC = 21,
    ENU_SpikeNR = 22,
    ENU_SDC = 23,
    ENU_DM = 24,
    ENU_CCM = 25,
    ENU_HSV = 26,
    ENU_GAMA_C2A_ISP = 27,
    ENU_R2Y = 28,
    ENU_NLM = 29,
    ENU_XNR = 30,
    ENU_YEE = 31,
    ENU_SIIR = 32,
    ENU_ACLUT = 33,
    ENU_PFC = 34,
    ENU_GNR = 35,
    ENU_UVM = 36,
    ENU_WDRGBL = 37,
    ENU_LCE = 38,
    ENU_DLC = 39,
    ENU_UVC = 40,
    ENU_IXC = 41,
    ENU_FCC = 42,
    ENU_ACK = 43,
    ENU_ADJUV = 44,
    ENU_MXNR = 45,
    ENU_YUVGAMA = 46,
    ENU_YCUVM10 = 47,
    ENU_COLORTRANS = 48,
    ENU_ITP = 49,
    ENU_IQINFO = 50,
    ENU_SHOWLUT = 51,
    ENU_INDTBL = 52,
    ENU_TEMPTURE = 53,
    ENU_PARAINTER = 54,
    ENU_EFFECT = 55,
    ENU_DUMMY = 56,
    ENU_YEE1 = 57,
    ENU_DARK_SHADING = 58,
    ENU_YC_CT = 59,
    ENU_ROI = 60,
    ENU_DEFOG = 61,
    ENU_OBC_P2 = 62,
    ENU_LOG = 63,
    ENU_DOBC = 64,
    ENU_STITCH_LPF = 65,
    ENU_BLKMAX = 66,
} IQ_BLK_ENUM;

typedef enum
{
    ISO_IND0 = 0,
    ISO_IND1 = 1,
    ISO_IND2 = 2,
    ISO_IND3 = 3,
    ISO_IND4 = 4,
    ISO_IND5 = 5,
    ISO_IND6 = 6,
    ISO_IND7 = 7,
    ISO_IND8 = 8,
    ISO_IND9 = 9,
    ISO_IND10 = 10,
    ISO_IND11 = 11,
    ISO_IND12 = 12,
    ISO_IND13 = 13,
    ISO_IND14 = 14,
    ISO_IND15 = 15,
    ISO_INDMAX = 16,
} IQ_ISO;

typedef enum
{
    IQ_ORIT_M0F0R0 = 0,
    IQ_ORIT_M1F0R0 = 1,
    IQ_ORIT_M0F1R0 = 2,
    IQ_ORIT_M1F1R0 = 3,
    IQ_ORIT_M0F0R1 = 4,
    IQ_ORIT_M1F0R1 = 5,
    IQ_ORIT_M0F1R1 = 6,
    IQ_ORIT_M1F1R1 = 7,
} IQ_ORIT;

typedef struct
{
    MS_U16 chip_version;
    MS_U8 IRISOTbl[16][16];
    MS_U32 GainTbl0[16];
    MS_U32 GainTbl1[16];
    MS_S32 BvTbl[16];
    MS_U8 Use_extend_iso_ind;
    MS_U8 present_ind;
    IQ_INIT_CFG IQ_INIT[1];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_DOBC_CFG IQ_DOBC[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12[1];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SpikeNR_CFG IQ_SpikeNR[16];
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
} MSTAR_IQ;

typedef struct
{
    MS_U16 chip_version;
    MS_U32 GainTbl;
    IQ_DECOMP_CFG IQ_DECOMP;
    IQ_NR3D_CFG IQ_NR3D;
    IQ_DOBC_CFG IQ_DOBC;
    IQ_OBC_P1_CFG IQ_OBC_P1;
    IQ_LSC_CFG IQ_LSC;
    IQ_ALSC_CFG IQ_ALSC;
    IQ_HDR_CFG IQ_HDR;
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12;
    IQ_DPC_CFG IQ_DPC;
    IQ_ANTICT_CFG IQ_ANTICT;
    IQ_RGBIR_CFG IQ_RGBIR;
    IQ_WDRLOC_CFG IQ_WDRLOC;
    IQ_SpikeNR_CFG IQ_SpikeNR;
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
} MSTAR_IQ_SUB;

typedef struct
{
    MS_U32 IQ_LEV_BRI[16];
    MS_U32 IQ_LEV_LIG[16];
    MS_U32 IQ_LEV_CST[16];
    MS_U8 IQ_CCM_CCMSat[16];
    IQ_HSV_CFG IQ_HSV_UnitCCM[16];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_DOBC_CFG IQ_DOBC[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SpikeNR_CFG IQ_SpikeNR[16];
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
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12[1];
} API20_IQ_CFG;

typedef struct
{
    MS_U32 APICHK[73];
} IQAPI20_Trigger;

typedef struct
{
    MS_U32 BypassCHK[73];
} IQAPI_Bypass;

typedef struct
{
    MS_U8 uEnable_pre;
    MS_U8 uGrayToColor;
    MS_U8 uColorToGray;
    MS_U8 uKeepColor;
    MS_U8 uKeepGray;
} IQAPI20_CTG_Flag;

struct __IQAPI20_t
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
    MS_U16 u16WDRCurveAdv_Line1[256];
    MS_U16 u16WDRCurveAdv_Line2[256];
    MS_U16 u16WDRCurveAdv_Curve0[256];
    MS_U16 u16WDRCurveAdv_Curvefinal[256];
    MS_U16 u16WDRCurveAdv_BezierX[512];
    MS_U16 u16WDRCurveAdv_BezierY[512];
    MI_ISP_IQ_RgbirType_t RGBIR;
    MI_ISP_IQ_FpnType_t FPN;
    MI_ISP_IQ_FpnCtrlType_t FPN_CTRL;
    MI_ISP_IQ_DarkFrameType_t DARK_FRAME;
    MI_ISP_IQ_PfcType_t PFC;
    MI_ISP_IQ_PfcExType_t PFC_EX;
    MI_ISP_IQ_DefogType_t DEFOG;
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
    IQAPI20_Trigger APITrigger;
    IQAPI_Bypass BYPASS;
    IQAPI20_CTG_Flag CTG_Flag;
    MS_U32 u32CoarseFoggyDensity;
    MS_U32 u32FineFoggyDensity;
    MS_U8 u8LevelDefStr[17][4];
    MS_U8 u8CoaseTMDefStr[17][4];
    MS_U16 u16FineTMDefStr[17][4];
};

typedef struct __IQAPI20_t IQAPI20_t;

typedef enum
{
    IQ_PMOD_NOR = 0,
    IQ_PMOD_NIG = 1,
    IQ_PMOD_MAX = 2,
} IQ_PARA_MODE;

typedef enum
{
    IQ_API_10 = 0,
    IQ_API_20 = 1,
    IQ_API_MAX = 2,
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
    MS_U32 bv_ind_now;
} IQ_AAA_INFO;

typedef struct
{
    IQ_ITP_CFG interEn;
    MS_U32 inter3a;
    MS_U32 inter3a_step;
} IQPARA_INTERP;

typedef enum
{
    IQ_OP_RUN = 0,
    IQ_OP_TUN = 1,
    IQ_OP_API10 = 2,
    IQ_OP_API20 = 3,
    IQ_OP_STOP = 4,
} IQ_OP;

typedef enum
{
    IQ_IP_TRIG_KEEP = 0,
    IQ_IP_TRIG_ALL = 1,
    IQ_IP_TRIG_ISO = 2,
    IQ_IP_TRIG_CCT = 4,
    IQ_IP_TRIG_SEL = 8,
    IQ_IP_TRIG_API = 16,
    IQ_IP_TRIG_INIT = 32,
    IQ_IP_TRIG_FROCE = 64,
    IQ_IP_TRIG_MAX = 65,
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
} AWBCaliData;

typedef enum
{
    IQ_LOG_MODE_DISABLE = 0,
    IQ_LOG_MODE_TRUNCATE_ALL = 1,
    IQ_LOG_MODE_NORMALIZE_ALL = 2,
    IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE = 3,
    IQ_LOG_MODE_MAX = 4,
} IQ_LOG_MODE;

typedef int (*IQ_GetIQVersion)(struct __iq_handle_t *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef int (*IQ_SetIQVersion)(struct __iq_handle_t *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef int (*IQ_GetIQParaInitStatus)(struct __iq_handle_t *, MS_BOOL *);

typedef int (*IQ_GetIsoInd)(struct __iq_handle_t *, IQ_ISO *);

typedef int (*IQ_IQTrigger)(struct __iq_handle_t *, MS_U8, MS_U8);

typedef int (*IQ_SetParaMode)(struct __iq_handle_t *, IQ_PARA_MODE *);

typedef int (*IQ_GetParaMode)(struct __iq_handle_t *, IQ_PARA_MODE *);

typedef int (*IQ_SetFastMode)(struct __iq_handle_t *, MS_BOOL *);

typedef int (*IQ_GetFastMode)(struct __iq_handle_t *, MS_BOOL *);

typedef int (*IQ_SetMirrorFlip)(struct __iq_handle_t *, char);

typedef int (*IQ_Cali_OBC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_ALSC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_LSC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_SDC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_AWB_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_NE_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_FPN_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_SetSceneDecision)(struct __iq_handle_t *, MI_ISP_IQ_SceneDecisionType_t *);

typedef int (*IQ_GetSceneDecision)(struct __iq_handle_t *, MI_ISP_IQ_SceneDecisionType_t *);

typedef int (*IQ_SetSceneInd)(struct __iq_handle_t *, MI_ISP_IQ_SceneIndType_t *);

typedef int (*IQ_GetSceneInd)(struct __iq_handle_t *, MI_ISP_IQ_SceneIndType_t *);

typedef int (*IQ_SetSceneAdj)(struct __iq_handle_t *, MI_ISP_IQ_SceneAdjType_t *);

typedef int (*IQ_GetSceneAdj)(struct __iq_handle_t *, MI_ISP_IQ_SceneAdjType_t *);

typedef int (*IQ_GetSceneCurLevel)(struct __iq_handle_t *, MS_U16 *);

struct __iq_handle_t
{
    MSTAR_IQ iq;
    MSTAR_IQ_SUB iq_sub;
    API20_IQ_CFG iq_api20;
    IQAPI20_t IQAPI20;
    IQ_AAA_INFO iq_info3a;
    IQPARA_INTERP iq_interp;
    IqInput_t *IqInput;
    IqStitchInput_t *IqStitchInput;
    DrvIspShd_t *IspRegShd;
    DrvSclShd_t *SclRegShd;
    DrvMloadShd_t *MloadShd;
    ISP_CFG_BUF_HANDLE IqDbgBuf;
    IQ_GetIQVersion pIQ_GetIQVersion;
    IQ_SetIQVersion pIQ_SetIQVersion;
    IQ_GetIQParaInitStatus pIQ_GetIQParaInitStatus;
    IQ_GetIsoInd pIQ_GetIsoInd;
    IQ_IQTrigger pIQ_IQTrigger;
    IQ_SetParaMode pIQ_SetParaMode;
    IQ_GetParaMode pIQ_GetParaMode;
    IQ_SetFastMode pIQ_SetFastMode;
    IQ_GetFastMode pIQ_GetFastMode;
    IQ_SetMirrorFlip pIQ_SetMirrorFlip;
    IQ_Cali_OBC_Apply pIQ_API_Cali_OBC_Apply;
    IQ_Cali_ALSC_Apply pIQ_API_Cali_ALSC_Apply;
    IQ_Cali_LSC_Apply pIQ_API_Cali_LSC_Apply;
    IQ_Cali_SDC_Apply pIQ_API_Cali_SDC_Apply;
    IQ_Cali_AWB_Apply pIQ_API_Cali_AWB_Apply;
    IQ_Cali_NE_Apply pIQ_API_Cali_NE_Apply;
    IQ_Cali_FPN_Apply pIQ_API_Cali_FPN_Apply;
    IQ_SetSceneDecision pIQ_SetSceneDecision;
    IQ_GetSceneDecision pIQ_GetSceneDecision;
    IQ_SetSceneInd pIQ_SetSceneInd;
    IQ_GetSceneInd pIQ_GetSceneInd;
    IQ_SetSceneAdj pIQ_SetSceneAdj;
    IQ_GetSceneAdj pIQ_GetSceneAdj;
    IQ_GetSceneCurLevel pIQ_GetSceneCurLevel;
    IQ_OP iq_op;
    ISPNoiseEst_t ne0;
    GAMA_C2A_API_BUFFER GAMA_BUFF;
    MS_U8 *pInter;
    MS_U16 *pMLTBL;
    MS_U8 *pCfgdata;
    IQ_PARA_CODE doIP[66];
    MS_U8 doALL[66];
    MS_U8 doISO[66];
    MS_U8 doCCT[66];
    MS_U8 doALLCnt;
    MS_U8 doISOCnt;
    MS_U8 doCCTCnt;
    IQ_EN doIPEn[66];
    MS_U8 doIP1st[66];
    IQ_OP doIPMode[66];
    IQ_EN doIPForce[66];
    IQ_TG doIPTrig[66];
    MS_U32 doIPStatus[66];
    MS_U8 doIPbyBV[66];
    IQ_EN doIPInterp[1376];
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
    IQ_EN NR3D_CALI_NE_ENABLE;
    IQ_EN NR3D_CALI_NE_LOADED;
    MS_BOOL bIsRetrigger;
    MS_BOOL bIsYEEDbg;
    MS_BOOL bIsHSVDbg;
    MS_U32 VerInfo_Vendor;
    MS_U16 bg1_boxnum;
    MS_U16 bg2_ly2boxnum;
    MS_U16 bg2_ly3boxnum;
    MS_U8 *pISPPosition;
    AWBCaliData AWBCalidata;
    MS_U16 u2WDRCurveSkipCnt;
    MS_U16 u2HDRStrIncreaseCnt;
    MS_U16 u2HDRStrDecreaseCnt;
    MS_U8 uWDRBg1NumW;
    MS_U8 uWDRBg1NumH;
    MS_U8 uWDRBg2Ly2NumW;
    MS_U8 uWDRBg2Ly2NumH;
    MS_U8 uWDRBg2Ly3NumW;
    MS_U8 uWDRBg2Ly3NumH;
    IqStitchLpfType_t StitchParam;
    MS_U32 YEE_FLT[81];
    MS_BOOL YEE_Copied;
    IQ_LOG_MODE uLogOutputMode;
    MS_U8 uEnLogDebugMsg;
    MS_U8 uNEHdrIsoIndexEn;
    MS_S16 u2LogOutputRatioBase;
    MS_U8 uEnInsideWDRCurve2;
    MS_U32 nTotalGain_past;
    MS_U32 nIspGain_past;
    MS_U32 nIspGainHDR_past;
    MS_U32 nShutter_past;
    IQ_EN bYUVGammaEnInit;
    MS_U8 D3DCount;
    MS_U8 D3DCounterThr;
    MS_U8 uEnWBGCheckTNRReconverge;
    MS_S32 D3DPercentValue;
    MS_S32 D3DPercentLUTInit[16];
    MS_S32 D3DPercentLUT[16];
    MS_U16 AwbStableRGain;
    MS_U16 AwbStableGGain;
    MS_U16 AwbStableBGain;
    MS_U32 IP2API[66][3];
    IQ_autoshading_ctrl ALSC_adj;
    IQ_autoshading R_V[64];
    IQ_autoshading B_V[64];
    IQ_autoshading R_H[64];
    IQ_autoshading B_H[64];
    IQ_autoshading_fitting UlineRatio[128];
    MS_BOOL IQGroupHold;
};

typedef struct __iq_handle_t iq_handle_t;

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

int hal_IQ_InitTriggerMode(iq_handle_t *handle);

int hal_IQ_InitIPstatus(iq_handle_t *handle);

int hal_IQ_InitParameters(iq_handle_t *handle);

int hal_IQ_Set_INIT(iq_handle_t *handle);

int hal_IQ_Set_ALL(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod);

int hal_IQ_SetNeMode(iq_handle_t *handle);

int hal_DoIQ(iq_handle_t *handle);

int hal_DoIQPerFrame(iq_handle_t *handle);

int hal_DoIqStitchLPF(iq_handle_t *handle);

#endif
