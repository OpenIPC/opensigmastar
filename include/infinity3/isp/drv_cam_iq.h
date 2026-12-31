#ifndef _DRV_CAM_IQ_H_
#define _DRV_CAM_IQ_H_

#include <pthread.h>
#include "iq_struct.h"
#include "iq_feature.h"
#include "iq_apiset.h"
#include "drv_scl_typedef.h"
#include "drv_scl.h"
#include "drv_ms_isp_hal.h"
#include "MsTypes.h"

struct __iq_handle_t;

typedef struct __camsensor_handle_t camsensor_handle_t;

typedef struct
{
    u8 OB_EN : 1;
    u8 GAMAC2A_EN : 1;
    u8 LSC_EN : 1;
    u8 ALSC : 1;
    u8 BDNR_EN : 1;
    u8 SpikeNR_EN : 1;
    u8 DP_EN : 1;
    u8 GE_EN : 1;
    u8 BSNR_EN : 1;
    u8 NM_EN : 1;
    u8 DM_EN : 1;
    u8 PostDN_EN : 1;
    u8 FalseColor_EN : 1;
    u8 GAMAA2C_EN : 1;
    u8 GAMA_EN : 1;
    u8 CCM_EN : 1;
    u8 UVCM_EN : 1;
    u8 SNR_EN : 1;
    u8 DNR_EN : 1;
    u8 NLM_EN : 1;
    u8 FCC : 1;
    u8 IHC_EN : 1;
    u8 ICC_EN : 1;
    u8 IBC_EN : 1;
    u8 ACK_EN : 1;
    u8 UVC_EN : 1;
    u8 LCE_EN : 1;
    u8 DLC_EN : 1;
    u8 TwoDPK_EN : 1;
} IQ_SWITCH;

extern enum
{
    ERR_IQ_SUCCESS = 0,
    ERR_IQ_OUT_OF_MEM = 1,
    ERR_IQ_NO_FILE = 2,
    ERR_IQ_BAD_TABLE = 3,
    ERR_IQ_BAD_FILENAME = 4,
    ERR_IQ_MOD_STOP = 5,
    ERR_IQ_SET_REPEAT = 6,
    ERR_IQ_SENSOR_FAIL = 7,
    ERR_IQ_API_RESET_DONE = 8,
    ERR_IQ_DO_CHROMA_CHECK = 9,
} IQ_ERR_CODE;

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
    IQ_ML_BP = 0,
    IQ_ML_DO = 1,
} IQ_ML_OP;

typedef enum
{
    IQ_PA_KEEP = 0,
    IQ_PA_ALL = 1,
    IQ_PA_ISO = 2,
    IQ_PA_CCT = 3,
    IQ_PA_MOT = 4,
    IQ_PA_TEMP = 5,
    IQ_PA_FRML = 6,
    IQ_PA_SEL = 7,
    IQ_PA_API = 8,
    IQ_PA_MISS = 9,
    IQ_PA_MAX = 10,
} IQ_PARA_CODE;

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

typedef enum
{
    IQ_OFF = 0,
    IQ_ON = 1,
    IQ_BP_NOR = 2,
    IQ_BP_OMX = 3,
    IQ_FR_ICC = 4,
} IQ_FUN_EN;

typedef enum
{
    ENU_ML_NORMAL = 0,
    ENU_ML_OMX_CST = 1,
    ENU_ML_OMX_BRI = 2,
    ENU_ML_OMX_LIG = 3,
    ENU_ML_OMX_GMA = 4,
    ENU_ML_OMX_GMALUT = 5,
    ENU_ML_OMX_GMALUT_YUV = 6,
} IQ_ML_Mode;

