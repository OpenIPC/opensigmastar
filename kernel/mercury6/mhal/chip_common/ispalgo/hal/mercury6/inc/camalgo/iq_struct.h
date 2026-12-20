#ifndef _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_IQ_STRUCT_H_
#define _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_IQ_STRUCT_H_

#include "../../../../drv/common/ispalgo_types.h"

typedef struct
{
    MS_U8 data[1];
} IQ_NR3D_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_16to16_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_C2C_P1_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ALSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GE_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_NLM_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ACLUT_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_WDRGBL_CFG;

static char nameINIT[88][48];

static short unsigned int iq_INIT_offset[89] =
{
    0, 2, 4, 6, 8, 10, 12, 28,
    30, 32, 34, 36, 38, 40, 42, 44,
    46, 48, 50, 54, 58, 60, 62, 64,
    66, 68, 70, 72, 80, 88, 96, 104,
    106, 108, 110, 112, 114, 116, 118, 120,
    122, 124, 126, 128, 130, 132, 134, 136,
    138, 140, 142, 144, 146, 156, 166, 172,
    182, 192, 198, 212, 226, 236, 246, 252,
    266, 268, 270, 272, 274, 276, 278, 280,
    282, 284, 286, 288, 290, 292, 294, 296,
    298, 300, 302, 304, 306, 308, 310, 312,
    314,
};

typedef struct
{
    MS_U8 data[316];
} IQ_INIT_CFG;

static char nameDECOMP[17][48] =
{
    "IQ_DECOMP_EN",
    "IQ_DECOMP_R0_F0",
    "IQ_DECOMP_R0_F1",
    "IQ_DECOMP_R0_F2",
    "IQ_DECOMP_R1_F0",
    "IQ_DECOMP_R1_F1",
    "IQ_DECOMP_R1_F2",
    "IQ_DECOMP_R2_F0",
    "IQ_DECOMP_R2_F1",
    "IQ_DECOMP_R2_F2",
    "IQ_DECOMP_R3_F0",
    "IQ_DECOMP_R3_F1",
    "IQ_DECOMP_R3_F2",
    "IQ_DECOMP_RANGE0",
    "IQ_DECOMP_RANGE1",
    "IQ_DECOMP_RANGE2",
    "IQ_DECOMP_FORMAT",
};

static short unsigned int iq_DECOMP_offset[18] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 30,
    32, 34,
};

typedef struct
{
    MS_U8 data[36];
} IQ_DECOMP_CFG;

static char nameBNR[10][48] =
{
    "IQ_BNR_EN",
    "IQ_BNR_SPF_DPC_EN",
    "IQ_BNR_G_MIX_EN",
    "IQ_BNR_G_KSIZE_SEL",
    "IQ_BNR_FILTER_STR",
    "IQ_BNR_WEI_X",
    "IQ_BNR_WEICNT_TH",
    "IQ_BNR_WEICNT_Y",
    "IQ_BNR_WEICNT_SLOPE",
    "IQ_BNR_WEI_Y",
};

static short unsigned int iq_BNR_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    18, 22, 54,
};

typedef struct
{
    MS_U8 data[56];
} IQ_BNR_CFG;

static char nameNR3D[72][48] =
{
    "IQ_NR3D_EN",
    "IQ_NR3D_SAD_H_SEL",
    "IQ_NR3D_SW_DBG_EN",
    "IQ_NR3D_DIFF_BLUR_DF_OFST",
    "IQ_NR3D_DIFF_BLUR_DF_SFT",
    "IQ_NR3D_STR",
    "IQ_NR3D_STR_FIR",
    "IQ_NR3D_STICKY_SOLVER_EN",
    "IQ_NR3D_STICKY_SOLVER_TH",
    "IQ_NR3D_STICKY_SOLVER_EN_TH",
    "IQ_NR3D_HISTW_LUT_M2S",
    "IQ_NR3D_DS_PREHIST_SEL",
    "IQ_NR3D_HIST_MOT_MAP_SW",
    "IQ_NR3D_HIST_UPDATE_PERIOD",
    "IQ_NR3D_ALPHA_REFINE_ENABLE",
    "IQ_NR3D_AR_MOT_TH",
    "IQ_NR3D_AR_LUMA_TH",
    "IQ_NR3D_AR_MOT_SLOPE",
    "IQ_NR3D_AR_LUMA_SLOPE",
    "IQ_NR3D_IIR_BLENDING_W",
    "IQ_NR3D_IIR_BLENDING_WB_W",
    "IQ_NR3D_PR_EN",
    "IQ_NR3D_PR_PFC_DIFF_TH",
    "IQ_NR3D_PR_MOT_TH",
    "IQ_NR3D_PR_MOT_SLOPE",
    "IQ_NR3D_PR_CONTRAST_TH",
    "IQ_NR3D_PR_CONTRAST_SLOPE",
    "IQ_NR3D_PR_RATIO_CONF",
    "IQ_NR3D_NOISE_MEAN_R",
    "IQ_NR3D_NOISE_MEAN_G",
    "IQ_NR3D_NOISE_MEAN_B",
    "IQ_NR3D_NOISE_STD_R",
    "IQ_NR3D_NOISE_STD_G",
    "IQ_NR3D_NOISE_STD_B",
    "IQ_NR3D_NOISE_MEAN_R_HDR",
    "IQ_NR3D_NOISE_MEAN_G_HDR",
    "IQ_NR3D_NOISE_MEAN_B_HDR",
    "IQ_NR3D_NOISE_STD_R_HDR",
    "IQ_NR3D_NOISE_STD_G_HDR",
    "IQ_NR3D_NOISE_STD_B_HDR",
    "IQ_NR3D_SW_K1",
    "IQ_NR3D_SW_K2",
    "IQ_NR3D_MOTION_TH_R",
    "IQ_NR3D_MOTION_TH_G",
    "IQ_NR3D_MOTION_TH_B",
    "IQ_NR3D_MOTION_GAIN_R",
    "IQ_NR3D_MOTION_GAIN_G",
    "IQ_NR3D_MOTION_GAIN_B",
    "IQ_NR3D_LUT",
    "IQ_NR3D_NPF_NODE_DIST",
    "IQ_NR3D_COMPRESS_ENABLE",
    "IQ_NR3D_COMP_ENC_TRUN_RND",
    "IQ_NR3D_COMP_DE_TR_ROUND_MD",
    "IQ_NR3D_COMP_DE_TR_ROUND_ZERO",
    "IQ_NR3D_COMPRESS_EDGEFIRST_ENABLE",
    "IQ_NR3D_DPCM_STEPSIZE_EXPANSION_EN",
    "IQ_NR3D_DPCM_PMIN_LSB_UPDATE_EN",
    "IQ_NR3D_DPCM_SWING_ROUNDER_EN",
    "IQ_NR3D_TR_EXT_EN",
    "IQ_NR3D_AUTO_SWING_ROUNDER_EN",
    "IQ_NR3D_CURVE_MODE_EN",
    "IQ_NR3D_COMPRESS_EDGEFIRST_FINALTH",
    "IQ_NR3D_COMPRESS_EDGEMIN_TH",
    "IQ_NR3D_COMPRESS_EDGEMIN_RATIO",
    "IQ_NR3D_EDGE_DIFFMIN_TH",
    "IQ_NR3D_MODE_EN",
    "IQ_NR3D_TR_EXT_RB",
    "IQ_NR3D_MODE_DEFINITION",
    "IQ_NR3D_COMP_LUT_OUT",
    "IQ_NR3D_COMP_LUT_IN",
    "IQ_NR3D_COMP_LUT_SLOPE",
    "IQ_NR3D_UNCOM_LUT_SLOPE",
};

