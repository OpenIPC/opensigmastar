/* Log output of the picture quality parameters */
#include <stdio.h>
#include <string.h>
#include "isp_log.h"
#include "dbg_id.h"
#include "drv_ms_rwcfg.h"
#include "drv_cam_iq.h"
#include "iq_paraprint.h"
#include "iq_regset.h"
#include "iq_offset.h"

static char nameHDR16to12[9][48] = {
	"IQ_HDR16to12_GAIN_EN",
	"IQ_HDR16to12_GBL_SMOOTH_EN",
	"IQ_HDR16to12_GAIN_BASE",
	"IQ_HDR16to12_GAIN_L",
	"IQ_HDR16to12_GAIN_H",
	"IQ_HDR16to12_OFFSET_R",
	"IQ_HDR16to12_OFFSET_G",
	"IQ_HDR16to12_OFFSET_B",
	"IQ_HDR16to12_CURVE_LUT",
};

static char nameFPN[13][48] = {
	"IQ_FPN_EN",
	"IQ_FPN_ROI_X",
	"IQ_FPN_ROI_Y",
	"IQ_FPN_WIDTH",
	"IQ_FPN_HEIGHT",
	"IQ_FPN_PRE_OFFSET",
	"IQ_FPN_PRE_OFFSET_SIGN",
	"IQ_FPN_DIFF_TH",
	"IQ_FPN_CMP_RATIO",
	"IQ_FPN_FRAME_NUM",
	"IQ_FPN_SW_OFFSET_EN",
	"IQ_FPN_SW_TABLE",
	"IQ_FPN_SW_CMP_RATIO",
};

static char nameSDC[2][48] = {
	"IQ_SDC_EN",
	"IQ_SDC_TBL",
};