typedef enum
{
    ENU_FPN = 0,
    ENU_SDC = 1,
    ENU_DPC = 2,
    ENU_GE = 3,
    ENU_ANTICT = 4,
    ENU_RGBIR = 5,
    ENU_OBC = 6,
    ENU_GAMA_C2A_ISP = 7,
    ENU_LSC = 8,
    ENU_ALSC = 9,
    ENU_BDNR = 10,
    ENU_SpikeNR = 11,
    ENU_BSNR = 12,
    ENU_NM = 13,
    ENU_DM = 14,
    ENU_PostDN = 15,
    ENU_FalseColor = 16,
    ENU_GAMA_A2A_ISP = 17,
    ENU_MCNR = 18,
    ENU_NLM = 19,
    ENU_XNR = 20,
    ENU_LDC = 21,
    ENU_GAMA_A2C_SC = 22,
    ENU_CCM = 23,
    ENU_HSV = 24,
    ENU_GAMA_C2A_SC = 25,
    ENU_R2Y = 26,
    ENU_TwoDPK = 27,
    ENU_LCE = 28,
    ENU_DLC = 29,
    ENU_UVC = 30,
    ENU_IHC = 31,
    ENU_ICC = 32,
    ENU_IBC = 33,
    ENU_IHCICC = 34,
    ENU_FCC = 35,
    ENU_ACK = 36,
    ENU_YEE = 37,
    ENU_ACLUT = 38,
    ENU_WDR_GBL = 39,
    ENU_WDR_LOC = 40,
    ENU_ADJUV = 41,
    ENU_MXNR = 42,
    ENU_YUVGAMA = 43,
    ENU_YCUVM10 = 44,
    ENU_COLORTRANS = 45,
    ENU_DECOMP = 46,
    ENU_HDR16to12 = 47,
    ENU_ITP = 48,
    ENU_IQINFO = 49,
    ENU_SHOWLUT = 50,
    ENU_INDTBL = 51,
    ENU_TEMPTURE = 52,
    ENU_PARAINTER = 53,
    ENU_BLKMAX = 54,
} IQ_BLK_ENUM;

typedef enum
{
    API20_AUTO = 0,
    API20_FPN = 1,
    API20_NR_BAYER = 2,
    API20_CCM = 3,
    API20_SAT = 4,
    API20_OBC = 5,
    API20_FCOLOR = 6,
    API20_FCOLOR2 = 7,
    API20_CR = 8,
    API20_NR_DeSpike = 9,
    API20_SHP = 10,
    API20_SHP2 = 11,
    API20_NR_3D = 12,
    API20_BRI = 13,
    API20_LIG = 14,
    API20_CST = 15,
    API20_GMA = 16,
    API20_CTG = 17,
    API20_CSA = 18,
    API20_NR_NLM = 19,
    API20_DEFOG = 20,
    API20_DRC = 21,
    API20_DPC = 22,
    API20_HSV = 23,
    API20_WDR_LOC = 24,
    API20_RGBIR = 25,
    API20_YUVGMA = 26,
    API20_BDNR = 27,
    API20_HDR16to12 = 28,
    API20_COLORTRANS = 29,
    API20_CCM2 = 30,
    API20_HSV2 = 31,
    API_MAX = 32,
} IQ_OMX_ENUM;

typedef struct
{
    u8 FPN;
    u8 SDC;
    u8 DPC;
    u8 GE;
    u8 ANTICT;
    u8 RGBIR;
    u8 OBC;
    u8 GAMA_C2A_ISP;
    u8 LSC;
    u8 ALSC;
    u8 BDNR;
    u8 SpikeNR;
    u8 BSNR;
    u8 NM;
    u8 DM;
    u8 PostDN;
    u8 FalseColor;
    u8 GAMA_A2A_ISP;
    u8 MCNR;
    u8 NLM;
    u8 XNR;
    u8 LDC;
    u8 GAMA_A2C_SC;
    u8 CCM;
    u8 HSV;
    u8 GAMA_C2A_SC;
    u8 R2Y;
    u8 TwoDPK;
    u8 LCE;
    u8 DLC;
    u8 UVC;
    u8 IHC;
    u8 ICC;
    u8 IBC;
    u8 IHCICC;
    u8 FCC;
    u8 ACK;
    u8 YEE;
    u8 ACLUT;
    u8 WDR_GBL;
    u8 WDR_LOC;
    u8 ADJUV;
    u8 MXNR;
    u8 YUVGAMA;
    u8 YCUVM10;
    u8 COLORTRANS;
    u8 DECOMP;
    u8 HDR16to12;
} IQ2_BLK_List;

typedef struct
{
    bool bEnable;
    u32 u32Gain;
    u8 u8Tempture;
    u8 u8sat;
    u8 u8ob;
    u8 u8ge;
    u8 u8spike;
    u8 u8nr3d;
    u8 u8nr2d[2];
    u8 u8sharpness[3];
    u8 u8colortone[3];
} IQ2_TEMPTURE_CFG;