static short unsigned int iq_NR3D_offset[73] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 36, 38, 40, 56, 58,
    60, 62, 64, 66, 82, 98, 100, 102,
    104, 106, 108, 110, 114, 138, 162, 186,
    210, 234, 258, 282, 306, 330, 354, 378,
    402, 404, 406, 430, 454, 478, 502, 526,
    550, 582, 594, 596, 598, 600, 602, 604,
    606, 608, 610, 612, 614, 616, 618, 620,
    622, 624, 636, 638, 650, 666, 696, 728,
    760,
};

typedef struct
{
    MS_U8 data[762];
} IQ_NR3D_CFG;

static char nameOBC[10][48] =
{
    "IQ_OBC_EN",
    "IQ_OBC_DITHER_EN",
    "IQ_OBC_R_OFST",
    "IQ_OBC_GR_OFST",
    "IQ_OBC_GB_OFST",
    "IQ_OBC_B_OFST",
    "IQ_OBC_R_GAIN",
    "IQ_OBC_GR_GAIN",
    "IQ_OBC_GB_GAIN",
    "IQ_OBC_B_GAIN",
};

static short unsigned int iq_OBC_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_CFG;

static char nameOBC_P1[10][48] =
{
    "IQ_OBC_P1_EN",
    "IQ_OBC_P1_DITHER_EN",
    "IQ_OBC_P1_R_OFST",
    "IQ_OBC_P1_GR_OFST",
    "IQ_OBC_P1_GB_OFST",
    "IQ_OBC_P1_B_OFST",
    "IQ_OBC_P1_R_GAIN",
    "IQ_OBC_P1_GR_GAIN",
    "IQ_OBC_P1_GB_GAIN",
    "IQ_OBC_P1_B_GAIN",
};

static short unsigned int iq_OBC_P1_offset[11] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_P1_CFG;

static char nameLSC[11][48] =
{
    "IQ_LSC_EN",
    "IQ_LSC_DITH_EN",
    "IQ_LSC_CENTER_X",
    "IQ_LSC_CENTER_Y",
    "IQ_LSC_SHIFT",
    "IQ_LSC_GLB_GAIN",
    "IQ_LSC_RATE_X",
    "IQ_LSC_RATE_Y",
    "IQ_LSC_R_GAIN_TABLE",
    "IQ_LSC_G_GAIN_TABLE",
    "IQ_LSC_B_GAIN_TABLE",
};

static short unsigned int iq_LSC_offset[12] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 80, 144, 208,
};

typedef struct
{
    MS_U8 data[210];
} IQ_LSC_CFG;

static char nameALSC[16][48] =
{
    "IQ_ALSC_EN",
    "IQ_ALSC_DITHER_EN",
    "IQ_ALSC_PORTRAIT_EN",
    "IQ_ALSC_OFFSETX",
    "IQ_ALSC_OFFSETY",
    "IQ_ALSC_GTBL_WIDTH_M1",
    "IQ_ALSC_GTBL_HEIGHT_M1",
    "IQ_ALSC_GTBL_PITCH",
    "IQ_ALSC_SCALE_X",
    "IQ_ALSC_SCALE_Y",
    "IQ_ALSC_DEL_X_LUT",
    "IQ_ALSC_DEL_Y_LUT",
    "IQ_ALSC_CCT_THR",
    "IQ_ALSC_R_GAIN_TABLE",
    "IQ_ALSC_G_GAIN_TABLE",
    "IQ_ALSC_B_GAIN_TABLE",
};

static short unsigned int iq_ALSC_offset[17] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 46, 72, 74, 992, 1910,
    2828,
};

