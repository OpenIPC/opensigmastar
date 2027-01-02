#ifndef _IQ_APISET_H_
#define _IQ_APISET_H_

#include "MsTypes.h"

struct __IQAPI20_t;

typedef enum
{
    M_AUTO = 0,
    M_MANUAL = 1,
    M_MODMAX = 2,
} API_MODE;

typedef struct
{
    u16 u16THRR;
    u16 u16THRG;
    u16 u16THRB;
    u8 u8STRR;
    u8 u8STRG;
    u8 u8STRB;
    u8 u8STEPR;
    u8 u8STEPG;
    u8 u8STEPB;
} NR_BAYER_PARA;

typedef struct
{
    NR_BAYER_PARA paraAPI;
} NR_BAYER_M;

typedef struct
{
    NR_BAYER_PARA paraAPI[16];
} NR_BAYER_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    NR_BAYER_A paraAPI_A;
    NR_BAYER_M paraAPI_M;
} IQAPI20_NR_BAYER;

typedef struct
{
    u8 u8BlendRatio;
    u8 u8NBR_STR;
    u8 u8MEAN_STR;
    u8 u8CENCOR_STR;
    u8 u8MEAN_GAIN;
    u16 u16NBR_THR;
    u16 u16CENCOR_THR;
} NR_DeSpike_PARA;

typedef struct
{
    NR_DeSpike_PARA paraAPI;
} NR_DeSpike_M;

typedef struct
{
    NR_DeSpike_PARA paraAPI[16];
} NR_DeSpike_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    NR_DeSpike_A paraAPI_A;
    NR_DeSpike_M paraAPI_M;
} IQAPI20_NR_DeSpike;

typedef struct
{
    u8 u8STR;
    bool bLUMA_EN;
    bool bLSCREF_EN;
} NR_NLM_PARA;

typedef struct
{
    NR_NLM_PARA paraAPI;
} NR_NLM_M;

typedef struct
{
    NR_NLM_PARA paraAPI[16];
} NR_NLM_A;

typedef struct
{
    u8 u8FilterLevel;
    u8 u8StrengthByY[16];
} NR_NLM_PARA2;

typedef struct
{
    NR_NLM_PARA2 paraAPI;
} NR_NLM_M2;

typedef struct
{
    NR_NLM_PARA2 paraAPI[16];
} NR_NLM_A2;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    NR_NLM_A paraAPI_A;
    NR_NLM_M paraAPI_M;
    NR_NLM_A2 paraAPI_A2;
    NR_NLM_M2 paraAPI_M2;
} IQAPI20_NR_NLM;

typedef struct
{
    u8 u8C_SF_STR;
    u8 u8C_TF_STR;
    u8 u8C_TF_STR_BY_LY;
    u8 u8C_TF_STR_SMOOTH;
    u8 u8Y_TF_STR;
    u8 u8Y_SF_STR;
    u8 u8Y_TF_STR_BY_LY;
    u8 u8Y_TF_STR_SMOOTH;
    u8 u8Y_SF_ADAP_STR;
    u8 u8Y_BLEND_MOTION_TH;
    u8 u8Y_BLEND_STILL_TH;
    u8 u8Y_BLEND_MOTION_WEI;
    u8 u8Y_BLEND_OTHER_WEI;
    u8 u8Y_BLEND_STILL_WEI;
    u8 u8Y_PK_MOTION_TH;
    u8 u8Y_PK_STILL_TH;
    u8 u8Y_PK_MOTION_WEI;
    u8 u8Y_PK_OTHER_WEI;
    u8 u8Y_PK_STILL_WEI;
    u8 u8Y_TF_STR_Adv;
    u8 u8Y_TF_LUT_Adv[16];
    u8 u8Y_TF_STR_BY_LY_Adv[8];
    u8 u8C_TF_STR_Adv;
    u8 u8C_TF_LUT_Adv[16];
    u8 u8C_TF_STR_BY_LY_Adv[8];
    u8 u8Y_BLEND_LUT_Adv[16];
    u16 u16Y_PK_LUT_Adv[16];
} NR_3D_PARA;

typedef struct
{
    NR_3D_PARA paraAPI;
} NR_3D_M;