typedef struct
{
    u16 chip_version;
    u8 IRISOTbl[16][16];
    u32 GainTbl0[16];
    IQ2_BLK_List BlockTbl0[16];
    u32 GainTbl1[16];
    IQ2_BLK_List BlockTbl1[16];
    IQ_SWITCH iqSwitch[16];
    u8 Use_extend_iso_ind;
    u8 present_ind;
    IQ2_TEMPTURE_CFG IQ2_TEMPTURE[16];
    IQ_DECOMP_CFG IQ_DECOMP;
    IQ_HDR16to12_CFG IQ_HDR16to12[16];
    IQ_FPN_CFG IQ_FPN[16];
    IQ_SDC_CFG IQ_SDC[16];
    IQ_DPC_CFG IQ_DPC[16];
    IQ_GE_CFG IQ_GE[16];
    IQ_ANTICT_CFG IQ_ANTICT[16];
    IQ_RGBIR_CFG IQ_RGBIR[16];
    IQ_OBC_CFG IQ_OBC[16];
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP[16];
    IQ_LSC_CFG IQ_LSC[3];
    IQ_ALSC_CFG IQ_ALSC[3];
    IQ_BDNR_CFG IQ_BDNR[16];
    IQ_SpikeNR_CFG IQ_SpikeNR[16];
    IQ_BSNR_CFG IQ_BSNR[16];
    IQ_NM_CFG IQ_NM[16];
    IQ_DM_CFG IQ_DM[16];
    IQ_PostDN_CFG IQ_PostDN[16];
    IQ_FalseColor_CFG IQ_FalseColor[16];
    IQ_GAMA_A2A_ISP_CFG IQ_GAMA_A2A_ISP;
    IQ_MCNR_CFG IQ_MCNR[16];
    IQ_NLM_CFG IQ_NLM[16];
    IQ_XNR_CFG IQ_XNR[16];
    IQ_LDC_CFG IQ_LDC;
    IQ_GAMA_A2C_SC_CFG IQ_GAMA_A2C_SC;
    IQ_CCM_CFG IQ_CCM[16];
    IQ_HSV_CFG IQ_HSV[16];
    IQ_GAMA_C2A_SC_CFG IQ_GAMA_C2A_SC[16];
    IQ_R2Y_CFG IQ_R2Y;
    IQ_TwoDPK_CFG IQ_TwoDPK[16];
    IQ_LCE_CFG IQ_LCE;
    IQ_DLC_CFG IQ_DLC;
    IQ_UVC_CFG IQ_UVC[16];
    IQ_IHC_CFG IQ_IHC[16];
    IQ_ICC_CFG IQ_ICC[16];
    IQ_IBC_CFG IQ_IBC[16];
    IQ_IHCICC_CFG IQ_IHCICC[16];
    IQ_FCC_CFG IQ_FCC[16];
    IQ_ACK_CFG IQ_ACK[16];
    IQ_YEE_CFG IQ_YEE[16];
    IQ_ACLUT_CFG IQ_ACLUT[16];
    IQ_WDR_GBL_CFG IQ_WDR_GBL;
    IQ_WDR_LOC_CFG IQ_WDR_LOC;
    IQ_ADJUV_CFG IQ_ADJUV[16];
    IQ_MXNR_CFG IQ_MXNR[16];
    IQ_YUVGAMA_CFG IQ_YUVGAMA[16];
    IQ_YCUVM10_CFG IQ_YCUVM10[16];
    IQ_COLORTRANS_CFG IQ_COLORTRANS;
} MSTAR_IQ;

typedef struct
{
    u16 chip_version;
    u32 GainTbl;
    IQ2_BLK_List BlockTbl;
    IQ_SWITCH iqSwitch;
    IQ2_TEMPTURE_CFG IQ2_TEMPTURE;
    IQ_DECOMP_CFG IQ_DECOMP;
    IQ_HDR16to12_CFG IQ_HDR16to12;
    IQ_FPN_CFG IQ_FPN;
    IQ_SDC_CFG IQ_SDC;
    IQ_DPC_CFG IQ_DPC;
    IQ_GE_CFG IQ_GE;
    IQ_ANTICT_CFG IQ_ANTICT;
    IQ_RGBIR_CFG IQ_RGBIR;
    IQ_OBC_CFG IQ_OBC;
    IQ_GAMA_C2A_ISP_CFG IQ_GAMA_C2A_ISP;
    IQ_LSC_CFG IQ_LSC;
    IQ_ALSC_CFG IQ_ALSC;
    IQ_BDNR_CFG IQ_BDNR;
    IQ_SpikeNR_CFG IQ_SpikeNR;
    IQ_BSNR_CFG IQ_BSNR;
    IQ_NM_CFG IQ_NM;
    IQ_DM_CFG IQ_DM;
    IQ_PostDN_CFG IQ_PostDN;
    IQ_FalseColor_CFG IQ_FalseColor;
    IQ_GAMA_A2A_ISP_CFG IQ_GAMA_A2A_ISP;
    IQ_MCNR_CFG IQ_MCNR;
    IQ_NLM_CFG IQ_NLM;
    IQ_XNR_CFG IQ_XNR;
    IQ_LDC_CFG IQ_LDC;
    IQ_GAMA_A2C_SC_CFG IQ_GAMA_A2C_SC;
    IQ_CCM_CFG IQ_CCM;
    IQ_HSV_CFG IQ_HSV;
    IQ_GAMA_C2A_SC_CFG IQ_GAMA_C2A_SC;
    IQ_R2Y_CFG IQ_R2Y;
    IQ_TwoDPK_CFG IQ_TwoDPK;
    IQ_LCE_CFG IQ_LCE;
    IQ_DLC_CFG IQ_DLC;
    IQ_UVC_CFG IQ_UVC;
    IQ_IHC_CFG IQ_IHC;
    IQ_ICC_CFG IQ_ICC;
    IQ_IBC_CFG IQ_IBC;
    IQ_IHCICC_CFG IQ_IHCICC;
    IQ_FCC_CFG IQ_FCC;
    IQ_ACK_CFG IQ_ACK;
    IQ_YEE_CFG IQ_YEE;
    IQ_ACLUT_CFG IQ_ACLUT;
    IQ_WDR_GBL_CFG IQ_WDR_GBL;
    IQ_WDR_LOC_CFG IQ_WDR_LOC;
    IQ_ADJUV_CFG IQ_ADJUV;
    IQ_MXNR_CFG IQ_MXNR;
    IQ_YUVGAMA_CFG IQ_YUVGAMA;
    IQ_YCUVM10_CFG IQ_YCUVM10;
    IQ_COLORTRANS_CFG IQ_COLORTRANS;
} MSTAR_IQ_SUB;