typedef struct
{
    MS_U8 data[2830];
} IQ_ALSC_CFG;

static char nameHDR[68][48] =
{
    "IQ_HDR_EN",
    "IQ_HDR_MOTION_BLEND_LUMA_EN",
    "IQ_HDR_LONG_OBC_EN",
    "IQ_HDR_LONG_WBG_EN",
    "IQ_HDR_SHORT_OBC_EN",
    "IQ_HDR_SHORT_WBG_EN",
    "IQ_HDR_DBG_MODE",
    "IQ_HDR_SENSOR_EXP_RATIO",
    "IQ_HDR_VAL_SCALING",
    "IQ_HDR_NR_EN",
    "IQ_HDR_VAR_CNT",
    "IQ_HDR_VAR_TH",
    "IQ_HDR_EDGE_TH1",
    "IQ_HDR_EDGE_TH2",
    "IQ_HDR_NR_BLEND_NORM",
    "IQ_HDR_RATIO",
    "IQ_HDR_C_REF_SEL",
    "IQ_HDR_DYN_RATIO_EN",
    "IQ_HDR_BIN_WIDTH_NORM",
    "IQ_HDR_BIN_X_TH1",
    "IQ_HDR_BIN_X_TH2",
    "IQ_HDR_UPPER_BND",
    "IQ_HDR_LOWER_BND",
    "IQ_HDR_DYN_RATIO",
    "IQ_HDR_Y_SRC_SEL",
    "IQ_HDR_MOTION_LUMA_SEL",
    "IQ_HDR_MOTION_MAXVAL_MODE",
    "IQ_HDR_NOISE_LEVEL_LUMA_SEL",
    "IQ_HDR_MOTION_TABLE_SEL",
    "IQ_HDR_YWT_TH1",
    "IQ_HDR_YWT_TH2",
    "IQ_HDR_YWT_NORM",
    "IQ_HDR_MOTION_TH",
    "IQ_HDR_NOISE_LEVEL",
    "IQ_HDR_MOTION_NORM_FACTOR",
    "IQ_HDR_MOTION_BLEND_LUMA_TH",
    "IQ_HDR_MOTIONP_ADJ_X",
    "IQ_HDR_MOTIONP_ADJ_Y",
    "IQ_HDR_MOTIONN_ADJ_X",
    "IQ_HDR_MOTIONN_ADJ_Y",
    "IQ_HDR_EXP_RATIO",
    "IQ_HDR_OB_ADD_OFT_R",
    "IQ_HDR_OB_ADD_OFT_GR",
    "IQ_HDR_OB_ADD_OFT_GB",
    "IQ_HDR_OB_ADD_OFT_B",
    "IQ_HDR_SHORT_YC_UP",
    "IQ_HDR_LUMA_OB_MINUS_OFT_R",
    "IQ_HDR_LUMA_OB_MINUS_OFT_GR",
    "IQ_HDR_LUMA_OB_MINUS_OFT_GB",
    "IQ_HDR_LUMA_OB_MINUS_OFT_B",
    "IQ_HDR_LONG_OBC_OFT_R",
    "IQ_HDR_LONG_OBC_OFT_GR",
    "IQ_HDR_LONG_OBC_OFT_GB",
    "IQ_HDR_LONG_OBC_OFT_B",
    "IQ_HDR_LONG_WBG_GAIN_R",
    "IQ_HDR_LONG_WBG_GAIN_GR",
    "IQ_HDR_LONG_WBG_GAIN_GB",
    "IQ_HDR_LONG_WBG_GAIN_B",
    "IQ_HDR_LONG_CLIP_UB",
    "IQ_HDR_SHORT_OBC_OFT_R",
    "IQ_HDR_SHORT_OBC_OFT_GR",
    "IQ_HDR_SHORT_OBC_OFT_GB",
    "IQ_HDR_SHORT_OBC_OFT_B",
    "IQ_HDR_SHORT_WBG_GAIN_R",
    "IQ_HDR_SHORT_WBG_GAIN_GR",
    "IQ_HDR_SHORT_WBG_GAIN_GB",
    "IQ_HDR_SHORT_WBG_GAIN_B",
    "IQ_HDR_SHORT_CLIP_UB",
};

static short unsigned int iq_HDR_offset[69] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46,
    78, 80, 82, 84, 86, 88, 90, 92,
    94, 96, 128, 130, 132, 138, 152, 158,
    172, 174, 176, 178, 180, 182, 184, 188,
    192, 196, 200, 202, 204, 206, 208, 210,
    212, 214, 216, 218, 220, 222, 224, 226,
    228, 230, 232, 234, 236,
};

typedef struct
{
    MS_U8 data[238];
} IQ_HDR_CFG;

static char nameGAMA_16to12[5][48] =
{
    "IQ_GAMA_16to12_EN",
    "IQ_GAMA_16to12_IN",
    "IQ_GAMA_16to12_OUT",
    "IQ_GAMA_16to12_SLOPE",
    "IQ_GAMA_16to12_DEGAMA_SLOPE",
};

static short unsigned int iq_GAMA_16to12_offset[6] =
{
    0, 2, 32, 62, 94, 158,
};

typedef struct
{
    MS_U8 data[160];
} IQ_GAMA_16to12_CFG;