static char nameDPC[53][48] = {
	"IQ_DPC_EN",
	"IQ_DPC_MODE",
	"IQ_DPC_AWBG_EN",
	"IQ_DPC_EDGE_MODE",
	"IQ_DPC_LIGHT_EN",
	"IQ_DPC_DARK_EN",
	"IQ_DPC_TH_R",
	"IQ_DPC_TH_GR",
	"IQ_DPC_TH_GB",
	"IQ_DPC_TH_B",
	"IQ_DPC_CLUSTER_LR_EN",
	"IQ_DPC_CLUSTER_LGR_EN",
	"IQ_DPC_CLUSTER_LGB_EN",
	"IQ_DPC_CLUSTER_LB_EN",
	"IQ_DPC_CLUSTER_MODE_LOFF",
	"IQ_DPC_CLUSTER_DR_EN",
	"IQ_DPC_CLUSTER_DGR_EN",
	"IQ_DPC_CLUSTER_DGB_EN",
	"IQ_DPC_CLUSTER_DB_EN",
	"IQ_DPC_CLUSTER_MODE_DOFF",
	"IQ_DPC_TH_SEL",
	"IQ_DPC_LIGHT_TH_ADJ",
	"IQ_DPC_DARK_TH_ADJ",
	"IQ_DPC_TH_LIGHT_SRC",
	"IQ_DPC_TH_LIGHT_BASE",
	"IQ_DPC_TH_DARK_SRC",
	"IQ_DPC_TH_DARK_BASE",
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
	"IQ_DPC_LIGHT_TH_ADD",
	"IQ_DPC_DARK_TH_ADD",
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

static char nameGE[6][48] = {
	"IQ_GE_EN",
	"IQ_GE_DIFF_STEP",
	"IQ_GE_DIFF_TH",
	"IQ_GE_DIFF_STEP2",
	"IQ_GE_DIFF_TH2",
	"IQ_GE_DIFF_MAX",
};

static char nameANTICT[3][48] = {
	"IQ_ANTICT_EN",
	"IQ_ANTICT_TH",
	"IQ_ANTICT_SFT",
};

static char nameRGBIR[14][48] = {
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
	"IQ_RGBIR_DUMMY",
	"IQ_RGBIR_OFT_CMP_RATIO",
	"IQ_RGBIR_DIR_SCALER",
	"IQ_RGBIR_2x2_G_LOC",
};

static char nameOBC[10][48] = {
	"IQ_OBC_EN",
	"IQ_OBC_R_OFST",
	"IQ_OBC_GR_OFST",
	"IQ_OBC_GB_OFST",
	"IQ_OBC_B_OFST",
	"IQ_OBC_R_GAIN",
	"IQ_OBC_GR_GAIN",
	"IQ_OBC_GB_GAIN",
	"IQ_OBC_B_GAIN",
	"IQ_OBC_DITHER_EN",
};

static char nameGAMA_C2A_ISP[6][48] = {
	"IQ_GAMA_C2A_ISP_EN",
	"IQ_GAMA_C2A_ISP_LUT_R",
	"IQ_GAMA_C2A_ISP_LUT_G",
	"IQ_GAMA_C2A_ISP_LUT_B",
	"IQ_GAMA_C2A_ISP_MAX_EN",
	"IQ_GAMA_C2A_ISP_MAX_DATA",
};

static char nameLSC[9][48] = {
	"IQ_LSC_EN",
	"IQ_LSC_GLB_GAIN",
	"IQ_LSC_CENTER_X",
	"IQ_LSC_CENTER_Y",
	"IQ_LSC_SHIFT",
	"IQ_LSC_DITH_EN",
	"IQ_LSC_R_GAIN_TABLE",
	"IQ_LSC_G_GAIN_TABLE",
	"IQ_LSC_B_GAIN_TABLE",
};

static char nameALSC[14][48] = {
	"IQ_ALSC_EN",
	"IQ_ALSC_DITHER_EN",
	"IQ_ALSC_X_BLK_MODE",
	"IQ_ALSC_Y_BLK_MODE",
	"IQ_ALSC_DBG_EN",
	"IQ_ALSC_DBG_SHIFT",
	"IQ_ALSC_OFFSETX",
	"IQ_ALSC_OFFSETY",
	"IQ_ALSC_SCALEX",
	"IQ_ALSC_SCALEY",
	"IQ_ALSC_CCT_THR",
	"IQ_ALSC_R_GAIN_TABLE",
	"IQ_ALSC_G_GAIN_TABLE",
	"IQ_ALSC_B_GAIN_TABLE",
};

static char nameBDNR[17][48] = {
	"IQ_BDNR_EN",
	"IQ_BDNR_TABLE_SEL",
	"IQ_BDNR_FILTER_EN",
	"IQ_BDNR_FILTER_MODE",
	"IQ_BDNR_FILTER_DIV0",
	"IQ_BDNR_FILTER_DIV1",
	"IQ_BDNR_ROUND_MODE",
	"IQ_BDNR_TABLEY",
	"IQ_BDNR_TABLEY_MOTION",
	"IQ_BDNR_LUM_TABLE",
	"IQ_BDNR_LUM_TABLE_MOTION",
	"IQ_BDNR_LUM_SH",
	"IQ_BDNR_LUM_EN",
	"IQ_BDNR_NONDITHER_METHOD",
	"IQ_BDNR_NONDITHER_METHOD_MODE",
	"IQ_BDNR_STICKY_SOLVER_EN",
	"IQ_BDNR_STICKY_SOLVER_TH",
};

static char nameSpikeNR[9][48] = {
	"IQ_SpikeNR_EN",
	"IQ_SpikeNR_NR_COEF",
	"IQ_SpikeNR_YP_22_STEP",
	"IQ_SpikeNR_D_11_21_STEP",
	"IQ_SpikeNR_D_31_STEP",
	"IQ_SpikeNR_P_THRD",
	"IQ_SpikeNR_P_THRD_1",
	"IQ_SpikeNR_P_THRD_2",
	"IQ_SpikeNR_P_THRD_3",
};

static char nameBSNR[13][48] = {
	"IQ_BSNR_EN",
	"IQ_BSNR_ALPHA_STEP_R",
	"IQ_BSNR_ALPHA_STEP_G",
	"IQ_BSNR_ALPHA_STEP_B",
	"IQ_BSNR_STD_LOW_THRD_R",
	"IQ_BSNR_STD_LOW_THRD_G",
	"IQ_BSNR_STD_LOW_THRD_B",
	"IQ_BSNR_STRENGTH_GAIN_R",
	"IQ_BSNR_STRENGTH_GAIN_G",
	"IQ_BSNR_STRENGTH_GAIN_B",
	"IQ_BSNR_TABLE_R",
	"IQ_BSNR_TABLE_G",
	"IQ_BSNR_TABLE_B",
};

static char nameNM[10][48] = {
	"IQ_NM_EN",
	"IQ_NM_GAIN_R",
	"IQ_NM_GAIN_G",
	"IQ_NM_GAIN_B",
	"IQ_NM_MAX_THRD_R",
	"IQ_NM_MAX_THRD_G",
	"IQ_NM_MAX_THRD_B",
	"IQ_NM_MIN_THRD_R",
	"IQ_NM_MIN_THRD_G",
	"IQ_NM_MIN_THRD_B",
};

static char nameDM[8][48] = {
	"IQ_DM_EN",
	"IQ_DM_CFAI_BYPASS",
	"IQ_DM_DVH_SLOPE",
	"IQ_DM_DVH_THRD",
	"IQ_DM_CPXWEI_SLOPE",
	"IQ_DM_CPXWEI_THRD",
	"IQ_DM_NB_SLOPE_M",
	"IQ_DM_NB_SLOPE_S",
};

static char namePostDN[4][48] = {
	"IQ_PostDN_EN",
	"IQ_PostDN_G_RATIO",
	"IQ_PostDN_RB_RATIO",
	"IQ_PostDN_GAVG_REF_EN",
};

static char nameFalseColor[4][48] = {
	"IQ_FalseColor_EN",
	"IQ_FalseColor_R_RATIO",
	"IQ_FalseColor_B_RATIO",
	"IQ_FalseColor_COLOR_RATIO",
};

static char nameGAMA_A2A_ISP[6][48] = {
	"IQ_GAMA_A2A_ISP_EN",
	"IQ_GAMA_A2A_ISP_LUT_R",
	"IQ_GAMA_A2A_ISP_LUT_G",
	"IQ_GAMA_A2A_ISP_LUT_B",
	"IQ_GAMA_A2A_ISP_MAX_EN",
	"IQ_GAMA_A2A_ISP_MAX_DATA",
};

static char nameMCNR[48][48] = {
	"IQ_MCNR_PATH_EN",
	"IQ_MCNR_EN",
	"IQ_MCNR_NORM_MVSAD",
	"IQ_MCNR_MOVINGW_GAIN",
	"IQ_MCNR_CONFIRMW_GAIN",
	"IQ_MCNR_EDGE_GAIN",
	"IQ_MCNR_EDGE_MAXSAD_GAIN",
	"IQ_MCNR_EDGE_MAXSAD_SR_SEL",
	"IQ_MCNR_NR_VSAD_SEL",
	"IQ_MCNR_NR_HSAD_SEL",
	"IQ_MCNR_NR_BLKSIZE_MV0DIFF_C",
	"IQ_MCNR_NR_CSAD_MAX_EN",
	"IQ_MCNR_NR_NORM_MV0DIFF_Y",
	"IQ_MCNR_NR_NORM_MV0DIFF_C",
	"IQ_MCNR_NR_DNRY_PN_EN",
	"IQ_MCNR_NR_NORM_MV0DIFF_PN",
	"IQ_MCNR_NR_DNRY_PN_OFFSET",
	"IQ_MCNR_NR_DNRY_PN_GAIN",
	"IQ_MCNR_NR_DNRY_PN_REDUCE_OFFSET",
	"IQ_MCNR_NR_DNRY_PN_REDUCE_GAIN",
	"IQ_MCNR_STICKY_SOLVER_EN_Y",
	"IQ_MCNR_STICKY_SOLVER_EN_C",
	"IQ_MCNR_STICKY_SOLVER_EN_HISTIIR",
	"IQ_MCNR_STICKY_SOLVER_DITH_EN_Y",
	"IQ_MCNR_STICKY_SOLVER_DITH_EN_C",
	"IQ_MCNR_STICKY_SOLVER_DITH_EN_HISTIIR",
	"IQ_MCNR_STICKY_SOLVER_TH",
	"IQ_MCNR_STICKY_SOLVER_TH_HISTIIR",
	"IQ_MCNR_HISTALPHA_FAST",
	"IQ_MCNR_HSITALPHA",
	"IQ_MCNR_HISTMOV_EN",
	"IQ_MCNR_HSITALPHA_LOW_THRD",
	"IQ_MCNR_LUMA_ADPT_EN",
	"IQ_MCNR_MAXMOT_Y_EN",
	"IQ_MCNR_MAXMOT_C_EN",
	"IQ_MCNR_MV0CONF_GAIN",
	"IQ_MCNR_LUMA_ADPT_GAIN",
	"IQ_MCNR_DNRY_GAIN",
	"IQ_MCNR_DNRC_GAIN",
	"IQ_MCNR_ENHW_SEL",
	"IQ_MCNR_MV0CONF_GAIN_ENH",
	"IQ_MCNR_DNRY_GAIN_ENH",
	"IQ_MCNR_MV0W_OFFSET",
	"IQ_MCNR_MV0W_GAIN",
	"IQ_MCNR_DNRLUT_Y",
	"IQ_MCNR_DNRLUT_C",
	"IQ_MCNR_LUMALUT_Y",
	"IQ_MCNR_LUMALUT_C",
};

static char nameNLM[24][48] = {
	"IQ_NLM_EN",
	"IQ_NLM_HISTIIR_ADAP_EN",
	"IQ_NLM_HISTIIR_ADAP_RATIO",
	"IQ_NLM_DSW_OFFSET",
	"IQ_NLM_DSW_SHIFT",
	"IQ_NLM_DSW_RATIO",
	"IQ_NLM_DSW_ADAP_EN",
	"IQ_NLM_DSW_LPF_EN",
	"IQ_NLM_AVG_MODE",
	"IQ_NLM_LUMA_ADAP_EN",
	"IQ_NLM_LUMA_ADAP_GAIN_LUT",
	"IQ_NLM_REGION_ADAP_EN",
	"IQ_NLM_REGION_ADAP_SIZE_CONFIG",
	"IQ_NLM_SAD_GAIN",
	"IQ_NLM_SAD_SHIFT",
	"IQ_NLM_DIST_WEIGHT_7X7",
	"IQ_NLM_WEIGHT_LUT",
	"IQ_NLM_POST_LUMA_ADAP_EN",
	"IQ_NLM_POST_LUMA_ADAP_GAIN_LUT0",
	"IQ_NLM_POST_LUMA_ADAP_GAIN_LUT0_MOTION",
	"IQ_NLM_FIN_GAIN",
	"IQ_NLM_FIN_GAIN_MOTION",
	"IQ_NLM_MAIN_SNR_LUT",
	"IQ_NLM_WB_SNR_LUT",
};

static char nameXNR[18][48] = {
	"IQ_XNR_EN",
	"IQ_XNR_LPF_EN",
	"IQ_XNR_H_DN_SEL",
	"IQ_XNR_DW_WINDOW",
	"IQ_XNR_DW_TH_U",
	"IQ_XNR_DW_TH_V",
	"IQ_XNR_DW_TH_BND_U",
	"IQ_XNR_DW_TH_BND_V",
	"IQ_XNR_MODE",
	"IQ_XNR_MEAN_YTH",
	"IQ_XNR_MEAN_UTH",
	"IQ_XNR_MEAN_VTH",
	"IQ_XNR_DUV_LW",
	"IQ_XNR_DUV_GAP",
	"IQ_XNR_MED_YTH",
	"IQ_XNR_MED_UTH",
	"IQ_XNR_MED_VTH",
	"IQ_XNR_CBCR_MODE",
};

static char nameLDC[3][48] = {
	"IQ_LDC_EN",
	"IQ_LDC_422TO444MODE",
	"IQ_LDC_444TO422MODE",
};

static char nameGAMA_A2C_SC[6][48] = {
	"IQ_GAMA_A2C_SC_EN",
	"IQ_GAMA_A2C_SC_LUT_R",
	"IQ_GAMA_A2C_SC_LUT_G",
	"IQ_GAMA_A2C_SC_LUT_B",
	"IQ_GAMA_A2C_SC_MAX_EN",
	"IQ_GAMA_A2C_SC_MAX_DATA",
};

static char nameCCM[6][48] = {
	"IQ_CCM_EN",
	"IQ_CCM_COEFF",
	"IQ_CCM_SAT_GAIN",
	"IQ_CCM_CCT_THR",
	"IQ_CCM_KEEP_HUE_EN",
	"IQ_CCM_HUE_TH",
};

static char nameHSV[4][48] = {
	"IQ_HSV_EN",
	"IQ_HSV_HUE",
	"IQ_HSV_SAT",
	"IQ_HSV_ADJ",
};

static char nameGAMA_C2A_SC[6][48] = {
	"IQ_GAMA_C2A_SC_EN",
	"IQ_GAMA_C2A_SC_LUT_R",
	"IQ_GAMA_C2A_SC_LUT_G",
	"IQ_GAMA_C2A_SC_LUT_B",
	"IQ_GAMA_C2A_SC_MAX_EN",
	"IQ_GAMA_C2A_SC_MAX_DATA",
};

static char nameR2Y[2][48] = {
	"IQ_R2Y_EN",
	"IQ_R2Y_COEFF",
};

static char nameTwoDPK[41][48] = {
	"IQ_TwoDPK_EN",
	"IQ_TwoDPK_AC_YEE_MODE",
	"IQ_TwoDPK_H_LPF_COEF",
	"IQ_TwoDPK_V_LPF_COEF_1",
	"IQ_TwoDPK_V_LPF_COEF_2",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL",
	"IQ_TwoDPK_OSD_SHARPNESS_SEP_HV_EN",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL_H",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL_V",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL_OFFSET",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL_H_OFFSET",
	"IQ_TwoDPK_OSD_SHARPNESS_CTRL_V_OFFSET",
	"IQ_TwoDPK_ALPHA_THRD",
	"IQ_TwoDPK_PEAKING_TERM_SELECT",
	"IQ_TwoDPK_BAND_OVER_LIMIT",
	"IQ_TwoDPK_BAND_UNDER_LIMIT",
	"IQ_TwoDPK_BAND_COEF_STEP",
	"IQ_TwoDPK_BAND_CORING_THRD",
	"IQ_TwoDPK_BAND_COEF",
	"IQ_TwoDPK_BAND_ADAPTIVE_EN",
	"IQ_TwoDPK_BAND_PEAKING_EN",
	"IQ_TwoDPK_BAND_LOW_DIFF_THRD",
	"IQ_TwoDPK_BAND_ADAPTIVE_GAIN_STEP",
	"IQ_TwoDPK_VER_LUT",
	"IQ_TwoDPK_HOR_LUT",
	"IQ_TwoDPK_DIA_LUT",
	"IQ_TwoDPK_COLOR_PEAKING_EN",
	"IQ_TwoDPK_COLOR_CORING_EN",
	"IQ_TwoDPK_CORING_THRD_2",
	"IQ_TwoDPK_CORING_THRD_1",
	"IQ_TwoDPK_CORING_THRD_STEP",
	"IQ_TwoDPK_CORING_ADP_Y_EN",
	"IQ_TwoDPK_CORING_ADP_Y_ALPHA_LPF_EN",
	"IQ_TwoDPK_CORING_Y_LOW_THRD",
	"IQ_TwoDPK_CORING_ADP_Y_STEP",
	"IQ_TwoDPK_CORING_ADP_Y_ALPHA_LUT",
	"IQ_TwoDPK_ADP_Y_EN",
	"IQ_TwoDPK_ADP_Y_ALPHA_LPF_EN",
	"IQ_TwoDPK_Y_LOW_THRD",
	"IQ_TwoDPK_ADP_Y_STEP",
	"IQ_TwoDPK_ADP_Y_ALPHA_LUT",
};

static char nameLCE[26][48] = {
	"IQ_LCE_EN",
	"IQ_LCE_Y_AVE_SEL",
	"IQ_LCE_STD_TH1",
	"IQ_LCE_STD_SLOP1",
	"IQ_LCE_STD_TH2",
	"IQ_LCE_STD_SLOP2",
	"IQ_LCE_GAIN_MIN",
	"IQ_LCE_GAIN_MAX",
	"IQ_LCE_GAIN_COMPLEX",
	"IQ_LCE_DSW_MINSADGAIN",
	"IQ_LCE_DSW_THRD",
	"IQ_LCE_DSW_GAIN",
	"IQ_LCE_SODC_ALPHA_EN",
	"IQ_LCE_SODC_SLOP",
	"IQ_LCE_SODC_LOW_TH",
	"IQ_LCE_SODC_LOW_ALPHA",
	"IQ_LCE_DITHER_EN",
	"IQ_LCE_COLOR_ALPHA_EN",
	"IQ_LCE_3CURVE_EN",
	"IQ_LCE_CURVE",
	"IQ_LCE_CURVE_LUT1",
	"IQ_LCE_CURVE_LUT2",
	"IQ_LCE_CURVE_LUT3",
	"IQ_LCE_DIFF_GAIN",
	"IQ_LCE_COLOR_G_STRENGTH_LCE",
	"IQ_LCE_COLOR_G_SELECT_LCE",
};

static char nameDLC[14][48] = {
	"IQ_DLC_EN",
	"IQ_DLC_LEVEL_CTRL_BY_AE",
	"IQ_DLC_LEVEL_MIN_MAX",
	"IQ_DLC_CURVE_FIT_VAR_PW_EN",
	"IQ_DLC_CURVE_FIT_VAR_CP",
	"IQ_DLC_CURVE_FIT_TABLE",
	"IQ_DLC_IN_Y_GAIN",
	"IQ_DLC_IN_Y_OFFSET",
	"IQ_DLC_IN_C_GAIN",
	"IQ_DLC_IN_C_OFFSET",
	"IQ_DLC_OUT_Y_GAIN",
	"IQ_DLC_OUT_Y_OFFSET",
	"IQ_DLC_OUT_C_GAIN",
	"IQ_DLC_OUT_C_OFFSET",
};

static char nameUVC[26][48] = {
	"IQ_UVC_EN",
	"IQ_UVC_LOCATE",
	"IQ_UVC_RGB_EN",
	"IQ_UVC_DLC_FULLRANGE_EN",
	"IQ_UVC_ADAPTIVE_LUMA_EN",
	"IQ_UVC_ADAPTIVE_LUMA_WHITE_THRD",
	"IQ_UVC_ADAPTIVE_LUMA_WHITE_STEP",
	"IQ_UVC_ADAPTIVE_LUMA_BLACK_THRD",
	"IQ_UVC_ADAPTIVE_LUMA_BLACK_STEP",
	"IQ_UVC_ADAPTIVE_LUMA_GAIN_LOW",
	"IQ_UVC_ADAPTIVE_LUMA_GAIN_MED",
	"IQ_UVC_ADAPTIVE_LUMA_GAIN_HIGH",
	"IQ_UVC_ADAPTIVE_LUMA_Y_INPUT",
	"IQ_UVC_LOW_Y_SAT_PROT_EN",
	"IQ_UVC_LOW_SAT_PROT_EN",
	"IQ_UVC_LOW_SAT_PROT_THRD",
	"IQ_UVC_LOW_SAT_MIN_STRENGTH",
	"IQ_UVC_LOW_SAT_PROT_SLOPE",
	"IQ_UVC_LOW_Y_PROT_EN",
	"IQ_UVC_LOW_Y_SEL",
	"IQ_UVC_LOW_Y_PROT_THRD",
	"IQ_UVC_LOW_Y_MIN_STRENGTH",
	"IQ_UVC_LOW_Y_PROT_SLOPE",
	"IQ_UVC_LPF_EN",
	"IQ_UVC_GAIN_HIGH_LIMIT",
	"IQ_UVC_GAIN_LOW_LIMIT",
};

static char nameIHC[8][48] = {
	"IQ_IHC_EN",
	"IQ_IHC_CBCR_TO_UV",
	"IQ_IHC_HUE_USER_COLOR",
	"IQ_IHC_Y_MODE_EN",
	"IQ_IHC_Y_MODE_DIFF_COLOR_EN",
	"IQ_IHC_HUE_USER_COLOR_0",
	"IQ_IHC_HUE_USER_COLOR_1",
	"IQ_IHC_HUE_USER_COLOR_2",
};

static char nameICC[14][48] = {
	"IQ_ICC_EN",
	"IQ_ICC_Y_MODE_EN",
	"IQ_ICC_Y_MODE_DIFF_COLOR_EN",
	"IQ_ICC_SIGN_SA_USER",
	"IQ_ICC_STEP_SA_USER",
	"IQ_ICC_COMMON_MINUS_GAIN",
	"IQ_ICC_SA_USER_COLOR",
	"IQ_ICC_SA_USER_COLOR_0",
	"IQ_ICC_SA_USER_COLOR_1",
	"IQ_ICC_SA_USER_COLOR_2",
	"IQ_ICC_SIGN_SA_USER_0",
	"IQ_ICC_SIGN_SA_USER_1",
	"IQ_ICC_SIGN_SA_USER_2",
	"IQ_ICC_SA_MIN",
};

static char nameIBC[6][48] = {
	"IQ_IBC_EN",
	"IQ_IBC_WEIGHT_Y_MIN_LIMIT",
	"IQ_IBC_WEIGHT_C_MIN_LIMIT",
	"IQ_IBC_YCOLOR_ADJ",
	"IQ_IBC_CORING_THRD",
	"IQ_IBC_Y_ADJUST_LPF_EN",
};

static char nameIHCICC[8][48] = {
	"IQ_IHCICC_Y_0",
	"IQ_IHCICC_Y_1",
	"IQ_IHCICC_Y_2",
	"IQ_IHCICC_Y_3",
	"IQ_IHCICC_COLOR_Y_0",
	"IQ_IHCICC_COLOR_Y_1",
	"IQ_IHCICC_COLOR_Y_2",
	"IQ_IHCICC_COLOR_Y_3",
};

static char nameFCC[21][48] = {
	"IQ_FCC_EN",
	"IQ_FCC_FR_EN",
	"IQ_FCC_WIN1_DARK_MODE_EN",
	"IQ_FCC_9T_FIRST_EN",
	"IQ_FCC_BDRY_DIST",
	"IQ_FCC_WINEN",
	"IQ_FCC_WINCRDOWN",
	"IQ_FCC_WINCRUP",
	"IQ_FCC_WINCBDOWN",
	"IQ_FCC_WINCBUP",
	"IQ_FCC_WINGAIN",
	"IQ_FCC_CBTAR",
	"IQ_FCC_CRTAR",
	"IQ_FCC_ADP_Y_WIN_EN",
	"IQ_FCC_ADP_Y_WIN_NUM",
	"IQ_FCC_ADP_Y_LUT_WIN0",
	"IQ_FCC_ADP_Y_LUT_WIN1",
	"IQ_FCC_ADP_Y_LUT_WIN2",
	"IQ_FCC_ADP_Y_LUT_WIN3",
	"IQ_FCC_CB_T1_Y",
	"IQ_FCC_CR_T1_Y",
};

static char nameACK[18][48] = {
	"IQ_ACK_EN",
	"IQ_ACK_C_COMP_EN",
	"IQ_ACK_C_RANGE",
	"IQ_ACK_C_THRD",
	"IQ_ACK_LIMIT",
	"IQ_ACK_Y_SLOP",
	"IQ_ACK_Y_THRD",
	"IQ_ACK_OFFSET",
	"IQ_ACK_MAIN_Y_SWITCH_EN",
	"IQ_ACK_U_SWITCH_COEF",
	"IQ_ACK_V_SWITCH_COEF",
	"IQ_ACK_CLAMP_EN",
	"IQ_ACK_CB_MAX_CLAMP",
	"IQ_ACK_CB_MIN_CLAMP",
	"IQ_ACK_CR_MAX_CLAMP",
	"IQ_ACK_CR_MIN_CLAMP",
	"IQ_ACK_Y_MAX_CLAMP",
	"IQ_ACK_Y_MIN_CLAMP",
};

static char nameYEE[56][48] = {
	"IQ_YEE_YNR_EE_EN",
	"IQ_YEE_EYEE_EN",
	"IQ_YEE_Y_CLIP",
	"IQ_YEE_DIR_THL",
	"IQ_YEE_DIR_THW",
	"IQ_YEE_YNR_DIR_THW",
	"IQ_YEE_YNR_COF_DIR",
	"IQ_YEE_YNR_COF_ALL",
	"IQ_YEE_COR_PGAIN",
	"IQ_YEE_COR_MGAIN",
	"IQ_YEE_SCL_PGAIN",
	"IQ_YEE_SCL_MGAIN",
	"IQ_YEE_COF_ALL",
	"IQ_YEE_COF_DIR",
	"IQ_YEE_DTL_EN",
	"IQ_YEE_DTL_THL",
	"IQ_YEE_DTL_THW",
	"IQ_YEE_EDGE_LV_BASE",
	"IQ_YEE_COR_SFT_X",
	"IQ_YEE_COR_P",
	"IQ_YEE_COR_M",
	"IQ_YEE_SCALE_SFT_X",
	"IQ_YEE_SCALE_P",
	"IQ_YEE_SCALE_M",
	"IQ_YEE_ETC_SFT_X",
	"IQ_YEE_ETC_P",
	"IQ_YEE_ETC_M",
	"IQ_YEE_YNR_DG_EN",
	"IQ_YEE_YNR_DIST_SFT_X",
	"IQ_YEE_YNR_DIST_LUT_Y",
	"IQ_YEE_YNR_EE_VGAIN",
	"IQ_YEE_YNR_EE_HGAIN",
	"IQ_YEE_YNR_EE_NGAIN",
	"IQ_YEE_YNR_EE_ZGAIN",
	"IQ_YEE_YNR_EE_OPT",
	"IQ_YEE_EYEE_HPF_ENG_GAIN",
	"IQ_YEE_EYEE_BPF_ENG_GAIN",
	"IQ_YEE_EYEE_SFT",
	"IQ_YEE_EYEE_SBL_SFT_X",
	"IQ_YEE_EYEE_SBL_LUT_Y",
	"IQ_YEE_EYEE_COR_SFT_X",
	"IQ_YEE_EYEE_COR_LUT_P",
	"IQ_YEE_EYEE_COR_LUT_N",
	"IQ_YEE_EYEE_SCA_SFT_X",
	"IQ_YEE_EYEE_SCA_LUT_P",
	"IQ_YEE_EYEE_SCA_LUT_N",
	"IQ_YEE_EYEE_GBL_PGAIN",
	"IQ_YEE_EYEE_GBL_NGAIN",
	"IQ_YEE_EYEE_WA_GAIN",
	"IQ_YEE_EYEE_WB_GAIN",
	"IQ_YEE_EYEE_WA_CLIP_P",
	"IQ_YEE_EYEE_WA_CLIP_M",
	"IQ_YEE_EYEE_WB_CLIP_P",
	"IQ_YEE_EYEE_WB_CLIP_M",
	"IQ_YEE_Y2ES_EDGE_LMPT",
	"IQ_YEE_Y2ES_EDGE_LMPM",
};

static char nameACLUT[5][48] = {
	"IQ_ACLUT_SRC_SEL",
	"IQ_ACLUT_2DPK_LUT",
	"IQ_ACLUT_2DPK_BASE",
	"IQ_ACLUT_YEE_LUT",
	"IQ_ACLUT_YEE_BASE",
};

static char nameWDR_GBL[13][48] = {
	"IQ_WDR_GAIN_EN",
	"IQ_WDR_GAIN_SMOOTH_EN",
	"IQ_WDR_GAIN_BASE",
	"IQ_WDR_GAIN_LW",
	"IQ_WDR_GAIN_HI",
	"IQ_WDR_GAIN_WEIGHT",
	"IQ_WDR_GAIN_CURVE_X",
	"IQ_WDR_GAIN_CURVE",
	"IQ_WDR_GBL_UVTBL0_X",
	"IQ_WDR_GBL_UVTBL0_Y",
	"IQ_WDR_GBL_UVTBL1_X",
	"IQ_WDR_GBL_UVTBL1_Y",
	"IQ_WDR_GBL_CBCR_MODE",
};

static char nameWDR_LOC[28][48] = {
	"IQ_WDR_LOC_DIFF_Y_SEL",
	"IQ_WDR_LOC_DIFF_Y_EN",
	"IQ_WDR_LOC_DIFF_Y_X",
	"IQ_WDR_LOC_DIFF_Y_LUT",
	"IQ_WDR_LOC_EN",
	"IQ_WDR_LOC_WIN_WIDTH",
	"IQ_WDR_LOC_WIN_HEIGHT",
	"IQ_WDR_LOC_VALID_X",
	"IQ_WDR_LOC_VALID_Y",
	"IQ_WDR_LOC_HE_CNT_CUR0",
	"IQ_WDR_LOC_HE_CNT_CUR1",
	"IQ_WDR_LOC_HE_CNT_CUR2",
	"IQ_WDR_LOC_HE_CNT_CUR3",
	"IQ_WDR_LOC_HE_BIN_CUR_0",
	"IQ_WDR_LOC_HE_BIN_CUR_1",
	"IQ_WDR_LOC_HE_BIN_CUR_2",
	"IQ_WDR_LOC_HE_BIN_CUR_3",
	"IQ_WDR_LOC_TMP_MAX_SHADE_GAIN",
	"IQ_WDR_LOC_HE_GAIN_HI",
	"IQ_WDR_LOC_HE_GAIN_L",
	"IQ_WDR_LOC_HE_GAIN_WEIGHT",
	"IQ_WDR_LOC_UVTBL0_X",
	"IQ_WDR_LOC_UVTBL0_Y",
	"IQ_WDR_LOC_UVTBL1_X",
	"IQ_WDR_LOC_UVTBL1_Y",
	"IQ_WDR_LOC_CBCR_MODE",
	"IQ_WDR_LOC_GAIN_TBL",
	"IQ_WDR_LOC_TAR_TBL",
};

static char nameADJUV[17][48] = {
	"IQ_ADJUV_YUV_EN",
	"IQ_ADJUV_UV_BY_Y_EN",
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

static char nameMXNR[7][48] = {
	"IQ_MXNR_EN",
	"IQ_MXNR_IN_SIGH",
	"IQ_MXNR_MATCH_CNT",
	"IQ_MXNR_UTH",
	"IQ_MXNR_VTH",
	"IQ_MXNR_CNT_TH",
	"IQ_MXNR_WEI_Y",
};

static char nameYUVGAMA[9][48] = {
	"IQ_YUVGAMA_EN",
	"IQ_YUVGAMA_CBCR_MODE",
	"IQ_YUVGAMA_LUT_Y",
	"IQ_YUVGAMA_LUT_U",
	"IQ_YUVGAMA_LUT_V",
	"IQ_YUVGAMA_MAX_EN",
	"IQ_YUVGAMA_MAX_Y",
	"IQ_YUVGAMA_MAX_U",
	"IQ_YUVGAMA_MAX_V",
};

static char nameYCUVM10[5][48] = {
	"IQ_YC10_BYPASS_EN",
	"IQ_YC10_CBCR_MODE",
	"IQ_YC10_GAIN",
	"IQ_YC10_OFFSET",
	"IQ_UVM10_M",
};

static char nameCOLORTRANS[6][48] = {
	"IQ_COLORTRANS_MIX_EN",
	"IQ_COLORTRANS_PREOFFSET",
	"IQ_COLORTRANS_M",
	"IQ_COLORTRANS_Y_OFFSET",
	"IQ_COLORTRANS_U_OFFSET",
	"IQ_COLORTRANS_V_OFFSET",
};

static char nameITP[47][48] = {
	"IQ_ITP_HDR16to12",
	"IQ_ITP_FPN",
	"IQ_ITP_SDC",
	"IQ_ITP_DPC",
	"IQ_ITP_GE",
	"IQ_ITP_ANTICT",
	"IQ_ITP_RGBIR",
	"IQ_ITP_OBC",
	"IQ_ITP_GAMA_C2A_ISP",
	"IQ_ITP_LSC",
	"IQ_ITP_ALSC",
	"IQ_ITP_BDNR",
	"IQ_ITP_SpikeNR",
	"IQ_ITP_BSNR",
	"IQ_ITP_NM",
	"IQ_ITP_DM",
	"IQ_ITP_PostDN",
	"IQ_ITP_FalseColor",
	"IQ_ITP_GAMA_A2A_ISP",
	"IQ_ITP_MCNR",
	"IQ_ITP_NLM",
	"IQ_ITP_XNR",
	"IQ_ITP_LDC",
	"IQ_ITP_GAMA_A2C_SC",
	"IQ_ITP_CCM",
	"IQ_ITP_HSV",
	"IQ_ITP_GAMA_C2A_SC",
	"IQ_ITP_R2Y",
	"IQ_ITP_TwoDPK",
	"IQ_ITP_LCE",
	"IQ_ITP_DLC",
	"IQ_ITP_UVC",
	"IQ_ITP_IHC",
	"IQ_ITP_ICC",
	"IQ_ITP_IBC",
	"IQ_ITP_FCC",
	"IQ_ITP_ACK",
	"IQ_ITP_YEE",
	"IQ_ITP_ACLUT",
	"IQ_ITP_WDR_GBL",
	"IQ_ITP_WDR_LOC",
	"IQ_ITP_ADJUV",
	"IQ_ITP_MXNR",
	"IQ_ITP_YUVGAMA",
	"IQ_ITP_YCUVM10",
	"IQ_ITP_COLORTRANS",
	"IQ_ITP_TEMPTURE",
};

static inline u16 read_u16(const u8 *data)
{
	return *(const u16 *)data;
}

enum { SHOW_BOTH, SHOW_NO_HAL, SHOW_NO_ALL };

int IQ_Print_TitleShow(u8 Lev, u32 doInter)
{
	ISP_VERBOSE("//** IQpara = CFG");
	if (Lev > 0)
		ISP_VERBOSE("->SUB");
	if (Lev > 1)
		ISP_VERBOSE("->HAL");
	ISP_VERBOSE("\n");
	return ISP_VERBOSE("//** doInter= %d\n", doInter);
}

int IQ_Print_IndShow(u8 isoind, u8 blkind)
{
	return ISP_VERBOSE("//**Info** IQind(%d)-->BlkTbl(%d)", isoind, blkind);
}

int IQ_Print_GainShow(IQ_AAA_INFO *iq3a, u8 blkind)
{
	u32 indL = blkind == 0 ? 0 : blkind - 1;

	ISP_VERBOSE("//**Info** IQ Para Mode: %d\n", iq3a->IQ_ParaMode);
	return ISP_VERBOSE("//**Info** Gain(%d-->%d-->%d)\n", iq3a->GainTbl[indL], iq3a->iq_step_now, iq3a->GainTbl[blkind]);
}

int IQ_Print_CctShow(IQ_AAA_INFO *iq3a, u8 cctind)
{
	u32 cctL = cctind > iq3a->cct_newLow ? cctind - 1 : iq3a->cct_newLow;

	return ISP_VERBOSE("//**Info** CCT(%d-->%d-->%d)\n", iq3a->cct_thr[cctL], iq3a->cct_smo, iq3a->cct_thr[cctind]);
}

void IQ_Print_HalShift(u8 dir, u16 para, char *strOut)
{
	if (dir == 1)
		sprintf(strOut, "->[<<%d]", para);
	else if (dir == 2)
		sprintf(strOut, "->[>>%d]", para);
}

int IQ_Print_HalMLSB(u16 msb, u16 lsb)
{
	return ISP_VERBOSE("[M:0x%x, L:0x%x]", msb, lsb);
}

void IQ_PPShow_1(u8 Lev, u16 para1, u16 para2, u16 para3, u8 noVal, u8 shiftdir, u8 shift)
{
	char str[10] = "";

	if (noVal == SHOW_NO_HAL) {
		if (Lev == 0) {
			ISP_VERBOSE("%d", para1);
		} else if (Lev == 1) {
			ISP_VERBOSE("%d->%d", para1, para2);
		} else {
			IQ_Print_HalShift(shiftdir, shift, str);
			ISP_VERBOSE("%d->%d%s->X", para1, para2, str);
		}
	} else if (noVal == SHOW_NO_ALL) {
		if (Lev == 0) {
			ISP_VERBOSE("X");
		} else if (Lev == 1) {
			ISP_VERBOSE("X->%d", para2);
		} else {
			IQ_Print_HalShift(shiftdir, shift, str);
			ISP_VERBOSE("X->%d%s->%d", para2, str, para3);
		}
	} else {
		if (Lev == 0) {
			ISP_VERBOSE("%d", para1);
		} else if (Lev == 1) {
			ISP_VERBOSE("%d->%d", para1, para2);
		} else {
			IQ_Print_HalShift(shiftdir, shift, str);
			ISP_VERBOSE("%d->%d%s->%d", para1, para2, str, para3);
		}
	}
}

void IQ_PPShow_2(u8 Lev, u16 para1_1, u16 para1_2, u16 para2_1, u16 para2_2, u16 para3_1, u16 para3_2, u8 noVal)
{
	if (noVal == SHOW_NO_HAL) {
		ISP_VERBOSE("(%d,%d)", para1_1, para1_2);
		if (Lev > 0)
			ISP_VERBOSE("->(%d,%d)", para2_1, para2_2);
		if (Lev > 1)
			ISP_VERBOSE("->(X,X)");
	} else if (noVal == SHOW_NO_ALL) {
		ISP_VERBOSE("(X,X)");
		if (Lev > 0)
			ISP_VERBOSE("->(X,X)");
		if (Lev > 1)
			ISP_VERBOSE("->(%d,%d)", para3_1, para3_2);
	} else {
		ISP_VERBOSE("(%d,%d)", para1_1, para1_2);
		if (Lev > 0)
			ISP_VERBOSE("->(%d,%d)", para2_1, para2_2);
		if (Lev > 1)
			ISP_VERBOSE("->(%d,%d)", para3_1, para3_2);
	}
}

void IQ_PPShow_3(u8 Lev, u16 para1_1, u16 para1_2, u16 para1_3, u16 para2_1, u16 para2_2, u16 para2_3,
		 u16 para3_1, u16 para3_2, u16 para3_3, u8 noVal)
{
	if (noVal == SHOW_NO_HAL) {
		ISP_VERBOSE("(%d,%d,%d)", para1_1, para1_2, para1_3);
		if (Lev > 0)
			ISP_VERBOSE("->(%d,%d,%d)", para2_1, para2_2, para2_3);
		if (Lev > 1)
			ISP_VERBOSE("->(X,X,X)");
	} else if (noVal == SHOW_NO_ALL) {
		ISP_VERBOSE("(X,X,X)");
		if (Lev > 0)
			ISP_VERBOSE("->(X,X,X)");
		if (Lev > 1)
			ISP_VERBOSE("->(%d,%d,%d)", para3_1, para3_2, para3_3);
	} else {
		ISP_VERBOSE("(%d,%d,%d)", para1_1, para1_2, para1_3);
		if (Lev > 0)
			ISP_VERBOSE("->(%d,%d,%d)", para2_1, para2_2, para2_3);
		if (Lev > 1)
			ISP_VERBOSE("->(%d,%d,%d)", para3_1, para3_2, para3_3);
	}
}

int IQ_Print_IPNAME(char **IPname, u8 ip_ind)
{
	switch (ip_ind) {
	case 0:
		*IPname = "FPN";
		break;
	case 1:
		*IPname = "SDC";
		break;
	case 2:
		*IPname = "DPC";
		break;
	case 3:
		*IPname = "GE";
		break;
	case 4:
		*IPname = "ANTICT";
		break;
	case 5:
		*IPname = "RGBIR";
		break;
	case 6:
		*IPname = "OBC";
		break;
	case 7:
		*IPname = "GAMA_C2A_ISP";
		break;
	case 8:
		*IPname = "LSC";
		break;
	case 9:
		*IPname = "ALSC";
		break;
	case 10:
		*IPname = "BDNR";
		break;
	case 11:
		*IPname = "SpikeNR";
		break;
	case 12:
		*IPname = "BSNR";
		break;
	case 13:
		*IPname = "NM";
		break;
	case 14:
		*IPname = "DM";
		break;
	case 15:
		*IPname = "PostDN";
		break;
	case 16:
		*IPname = "FalseColor";
		break;
	case 17:
		*IPname = "GAMA_A2A_ISP";
		break;
	case 18:
		*IPname = "MCNR";
		break;
	case 19:
		*IPname = "NLM";
		break;
	case 20:
		*IPname = "XNR";
		break;
	case 21:
		*IPname = "LDC";
		break;
	case 22:
		*IPname = "GAMA_A2C_SC";
		break;
	case 23:
		*IPname = "CCM";
		break;
	case 24:
		*IPname = "HSV";
		break;
	case 25:
		*IPname = "GAMA_C2A_SC";
		break;
	case 26:
		*IPname = "R2Y";
		break;
	case 27:
		*IPname = "TwoDPK";
		break;
	case 28:
		*IPname = "LCE";
		break;
	case 29:
		*IPname = "DLC";
		break;
	case 30:
		*IPname = "UVC";
		break;
	case 31:
		*IPname = "IHC";
		break;
	case 32:
		*IPname = "ICC";
		break;
	case 33:
		*IPname = "IBC";
		break;
	case 34:
		*IPname = "IHCICC";
		break;
	case 35:
		*IPname = "FCC";
		break;
	case 36:
		*IPname = "ACK";
		break;
	case 37:
		*IPname = "YEE";
		break;
	case 38:
		*IPname = "ACLUT";
		break;
	case 39:
		*IPname = "WDR_GBL";
		break;
	case 40:
		*IPname = "WDR_LOC";
		break;
	case 41:
		*IPname = "ADJUV";
		break;
	case 42:
		*IPname = "MXNR";
		break;
	case 43:
		*IPname = "YUVGAMA";
		break;
	case 44:
		*IPname = "YCUVM10";
		break;
	case 45:
		*IPname = "COLORTRANS";
		break;
	case 47:
		*IPname = "HDR16to12";
		break;
	case 48:
		*IPname = "ITP";
		break;
	case 49:
		*IPname = "IQINFO";
		break;
	case 50:
		*IPname = "SHOWLUT";
		break;
	case 51:
		*IPname = "INDTBL";
		break;
	case 52:
		*IPname = "TEMPTURE";
		break;
	case 53:
		*IPname = "PARAINTER";
		break;
	default:
		*IPname = "unknown";
	}
	return 0;
}

int IQ_Print_APINAME(char **IPname, u8 ip_ind)
{
	switch (ip_ind) {
	case 0:
		*IPname = "[XX]:AUTO";
		break;
	case 1:
		*IPname = "[20]:FPN";
		break;
	case 2:
		*IPname = "[20]:NR_BAYER";
		break;
	case 3:
		*IPname = "[20]:RGBMATRIX";
		break;
	case 4:
		*IPname = "[20]:SATURATION";
		break;
	case 5:
		*IPname = "[20]:OBC";
		break;
	case 6:
		*IPname = "[20]:FALSECOLOR";
		break;
	case 7:
		*IPname = "[20]:FALSECOLOR2";
		break;
	case 8:
		*IPname = "[20]:CROSSTALK";
		break;
	case 9:
		*IPname = "[20]:NR_DeSpike";
		break;
	case 10:
		*IPname = "[20]:SHARPNESS";
		break;
	case 11:
		*IPname = "[20]:SHARPNESS2";
		break;
	case 12:
		*IPname = "[20]:NR3D";
		break;
	case 13:
		*IPname = "[20]:BRIGHTNESS";
		break;
	case 14:
		*IPname = "[20]:LIGHTNESS";
		break;
	case 15:
		*IPname = "[20]:CONTRAST";
		break;
	case 16:
		*IPname = "[20]:GMA";
		break;
	case 17:
		*IPname = "[20]:ColorToGray";
		break;
	case 18:
		*IPname = "[20]:CSA";
		break;
	case 19:
		*IPname = "[20]:NR_NLM";
		break;
	case 20:
		*IPname = "[20]:DEFOG";
		break;
	case 21:
		*IPname = "[20]:DRC";
		break;
	case 22:
		*IPname = "[20]:DPC";
		break;
	case 23:
		*IPname = "[20]:HSV";
		break;
	case 24:
		*IPname = "[20]:WDR_LOC";
		break;
	case 25:
		*IPname = "[20]:RGBIR";
		break;
	case 26:
		*IPname = "[20]:YUVGMA";
		break;
	case 27:
		*IPname = "[20]:BDNR";
		break;
	case 28:
		*IPname = "[20]:HDR16to12";
		break;
	case 29:
		*IPname = "[20]:COLORTRANS";
		break;
	case 32:
		*IPname = "[XX]:APIMAX";
		break;
	default:
		*IPname = "[XX]:N/A";
	}
	return 0;
}

int IQ_Print_IPInfo(iq_handle_t *handle, IQ2_BLK_List BlockTbl, char **IPname, char **IPen, u8 ip_ind)
{
	u8 funen = 0;

	switch (ip_ind) {
	case 0:
		funen = handle->iq.IQ_FPN[BlockTbl.FPN].data[0];
		break;
	case 1:
		funen = handle->iq.IQ_SDC[BlockTbl.SDC].data[0];
		break;
	case 2:
		funen = handle->iq.IQ_DPC[BlockTbl.DPC].data[0];
		break;
	case 3:
		funen = handle->iq.IQ_GE[BlockTbl.GE].data[0];
		break;
	case 4:
		funen = handle->iq.IQ_ANTICT[BlockTbl.ANTICT].data[0];
		break;
	case 5:
		funen = handle->iq.IQ_RGBIR[BlockTbl.RGBIR].data[0];
		break;
	case 6:
		funen = handle->iq.IQ_OBC[BlockTbl.OBC].data[0];
		break;
	case 7:
		funen = handle->iq.IQ_GAMA_C2A_ISP[BlockTbl.GAMA_C2A_ISP].data[0];
		break;
	case 8:
		funen = handle->iq.IQ_LSC[BlockTbl.LSC].data[0];
		break;
	case 9:
		funen = handle->iq.IQ_ALSC[BlockTbl.ALSC].data[0];
		break;
	case 10:
		funen = handle->iq.IQ_BDNR[BlockTbl.BDNR].data[0];
		break;
	case 11:
		funen = handle->iq.IQ_SpikeNR[BlockTbl.SpikeNR].data[0];
		break;
	case 12:
		funen = handle->iq.IQ_BSNR[BlockTbl.BSNR].data[0];
		break;
	case 13:
		funen = handle->iq.IQ_NM[BlockTbl.NM].data[0];
		break;
	case 14:
		funen = handle->iq.IQ_DM[BlockTbl.DM].data[0];
		break;
	case 15:
		funen = handle->iq.IQ_PostDN[BlockTbl.PostDN].data[0];
		break;
	case 16:
		funen = handle->iq.IQ_FalseColor[BlockTbl.FalseColor].data[0];
		break;
	case 17:
		funen = handle->iq.IQ_GAMA_A2A_ISP.data[0];
		break;
	case 18:
		funen = handle->iq.IQ_MCNR[BlockTbl.MCNR].data[2];
		break;
	case 19:
		funen = handle->iq.IQ_NLM[BlockTbl.NLM].data[0];
		break;
	case 20:
		funen = handle->iq.IQ_XNR[BlockTbl.XNR].data[0];
		break;
	case 21:
		funen = handle->iq.IQ_LDC.data[0];
		break;
	case 22:
		funen = handle->iq.IQ_GAMA_A2C_SC.data[0];
		break;
	case 23:
		funen = handle->iq.IQ_CCM[BlockTbl.CCM].data[0];
		break;
	case 24:
		funen = handle->iq.IQ_HSV[BlockTbl.HSV].data[0];
		break;
	case 25:
		funen = handle->iq.IQ_GAMA_C2A_SC[BlockTbl.GAMA_C2A_SC].data[0];
		break;
	case 26:
		funen = handle->iq.IQ_R2Y.data[0];
		break;
	case 27:
		funen = handle->iq.IQ_TwoDPK[BlockTbl.TwoDPK].data[0];
		break;
	case 28:
		funen = handle->iq.IQ_LCE.data[0];
		break;
	case 29:
		funen = handle->iq.IQ_DLC.data[0];
		break;
	case 30:
		funen = handle->iq.IQ_UVC[BlockTbl.UVC].data[0];
		break;
	case 31:
		funen = handle->iq.IQ_IHC[BlockTbl.IHC].data[0];
		break;
	case 32:
		funen = handle->iq.IQ_ICC[BlockTbl.ICC].data[0];
		break;
	case 33:
		funen = handle->iq.IQ_IBC[BlockTbl.IBC].data[0];
		break;
	case 35:
		funen = handle->iq.IQ_FCC[BlockTbl.FCC].data[0];
		break;
	case 36:
		funen = handle->iq.IQ_ACK[BlockTbl.ACK].data[0];
		break;
	case 37:
		funen = handle->iq.IQ_YEE[BlockTbl.YEE].data[0] | handle->iq.IQ_YEE[BlockTbl.YEE].data[2];
		break;
	case 39:
		funen = handle->iq.IQ_WDR_GBL.data[0];
		break;
	case 40:
		funen = handle->iq.IQ_WDR_LOC.data[42];
		break;
	case 41:
		funen = handle->iq.IQ_ADJUV[BlockTbl.ADJUV].data[0];
		break;
	case 42:
		funen = handle->iq.IQ_MXNR[BlockTbl.MXNR].data[0];
		break;
	case 43:
		funen = handle->iq.IQ_YUVGAMA[BlockTbl.YUVGAMA].data[0];
		break;
	case 44:
		funen = handle->iq.IQ_YCUVM10[BlockTbl.YCUVM10].data[0];
		break;
	case 45:
		funen = handle->iq.IQ_COLORTRANS.data[0];
		break;
	case 47:
		funen = handle->iq.IQ_HDR16to12[BlockTbl.HDR16to12].data[0];
		break;
	default:
		funen = 0;
	}
	IQ_Print_IPNAME(IPname, ip_ind);
	*IPen = funen == 1 ? "V" : " ";
	return 0;
}

int IQ_Print_IQOPMODE(u8 ip_ind, u8 mod)
{
	char *MODname = "";
	char *IPname = "";

	IQ_Print_IPNAME(&IPname, ip_ind);
	switch (mod) {
	case 0:
		MODname = "NORMAL MODE";
		break;
	case 1:
		MODname = "TUNING MODE";
		break;
	case 2:
		MODname = "API1.0 MODE";
		break;
	case 3:
		MODname = "API2.0 MODE";
		break;
	case 4:
		MODname = "STOP MODE";
		break;
	}
	ISP_VERBOSE("\n[%s] %s(%d) --> %s!!!!\n", __FUNCTION__, IPname, ip_ind, MODname);
	return 0;
}

int IQ_Print_ParaInter_ALL(iq_handle_t *handle, u8 Lev)
{
	IQ_ITP_CFG *interEn = &handle->iq_interp.interEn;
	iq_cfg_info info;
	char *IPname = "";
	u32 itpOfs;
	int ItemS, i, j;

	ISP_VERBOSE("//** [doInt(%s):%d] BLK : paraInter\n",
		    handle->uinter == 1 ? "Normal" : handle->uinter == 0 ? "OFF" : "SaveCPU", handle->iq_interp.inter3a);
	IQ_Print_IPNAME(&IPname, 48);
	ISP_VERBOSE("(%s)\n", IPname);
	for (i = DBG_IQ_ITP_START + 1; i < DBG_IQ_ITP_END; i++) {
		cfg_getcfg_info_byenum(i, 0, &info);
		ItemS = IQ_PARAMETER_TYPE(info.type);
		itpOfs = iq_ITP_offset[i - DBG_IQ_ITP_START - 1];
		ISP_VERBOSE("//** %-18s = [%d]", nameITP[i - DBG_IQ_ITP_START - 1], interEn->data[itpOfs]);
		for (j = 1; j < info.col; j++) {
			if (ItemS == 2)
				ISP_VERBOSE("%d", read_u16(&interEn->data[itpOfs + j * ItemS]));
			else
				ISP_VERBOSE("%d", interEn->data[itpOfs + j * ItemS]);
			if (j == info.col - 1 || info.col == 1)
				ISP_VERBOSE("\n");
			else
				ISP_VERBOSE(",");
		}
	}
	return 0;
}

int IQ_Print_TEMPTURE_ALL(iq_handle_t *handle, u8 tind, u8 Lev)
{
	return 0;
}

#define ITP_OFFSET(ip) iq_ITP_offset[DBG_IQ_ITP_##ip - DBG_IQ_ITP_HDR16to12]

/* All parameters of one block: the table of all gains and the interpolated set */
#define PRINT_PARAMS(ip, all, sub) do { \
	for (i = DBG_IQ_##ip##_START + 1; i < DBG_IQ_##ip##_END; i++) { \
		cfg_getcfg_info_byenum(i, 0, &info); \
		ItemS = IQ_PARAMETER_TYPE(info.type); \
		paOfs = iq_##ip##_offset[i - DBG_IQ_##ip##_START - 1]; \
		ISP_VERBOSE("//** [%d]%-15s= ", interEn->data[itpOfs + i - DBG_IQ_##ip##_START], \
			    name##ip[i - DBG_IQ_##ip##_START - 1]); \
		for (j = 0; j < info.col; j++) { \
			if (ItemS == 2) \
				IQ_PPShow_1(Lev, read_u16(&all->data[paOfs + j * ItemS]), \
					    read_u16(&sub->data[paOfs + j * ItemS]), 0, SHOW_NO_HAL, 0, 0); \
			else \
				IQ_PPShow_1(Lev, all->data[paOfs + j * ItemS], sub->data[paOfs + j * ItemS], 0, \
					    SHOW_NO_HAL, 0, 0); \
			if (j == info.col - 1 || info.col == 1) \
				ISP_VERBOSE("\n"); \
			else \
				ISP_VERBOSE(","); \
		} \
	} \
} while (0)

#define PRINT_BLOCK(id, ip, blk) \
int IQ_Print_##ip##_ALL(iq_handle_t *handle, u8 isoind, u8 blkind, u8 Lev) \
{ \
	IQ_ITP_CFG *interEn = &handle->iq_interp.interEn; \
	IQ_##ip##_CFG *all = &handle->iq.IQ_##ip blk; \
	IQ_##ip##_CFG *sub = &handle->iq_sub.IQ_##ip; \
	iq_cfg_info info; \
	char *IPname = ""; \
	u32 paOfs, itpOfs = ITP_OFFSET(ip); \
	int ItemS, i, j; \
\
	IQ_Print_IndShow(isoind, blkind); \
	IQ_Print_IPNAME(&IPname, id); \
	ISP_VERBOSE("(%s)\n", IPname); \
	IQ_Print_GainShow(&handle->iq_info3a, blkind); \
	IQ_Print_TitleShow(Lev, interEn->data[itpOfs]); \
	PRINT_PARAMS(ip, all, sub); \
	return 0; \
}

PRINT_BLOCK(0, FPN, [blkind])
PRINT_BLOCK(47, HDR16to12, [blkind])
PRINT_BLOCK(1, SDC, [blkind])
PRINT_BLOCK(2, DPC, [blkind])
PRINT_BLOCK(3, GE, [blkind])
PRINT_BLOCK(4, ANTICT, [blkind])
PRINT_BLOCK(5, RGBIR, [blkind])
PRINT_BLOCK(6, OBC, [blkind])
PRINT_BLOCK(7, GAMA_C2A_ISP, [blkind])
PRINT_BLOCK(8, LSC, [blkind])
PRINT_BLOCK(9, ALSC, [blkind])
PRINT_BLOCK(10, BDNR, [blkind])
PRINT_BLOCK(11, SpikeNR, [blkind])
PRINT_BLOCK(12, BSNR, [blkind])
PRINT_BLOCK(13, NM, [blkind])
PRINT_BLOCK(14, DM, [blkind])
PRINT_BLOCK(15, PostDN, [blkind])
PRINT_BLOCK(16, FalseColor, [blkind])
PRINT_BLOCK(17, GAMA_A2A_ISP,)
PRINT_BLOCK(18, MCNR, [blkind])
PRINT_BLOCK(19, NLM, [blkind])
PRINT_BLOCK(20, XNR, [blkind])
PRINT_BLOCK(21, LDC,)
PRINT_BLOCK(22, GAMA_A2C_SC,)

int IQ_Print_CCM_ALL(iq_handle_t *handle, u8 isoind, u8 blkind, u8 Lev)
{
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	IQ_ITP_CFG *interEn = &handle->iq_interp.interEn;
	IQ_CCM_CFG *all_cct = &handle->iq.IQ_CCM[iq3a->cct_ind_now];
	IQ_CCM_CFG *all_cctNew = &handle->iq.IQ_CCM[iq3a->cct_indm[iq3a->cct_ind_now]];
	IQ_CCM_CFG *sub = &handle->iq_sub.IQ_CCM;
	iq_cfg_info info;
	char *IPname = "";
	u32 paOfs, itpOfs = ITP_OFFSET(CCM);
	int ItemS, i, j;

	IQ_Print_IndShow(isoind, blkind);
	IQ_Print_IPNAME(&IPname, 23);
	ISP_VERBOSE("(%s)\n", IPname);
	IQ_Print_GainShow(&handle->iq_info3a, blkind);
	IQ_Print_CctShow(iq3a, iq3a->cct_ind_now);
	IQ_Print_TitleShow(Lev, interEn->data[itpOfs]);
	for (i = DBG_IQ_CCM_START + 1; i < DBG_IQ_CCM_END; i++) {
		cfg_getcfg_info_byenum(i, 0, &info);
		ItemS = IQ_PARAMETER_TYPE(info.type);
		paOfs = iq_CCM_offset[i - DBG_IQ_CCM_START - 1];
		ISP_VERBOSE("//** [%d]%-15s= ", interEn->data[itpOfs + i - DBG_IQ_CCM_START],
			    nameCCM[i - DBG_IQ_CCM_START - 1]);
		for (j = 0; j < info.col; j++) {
			if (iq3a->cct_newLow == 0) {
				if (ItemS == 2)
					IQ_PPShow_1(Lev, read_u16(&all_cct->data[paOfs + j * 2]),
						    read_u16(&sub->data[paOfs + j * 2]), 0, SHOW_NO_HAL, 0, 0);
				else
					IQ_PPShow_1(Lev, all_cct->data[paOfs + j * ItemS],
						    sub->data[paOfs + j * ItemS], 0, SHOW_NO_HAL, 0, 0);
			} else {
				if (ItemS == 2)
					IQ_PPShow_1(Lev, read_u16(&all_cctNew->data[paOfs + j * 2]),
						    read_u16(&sub->data[paOfs + j * 2]), 0, SHOW_NO_HAL, 0, 0);
				else
					IQ_PPShow_1(Lev, all_cctNew->data[paOfs + j * ItemS],
						    sub->data[paOfs + j * ItemS], 0, SHOW_NO_HAL, 0, 0);
			}
			if (j == info.col - 1 || info.col == 1)
				ISP_VERBOSE("\n");
			else
				ISP_VERBOSE(",");
		}
	}
	return 0;
}

PRINT_BLOCK(24, HSV, [blkind])

int IQ_Print_GAMA_C2A_SC_ALL(iq_handle_t *handle, u8 isoind, u8 blkind, u8 Lev)
{
	IQ_ITP_CFG *interEn = &handle->iq_interp.interEn;
	IQ_GAMA_C2A_SC_CFG *all = &handle->iq.IQ_GAMA_C2A_SC[blkind];
	IQ_GAMA_C2A_SC_CFG *sub = &handle->iq_sub.IQ_GAMA_C2A_SC;
	iq_cfg_info info;
	char *IPname = "";
	u32 paOfs, itpOfs = ITP_OFFSET(GAMA_C2A_SC);
	int ItemS, i, j, LineC, LoopC;
	u8 tblscl;
	u16 tbllen;

	tblscl = handle->uTblScale == 0 ? 1 : handle->uTblScale > 16 ? 16 : handle->uTblScale;
	tbllen = 256 / tblscl > 256 ? 256 : 256 / tblscl;
	LineC = tblscl > 4 ? 4 : 8;

	IQ_Print_IndShow(isoind, blkind);
	IQ_Print_IPNAME(&IPname, 25);
	ISP_VERBOSE("(%s)\n", IPname);
	IQ_Print_GainShow(&handle->iq_info3a, blkind);
	IQ_Print_TitleShow(Lev, interEn->data[itpOfs]);
	for (i = DBG_IQ_GAMA_C2A_SC_START + 1; i < DBG_IQ_GAMA_C2A_SC_END; i++) {
		cfg_getcfg_info_byenum(i, 0, &info);
		ItemS = IQ_PARAMETER_TYPE(info.type);
		paOfs = iq_GAMA_C2A_SC_offset[i - DBG_IQ_GAMA_C2A_SC_START - 1];
		ISP_VERBOSE("//** [%d]%-15s= ", interEn->data[itpOfs + i - DBG_IQ_GAMA_C2A_SC_START],
			    nameGAMA_C2A_SC[i - DBG_IQ_GAMA_C2A_SC_START - 1]);
		if (info.col >= 16) {
			LoopC = tbllen;
			tblscl = handle->uTblScale == 0 ? 1 : handle->uTblScale > 16 ? 16 : handle->uTblScale;
			ISP_VERBOSE("(step:%d)\n", tblscl);
		} else {
			LoopC = info.col;
			tblscl = 1;
		}
		for (j = 0; j < LoopC; j++) {
			if (ItemS == 2)
				IQ_PPShow_1(Lev, read_u16(&all->data[paOfs + j * tblscl * 2]),
					    read_u16(&sub->data[paOfs + j * tblscl * 2]), 0, SHOW_NO_HAL, 0, 0);
			else
				IQ_PPShow_1(Lev, all->data[paOfs + j * tblscl * ItemS],
					    sub->data[paOfs + j * tblscl * ItemS], 0, SHOW_NO_HAL, 0, 0);
			if (info.col >= 16 && tbllen != 256 && j == LoopC - 1) {
				ISP_VERBOSE("\n");
				if (ItemS == 2)
					IQ_PPShow_1(Lev, read_u16(&all->data[paOfs + 255 * 2]),
						    read_u16(&sub->data[paOfs + 255 * 2]), 0, SHOW_NO_HAL, 0, 0);
				else
					IQ_PPShow_1(Lev, all->data[paOfs + 255 * ItemS],
						    sub->data[paOfs + 255 * ItemS], 0, SHOW_NO_HAL, 0, 0);
			}
			if (j == info.col - 1 || info.col == 1 || (j != 0 && (j + 1) % LineC == 0))
				ISP_VERBOSE("\n");
			else
				ISP_VERBOSE(",");
		}
	}
	return 0;
}

PRINT_BLOCK(26, R2Y,)
PRINT_BLOCK(27, TwoDPK, [blkind])
PRINT_BLOCK(28, LCE,)
PRINT_BLOCK(29, DLC,)
PRINT_BLOCK(30, UVC, [blkind])

int IQ_Print_IHC_ALL(iq_handle_t *handle, u8 isoind, u8 blkind, u8 blkind2, u8 Lev)
{
	IQ_ITP_CFG *interEn = &handle->iq_interp.interEn;
	IQ_IHC_CFG *all = &handle->iq.IQ_IHC[blkind];
	IQ_IHC_CFG *sub = &handle->iq_sub.IQ_IHC;
	IQ_IHCICC_CFG *all_2 = &handle->iq.IQ_IHCICC[blkind2];
	IQ_IHCICC_CFG *sub_2 = &handle->iq_sub.IQ_IHCICC;
	iq_cfg_info info;
	char *IPname = "";
	u32 paOfs, itpOfs = ITP_OFFSET(IHC);
	int ItemS, i, j;

	IQ_Print_IndShow(isoind, blkind);
	IQ_Print_IPNAME(&IPname, 31);
	ISP_VERBOSE("(%s)\n", IPname);
	IQ_Print_GainShow(&handle->iq_info3a, blkind);
	IQ_Print_TitleShow(Lev, interEn->data[itpOfs]);
	PRINT_PARAMS(IHC, all, sub);
	ISP_VERBOSE("//****** ISOIND[%d]-->BlockTbl[%d] (IHCICC)\n", isoind, blkind2);
	itpOfs += 4;
	PRINT_PARAMS(IHCICC, all_2, sub_2);
	return 0;
}

int IQ_Print_IHCICC_ALL(iq_handle_t *handle, u8 isoind, u8 blkind, u8 Lev)
{
	int i, j, k = 0;
	iq_cfg_info info;
	u8 *data;

	printf("enter %s\n", __FUNCTION__);
	for (i = 0; i < 8; i++) {
		cfg_getcfg_info_byenum(DBG_IQ_IHCICC_START + 1 + i, 0, &info);
		printf("[%s][%d]idx:%d, col:%d, row:%d, type:%d \n", __FUNCTION__, k, i, info.col, info.row, info.type);
		for (k = 0; k < 16; k++) {
			printf("val:");
			data = &handle->iq.IQ_IHCICC[k].data[iq_IHCICC_offset[i]];
			for (j = 0; j < info.col; j++) {
				switch (info.type) {
				case 1:
				case 2:
				case 8:
				case 9:
				case 14:
				case 15:
					printf("%d, ", ((u16 *)data)[j]);
					break;
				default:
					printf("%d, ", data[j]);
				}
			}
			printf("\n");
		}
		printf("\n");
	}
	return 0;
}

PRINT_BLOCK(32, ICC, [blkind])
PRINT_BLOCK(33, IBC, [blkind])
PRINT_BLOCK(35, FCC, [blkind])
PRINT_BLOCK(36, ACK, [blkind])
PRINT_BLOCK(37, YEE, [blkind])
PRINT_BLOCK(38, ACLUT, [blkind])
PRINT_BLOCK(39, WDR_GBL,)
PRINT_BLOCK(40, WDR_LOC,)
PRINT_BLOCK(41, ADJUV, [blkind])
PRINT_BLOCK(42, MXNR, [blkind])
PRINT_BLOCK(43, YUVGAMA, [blkind])
PRINT_BLOCK(44, YCUVM10, [blkind])
PRINT_BLOCK(45, COLORTRANS,)

int IQ_Print_IQINFO(iq_handle_t *handle, u8 isoind)
{
	int i;
	u32 GainTbl[16];

	if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG)
		memcpy(GainTbl, handle->iq.GainTbl1, sizeof(GainTbl));
	else
		memcpy(GainTbl, handle->iq.GainTbl0, sizeof(GainTbl));

	ISP_VERBOSE("//* IQpara:MSTAR/SUB (IQINFO) \n");
	ISP_VERBOSE("//* chip_version = %d\n", handle->iq.chip_version);
	ISP_VERBOSE("//* present_ind  = %d\n", handle->iq.present_ind);
	ISP_VERBOSE("//* present_cct  = %d(%d)\n", handle->iq_info3a.cct_now, handle->iq_info3a.cct_ind_now);
	ISP_VERBOSE("//* present_temp = %d(%d)\n", handle->iq_info3a.temp_now, handle->iq_info3a.temp_ind_now);
	ISP_VERBOSE("//* GainTbl(Mod:%d) = \n", handle->iq_info3a.IQ_ParaMode);
	for (i = 0; i < 5; i++)
		ISP_VERBOSE("[%2d]%5d, \n", i, GainTbl[i]);
	for (i = 5; i < 10; i++)
		ISP_VERBOSE("[%2d]%5d, \n", i, GainTbl[i]);
	for (i = 11; i < 16; i++)
		ISP_VERBOSE("[%2d]%5d, \n", i, GainTbl[i]);
	return 0;
}

int IQ_Print_ShowLUT(iq_handle_t *handle, u8 isoind)
{
	int i;
	char *IPname = "";

	ISP_VERBOSE("//* Set block via [iq.debug.blkid id(0~%d)]!!!\n", 53);
	for (i = 0; i < 54; i++) {
		IQ_Print_IPNAME(&IPname, i);
		ISP_VERBOSE("|%2d:%-12s", i, IPname);
		if (i != 0 && (i + 1) % 5 == 0)
			ISP_VERBOSE("\n");
	}
	ISP_VERBOSE("|%2d:ShowOFF\n", 54);
	return 0;
}

int IQ_Print_ShowBlkTbl(iq_handle_t *handle, u8 isoind, IQ2_BLK_List blklist)
{
	ISP_VERBOSE("\n//=[BlkInd(Mod: %d) under ISO ind: %d]=\n", handle->iq_info3a.IQ_ParaMode, isoind);
	ISP_VERBOSE("/** [%d]FPN     |[%d]SDC     |[%d]DPC     |[%d]GE          \n", blklist.FPN, blklist.SDC,
		    blklist.DPC, blklist.GE);
	ISP_VERBOSE("/** [%d]ANTICT  |[%d]RGBIR   |[%d]OBC     |[%d]LSC         \n", blklist.ANTICT, blklist.RGBIR,
		    blklist.OBC, blklist.LSC);
	ISP_VERBOSE("/** [%d]ALSC    |[%d]BDNR    |[%d]SpikeNR |[%d]BSNR        \n", blklist.ALSC, blklist.BDNR,
		    blklist.SpikeNR, blklist.BSNR);
	ISP_VERBOSE("/** [%d]NM      |[%d]DM      |[%d]PostDN  |[%d]FalseColor  \n", blklist.NM, blklist.DM,
		    blklist.PostDN, blklist.FalseColor);
	ISP_VERBOSE("/** [%d]MCNR    |[%d]NLM     |[%d]XNR     |[%d]LDC         \n", blklist.MCNR, blklist.NLM,
		    blklist.XNR, blklist.LDC);
	ISP_VERBOSE("/** [%d]CCM     |[%d]HSV     |[%d]R2Y     |[%d]TwoDPK      \n", blklist.CCM, blklist.HSV,
		    blklist.R2Y, blklist.TwoDPK);
	ISP_VERBOSE("/** [%d]LCE     |[%d]DLC     |[%d]UVC     |[%d]IHC         \n", blklist.LCE, blklist.DLC,
		    blklist.UVC, blklist.IHC);
	ISP_VERBOSE("/** [%d]ICC     |[%d]IBC     |[%d]IHCICC  |[%d]FCC         \n", blklist.ICC, blklist.IBC,
		    blklist.IHCICC, blklist.FCC);
	ISP_VERBOSE("/** [%d]ACK     |[%d]YEE     |[%d]ACLUT   |[%d]WDR_GBL     \n", blklist.ACK, blklist.YEE,
		    blklist.ACLUT, blklist.WDR_GBL);
	ISP_VERBOSE("/** [%d]WDR_LOC |[%d]ADJUV   |[%d]MXNR    |[%d]YUVGAMA     \n", blklist.WDR_LOC, blklist.ADJUV,
		    blklist.MXNR, blklist.YUVGAMA);
	ISP_VERBOSE("/** [%d]YCUVM10 |[%d]COLORTRANS                            \n", blklist.YCUVM10,
		    blklist.COLORTRANS);
	ISP_VERBOSE("/** [GAMA related IP]\n");
	ISP_VERBOSE("/** [%d]C2A_ISP |[%d]A2A_ISP |[%d]A2C_SC  |[%d]C2A_SC      \n\n", blklist.GAMA_C2A_ISP,
		    blklist.GAMA_A2A_ISP, blklist.GAMA_A2C_SC, blklist.GAMA_C2A_SC);
	return 0;
}

int IQ_Print_APILEV_ALL(iq_handle_t *handle, u8 isoind)
{
	IQ2_TEMPTURE_CFG *temp = &handle->iq_sub.IQ2_TEMPTURE;

	ISP_VERBOSE("//=======================================================");
	ISP_VERBOSE("\n//=[TempLev(Mod: %d) under ISO ind: %d]====================\n", handle->iq_info3a.IQ_ParaMode,
		    isoind);
	ISP_VERBOSE("/** [%d, %d, %d, %d, %d]: OB, DDP, CSK, SAT, NR3D\n", temp->u8ob, temp->u8spike, temp->u8ge,
		    temp->u8sat, temp->u8nr3d);
	ISP_VERBOSE("/** [%d/%d/%d, %d/%d/%d, %d/%d]: ColorT, Sharpness, NR2D\n", temp->u8colortone[0],
		    temp->u8colortone[1], temp->u8colortone[2], temp->u8sharpness[0], temp->u8sharpness[1],
		    temp->u8sharpness[2], temp->u8nr2d[0], temp->u8nr2d[1]);
	return ISP_VERBOSE("//=======================================================\n\n");
}

int IQ_APIPrint_CCM(IQAPI20_CCM *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16Coef   = {");
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.u16Coef[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** ISO_BPen  = %d\n", API->paraAPI_A.ISO_BPen);
	ISP_VERBOSE("//** u16CCTthrH= %d\n", API->paraAPI_A.paraAPI[2].u16CCTthr);
	ISP_VERBOSE("//** u16CoefH  = {");
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[2].u16Coef[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16CCTthrM= %d\n", API->paraAPI_A.paraAPI[1].u16CCTthr);
	ISP_VERBOSE("//** u16CoefM  = {");
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[1].u16Coef[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16CCTthrL= %d\n", API->paraAPI_A.paraAPI[0].u16CCTthr);
	ISP_VERBOSE("//** u16CoefL  = {");
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[0].u16Coef[i]);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_SAT(IQAPI20_SAT *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [Advance MODE]\n");
	ISP_VERBOSE("//** Advance Enable      = %d\n", API->Advance);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8SatAllStr     = %d\n", API->paraAPI_M.paraAPI.u8SatAllStr);
	ISP_VERBOSE("//** u8SatByYthr     = %d\n", API->paraAPI_M.paraAPI.u8SatByYthr);
	ISP_VERBOSE("//** u8SatKillByYstr = %d\n", API->paraAPI_M.paraAPI.u8SatKillByYstr);
	ISP_VERBOSE("//** u8SatBySthr     = %d\n", API->paraAPI_M.paraAPI.u8SatBySthr);
	ISP_VERBOSE("//** u8SatKillBySstr = %d\n", API->paraAPI_M.paraAPI.u8SatKillBySstr);
	ISP_VERBOSE("\n");
	for (i = 0; i < 5; i++)
		ISP_VERBOSE("//** u8SatByY_SFT_Adv[i]  = %d\n", API->paraAPI_M.paraAPI.u8SatByY_SFT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("//** u8SatByY_LUT_Adv[i] = %d\n", API->paraAPI_M.paraAPI.u8SatByY_LUT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 5; i++)
		ISP_VERBOSE("//** u8SatByS_SFT_Adv[i]  = %d\n", API->paraAPI_M.paraAPI.u8SatByS_SFT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("//** u8SatByS_LUT_Adv[i] = %d\n", API->paraAPI_M.paraAPI.u8SatByS_LUT_Adv[i]);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8SatAllStr     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8SatAllStr);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8SatByYthr     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8SatByYthr);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8SatKillByYstr = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8SatKillByYstr);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8SatBySthr     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8SatBySthr);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8SatKillBySstr = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8SatKillBySstr);
	ISP_VERBOSE("}\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("\n");
		for (j = 0; j < 5; j++)
			ISP_VERBOSE("//** u8SatByY_SFT_Adv[j]  = %d\n", API->paraAPI_A.paraAPI[i].u8SatByY_SFT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("//** u8SatByY_LUT_Adv[j] = %d\n", API->paraAPI_A.paraAPI[i].u8SatByY_LUT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 5; j++)
			ISP_VERBOSE("//** u8SatByS_SFT_Adv[j]  = %d\n", API->paraAPI_A.paraAPI[i].u8SatByS_SFT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("//** u8SatByS_LUT_Adv[j] = %d\n", API->paraAPI_A.paraAPI[i].u8SatByS_LUT_Adv[j]);
	}
	return 0;
}

int IQ_APIPrint_FPN(IQAPI20_FPN *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16Start X/Y = %d/%d\n", API->paraAPI_M.paraAPI.u16Start_X,
		    API->paraAPI_M.paraAPI.u16Start_Y);
	ISP_VERBOSE("//** u16Width/Height = %d/%d\n", API->paraAPI_M.paraAPI.u16Width, API->paraAPI_M.paraAPI.u8Height);
	ISP_VERBOSE("//** u16Pre_Offset = %d\n", API->paraAPI_M.paraAPI.u16Pre_Offset);
	ISP_VERBOSE("//** u8Pre_Offset_Sign = %d\n", API->paraAPI_M.paraAPI.u8Pre_Offset_Sign);
	ISP_VERBOSE("//** u16Diff_TH = %d\n", API->paraAPI_M.paraAPI.u16Diff_TH);
	ISP_VERBOSE("//** u16Cmp_Ratio = %d\n", API->paraAPI_M.paraAPI.u16Cmp_Ratio);
	ISP_VERBOSE("//** u8Frame_Num = %d\n", API->paraAPI_M.paraAPI.u8Frame_Num);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u16Start X= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Start_X);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Start Y= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Start_Y);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Width = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Width);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Height = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Height);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Pre_Offset = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Pre_Offset);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Pre_Offset_Sign= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Pre_Offset_Sign);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Diff_TH = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Diff_TH);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Cmp_Ratio = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Cmp_Ratio);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Frame_Num = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Frame_Num);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_NR_BAYER(IQAPI20_NR_BAYER *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16THR R/G/B = %d/%d/%d\n", API->paraAPI_M.paraAPI.u16THRR, API->paraAPI_M.paraAPI.u16THRG,
		    API->paraAPI_M.paraAPI.u16THRB);
	ISP_VERBOSE("//** u8STR  R/G/B = %d/%d/%d\n", API->paraAPI_M.paraAPI.u8STRR, API->paraAPI_M.paraAPI.u8STRG,
		    API->paraAPI_M.paraAPI.u8STRB);
	ISP_VERBOSE("//** u8STEP R/G/B = %d/%d/%d\n", API->paraAPI_M.paraAPI.u8STEPR, API->paraAPI_M.paraAPI.u8STEPG,
		    API->paraAPI_M.paraAPI.u8STEPB);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u16THR R = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THRR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        G = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THRG);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        B = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THRB);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8STR  R = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STRR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        G = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STRG);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        B = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STRB);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8STEP R = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STEPR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        G = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STEPG);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**        B = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STEPB);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_OBC(IQAPI20_OBC *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16ValR = %d\n", API->paraAPI_M.paraAPI.u16ValR);
	ISP_VERBOSE("//** u16ValGr= %d\n", API->paraAPI_M.paraAPI.u16ValGr);
	ISP_VERBOSE("//** u16ValGb= %d\n", API->paraAPI_M.paraAPI.u16ValGb);
	ISP_VERBOSE("//** u16ValB = %d\n", API->paraAPI_M.paraAPI.u16ValB);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u16ValR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16ValR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16ValGr= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16ValGr);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16ValGb= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16ValGb);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16ValB = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16ValB);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_FCOLOR(IQAPI20_FCOLOR *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8STR = %d\n", API->paraAPI_M.paraAPI.u8STR);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8STR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("\n");
	return 0;
}

