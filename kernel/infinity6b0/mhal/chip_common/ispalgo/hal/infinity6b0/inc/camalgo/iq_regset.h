#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_IQ_REGSET_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_CAMALGO_IQ_REGSET_H_

#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"
#include "iq_struct.h"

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
    ENU_WDRLOC = 20,
    ENU_SpikeNR = 21,
    ENU_SDC = 22,
    ENU_DM = 23,
    ENU_CCM = 24,
    ENU_HSV = 25,
    ENU_GAMA_C2A_ISP = 26,
    ENU_R2Y = 27,
    ENU_NLM = 28,
    ENU_XNR = 29,
    ENU_YEE = 30,
    ENU_SIIR = 31,
    ENU_ACLUT = 32,
    ENU_PFC = 33,
    ENU_GNR = 34,
    ENU_UVM = 35,
    ENU_WDRGBL = 36,
    ENU_ADJUV = 37,
    ENU_MXNR = 38,
    ENU_YUVGAMA = 39,
    ENU_YCUVM10 = 40,
    ENU_COLORTRANS = 41,
    ENU_ITP = 42,
    ENU_IQINFO = 43,
    ENU_SHOWLUT = 44,
    ENU_INDTBL = 45,
    ENU_TEMPTURE = 46,
    ENU_PARAINTER = 47,
    ENU_EFFECT = 48,
    ENU_DUMMY = 49,
    ENU_BLKMAX = 50,
} IQ_BLK_ENUM;