static char nameDPC[40][48] =
{
    "IQ_DPC_EN",
    "IQ_DPC_MODE",
    "IQ_DPC_EDGE_MODE",
    "IQ_DPC_LIGHT_EN",
    "IQ_DPC_DARK_EN",
    "IQ_DPC_BLEND_EN",
    "IQ_DPC_TH_R",
    "IQ_DPC_TH_GR",
    "IQ_DPC_TH_GB",
    "IQ_DPC_TH_B",
    "IQ_DPC_NEI_SMOOTH",
    "IQ_DPC_NEI_DELTA_TH",
    "IQ_DPC_NEI_DELTA_SFT_X",
    "IQ_DPC_NEI_DELTA_GAIN",
    "IQ_DPC_COLOR_RATIO_LR",
    "IQ_DPC_COLOR_RATIO_LGR",
    "IQ_DPC_COLOR_RATIO_LGB",
    "IQ_DPC_COLOR_RATIO_LB",
    "IQ_DPC_COLOR_RATIO_LOFF",
    "IQ_DPC_COLOR_RATIO_DR",
    "IQ_DPC_COLOR_RATIO_DGR",
    "IQ_DPC_COLOR_RATIO_DGB",
    "IQ_DPC_COLOR_RATIO_DB",
    "IQ_DPC_COLOR_RATIO_DOFF",
    "IQ_DPC_THR_LUT_IN",
    "IQ_DPC_THR_LUT_OUT",
    "IQ_DPC_THR_LUT_SLOPE",
    "IQ_DPC_Y_LUT_IN",
    "IQ_DPC_Y_LUT_OUT",
    "IQ_DPC_Y_LUT_SLOPE",
    "IQ_DPC_SORT_EN",
    "IQ_DPC_SORT_R_EN",
    "IQ_DPC_SORT_GR_EN",
    "IQ_DPC_SORT_GB_EN",
    "IQ_DPC_SORT_B_EN",
    "IQ_DPC_SORT_1x3_MODE_EN",
    "IQ_DPC_SORT_LUMTBL_X",
    "IQ_DPC_SORT_LUMTBL_L",
    "IQ_DPC_SORT_LUMTBL_D",
    "IQ_DPC_SORT_LUMTBL_S",
};

static short unsigned int iq_DPC_offset[41] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 30, 36, 38,
    40, 42, 44, 46, 48, 50, 52, 54,
    56, 66, 76, 88, 98, 108, 120, 122,
    124, 126, 128, 130, 132, 138, 150, 162,
    174,
};

typedef struct
{
    MS_U8 data[176];
} IQ_DPC_CFG;

static char nameANTICT[8][48] =
{
    "IQ_ANTICT_EN",
    "IQ_ANTICT_LPF_EN",
    "IQ_ANTICT_Y_EN",
    "IQ_ANTICT_TH",
    "IQ_ANTICT_SFT",
    "IQ_ANTICT_TH_OFFSET",
    "IQ_ANTICT_Y_SHIFT",
    "IQ_ANTICT_Y_LUT",
};

static short unsigned int iq_ANTICT_offset[9] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    30,
};

typedef struct
{
    MS_U8 data[32];
} IQ_ANTICT_CFG;

static char nameRGBIR[12][48] =
{
    "IQ_RGBIR_EN",
    "IQ_RGBIR_MODE4x4",
    "IQ_RGBIR_MODE",
    "IQ_RGBIR_OFFSET_EN",
    "IQ_RGBIR_HIST_IR_EN",
    "IQ_RGBIR_IMONITOR_EN",
    "IQ_RGBIR_OFT_RATIO_BY_Y",
    "IQ_RGBIR_OFT_R_RATIO_BY_Y",
    "IQ_RGBIR_OFT_G_RATIO_BY_Y",
    "IQ_RGBIR_OFT_B_RATIO_BY_Y",
    "IQ_RGBIR_OFT_CMP_RATIO",
    "IQ_RGBIR_DIR_SCALER",
};

static short unsigned int iq_RGBIR_offset[13] =
{
    0, 2, 4, 6, 8, 10, 12, 18,
    30, 42, 54, 56, 58,
};

typedef struct
{
    MS_U8 data[60];
} IQ_RGBIR_CFG;

static char nameWDRLOC[42][48] =
{
    "IQ_WDRLOC_EN",
    "IQ_WDRLOC_BOXNUM",
    "IQ_WDRLOC_WINW",
    "IQ_WDRLOC_WINH",
    "IQ_WDRLOC_RECI_WW",
    "IQ_WDRLOC_RECI_WH",
    "IQ_WDRLOC_ACDC_EN",
    "IQ_WDRLOC_BNDL_DC",
    "IQ_WDRLOC_FRAME_1ST_EN",
    "IQ_WDRLOC_TRUNC_EN",
    "IQ_WDRLOC_F_BYPASS",
    "IQ_WDRLOC_BLEND_GAMMA",
    "IQ_WDRLOC_ALPHA_GAMMA",
    "IQ_WDRLOC_SAT_SRC",
    "IQ_WDRLOC_BLEND_V",
    "IQ_WDRLOC_BYPASS",
    "IQ_WDRLOC_STRENGTH",
    "IQ_WDRLOC_BOXW",
    "IQ_WDRLOC_BOXH",
    "IQ_WDRLOC_BOX_XNUM_M1",
    "IQ_WDRLOC_BOX_YNUM_M1",
    "IQ_WDRLOC_RECI_MW",
    "IQ_WDRLOC_RECI_MH",
    "IQ_WDRLOC_FRAMEW_M1_LOCAL",
    "IQ_WDRLOC_FRAMEH_M1_LOCAL",
    "IQ_WDRLOC_OPSMINCNT",
    "IQ_WDRLOC_SYN_L",
    "IQ_WDRLOC_SYN_C",
    "IQ_WDRLOC_SYN_SLP",
    "IQ_WDRLOC_AMPLIMIT_BRIGHT",
    "IQ_WDRLOC_AMPLIMIT_DARK",
    "IQ_WDRLOC_ACGAIN",
    "IQ_WDRLOC_OPS_S",
    "IQ_WDRLOC_OPS_V",
    "IQ_WDRLOC_FB_S",
    "IQ_WDRLOC_FB_V",
    "IQ_WDRLOC_FB_S_HDR",
    "IQ_WDRLOC_FB_V_HDR",
    "IQ_WDRLOC_ALPHA_C",
    "IQ_WDRLOC_LINEAR_C",
    "IQ_WDRLOC_NONLINEAR_C",
    "IQ_WDRLOC_SAT_C",
};