int IQ_APIPrint_FCOLOR2(IQAPI20_FCOLOR2 *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8STR = %d\n", API->paraAPI_M.paraAPI.u8STR);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8STR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("\n");
	return 0;
}

int IQ_APIPrint_CR(IQAPI20_CR *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//*** [I3M_I1] ***//\n");
	ISP_VERBOSE("//** V2en  = %d\n", API->V2En);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** (L) u8STR  = %d\n", API->paraAPI_M.paraAPI.u8STR_L);
	ISP_VERBOSE("//** (L) u16THR = %d\n", API->paraAPI_M.paraAPI.u16THR_L);
	ISP_VERBOSE("//** (H) u8STR  = %d\n", API->paraAPI_M.paraAPI.u8STR_H);
	ISP_VERBOSE("//** (H) u16THR = %d\n", API->paraAPI_M.paraAPI.u16THR_H);
	ISP_VERBOSE("//** (V2)u8STR  = %d\n", API->paraAPI_M.paraAPI.u8STR_V2);
	ISP_VERBOSE("//** (V2)u16THR = %d\n", API->paraAPI_M.paraAPI.u16THR_V2);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** (L) u8STR  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR_L);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** (L) u16THR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THR_L);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** (H) u8STR  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR_H);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** (H) u16THR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THR_H);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** (V2)u8STR  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR_V2);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** (V2)u16THR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16THR_V2);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("\n");
	return 0;
}