static char name_IP[50][15];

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
    short unsigned int chip_version;
    unsigned char IRISOTbl[16][16];
    unsigned int GainTbl0[16];
    unsigned int GainTbl1[16];
    unsigned char Use_extend_iso_ind;
    unsigned char present_ind;
    IQ_INIT_CFG IQ_INIT[1];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_BNR_CFG IQ_BNR[16];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_NR3D_P1_CFG IQ_NR3D_P1[16];
    IQ_FPN_CFG IQ_FPN[16];
    IQ_FPN_P1_CFG IQ_FPN_P1[16];
    IQ_OBC_CFG IQ_OBC[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_GAMA_16to16_ISP_CFG IQ_GAMA_16to16_ISP[16];
    IQ_GAMA_C2C_P1_ISP_CFG IQ_GAMA_C2C_P1_ISP[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_LSC_P1_CFG IQ_LSC_P1[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_ALSC_P1_CFG IQ_ALSC_P1[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12[1];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_GE_CFG IQ_GE[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SpikeNR_CFG IQ_SpikeNR[16];
    IQ_SDC_CFG IQ_SDC[1];
    IQ_DM_CFG IQ_DM[16];
    IQ_CCM_CFG IQ_CCM[16];
    IQ_HSV_CFG IQ_HSV[16];
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP[16];
    IQ_R2Y_CFG IQ_R2Y[1];
    IQ_NLM_CFG IQ_NLM[16];
    IQ_XNR_CFG IQ_XNR[16];
    IQ_YEE_CFG IQ_YEE[16];
    IQ_SIIR_CFG IQ_SIIR[16];
    IQ_ACLUT_CFG IQ_ACLUT[16];
    IQ_PFC_CFG IQ_PFC[16];
    IQ_WDRGBL_CFG IQ_WDRGBL[1];
    IQ_GNR_CFG IQ_GNR[16];
    IQ_UVM_CFG IQ_UVM[16];
    IQ_ADJUV_CFG IQ_ADJUV[16];
    IQ_MXNR_CFG IQ_MXNR[16];
    IQ_YUVGAMA_CFG IQ_YUVGAMA[16];
    IQ_YCUVM10_CFG IQ_YCUVM10[16];
    IQ_COLORTRANS_CFG IQ_COLORTRANS[1];
} MSTAR_IQ;

typedef struct
{
    short unsigned int chip_version;
    unsigned int GainTbl;
    IQ_DECOMP_CFG IQ_DECOMP;
    IQ_BNR_CFG IQ_BNR;
    IQ_NR3D_CFG IQ_NR3D;
    IQ_NR3D_P1_CFG IQ_NR3D_P1;
    IQ_FPN_CFG IQ_FPN;
    IQ_FPN_P1_CFG IQ_FPN_P1;
    IQ_OBC_CFG IQ_OBC;
    IQ_OBC_P1_CFG IQ_OBC_P1;
    IQ_GAMA_16to16_ISP_CFG IQ_GAMA_16to16_ISP;
    IQ_GAMA_C2C_P1_ISP_CFG IQ_GAMA_C2C_P1_ISP;
    IQ_LSC_CFG IQ_LSC;
    IQ_LSC_P1_CFG IQ_LSC_P1;
    IQ_ALSC_CFG IQ_ALSC;
    IQ_ALSC_P1_CFG IQ_ALSC_P1;
    IQ_HDR_CFG IQ_HDR;
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12;
    IQ_DPC_CFG IQ_DPC;
    IQ_GE_CFG IQ_GE;
    IQ_ANTICT_CFG IQ_ANTICT;
    IQ_RGBIR_CFG IQ_RGBIR;
    IQ_WDRLOC_CFG IQ_WDRLOC;
    IQ_SpikeNR_CFG IQ_SpikeNR;
    IQ_SDC_CFG IQ_SDC;
    IQ_DM_CFG IQ_DM;
    IQ_CCM_CFG IQ_CCM;
    IQ_HSV_CFG IQ_HSV;
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP;
    IQ_R2Y_CFG IQ_R2Y;
    IQ_NLM_CFG IQ_NLM;
    IQ_XNR_CFG IQ_XNR;
    IQ_YEE_CFG IQ_YEE;
    IQ_SIIR_CFG IQ_SIIR;
    IQ_ACLUT_CFG IQ_ACLUT;
    IQ_PFC_CFG IQ_PFC;
    IQ_GNR_CFG IQ_GNR;
    IQ_UVM_CFG IQ_UVM;
    IQ_WDRGBL_CFG IQ_WDRGBL;
    IQ_ADJUV_CFG IQ_ADJUV;
    IQ_MXNR_CFG IQ_MXNR;
    IQ_YUVGAMA_CFG IQ_YUVGAMA;
    IQ_YCUVM10_CFG IQ_YCUVM10;
    IQ_COLORTRANS_CFG IQ_COLORTRANS;
} MSTAR_IQ_SUB;

typedef struct
{
    unsigned int IQ_LEV_BRI[16];
    unsigned int IQ_LEV_LIG[16];
    unsigned int IQ_LEV_CST[16];
    unsigned char IQ_CCM_CCMSat[16];
    IQ_HSV_CFG IQ_HSV_UnitCCM[16];
    IQ_DECOMP_CFG IQ_DECOMP[1];
    IQ_BNR_CFG IQ_BNR[16];
    IQ_NR3D_CFG IQ_NR3D[16];
    IQ_NR3D_P1_CFG IQ_NR3D_P1[16];
    IQ_FPN_CFG IQ_FPN[16];
    IQ_FPN_P1_CFG IQ_FPN_P1[16];
    IQ_OBC_CFG IQ_OBC[16];
    IQ_OBC_P1_CFG IQ_OBC_P1[16];
    IQ_GAMA_16to16_ISP_CFG IQ_GAMA_16to16_ISP[16];
    IQ_GAMA_C2C_P1_ISP_CFG IQ_GAMA_C2C_P1_ISP[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_LSC_P1_CFG IQ_LSC_P1[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_ALSC_P1_CFG IQ_ALSC_P1[3];
    IQ_HDR_CFG IQ_HDR[16];
    IQ_GAMA_16to12_CFG IQ_GAMA_16to12[1];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_GE_CFG IQ_GE[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_WDRLOC_CFG IQ_WDRLOC[16];
    IQ_SpikeNR_CFG IQ_SpikeNR[16];
    IQ_SDC_CFG IQ_SDC[1];
    IQ_DM_CFG IQ_DM[16];
    IQ_CCM_CFG IQ_CCM[16];
    IQ_HSV_CFG IQ_HSV[16];
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP[16];
    IQ_R2Y_CFG IQ_R2Y[1];
    IQ_NLM_CFG IQ_NLM[16];
    IQ_XNR_CFG IQ_XNR[16];
    IQ_YEE_CFG IQ_YEE[16];
    IQ_SIIR_CFG IQ_SIIR[16];
    IQ_MXNR_CFG IQ_MXNR[16];
    IQ_ACLUT_CFG IQ_ACLUT[16];
    IQ_PFC_CFG IQ_PFC[16];
    IQ_GNR_CFG IQ_GNR[16];
    IQ_UVM_CFG IQ_UVM[16];
    IQ_WDRGBL_CFG IQ_WDRGBL[1];
    IQ_ADJUV_CFG IQ_ADJUV[16];
    IQ_YUVGAMA_CFG IQ_YUVGAMA[16];
    IQ_YCUVM10_CFG IQ_YCUVM10[16];
    IQ_COLORTRANS_CFG IQ_COLORTRANS[1];
} API20_IQ_CFG;

typedef struct
{
    unsigned int APICHK[52];
} IQAPI20_Trigger;

typedef struct
{
    unsigned int BypassCHK[52];
} IQAPI_Bypass;

typedef struct
{
    unsigned char uEnable_pre;
    unsigned char uGrayToColor;
    unsigned char uColorToGray;
    unsigned char uKeepColor;
    unsigned char uKeepGray;
} IQAPI20_CTG_Flag;

struct __IQAPI20_t
{
    MI_ISP_IQ_DEMOSAIC_TYPE_t DM;
    MI_ISP_IQ_NRDESPIKE_TYPE_t NRDeSpike;
    MI_ISP_IQ_NRLUMA_TYPE_t NRNlm;
    MI_ISP_IQ_NRLuma_Adv_TYPE_t GNR;
    MI_ISP_IQ_NR3D_TYPE_t NR3D;
    MI_ISP_IQ_NR3D_EX_TYPE_t NR3D_EX;
    MI_ISP_IQ_NR3D_P1_TYPE_t NR3D_P1;
    MI_ISP_IQ_RGBMATRIX_TYPE_t CCM;
    MI_ISP_IQ_SATURATION_TYPE_t SAT;
    MI_ISP_IQ_OBC_TYPE_t OBC;
    MI_ISP_IQ_OBC_TYPE_t OBC_P1;
    MI_ISP_IQ_FALSECOLOR_TYPE_t FCOLOR;
    MI_ISP_IQ_CROSSTALK_TYPE_t CR;
    MI_ISP_IQ_SHARPNESS_TYPE_t SHP;
    MI_ISP_IQ_SHARPNESS_EX_TYPE_t SHP_EX;
    MI_ISP_IQ_BRIGHTNESS_TYPE_t BRI;
    MI_ISP_IQ_LIGHTNESS_TYPE_t LIG;
    MI_ISP_IQ_CONTRAST_TYPE_t CST;
    MI_ISP_IQ_RGBGAMMA_TYPE_t GMA;
    MI_ISP_IQ_YUVGAMMA_TYPE_t YUVGMA;
    MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t ADAPT_GMA;
    MI_ISP_IQ_COLORTOGRAY_TYPE_t CTG;
    MI_ISP_IQ_DYNAMIC_DP_TYPE_t DPC;
    MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t DPC_CLUSTER;
    MI_ISP_IQ_HSV_TYPE_t HSV;
    MI_ISP_IQ_WDR_TYPE_t WDR;
    MI_ISP_IQ_WDRCurveAdv_TYPE_t WDRCurveAdv;
    MI_ISP_IQ_WDRCurveFull_TYPE_t WDRCurveFull;
    short unsigned int u16WDRCurveAdv_Line1[256];
    short unsigned int u16WDRCurveAdv_Line2[256];
    short unsigned int u16WDRCurveAdv_Curve0[256];
    short unsigned int u16WDRCurveAdv_Curvefinal[256];
    short unsigned int u16WDRCurveAdv_BezierX[512];
    short unsigned int u16WDRCurveAdv_BezierY[512];
    MI_ISP_IQ_RGBIR_TYPE_t RGBIR;
    MI_ISP_IQ_FPN_TYPE_t FPN;
    MI_ISP_IQ_PFC_TYPE_t PFC;
    MI_ISP_IQ_PFC_EX_TYPE_t PFC_EX;
    MI_ISP_IQ_DEFOG_TYPE_t DEFOG;
    MI_ISP_IQ_NRChroma_TYPE_t MXNR;
    MI_ISP_IQ_NRChroma_Adv_TYPE_t SIIR;
    MI_ISP_IQ_NRChroma_Pre_TYPE_t XNR;
    MI_ISP_IQ_R2Y_TYPE_t R2Y;
    MI_ISP_IQ_COLORTRANS_TYPE_t COLORTRANS;
    MI_ISP_IQ_HDR_TYPE_t HDR;
    MI_ISP_IQ_HDR_EX_TYPE_t HDR_EX;
    MI_ISP_IQ_LSC_TYPE_t LSC;
    MI_ISP_IQ_LSC_CTRL_TYPE_t LSC_CTRL;
    MI_ISP_IQ_ALSC_TYPE_t ALSC;
    MI_ISP_IQ_ALSC_CTRL_TYPE_t ALSC_CTRL;
    MI_ISP_IQ_EFFECT_TYPE_t EFFECT;
    MI_ISP_API_BYPASS_TYPE_t BYPASSMODE;
    MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t SYS_MCNR;
    MI_ISP_IQ_DUMMY_TYPE_t DUMMY;
    MI_ISP_IQ_DUMMY_EX_TYPE_t DUMMY_EX;
    MI_ISP_IQ_TEMP_TYPE_t TEMP;
    MI_ISP_IQ_TEMP_INFO_TYPE_t TEMP_INFO;
    IQAPI20_Trigger APITrigger;
    IQAPI_Bypass BYPASS;
    IQAPI20_CTG_Flag CTG_Flag;
    unsigned int u32CoarseFoggyDensity;
    unsigned int u32FineFoggyDensity;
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
    unsigned char (*IRISOTbl)[16];
    unsigned int *GainTbl;
    unsigned int iq_ind_now;
    unsigned int iq_step_now;
    unsigned int iq_ind_past1;
    unsigned int ir_ind_now;
    unsigned int iso_ind_now;
    unsigned int iriso_ind_now;
    unsigned int cct_ind_now;
    unsigned int cct_ind_alsc_pre;
    unsigned int cct_ind_alsc_now;
    unsigned int cct_pre;
    unsigned int cct_smo;
    unsigned int cct_now;
    unsigned int cct_now_WB;
    unsigned int cct_thr[16];
    unsigned int cct_thr_alsc[3];
    unsigned int cct_indm[16];
    unsigned int cct_newLow;
    int cct_smooth[32];
    unsigned char cct_doCheck;
    unsigned char cct_CheckDn;
    unsigned int AEGain_past1;
    unsigned int AEGain_now;
    short unsigned int IRRef;
    unsigned int IQ_OpMode;
    unsigned char IQ_FastMode;
    unsigned char ForceISO;
    unsigned char ForceISOind;
    unsigned char ForceTrig;
    unsigned char ForceTrigId;
    unsigned int WDRSmooth;
    IQ_PARA_MODE IQ_ParaMode;
    IQ_API_MODE IQ_ApiMode;
} IQ_AAA_INFO;

typedef struct
{
    IQ_ITP_CFG interEn;
    unsigned int inter3a;
    unsigned int inter3a_step;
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
    unsigned char cal_motion_gain[16][16];
    unsigned char cal_motion_th[16][16];
} ISPNoiseEst_t;

typedef struct
{
    short unsigned int CstMAXI3[256];
    short unsigned int CstMINI3[256];
} GAMA_C2A_API_BUFFER;

struct __iq_handle_t;

typedef int (*IQ_GetIQVersion)(struct __iq_handle_t *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*IQ_SetIQVersion)(struct __iq_handle_t *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*IQ_GetIQParaInitStatus)(struct __iq_handle_t *, unsigned char *);

typedef int (*IQ_GetIsoInd)(struct __iq_handle_t *, IQ_ISO *);

typedef int (*IQ_IQTrigger)(struct __iq_handle_t *, unsigned char, unsigned char);

typedef int (*IQ_SetParaMode)(struct __iq_handle_t *, IQ_PARA_MODE *);

typedef int (*IQ_GetParaMode)(struct __iq_handle_t *, IQ_PARA_MODE *);

typedef int (*IQ_SetFastMode)(struct __iq_handle_t *, unsigned char *);

typedef int (*IQ_GetFastMode)(struct __iq_handle_t *, unsigned char *);

typedef int (*IQ_SetMirrorFlip)(struct __iq_handle_t *, char);

typedef int (*IQ_Cali_OBC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_ALSC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_LSC_Apply)(struct __iq_handle_t *, void *);

typedef int (*IQ_Cali_SDC_Apply)(struct __iq_handle_t *, void *);

struct __iq_handle_t
{
    MSTAR_IQ iq;
    MSTAR_IQ_SUB iq_sub;
    API20_IQ_CFG iq_api20;
    IQAPI20_t IQAPI20;
    IQ_AAA_INFO iq_info3a;
    IQPARA_INTERP iq_interp;
    IqInput_t *IqInput;
    DrvIspShd_t *IspRegShd;
    DrvSclShd_t *SclRegShd;
    DrvMloadShd_t *MloadShd;
    ISP_DBGBUF_HANDLE IqDbgBuf;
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
    IQ_OP iq_op;
    ISPNoiseEst_t ne0;
    ISPNoiseEst_t ne1;
    GAMA_C2A_API_BUFFER GAMA_BUFF;
    unsigned char *pInter;
    short unsigned int *pMLTBL;
    unsigned char *pCfgdata;
    unsigned char uIQDbgLev;
    unsigned char uIQPPShowAPI;
    unsigned char uIQPPen;
    unsigned char uIQPPen_CFG;
    unsigned char uIQPPen_PROP;
    unsigned char uIQPPdo_BlkId;
    unsigned char uIQPPdo_BlkId_PROP;
    unsigned char uIQPPdo_BlkId_CFG;
    unsigned char uIQPPara_lev;
    unsigned char uIQPPara_lev_PROP;
    unsigned char uIQapi_reset;
    unsigned char uTblScale;
    IQ_PARA_CODE doIP[50];
    unsigned char doALL[50];
    unsigned char doISO[50];
    unsigned char doCCT[50];
    unsigned char doALLCnt;
    unsigned char doISOCnt;
    unsigned char doCCTCnt;
    IQ_EN doIPEn[50];
    unsigned char doIP1st[50];
    IQ_OP doIPMode[50];
    IQ_EN doIPForce[50];
    IQ_TG doIPTrig[50];
    unsigned int doIPStatus[50];
    IQ_EN doIPInterp[953];
    IQ_EN doAPIen[52];
    IQ_ORIT orit_cur;
    IQ_ORIT orit_pre;
    IQ_EN IspRotate_En;
    short unsigned int InputWidth_pre;
    short unsigned int InputHeight_pre;
    unsigned int frameCnt;
    IQ_EN bCheckISPInit;
    unsigned char *pColorToGrayFlag;
    unsigned char *pGrayToColorFlag;
    unsigned char uALSCTblW;
    unsigned char uALSCTblH;
    short unsigned int IQ_Debug_Log_ID;
    short unsigned int IQ_Debug_Log_ID_pre;
    unsigned char ChipTemp_pre;
    unsigned char ChipTemp_ind_now;
    unsigned char ChipTemp_ind_L;
    short unsigned int Defog_Temp_Input[256];
    short unsigned int Defog_Temp[256];
    unsigned int VerInfo_Vendor;
};

typedef struct __iq_handle_t iq_handle_t;

typedef struct
{
    IQ_CCM_CFG ccmL;
    IQ_CCM_CFG ccmR;
    unsigned char isoind;
    unsigned char cctind;
    unsigned char cctindNew;
    unsigned int GainArr[3];
    unsigned int CctArr[3];
} INTERPA_CCM_t;

typedef struct
{
    IQ_HSV_CFG *paraL;
    IQ_HSV_CFG *paraR;
    unsigned char isoind;
    unsigned int GainArr[3];
    unsigned int CctArr[3];
} INTERPA_HSV_t;

int hal_IQ_InitTriggerMode(iq_handle_t *handle);

int hal_IQ_InitIPstatus(iq_handle_t *handle);

int hal_IQ_InitParameters(iq_handle_t *handle);

int hal_IQ_Set_INIT(iq_handle_t *handle);

int hal_IQ_Set_ALL(iq_handle_t *handle, unsigned char ip_ind, unsigned char isoind, unsigned char mod);

int hal_DoIQ(iq_handle_t *handle);

int hal_DoIQPerFrame(iq_handle_t *handle);

#endif