static short unsigned int iq_WDRLOC_offset[43] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 42, 44, 46,
    48, 50, 52, 54, 56, 58, 60, 62,
    64, 72, 88, 120, 184, 216, 280, 346,
    412, 478, 512,
};

typedef struct
{
    MS_U8 data[514];
} IQ_WDRLOC_CFG;

static char nameSpikeNR[15][48] =
{
    "IQ_SpikeNR_EN",
    "IQ_SpikeNR_Y_EN",
    "IQ_SpikeNR_NR_COEF",
    "IQ_SpikeNR_P_THRD",
    "IQ_SpikeNR_P_THRD_1",
    "IQ_SpikeNR_P_THRD_2",
    "IQ_SpikeNR_D_11_21_STEP",
    "IQ_SpikeNR_D_31_STEP",
    "IQ_SpikeNR_YP_22_STEP",
    "IQ_SpikeNR_P_THRD_3",
    "IQ_SpikeNR_BLEND_IN",
    "IQ_SpikeNR_BLEND_OUT",
    "IQ_SpikeNR_BLEND_SLOPE",
    "IQ_SpikeNR_SRC_BASE",
    "IQ_SpikeNR_Y_LUT",
};

static short unsigned int iq_SpikeNR_offset[16] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 30, 40, 52, 54, 70,
};

typedef struct
{
    MS_U8 data[72];
} IQ_SpikeNR_CFG;

static char nameSDC[7][48] =
{
    "IQ_SDC_EN",
    "IQ_SDC_NO",
    "IQ_SDC_CROP_X",
    "IQ_SDC_CROP_Y",
    "IQ_SDC_CROP_X_END",
    "IQ_SDC_CROP_Y_END",
    "IQ_SDC_TBL",
};

static short unsigned int iq_SDC_offset[8] =
{
    0, 2, 4, 6, 8, 10, 12, 1036,
};

typedef struct
{
    MS_U8 data[1038];
} IQ_SDC_CFG;

static char nameDM[33][48] =
{
    "IQ_DM_EN",
    "IQ_DM_DEMOIRE_EN",
    "IQ_DM_HDTL_EN",
    "IQ_DM_MDTL_EN",
    "IQ_DM_SMOOTH_EN",
    "IQ_DM_DBG_MODE",
    "IQ_DM_BYPASS",
    "IQ_DM_HBLANK",
    "IQ_DM_ALPHA",
    "IQ_DM_ISO_TH",
    "IQ_DM_GRADIENT_THRD",
    "IQ_DM_BYPASS_COLORCHECK",
    "IQ_DM_COLOR_OFT",
    "IQ_DM_COLOR_RATIO",
    "IQ_DM_HDTL_GAIN_X",
    "IQ_DM_HDTL_GAIN_YN",
    "IQ_DM_HDTL_GAIN_YP",
    "IQ_DM_MDTL_GAIN_X",
    "IQ_DM_MDTL_GAIN_YN",
    "IQ_DM_MDTL_GAIN_YP",
    "IQ_DM_SMOOTH_RANGE",
    "IQ_DM_SMOOTH_STR",
    "IQ_DM_DEMOIRE_COLOR_SPACE_SEL",
    "IQ_DM_DEMOIRE_RBVAR_MODE_SEL",
    "IQ_DM_DEMOIRE_FD_MODE_SEL",
    "IQ_DM_DEMOIRE_PRESERVE",
    "IQ_DM_DEMOIRE_COR",
    "IQ_DM_DEMOIRE_STR",
    "IQ_DM_CDW_EDGE_PRESERVE",
    "IQ_DM_CDW_COR",
    "IQ_DM_CDW_STR",
    "IQ_DM_CDW_REMAP_X",
    "IQ_DM_CDW_REMAP_Y",
};

static short unsigned int iq_DM_offset[34] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 36,
    44, 52, 60, 68, 76, 78, 80, 82,
    84, 86, 88, 90, 92, 94, 96, 98,
    102, 106,
};

typedef struct
{
    MS_U8 data[108];
} IQ_DM_CFG;

static char nameCCM[6][48] =
{
    "IQ_CCM_EN",
    "IQ_CCM_KEEP_HUE_EN",
    "IQ_CCM_HUE_TH",
    "IQ_CCM_COEFF",
    "IQ_CCM_SAT_GAIN",
    "IQ_CCM_CCT_THR",
};

static short unsigned int iq_CCM_offset[7] =
{
    0, 2, 4, 6, 24, 26, 58,
};

typedef struct
{
    MS_U8 data[60];
} IQ_CCM_CFG;

static char nameHSV[3][48] =
{
    "IQ_HSV_EN",
    "IQ_HSV_HUE",
    "IQ_HSV_SAT",
};

static short unsigned int iq_HSV_offset[4] =
{
    0, 2, 26, 50,
};

typedef struct
{
    MS_U8 data[52];
} IQ_HSV_CFG;

static char nameGAMA_C2A_ISP[6][48] =
{
    "IQ_GAMA_C2A_ISP_EN",
    "IQ_GAMA_C2A_ISP_LUT_R",
    "IQ_GAMA_C2A_ISP_LUT_G",
    "IQ_GAMA_C2A_ISP_LUT_B",
    "IQ_GAMA_C2A_ISP_MAX_EN",
    "IQ_GAMA_C2A_ISP_MAX_DATA",
};