int IQ_APIPrint_NR_DeSpike(IQAPI20_NR_DeSpike *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8BlendRatio = %d\n", API->paraAPI_M.paraAPI.u8BlendRatio);
	ISP_VERBOSE("//** u8NBR_STR    = %d\n", API->paraAPI_M.paraAPI.u8NBR_STR);
	ISP_VERBOSE("//** u8MEAN_STR   = %d\n", API->paraAPI_M.paraAPI.u8MEAN_STR);
	ISP_VERBOSE("//** u8CENCOR_STR = %d\n", API->paraAPI_M.paraAPI.u8CENCOR_STR);
	ISP_VERBOSE("//** u8MEAN_GAIN  = %d\n", API->paraAPI_M.paraAPI.u8MEAN_GAIN);
	ISP_VERBOSE("//** u16NBR_THR   = %d\n", API->paraAPI_M.paraAPI.u16NBR_THR);
	ISP_VERBOSE("//** u16CENCOR_THR= %d\n", API->paraAPI_M.paraAPI.u16CENCOR_THR);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8BlendRatio = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8BlendRatio);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8NBR_STR    = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8NBR_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8MEAN_STR   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8MEAN_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8CENCOR_STR = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8CENCOR_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8MEAN_GAIN  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8MEAN_GAIN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16NBR_THR   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16NBR_THR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16CENCOR_THR= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16CENCOR_THR);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_SHP(IQAPI20_SHP *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16GAIN       E/T = %d/%d\n", API->paraAPI_M.paraAPI.EDGE.u16GAIN,
		    API->paraAPI_M.paraAPI.TEXTURE.u16GAIN);
	ISP_VERBOSE("//** u8STR         E/T = %d/%d\n", API->paraAPI_M.paraAPI.EDGE.u8STR,
		    API->paraAPI_M.paraAPI.TEXTURE.u8STR);
	ISP_VERBOSE("//** u16OVER       E/T = %d/%d\n", API->paraAPI_M.paraAPI.EDGE.u16OVER,
		    API->paraAPI_M.paraAPI.TEXTURE.u16OVER);
	ISP_VERBOSE("//** u16UNDER      E/T = %d/%d\n", API->paraAPI_M.paraAPI.EDGE.u16UNDER,
		    API->paraAPI_M.paraAPI.TEXTURE.u16UNDER);
	ISP_VERBOSE("//** u8NOISE_THR   E/T = %d/%d\n", API->paraAPI_M.paraAPI.EDGE.u8NOISE_THR,
		    API->paraAPI_M.paraAPI.TEXTURE.u8NOISE_THR);
	ISP_VERBOSE("//** u16GAIN           = %d\n", API->paraAPI_M.paraAPI.u16GAIN);
	ISP_VERBOSE("//** u8NOISE_THR       = %d\n", API->paraAPI_M.paraAPI.u8NOISE_THR);
	ISP_VERBOSE("//** u8NOISE_STR       = %d\n", API->paraAPI_M.paraAPI.u8NOISE_STR);
	ISP_VERBOSE("//** u8GAIN_LUT        = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u8GAIN_LUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** bLUMA_EN          = %d\n", API->paraAPI_M.paraAPI.bLUMA_EN);
	ISP_VERBOSE("//** u16LUMA_BYPASS_THR= %d\n", API->paraAPI_M.paraAPI.u16LUMA_BYPASS_THR);
	ISP_VERBOSE("//** u8Luma_LUT_STR    = %d\n", API->paraAPI_M.paraAPI.u8Luma_LUT_STR);
	ISP_VERBOSE("//** u8LUMA_LUT        = {");
	for (i = 0; i < 8; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u8LUMA_LUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u16GAIN         E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].EDGE.u16GAIN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                 T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].TEXTURE.u16GAIN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8STR           E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].EDGE.u8STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                 T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].TEXTURE.u8STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16OVER         E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].EDGE.u16OVER);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                 T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].TEXTURE.u16OVER);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16UNDER        E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].EDGE.u16UNDER);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                 T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].TEXTURE.u16UNDER);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8NOISE_THR     E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].EDGE.u8NOISE_THR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                 T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].TEXTURE.u8NOISE_THR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16GAIN           = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16GAIN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8NOISE_THR       = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8NOISE_THR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8NOISE_STR       = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8NOISE_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8GAIN_LUT        =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8GAIN_LUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** bLUMA_EN          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bLUMA_EN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16LUMA_BYPASS_THR= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16LUMA_BYPASS_THR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Luma_LUT_STR    = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Luma_LUT_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8LUMA_LUT        =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 8; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8LUMA_LUT[j]);
		ISP_VERBOSE("}\n");
	}
	return 0;
}