typedef struct
{
    NR_3D_PARA paraAPI[16];
} NR_3D_A;

typedef struct
{
    bool APIen;
    bool Advance;
    API_MODE APImode;
    NR_3D_A paraAPI_A;
    NR_3D_M paraAPI_M;
} IQAPI20_NR_3D;

typedef struct
{
    u16 u16CCTthr;
    u16 u16Coef[9];
    s16 s16HsvHue[24];
    u16 u16HsvSat[24];
} CCM_PARA;

typedef struct
{
    u16 u16Coef[9];
    s16 s16HsvHue[24];
    u16 u16HsvSat[24];
} CCM_M;

typedef struct
{
    bool ISO_BPen;
    CCM_PARA paraAPI[16];
} CCM_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    CCM_A paraAPI_A;
    CCM_M paraAPI_M;
} IQAPI20_CCM;

typedef struct
{
    u16 u16CCTthr;
    u16 u16Coef[9];
    u8 u8CCMSat;
} CCM2_PARA;

typedef struct
{
    u16 u16Coef[9];
    u8 u8CCMSat;
} CCM2_M;

typedef struct
{
    bool ISO_BPen;
    CCM2_PARA paraAPI[16];
} CCM2_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    CCM2_A paraAPI_A;
    CCM2_M paraAPI_M;
} IQAPI20_CCM2;

typedef struct
{
    u8 u8SatAllStr;
    u8 u8SatByYthr;
    u8 u8SatKillByYstr;
    u8 u8SatBySthr;
    u8 u8SatKillBySstr;
    u8 u8SatByY_SFT_Adv[5];
    u8 u8SatByY_LUT_Adv[6];
    u8 u8SatByS_SFT_Adv[5];
    u8 u8SatByS_LUT_Adv[6];
} SAT_PARA;

typedef struct
{
    SAT_PARA paraAPI;
} SAT_M;

typedef struct
{
    SAT_PARA paraAPI[16];
} SAT_A;

typedef struct
{
    bool APIen;
    bool Advance;
    API_MODE APImode;
    SAT_A paraAPI_A;
    SAT_M paraAPI_M;
} IQAPI20_SAT;

typedef struct
{
    u16 u16ValR;
    u16 u16ValGr;
    u16 u16ValGb;
    u16 u16ValB;
} OBC_PARA;

typedef struct
{
    OBC_PARA paraAPI;
} OBC_M;

typedef struct
{
    OBC_PARA paraAPI[16];
} OBC_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    OBC_A paraAPI_A;
    OBC_M paraAPI_M;
} IQAPI20_OBC;

typedef struct
{
    u8 u8STR;
} FCOLOR_PARA;

typedef struct
{
    FCOLOR_PARA paraAPI;
} FCOLOR_M;

typedef struct
{
    FCOLOR_PARA paraAPI[16];
} FCOLOR_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    FCOLOR_A paraAPI_A;
    FCOLOR_M paraAPI_M;
} IQAPI20_FCOLOR;

typedef struct
{
    u8 u8STR;
} FCOLOR2_PARA;

typedef struct
{
    FCOLOR2_PARA paraAPI;
} FCOLOR2_M;

typedef struct
{
    FCOLOR2_PARA paraAPI[16];
} FCOLOR2_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    FCOLOR2_A paraAPI_A;
    FCOLOR2_M paraAPI_M;
} IQAPI20_FCOLOR2;

typedef struct
{
    u8 u8STR_L;
    u16 u16THR_L;
    u8 u8STR_H;
    u16 u16THR_H;
    u8 u8STR_V2;
    u16 u16THR_V2;
} CR_PARA;

typedef struct
{
    CR_PARA paraAPI;
} CR_M;

typedef struct
{
    CR_PARA paraAPI[16];
} CR_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    bool V2En;
    CR_A paraAPI_A;
    CR_M paraAPI_M;
} IQAPI20_CR;

typedef struct
{
    u16 u16GAIN;
    u8 u8STR;
    u16 u16OVER;
    u16 u16UNDER;
    u8 u8NOISE_THR;
} SHP_LOCAL_PARA;