typedef struct
{
    IQVIP_LDC_CFG ldc_hal;
    IQVIP_NLM_CFG nlm_hal;
    IQVIP_FCC_CFG fcc_hal;
    IQVIP_IHC_CFG ihc_hal;
    IQVIP_ICC_CFG icc_hal;
    IQVIP_IBC_CFG ibc_hal;
    IQVIP_ACK_CFG ack_hal;
    IQVIP_UVC_CFG uvc_hal;
    IQVIP_LCE_CFG lce_hal;
    IQVIP_DLC_CFG dlc_hal;
    IQVIP_TwoDPK_CFG dpk_hal;
} __attribute__((packed, aligned(4))) MSTAR_IQ_HAL;

typedef struct
{
    u8 IRISOTbl[16][16];
    u32 GainTbl[16];
    IQ2_BLK_List BlockTbl[16];
    u32 iso;
    u32 lv;
    u32 iq_ind_now;
    u32 iq_step_now;
    u32 iq_ind_past1;
    u32 iq_ind_past2;
    u32 iq_ind_past3;
    u32 ir_ind_now;
    u32 iso_ind_now;
    u32 iriso_ind_now;
    u32 iq_do_noise;
    u32 iq_do_color;
    u32 iq_do_lutload;
    u32 iq_api_forceML;
    u32 temp_pre;
    u32 temp_now;
    u32 temp_ind_pre;
    u32 temp_ind_now;
    u32 cct_gainR;
    u32 cct_gainB;
    u32 cct_ind_pre;
    u32 cct_ind_now;
    u32 cct_ind_alsc_pre;
    u32 cct_ind_alsc_now;
    u32 cct_pre;
    u32 cct_smo;
    u32 cct_now;
    u32 cct_now_WB;
    u32 cct_thr[16];
    u32 cct_thr_alsc[3];
    u32 cct_indm[16];
    u32 cct_newLow;
    s32 cct_smooth[32];
    u32 Gain_previous;
    u32 Gain_present;
    u32 AEGain_past1;
    u32 AEGain_past2;
    u32 AEGain_now;
    u16 IRRef;
    u32 IQ_OpMode;
    u8 ForceISO;
    u8 ForceISOind;
    u8 ForceTrig;
    u8 ForceTrigMod;
    u8 ForceTrigId;
    u32 APITrigger;
    u32 doAPI[32];
    IQ_ML_OP doMLoad;
    IQ_FUN_EN doUVCheck;
    IQ_ML_Mode OMXmod;
    IQ_PARA_MODE IQ_ParaMode;
    IQ_API_MODE IQ_ApiMode;
} IQ_AAA_INFO;

typedef struct
{
    IQ_ITP_CFG interEn;
    u32 inter3a;
    u32 inter3a_step;
} IQPARA_INTERP;