int IQ_APIPrint_SHP2(IQAPI20_SHP2 *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8OverShootGain  E/T = %d/%d\n", API->paraAPI_M.paraAPI.nEdgeCtrl.u8OverShootGain,
		    API->paraAPI_M.paraAPI.nTextureCtrl.u8OverShootGain);
	ISP_VERBOSE("//** u8UnderShootGain E/T = %d/%d\n", API->paraAPI_M.paraAPI.nEdgeCtrl.u8UnderShootGain,
		    API->paraAPI_M.paraAPI.nTextureCtrl.u8UnderShootGain);
	ISP_VERBOSE("//** u8Coring          E  = {");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.nEdgeCtrl.u8CorLUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Scling          E  = {");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.nEdgeCtrl.u8SclLUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Coring          T  = {");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.nTextureCtrl.u8CorLUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Scling          T  = {");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.nTextureCtrl.u8SclLUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8EdgeKill           = {");
	for (i = 0; i < 6; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u8EdgeKillLUT[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8CornerReduce       = %d\n", API->paraAPI_M.paraAPI.u8CornerReduce);
	ISP_VERBOSE("//** bDirEn               = %d\n", API->paraAPI_M.paraAPI.bDirEn);
	ISP_VERBOSE("//** u16SharpnessUD       = %d\n", API->paraAPI_M.paraAPI.u16SharpnessUD);
	ISP_VERBOSE("//** u16SharpnessD        = %d\n", API->paraAPI_M.paraAPI.u16SharpnessD);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8OverShootGain  E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nEdgeCtrl.u8OverShootGain);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                  T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nTextureCtrl.u8OverShootGain);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8UnderShootGain E = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nEdgeCtrl.u8UnderShootGain);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//**                  T = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nTextureCtrl.u8UnderShootGain);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Coring         E = \n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nEdgeCtrl.u8CorLUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u8Scling         E = \n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nEdgeCtrl.u8SclLUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u8Coring         T = \n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nTextureCtrl.u8CorLUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u8Scling         T = \n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].nTextureCtrl.u8SclLUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u8EdgeKill         = \n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 6; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8EdgeKillLUT[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u8CornerReduce     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8CornerReduce);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** bDirEn             = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bDirEn);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16SharpnessUD     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16SharpnessUD);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16SharpnessD      = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16SharpnessD);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_NR_3D(IQAPI20_NR_3D *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [Advance MODE]\n");
	ISP_VERBOSE("//** Advance Enable      = %d\n", API->Advance);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8C_SF_STR          = %d\n", API->paraAPI_M.paraAPI.u8C_SF_STR);
	ISP_VERBOSE("//** u8C_TF_STR          = %d\n", API->paraAPI_M.paraAPI.u8C_TF_STR);
	ISP_VERBOSE("//** u8Y_TF_STR          = %d\n", API->paraAPI_M.paraAPI.u8Y_TF_STR);
	ISP_VERBOSE("//** u8Y_SF_STR          = %d\n", API->paraAPI_M.paraAPI.u8Y_SF_STR);
	ISP_VERBOSE("//** u8Y_SF_ADAP_STR     = %d\n", API->paraAPI_M.paraAPI.u8Y_SF_ADAP_STR);
	ISP_VERBOSE("//** u8Y_BLEND_MOTION_TH = %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_MOTION_TH);
	ISP_VERBOSE("//** u8Y_BLEND_MOTION_WEI= %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_MOTION_WEI);
	ISP_VERBOSE("//** u8Y_BLEND_STILL_TH  = %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_STILL_TH);
	ISP_VERBOSE("//** u8Y_BLEND_STILL_WEI = %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_STILL_WEI);
	ISP_VERBOSE("//** u8Y_BLEND_OTHER_WEI = %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_OTHER_WEI);
	ISP_VERBOSE("//** u8Y_PK_MOTION_TH    = %d\n", API->paraAPI_M.paraAPI.u8Y_PK_MOTION_TH);
	ISP_VERBOSE("//** u8Y_PK_MOTION_WEI   = %d\n", API->paraAPI_M.paraAPI.u8Y_PK_MOTION_WEI);
	ISP_VERBOSE("//** u8Y_PK_STILL_TH     = %d\n", API->paraAPI_M.paraAPI.u8Y_PK_STILL_TH);
	ISP_VERBOSE("//** u8Y_PK_STILL_WEI    = %d\n", API->paraAPI_M.paraAPI.u8Y_PK_STILL_WEI);
	ISP_VERBOSE("//** u8Y_PK_OTHER_WEI    = %d\n", API->paraAPI_M.paraAPI.u8Y_PK_OTHER_WEI);
	ISP_VERBOSE("//** u8Y_TF_STR_Adv[i]      = %d\n", API->paraAPI_M.paraAPI.u8Y_TF_STR_Adv);
	ISP_VERBOSE("\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u8Y_TF_LUT_Adv[i]       = %d\n", API->paraAPI_M.paraAPI.u8Y_TF_LUT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 8; i++)
		ISP_VERBOSE("//** u8Y_TF_STR_BY_LY_Adv[i] = %d\n", API->paraAPI_M.paraAPI.u8Y_TF_STR_BY_LY_Adv[i]);
	ISP_VERBOSE("//** u8C_TF_STR_Adv[i]      = %d\n", API->paraAPI_M.paraAPI.u8C_TF_STR_Adv);
	ISP_VERBOSE("\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u8C_TF_LUT_Adv[i]       = %d\n", API->paraAPI_M.paraAPI.u8C_TF_LUT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 8; i++)
		ISP_VERBOSE("//** u8C_TF_STR_BY_LY_Adv[i] = %d\n", API->paraAPI_M.paraAPI.u8C_TF_STR_BY_LY_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u8Y_BLEND_LUT_Adv[i]    = %d\n", API->paraAPI_M.paraAPI.u8Y_BLEND_LUT_Adv[i]);
	ISP_VERBOSE("\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u16Y_PK_LUT_Adv[i]       = %d\n", API->paraAPI_M.paraAPI.u16Y_PK_LUT_Adv[i]);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8C_SF_STR          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8C_SF_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8C_TF_STR          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8C_TF_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_TF_STR          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_TF_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_SF_STR          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_SF_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_SF_ADAP_STR     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_SF_ADAP_STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_BLEND_MOTION_TH = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_BLEND_MOTION_TH);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_BLEND_MOTION_WEI= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_BLEND_MOTION_WEI);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_BLEND_STILL_TH  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_BLEND_STILL_TH);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_BLEND_STILL_WEI = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_BLEND_STILL_WEI);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_BLEND_OTHER_WEI = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_BLEND_OTHER_WEI);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_PK_MOTION_TH    = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_PK_MOTION_TH);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_PK_MOTION_WEI   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_PK_MOTION_WEI);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_PK_STILL_TH     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_PK_STILL_TH);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_PK_STILL_WEI    = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_PK_STILL_WEI);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8Y_PK_OTHER_WEI    = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8Y_PK_OTHER_WEI);
	ISP_VERBOSE("}\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("//** u8Y_TF_STR_Adv[j]      = %d\n", API->paraAPI_A.paraAPI[i].u8Y_TF_STR_Adv);
		ISP_VERBOSE("\n");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("//** u8Y_TF_LUT_Adv[j]       = %d\n", API->paraAPI_A.paraAPI[i].u8Y_TF_LUT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 8; j++)
			ISP_VERBOSE("//** u8Y_TF_STR_BY_LY_Adv[j] = %d\n",
				    API->paraAPI_A.paraAPI[i].u8Y_TF_STR_BY_LY_Adv[j]);
		ISP_VERBOSE("//** u8C_TF_STR_Adv[j]      = %d\n", API->paraAPI_A.paraAPI[i].u8C_TF_STR_Adv);
		ISP_VERBOSE("\n");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("//** u8C_TF_LUT_Adv[j]       = %d\n", API->paraAPI_A.paraAPI[i].u8C_TF_LUT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 8; j++)
			ISP_VERBOSE("//** u8C_TF_STR_BY_LY_Adv[j] = %d\n",
				    API->paraAPI_A.paraAPI[i].u8C_TF_STR_BY_LY_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("//** u8Y_BLEND_LUT_Adv[j]    = %d\n",
				    API->paraAPI_A.paraAPI[i].u8Y_BLEND_LUT_Adv[j]);
		ISP_VERBOSE("\n");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("//** u16Y_PK_LUT_Adv[j]      = %d\n",
				    API->paraAPI_A.paraAPI[i].u16Y_PK_LUT_Adv[j]);
	}
	return 0;
}