typedef struct
{
    SHP_LOCAL_PARA EDGE;
    SHP_LOCAL_PARA TEXTURE;
    u16 u16GAIN;
    u8 u8NOISE_THR;
    u8 u8NOISE_STR;
    u8 u8GAIN_LUT[16];
    bool bLUMA_EN;
    u16 u16LUMA_BYPASS_THR;
    u8 u8Luma_LUT_STR;
    u8 u8LUMA_LUT[8];
} SHP_PARA;

typedef struct
{
    SHP_PARA paraAPI;
} SHP_M;

typedef struct
{
    SHP_PARA paraAPI[16];
} SHP_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    SHP_A paraAPI_A;
    SHP_M paraAPI_M;
} IQAPI20_SHP;

typedef struct
{
    u8 u8OverShootGain;
    u8 u8UnderShootGain;
    u8 u8CorLUT[6];
    u8 u8SclLUT[6];
} SHP2_LOCAL_PARA;

typedef struct
{
    SHP2_LOCAL_PARA nEdgeCtrl;
    SHP2_LOCAL_PARA nTextureCtrl;
    u8 u8EdgeKillLUT[6];
    u8 u8CornerReduce;
    bool bDirEn;
    u16 u16SharpnessUD;
    u16 u16SharpnessD;
} SHP2_PARA;

typedef struct
{
    SHP2_PARA paraAPI;
} SHP2_M;

typedef struct
{
    SHP2_PARA paraAPI[16];
} SHP2_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    SHP2_A paraAPI_A;
    SHP2_M paraAPI_M;
} IQAPI20_SHP2;

typedef struct
{
    u32 u32level;
} LEV_PARA;

typedef struct
{
    LEV_PARA paraAPI;
} BRI_M;

typedef struct
{
    LEV_PARA paraAPI[16];
} BRI_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    BRI_A paraAPI_A;
    BRI_M paraAPI_M;
} IQAPI20_BRI;

typedef struct
{
    LEV_PARA paraAPI;
} LIG_M;

typedef struct
{
    LEV_PARA paraAPI[16];
} LIG_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    LIG_A paraAPI_A;
    LIG_M paraAPI_M;
} IQAPI20_LIG;

typedef struct
{
    LEV_PARA paraAPI;
} CST_M;

typedef struct
{
    LEV_PARA paraAPI[16];
} CST_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    CST_A paraAPI_A;
    CST_M paraAPI_M;
} IQAPI20_CST;

typedef struct
{
    u16 u16LUTR[256];
    u16 u16LUTG[256];
    u16 u16LUTB[256];
} GMA_PARA;

typedef struct
{
    GMA_PARA paraAPI;
} GMA_M;

typedef struct
{
    GMA_PARA paraAPI[16];
} GMA_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    GMA_A paraAPI_A;
    GMA_M paraAPI_M;
} IQAPI20_GMA;

typedef struct
{
    u16 u16LUTY[256];
    u16 u16LUTU[128];
    u16 u16LUTV[128];
} YUVGMA_PARA;

typedef struct
{
    YUVGMA_PARA paraAPI;
} YUVGMA_M;

typedef struct
{
    YUVGMA_PARA paraAPI[16];
} YUVGMA_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    YUVGMA_A paraAPI_A;
    YUVGMA_M paraAPI_M;
} IQAPI20_YUVGMA;

typedef struct
{
    bool bEn;
} CTG_PARA;

typedef struct
{
    CTG_PARA paraAPI;
} CTG_M;

typedef struct
{
    CTG_PARA paraAPI[16];
} CTG_A;

typedef struct
{
    bool APIen;
    bool WBCtrlen;
    API_MODE APImode;
    CTG_A paraAPI_A;
    CTG_M paraAPI_M;
} IQAPI20_CTG;

typedef enum
{
    CSA_MOD_BLUE = 0,
    CSA_MOD_GREEN = 1,
    CSA_MOD_BG = 2,
    CSA_MOD_SKIN = 3,
    CSA_MOD_VIVID = 4,
    CSA_MOD_MANUAL = 5,
    CSA_MOD_MAX = 6,
} CSA_MODE;