static short unsigned int iq_GAMA_C2A_ISP_offset[7] =
{
    0, 2, 514, 1026, 1538, 1540, 1542,
};

typedef struct
{
    MS_U8 data[1544];
} IQ_GAMA_C2A_ISP_CFG;

static char nameR2Y[3][48] =
{
    "IQ_R2Y_EN",
    "IQ_R2Y_COEFF",
    "IQ_R2Y_Y_ADD_16_POST_EN",
};

static short unsigned int iq_R2Y_offset[4] =
{
    0, 2, 20, 22,
};

typedef struct
{
    MS_U8 data[24];
} IQ_R2Y_CFG;

static char nameYEE[89][48] =
{
    "IQ_YEE_EN",
    "IQ_YEE_MOT_EN",
    "IQ_YEE_EE_STDV_GAIN",
    "IQ_YEE_EE_STDV_GAIN_SFT_X",
    "IQ_YEE_EE_ADJBYHUE",
    "IQ_YEE_EE_SAT_TH",
    "IQ_YEE_EE_SAT_SLOPE",
    "IQ_YEE_EE_SAT_LOWBOUND",
    "IQ_YEE_EE_SAT_OFFSET",
    "IQ_YEE_YUV2RGB_M",
    "IQ_YEE_RGB2YUV_M",
    "IQ_YEE_EE_MERGE_EN",
    "IQ_YEE_EE_CBCR_EN",
    "IQ_YEE_EE_DBG_EN",
    "IQ_YEE_EE_GAINBYHUE_EN",
    "IQ_YEE_SBL_SFT_X",
    "IQ_YEE_SBL_LUT_Y",
    "IQ_YEE_DIR_GAIN_H",
    "IQ_YEE_ALL_GAIN_H",
    "IQ_YEE_DIR_GAIN_M",
    "IQ_YEE_ALL_GAIN_M",
    "IQ_YEE_LIMIT_H",
    "IQ_YEE_LIMIT_M",
    "IQ_YEE_COR1_DIR_H",
    "IQ_YEE_COR1_ALL_H",
    "IQ_YEE_COR1_DIR_M",
    "IQ_YEE_COR1_ALL_M",
    "IQ_YEE_DIR_GAIN_ML",
    "IQ_YEE_ALL_GAIN_ML",
    "IQ_YEE_LIMIT_ML",
    "IQ_YEE_COR1_DIR_ML",
    "IQ_YEE_COR1_ALL_ML",
    "IQ_YEE_SW_YEE_AUTO_PROFILE",
    "IQ_YEE_SW_YEE_GAIN_SMOOTH",
    "IQ_YEE_LUMA_SEG",
    "IQ_YEE_SMOT",
    "IQ_YEE_MOT_NR_STR",
    "IQ_YEE_MOT_NR_GAIN",
    "IQ_YEE_MOT_GAIN_STDV",
    "IQ_YEE_DN_RATIO_SFT_X",
    "IQ_YEE_DN_RATIO",
    "IQ_YEE_NN_RATIO_SFT_X",
    "IQ_YEE_NN_RATIO",
    "IQ_YEE_DNRSEL",
    "IQ_YEE_NNRSEL",
    "IQ_YEE_MOTIONNRSEL",
    "IQ_YEE_LABEL_SEL",
    "IQ_YEE_STATE_COR",
    "IQ_YEE_STATE_GAIN",
    "IQ_YEE_STATE_SFT",
    "IQ_YEE_MID_DIR_MOT",
    "IQ_YEE_MID_ALL_MOT",
    "IQ_YEE_HIGH_DIR",
    "IQ_YEE_HIGH_ALL",
    "IQ_YEE_DTL_EN",
    "IQ_YEE_DTL_GAIN",
    "IQ_YEE_DTL_STR",
    "IQ_YEE_DTL_MOT_GAIN",
    "IQ_YEE_LABELE_WEISTR",
    "IQ_YEE_LABELN_WEISTR",
    "IQ_YEE_N_AREA_GAIN",
    "IQ_YEE_STDVY",
    "IQ_YEE_STDV_GAIN_SFT_X",
    "IQ_YEE_STDV_GAIN",
    "IQ_YEE_FIL_SFT",
    "IQ_YEE_FIL_CLP_MIN",
    "IQ_YEE_FIL_CLP_MAX",
    "IQ_YEE_FIL_RATIO",
    "IQ_YEE_FIL_CENTER",
    "IQ_YEE_EDGE_GAIN",
    "IQ_YEE_COR_MOT_GAIN",
    "IQ_YEE_COR_P",
    "IQ_YEE_COR_N",
    "IQ_YEE_SCALE_P",
    "IQ_YEE_SCALE_N",
    "IQ_YEE_ETC_SFT_X",
    "IQ_YEE_ETC_P",
    "IQ_YEE_ETC_N",
    "IQ_YEE_OVERSHOOT_TH",
    "IQ_YEE_UNDERSHOOT_TH",
    "IQ_YEE_GAIN_BYMOT",
    "IQ_YEE_BOUNDARY_TH_Y",
    "IQ_YEE_BOUNDARY_LUT_GAIN",
    "IQ_YEE_BOUNDARY_SFT_X",
    "IQ_YEE_BOUNDARY_LUT",
    "IQ_YEE_ROI_EN",
    "IQ_YEE_ROI_STR",
    "IQ_YEE_HIGH_DIR_MOT",
    "IQ_YEE_HIGH_ALL_MOT",
};