int IQ_APIPrint_BRI(IQAPI20_BRI *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u32level = %d\n", API->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u32level = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_LIG(IQAPI20_LIG *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u32level = %d\n", API->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u32level = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_CST(IQAPI20_CST *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u32level = %d\n", API->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u32level = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	return 0;
}

static inline int table_len(int size, u8 tblscl, int min)
{
	int len = size / tblscl;

	return len < min ? min : len > size ? size : len;
}

static inline __attribute__((always_inline)) void print_rgb_lut(GMA_PARA *para, u16 tbllen, u8 tblscl, int LineC)
{
	int i;

	for (i = 0; i < tbllen; i++) {
		ISP_VERBOSE("(%d, %d, %d)/", para->u16LUTR[i * tblscl], para->u16LUTG[i * tblscl],
			    para->u16LUTB[i * tblscl]);
		if (tbllen != 256 && i == tbllen - 1) {
			ISP_VERBOSE("\n");
			ISP_VERBOSE("(%d, %d, %d)", para->u16LUTR[255], para->u16LUTG[255], para->u16LUTB[255]);
		}
		if (i != 0 && (i + 1) % LineC == 0)
			ISP_VERBOSE("\n");
	}
}

int IQ_APIPrint_GMA(IQAPI20_GMA *API, u8 api_id, u8 tblscl, u8 isoind)
{
	char *IPname = "";
	int i, LineC;
	u16 tbllen;

	tbllen = table_len(256, tblscl, 16);
	LineC = tblscl > 4 ? 4 : 8;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16LUT R/G/B (step%d) =\n", tblscl);
	print_rgb_lut(&API->paraAPI_M.paraAPI, tbllen, tblscl, LineC);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("//** u16LUT R/G/B [ind:%2d] =\n", i);
		print_rgb_lut(&API->paraAPI_A.paraAPI[i], tbllen, tblscl, LineC);
	}
	return 0;
}