typedef struct
{
    CSA_MODE CSAmode;
    u32 u32GainLuma;
    u32 u32GainHue;
    u32 u32GainSat;
    u32 u32LumaLut[16];
    u32 u32HueLut[16];
    u32 u32SatLut[16];
} CSA_PARA;

typedef struct
{
    CSA_PARA paraAPI;
} CSA_M;

typedef struct
{
    CSA_PARA paraAPI[16];
} CSA_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    CSA_A paraAPI_A;
    CSA_M paraAPI_M;
} IQAPI20_CSA;

typedef struct
{
    bool u8HotPixEn;
    u16 u16HotPixCompSlpoe;
    bool u8DarkPixEn;
    u16 u16DakrPixCompSlpoe;
    u16 u16DPCTH;
} DPC_PARA;

typedef struct
{
    DPC_PARA paraAPI;
} DPC_M;

typedef struct
{
    DPC_PARA paraAPI[16];
} DPC_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    DPC_A paraAPI_A;
    DPC_M paraAPI_M;
} IQAPI20_DPC;

typedef struct
{
    s16 Hue[24];
    u16 Sat[24];
} HSV_PARA;

typedef struct
{
    HSV_PARA paraAPI;
} HSV_M;

typedef struct
{
    HSV_PARA paraAPI[16];
} HSV_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    HSV_A paraAPI_A;
    HSV_M paraAPI_M;
} IQAPI20_HSV;

typedef struct
{
    s16 Hue[24];
    u16 Sat[24];
    s16 Hue_byISO[24];
    u16 Sat_byISO[24];
    u8 GlobalSat;
} HSV2_PARA;

typedef struct
{
    HSV2_PARA paraAPI;
} HSV2_M;

typedef struct
{
    HSV2_PARA paraAPI[16];
} HSV2_A;

typedef struct
{
    s16 Hue[24];
    u16 Sat[24];
} HSV2_UnitCCM;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    HSV2_A paraAPI_A;
    HSV2_M paraAPI_M;
    HSV2_UnitCCM A_UnitCCM[16];
    HSV2_UnitCCM M_UnitCCM;
} IQAPI20_HSV2;

typedef struct
{
    u8 u8DarkGainLmtY;
    u8 u8DarkGainLmtC;
    u8 u8BrightGainLmtY;
    u8 u8BrightGainLmtC;
    u8 u8GlobalGainLmtY;
    u16 u16Strength;
} WDR_PARA;

typedef struct
{
    WDR_PARA paraAPI;
} WDR_M;

typedef struct
{
    WDR_PARA paraAPI[16];
} WDR_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    WDR_A paraAPI_A;
    WDR_M paraAPI_M;
} IQAPI20_WDR;

typedef struct
{
    u8 u8IrPosType;
    bool bRemovelEn;
    u16 Ratio_R[6];
    u16 Ratio_G[6];
    u16 Ratio_B[6];
} RGBIR_PARA;

typedef struct
{
    RGBIR_PARA paraAPI;
} RGBIR_M;

typedef struct
{
    RGBIR_PARA paraAPI[16];
} RGBIR_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    RGBIR_A paraAPI_A;
    RGBIR_M paraAPI_M;
} IQAPI20_RGBIR;

typedef struct
{
    u16 u16Start_X;
    u16 u16Start_Y;
    u16 u16Width;
    u8 u8Height;
    u16 u16Pre_Offset;
    u8 u8Pre_Offset_Sign;
    u16 u16Diff_TH;
    u16 u16Cmp_Ratio;
    u8 u8Frame_Num;
    u8 u8SW_Offset_En;
    u16 u16SW_Cmp_Ratio;
} FPN_PARA;

typedef struct
{
    FPN_PARA paraAPI;
} FPN_M;

typedef struct
{
    FPN_PARA paraAPI[16];
} FPN_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    FPN_A paraAPI_A;
    FPN_M paraAPI_M;
} IQAPI20_FPN;

typedef struct
{
    u8 u8DNR_Gain;
    u8 u8DNR_TBL_Y[16];
    u8 u8DNR_TBL_Luma[8];
} BDNR_PARA;

typedef struct
{
    BDNR_PARA paraAPI;
} BDNR_M;