static short unsigned int iq_YEE_offset[90] =
{
    0, 2, 4, 12, 18, 42, 44, 46,
    48, 50, 68, 86, 88, 90, 92, 94,
    100, 106, 108, 110, 112, 114, 116, 118,
    120, 122, 124, 126, 128, 130, 132, 134,
    136, 138, 140, 156, 172, 188, 190, 206,
    212, 220, 226, 234, 236, 238, 240, 242,
    244, 246, 248, 280, 312, 318, 324, 326,
    328, 330, 362, 380, 398, 400, 410, 416,
    424, 426, 428, 430, 432, 434, 436, 452,
    462, 472, 482, 492, 498, 512, 526, 528,
    530, 546, 556, 566, 572, 580, 582, 590,
    622, 654,
};

typedef struct
{
    MS_U8 data[656];
} IQ_YEE_CFG;

static char nameXNR[18][48] =
{
    "IQ_XNR_EN",
    "IQ_XNR_DW_TH_U",
    "IQ_XNR_DW_TH_V",
    "IQ_XNR_DW_TH_BND_U",
    "IQ_XNR_DW_TH_BND_V",
    "IQ_XNR_MEAN_YTH",
    "IQ_XNR_MEAN_UTH",
    "IQ_XNR_MEAN_VTH",
    "IQ_XNR_MED_YTH",
    "IQ_XNR_MED_UTH",
    "IQ_XNR_MED_VTH",
    "IQ_XNR_MODE",
    "IQ_XNR_DUV_LW",
    "IQ_XNR_DUV_GAP",
    "IQ_XNR_MOT_Y_TH_INC",
    "IQ_XNR_MOT_U_TH_INC",
    "IQ_XNR_MOT_V_TH_INC",
    "IQ_XNR_BLEND",
};

static short unsigned int iq_XNR_offset[19] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 36,
};

typedef struct
{
    MS_U8 data[38];
} IQ_XNR_CFG;

static char nameSIIR[18][48] =
{
    "IQ_SIIR_EN",
    "IQ_SIIR_BYMOT_EN",
    "IQ_SIIR_WEIDIFF_SFT",
    "IQ_SIIR_SIGSLOPE_X",
    "IQ_SIIR_SIGMAX_X",
    "IQ_SIIR_SIGCOR_X",
    "IQ_SIIR_SIGSLOPE_Y",
    "IQ_SIIR_SIGMAX_Y",
    "IQ_SIIR_SIGCOR_Y",
    "IQ_SIIR_MOTION_CLIP_GAIN",
    "IQ_SIIR_MOTION_CLIP",
    "IQ_SIIR_KER_DYLIM",
    "IQ_SIIR_WEIGHT_Y_Y",
    "IQ_SIIR_WEIGHT_Y_CB",
    "IQ_SIIR_WEIGHT_Y_CR",
    "IQ_SIIR_WEIGHT_Y_DY",
    "IQ_SIIR_MOTION_CGAIN",
    "IQ_SIIR_KER_MOTLIM",
};

static short unsigned int iq_SIIR_offset[19] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 30, 38, 46, 54,
    62, 78, 94,
};

typedef struct
{
    MS_U8 data[96];
} IQ_SIIR_CFG;

static char namePFC[31][48] =
{
    "IQ_PFC_EN",
    "IQ_PFC_INSRC_MODE",
    "IQ_PFC_SAT_AMP_EN",
    "IQ_PFC_DBG_EN",
    "IQ_PFC_OBC_R",
    "IQ_PFC_OBC_GR",
    "IQ_PFC_OBC_GB",
    "IQ_PFC_OBC_B",
    "IQ_PFC_WBG_R",
    "IQ_PFC_WBG_GR",
    "IQ_PFC_WBG_GB",
    "IQ_PFC_WBG_B",
    "IQ_PFC_DIV_VAL_R",
    "IQ_PFC_DIV_VAL_GR",
    "IQ_PFC_DIV_VAL_GB",
    "IQ_PFC_DIV_VAL_B",
    "IQ_PFC_SKIP_X",
    "IQ_PFC_YTH_SAT",
    "IQ_PFC_YTH_ADD",
    "IQ_PFC_HUE_STR",
    "IQ_PFC_DY_SIGMA_X",
    "IQ_PFC_DY_SIGMA_Y_W",
    "IQ_PFC_GSAT_SWITCH",
    "IQ_PFC_CNT_SIGMA_X",
    "IQ_PFC_CNT_SIGMA_Y_W",
    "IQ_PFC_CLIP_SHIFT",
    "IQ_PFC_CLIP_OFFSET",
    "IQ_PFC_GBL_STR",
    "IQ_PFC_U_STR",
    "IQ_PFC_V_STR",
    "IQ_PFC_G_SKIP",
};

static short unsigned int iq_PFC_offset[32] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28, 30,
    32, 34, 38, 42, 54, 62, 70, 72,
    80, 88, 90, 92, 94, 96, 98, 100,
};

typedef struct
{
    MS_U8 data[102];
} IQ_PFC_CFG;

static char nameGNR[22][48] =
{
    "IQ_GNR_EN",
    "IQ_GNR_STR_BY_MOT_EN",
    "IQ_GNR_EDGE_BY_MOT_EN",
    "IQ_GNR_STR_BY_HUE_EN",
    "IQ_GNR_EDGE_DBG_EN",
    "IQ_GNR_STR_BY_ROI_EN",
    "IQ_GNR_SMO_BY_MOT_EN",
    "IQ_GNR_EDGE_BY_MOT_TH",
    "IQ_GNR_STR_BY_MOT_LUT",
    "IQ_GNR_LUMA_SEG",
    "IQ_GNR_NRSTR",
    "IQ_GNR_SMOX",
    "IQ_GNR_SMOW",
    "IQ_GNR_EDGT",
    "IQ_GNR_SMOT",
    "IQ_GNR_STR_BY_HUE_LUT",
    "IQ_GNR_STR_BY_SAT_TH",
    "IQ_GNR_STR_BY_SAT_SLOPE",
    "IQ_GNR_STR_BY_SAT_OFF",
    "IQ_GNR_STR_BY_SAT_LB",
    "IQ_GNR_ROI_STR",
    "IQ_GNR_SMO_BY_MOT_LUT",
};