int IQ_APIPrint_GMA_EFT(IQAPI20_BRI *API0, IQAPI20_LIG *API1, IQAPI20_CST *API2, IQAPI20_GMA *API3, u8 api_id,
			u8 tblscl, u8 isoind)
{
	char *IPname = "";
	int i, LineC;
	u16 tbllen;

	tbllen = table_len(256, tblscl, 16);
	LineC = tblscl > 4 ? 4 : 8;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, 13);
	if (api_id == 13)
		ISP_VERBOSE("(V)");
	ISP_VERBOSE("%s/", IPname);
	IQ_Print_APINAME(&IPname, 14);
	if (api_id == 14)
		ISP_VERBOSE("(V)");
	ISP_VERBOSE("%s/", IPname);
	IQ_Print_APINAME(&IPname, 15);
	if (api_id == 15)
		ISP_VERBOSE("(V)");
	ISP_VERBOSE("%s/", IPname);
	IQ_Print_APINAME(&IPname, 16);
	if (api_id == 16)
		ISP_VERBOSE("(V)");
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d/%d/%d/%d, APImod: %d/%d/%d/%d\n", isoind, API0->APIen, API1->APIen,
		    API2->APIen, API3->APIen, API0->APImode, API1->APImode, API2->APImode, API3->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u32lev_BRI = %d\n", API0->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//** u32lev_LIG = %d\n", API1->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//** u32lev_CST = %d\n", API2->paraAPI_M.paraAPI.u32level);
	ISP_VERBOSE("//** u16Lut_GMA R/G/B (step%d) =\n", tblscl);
	print_rgb_lut(&API3->paraAPI_M.paraAPI, tbllen, tblscl, LineC);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u32lev_BRI = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API0->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32lev_LIG = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API1->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32lev_CST = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API2->paraAPI_A.paraAPI[i].u32level);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Lut_GMA R/G/B [ind:%2d] =\n", 16);
	print_rgb_lut(&API3->paraAPI_M.paraAPI, tbllen, tblscl, LineC);
	return 0;
}

int IQ_APIPrint_CTG(IQAPI20_CTG *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** bEn = %d\n", API->paraAPI_M.paraAPI.bEn);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** bEn = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bEn);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_CSA(IQAPI20_CSA *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** CSAmode     = %d\n", API->paraAPI_M.paraAPI.CSAmode);
	ISP_VERBOSE("//** u32GainLuma = %d\n", API->paraAPI_M.paraAPI.u32GainLuma);
	ISP_VERBOSE("//** u32GainHue  = %d\n", API->paraAPI_M.paraAPI.u32GainHue);
	ISP_VERBOSE("//** u32GainSat  = %d\n", API->paraAPI_M.paraAPI.u32GainSat);
	ISP_VERBOSE("//** u32LumaLut  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u32LumaLut[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32HueLut   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u32HueLut[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32SatLut   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.u32SatLut[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** CSAmode     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].CSAmode);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32GainLuma = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32GainLuma);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32GainHue  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32GainHue);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32GainSat  = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32GainSat);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u32LumaLut  =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32LumaLut[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u32HueLut   =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32HueLut[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u32SatLut   =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 16; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u32SatLut[j]);
		ISP_VERBOSE("}\n");
	}
	return 0;
}

int IQ_APIPrint_NR_NLM(IQAPI20_NR_NLM *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8STR          = %d\n", API->paraAPI_M.paraAPI.u8STR);
	ISP_VERBOSE("//** bLUMA_EN       = %d\n", API->paraAPI_M.paraAPI.bLUMA_EN);
	ISP_VERBOSE("//** bLSCREF_EN     = %d\n", API->paraAPI_M.paraAPI.bLSCREF_EN);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8STR          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8STR);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** bLUMA_EN       = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bLUMA_EN);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** bLSCREF_EN     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bLSCREF_EN);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_DPC(IQAPI20_DPC *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8HotPixEn         = %d\n", API->paraAPI_M.paraAPI.u8HotPixEn);
	ISP_VERBOSE("//** u16HotPixCompSlpoe = %d\n", API->paraAPI_M.paraAPI.u16HotPixCompSlpoe);
	ISP_VERBOSE("//** u8DarkPixEn        = %d\n", API->paraAPI_M.paraAPI.u8DarkPixEn);
	ISP_VERBOSE("//** u16DakrPixCompSlpoe= %d\n", API->paraAPI_M.paraAPI.u16DakrPixCompSlpoe);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8HotPixEn         = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8HotPixEn);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16HotPixCompSlpoe = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16HotPixCompSlpoe);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8DarkPixEn        = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8DarkPixEn);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16DakrPixCompSlpoe= {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16DakrPixCompSlpoe);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_HSV(IQAPI20_HSV *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i, j;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** s16Hue_LUT = {");
	for (i = 0; i < 24; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.Hue[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Sat_LUT = {");
	for (i = 0; i < 24; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_M.paraAPI.Sat[i]);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** s16Hue_LUT =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 24; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].Hue[j]);
		ISP_VERBOSE("}\n");
	}
	ISP_VERBOSE("//** u16Sat_LUT =\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("{");
		for (j = 0; j < 24; j++)
			ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].Sat[j]);
		ISP_VERBOSE("}\n");
	}
	return 0;
}

int IQ_APIPrint_WDR_LOC(IQAPI20_WDR *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8DarkGainLmtY   = %d\n", API->paraAPI_M.paraAPI.u8DarkGainLmtY);
	ISP_VERBOSE("//** u8DarkGainLmtC   = %d\n", API->paraAPI_M.paraAPI.u8DarkGainLmtC);
	ISP_VERBOSE("//** u8BrightGainLmtY = %d\n", API->paraAPI_M.paraAPI.u8BrightGainLmtY);
	ISP_VERBOSE("//** u8BrightGainLmtC = %d\n", API->paraAPI_M.paraAPI.u8BrightGainLmtC);
	ISP_VERBOSE("//** u8GlobalGainLmtY = %d\n", API->paraAPI_M.paraAPI.u8GlobalGainLmtY);
	ISP_VERBOSE("//** u16Strength      = %d\n", API->paraAPI_M.paraAPI.u16Strength);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8DarkGainLmtY   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8DarkGainLmtY);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8DarkGainLmtC   = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8DarkGainLmtC);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8BrightGainLmtY = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8BrightGainLmtY);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8BrightGainLmtC = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8BrightGainLmtC);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u8GlobalGainLmtY = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8GlobalGainLmtY);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16Strength      = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16Strength);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_RGBIR(IQAPI20_RGBIR *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8IrPosType     = %d\n", API->paraAPI_M.paraAPI.u8IrPosType);
	ISP_VERBOSE("//** bRemovelEn      = %d\n", API->paraAPI_M.paraAPI.bRemovelEn);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8IrPosType     = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8IrPosType);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** bRemovelEn      = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].bRemovelEn);
	ISP_VERBOSE("}\n");
	return 0;
}

static inline __attribute__((always_inline)) void print_y_lut(YUVGMA_PARA *para, u16 tbllen, u8 tblscl, int LineC)
{
	int i;

	for (i = 0; i < tbllen; i++) {
		ISP_VERBOSE("%d, ", para->u16LUTY[i * tblscl]);
		if (tbllen != 256 && i == tbllen - 1) {
			ISP_VERBOSE("\n");
			ISP_VERBOSE("%d, ", para->u16LUTY[255]);
		}
		if (i != 0 && (i + 1) % LineC == 0)
			ISP_VERBOSE("\n");
	}
}