typedef struct
{
    BDNR_PARA paraAPI[16];
} BDNR_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    BDNR_A paraAPI_A;
    BDNR_M paraAPI_M;
} IQAPI20_BDNR;

typedef struct
{
    u16 u16R_OFST;
    u16 u16G_OFST;
    u16 u16B_OFST;
    u16 u16STR;
} HDR16to12_PARA;

typedef struct
{
    HDR16to12_PARA paraAPI;
} HDR16to12_M;

typedef struct
{
    HDR16to12_PARA paraAPI[16];
} HDR16to12_A;

typedef struct
{
    bool APIen;
    API_MODE APImode;
    HDR16to12_A paraAPI_A;
    HDR16to12_M paraAPI_M;
} IQAPI20_HDR16to12;

typedef struct
{
    u16 u16Y_OFST;
    u16 u16U_OFST;
    u16 u16V_OFST;
    u16 u16Matrix[9];
} COLORTRANS_PARA;

typedef struct
{
    COLORTRANS_PARA paraAPI;
} COLORTRANS_M;

typedef struct
{
    bool APIen;
    COLORTRANS_M paraAPI_M;
} IQAPI20_COLORTRANS;

typedef enum
{
    APIID_AUTO = 0,
    APIID_FPN = 1,
    APIID_NR_BAYER = 2,
    APIID_CCM = 3,
    APIID_SAT = 4,
    APIID_OBC = 5,
    APIID_FCOLOR = 6,
    APIID_FCOLOR2 = 7,
    APIID_CR = 8,
    APIID_NR_DeSpike = 9,
    APIID_SHP = 10,
    APIID_SHP2 = 11,
    APIID_NR_3D = 12,
    APIID_BRI = 13,
    APIID_LIG = 14,
    APIID_CST = 15,
    APIID_GMA = 16,
    APIID_CTG = 17,
    APIID_CSA = 18,
    APIID_NR_NLM = 19,
    APIID_DEFOG = 20,
    APIID_DRC = 21,
    APIID_DPC = 22,
    APIID_HSV = 23,
    APIID_WDR_LOC = 24,
    APIID_RGBIR = 25,
    APIID_YUVGMA = 26,
    APIID_BDNR = 27,
    APIID_HDR16to12 = 28,
    APIID_COLORTRANS = 29,
    APIID_CCM2 = 30,
    APIID_HSV2 = 31,
    APIID_MAX = 32,
} IQAPI20_ENUM;

typedef struct
{
    u32 BypassCHK[32];
} IQAPI_Bypass;

typedef enum
{
    IQAPI_Bypass_OFF = 0,
    IQAPI_Bypass_ON = 1,
} IQAPI_BypassMode;

typedef struct
{
    u32 APICHK[32];
} IQAPI20_Trigger;