static short unsigned int iq_GNR_offset[23] =
{
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 32, 48, 52, 54, 70, 102, 134,
    158, 160, 162, 164, 166, 174, 190,
};

typedef struct
{
    MS_U8 data[192];
} IQ_GNR_CFG;

static char nameUVM[3][48] =
{
    "IQ_UVM_STRENGTH",
    "IQ_UVM_SAT_MOT_EN",
    "IQ_UVM_DESAT_BYMOT",
};

static short unsigned int iq_UVM_offset[4] =
{
    0, 2, 4, 20,
};

typedef struct
{
    MS_U8 data[22];
} IQ_UVM_CFG;

static char nameADJUV[17][48] =
{
    "IQ_ADJUV_UV_BY_Y_EN",
    "IQ_ADJUV_YUV_EN",
    "IQ_ADJUV_UV_BY_S_OPT",
    "IQ_ADJUV_Y_OPT",
    "IQ_ADJUV_YUV_OPT",
    "IQ_ADJUV_YUV_IN_SIGH",
    "IQ_ADJUV_UV_BY_Y_SFT_X",
    "IQ_ADJUV_UV_BY_UV_SHT_X",
    "IQ_ADJUV_YUV_Y_SFT_X",
    "IQ_ADJUV_YUV_UV_SFT_X",
    "IQ_ADJUV_U_BY_Y_TBL_Y",
    "IQ_ADJUV_V_BY_Y_TBL_Y",
    "IQ_ADJUV_U_BY_UV_TBL_Y",
    "IQ_ADJUV_V_BY_UV_TBL_Y",
    "IQ_ADJUV_YUV_Y_TBL_Y",
    "IQ_ADJUV_YUV_UV_TBL_Y",
    "IQ_ADJUV_CORING_UV_BY_UV",
};

static short unsigned int iq_ADJUV_offset[18] =
{
    0, 2, 4, 6, 8, 10, 12, 18,
    24, 30, 36, 42, 48, 54, 60, 66,
    72, 78,
};

typedef struct
{
    MS_U8 data[80];
} IQ_ADJUV_CFG;

static char nameMXNR[7][48] =
{
    "IQ_MXNR_EN",
    "IQ_MXNR_IN_SIGH",
    "IQ_MXNR_MATCH_CNT",
    "IQ_MXNR_CNT_TH",
    "IQ_MXNR_UTH",
    "IQ_MXNR_VTH",
    "IQ_MXNR_WEI_Y",
};

static short unsigned int iq_MXNR_offset[8] =
{
    0, 2, 4, 6, 8, 10, 12, 24,
};

typedef struct
{
    MS_U8 data[26];
} IQ_MXNR_CFG;

static char nameYUVGAMA[9][48] =
{
    "IQ_YUVGAMA_EN",
    "IQ_YUVGAMA_CBCR",
    "IQ_YUVGAMA_LUT_Y",
    "IQ_YUVGAMA_LUT_U",
    "IQ_YUVGAMA_LUT_V",
    "IQ_YUVGAMA_MAX_EN",
    "IQ_YUVGAMA_MAX_Y",
    "IQ_YUVGAMA_MAX_U",
    "IQ_YUVGAMA_MAX_V",
};

static short unsigned int iq_YUVGAMA_offset[10] =
{
    0, 2, 4, 516, 772, 1028, 1030, 1032,
    1034, 1036,
};

typedef struct
{
    MS_U8 data[1038];
} IQ_YUVGAMA_CFG;

static char nameYCUVM10[5][48] =
{
    "IQ_YC10_EN",
    "IQ_YC10_CBCR_MODE",
    "IQ_YC10_OFFSET",
    "IQ_YC10_GAIN",
    "IQ_UVM10_M",
};

static short unsigned int iq_YCUVM10_offset[6] =
{
    0, 2, 4, 6, 8, 12,
};

typedef struct
{
    MS_U8 data[14];
} IQ_YCUVM10_CFG;

static char nameCOLORTRANS[7][48] =
{
    "IQ_COLORTRANS_MIX_EN",
    "IQ_COLORTRANS_PREOFFSET",
    "IQ_COLORTRANS_DITHERING_MODE",
    "IQ_COLORTRANS_M",
    "IQ_COLORTRANS_Y_OFFSET",
    "IQ_COLORTRANS_U_OFFSET",
    "IQ_COLORTRANS_V_OFFSET",
};

static short unsigned int iq_COLORTRANS_offset[8] =
{
    0, 2, 4, 6, 24, 26, 28, 30,
};

typedef struct
{
    MS_U8 data[32];
} IQ_COLORTRANS_CFG;

static char nameITP[31][48];

static short unsigned int iq_ITP_offset[32] =
{
    0, 18, 30, 104, 116, 128, 140, 158,
    228, 234, 276, 286, 300, 344, 360, 368,
    402, 410, 414, 422, 426, 516, 536, 556,
    588, 612, 616, 634, 642, 652, 658, 666,
};

typedef struct
{
    MS_U8 data[668];
} IQ_ITP_CFG;

#endif