static inline __attribute__((always_inline)) void print_uv_lut(YUVGMA_PARA *para, u16 tbllen, u8 tblscl, int LineC)
{
	int i;

	for (i = 0; i < tbllen; i++) {
		ISP_VERBOSE("(%d, %d)/", para->u16LUTU[i * tblscl], para->u16LUTV[i * tblscl]);
		if (tbllen != 128 && i == tbllen - 1) {
			ISP_VERBOSE("\n");
			ISP_VERBOSE("(%d, %d)", para->u16LUTU[127], para->u16LUTV[127]);
		}
		if (i != 0 && (i + 1) % LineC == 0)
			ISP_VERBOSE("\n");
	}
}

int IQ_APIPrint_YUVGMA(IQAPI20_YUVGMA *API, u8 api_id, u8 tblscl, u8 isoind)
{
	char *IPname = "";
	int i, LineC;
	u16 tbllen1, tbllen2;

	tbllen1 = table_len(256, tblscl, 16);
	tbllen2 = table_len(128, tblscl, 8);
	LineC = tblscl > 4 ? 4 : 8;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16LUT Y (step%d) =\n", tblscl);
	print_y_lut(&API->paraAPI_M.paraAPI, tbllen1, tblscl, LineC);
	ISP_VERBOSE("//** u16LUT U/V (step%d) =\n", tblscl);
	print_uv_lut(&API->paraAPI_M.paraAPI, tbllen2, tblscl, LineC);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	for (i = 0; i < 16; i++) {
		ISP_VERBOSE("//** u16LUT Y [ind:%2d] =\n", i);
		print_y_lut(&API->paraAPI_A.paraAPI[i], tbllen1, tblscl, LineC);
		ISP_VERBOSE("//** u16LUT U/V [ind:%2d] =\n", i);
		print_uv_lut(&API->paraAPI_A.paraAPI[i], tbllen2, tblscl, LineC);
	}
	return 0;
}

int IQ_APIPrint_BDNR(IQAPI20_BDNR *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u8DNR_Gain          = %d\n", API->paraAPI_M.paraAPI.u8DNR_Gain);
	ISP_VERBOSE("\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u8DNR_TBL_Y[i]      = %d\n", API->paraAPI_M.paraAPI.u8DNR_TBL_Y[i]);
	for (i = 0; i < 8; i++)
		ISP_VERBOSE("//** u8DNR_TBL_Luma[i]   = %d\n", API->paraAPI_M.paraAPI.u8DNR_TBL_Luma[i]);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u8DNR_Gain          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u8DNR_Gain);
	ISP_VERBOSE("}\n");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("//** u8DNR_TBL_Y[i]      = %d\n", API->paraAPI_A.paraAPI[i].u8DNR_TBL_Y[i]);
	ISP_VERBOSE("//** u8DNR_TBL_Luma      = {");
	for (i = 0; i < 8; i++)
		ISP_VERBOSE("//** u8DNR_TBL_Luma[i]   = %d\n", API->paraAPI_A.paraAPI[i].u8DNR_TBL_Luma[i]);
	return 0;
}

int IQ_APIPrint_HDR16to12(IQAPI20_HDR16to12 *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d, APImod: %d\n", isoind, API->APIen, API->APImode);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16R_OFST          = %d\n", API->paraAPI_M.paraAPI.u16R_OFST);
	ISP_VERBOSE("//** u16G_OFST          = %d\n", API->paraAPI_M.paraAPI.u16G_OFST);
	ISP_VERBOSE("//** u16B_OFST          = %d\n", API->paraAPI_M.paraAPI.u16B_OFST);
	ISP_VERBOSE("//** u16STR             = %d\n", API->paraAPI_M.paraAPI.u16STR);
	ISP_VERBOSE("//* [AUTO MODE]\n");
	ISP_VERBOSE("//** u16R_OFST          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16R_OFST);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16G_OFST          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16G_OFST);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16B_OFST          = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16B_OFST);
	ISP_VERBOSE("}\n");
	ISP_VERBOSE("//** u16STR             = {");
	for (i = 0; i < 16; i++)
		ISP_VERBOSE("%d, ", API->paraAPI_A.paraAPI[i].u16STR);
	ISP_VERBOSE("}\n");
	return 0;
}

int IQ_APIPrint_COLORTRANS(IQAPI20_COLORTRANS *API, u8 api_id, u8 isoind)
{
	char *IPname = "";
	int i;

	ISP_VERBOSE("\n//* API");
	IQ_Print_APINAME(&IPname, api_id);
	ISP_VERBOSE("%s!!!!\n", IPname);
	ISP_VERBOSE("//*isoind: %d,  APIen: %d\n", isoind, API->APIen);
	ISP_VERBOSE("//* [MNUAL MODE]\n");
	ISP_VERBOSE("//** u16Y_OFST          = %d\n", API->paraAPI_M.paraAPI.u16Y_OFST);
	ISP_VERBOSE("//** u16U_OFST          = %d\n", API->paraAPI_M.paraAPI.u16U_OFST);
	ISP_VERBOSE("//** u16V_OFST          = %d\n", API->paraAPI_M.paraAPI.u16V_OFST);
	ISP_VERBOSE("\n");
	for (i = 0; i < 9; i++)
		ISP_VERBOSE("//** u16Matrix[i]   = %d\n", API->paraAPI_M.paraAPI.u16Matrix[i]);
	return 0;
}

int IQ_Para_Print_ALL(iq_handle_t *handle, u8 ip_id, u8 isoind, u8 Lev)
{
	IQ2_BLK_List blklist;

	if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG)
		blklist = handle->iq.BlockTbl1[isoind];
	else
		blklist = handle->iq.BlockTbl0[isoind];

	if (ip_id >= 54) {
		ISP_VERBOSE("no iq block index %d\n", ip_id);
		return 0;
	}
	ISP_VERBOSE("\n//******[%s:Lev%d](S)******//\n", __FUNCTION__, Lev);
	switch (ip_id) {
	case 0:
		IQ_Print_FPN_ALL(handle, isoind, blklist.FPN, Lev);
		break;
	case 1:
		IQ_Print_SDC_ALL(handle, isoind, blklist.SDC, Lev);
		break;
	case 2:
		IQ_Print_DPC_ALL(handle, isoind, blklist.DPC, Lev);
		break;
	case 3:
		IQ_Print_GE_ALL(handle, isoind, blklist.GE, Lev);
		break;
	case 4:
		IQ_Print_ANTICT_ALL(handle, isoind, blklist.ANTICT, Lev);
		break;
	case 5:
		IQ_Print_RGBIR_ALL(handle, isoind, blklist.RGBIR, Lev);
		break;
	case 6:
		IQ_Print_OBC_ALL(handle, isoind, blklist.OBC, Lev);
		break;
	case 7:
		IQ_Print_GAMA_C2A_ISP_ALL(handle, isoind, blklist.GAMA_C2A_ISP, Lev);
		break;
	case 8:
		IQ_Print_LSC_ALL(handle, isoind, blklist.LSC, Lev);
		break;
	case 9:
		IQ_Print_ALSC_ALL(handle, isoind, blklist.ALSC, Lev);
		break;
	case 10:
		IQ_Print_BDNR_ALL(handle, isoind, blklist.BDNR, Lev);
		break;
	case 11:
		IQ_Print_SpikeNR_ALL(handle, isoind, blklist.SpikeNR, Lev);
		break;
	case 12:
		IQ_Print_BSNR_ALL(handle, isoind, blklist.BSNR, Lev);
		break;
	case 13:
		IQ_Print_NM_ALL(handle, isoind, blklist.NM, Lev);
		break;
	case 14:
		IQ_Print_DM_ALL(handle, isoind, blklist.DM, Lev);
		break;
	case 15:
		IQ_Print_PostDN_ALL(handle, isoind, blklist.PostDN, Lev);
		break;
	case 16:
		IQ_Print_FalseColor_ALL(handle, isoind, blklist.FalseColor, Lev);
		break;
	case 17:
		IQ_Print_GAMA_A2A_ISP_ALL(handle, isoind, blklist.GAMA_A2A_ISP, Lev);
		break;
	case 18:
		IQ_Print_MCNR_ALL(handle, isoind, blklist.MCNR, Lev);
		break;
	case 19:
		IQ_Print_NLM_ALL(handle, isoind, blklist.NLM, Lev);
		break;
	case 20:
		IQ_Print_XNR_ALL(handle, isoind, blklist.XNR, Lev);
		break;
	case 21:
		IQ_Print_LDC_ALL(handle, isoind, blklist.LDC, Lev);
		break;
	case 22:
		IQ_Print_GAMA_A2C_SC_ALL(handle, isoind, blklist.GAMA_A2C_SC, Lev);
		break;
	case 23:
		IQ_Print_CCM_ALL(handle, isoind, blklist.CCM, Lev);
		break;
	case 24:
		IQ_Print_HSV_ALL(handle, isoind, blklist.HSV, Lev);
		break;
	case 25:
		IQ_Print_GAMA_C2A_SC_ALL(handle, isoind, blklist.GAMA_C2A_SC, Lev);
		break;
	case 26:
		IQ_Print_R2Y_ALL(handle, isoind, blklist.R2Y, Lev);
		break;
	case 27:
		IQ_Print_TwoDPK_ALL(handle, isoind, blklist.TwoDPK, Lev);
		break;
	case 28:
		IQ_Print_LCE_ALL(handle, isoind, blklist.LCE, Lev);
		break;
	case 29:
		IQ_Print_DLC_ALL(handle, isoind, blklist.DLC, Lev);
		break;
	case 30:
		IQ_Print_UVC_ALL(handle, isoind, blklist.UVC, Lev);
		break;
	case 31:
		IQ_Print_IHC_ALL(handle, isoind, blklist.IHC, blklist.IHCICC, Lev);
		break;
	case 32:
		IQ_Print_ICC_ALL(handle, isoind, blklist.ICC, Lev);
		break;
	case 33:
		IQ_Print_IBC_ALL(handle, isoind, blklist.IBC, Lev);
		break;
	case 35:
		IQ_Print_FCC_ALL(handle, isoind, blklist.FCC, Lev);
		break;
	case 36:
		IQ_Print_ACK_ALL(handle, isoind, blklist.ACK, Lev);
		break;
	case 37:
		IQ_Print_YEE_ALL(handle, isoind, blklist.YEE, Lev);
		break;
	case 38:
		IQ_Print_ACLUT_ALL(handle, isoind, blklist.ACLUT, Lev);
		break;
	case 39:
		IQ_Print_WDR_GBL_ALL(handle, isoind, blklist.WDR_GBL, Lev);
		break;
	case 40:
		IQ_Print_WDR_LOC_ALL(handle, isoind, blklist.WDR_LOC, Lev);
		break;
	case 41:
		IQ_Print_ADJUV_ALL(handle, isoind, blklist.ADJUV, Lev);
		break;
	case 42:
		IQ_Print_MXNR_ALL(handle, isoind, blklist.MXNR, Lev);
		break;
	case 43:
		IQ_Print_YUVGAMA_ALL(handle, isoind, blklist.YUVGAMA, Lev);
		break;
	case 44:
		IQ_Print_YCUVM10_ALL(handle, isoind, blklist.YCUVM10, Lev);
		break;
	case 45:
		IQ_Print_COLORTRANS_ALL(handle, isoind, blklist.COLORTRANS, Lev);
		break;
	case 47:
		IQ_Print_HDR16to12_ALL(handle, isoind, blklist.HDR16to12, Lev);
		break;
	case 48:
	case 53:
		IQ_Print_ParaInter_ALL(handle, Lev);
		break;
	case 49:
		IQ_Print_IQINFO(handle, isoind);
		break;
	case 50:
		IQ_Print_ShowLUT(handle, isoind);
		break;
	case 51:
		IQ_Print_ShowBlkTbl(handle, isoind, blklist);
		break;
	case 52:
		IQ_Print_TEMPTURE_ALL(handle, isoind, Lev);
		break;
	}
	ISP_VERBOSE("//******[%s](E)******//\n\n", __FUNCTION__);
	return 0;
}

int IQ_Para_Print_API20(IQAPI20_t *handle, u8 api_id, u8 tblscl, u8 isoind)
{
	if (api_id >= 32) {
		ISP_VERBOSE("no iq block index %d\n", api_id);
		return 0;
	}
	switch (api_id) {
	case 1:
		IQ_APIPrint_FPN(&handle->FPN, api_id, isoind);
		break;
	case 2:
		IQ_APIPrint_NR_BAYER(&handle->NRBayer, api_id, isoind);
		break;
	case 3:
		IQ_APIPrint_CCM(&handle->CCM, api_id, isoind);
		break;
	case 4:
		IQ_APIPrint_SAT(&handle->SAT, api_id, isoind);
		break;
	case 5:
		IQ_APIPrint_OBC(&handle->OBC, api_id, isoind);
		break;
	case 6:
		IQ_APIPrint_FCOLOR(&handle->FCOLOR, api_id, isoind);
		break;
	case 7:
		IQ_APIPrint_FCOLOR2(&handle->FCOLOR2, api_id, isoind);
		break;
	case 8:
		IQ_APIPrint_CR(&handle->CR, api_id, isoind);
		break;
	case 9:
		IQ_APIPrint_NR_DeSpike(&handle->NRDeSpike, api_id, isoind);
		break;
	case 10:
		IQ_APIPrint_SHP(&handle->SHP, api_id, isoind);
		break;
	case 11:
		IQ_APIPrint_SHP2(&handle->SHP2, api_id, isoind);
		break;
	case 12:
		IQ_APIPrint_NR_3D(&handle->NR3D, api_id, isoind);
		break;
	case 13:
	case 14:
	case 15:
	case 16:
		IQ_APIPrint_GMA_EFT(&handle->BRI, &handle->LIG, &handle->CST, &handle->GMA, api_id, tblscl, isoind);
		break;
	case 17:
		IQ_APIPrint_CTG(&handle->CTG, api_id, isoind);
		break;
	case 18:
		IQ_APIPrint_CSA(&handle->CSA, api_id, isoind);
		break;
	case 19:
		IQ_APIPrint_NR_NLM(&handle->NRNlm, api_id, isoind);
		break;
	case 22:
		IQ_APIPrint_DPC(&handle->DPC, api_id, isoind);
		break;
	case 23:
		IQ_APIPrint_HSV(&handle->HSV, api_id, isoind);
		break;
	case 24:
		IQ_APIPrint_WDR_LOC(&handle->WDR_LOC, api_id, isoind);
		break;
	case 25:
		IQ_APIPrint_RGBIR(&handle->RGBIR, api_id, isoind);
		break;
	case 26:
		IQ_APIPrint_YUVGMA(&handle->YUVGMA, api_id, tblscl, isoind);
		break;
	case 27:
		IQ_APIPrint_BDNR(&handle->BDNR, api_id, isoind);
		break;
	case 28:
		IQ_APIPrint_HDR16to12(&handle->HDR16to12, api_id, isoind);
		break;
	case 29:
		IQ_APIPrint_COLORTRANS(&handle->COLORTRANS, api_id, isoind);
		break;
	}
	ISP_VERBOSE("//******[%s](E)******//\n\n", __FUNCTION__);
	return 0;
}