typedef int (*IQ_API20_SETNR_Bayer)(struct __IQAPI20_t *, IQAPI20_NR_BAYER *);
typedef int (*IQ_API20_GETNR_Bayer)(struct __IQAPI20_t *, IQAPI20_NR_BAYER *);
typedef int (*IQ_API20_SETNR_DeSpike)(struct __IQAPI20_t *, IQAPI20_NR_DeSpike *);
typedef int (*IQ_API20_GETNR_DeSpike)(struct __IQAPI20_t *, IQAPI20_NR_DeSpike *);
typedef int (*IQ_API20_SETNR_Luma)(struct __IQAPI20_t *, IQAPI20_NR_NLM *);
typedef int (*IQ_API20_GETNR_Luma)(struct __IQAPI20_t *, IQAPI20_NR_NLM *);
typedef int (*IQ_API20_SETNR_3D)(struct __IQAPI20_t *, IQAPI20_NR_3D *);
typedef int (*IQ_API20_GETNR_3D)(struct __IQAPI20_t *, IQAPI20_NR_3D *);
typedef int (*IQ_API20_SETCCM)(struct __IQAPI20_t *, IQAPI20_CCM *);
typedef int (*IQ_API20_GETCCM)(struct __IQAPI20_t *, IQAPI20_CCM *);
typedef int (*IQ_API20_SETCCM2)(struct __IQAPI20_t *, IQAPI20_CCM2 *);
typedef int (*IQ_API20_GETCCM2)(struct __IQAPI20_t *, IQAPI20_CCM2 *);
typedef int (*IQ_API20_SETSAT)(struct __IQAPI20_t *, IQAPI20_SAT *);
typedef int (*IQ_API20_GETSAT)(struct __IQAPI20_t *, IQAPI20_SAT *);
typedef int (*IQ_API20_SETOBC)(struct __IQAPI20_t *, IQAPI20_OBC *);
typedef int (*IQ_API20_GETOBC)(struct __IQAPI20_t *, IQAPI20_OBC *);
typedef int (*IQ_API20_SETFCOLOR)(struct __IQAPI20_t *, IQAPI20_FCOLOR *);
typedef int (*IQ_API20_GETFCOLOR)(struct __IQAPI20_t *, IQAPI20_FCOLOR *);
typedef int (*IQ_API20_SETFCOLOR2)(struct __IQAPI20_t *, IQAPI20_FCOLOR2 *);
typedef int (*IQ_API20_GETFCOLOR2)(struct __IQAPI20_t *, IQAPI20_FCOLOR2 *);
typedef int (*IQ_API20_SETCR)(struct __IQAPI20_t *, IQAPI20_CR *);
typedef int (*IQ_API20_GETCR)(struct __IQAPI20_t *, IQAPI20_CR *);
typedef int (*IQ_API20_SETSharpness)(struct __IQAPI20_t *, IQAPI20_SHP *);
typedef int (*IQ_API20_GETSharpness)(struct __IQAPI20_t *, IQAPI20_SHP *);
typedef int (*IQ_API20_SETSharpness2)(struct __IQAPI20_t *, IQAPI20_SHP2 *);
typedef int (*IQ_API20_GETSharpness2)(struct __IQAPI20_t *, IQAPI20_SHP2 *);
typedef int (*IQ_API20_SETBrightness)(struct __IQAPI20_t *, IQAPI20_BRI *);
typedef int (*IQ_API20_GETBrightness)(struct __IQAPI20_t *, IQAPI20_BRI *);
typedef int (*IQ_API20_SETLightness)(struct __IQAPI20_t *, IQAPI20_LIG *);
typedef int (*IQ_API20_GETLightness)(struct __IQAPI20_t *, IQAPI20_LIG *);
typedef int (*IQ_API20_SETContrast)(struct __IQAPI20_t *, IQAPI20_CST *);
typedef int (*IQ_API20_GETContrast)(struct __IQAPI20_t *, IQAPI20_CST *);
typedef int (*IQ_API20_SETGamma)(struct __IQAPI20_t *, IQAPI20_GMA *);
typedef int (*IQ_API20_GETGamma)(struct __IQAPI20_t *, IQAPI20_GMA *);
typedef int (*IQ_API20_SETYUVGamma)(struct __IQAPI20_t *, IQAPI20_YUVGMA *);
typedef int (*IQ_API20_GETYUVGamma)(struct __IQAPI20_t *, IQAPI20_YUVGMA *);
typedef int (*IQ_API20_SETColorToGray)(struct __IQAPI20_t *, IQAPI20_CTG *);
typedef int (*IQ_API20_GETColorToGray)(struct __IQAPI20_t *, IQAPI20_CTG *);
typedef int (*IQ_API20_SETColorStyleAdjust)(struct __IQAPI20_t *, IQAPI20_CSA *);
typedef int (*IQ_API20_GETColorStyleAdjust)(struct __IQAPI20_t *, IQAPI20_CSA *);
typedef int (*IQ_API20_SETDPC)(struct __IQAPI20_t *, IQAPI20_DPC *);
typedef int (*IQ_API20_GETDPC)(struct __IQAPI20_t *, IQAPI20_DPC *);
typedef int (*IQ_API20_SETHSV)(struct __IQAPI20_t *, IQAPI20_HSV *);
typedef int (*IQ_API20_GETHSV)(struct __IQAPI20_t *, IQAPI20_HSV *);
typedef int (*IQ_API20_SETHSV2)(struct __IQAPI20_t *, IQAPI20_HSV2 *);
typedef int (*IQ_API20_GETHSV2)(struct __IQAPI20_t *, IQAPI20_HSV2 *);
typedef int (*IQ_API20_SETWDR)(struct __IQAPI20_t *, IQAPI20_WDR *);
typedef int (*IQ_API20_GETWDR)(struct __IQAPI20_t *, IQAPI20_WDR *);
typedef int (*IQ_API20_SETRGBIR)(struct __IQAPI20_t *, IQAPI20_RGBIR *);
typedef int (*IQ_API20_GETRGBIR)(struct __IQAPI20_t *, IQAPI20_RGBIR *);
typedef int (*IQ_API20_SETFPN)(struct __IQAPI20_t *, IQAPI20_FPN *);
typedef int (*IQ_API20_GETFPN)(struct __IQAPI20_t *, IQAPI20_FPN *);
typedef int (*IQ_API20_SETBDNR)(struct __IQAPI20_t *, IQAPI20_BDNR *);
typedef int (*IQ_API20_GETBDNR)(struct __IQAPI20_t *, IQAPI20_BDNR *);
typedef int (*IQ_API20_SETHDR16to12)(struct __IQAPI20_t *, IQAPI20_HDR16to12 *);
typedef int (*IQ_API20_GETHDR16to12)(struct __IQAPI20_t *, IQAPI20_HDR16to12 *);
typedef int (*IQ_API20_SETCOLORTRANS)(struct __IQAPI20_t *, IQAPI20_COLORTRANS *);
typedef int (*IQ_API20_GETCOLORTRANS)(struct __IQAPI20_t *, IQAPI20_COLORTRANS *);
typedef int (*IQ_API20_SETBypassMode)(struct __IQAPI20_t *, IQAPI20_ENUM, IQAPI_BypassMode);
typedef int (*IQ_API20_GETBypassMode)(struct __IQAPI20_t *, IQAPI20_ENUM, IQAPI_BypassMode *);
struct __IQAPI20_t
{
    IQAPI20_NR_BAYER NRBayer;
    IQAPI20_NR_DeSpike NRDeSpike;
    IQAPI20_NR_NLM NRNlm;
    IQAPI20_NR_3D NR3D;
    IQAPI20_CCM CCM;
    IQAPI20_CCM2 CCM2;
    IQAPI20_SAT SAT;
    IQAPI20_OBC OBC;
    IQAPI20_FCOLOR FCOLOR;
    IQAPI20_FCOLOR2 FCOLOR2;
    IQAPI20_CR CR;
    IQAPI20_SHP SHP;
    IQAPI20_SHP2 SHP2;
    IQAPI20_BRI BRI;
    IQAPI20_LIG LIG;
    IQAPI20_CST CST;
    IQAPI20_GMA GMA;
    IQAPI20_YUVGMA YUVGMA;
    IQAPI20_CTG CTG;
    IQAPI20_CSA CSA;
    IQAPI20_DPC DPC;
    IQAPI20_HSV HSV;
    IQAPI20_HSV2 HSV2;
    IQAPI20_WDR WDR_LOC;
    IQAPI20_RGBIR RGBIR;
    IQAPI20_Trigger APITrigger;
    IQAPI20_FPN FPN;
    IQAPI20_BDNR BDNR;
    IQAPI20_HDR16to12 HDR16to12;
    IQAPI20_COLORTRANS COLORTRANS;
    IQAPI_Bypass BYPASS;
    IQAPI_BypassMode BYPASSMODE;
    IQ_API20_SETNR_Bayer pIQ_API20_SETNR_Bayer;
    IQ_API20_GETNR_Bayer pIQ_API20_GETNR_Bayer;
    IQ_API20_SETNR_DeSpike pIQ_API20_SETNR_DeSpike;
    IQ_API20_GETNR_DeSpike pIQ_API20_GETNR_DeSpike;
    IQ_API20_SETNR_Luma pIQ_API20_SETNR_Luma;
    IQ_API20_GETNR_Luma pIQ_API20_GETNR_Luma;
    IQ_API20_SETNR_3D pIQ_API20_SETNR_3D;
    IQ_API20_GETNR_3D pIQ_API20_GETNR_3D;
    IQ_API20_SETCCM pIQ_API20_SETCCM;
    IQ_API20_GETCCM pIQ_API20_GETCCM;
    IQ_API20_SETCCM2 pIQ_API20_SETCCM2;
    IQ_API20_GETCCM2 pIQ_API20_GETCCM2;
    IQ_API20_SETSAT pIQ_API20_SETSAT;
    IQ_API20_GETSAT pIQ_API20_GETSAT;
    IQ_API20_SETOBC pIQ_API20_SETOBC;
    IQ_API20_GETOBC pIQ_API20_GETOBC;
    IQ_API20_SETFCOLOR pIQ_API20_SETFCOLOR;
    IQ_API20_GETFCOLOR pIQ_API20_GETFCOLOR;
    IQ_API20_SETFCOLOR2 pIQ_API20_SETFCOLOR2;
    IQ_API20_GETFCOLOR2 pIQ_API20_GETFCOLOR2;
    IQ_API20_SETCR pIQ_API20_SETCR;
    IQ_API20_GETCR pIQ_API20_GETCR;
    IQ_API20_SETSharpness pIQ_API20_SETSharpness;
    IQ_API20_GETSharpness pIQ_API20_GETSharpness;
    IQ_API20_SETSharpness2 pIQ_API20_SETSharpness2;
    IQ_API20_GETSharpness2 pIQ_API20_GETSharpness2;
    IQ_API20_SETBrightness pIQ_API20_SETBrightness;
    IQ_API20_GETBrightness pIQ_API20_GETBrightness;
    IQ_API20_SETLightness pIQ_API20_SETLightness;
    IQ_API20_GETLightness pIQ_API20_GETLightness;
    IQ_API20_SETContrast pIQ_API20_SETContrast;
    IQ_API20_GETContrast pIQ_API20_GETContrast;
    IQ_API20_SETGamma pIQ_API20_SETGamma;
    IQ_API20_GETGamma pIQ_API20_GETGamma;
    IQ_API20_SETYUVGamma pIQ_API20_SETYUVGamma;
    IQ_API20_GETYUVGamma pIQ_API20_GETYUVGamma;
    IQ_API20_SETColorToGray pIQ_API20_SETColorToGray;
    IQ_API20_GETColorToGray pIQ_API20_GETColorToGray;
    IQ_API20_SETColorStyleAdjust pIQ_API20_SETColorStyleAdjust;
    IQ_API20_GETColorStyleAdjust pIQ_API20_GETColorStyleAdjust;
    IQ_API20_SETDPC pIQ_API20_SETDPC;
    IQ_API20_GETDPC pIQ_API20_GETDPC;
    IQ_API20_SETHSV pIQ_API20_SETHSV;
    IQ_API20_GETHSV pIQ_API20_GETHSV;
    IQ_API20_SETHSV2 pIQ_API20_SETHSV2;
    IQ_API20_GETHSV2 pIQ_API20_GETHSV2;
    IQ_API20_SETWDR pIQ_API20_SETWDR;
    IQ_API20_GETWDR pIQ_API20_GETWDR;
    IQ_API20_SETRGBIR pIQ_API20_SETRGBIR;
    IQ_API20_GETRGBIR pIQ_API20_GETRGBIR;
    IQ_API20_SETFPN pIQ_API20_SETFPN;
    IQ_API20_GETFPN pIQ_API20_GETFPN;
    IQ_API20_SETBDNR pIQ_API20_SETBDNR;
    IQ_API20_GETBDNR pIQ_API20_GETBDNR;
    IQ_API20_SETHDR16to12 pIQ_API20_SETHDR16to12;
    IQ_API20_GETHDR16to12 pIQ_API20_GETHDR16to12;
    IQ_API20_SETCOLORTRANS pIQ_API20_SETCOLORTRANS;
    IQ_API20_GETCOLORTRANS pIQ_API20_GETCOLORTRANS;
    IQ_API20_SETBypassMode pIQ_API20_SETBypassMode;
    IQ_API20_GETBypassMode pIQ_API20_GETBypassMode;
};

typedef struct __IQAPI20_t IQAPI20_t;
void IQAPI20_iq_init(IQAPI20_t *handle);
void IQAPI20_iq_buf_init(IQAPI20_t *handle);

#endif