typedef struct
{
    IQ_FPN_CFG FPN[16];
    IQ_BSNR_CFG BSNR[16];
    IQ_MCNR_CFG MCNR[16];
    IQ_CCM_CFG CCM[16];
    IQ_CCM_CFG CCM2[16];
    IQ_YCUVM10_CFG YCUVM10[16];
    IQ_ADJUV_CFG ADJUV[16];
    IQ_OBC_CFG OBC[16];
    IQ_FalseColor_CFG FCOLOR_0[16];
    IQ_GE_CFG GE_0[16];
    IQ_ANTICT_CFG GE_1[16];
    IQ_SpikeNR_CFG SpikeNR[16];
    IQ_TwoDPK_CFG TwoDPK[16];
    IQ_YEE_CFG YEE[16];
    IQ_ACLUT_CFG ACLUT[16];
    IQ_GAMA_C2A_SC_CFG GAMA_C2A_SC[16];
    IQ_YUVGAMA_CFG YUVGAMA[16];
    IQ_ACK_CFG ACK[16];
    IQ_IHC_CFG IHC[16];
    IQ_IHCICC_CFG IHCICC[16];
    IQ_ICC_CFG ICC[16];
    IQ_IBC_CFG IBC[16];
    IQ_NLM_CFG NLM[16];
    IQ_DPC_CFG DPC[16];
    IQ_HSV_CFG HSV[16];
    IQ_HSV_CFG HSV2[16];
    IQ_WDR_LOC_CFG WDR_LOC[16];
    IQ_RGBIR_CFG RGBIR[16];
    IQ_XNR_CFG XNR[16];
    IQ_BDNR_CFG BDNR[16];
    IQ_HDR16to12_CFG HDR16to12[16];
    IQ_COLORTRANS_CFG COLORTRANS;
    u32 LEV_BRI[16];
    u32 LEV_LIG[16];
    u32 LEV_CST[16];
    u8 CCM2_CCMSat[16];
    IQ_HSV_CFG HSV2_byISO[16];
    IQ_HSV_CFG HSV2_UnitCCM[16];
} API20_IQ_CFG;

typedef struct
{
} MSTAR_IQ_DB;

typedef void (*IQ_ApplyIQ)(struct __iq_handle_t *);
typedef void (*IQ_Callback)(struct __iq_handle_t *);
typedef void (*IQ_ApplyLSC)(struct __iq_handle_t *, u8);
typedef void (*IQ_ChangeSensor)(struct __iq_handle_t *, camsensor_handle_t *);
typedef void (*IQ_ChangeIQTable)(struct __iq_handle_t *, MSTAR_IQ *);
typedef void (*IQ_TESTPIN)(struct __iq_handle_t *);
typedef int (*IQ_GetOBCCALIB)(struct __iq_handle_t *, u16 *);
typedef int (*IQ_GetLINEARLUT)(struct __iq_handle_t *, u16 *, u16 *, u16 *);
typedef int (*IQ_SetSmooth)(struct __iq_handle_t *, int);
typedef int (*IQ_SetOBC)(struct __iq_handle_t *, int);
typedef int (*IQ_GetOBC)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetDynamicDP)(struct __iq_handle_t *, int);
typedef int (*IQ_GetDynamicDP)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetCrossTalk)(struct __iq_handle_t *, int);
typedef int (*IQ_GetCrossTalk)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetFalseColor)(struct __iq_handle_t *, int);
typedef int (*IQ_GetFalseColor)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetNR3D)(struct __iq_handle_t *, int);
typedef int (*IQ_GetNR3D)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetNR2D)(struct __iq_handle_t *, u16 *);
typedef int (*IQ_GetNR2D)(struct __iq_handle_t *, u16 *);
typedef int (*IQ_SetCSA)(struct __iq_handle_t *, u32 *, u16 *);
typedef int (*IQ_GetCSA)(struct __iq_handle_t *, u32 *, u16 *);
typedef int (*IQ_SetRGBmatrix)(struct __iq_handle_t *, u16 *);
typedef int (*IQ_GetRGBmatrix)(struct __iq_handle_t *, u16 *);
typedef int (*IQ_SetUVmatrix)(struct __iq_handle_t *, u32 *, u32 *);
typedef int (*IQ_GetUVmatrix)(struct __iq_handle_t *, u32 *, u32 *);
typedef int (*IQ_SetUVeffect)(struct __iq_handle_t *, u16, u16);
typedef int (*IQ_GetUVeffect)(struct __iq_handle_t *, u16 *, u16 *);
typedef int (*IQ_SetColorTone)(struct __iq_handle_t *, int *);
typedef int (*IQ_GetColorTone)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetSaturation)(struct __iq_handle_t *, int);
typedef int (*IQ_GetSaturation)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetBrightness)(struct __iq_handle_t *, int);
typedef int (*IQ_GetBrightness)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetGamma)(struct __iq_handle_t *, int);
typedef int (*IQ_GetGamma)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetGammaLUT)(struct __iq_handle_t *, u16 *, u16 *, u16 *);
typedef int (*IQ_GetGammaLUT)(struct __iq_handle_t *, u16 *, u16 *, u16 *);
typedef int (*IQ_SetLightness)(struct __iq_handle_t *, int);
typedef int (*IQ_GetLightness)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetContrast)(struct __iq_handle_t *, int);
typedef int (*IQ_GetContrast)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetSharpness)(struct __iq_handle_t *, int *);
typedef int (*IQ_GetSharpness)(struct __iq_handle_t *, int *);
typedef int (*IQ_SetDefog)(struct __iq_handle_t *, u8, u32, u16, u16);
typedef int (*IQ_GetDefog)(struct __iq_handle_t *, u8 *, u32 *, u16 *, u16 *);
typedef int (*IQ_SetDRC)(struct __iq_handle_t *, MS_U8, MS_U32, MS_U32, MS_U32, MS_U32, MS_U32, MS_U32, MS_U32);
typedef int (*IQ_GetDRC)(struct __iq_handle_t *, MS_U8 *, MS_U32 *, MS_U32 *, MS_U32 *, MS_U32 *, MS_U32 *, MS_U32 *, MS_U32 *);
typedef int (*IQ_SetALSC)(struct __iq_handle_t *, MS_U8, MS_U16 *, MS_U16 *, MS_U16 *);
typedef int (*IQ_GetALSC)(struct __iq_handle_t *, MS_U8 *, MS_U16 *, MS_U16 *, MS_U16 *);
typedef int (*IQ_GetIQMode)(struct __iq_handle_t *, u32 *);
typedef int (*IQ_SetIQMode)(struct __iq_handle_t *, IQ_PARA_MODE);
typedef int (*IQ_SetImageEffect)(struct __iq_handle_t *, u32, u8, u16, u16, u16);
typedef int (*IQ_SetSceneMode)(struct __iq_handle_t *, u8);
typedef int (*IQ_doAPI20_CHK)(struct __iq_handle_t *, u32);
typedef int (*IQ_SetMode)(struct __iq_handle_t *, int);
typedef int (*IQ_ISOIndexGet)(struct __iq_handle_t *);
typedef int (*IQ_GetAPIVersion)(struct __iq_handle_t *, u16 *, u16 *);
typedef int (*IQ_ALSC_MirrorFlipTbl)(struct __iq_handle_t *, char);
typedef int (*IQ_SetIQParaInitStatus)(struct __iq_handle_t *, u8);
typedef int (*IQ_GetIQParaInitStatus)(struct __iq_handle_t *, u8 *);
typedef int (*IQ_SetIQParaInter)(struct __iq_handle_t *, u8 *);
typedef int (*IQ_GetIQParaInter)(struct __iq_handle_t *, u8 *);
typedef int (*IQ_GetYUVHISTO)(struct __iq_handle_t *, MS_U16 *);
typedef int (*IQ_GetDebugInfo)(struct __iq_handle_t *, void *);
typedef int (*IQ_SetDebugInfoByItem)(struct __iq_handle_t *, void *, u32);
typedef int (*IQ_GetDebugInfoByItem)(struct __iq_handle_t *, void *, u32);
typedef int (*IQ_GetParamFromCfg)(struct __iq_handle_t *);
typedef int (*IQ_SetParamToCfg)(struct __iq_handle_t *);
typedef int (*IQ_GetIsoInd)(struct __iq_handle_t *, u8 *);
typedef int (*IQ_SetIsoInd)(struct __iq_handle_t *, u8);
typedef int (*IQ_GetParaMode)(struct __iq_handle_t *, u32 *);
typedef int (*IQ_SetParaMode)(struct __iq_handle_t *, IQ_PARA_MODE);
typedef int (*IQ_GetApiMode)(struct __iq_handle_t *, u32 *);
typedef int (*IQ_SetApiMode)(struct __iq_handle_t *, IQ_API_MODE);
typedef int (*IQ_ApiReset)(struct __iq_handle_t *, u8);
typedef void (*IQ_LogOutParamInIQHandle)(struct __iq_handle_t *);
typedef int (*IQ_ParamSetSwitch)(struct __iq_handle_t *, u8, u8, u8 *, bool);
typedef int (*IQ_ParamGetSwitch)(struct __iq_handle_t *, u8, u8);
typedef int (*IQ_OMXParaSetSwitch)(struct __iq_handle_t *, u8, u8, bool);
typedef void (*IQ_ParamInit)(struct __iq_handle_t *);
typedef int (*IQ_IQTrigger)(struct __iq_handle_t *, u8, u8);
typedef int (*IQ_Trigger_ALL)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_ISO_ALL)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_FORCE_ML)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_CCT)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_MOT)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_TEMP)(struct __iq_handle_t *, u8 *, bool, u32);
typedef int (*IQ_Trigger_APIIQ)(struct __iq_handle_t *);
typedef struct
{
    u32 do_temp_ctrl;
    int smooth;
    int scene_mode;
    u8 Do_Effect[54];
    stuWDRIF_DefogAPI defog_api;
    stuWDRIF_DrcAPI drc_api;
} user_iq_adjust_t;

typedef struct
{
    int prv_gain;
    int curr_gain_level;
} system_iq_adjust_t;

struct __iq_handle_t
{
    MSTAR_IQ_DB iq_db;
    MSTAR_IQ iq;
    MSTAR_IQ_SUB iq_sub;
    MSTAR_IQ_HAL iq_hal;
    API20_IQ_CFG iq_api20;
    IQPARA_INTERP iq_interp;
    IQ_AAA_INFO iq_info3a;
    user_iq_adjust_t user_iq;
    system_iq_adjust_t syst_iq;
    char IQ_filename[128];
    isp_hal_handle_t *isp;
    scl_hal_handle_t *scl;
    camsensor_handle_t *sensor;
    IQ_OP iq_op;
    IQ_ChangeSensor pIQ_ChangeSensor;
    IQ_ChangeIQTable pIQ_ChangeIQTable;
    IQ_ApplyIQ pIQ_ApplyIQ;
    IQ_Callback pIQ_Callback;
    IQ_ApplyLSC pIQ_ApplyLSC;
    IQ_TESTPIN pIQ_TESTPIN;
    IQ_GetOBCCALIB pIQ_GetOBCCALIB;
    IQ_GetLINEARLUT pIQ_GetLINEARLUT;
    IQ_SetOBC pIQ_SetOBC;
    IQ_GetOBC pIQ_GetOBC;
    IQ_SetDynamicDP pIQ_SetDynamicDP;
    IQ_GetDynamicDP pIQ_GetDynamicDP;
    IQ_SetCrossTalk pIQ_SetCrossTalk;
    IQ_GetCrossTalk pIQ_GetCrossTalk;
    IQ_SetFalseColor pIQ_SetFalseColor;
    IQ_GetFalseColor pIQ_GetFalseColor;
    IQ_SetNR3D pIQ_SetNR3D;
    IQ_GetNR3D pIQ_GetNR3D;
    IQ_SetNR2D pIQ_SetNR2D;
    IQ_GetNR2D pIQ_GetNR2D;
    IQ_SetCSA pIQ_SetCSA;
    IQ_GetCSA pIQ_GetCSA;
    IQ_SetRGBmatrix pIQ_SetRGBmatrix;
    IQ_GetRGBmatrix pIQ_GetRGBmatrix;
    IQ_SetUVmatrix pIQ_SetUVmatrix;
    IQ_GetUVmatrix pIQ_GetUVmatrix;
    IQ_SetUVeffect pIQ_SetUVeffect;
    IQ_GetUVeffect pIQ_GetUVeffect;
    IQ_SetSaturation pIQ_SetSaturation;
    IQ_GetSaturation pIQ_GetSaturation;
    IQ_SetColorTone pIQ_SetColorTone;
    IQ_GetColorTone pIQ_GetColorTone;
    IQ_SetBrightness pIQ_SetBrightness;
    IQ_GetBrightness pIQ_GetBrightness;
    IQ_SetGamma pIQ_SetGamma;
    IQ_GetGamma pIQ_GetGamma;
    IQ_SetGammaLUT pIQ_SetGammaLUT;
    IQ_GetGammaLUT pIQ_GetGammaLUT;
    IQ_SetLightness pIQ_SetLightness;
    IQ_GetLightness pIQ_GetLightness;
    IQ_SetContrast pIQ_SetContrast;
    IQ_GetContrast pIQ_GetContrast;
    IQ_SetSharpness pIQ_SetSharpness;
    IQ_GetSharpness pIQ_GetSharpness;
    IQ_SetDefog pIQ_SetDefog;
    IQ_GetDefog pIQ_GetDefog;
    IQ_SetDRC pIQ_SetDRC;
    IQ_GetDRC pIQ_GetDRC;
    IQ_SetALSC pIQ_SetALSC;
    IQ_GetALSC pIQ_GetALSC;
    IQ_SetIQMode pIQ_SetIQMode;
    IQ_GetIQMode pIQ_GetIQMode;
    IQ_SetImageEffect pIQ_SetImageEffect;
    IQ_SetSceneMode pIQ_SetSceneMode;
    IQ_doAPI20_CHK pIQ_doAPI20_CHK;
    IQ_SetSmooth pIQ_SetSmooth;
    IQ_SetMode pIQ_SetMode;
    IQ_ISOIndexGet pIQ_ISOIndexGet;
    IQ_GetAPIVersion pIQ_GetAPIVersion;
    IQ_ALSC_MirrorFlipTbl pIQ_ALSC_MirrorFlipTbl;
    IQ_SetIQParaInitStatus pIQ_SetIQParaInitStatus;
    IQ_GetIQParaInitStatus pIQ_GetIQParaInitStatus;
    IQ_SetIQParaInter pIQ_SetIQParaInter;
    IQ_GetIQParaInter pIQ_GetIQParaInter;
    IQ_GetYUVHISTO pIQ_GetYUVHisto;
    IQ_GetDebugInfo pIQ_GetDebugInfo;
    IQ_SetDebugInfoByItem pIQ_SetDebugInfoByItem;
    IQ_GetDebugInfoByItem pIQ_GetDebugInfoByItem;
    IQ_GetParamFromCfg pIQ_GetParamFromCfg;
    IQ_SetParamToCfg pIQ_SetParamToCfg;
    IQ_SetIsoInd pIQ_SetIsoInd;
    IQ_GetIsoInd pIQ_GetIsoInd;
    IQ_SetParaMode pIQ_SetParaMode;
    IQ_GetParaMode pIQ_GetParaMode;
    IQ_SetApiMode pIQ_SetApiMode;
    IQ_GetApiMode pIQ_GetApiMode;
    IQ_ApiReset pIQ_ApiReset;
    IQ_LogOutParamInIQHandle pIQ_LogOutParamInIQHandle;
    IQ_ParamSetSwitch pIQ_ParamSetSwitch;
    IQ_ParamGetSwitch pIQ_ParamGetSwitch;
    IQ_OMXParaSetSwitch pIQ_OMXParaSetSwitch;
    IQ_ParamInit pIQ_ParamInit;
    IQ_IQTrigger pIQ_IQTrigger;
    IQ_Trigger_ALL pIQ_Trigger_ALL;
    IQ_Trigger_ISO_ALL pIQ_Trigger_ISO_ALL;
    IQ_Trigger_FORCE_ML pIQ_Trigger_FORCE_ML;
    IQ_Trigger_CCT pIQ_Trigger_CCT;
    IQ_Trigger_MOT pIQ_Trigger_MOT;
    IQ_Trigger_TEMP pIQ_Trigger_TEMP;
    IQ_Trigger_APIIQ pIQ_Trigger_APIIQ;
    u8 uIQinitDone;
    u8 uIQDbgLev;
    u8 uIQPPShowAPI;
    u8 uIQPPen;
    u8 uIQPPen_CFG;
    u8 uIQPPen_PROP;
    u8 uIQPPdo_BlkId;
    u8 uIQPPdo_BlkId_PROP;
    u8 uIQPPdo_BlkId_CFG;
    u8 uIQPPara_lev;
    u8 uIQPPara_lev_PROP;
    u8 uIQPPara_lev_CFG;
    u8 uIQPPdo_API;
    u8 uMVDbgLev;
    u8 uIQapi_reset;
    u8 uAutoIQ;
    u8 uTblScale;
    u8 uinter;
    u8 uinter_api;
    u32 motion_grid_num;
    s8 motion_state;
    s8 motion_state_pre;
    u16 motion_win_vector_thd[16];
    u16 motion_win_conf_thd[16];
    u16 motion_win_cnt_thd[16];
    u16 motion_frame_cnt_thd[16];
    u16 motion_win_cnt;
    u16 motion_frame_cnt;
    u16 u2IRindexThrd[16];
    bool bAutoDayNightSwitch;
    s32 i4AutoDayNightSwitch_BV_Thrd;
    s32 i4AutoDayNightSwitch_AWB_ref_Thrd;
    u16 u2AutoDayNightSwitch_BV_Stable;
    u16 u2AutoDayNightSwitch_Count_Stable;
    u32 orit_cur;
    u32 orit_pre;
    u8 doChromaTrans;
    stuWDRIF_WDRPara wdr_para;
    FEATURE_IQ feature_iq;
    IQAPI20_t IQAPI20;
    pthread_mutex_t CmdMutex;
    pthread_cond_t CmdCond;
    pthread_t u4StateMachineID;
    bool bSMExitFlag;
    bool bCheckISPInit;
};

typedef struct __iq_handle_t iq_handle_t;
int iq_handle_init(iq_handle_t **, isp_hal_handle_t *, camsensor_handle_t *);
int iq_handle_release(iq_handle_t *);

#endif
