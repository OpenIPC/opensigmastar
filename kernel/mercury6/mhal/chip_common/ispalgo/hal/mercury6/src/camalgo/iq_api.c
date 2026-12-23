#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/pub/mi_isp_3a_datatype.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"
#include "../../inc/camalgo/calibration_api.h"
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/iq_api.h"

#define IQCFG_PTR(cfg, ofs)         (&(cfg).data[ofs])
#define IQCFG_U8(cfg, ofs)          ((cfg).data[ofs])
#define IQCFG_U16(cfg, ofs)         (*(MS_U16 *)&(cfg).data[ofs])
#define IQCFG_U16A(cfg, ofs, n)     (((MS_U16 *)&(cfg).data[ofs])[n])
#define IQCFG_U32A(cfg, ofs, n)     (((MS_U32 *)&(cfg).data[ofs])[n])

#define IQ_MIN(a, b)                (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b)                (((a) > (b)) ? (a) : (b))
#define IQ_MINMAX(v, lo, hi)        (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

#define API20_NONE                  0xFF
#define IQ_API4(a, b, c, d)         ((MS_U32)(a) | ((MS_U32)(b) << 8) | ((MS_U32)(c) << 16) | ((MS_U32)(d) << 24))

#define IQ_ADJUV_UV_BY_Y_EN                      0x000
#define IQ_ADJUV_YUV_EN                          0x002
#define IQ_ADJUV_UV_BY_S_OPT                     0x004
#define IQ_ADJUV_UV_BY_Y_SFT_X                   0x00C
#define IQ_ADJUV_UV_BY_UV_SHT_X                  0x012
#define IQ_ADJUV_U_BY_Y_TBL_Y                    0x024
#define IQ_ADJUV_V_BY_Y_TBL_Y                    0x02A
#define IQ_ADJUV_U_BY_UV_TBL_Y                   0x030
#define IQ_ADJUV_V_BY_UV_TBL_Y                   0x036
#define IQ_ADJUV_CORING_UV_BY_UV                 0x048
#define IQ_ALSC_EN                               0x000
#define IQ_ALSC_GTBL_WIDTH_M1                    0x00A
#define IQ_ALSC_GTBL_HEIGHT_M1                   0x00C
#define IQ_ALSC_DEL_X_LUT                        0x014
#define IQ_ALSC_DEL_Y_LUT                        0x02E
#define IQ_ALSC_CCT_THR                          0x048
#define IQ_ALSC_R_GAIN_TABLE                     0x04A
#define IQ_ALSC_G_GAIN_TABLE                     0x3E0
#define IQ_ALSC_B_GAIN_TABLE                     0x776
#define IQ_ANTICT_EN                             0x000
#define IQ_ANTICT_TH                             0x006
#define IQ_ANTICT_SFT                            0x008
#define IQ_ANTICT_TH_OFFSET                      0x00A
#define IQ_ANTICT_Y_LUT                          0x00E
#define IQ_BNR_EN                                0x000
#define IQ_BNR_FILTER_STR                        0x008
#define IQ_BNR_WEI_X                             0x00A
#define IQ_BNR_WEICNT_Y                          0x00E
#define IQ_BNR_WEI_Y                             0x016
#define IQ_CCM_EN                                0x000
#define IQ_CCM_COEFF                             0x006
#define IQ_CCM_SAT_GAIN                          0x018
#define IQ_CCM_CCT_THR                           0x01A
#define IQ_COLORTRANS_MIX_EN                     0x000
#define IQ_COLORTRANS_M                          0x006
#define IQ_COLORTRANS_Y_OFFSET                   0x018
#define IQ_COLORTRANS_U_OFFSET                   0x01A
#define IQ_COLORTRANS_V_OFFSET                   0x01C
#define IQ_DM_EN                                 0x000
#define IQ_DM_DEMOIRE_EN                         0x002
#define IQ_DM_HDTL_EN                            0x004
#define IQ_DM_MDTL_EN                            0x006
#define IQ_DM_SMOOTH_EN                          0x008
#define IQ_DM_DBG_MODE                           0x00A
#define IQ_DM_ISO_TH                             0x012
#define IQ_DM_GRADIENT_THRD                      0x014
#define IQ_DM_BYPASS_COLORCHECK                  0x016
#define IQ_DM_COLOR_OFT                          0x018
#define IQ_DM_COLOR_RATIO                        0x01A
#define IQ_DM_HDTL_GAIN_YN                       0x024
#define IQ_DM_HDTL_GAIN_YP                       0x02C
#define IQ_DM_MDTL_GAIN_YN                       0x03C
#define IQ_DM_MDTL_GAIN_YP                       0x044
#define IQ_DM_SMOOTH_RANGE                       0x04C
#define IQ_DM_SMOOTH_STR                         0x04E
#define IQ_DM_DEMOIRE_COLOR_SPACE_SEL            0x050
#define IQ_DM_DEMOIRE_PRESERVE                   0x056
#define IQ_DM_DEMOIRE_STR                        0x05A
#define IQ_DPC_EN                                0x000
#define IQ_DPC_EDGE_MODE                         0x004
#define IQ_DPC_LIGHT_EN                          0x006
#define IQ_DPC_DARK_EN                           0x008
#define IQ_DPC_BLEND_EN                          0x00A
#define IQ_DPC_TH_R                              0x00C
#define IQ_DPC_TH_GR                             0x00E
#define IQ_DPC_TH_GB                             0x010
#define IQ_DPC_TH_B                              0x012
#define IQ_DPC_NEI_SMOOTH                        0x014
#define IQ_DPC_NEI_DELTA_TH                      0x016
#define IQ_DPC_COLOR_RATIO_LR                    0x024
#define IQ_DPC_COLOR_RATIO_LGR                   0x026
#define IQ_DPC_COLOR_RATIO_LGB                   0x028
#define IQ_DPC_COLOR_RATIO_LB                    0x02A
#define IQ_DPC_COLOR_RATIO_LOFF                  0x02C
#define IQ_DPC_COLOR_RATIO_DR                    0x02E
#define IQ_DPC_COLOR_RATIO_DGR                   0x030
#define IQ_DPC_COLOR_RATIO_DGB                   0x032
#define IQ_DPC_COLOR_RATIO_DB                    0x034
#define IQ_DPC_COLOR_RATIO_DOFF                  0x036
#define IQ_DPC_THR_LUT_IN                        0x038
#define IQ_DPC_THR_LUT_OUT                       0x042
#define IQ_DPC_THR_LUT_SLOPE                     0x04C
#define IQ_DPC_Y_LUT_IN                          0x058
#define IQ_DPC_Y_LUT_OUT                         0x062
#define IQ_DPC_Y_LUT_SLOPE                       0x06C
#define IQ_DPC_SORT_EN                           0x078
#define IQ_DPC_SORT_R_EN                         0x07A
#define IQ_DPC_SORT_GR_EN                        0x07C
#define IQ_DPC_SORT_GB_EN                        0x07E
#define IQ_DPC_SORT_B_EN                         0x080
#define IQ_DPC_SORT_1x3_MODE_EN                  0x082
#define IQ_DPC_SORT_LUMTBL_L                     0x08A
#define IQ_DPC_SORT_LUMTBL_D                     0x096
#define IQ_DPC_SORT_LUMTBL_S                     0x0A2
#define IQ_GAMA_C2A_ISP_EN                       0x000
#define IQ_GAMA_C2A_ISP_LUT_R                    0x002
#define IQ_GAMA_C2A_ISP_LUT_G                    0x202
#define IQ_GAMA_C2A_ISP_LUT_B                    0x402
#define IQ_GNR_EN                                0x000
#define IQ_GNR_STR_BY_MOT_EN                     0x002
#define IQ_GNR_STR_BY_HUE_EN                     0x006
#define IQ_GNR_EDGE_DBG_EN                       0x008
#define IQ_GNR_STR_BY_ROI_EN                     0x00A
#define IQ_GNR_STR_BY_MOT_LUT                    0x010
#define IQ_GNR_NRSTR                             0x030
#define IQ_GNR_SMOX                              0x034
#define IQ_GNR_SMOW                              0x036
#define IQ_GNR_EDGT                              0x046
#define IQ_GNR_SMOT                              0x066
#define IQ_GNR_STR_BY_HUE_LUT                    0x086
#define IQ_GNR_STR_BY_SAT_TH                     0x09E
#define IQ_GNR_SMO_BY_MOT_LUT                    0x0AE
#define IQ_HDR_EN                                0x000
#define IQ_HDR_DBG_MODE                          0x00C
#define IQ_HDR_SENSOR_EXP_RATIO                  0x00E
#define IQ_HDR_NR_EN                             0x012
#define IQ_HDR_C_REF_SEL                         0x020
#define IQ_HDR_DYN_RATIO_EN                      0x022
#define IQ_HDR_Y_SRC_SEL                         0x04E
#define IQ_HDR_MOTION_MAXVAL_MODE                0x052
#define IQ_HDR_NOISE_LEVEL_LUMA_SEL              0x054
#define IQ_HDR_YWT_TH1                           0x058
#define IQ_HDR_YWT_TH2                           0x05A
#define IQ_HDR_MOTION_TH                         0x05E
#define IQ_HDR_NOISE_LEVEL                       0x060
#define IQ_HDR_MOTION_BLEND_LUMA_TH              0x082
#define IQ_HDR_MOTIONP_ADJ_X                     0x084
#define IQ_HDR_MOTIONP_ADJ_Y                     0x08A
#define IQ_HDR_MOTIONN_ADJ_X                     0x098
#define IQ_HDR_MOTIONN_ADJ_Y                     0x09E
#define IQ_HSV_EN                                0x000
#define IQ_HSV_HUE                               0x002
#define IQ_HSV_SAT                               0x01A
#define IQ_LSC_EN                                0x000
#define IQ_LSC_CENTER_X                          0x004
#define IQ_LSC_CENTER_Y                          0x006
#define IQ_LSC_SHIFT                             0x008
#define IQ_LSC_RATE_X                            0x00C
#define IQ_LSC_RATE_Y                            0x00E
#define IQ_LSC_R_GAIN_TABLE                      0x010
#define IQ_LSC_G_GAIN_TABLE                      0x050
#define IQ_LSC_B_GAIN_TABLE                      0x090
#define IQ_MXNR_EN                               0x000
#define IQ_MXNR_MATCH_CNT                        0x004
#define IQ_MXNR_UTH                              0x008
#define IQ_MXNR_VTH                              0x00A
#define IQ_MXNR_WEI_Y                            0x00C
#define IQ_NR3D_EN                               0x000
#define IQ_NR3D_SAD_H_SEL                        0x002
#define IQ_NR3D_SW_DBG_EN                        0x004
#define IQ_NR3D_DIFF_BLUR_DF_OFST                0x006
#define IQ_NR3D_DIFF_BLUR_DF_SFT                 0x008
#define IQ_NR3D_STR                              0x00A
#define IQ_NR3D_STR_FIR                          0x00C
#define IQ_NR3D_HISTW_LUT_M2S                    0x014
#define IQ_NR3D_HIST_MOT_MAP_SW                  0x026
#define IQ_NR3D_HIST_UPDATE_PERIOD               0x028
#define IQ_NR3D_ALPHA_REFINE_ENABLE              0x038
#define IQ_NR3D_AR_MOT_TH                        0x03A
#define IQ_NR3D_AR_LUMA_TH                       0x03C
#define IQ_NR3D_IIR_BLENDING_W                   0x042
#define IQ_NR3D_IIR_BLENDING_WB_W                0x052
#define IQ_NR3D_PR_EN                            0x062
#define IQ_NR3D_PR_PFC_DIFF_TH                   0x064
#define IQ_NR3D_PR_MOT_TH                        0x066
#define IQ_NR3D_PR_CONTRAST_TH                   0x06A
#define IQ_NR3D_PR_RATIO_CONF                    0x06E
#define IQ_NR3D_SW_K1                            0x192
#define IQ_NR3D_SW_K2                            0x194
#define IQ_NR3D_LUT                              0x226
#define IQ_OBC_EN                                0x000
#define IQ_OBC_R_OFST                            0x004
#define IQ_OBC_GR_OFST                           0x006
#define IQ_OBC_GB_OFST                           0x008
#define IQ_OBC_B_OFST                            0x00A
#define IQ_OBC_R_GAIN                            0x00C
#define IQ_OBC_GR_GAIN                           0x00E
#define IQ_OBC_GB_GAIN                           0x010
#define IQ_OBC_B_GAIN                            0x012
#define IQ_OBC_P1_EN                             0x000
#define IQ_OBC_P1_R_OFST                         0x004
#define IQ_OBC_P1_GR_OFST                        0x006
#define IQ_OBC_P1_GB_OFST                        0x008
#define IQ_OBC_P1_B_OFST                         0x00A
#define IQ_OBC_P1_R_GAIN                         0x00C
#define IQ_OBC_P1_GR_GAIN                        0x00E
#define IQ_OBC_P1_GB_GAIN                        0x010
#define IQ_OBC_P1_B_GAIN                         0x012
#define IQ_PFC_EN                                0x000
#define IQ_PFC_SAT_AMP_EN                        0x004
#define IQ_PFC_DBG_EN                            0x006
#define IQ_PFC_SKIP_X                            0x020
#define IQ_PFC_YTH_SAT                           0x022
#define IQ_PFC_YTH_ADD                           0x026
#define IQ_PFC_HUE_STR                           0x02A
#define IQ_PFC_DY_SIGMA_Y_W                      0x03E
#define IQ_PFC_GSAT_SWITCH                       0x046
#define IQ_PFC_CNT_SIGMA_X                       0x048
#define IQ_PFC_CNT_SIGMA_Y_W                     0x050
#define IQ_PFC_CLIP_OFFSET                       0x05A
#define IQ_PFC_GBL_STR                           0x05C
#define IQ_PFC_U_STR                             0x05E
#define IQ_PFC_V_STR                             0x060
#define IQ_PFC_G_SKIP                            0x062
#define IQ_R2Y_EN                                0x000
#define IQ_R2Y_COEFF                             0x002
#define IQ_R2Y_Y_ADD_16_POST_EN                  0x014
#define IQ_RGBIR_EN                              0x000
#define IQ_RGBIR_MODE4x4                         0x002
#define IQ_RGBIR_OFFSET_EN                       0x006
#define IQ_RGBIR_OFT_R_RATIO_BY_Y                0x012
#define IQ_RGBIR_OFT_G_RATIO_BY_Y                0x01E
#define IQ_RGBIR_OFT_B_RATIO_BY_Y                0x02A
#define IQ_SDC_EN                                0x000
#define IQ_SDC_TBL                               0x00C
#define IQ_SIIR_EN                               0x000
#define IQ_SIIR_SIGMAX_X                         0x008
#define IQ_SIIR_SIGMAX_Y                         0x00E
#define IQ_SIIR_MOTION_CLIP_GAIN                 0x012
#define IQ_SIIR_MOTION_CLIP                      0x014
#define IQ_SIIR_KER_DYLIM                        0x016
#define IQ_SIIR_WEIGHT_Y_Y                       0x01E
#define IQ_SIIR_WEIGHT_Y_CB                      0x026
#define IQ_SIIR_WEIGHT_Y_CR                      0x02E
#define IQ_SIIR_WEIGHT_Y_DY                      0x036
#define IQ_SIIR_MOTION_CGAIN                     0x03E
#define IQ_SIIR_KER_MOTLIM                       0x04E
#define IQ_SpikeNR_EN                            0x000
#define IQ_SpikeNR_NR_COEF                       0x004
#define IQ_SpikeNR_P_THRD                        0x006
#define IQ_SpikeNR_P_THRD_1                      0x008
#define IQ_SpikeNR_P_THRD_2                      0x00A
#define IQ_SpikeNR_D_11_21_STEP                  0x00C
#define IQ_SpikeNR_D_31_STEP                     0x00E
#define IQ_SpikeNR_YP_22_STEP                    0x010
#define IQ_SpikeNR_P_THRD_3                      0x012
#define IQ_SpikeNR_BLEND_OUT                     0x01E
#define IQ_SpikeNR_Y_LUT                         0x036
#define IQ_UVM_STRENGTH                          0x000
#define IQ_UVM_SAT_MOT_EN                        0x002
#define IQ_UVM_DESAT_BYMOT                       0x004
#define IQ_WDRLOC_EN                             0x000
#define IQ_WDRLOC_BOXNUM                         0x002
#define IQ_WDRLOC_ACDC_EN                        0x00C
#define IQ_WDRLOC_SAT_SRC                        0x01A
#define IQ_WDRLOC_STRENGTH                       0x020
#define IQ_WDRLOC_SYN_SLP                        0x038
#define IQ_WDRLOC_AMPLIMIT_BRIGHT                0x03A
#define IQ_WDRLOC_AMPLIMIT_DARK                  0x03C
#define IQ_WDRLOC_ACGAIN                         0x03E
#define IQ_WDRLOC_OPS_V                          0x048
#define IQ_WDRLOC_FB_S                           0x058
#define IQ_WDRLOC_FB_V                           0x078
#define IQ_WDRLOC_FB_S_HDR                       0x0B8
#define IQ_WDRLOC_FB_V_HDR                       0x0D8
#define IQ_WDRLOC_ALPHA_C                        0x118
#define IQ_WDRLOC_LINEAR_C                       0x15A
#define IQ_WDRLOC_NONLINEAR_C                    0x19C
#define IQ_WDRLOC_SAT_C                          0x1DE
#define IQ_XNR_EN                                0x000
#define IQ_XNR_DW_TH_U                           0x002
#define IQ_XNR_DW_TH_V                           0x004
#define IQ_XNR_DW_TH_BND_U                       0x006
#define IQ_XNR_DW_TH_BND_V                       0x008
#define IQ_XNR_MEAN_YTH                          0x00A
#define IQ_XNR_MEAN_UTH                          0x00C
#define IQ_XNR_MEAN_VTH                          0x00E
#define IQ_XNR_MED_YTH                           0x010
#define IQ_XNR_MED_UTH                           0x012
#define IQ_XNR_MED_VTH                           0x014
#define IQ_XNR_MODE                              0x016
#define IQ_XNR_DUV_LW                            0x018
#define IQ_XNR_DUV_GAP                           0x01A
#define IQ_XNR_MOT_Y_TH_INC                      0x01C
#define IQ_XNR_MOT_U_TH_INC                      0x01E
#define IQ_XNR_MOT_V_TH_INC                      0x020
#define IQ_XNR_BLEND                             0x022
#define IQ_YC10_EN                               0x000
#define IQ_UVM10_M                               0x008
#define IQ_YEE_EE_ADJBYHUE                       0x012
#define IQ_YEE_EE_SAT_TH                         0x02A
#define IQ_YEE_EE_MERGE_EN                       0x056
#define IQ_YEE_EE_DBG_EN                         0x05A
#define IQ_YEE_SBL_LUT_Y                         0x064
#define IQ_YEE_DIR_GAIN_H                        0x06A
#define IQ_YEE_ALL_GAIN_H                        0x06C
#define IQ_YEE_DIR_GAIN_M                        0x06E
#define IQ_YEE_ALL_GAIN_M                        0x070
#define IQ_YEE_COR1_DIR_H                        0x076
#define IQ_YEE_COR1_ALL_H                        0x078
#define IQ_YEE_COR1_DIR_M                        0x07A
#define IQ_YEE_COR1_ALL_M                        0x07C
#define IQ_YEE_DIR_GAIN_ML                       0x07E
#define IQ_YEE_ALL_GAIN_ML                       0x080
#define IQ_YEE_COR1_DIR_ML                       0x084
#define IQ_YEE_COR1_ALL_ML                       0x086
#define IQ_YEE_SMOT                              0x09C
#define IQ_YEE_MOT_NR_STR                        0x0AC
#define IQ_YEE_MOT_GAIN_STDV                     0x0BE
#define IQ_YEE_DN_RATIO                          0x0D4
#define IQ_YEE_NN_RATIO                          0x0E2
#define IQ_YEE_DNRSEL                            0x0EA
#define IQ_YEE_NNRSEL                            0x0EC
#define IQ_YEE_MOTIONNRSEL                       0x0EE
#define IQ_YEE_LABEL_SEL                         0x0F0
#define IQ_YEE_STATE_COR                         0x0F2
#define IQ_YEE_STATE_GAIN                        0x0F4
#define IQ_YEE_STATE_SFT                         0x0F6
#define IQ_YEE_MID_DIR_MOT                       0x0F8
#define IQ_YEE_MID_ALL_MOT                       0x118
#define IQ_YEE_HIGH_DIR                          0x138
#define IQ_YEE_HIGH_ALL                          0x13E
#define IQ_YEE_DTL_MOT_GAIN                      0x14A
#define IQ_YEE_LABELE_WEISTR                     0x16A
#define IQ_YEE_STDVY                             0x190
#define IQ_YEE_STDV_GAIN_SFT_X                   0x19A
#define IQ_YEE_STDV_GAIN                         0x1A0
#define IQ_YEE_COR_MOT_GAIN                      0x1B4
#define IQ_YEE_COR_P                             0x1C4
#define IQ_YEE_COR_N                             0x1CE
#define IQ_YEE_SCALE_P                           0x1D8
#define IQ_YEE_SCALE_N                           0x1E2
#define IQ_YEE_ETC_SFT_X                         0x1EC
#define IQ_YEE_ETC_P                             0x1F2
#define IQ_YEE_ETC_N                             0x200
#define IQ_YEE_OVERSHOOT_TH                      0x20E
#define IQ_YEE_UNDERSHOOT_TH                     0x210
#define IQ_YEE_GAIN_BYMOT                        0x212
#define IQ_YEE_HIGH_DIR_MOT                      0x24E
#define IQ_YEE_HIGH_ALL_MOT                      0x26E
#define IQ_YUVGAMA_EN                            0x000
#define IQ_YUVGAMA_LUT_Y                         0x004
#define IQ_YUVGAMA_LUT_U                         0x204
#define IQ_YUVGAMA_LUT_V                         0x304

inline int IQ_API20_LogPrint(IQAPI20_t *handle, MS_U8 api_id, MS_U8 tblscl, MS_U8 isoind);
MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_NR3D_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_NR3D_P1(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_CCM(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_CTG(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_YCUVM10(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ADJUV(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_OBC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_OBC_P1(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_GE(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_SpikeNR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind);
MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst);
MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_GBL(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_PFC_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DEFOG(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_RGBIR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_R2Y(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_COLORTRANS(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_HDR_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_LSC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_ALSC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_EFFECT(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DUMMY(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_TEMP(iq_handle_t *handle, MS_U8 isoind);
int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind);
MS_U32 hal_IQ_API20_IP2API(MS_U32 blk_ind);
MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr);
void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);
MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);
MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);
inline int IQ_API20_LogPrint(IQAPI20_t *handle, MS_U8 api_id, MS_U8 tblscl, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8DbgMode;
    MS_U8 u8IsoTh;
    MS_U8 u8GradientTh;
    MS_CAM_BOOL bSmoEn;
    MS_U8 u8SmoRange;
    MS_U8 u8SmoStrength;
    MS_CAM_BOOL bDtlEn;
    MS_CAM_BOOL bDtlBypassColorCheck;
    MS_U8 u8DtlColorRatio;
    MS_U8 u8DtlColorOft;
    MS_U8 u8DtlHScale;
    MS_U8 u8DtlMScale;
    MS_U8 u8HdtlGainBase[8] = {0, 2, 4, 8, 4, 2, 0, 0};
    MS_U8 u8MdtlGainBase[8] = {0, 12, 16, 16, 12, 8, 4, 0};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_FCOLOR] == 1 || handle->IQAPI20.FCOLOR.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_FCOLOR, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DM] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DM.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DM.enOpType == SS_OP_TYP_AUTO)
            {
                u8DbgMode = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8DbgMode;
                u8IsoTh = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8IsoTh;
                u8GradientTh = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8GradientTh;
                bSmoEn = (MS_CAM_BOOL)handle->IQAPI20.DM.stAuto.stParaAPI[i].bSmoEn;
                u8SmoRange = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8SmoRange;
                u8SmoStrength = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8SmoStrength;
                bDtlEn = (MS_CAM_BOOL)handle->IQAPI20.DM.stAuto.stParaAPI[i].bDtlEn;
                bDtlBypassColorCheck = (MS_CAM_BOOL)handle->IQAPI20.DM.stAuto.stParaAPI[i].bDtlBypassColorCheck;
                u8DtlColorRatio = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8DtlColorRatio;
                u8DtlColorOft = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8DtlColorOft;
                u8DtlHScale = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8DtlHScale;
                u8DtlMScale = handle->IQAPI20.DM.stAuto.stParaAPI[i].u8DtlMScale;
            }
            else
            {
                u8DbgMode = handle->IQAPI20.DM.stManual.stParaAPI.u8DbgMode;
                u8IsoTh = handle->IQAPI20.DM.stManual.stParaAPI.u8IsoTh;
                u8GradientTh = handle->IQAPI20.DM.stManual.stParaAPI.u8GradientTh;
                bSmoEn = (MS_CAM_BOOL)handle->IQAPI20.DM.stManual.stParaAPI.bSmoEn;
                u8SmoRange = handle->IQAPI20.DM.stManual.stParaAPI.u8SmoRange;
                u8SmoStrength = handle->IQAPI20.DM.stManual.stParaAPI.u8SmoStrength;
                bDtlEn = (MS_CAM_BOOL)handle->IQAPI20.DM.stManual.stParaAPI.bDtlEn;
                bDtlBypassColorCheck = (MS_CAM_BOOL)handle->IQAPI20.DM.stManual.stParaAPI.bDtlBypassColorCheck;
                u8DtlColorRatio = handle->IQAPI20.DM.stManual.stParaAPI.u8DtlColorRatio;
                u8DtlColorOft = handle->IQAPI20.DM.stManual.stParaAPI.u8DtlColorOft;
                u8DtlHScale = handle->IQAPI20.DM.stManual.stParaAPI.u8DtlHScale;
                u8DtlMScale = handle->IQAPI20.DM.stManual.stParaAPI.u8DtlMScale;
            }

            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DBG_MODE) = u8DbgMode;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_ISO_TH) = u8IsoTh;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_GRADIENT_THRD) = u8GradientTh;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_EN) = bSmoEn;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_RANGE) = u8SmoRange;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_STR) = u8SmoStrength;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_HDTL_EN) = bDtlEn;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_MDTL_EN) = bDtlEn;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_BYPASS_COLORCHECK) = bDtlBypassColorCheck;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_COLOR_RATIO) = u8DtlColorRatio;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_COLOR_OFT) = u8DtlColorOft;
            for (j = 0; j < 8; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_HDTL_GAIN_YN + j) = IQ_MIN((u8HdtlGainBase[j] * u8DtlHScale) >> 2, 63);
                IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_HDTL_GAIN_YP + j) = IQ_MIN((u8HdtlGainBase[j] * u8DtlHScale) >> 2, 63);
                IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_MDTL_GAIN_YN + j) = IQ_MIN((u8MdtlGainBase[j] * u8DtlMScale) >> 2, 63);
                IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_MDTL_GAIN_YP + j) = IQ_MIN((u8MdtlGainBase[j] * u8DtlMScale) >> 2, 63);
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_CAM_BOOL bDbgEn;
    MS_U8 u8ColorSpaceSel;
    MS_U8 u8Preserve;
    MS_U8 u8Strength;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DM] == 1 || handle->IQAPI20.DM.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_DM, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_FCOLOR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_EN) = 0;
        }
    }
    else if (handle->IQAPI20.FCOLOR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.FCOLOR.enOpType == SS_OP_TYP_AUTO)
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].bDbgEn;
                u8ColorSpaceSel = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8ColorSpaceSel;
                u8Preserve = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8Preserve;
                u8Strength = handle->IQAPI20.FCOLOR.stAuto.stParaAPI[i].u8Strength;
            }
            else
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.FCOLOR.stManual.stParaAPI.bDbgEn;
                u8ColorSpaceSel = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8ColorSpaceSel;
                u8Preserve = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Preserve;
                u8Strength = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Strength;
            }

            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DBG_MODE) = bDbgEn ? 3 : 0;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_COLOR_SPACE_SEL) = u8ColorSpaceSel;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_PRESERVE) = u8Preserve;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_STR) = u8Strength;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8StrengthByY[8];
    MS_U8 u8StrengthByYEdge[8];
    MS_U8 u8StrengthByCEdge[8];
    MS_U8 u8MaxStrength;
    MS_U8 u8StrengthByMot[16];
    MS_U8 u8MotionClip;
    MS_U8 u8MotionColorReduce;
    MS_U8 u8MotionColorRecover;
    MS_U8 u8PreStrength;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SIIR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_MOT_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SIIR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SIIR.enOpType == SS_OP_TYP_AUTO)
            {
                memcpy(u8StrengthByY, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                memcpy(u8StrengthByYEdge, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
                memcpy(u8StrengthByCEdge, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
                u8MaxStrength = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MaxStrength;
                memcpy(u8StrengthByMot, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByMot, sizeof(u8StrengthByMot));
                u8MotionClip = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionClip;
                u8MotionColorReduce = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionColorReduce;
                u8MotionColorRecover = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionColorRecover;
                u8PreStrength = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8PreStrength;
            }
            else
            {
                memcpy(u8StrengthByY, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
                memcpy(u8StrengthByYEdge, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
                memcpy(u8StrengthByCEdge, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
                u8MaxStrength = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MaxStrength;
                memcpy(u8StrengthByMot, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByMot, sizeof(u8StrengthByMot));
                u8MotionClip = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionClip;
                u8MotionColorReduce = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorReduce;
                u8MotionColorRecover = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorRecover;
                u8PreStrength = handle->IQAPI20.SIIR.stManual.stParaAPI.u8PreStrength;
            }

            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 1;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_Y), u8StrengthByY, sizeof(u8StrengthByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_KER_DYLIM), u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
            for (j = 0; j < 8; j++)
            {
                if (j == 0)
                {
                    IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_DY + j) = IQ_MIN(u8StrengthByYEdge[j] * 4, 255);
                }
                else
                {
                    IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_DY + j) = IQ_MIN(u8StrengthByYEdge[j] * 32 / 10, 255);
                }
            }
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_SIGMAX_X) = u8MaxStrength;
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_SIGMAX_Y) = u8MaxStrength;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CB), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CR), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
            for (j = 0; j < 16; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_KER_MOTLIM + j) = u8StrengthByMot[15 - j];
            }
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CLIP) = u8MotionClip;
            IQCFG_U16(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CLIP_GAIN) = (u8MotionClip * 3) >> 1;

            {
                MS_U8 u8MotionColorReduceLutMax[16] = {0, 0, 1, 2, 3, 5, 6, 9, 12, 16, 21, 27, 42, 64, 95, 128};
                MS_U8 u8MotionColorReduceLut[16];

                for (j = 0; j < 16; j++)
                {
                    u8MotionColorReduceLut[j] = 128 - u8MotionColorReduce * (128 - u8MotionColorReduceLutMax[j]) / 255;
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_UVM[i], IQ_UVM_DESAT_BYMOT), u8MotionColorReduceLut, sizeof(u8MotionColorReduceLut));
            }

            {
                MS_U8 u8MotionColorRecoverLutMax[16];
                MS_U8 u8MotionColorRecoverLut[16];

                memcpy(u8MotionColorRecoverLutMax, IQCFG_PTR(handle->iq_api20.IQ_UVM[i], IQ_UVM_DESAT_BYMOT), sizeof(u8MotionColorRecoverLutMax));
                for (j = 0; j < 16; j++)
                {
                    if (u8MotionColorRecoverLutMax[15 - j] == 0)
                    {
                        u8MotionColorRecoverLutMax[15 - j] = 1;
                    }
                    u8MotionColorRecoverLut[j] = IQ_MIN(u8MotionColorRecover * (16384 / u8MotionColorRecoverLutMax[15 - j] - 128) / 255 + 128, 255);
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CGAIN), u8MotionColorRecoverLut, sizeof(u8MotionColorRecoverLut));
            }

            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_STRENGTH) = u8PreStrength;
            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_MOT_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_CAM_BOOL bDbgEn;
    MS_U16 u16Strength;
    MS_U8 u8MotionEnhance[2];
    MS_U16 u16MaskGenTh;
    MS_U16 u16MeanFilterTh[2];
    MS_U16 u16MedianFilterTh[2];
    MS_U16 u16BlendTh;
    MS_U8 u8BlendGap;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_XNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.XNR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.XNR.enOpType == SS_OP_TYP_AUTO)
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.XNR.stAuto.stParaAPI[i].bDbgEn;
                u16Strength = handle->IQAPI20.XNR.stAuto.stParaAPI[i].u16Strength;
                memcpy(u8MotionEnhance, handle->IQAPI20.XNR.stAuto.stParaAPI[i].u8MotionEnhance, sizeof(u8MotionEnhance));
                u16MaskGenTh = handle->IQAPI20.XNR.stAuto.stParaAPI[i].u16MaskGenTh;
                memcpy(u16MeanFilterTh, handle->IQAPI20.XNR.stAuto.stParaAPI[i].u16MeanFilterTh, sizeof(u16MeanFilterTh));
                memcpy(u16MedianFilterTh, handle->IQAPI20.XNR.stAuto.stParaAPI[i].u16MedianFilterTh, sizeof(u16MedianFilterTh));
                u16BlendTh = handle->IQAPI20.XNR.stAuto.stParaAPI[i].u16BlendTh;
                u8BlendGap = handle->IQAPI20.XNR.stAuto.stParaAPI[i].u8BlendGap;
            }
            else
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.XNR.stManual.stParaAPI.bDbgEn;
                u16Strength = handle->IQAPI20.XNR.stManual.stParaAPI.u16Strength;
                memcpy(u8MotionEnhance, handle->IQAPI20.XNR.stManual.stParaAPI.u8MotionEnhance, sizeof(u8MotionEnhance));
                u16MaskGenTh = handle->IQAPI20.XNR.stManual.stParaAPI.u16MaskGenTh;
                memcpy(u16MeanFilterTh, handle->IQAPI20.XNR.stManual.stParaAPI.u16MeanFilterTh, sizeof(u16MeanFilterTh));
                memcpy(u16MedianFilterTh, handle->IQAPI20.XNR.stManual.stParaAPI.u16MedianFilterTh, sizeof(u16MedianFilterTh));
                u16BlendTh = handle->IQAPI20.XNR.stManual.stParaAPI.u16BlendTh;
                u8BlendGap = handle->IQAPI20.XNR.stManual.stParaAPI.u8BlendGap;
            }

            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_EN) = 1;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DW_TH_U) = u16MaskGenTh;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DW_TH_V) = u16MaskGenTh;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DW_TH_BND_U) = u16MaskGenTh;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DW_TH_BND_V) = u16MaskGenTh;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_YTH) = u16MeanFilterTh[0];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_UTH) = u16MeanFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_VTH) = u16MeanFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_YTH) = u16MedianFilterTh[0];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_UTH) = u16MedianFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_VTH) = u16MedianFilterTh[1];
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MODE) = bDbgEn ? 3 : 2;
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DUV_LW) = u16BlendTh;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_DUV_GAP) = u8BlendGap;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_Y_TH_INC) = u8MotionEnhance[0];
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_U_TH_INC) = u8MotionEnhance[1];
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_V_TH_INC) = u8MotionEnhance[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_BLEND) = 256 - u16Strength;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 u8MatchRatio;
    MS_U16 u16UvTh;
    MS_U16 u16StrengthByCEdge[6] = {0};
    MS_S32 i, j;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_MXNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.MXNR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.MXNR.enOpType == SS_OP_TYP_AUTO)
            {
                u8MatchRatio = handle->IQAPI20.MXNR.stAuto.stParaAPI[i].u8MatchRatio;
                u16UvTh = handle->IQAPI20.MXNR.stAuto.stParaAPI[i].u16UvTh;
                for (j = 0; j < 6; j++)
                {
                    u16StrengthByCEdge[j] = handle->IQAPI20.MXNR.stAuto.stParaAPI[i].u16StrengthByCEdge[j];
                }
            }
            else
            {
                u8MatchRatio = handle->IQAPI20.MXNR.stManual.stParaAPI.u8MatchRatio;
                u16UvTh = handle->IQAPI20.MXNR.stManual.stParaAPI.u16UvTh;
                for (j = 0; j < 6; j++)
                {
                    u16StrengthByCEdge[j] = handle->IQAPI20.MXNR.stManual.stParaAPI.u16StrengthByCEdge[j];
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_MATCH_CNT) = 31 - u8MatchRatio;
            IQCFG_U16(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_UTH) = u16UvTh;
            IQCFG_U16(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_VTH) = u16UvTh;
            for (j = 0; j < 6; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_WEI_Y, j) = 511 - u16StrengthByCEdge[j];
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8MdThd;
    MS_U16 u16MdGain;
    MS_U8 u8TfStr;
    MS_U8 u8TfStrEx;
    MS_U8 u8MdThdByY[16];
    MS_U8 u8MdGainByY[16];
    MS_U8 u8M2SLut[16];
    MS_U16 u16TfLut[16];
    MS_U8 u8YSfBlendLut[16];
    MS_U8 u8YSfBlendOffset;
    MS_U8 u8MotHistDelayByDiff[16];
    MS_U16 u16DeDotDiffOffset;
    MS_U8 u8DeDotDiffShift;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_3D_EX] == 1 || handle->IQAPI20.NR3D_EX.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_NR_3D_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_3D] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR_FIR) = 0;
        }
        handle->doIP1st[ENU_NR3D] = 0;
    }
    else if (handle->IQAPI20.NR3D.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.NR3D.enOpType == SS_OP_TYP_AUTO)
            {
                u8MdThd = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdThd;
                u16MdGain = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16MdGain;
                u8TfStr = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8TfStr;
                u8TfStrEx = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8TfStrEx;
                memcpy(u8MdThdByY, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdThdByY, sizeof(u8MdThdByY));
                memcpy(u8MdGainByY, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdGainByY, sizeof(u8MdGainByY));
                memcpy(u8M2SLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8M2SLut, sizeof(u8M2SLut));
                memcpy(u16TfLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16TfLut, sizeof(u16TfLut));
                memcpy(u8YSfBlendLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8YSfBlendLut, sizeof(u8YSfBlendLut));
                u8YSfBlendOffset = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8YSfBlendOffset;
                memcpy(u8MotHistDelayByDiff, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MotHistDelayByDiff, sizeof(u8MotHistDelayByDiff));
                u16DeDotDiffOffset = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16DeDotDiffOffset;
                u8DeDotDiffShift = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8DeDotDiffShift;
            }
            else
            {
                u8MdThd = handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThd;
                u16MdGain = handle->IQAPI20.NR3D.stManual.stParaAPI.u16MdGain;
                u8TfStr = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStr;
                u8TfStrEx = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStrEx;
                memcpy(u8MdThdByY, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThdByY, sizeof(u8MdThdByY));
                memcpy(u8MdGainByY, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdGainByY, sizeof(u8MdGainByY));
                memcpy(u8M2SLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u8M2SLut, sizeof(u8M2SLut));
                memcpy(u16TfLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u16TfLut, sizeof(u16TfLut));
                memcpy(u8YSfBlendLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u8YSfBlendLut, sizeof(u8YSfBlendLut));
                u8YSfBlendOffset = handle->IQAPI20.NR3D.stManual.stParaAPI.u8YSfBlendOffset;
                memcpy(u8MotHistDelayByDiff, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MotHistDelayByDiff, sizeof(u8MotHistDelayByDiff));
                u16DeDotDiffOffset = handle->IQAPI20.NR3D.stManual.stParaAPI.u16DeDotDiffOffset;
                u8DeDotDiffShift = handle->IQAPI20.NR3D.stManual.stParaAPI.u8DeDotDiffShift;
            }

            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_EN) = 1;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1) = u8MdThd;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2) = u16MdGain;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR) = u8TfStr;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR_FIR) = u8TfStrEx;
            memcpy(handle->ne0.cal_motion_th[i], u8MdThdByY, sizeof(handle->ne0.cal_motion_th[i]));
            memcpy(handle->ne0.cal_motion_gain[i], u8MdGainByY, sizeof(handle->ne0.cal_motion_gain[i]));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HISTW_LUT_M2S), u8M2SLut, sizeof(u8M2SLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_LUT), u16TfLut, sizeof(u16TfLut));
            for (j = 0; j < 16; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_IIR_BLENDING_W + j) = IQ_MAX(16 - u8YSfBlendLut[j], 0);
                IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_IIR_BLENDING_WB_W + j) = IQ_MIN(IQ_MAX(u8YSfBlendOffset + 16 - u8YSfBlendLut[j], 0), 16);
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HIST_UPDATE_PERIOD), u8MotHistDelayByDiff, sizeof(u8MotHistDelayByDiff));
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_DIFF_BLUR_DF_OFST) = u16DeDotDiffOffset;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_DIFF_BLUR_DF_SFT) = u8DeDotDiffShift;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_NR3D_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_3D] == 1 || handle->IQAPI20.NR3D.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_NR_3D, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_3D] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_STR_FIR) = 0;
        }
    }
    else if (handle->IQAPI20.NR3D_EX.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_DBG_EN) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SAD_H_SEL) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8WinSizeSel;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HIST_MOT_MAP_SW) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8MotHistMapSel;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_ALPHA_REFINE_ENABLE) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.bAREn;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_AR_LUMA_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARLumaTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARLumaTh));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_AR_MOT_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARMotTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARMotTh));
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_PR_EN) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.bPREn;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_PR_PFC_DIFF_TH) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u16PRDiffTh;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_PR_RATIO_CONF), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRRatioConf, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRRatioConf));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_PR_CONTRAST_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRContrastTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRContrastTh));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_PR_MOT_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRMotTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8PRMotTh));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_NR3D_P1(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_CCM(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 i, j;
    MS_U16 UCM[9] = {0x400, 0, 0, 0, 0x400, 0, 0, 0, 0x400};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_CCM] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_CCM[i], IQ_CCM_EN) = 0;
        }
    }
    else
    {
        if (handle->IQAPI20.CCM.bEnable == SS_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                if (handle->IQAPI20.CCM.enOpType == SS_OP_TYP_AUTO)
                {
                    for (j = 0; j < 9; j++)
                    {
                        if (handle->IQAPI20.CCM.stAuto.bISOActEn == SS_TRUE && handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG)
                        {
                            IQCFG_U16A(handle->iq_api20.IQ_CCM[i], IQ_CCM_COEFF, j) = UCM[j];
                        }
                        else
                        {
                            IQCFG_U16A(handle->iq_api20.IQ_CCM[i], IQ_CCM_COEFF, j) = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCM[j + j / 3];
                        }
                    }
                    IQCFG_U16A(handle->iq_api20.IQ_CCM[i], IQ_CCM_CCT_THR, i) = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCTthr;
                    handle->iq_api20.IQ_CCM_CCMSat[i] = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u8CCMSat;
                }
                else
                {
                    for (j = 0; j < 9; j++)
                    {
                        IQCFG_U16A(handle->iq_api20.IQ_CCM[i], IQ_CCM_COEFF, j) = handle->IQAPI20.CCM.stManual.u16CCM[j + j / 3];
                    }
                    handle->iq_api20.IQ_CCM_CCMSat[i] = handle->IQAPI20.CCM.stManual.u8CCMSat;
                }
                IQCFG_U8(handle->iq_api20.IQ_CCM[i], IQ_CCM_EN) = 1;
                IQCFG_U16(handle->iq_api20.IQ_CCM[i], IQ_CCM_SAT_GAIN) = 0x100;
            }
        }

        {
            MS_U16 u16CCM_Coef;
            MS_S16 s16CCM_Sum = 0;

            for (i = 0; i < ISO_INDMAX; i++)
            {
                for (j = 0; j < 12; j++)
                {
                    if (j % 4 == 3)
                    {
                        handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCM[j] = s16CCM_Sum;
                        s16CCM_Sum = 0;
                    }
                    else
                    {
                        u16CCM_Coef = handle->IQAPI20.CCM.stAuto.stParaAPI[i].u16CCM[j];
                        if (u16CCM_Coef > 0xFFF)
                        {
                            s16CCM_Sum += (MS_S16)u16CCM_Coef - 0x2000;
                        }
                        else
                        {
                            s16CCM_Sum += (MS_S16)u16CCM_Coef;
                        }
                    }
                }
            }
            for (j = 0; j < 12; j++)
            {
                if (j % 4 == 3)
                {
                    handle->IQAPI20.CCM.stManual.u16CCM[j] = s16CCM_Sum;
                    s16CCM_Sum = 0;
                }
                else
                {
                    u16CCM_Coef = handle->IQAPI20.CCM.stManual.u16CCM[j];
                    if (u16CCM_Coef > 0xFFF)
                    {
                        s16CCM_Sum += (MS_S16)u16CCM_Coef - 0x2000;
                    }
                    else
                    {
                        s16CCM_Sum += (MS_S16)u16CCM_Coef;
                    }
                }
            }
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_CTG(iq_handle_t *handle, MS_U8 isoind)
{
    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_CTG] == 1)
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = 0;
    }
    else if (handle->IQAPI20.CTG.bEnable == SS_TRUE)
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = 1;
    }
    else
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = 0;
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_YCUVM10(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 TempSat;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SAT] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SAT.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SAT.enOpType == SS_OP_TYP_AUTO)
            {
                TempSat = handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatAllStr;
            }
            else
            {
                TempSat = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatAllStr;
            }
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M) = TempSat;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 1) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 2) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 3) = TempSat;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_ADJUV(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 SatCoring_LUT[6] = {0};
    u16 CheckY = 0;
    u16 CheckS = 0;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    IQCFG_U8(handle->iq_api20.IQ_ADJUV[0], IQ_ADJUV_YUV_EN) = 0;

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SAT] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_S_OPT) = 0;
        }
    }
    else if (handle->IQAPI20.SAT.bEnable == SS_TRUE)
    {
        for (j = 0; j < 5; j++)
        {
            CheckY += _exp(2, handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv[j]);
            CheckS += _exp(2, handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv[j]);
            if ((j == 3 && (CheckY > 255 || CheckS > 255)) || (j == 4 && (CheckY < 256 || CheckS < 256)))
            {
                CamOsPrintf("[%s] ERR_SAT_X_FAIL\n", __func__);
                return 0x100;
            }
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            CheckY = 0;
            CheckS = 0;
            for (j = 0; j < 5; j++)
            {
                CheckY += _exp(2, handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv[j]);
                CheckS += _exp(2, handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv[j]);
                if ((j == 3 && (CheckY > 255 || CheckS > 255)) || (j == 4 && (CheckY < 256 || CheckS < 256)))
                {
                    CamOsPrintf("[%s] ERR_SAT_X_FAIL\n", __func__);
                    return 0x100;
                }
            }
        }

        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SAT.enOpType == SS_OP_TYP_AUTO)
            {
                for (j = 0; j < 6; j++)
                {
                    SatCoring_LUT[j] = handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatCoring;
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_SFT_X), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_Y_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_Y_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_UV_SHT_X), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_UV_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_UV_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv));
            }
            else
            {
                for (j = 0; j < 6; j++)
                {
                    SatCoring_LUT[j] = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatCoring;
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_SFT_X), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_Y_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_Y_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_UV_SHT_X), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_UV_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_UV_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv));
            }
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_S_OPT) = 1;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_CORING_UV_BY_UV), SatCoring_LUT, sizeof(SatCoring_LUT));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_OBC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U16 OBofst_r, OBofst_gr, OBofst_gb, OBofst_b;
    MS_U16 OBgain_r, OBgain_gr, OBgain_gb, OBgain_b;
    MS_U16 OBgain_Deno_r, OBgain_Deno_gr, OBgain_Deno_gb, OBgain_Deno_b;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_OBC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_OBC[i], IQ_OBC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.OBC.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.OBC.enOpType == SS_OP_TYP_AUTO)
            {
                OBofst_r = handle->IQAPI20.OBC.stAuto.stParaAPI[i].u16ValR;
                OBofst_gr = handle->IQAPI20.OBC.stAuto.stParaAPI[i].u16ValGr;
                OBofst_gb = handle->IQAPI20.OBC.stAuto.stParaAPI[i].u16ValGb;
                OBofst_b = handle->IQAPI20.OBC.stAuto.stParaAPI[i].u16ValB;
            }
            else
            {
                OBofst_r = handle->IQAPI20.OBC.stManual.stParaAPI.u16ValR;
                OBofst_gr = handle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr;
                OBofst_gb = handle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb;
                OBofst_b = handle->IQAPI20.OBC.stManual.stParaAPI.u16ValB;
            }

            OBgain_Deno_r = 0xFFFF - OBofst_r;
            OBgain_Deno_gr = 0xFFFF - OBofst_gr;
            OBgain_Deno_gb = 0xFFFF - OBofst_gb;
            OBgain_Deno_b = 0xFFFF - OBofst_b;
            if (OBgain_Deno_r == 0)
            {
                OBgain_Deno_r = 1;
            }
            if (OBgain_Deno_gr == 0)
            {
                OBgain_Deno_gr = 1;
            }
            if (OBgain_Deno_gb == 0)
            {
                OBgain_Deno_gb = 1;
            }
            if (OBgain_Deno_b == 0)
            {
                OBgain_Deno_b = 1;
            }
            OBgain_r = (0xFFFF * 1024 + OBgain_Deno_r - 1) / OBgain_Deno_r;
            OBgain_gr = (0xFFFF * 1024 + OBgain_Deno_gr - 1) / OBgain_Deno_gr;
            OBgain_gb = (0xFFFF * 1024 + OBgain_Deno_gb - 1) / OBgain_Deno_gb;
            OBgain_b = (0xFFFF * 1024 + OBgain_Deno_b - 1) / OBgain_Deno_b;

            IQCFG_U8(handle->iq_api20.IQ_OBC[i], IQ_OBC_EN) = 1;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_R_OFST) = OBofst_r;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_GR_OFST) = OBofst_gr;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_GB_OFST) = OBofst_gb;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_B_OFST) = OBofst_b;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_R_GAIN) = OBgain_r;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_GR_GAIN) = OBgain_gr;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_GB_GAIN) = OBgain_gb;
            IQCFG_U16(handle->iq_api20.IQ_OBC[i], IQ_OBC_B_GAIN) = OBgain_b;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_OBC_P1(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U16 OBofst_r, OBofst_gr, OBofst_gb, OBofst_b;
    MS_U16 OBgain_r, OBgain_gr, OBgain_gb, OBgain_b;
    MS_U16 OBgain_Deno_r, OBgain_Deno_gr, OBgain_Deno_gb, OBgain_Deno_b;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_OBC_P1] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_EN) = 0;
        }
    }
    else if (handle->IQAPI20.OBC_P1.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.OBC_P1.enOpType == SS_OP_TYP_AUTO)
            {
                OBofst_r = handle->IQAPI20.OBC_P1.stAuto.stParaAPI[i].u16ValR;
                OBofst_gr = handle->IQAPI20.OBC_P1.stAuto.stParaAPI[i].u16ValGr;
                OBofst_gb = handle->IQAPI20.OBC_P1.stAuto.stParaAPI[i].u16ValGb;
                OBofst_b = handle->IQAPI20.OBC_P1.stAuto.stParaAPI[i].u16ValB;
            }
            else
            {
                OBofst_r = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValR;
                OBofst_gr = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValGr;
                OBofst_gb = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValGb;
                OBofst_b = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValB;
            }

            OBgain_Deno_r = 0xFFFF - OBofst_r;
            OBgain_Deno_gr = 0xFFFF - OBofst_gr;
            OBgain_Deno_gb = 0xFFFF - OBofst_gb;
            OBgain_Deno_b = 0xFFFF - OBofst_b;
            if (OBgain_Deno_r == 0)
            {
                OBgain_Deno_r = 1;
            }
            if (OBgain_Deno_gr == 0)
            {
                OBgain_Deno_gr = 1;
            }
            if (OBgain_Deno_gb == 0)
            {
                OBgain_Deno_gb = 1;
            }
            if (OBgain_Deno_b == 0)
            {
                OBgain_Deno_b = 1;
            }
            OBgain_r = (0xFFFF * 1024 + OBgain_Deno_r - 1) / OBgain_Deno_r;
            OBgain_gr = (0xFFFF * 1024 + OBgain_Deno_gr - 1) / OBgain_Deno_gr;
            OBgain_gb = (0xFFFF * 1024 + OBgain_Deno_gb - 1) / OBgain_Deno_gb;
            OBgain_b = (0xFFFF * 1024 + OBgain_Deno_b - 1) / OBgain_Deno_b;

            IQCFG_U8(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_EN) = 1;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_R_OFST) = OBofst_r;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_GR_OFST) = OBofst_gr;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_GB_OFST) = OBofst_gb;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_B_OFST) = OBofst_b;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_R_GAIN) = OBgain_r;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_GR_GAIN) = OBgain_gr;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_GB_GAIN) = OBgain_gb;
            IQCFG_U16(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_B_GAIN) = OBgain_b;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_GE(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8Strength;
    MS_U8 u8StrengthByY[15];
    MS_U8 u8Threshold;
    MS_U16 u16Offset;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_CR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_EN) = 0;
        }
    }
    else if (handle->IQAPI20.CR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.CR.enOpType == SS_OP_TYP_AUTO)
            {
                u8Strength = handle->IQAPI20.CR.stAuto.stParaAPI[i].u8Strength;
                memcpy(u8StrengthByY, handle->IQAPI20.CR.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                u8Threshold = handle->IQAPI20.CR.stAuto.stParaAPI[i].u8Threshold;
                u16Offset = handle->IQAPI20.CR.stAuto.stParaAPI[i].u16Offset;
            }
            else
            {
                u8Strength = handle->IQAPI20.CR.stManual.stParaAPI.u8Strength;
                memcpy(u8StrengthByY, handle->IQAPI20.CR.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
                u8Threshold = handle->IQAPI20.CR.stManual.stParaAPI.u8Threshold;
                u16Offset = handle->IQAPI20.CR.stManual.stParaAPI.u16Offset;
            }

            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_SFT) = 31 - u8Strength;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_Y_LUT), u8StrengthByY, sizeof(u8StrengthByY));
            IQCFG_U16(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_TH) = u8Threshold;
            IQCFG_U16(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_TH_OFFSET) = u16Offset;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_SpikeNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8BlendRatio;
    MS_U8 u8StrengthCenterNeighbor;
    MS_U8 u8StrengthMeanStd;
    MS_U8 u8StrengthCornerCross;
    MS_U8 u8DiffGainMeanStd;
    MS_U8 u8DiffGainCenterNeighbor;
    MS_U8 u8DiffThdCornerCross;
    MS_U16 u16BlendLut[5];
    MS_U8 u8StrengthByY[15];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_DeSpike] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.NRDeSpike.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.NRDeSpike.enOpType == SS_OP_TYP_AUTO)
            {
                u8BlendRatio = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8BlendRatio;
                u8StrengthCenterNeighbor = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8StrengthCenterNeighbor;
                u8StrengthMeanStd = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8StrengthMeanStd;
                u8StrengthCornerCross = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8StrengthCornerCross;
                u8DiffGainMeanStd = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8DiffGainMeanStd;
                u8DiffGainCenterNeighbor = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8DiffGainCenterNeighbor;
                u8DiffThdCornerCross = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8DiffThdCornerCross;
                memcpy(u16BlendLut, handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u16BlendLut, sizeof(u16BlendLut));
                memcpy(u8StrengthByY, handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
            }
            else
            {
                u8BlendRatio = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8BlendRatio;
                u8StrengthCenterNeighbor = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthCenterNeighbor;
                u8StrengthMeanStd = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthMeanStd;
                u8StrengthCornerCross = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthCornerCross;
                u8DiffGainMeanStd = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffGainMeanStd;
                u8DiffGainCenterNeighbor = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffGainCenterNeighbor;
                u8DiffThdCornerCross = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffThdCornerCross;
                memcpy(u16BlendLut, handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u16BlendLut, sizeof(u16BlendLut));
                memcpy(u8StrengthByY, handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
            }

            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_NR_COEF) = u8BlendRatio;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_D_11_21_STEP) = u8StrengthCenterNeighbor;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_YP_22_STEP) = u8StrengthMeanStd;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_D_31_STEP) = u8StrengthCornerCross;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_1) = u8DiffGainMeanStd;
            IQCFG_U16(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_2) = u8DiffGainCenterNeighbor;
            IQCFG_U16(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_3) = u8DiffGainCenterNeighbor;
            IQCFG_U16(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD) = u8DiffThdCornerCross;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_BLEND_OUT), u16BlendLut, sizeof(u16BlendLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_Y_LUT), u8StrengthByY, sizeof(u8StrengthByY));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8SharpnessUD[3];
    MS_U8 u8SharpnessD[3];
    MS_U8 u8PreCorUD[3];
    MS_U8 u8PreCorD[3];
    MS_U16 u16MidRatioUDByMot[16];
    MS_U16 u16HighRatioUDByMot[16];
    MS_U16 u16MidRatioDByMot[16];
    MS_U16 u16HighRatioDByMot[16];
    MS_U16 u16HighRatioUDByState[3];
    MS_U16 u16HighRatioDByState[3];
    MS_U8 u8DetailGainUDByMot[16];
    MS_U16 u16DirRatioByState[9];
    MS_U8 u8StdAdjByMot[16];
    MS_U8 u8StdAdjByY[9];
    MS_U8 u8GainByStd[7];
    MS_U8 u8CorByY[9];
    MS_U8 u8CorByMot[16];
    MS_U8 u8OverShootGain;
    MS_U8 u8UnderShootGain;
    MS_U8 u8SclByY[9];
    MS_U16 u16EdgeKillLut[7];
    MS_U16 u16OverShootLimit;
    MS_U16 u16UnderShootLimit;
    MS_U8 u8GainByMot[16];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SHP_EX] == 1 || handle->IQAPI20.SHP_EX.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_SHP_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_YEE, handle->iq.IQ_YEE, sizeof(handle->iq_api20.IQ_YEE));
        hal_IQ_API20_SET_ALL(handle, API20_DUMMY_EX, 0xFF);
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SHP] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_MERGE_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SHP.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SHP.enOpType == SS_OP_TYP_AUTO)
            {
                memcpy(u8SharpnessUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SharpnessUD, sizeof(u8SharpnessUD));
                memcpy(u8SharpnessD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SharpnessD, sizeof(u8SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorD, sizeof(u8PreCorD));
                memcpy(u16MidRatioUDByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16MidRatioUDByMot, sizeof(u16MidRatioUDByMot));
                memcpy(u16HighRatioUDByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16HighRatioUDByMot, sizeof(u16HighRatioUDByMot));
                memcpy(u16MidRatioDByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16MidRatioDByMot, sizeof(u16MidRatioDByMot));
                memcpy(u16HighRatioDByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16HighRatioDByMot, sizeof(u16HighRatioDByMot));
                memcpy(u16HighRatioUDByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16HighRatioUDByState, sizeof(u16HighRatioUDByState));
                memcpy(u16HighRatioDByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16HighRatioDByState, sizeof(u16HighRatioDByState));
                memcpy(u8DetailGainUDByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DetailGainUDByMot, sizeof(u8DetailGainUDByMot));
                memcpy(u16DirRatioByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DirRatioByState, sizeof(u16DirRatioByState));
                memcpy(u8StdAdjByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StdAdjByMot, sizeof(u8StdAdjByMot));
                memcpy(u8StdAdjByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StdAdjByY, sizeof(u8StdAdjByY));
                memcpy(u8GainByStd, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8CorByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8CorByY, sizeof(u8CorByY));
                memcpy(u8CorByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8CorByMot, sizeof(u8CorByMot));
                u8OverShootGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8OverShootGain;
                u8UnderShootGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8UnderShootGain;
                memcpy(u8SclByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SclByY, sizeof(u8SclByY));
                memcpy(u16EdgeKillLut, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16EdgeKillLut, sizeof(u16EdgeKillLut));
                u16OverShootLimit = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16OverShootLimit;
                u16UnderShootLimit = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UnderShootLimit;
                memcpy(u8GainByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8GainByMot, sizeof(u8GainByMot));
            }
            else
            {
                memcpy(u8SharpnessUD, handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessUD, sizeof(u8SharpnessUD));
                memcpy(u8SharpnessD, handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessD, sizeof(u8SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorD, sizeof(u8PreCorD));
                memcpy(u16MidRatioUDByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16MidRatioUDByMot, sizeof(u16MidRatioUDByMot));
                memcpy(u16HighRatioUDByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16HighRatioUDByMot, sizeof(u16HighRatioUDByMot));
                memcpy(u16MidRatioDByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16MidRatioDByMot, sizeof(u16MidRatioDByMot));
                memcpy(u16HighRatioDByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16HighRatioDByMot, sizeof(u16HighRatioDByMot));
                memcpy(u16HighRatioUDByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16HighRatioUDByState, sizeof(u16HighRatioUDByState));
                memcpy(u16HighRatioDByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16HighRatioDByState, sizeof(u16HighRatioDByState));
                memcpy(u8DetailGainUDByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8DetailGainUDByMot, sizeof(u8DetailGainUDByMot));
                memcpy(u16DirRatioByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16DirRatioByState, sizeof(u16DirRatioByState));
                memcpy(u8StdAdjByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8StdAdjByMot, sizeof(u8StdAdjByMot));
                memcpy(u8StdAdjByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8StdAdjByY, sizeof(u8StdAdjByY));
                memcpy(u8GainByStd, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8CorByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8CorByY, sizeof(u8CorByY));
                memcpy(u8CorByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8CorByMot, sizeof(u8CorByMot));
                u8OverShootGain = handle->IQAPI20.SHP.stManual.stParaAPI.u8OverShootGain;
                u8UnderShootGain = handle->IQAPI20.SHP.stManual.stParaAPI.u8UnderShootGain;
                memcpy(u8SclByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8SclByY, sizeof(u8SclByY));
                memcpy(u16EdgeKillLut, handle->IQAPI20.SHP.stManual.stParaAPI.u16EdgeKillLut, sizeof(u16EdgeKillLut));
                u16OverShootLimit = handle->IQAPI20.SHP.stManual.stParaAPI.u16OverShootLimit;
                u16UnderShootLimit = handle->IQAPI20.SHP.stManual.stParaAPI.u16UnderShootLimit;
                memcpy(u8GainByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByMot, sizeof(u8GainByMot));
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_MERGE_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ALL_GAIN_H) = u8SharpnessUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ALL_GAIN_M) = u8SharpnessUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ALL_GAIN_ML) = u8SharpnessUD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DIR_GAIN_H) = u8SharpnessD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DIR_GAIN_M) = u8SharpnessD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DIR_GAIN_ML) = u8SharpnessD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_ALL_H) = u8PreCorUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_ALL_M) = u8PreCorUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_ALL_ML) = u8PreCorUD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_DIR_H) = u8PreCorD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_DIR_M) = u8PreCorD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_DIR_ML) = u8PreCorD[2];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_MID_ALL_MOT), u16MidRatioUDByMot, sizeof(u16MidRatioUDByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_ALL_MOT), u16HighRatioUDByMot, sizeof(u16HighRatioUDByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_MID_DIR_MOT), u16MidRatioDByMot, sizeof(u16MidRatioDByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_DIR_MOT), u16HighRatioDByMot, sizeof(u16HighRatioDByMot));
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_ALL, 0) = u16HighRatioUDByState[1];
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_ALL, 1) = u16HighRatioUDByState[0];
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_ALL, 2) = u16HighRatioUDByState[2];
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_DIR, 0) = u16HighRatioDByState[1];
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_DIR, 1) = u16HighRatioDByState[0];
            IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_HIGH_DIR, 2) = u16HighRatioDByState[2];
            for (j = 0; j < 16; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_MOT_GAIN, j) = u8DetailGainUDByMot[j];
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_LABELE_WEISTR), u16DirRatioByState, sizeof(u16DirRatioByState));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_MOT_GAIN_STDV), u8StdAdjByMot, sizeof(u8StdAdjByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDVY), u8StdAdjByY, sizeof(u8StdAdjByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN), u8GainByStd, sizeof(u8GainByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_P), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_N), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_MOT_GAIN), u8CorByMot, sizeof(u8CorByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_P + j) = IQ_MIN((u8SclByY[j] * u8OverShootGain) >> 6, 255);
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_N + j) = IQ_MIN((u8SclByY[j] * u8UnderShootGain) >> 6, 255);
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P), u16EdgeKillLut, sizeof(u16EdgeKillLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_N), u16EdgeKillLut, sizeof(u16EdgeKillLut));
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_OVERSHOOT_TH) = u16OverShootLimit;
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_UNDERSHOOT_TH) = u16UnderShootLimit;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), u8GainByMot, sizeof(u8GainByMot));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_CAM_BOOL bDbgEn;
    MS_U8 u8SmoNRFilterSel;
    MS_U16 u16SmoDiffThByY[8];
    MS_U8 u8SmoBlendByStd[7];
    MS_U8 u8SmoBlendByMot[16];
    MS_U8 u8SblLut[6];
    MS_U8 u8EdgeLabelSel;
    MS_U8 u8GainByStdSft[6];
    MS_U8 u8EdgeKillLutSft[6];
    MS_U8 u8StrengthByHue[24];
    MS_U8 u8StrengthBySat[2];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SHP] == 1 || handle->IQAPI20.SHP.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_SHP, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_YEE, handle->iq.IQ_YEE, sizeof(handle->iq_api20.IQ_YEE));
        hal_IQ_API20_SET_ALL(handle, API20_DUMMY_EX, 0xFF);
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SHP] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_MERGE_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SHP_EX.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SHP_EX.enOpType == SS_OP_TYP_AUTO)
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].bDbgEn;
                u8SmoNRFilterSel = handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8SmoNRFilterSel;
                memcpy(u16SmoDiffThByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16SmoDiffThByY, sizeof(u16SmoDiffThByY));
                memcpy(u8SmoBlendByStd, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByStd, sizeof(u8SmoBlendByStd));
                memcpy(u8SmoBlendByMot, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByMot, sizeof(u8SmoBlendByMot));
                memcpy(u8SblLut, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8SblLut, sizeof(u8SblLut));
                u8EdgeLabelSel = handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8EdgeLabelSel;
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8EdgeKillLutSft, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8EdgeKillLutSft, sizeof(u8EdgeKillLutSft));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat, sizeof(u8StrengthBySat));
            }
            else
            {
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP_EX.stManual.stParaAPI.bDbgEn;
                u8SmoNRFilterSel = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SmoNRFilterSel;
                memcpy(u16SmoDiffThByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16SmoDiffThByY, sizeof(u16SmoDiffThByY));
                memcpy(u8SmoBlendByStd, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SmoBlendByStd, sizeof(u8SmoBlendByStd));
                memcpy(u8SmoBlendByMot, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SmoBlendByMot, sizeof(u8SmoBlendByMot));
                memcpy(u8SblLut, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SblLut, sizeof(u8SblLut));
                u8EdgeLabelSel = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8EdgeLabelSel;
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8EdgeKillLutSft, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8EdgeKillLutSft, sizeof(u8EdgeKillLutSft));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthBySat, sizeof(u8StrengthBySat));
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_MERGE_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_DBG_EN) = bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DNRSEL) = u8SmoNRFilterSel;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_NNRSEL) = u8SmoNRFilterSel;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_MOTIONNRSEL) = u8SmoNRFilterSel;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SMOT), u16SmoDiffThByY, sizeof(u16SmoDiffThByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DN_RATIO), u8SmoBlendByStd, sizeof(u8SmoBlendByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_NN_RATIO), u8SmoBlendByStd, sizeof(u8SmoBlendByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_MOT_NR_STR), u8SmoBlendByMot, sizeof(u8SmoBlendByMot));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_LABEL_SEL) = u8EdgeLabelSel;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SBL_LUT_Y), u8SblLut, sizeof(u8SblLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_SFT_X), u8GainByStdSft, sizeof(u8GainByStdSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_SFT_X), u8EdgeKillLutSft, sizeof(u8EdgeKillLutSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_ADJBYHUE), u8StrengthByHue, sizeof(u8StrengthByHue));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_SAT_TH), u8StrengthBySat, sizeof(u8StrengthBySat));
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_YUVGMA] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
            for (j = 0; j < 256; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y, j) = (j * 1024) >> 8;
            }
            for (j = 0; j < 128; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U, j) = (MS_U16)((j * 512) >> 7);
                IQCFG_U16A(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V, j) = (MS_U16)((j * 512) >> 7);
            }
        }
    }
    else if (handle->IQAPI20.YUVGMA.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.YUVGMA.enOpType == SS_OP_TYP_AUTO)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutY, sizeof(handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutY));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U), handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutU, sizeof(handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutU));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V), handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutV, sizeof(handle->IQAPI20.YUVGMA.stAuto.stParaAPI[i].u16LutV));
            }
        }
        else
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutY, sizeof(handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutY));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U), handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutU, sizeof(handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutU));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V), handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutV, sizeof(handle->IQAPI20.YUVGMA.stManual.stParaAPI.u16LutV));
            }
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), IQCFG_PTR(handle->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), 512);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U), IQCFG_PTR(handle->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U), 256);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V), IQCFG_PTR(handle->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V), 256);
        }
    }

    if (isoind != 0xFF)
    {
        hal_IQ_API20_SET_ALL(handle, API20_DEFOG, 0xFF);
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8Strength;
    MS_U8 u8KernelStr;
    MS_U8 u8KernelStrByDiff[32];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_NLM] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.NRNlm.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.NRNlm.enOpType == SS_OP_TYP_AUTO)
            {
                u8Strength = handle->IQAPI20.NRNlm.stAuto.stParaAPI[i].u8Strength;
                u8KernelStr = handle->IQAPI20.NRNlm.stAuto.stParaAPI[i].u8KernelStr;
                memcpy(u8KernelStrByDiff, handle->IQAPI20.NRNlm.stAuto.stParaAPI[i].u8KernelStrByDiff, sizeof(u8KernelStrByDiff));
            }
            else
            {
                u8Strength = handle->IQAPI20.NRNlm.stManual.stParaAPI.u8Strength;
                u8KernelStr = handle->IQAPI20.NRNlm.stManual.stParaAPI.u8KernelStr;
                memcpy(u8KernelStrByDiff, handle->IQAPI20.NRNlm.stManual.stParaAPI.u8KernelStrByDiff, sizeof(u8KernelStrByDiff));
            }

            IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_FILTER_STR) = u8Strength;
            IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_X) = u8KernelStr;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_Y), u8KernelStrByDiff, sizeof(u8KernelStrByDiff));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8DbgMode;
    MS_U16 u16EdgeTh[16];
    MS_U8 u8SmoDeltaSft;
    MS_U16 u16SmoDeltaTh[16];
    MS_U8 u8SmoDeltaLut[16];
    MS_U8 u8SmoByMot[16];
    MS_U16 u16Strength[2];
    MS_U8 u8StrengthByHue[24];
    MS_U8 u8StrengthBySat[2];
    MS_U8 u8StrengthByMot[16];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_GNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR, 0) = 0;
            IQCFG_U16A(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR, 1) = 0;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_MOT_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_HUE_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_ROI_EN) = 0;
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_MOT_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_HUE_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_ROI_EN) = 1;
        }

        if (handle->IQAPI20.GNR.bEnable == SS_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                if (handle->IQAPI20.GNR.enOpType == SS_OP_TYP_AUTO)
                {
                    u8DbgMode = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8DbgMode;
                    memcpy(u16EdgeTh, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16EdgeTh, sizeof(u16EdgeTh));
                    u8SmoDeltaSft = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SmoDeltaSft;
                    memcpy(u16SmoDeltaTh, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16SmoDeltaTh, sizeof(u16SmoDeltaTh));
                    memcpy(u8SmoDeltaLut, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SmoDeltaLut, sizeof(u8SmoDeltaLut));
                    memcpy(u8SmoByMot, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SmoByMot, sizeof(u8SmoByMot));
                    memcpy(u16Strength, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16Strength, sizeof(u16Strength));
                    memcpy(u8StrengthByHue, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByHue, sizeof(u8StrengthByHue));
                    memcpy(u8StrengthBySat, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthBySat, sizeof(u8StrengthBySat));
                    memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByMot, sizeof(u8StrengthByMot));
                }
                else
                {
                    u8DbgMode = handle->IQAPI20.GNR.stManual.stParaAPI.u8DbgMode;
                    memcpy(u16EdgeTh, handle->IQAPI20.GNR.stManual.stParaAPI.u16EdgeTh, sizeof(u16EdgeTh));
                    u8SmoDeltaSft = handle->IQAPI20.GNR.stManual.stParaAPI.u8SmoDeltaSft;
                    memcpy(u16SmoDeltaTh, handle->IQAPI20.GNR.stManual.stParaAPI.u16SmoDeltaTh, sizeof(u16SmoDeltaTh));
                    memcpy(u8SmoDeltaLut, handle->IQAPI20.GNR.stManual.stParaAPI.u8SmoDeltaLut, sizeof(u8SmoDeltaLut));
                    memcpy(u8SmoByMot, handle->IQAPI20.GNR.stManual.stParaAPI.u8SmoByMot, sizeof(u8SmoByMot));
                    memcpy(u16Strength, handle->IQAPI20.GNR.stManual.stParaAPI.u16Strength, sizeof(u16Strength));
                    memcpy(u8StrengthByHue, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByHue, sizeof(u8StrengthByHue));
                    memcpy(u8StrengthBySat, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthBySat, sizeof(u8StrengthBySat));
                    memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByMot, sizeof(u8StrengthByMot));
                }

                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EN) = 1;
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGE_DBG_EN) = u8DbgMode;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT), u16EdgeTh, sizeof(u16EdgeTh));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOX) = u8SmoDeltaSft;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOT), u16SmoDeltaTh, sizeof(u16SmoDeltaTh));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOW), u8SmoDeltaLut, sizeof(u8SmoDeltaLut));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_BY_MOT_LUT), u8SmoByMot, sizeof(u8SmoByMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR), u16Strength, sizeof(u16Strength));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_HUE_LUT), u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH), u8StrengthBySat, sizeof(u8StrengthBySat));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_MOT_LUT), u8StrengthByMot, sizeof(u8StrengthByMot));
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U32 tempRatio;
    MS_U16 DPC_TH;
    MS_U16 DPC_Hot_Str;
    MS_U16 DPC_Dark_Str;
    MS_U8 DPC_Hot_En;
    MS_U8 DPC_Dark_En;
    MS_U8 bBlendEn;
    MS_U16 u16DiffLut[6];
    MS_U16 u16YLut[6];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC_CLUSTER] == 1 || handle->IQAPI20.DPC_CLUSTER.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_DPC_CLUSTER, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DPC.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DPC.enOpType == SS_OP_TYP_AUTO)
            {
                DPC_Hot_En = handle->IQAPI20.DPC.stAuto.stParaAPI[i].bHotPixEn;
                DPC_Hot_Str = handle->IQAPI20.DPC.stAuto.stParaAPI[i].u16HotPixCompSlpoe;
                DPC_Dark_En = handle->IQAPI20.DPC.stAuto.stParaAPI[i].bDarkPixEn;
                DPC_Dark_Str = handle->IQAPI20.DPC.stAuto.stParaAPI[i].u16DarkPixCompSlpoe;
                DPC_TH = handle->IQAPI20.DPC.stAuto.stParaAPI[i].u16DPCTH;
                bBlendEn = handle->IQAPI20.DPC.stAuto.stParaAPI[i].bBlendEn;
                for (j = 0; j < 6; j++)
                {
                    u16DiffLut[j] = handle->IQAPI20.DPC.stAuto.stParaAPI[i].u16DiffLut[j];
                    u16YLut[j] = handle->IQAPI20.DPC.stAuto.stParaAPI[i].u16YLut[j];
                }
            }
            else
            {
                DPC_Hot_En = handle->IQAPI20.DPC.stManual.stParaAPI.bHotPixEn;
                DPC_Hot_Str = handle->IQAPI20.DPC.stManual.stParaAPI.u16HotPixCompSlpoe;
                DPC_Dark_En = handle->IQAPI20.DPC.stManual.stParaAPI.bDarkPixEn;
                DPC_Dark_Str = handle->IQAPI20.DPC.stManual.stParaAPI.u16DarkPixCompSlpoe;
                DPC_TH = handle->IQAPI20.DPC.stManual.stParaAPI.u16DPCTH;
                bBlendEn = handle->IQAPI20.DPC.stManual.stParaAPI.bBlendEn;
                for (j = 0; j < 6; j++)
                {
                    u16DiffLut[j] = handle->IQAPI20.DPC.stManual.stParaAPI.u16DiffLut[j];
                    u16YLut[j] = handle->IQAPI20.DPC.stManual.stParaAPI.u16YLut[j];
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = DPC_Hot_En;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = DPC_Dark_En;
            tempRatio = IQ_MIN(DPC_Hot_Str << 4, 0xFFF);
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LR) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LGR) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LGB) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LB) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LOFF) = tempRatio;
            tempRatio = IQ_MIN(DPC_Dark_Str << 4, 0xFFF);
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DR) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DGR) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DGB) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DB) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DOFF) = tempRatio;
            tempRatio = IQ_MIN(DPC_TH << 4, 0xFFF);
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_TH_R) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_TH_GR) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_TH_GB) = tempRatio;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_TH_B) = tempRatio;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_BLEND_EN) = bBlendEn ? 1 : 0;
            for (j = 0; j < 5; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_OUT, j) = u16DiffLut[j];
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_OUT, j) = u16YLut[j];
            }
            for (j = 0; j < 6; j++)
            {
                if (j == 0)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = (u16DiffLut[0] << 10) / IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_IN, 0);
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((u16YLut[0] - 1024) << 10) / IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_IN, 0);
                }
                else if (j == 5)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = ((u16DiffLut[5] - u16DiffLut[4]) << 10) / (0xFFF - IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_IN, 4));
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((u16YLut[5] - u16YLut[4]) << 10) / (0xFFF - IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_IN, 4));
                }
                else
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = ((u16DiffLut[j] - u16DiffLut[j - 1]) << 10) / (IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_IN, j) - IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_IN, j - 1));
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((u16YLut[j] - u16YLut[j - 1]) << 10) / (IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_IN, j) - IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_IN, j - 1));
                }
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_CAM_BOOL bEdgeMode;
    MS_U16 u16NeiDeltaTh;
    MS_U8 u8NeiSmooth;
    MS_CAM_BOOL bSortEn;
    MS_CAM_BOOL bSortREn;
    MS_CAM_BOOL bSortGrEn;
    MS_CAM_BOOL bSortGbEn;
    MS_CAM_BOOL bSortBEn;
    MS_CAM_BOOL bSort1x3ModeEn;
    MS_U16 u16SortLumTblL[6];
    MS_U16 u16SortLumTblD[6];
    MS_U16 u16SortLumTblS[6];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC] == 1 || handle->IQAPI20.DPC.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_DPC, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DPC_CLUSTER.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DPC_CLUSTER.enOpType == SS_OP_TYP_AUTO)
            {
                bEdgeMode = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bEdgeMode;
                u16NeiDeltaTh = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].u16NeiDeltaTh;
                u8NeiSmooth = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].u8NeiSmooth;
                bSortEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSortEn;
                bSortREn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[0];
                bSortGrEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[1];
                bSortGbEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[2];
                bSortBEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[3];
                bSort1x3ModeEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].bSort1x3ModeEn;
                for (j = 0; j < 6; j++)
                {
                    u16SortLumTblL[j] = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblL[j];
                    u16SortLumTblD[j] = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblD[j];
                    u16SortLumTblS[j] = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblS[j];
                }
            }
            else
            {
                bEdgeMode = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bEdgeMode;
                u16NeiDeltaTh = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16NeiDeltaTh;
                u8NeiSmooth = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u8NeiSmooth;
                bSortEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortEn;
                bSortREn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0];
                bSortGrEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1];
                bSortGbEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2];
                bSortBEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3];
                bSort1x3ModeEn = (MS_CAM_BOOL)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSort1x3ModeEn;
                for (j = 0; j < 6; j++)
                {
                    u16SortLumTblL[j] = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL[j];
                    u16SortLumTblD[j] = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblD[j];
                    u16SortLumTblS[j] = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblS[j];
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EDGE_MODE) = bEdgeMode;
            IQCFG_U16(handle->iq_api20.IQ_DPC[i], IQ_DPC_NEI_DELTA_TH) = u16NeiDeltaTh;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_NEI_SMOOTH) = u8NeiSmooth;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_EN) = bSortEn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_R_EN) = bSortREn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_GR_EN) = bSortGrEn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_GB_EN) = bSortGbEn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_B_EN) = bSortBEn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_1x3_MODE_EN) = bSort1x3ModeEn;
            for (j = 0; j < 6; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_L, j) = u16SortLumTblL[j];
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_D, j) = u16SortLumTblD[j];
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_S, j) = u16SortLumTblS[j];
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S32 tempHSV_Hue, tempHSV_Sat, tempHSV_Hue_UnitCCM, tempHSV_Sat_UnitCCM;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HSV] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HSV.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.HSV.enOpType == SS_OP_TYP_AUTO)
            {
                for (j = 0; j < 24; j++)
                {
                    tempHSV_Hue = IQ_MINMAX(handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16HueLut[j], -64, 64);
                    tempHSV_Hue_UnitCCM = IQ_MINMAX(handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16HueLut_ForUnitCCM[j], -64, 64);
                    tempHSV_Sat = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16SatLut[j];
                    tempHSV_Sat_UnitCCM = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16SatLut_ForUnitCCM[j];
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE + j) = (tempHSV_Hue < 0) ? ((-tempHSV_Hue) | 0x80) : tempHSV_Hue;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT + j) = IQ_MIN(tempHSV_Sat, 255);
                    IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_HUE + j) = (tempHSV_Hue_UnitCCM < 0) ? ((-tempHSV_Hue_UnitCCM) | 0x80) : tempHSV_Hue_UnitCCM;
                    IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_SAT + j) = IQ_MIN(tempHSV_Sat_UnitCCM, 255);
                }
            }
            else
            {
                for (j = 0; j < 24; j++)
                {
                    tempHSV_Hue = IQ_MINMAX(handle->IQAPI20.HSV.stManual.stParaAPI.s16HueLut[j], -64, 64);
                    tempHSV_Hue_UnitCCM = IQ_MINMAX(handle->IQAPI20.HSV.stManual.stParaAPI.s16HueLut_ForUnitCCM[j], -64, 64);
                    tempHSV_Sat = handle->IQAPI20.HSV.stManual.stParaAPI.u16SatLut[j];
                    tempHSV_Sat_UnitCCM = handle->IQAPI20.HSV.stManual.stParaAPI.u16SatLut_ForUnitCCM[j];
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE + j) = (tempHSV_Hue < 0) ? ((-tempHSV_Hue) | 0x80) : tempHSV_Hue;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT + j) = IQ_MIN(tempHSV_Sat, 255);
                    IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_HUE + j) = (tempHSV_Hue_UnitCCM < 0) ? ((-tempHSV_Hue_UnitCCM) | 0x80) : tempHSV_Hue_UnitCCM;
                    IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_SAT + j) = IQ_MIN(tempHSV_Sat_UnitCCM, 255);
                }
            }
            IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S32 WDRTotalStrength;
    INTP_LUT_IQ WDRStrengthMapping = {3, {0, 128, 255}, {0, 40, 255}};
    INTP_LUT_IQ WDRSlopeMapping = {3, {0, 138, 255}, {0, 40, 255}};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_WDR_LOC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.WDR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDR.enOpType == SS_OP_TYP_AUTO)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BOXNUM) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8BoxNum;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACDC_EN) = ~handle->IQAPI20.WDR.stAuto.stParaAPI[i].bAutoDetailEnhance;
                WDRTotalStrength = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8Strength;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, WDRTotalStrength);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, WDRTotalStrength);
                if (handle->IqInput->nMode == IQ_MODE_HDR)
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8BrightLimit) * 16 + 16, 0xFFF);
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DarkLimit) * 16 + 16, 0xFFF);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACGAIN) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8ManualDetailEnhance;
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8WDRStrByY[j] << 4;
                }
                if (handle->IQAPI20.WDRCurveFull.bEnable[0] == SS_FALSE)
                {
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_S), 31);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_V), 64);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_S), 31);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_V_HDR), 64);
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_OPS_V), handle->IQAPI20.WDR.stAuto.stParaAPI[i].u16StrengthByOpsCnt, sizeof(handle->IQAPI20.WDR.stAuto.stParaAPI[i].u16StrengthByOpsCnt));
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatSrcSel;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_C), handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatLut, sizeof(handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatLut));
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BOXNUM) = handle->IQAPI20.WDR.stManual.stParaAPI.u8BoxNum;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACDC_EN) = ~handle->IQAPI20.WDR.stManual.stParaAPI.bAutoDetailEnhance;
                WDRTotalStrength = handle->IQAPI20.WDR.stManual.stParaAPI.u8Strength;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, WDRTotalStrength);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, WDRTotalStrength);
                if (handle->IqInput->nMode == IQ_MODE_HDR)
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8BrightLimit) * 16 + 16, 0xFFF);
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8DarkLimit) * 16 + 16, 0xFFF);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACGAIN) = handle->IQAPI20.WDR.stManual.stParaAPI.u8ManualDetailEnhance;
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8WDRStrByY[j] << 4;
                }
                if (handle->IQAPI20.WDRCurveFull.bEnable[0] == SS_FALSE)
                {
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_S), 31);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_V), 64);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_S), 31);
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_FB_V_HDR), 64);
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_OPS_V), handle->IQAPI20.WDR.stManual.stParaAPI.u16StrengthByOpsCnt, sizeof(handle->IQAPI20.WDR.stManual.stParaAPI.u16StrengthByOpsCnt));
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC) = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatSrcSel;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_C), handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatLut, sizeof(handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatLut));
            }
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U16 i, j;
    MS_U8 u8GlobalToneSft[31];
    MS_U16 u16GlobalToneLut[32];
    MS_U16 u16Curve1[33];
    MS_U16 u16Curve2[33];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    memcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
    hal_IQ_API20_SET_ALL(handle, API20_WDR_LOC, 0xFF);

    if (handle->IQAPI20.WDRCurveFull.bEnable[0] == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[0] == SS_OP_TYP_AUTO)
            {
                memcpy(u8GlobalToneSft, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft, sizeof(u8GlobalToneSft));
                memcpy(u16GlobalToneLut, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut, sizeof(u16GlobalToneLut));
            }
            else
            {
                memcpy(u8GlobalToneSft, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft, sizeof(u8GlobalToneSft));
                memcpy(u16GlobalToneLut, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut, sizeof(u16GlobalToneLut));
            }
            for (j = 0; j < 32; j++)
            {
                u16GlobalToneLut[j] = IQ_MIN(u16GlobalToneLut[j], 0xFFF);
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), u8GlobalToneSft, sizeof(u8GlobalToneSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S_HDR), u8GlobalToneSft, sizeof(u8GlobalToneSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), u16GlobalToneLut, sizeof(u16GlobalToneLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V_HDR), u16GlobalToneLut, sizeof(u16GlobalToneLut));
        }
    }

    if (handle->IQAPI20.WDRCurveFull.bEnable[1] == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[1] == SS_OP_TYP_AUTO)
            {
                memcpy(u16Curve1, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve1, sizeof(u16Curve1));
            }
            else
            {
                memcpy(u16Curve1, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve1, sizeof(u16Curve1));
            }
            for (j = 0; j < 33; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C, j) = IQ_MINMAX(IQCFG_U16A(handle->iq.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C, j) * u16Curve1[j] / IQ_MAX(j * 128, 1), 0, 0xFFF);
            }
        }
    }

    if (handle->IQAPI20.WDRCurveFull.bEnable[2] == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[2] == SS_OP_TYP_AUTO)
            {
                memcpy(u16Curve2, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve2, sizeof(u16Curve2));
            }
            else
            {
                memcpy(u16Curve2, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve2, sizeof(u16Curve2));
            }
            for (j = 0; j < 33; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, j) = IQ_MINMAX(IQCFG_U16A(handle->iq.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, j) * u16Curve2[j] / IQ_MAX(j * 128, 1), 0, 0xFFFF);
            }
        }
    }

    return 0;
}

MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst)
{
    MS_S32 i;
    MS_S32 Lev_cst2, Lev_bri2, Lev_lig2;
    MS_U16 temp3;
    MS_S32 temp2;
    MS_S32 temp;
    MS_S32 gain;
    MS_S32 offset;
    MS_U16 BriGainBase = 1000;
    MS_U16 BriMaxGain = 1500;
    MS_U16 BriMinGain = 500;
    MS_U16 u16GamaLinI3;
    MS_U16 *CstMAXI3 = handle->GAMA_BUFF.CstMAXI3;
    MS_U16 *CstMINI3 = handle->GAMA_BUFF.CstMINI3;

    Lev_cst2 = IQ_MINMAX(Lev_cst + 14, 14, 114);
    Lev_bri2 = IQ_MINMAX(Lev_bri + 14, 14, 114);
    Lev_lig2 = IQ_MINMAX(Lev_lig + 14, 14, 114);

    if (Lev_cst < 50)
    {
        for (i = 0; i < 256; i++)
        {
            u16GamaLinI3 = (i == 255) ? 1023 : (i << 2);
            temp = CstMINI3[i] * (64 - Lev_cst2) + u16GamaLinI3 * Lev_cst2;
            u16GamaLut[i] = temp >> 6;
            if (i > 0 && u16GamaLut[i] <= u16GamaLut[i - 1])
            {
                u16GamaLut[i] = IQ_MIN(u16GamaLut[i - 1] + 1, 1023);
            }
        }
    }
    else
    {
        for (i = 0; i < 256; i++)
        {
            u16GamaLinI3 = (i == 255) ? 1023 : (i << 2);
            temp = CstMAXI3[i] * (Lev_cst2 - 64) + u16GamaLinI3 * (128 - Lev_cst2);
            u16GamaLut[i] = temp >> 6;
            if (i > 0 && u16GamaLut[i] == u16GamaLut[i - 1])
            {
                u16GamaLut[i] = IQ_MIN(u16GamaLut[i - 1] + 1, 1023);
            }
        }
    }

    if (Lev_bri2 > 64)
    {
        gain = (Lev_bri2 - 64) * BriMaxGain / 50;
    }
    else
    {
        gain = -((64 - Lev_bri2) * BriMinGain / 50);
    }
    offset = (Lev_lig2 - 64) * 6;

    for (i = 0; i < 256; i++)
    {
        temp2 = ((BriGainBase + gain) * u16GamaLut[i] + 500) / 1000 + offset;
        u16GamaLut[i] = IQ_MAX(IQ_MIN(temp2, 1023), 0);
    }

    for (i = 0; i < 256; i++)
    {
        temp3 = LutI[(u16GamaLut[i] * 255 + 511) / 1023];
        LutO[i] = IQ_MIN(temp3, 1023);
        if (i > 0 && LutO[i] <= LutO[i - 1])
        {
            LutO[i] = IQ_MIN(LutO[i - 1] + 1, 1023);
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U16 *srcG, *dstG, *tmpG;
    MS_U32 TempR, TempG, TempB;
    MS_U16 GMBlendRatio;
    MS_U32 Lev_cst = 50;
    MS_U32 Lev_bri = 50;
    MS_U32 Lev_lig = 50;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_GMA] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_EN) = 0;
        }
        return 0;
    }

    if (handle->IQAPI20.GMA.bEnable == SS_TRUE)
    {
        GMBlendRatio = handle->IqInput->nGMBlendRatio - 1;
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.GMA.enOpType == SS_OP_TYP_AUTO)
            {
                for (j = 0; j < 256; j++)
                {
                    TempR = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutR[j];
                    TempG = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutG[j];
                    TempB = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutB[j];
                    if (handle->IQAPI20.ADAPT_GMA.bEnable == SS_TRUE)
                    {
                        if (GMBlendRatio < 512)
                        {
                            TempR = (GMBlendRatio * TempR + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                            TempG = (GMBlendRatio * TempG + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                            TempB = (GMBlendRatio * TempB + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                        }
                        else if (GMBlendRatio > 512)
                        {
                            TempR = ((1024 - GMBlendRatio) * TempR + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                            TempG = ((1024 - GMBlendRatio) * TempG + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                            TempB = ((1024 - GMBlendRatio) * TempB + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                        }
                    }
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_R, j) = TempR;
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_G, j) = TempG;
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_B, j) = TempB;
                }
            }
            else
            {
                for (j = 0; j < 256; j++)
                {
                    TempR = handle->IQAPI20.GMA.stManual.stParaAPI.u16LutR[j];
                    TempG = handle->IQAPI20.GMA.stManual.stParaAPI.u16LutG[j];
                    TempB = handle->IQAPI20.GMA.stManual.stParaAPI.u16LutB[j];
                    if (handle->IQAPI20.ADAPT_GMA.bEnable == SS_TRUE)
                    {
                        if (GMBlendRatio < 512)
                        {
                            TempR = (GMBlendRatio * TempR + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                            TempG = (GMBlendRatio * TempG + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                            TempB = (GMBlendRatio * TempB + (512 - GMBlendRatio) * handle->IQAPI20.ADAPT_GMA.u16BTGamma[j]) >> 9;
                        }
                        else if (GMBlendRatio > 512)
                        {
                            TempR = ((1024 - GMBlendRatio) * TempR + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                            TempG = ((1024 - GMBlendRatio) * TempG + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                            TempB = ((1024 - GMBlendRatio) * TempB + (GMBlendRatio - 512) * handle->IQAPI20.ADAPT_GMA.u16DTGamma[j]) >> 9;
                        }
                    }
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_R, j) = TempR;
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_G, j) = TempG;
                    IQCFG_U16A(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_B, j) = TempB;
                }
            }
            IQCFG_U8(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_GAMA_C2A_ISP, handle->iq.IQ_GAMA_C2A_ISP, sizeof(handle->iq_api20.IQ_GAMA_C2A_ISP));
    }

    if (handle->IQAPI20.BRI.bEnable != SS_FALSE || handle->IQAPI20.LIG.bEnable != SS_FALSE || handle->IQAPI20.CST.bEnable != SS_FALSE)
    {
        if (handle->IQAPI20.BRI.bEnable == SS_TRUE)
        {
            if (handle->IQAPI20.BRI.enOpType == SS_OP_TYP_AUTO)
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_BRI[i] = handle->IQAPI20.BRI.stAuto.stParaAPI[i].u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_BRI[i] = handle->IQAPI20.BRI.stManual.stParaAPI.u32Lev;
                }
            }
        }
        else
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                handle->iq_api20.IQ_LEV_BRI[i] = 50;
            }
        }
        if (handle->IQAPI20.LIG.bEnable == SS_TRUE)
        {
            if (handle->IQAPI20.LIG.enOpType == SS_OP_TYP_AUTO)
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_LIG[i] = handle->IQAPI20.LIG.stAuto.stParaAPI[i].u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_LIG[i] = handle->IQAPI20.LIG.stManual.stParaAPI.u32Lev;
                }
            }
        }
        else
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                handle->iq_api20.IQ_LEV_LIG[i] = 50;
            }
        }
        if (handle->IQAPI20.CST.bEnable == SS_TRUE)
        {
            if (handle->IQAPI20.CST.enOpType == SS_OP_TYP_AUTO)
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_CST[i] = handle->IQAPI20.CST.stAuto.stParaAPI[i].u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                {
                    handle->iq_api20.IQ_LEV_CST[i] = handle->IQAPI20.CST.stManual.stParaAPI.u32Lev;
                }
            }
        }
        else
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                handle->iq_api20.IQ_LEV_CST[i] = 50;
            }
        }
    }

    for (i = 0; i < ISO_INDMAX; i++)
    {
        dstG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_R);
        srcG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_G);
        tmpG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_B);
        if (handle->IQAPI20.BRI.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_BRI] == 0)
        {
            Lev_bri = handle->iq_api20.IQ_LEV_BRI[i];
        }
        if (handle->IQAPI20.LIG.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_LIG] == 0)
        {
            Lev_lig = handle->iq_api20.IQ_LEV_LIG[i];
        }
        if (handle->IQAPI20.CST.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_CST] == 0)
        {
            Lev_cst = handle->iq_api20.IQ_LEV_CST[i];
        }
        if (handle->IQAPI20.BRI.bEnable == SS_TRUE || handle->IQAPI20.LIG.bEnable == SS_TRUE || handle->IQAPI20.CST.bEnable == SS_TRUE)
        {
            LutGen_GAMA_EFFECT(handle, dstG, srcG, tmpG, Lev_bri, Lev_lig, Lev_cst);
        }
        memcpy(srcG, dstG, 512);
        memcpy(tmpG, dstG, 512);
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_GBL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8Strength;
    MS_U8 u8UStrength;
    MS_U8 u8VStrength;
    MS_U8 u8StrengthByY[8];
    MS_U8 u8FlatProtect;
    MS_U8 u8SatByY[2];
    MS_U8 u8SatSrcSel;
    MS_U8 u8StrengthByContrast[8];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC_EX] == 1 || handle->IQAPI20.PFC_EX.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_PFC_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.PFC.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.PFC.enOpType == SS_OP_TYP_AUTO)
            {
                u8Strength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8Strength;
                u8UStrength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8UStrength;
                u8VStrength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8VStrength;
                memcpy(u8StrengthByY, handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                u8FlatProtect = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8FlatProtect;
                memcpy(u8SatByY, handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8SatByY, sizeof(u8SatByY));
                u8SatSrcSel = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8SatSrcSel;
                memcpy(u8StrengthByContrast, handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8StrengthByContrast, sizeof(u8StrengthByContrast));
            }
            else
            {
                u8Strength = handle->IQAPI20.PFC.stManual.stParaAPI.u8Strength;
                u8UStrength = handle->IQAPI20.PFC.stManual.stParaAPI.u8UStrength;
                u8VStrength = handle->IQAPI20.PFC.stManual.stParaAPI.u8VStrength;
                memcpy(u8StrengthByY, handle->IQAPI20.PFC.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
                u8FlatProtect = handle->IQAPI20.PFC.stManual.stParaAPI.u8FlatProtect;
                memcpy(u8SatByY, handle->IQAPI20.PFC.stManual.stParaAPI.u8SatByY, sizeof(u8SatByY));
                u8SatSrcSel = handle->IQAPI20.PFC.stManual.stParaAPI.u8SatSrcSel;
                memcpy(u8StrengthByContrast, handle->IQAPI20.PFC.stManual.stParaAPI.u8StrengthByContrast, sizeof(u8StrengthByContrast));
            }

            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_GBL_STR) = u8Strength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_U_STR) = u8UStrength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_V_STR) = u8VStrength;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_DY_SIGMA_Y_W), u8StrengthByY, sizeof(u8StrengthByY));
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_CLIP_OFFSET) = u8FlatProtect;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_GSAT_SWITCH) = u8SatSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_ADD) = IQ_MIN(u8SatByY[0] + 4, 31);
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_ADD + 1) = IQ_MIN(u8SatByY[0] + 2, 31);
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_ADD + 2) = IQ_MIN(u8SatByY[0], 31);
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_SAT) = IQ_MIN(u8SatByY[1] + 6, 31);
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_SAT + 1) = IQ_MIN(u8SatByY[1] + 3, 31);
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_YTH_SAT + 2) = IQ_MIN(u8SatByY[1], 31);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_Y_W), u8StrengthByContrast, sizeof(u8StrengthByContrast));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_PFC_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] == 1 || handle->IQAPI20.PFC.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_PFC, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.PFC_EX.bEnable == SS_TRUE)
    {
        MS_U8 u8SatSft_M0A0[7] = {3, 3, 4, 5, 6, 7, 7};
        MS_U8 u8SatSft_M0A1[7] = {4, 4, 5, 6, 7, 8, 8};
        MS_U8 u8SatSft_M1A0[7] = {2, 2, 3, 4, 5, 6, 7};
        MS_U8 u8SatSft_M1A1[7] = {3, 3, 4, 5, 6, 7, 8};

        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_DBG_EN) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_G_SKIP) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.bGSkipEn;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_SKIP_X) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_SAT_AMP_EN) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn;
            if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 0 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == SS_FALSE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A0, sizeof(u8SatSft_M0A0));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 0 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == SS_TRUE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A1, sizeof(u8SatSft_M0A1));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 1 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == SS_FALSE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M1A0, sizeof(u8SatSft_M1A0));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 1 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == SS_TRUE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M1A1, sizeof(u8SatSft_M1A1));
            }
            else
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A0, sizeof(u8SatSft_M0A0));
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_HUE_STR), handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8StrengthByHue, sizeof(handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8StrengthByHue));
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_DEFOG(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8Strength;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (isoind != 0xFF)
    {
        hal_IQ_API20_SET_ALL(handle, API20_YUVGMA, 0xFF);
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DEFOG] != 1 && handle->IQAPI20.DEFOG.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DEFOG.enOpType == SS_OP_TYP_AUTO)
            {
                u8Strength = handle->IQAPI20.DEFOG.stAuto.stParaAPI[i].u8Strength;
            }
            else
            {
                u8Strength = handle->IQAPI20.DEFOG.stManual.stParaAPI.u8Strength;
            }
            memcpy(handle->Defog_Temp_Input, IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), sizeof(handle->Defog_Temp_Input));
            LutGen_GAMA_EFFECT(handle, (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y), handle->Defog_Temp_Input, handle->Defog_Temp, u8Strength, 50, 50);
            IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_RGBIR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 IrPosType;
    MS_U8 RemovelEn;
    MS_U16 RatioR[6] = {0};
    MS_U16 RatioG[6] = {0};
    MS_U16 RatioB[6] = {0};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_RGBIR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.RGBIR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.RGBIR.enOpType == SS_OP_TYP_AUTO)
            {
                IrPosType = handle->IQAPI20.RGBIR.stAuto.stParaAPI[i].u8IrPosType;
                RemovelEn = handle->IQAPI20.RGBIR.stAuto.stParaAPI[i].bRemovelEn;
                for (j = 0; j < 6; j++)
                {
                    RatioR[j] = handle->IQAPI20.RGBIR.stAuto.stParaAPI[i].u16Ratio_R[j];
                    RatioG[j] = handle->IQAPI20.RGBIR.stAuto.stParaAPI[i].u16Ratio_G[j];
                    RatioB[j] = handle->IQAPI20.RGBIR.stAuto.stParaAPI[i].u16Ratio_B[j];
                }
            }
            else
            {
                IrPosType = handle->IQAPI20.RGBIR.stManual.stParaAPI.u8IrPosType;
                RemovelEn = handle->IQAPI20.RGBIR.stManual.stParaAPI.bRemovelEn;
                for (j = 0; j < 6; j++)
                {
                    RatioR[j] = handle->IQAPI20.RGBIR.stManual.stParaAPI.u16Ratio_R[j];
                    RatioG[j] = handle->IQAPI20.RGBIR.stManual.stParaAPI.u16Ratio_G[j];
                    RatioB[j] = handle->IQAPI20.RGBIR.stManual.stParaAPI.u16Ratio_B[j];
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_MODE4x4) = IrPosType;
            IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_OFFSET_EN) = RemovelEn;
            for (j = 0; j < 6; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_OFT_R_RATIO_BY_Y, j) = RatioR[j];
                IQCFG_U16A(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_OFT_G_RATIO_BY_Y, j) = RatioG[j];
                IQCFG_U16A(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_OFT_B_RATIO_BY_Y, j) = RatioB[j];
            }
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_R2Y(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_R2Y] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_EN) = 0;
    }
    else if (handle->IQAPI20.R2Y.bEnable == SS_TRUE)
    {
        IQCFG_U16(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_Y_ADD_16_POST_EN) = handle->IQAPI20.R2Y.stManual.stParaAPI.u8AddY16;
        for (i = 0; i < 9; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_COEFF, i) = handle->IQAPI20.R2Y.stManual.stParaAPI.u16Matrix[i];
        }
        IQCFG_U8(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_EN) = 1;
    }

    return 0;
}

MS_S32 IQ_API20_SET_COLORTRANS(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j, k;
    MS_U16 Y_OFST;
    MS_U16 U_OFST;
    MS_U16 V_OFST;
    MS_S32 Y2R[3][3] = {{256, 0, 359}, {256, -88, -183}, {256, 453, 0}};
    MS_S32 R2Y[3][3] = {{77, 150, 29}, {-43, -85, 128}, {128, -107, -21}};
    MS_S32 Matrix[9] = {0};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_COLORTRANS] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
        return 0;
    }

    if (handle->IQAPI20.COLORTRANS.bEnable == SS_TRUE)
    {
        Y_OFST = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16Y_OFST;
        U_OFST = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16U_OFST;
        V_OFST = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16V_OFST;
        for (i = 0; i < 9; i++)
        {
            R2Y[i / 3][i % 3] = TwoComp2Int(handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16Matrix[i], 0x1FF);
        }
        for (i = 0; i < 3; i++)
        {
            for (j = 0; j < 3; j++)
            {
                for (k = 0; k < 3; k++)
                {
                    Matrix[i * 3 + j] += roundRSl((MS_S64)(R2Y[i][k] * Y2R[k][j]), 8);
                }
            }
        }
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_Y_OFFSET) = Y_OFST;
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_U_OFFSET) = U_OFST;
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_V_OFFSET) = V_OFST;
        for (i = 0; i < 9; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = interto_twos_complement(Matrix[i]);
        }
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_CAM_BOOL bNrEn;
    MS_U16 u16YwtTh1;
    MS_U16 u16YwtTh2;
    MS_U16 u16NoiseLevel[16];
    MS_U16 u16MotionTh;
    MS_U16 u16MotionAdjLut[7];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR_EX] == 1 || handle->IQAPI20.HDR_EX.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_HDR_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HDR.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.HDR.enOpType == SS_OP_TYP_AUTO)
            {
                bNrEn = (MS_CAM_BOOL)handle->IQAPI20.HDR.stAuto.stParaAPI[i].bNrEn;
                u16YwtTh1 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16YwtTh1;
                u16YwtTh2 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16YwtTh2;
                memcpy(u16NoiseLevel, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16NoiseLevel, sizeof(u16NoiseLevel));
                u16MotionTh = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MotionTh;
                memcpy(u16MotionAdjLut, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MotionAdjLut, sizeof(u16MotionAdjLut));
            }
            else
            {
                bNrEn = (MS_CAM_BOOL)handle->IQAPI20.HDR.stManual.stParaAPI.bNrEn;
                u16YwtTh1 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh1;
                u16YwtTh2 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh2;
                memcpy(u16NoiseLevel, handle->IQAPI20.HDR.stManual.stParaAPI.u16NoiseLevel, sizeof(u16NoiseLevel));
                u16MotionTh = handle->IQAPI20.HDR.stManual.stParaAPI.u16MotionTh;
                memcpy(u16MotionAdjLut, handle->IQAPI20.HDR.stManual.stParaAPI.u16MotionAdjLut, sizeof(u16MotionAdjLut));
            }

            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 1;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_TH1) = u16YwtTh1;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_TH2) = u16YwtTh2;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_NR_EN) = bNrEn;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_NOISE_LEVEL), u16NoiseLevel, sizeof(u16NoiseLevel));
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTION_TH) = u16MotionTh;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_Y), u16MotionAdjLut, sizeof(u16MotionAdjLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONN_ADJ_Y), u16MotionAdjLut, sizeof(u16MotionAdjLut));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_HDR_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR] == 1 || handle->IQAPI20.HDR.bEnable == SS_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, API20_HDR, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HDR_EX.bEnable == SS_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_DBG_MODE) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_SENSOR_EXP_RATIO) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u16SensorExpRatio;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_DYN_RATIO_EN) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDynRatioEn;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_C_REF_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_Y_SRC_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8YSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_NOISE_LEVEL_LUMA_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTION_MAXVAL_MODE) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotionMaxVal;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTION_BLEND_LUMA_TH) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u16MotionLumaTh;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_X), handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotionAdjSft, sizeof(handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotionAdjSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONN_ADJ_X), handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotionAdjSft, sizeof(handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotionAdjSft));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_LSC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_LSC] == 1)
    {
        for (i = 0; i < 3; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_LSC[i], IQ_LSC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.LSC.bEnable == SS_TRUE)
    {
        for (i = 0; i < 3; i++)
        {
            IQCFG_U16(handle->iq_api20.IQ_LSC[i], IQ_LSC_CENTER_X) = handle->IQAPI20.LSC.u16CenterX;
            IQCFG_U16(handle->iq_api20.IQ_LSC[i], IQ_LSC_CENTER_Y) = handle->IQAPI20.LSC.u16CenterY;
            IQCFG_U16(handle->iq_api20.IQ_LSC[i], IQ_LSC_RATE_X) = handle->IQAPI20.LSC.u16RateX;
            IQCFG_U16(handle->iq_api20.IQ_LSC[i], IQ_LSC_RATE_Y) = handle->IQAPI20.LSC.u16RateY;
            IQCFG_U16(handle->iq_api20.IQ_LSC[i], IQ_LSC_SHIFT) = handle->IQAPI20.LSC.u8Shift;
            for (j = 0; j < 32; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_LSC[i], IQ_LSC_R_GAIN_TABLE, j) = handle->IQAPI20.LSC.u16RGainTable[i * 32 + j];
                IQCFG_U16A(handle->iq_api20.IQ_LSC[i], IQ_LSC_G_GAIN_TABLE, j) = handle->IQAPI20.LSC.u16GGainTable[i * 32 + j];
                IQCFG_U16A(handle->iq_api20.IQ_LSC[i], IQ_LSC_B_GAIN_TABLE, j) = handle->IQAPI20.LSC.u16BGainTable[i * 32 + j];
            }
            IQCFG_U8(handle->iq_api20.IQ_LSC[i], IQ_LSC_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_ALSC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 ind;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_ALSC] == 1 || handle->IQAPI20.ALSC.bEnable == SS_FALSE)
    {
        for (i = 0; i < 3; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.ALSC.bEnable == SS_TRUE)
    {
        handle->uALSCTblW = handle->IQAPI20.ALSC.u8GridX;
        handle->uALSCTblH = handle->IQAPI20.ALSC.u8GridY;

        if (handle->IQAPI20.ALSC.bDeltaModeAdvEn == SS_FALSE && handle->IQAPI20.ALSC.u8GridX == 27 && handle->IQAPI20.ALSC.u8GridY == 17)
        {
            {
                MS_U8 inStrength;
                MS_U8 inGrid_m1;
                MS_U8 inGrid_half;
                MS_U8 *outDelta_lut;
                MS_U8 idx, idy;

                inStrength = handle->IQAPI20.ALSC.u8DeltaMode;
                inGrid_m1 = handle->IQAPI20.ALSC.u8GridX - 1;
                inGrid_half = inGrid_m1 / 2;
                outDelta_lut = handle->IQAPI20.ALSC.u8DeltaLutX;
                idy = 0;
                for (idx = 0; idx < inGrid_m1; idx++)
                {
                    if (idx < inGrid_half)
                    {
                        switch (inStrength)
                        {
                            case 1:
                                if (idx < 2)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 12)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 2:
                                if (idx < 4)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 11)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 3:
                                if (idx < 6)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 4:
                                if (idx < 8)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 9)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 5:
                                if (idx < 2)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 3)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 11)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 6:
                                if (idx < 2)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 5)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 7:
                                if (idx < 2)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 7)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 9)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 8:
                                if (idx < 4)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 6)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 9)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 9:
                                if (idx < 4)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 10:
                                if (idx < 6)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 7)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 8)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                break;
                            case 11:
                                if (idx < 6)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 7)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else if (idx < 12)
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 16;
                                }
                                break;
                            case 12:
                                if (idx < 8)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 9)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else if (idx < 12)
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 16;
                                }
                                break;
                            case 13:
                                if (idx < 8)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 11)
                                {
                                    outDelta_lut[idx] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 16;
                                }
                                break;
                            case 14:
                                if (idx < 8)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 11)
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 16;
                                }
                                break;
                            case 15:
                                if (idx < 9)
                                {
                                    outDelta_lut[idx] = 1;
                                }
                                else if (idx < 10)
                                {
                                    outDelta_lut[idx] = 2;
                                }
                                else if (idx < 11)
                                {
                                    outDelta_lut[idx] = 8;
                                }
                                else
                                {
                                    outDelta_lut[idx] = 16;
                                }
                                break;
                            default:
                                outDelta_lut[idx] = 4;
                                break;
                        }
                        idy++;
                    }
                    else
                    {
                        idy--;
                        outDelta_lut[idx] = outDelta_lut[idy];
                    }
                }
            }

            {
                MS_U8 inStrength;
                MS_U8 inGrid_m1;
                MS_U8 inGrid_half;
                MS_U8 *outDelta_lut;
                MS_U8 idx, idy;

                inStrength = handle->IQAPI20.ALSC.u8DeltaMode;
                inGrid_m1 = handle->IQAPI20.ALSC.u8GridY - 1;
                inGrid_half = inGrid_m1 / 2;
                outDelta_lut = handle->IQAPI20.ALSC.u8DeltaLutY;
                idx = 0;
                for (idy = 0; idy < inGrid_m1; idy++)
                {
                    if (idy < inGrid_half)
                    {
                        switch (inStrength)
                        {
                            case 2:
                            case 3:
                                if (idy < 2)
                                {
                                    outDelta_lut[idy] = 2;
                                }
                                else if (idy < 7)
                                {
                                    outDelta_lut[idy] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                break;
                            case 4:
                            case 5:
                                if (idy < 4)
                                {
                                    outDelta_lut[idy] = 2;
                                }
                                else if (idy < 6)
                                {
                                    outDelta_lut[idy] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                break;
                            case 6:
                            case 7:
                                if (idy < 2)
                                {
                                    outDelta_lut[idy] = 1;
                                }
                                else if (idy < 3)
                                {
                                    outDelta_lut[idy] = 2;
                                }
                                else if (idy < 6)
                                {
                                    outDelta_lut[idy] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                break;
                            case 8:
                            case 9:
                                if (idy < 2)
                                {
                                    outDelta_lut[idy] = 1;
                                }
                                else if (idy < 5)
                                {
                                    outDelta_lut[idy] = 2;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                break;
                            case 10:
                            case 11:
                                if (idy < 4)
                                {
                                    outDelta_lut[idy] = 1;
                                }
                                else if (idy < 5)
                                {
                                    outDelta_lut[idy] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                break;
                            case 12:
                            case 13:
                                if (idy < 4)
                                {
                                    outDelta_lut[idy] = 1;
                                }
                                else if (idy < 7)
                                {
                                    outDelta_lut[idy] = 4;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 16;
                                }
                                break;
                            case 14:
                            case 15:
                                if (idy < 4)
                                {
                                    outDelta_lut[idy] = 1;
                                }
                                else if (idy < 6)
                                {
                                    outDelta_lut[idy] = 2;
                                }
                                else if (idy < 7)
                                {
                                    outDelta_lut[idy] = 8;
                                }
                                else
                                {
                                    outDelta_lut[idy] = 16;
                                }
                                break;
                            default:
                                outDelta_lut[idy] = 4;
                                break;
                        }
                        idx++;
                    }
                    else
                    {
                        idx--;
                        outDelta_lut[idy] = outDelta_lut[idx];
                    }
                }
            }
        }

        for (i = 0; i < 3; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_GTBL_WIDTH_M1) = handle->IQAPI20.ALSC.u8GridX - 1;
            IQCFG_U8(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_GTBL_HEIGHT_M1) = handle->IQAPI20.ALSC.u8GridY - 1;
            IQCFG_U16(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_CCT_THR) = handle->IQAPI20.ALSC.u16CCTthr[i];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_DEL_X_LUT), handle->IQAPI20.ALSC.u8DeltaLutX, sizeof(handle->IQAPI20.ALSC.u8DeltaLutX));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_DEL_Y_LUT), handle->IQAPI20.ALSC.u8DeltaLutY, sizeof(handle->IQAPI20.ALSC.u8DeltaLutY));
            for (ind = 0; ind < handle->uALSCTblH; ind++)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_R_GAIN_TABLE + ind * handle->uALSCTblW * 2), &handle->IQAPI20.ALSC.u16TableR[i][ind * 27], handle->uALSCTblW * 2);
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_G_GAIN_TABLE + ind * handle->uALSCTblW * 2), &handle->IQAPI20.ALSC.u16TableG[i][ind * 27], handle->uALSCTblW * 2);
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_B_GAIN_TABLE + handle->uALSCTblW * ind * 2), &handle->IQAPI20.ALSC.u16TableB[i][ind * 27], handle->uALSCTblW * 2);
            }
            IQCFG_U8(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_EFFECT(iq_handle_t *handle, MS_U8 isoind)
{
    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[API20_EFFECT] == 1)
    {
        handle->IQAPI20.EFFECT.bEnable = SS_FALSE;
    }
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_ALL, ENU_BLKMAX);

    return 0;
}

MS_S32 IQ_API20_SET_DUMMY(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S16 s16Dummy3;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.DUMMY.bLogEn == SS_TRUE)
        {
            CamOsPrintf("[%s] Dummy0[0~3] = AE acc controls 3DNR MdTh and MdGain. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[0] = AEDiff_Th. If max of AE acc difference smaller than the value, MdTh and MdGain would be adjusted by the following ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[1] = MdTh_Ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[2] = MdGain_Ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[3] = Log_En. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy3 = IQ_BNR_WEICNT_Y[0~1] \n", __FUNCTION__);
        }

        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
            {
                s16Dummy3 = handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy3;
            }
            else
            {
                s16Dummy3 = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy3;
            }

            if (s16Dummy3 == 255)
            {
                s16Dummy3 = 256;
            }

            for (j = 0; j < 2; j++)
            {
                if (s16Dummy3 == -1)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEICNT_Y, j) = IQCFG_U16A(handle->iq.IQ_BNR[i], IQ_BNR_WEICNT_Y, j);
                }
                else
                {
                    IQCFG_U16A(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEICNT_Y, j) = IQ_MINMAX(s16Dummy3, 0, 256);
                }
            }
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            for (j = 0; j < 2; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEICNT_Y, j) = IQCFG_U16A(handle->iq.IQ_BNR[i], IQ_BNR_WEICNT_Y, j);
            }
        }
    }

    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_BNR);

    return 0;
}

MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_S16 s16DummyEx0[256];
    MS_S16 s16DummyEx1[256];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY_EX.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.DUMMY_EX.bLogEn == SS_TRUE)
        {
            CamOsPrintf("[%s] Dummy0[0~2] = IQ_YEE_STATE_COR, IQ_YEE_STATE_GAIN, IQ_YEE_STATE_SFT \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy1[0~2] = EFFECT.bEnable, EFFECT.eStyle, EFFECT.u8Level \n", __FUNCTION__);
        }

        memcpy(s16DummyEx0, handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0, sizeof(s16DummyEx0));
        memcpy(s16DummyEx1, handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1, sizeof(s16DummyEx1));

        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (s16DummyEx0[0] == -1)
            {
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_COR) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_COR);
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_GAIN) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_GAIN);
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_SFT) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_SFT);
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_COR) = IQ_MINMAX(s16DummyEx0[0], 0, 255);
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_GAIN) = IQ_MINMAX(s16DummyEx0[1], 0, 7);
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_SFT) = IQ_MINMAX(s16DummyEx0[2], 0, 3);
            }
        }

        if (s16DummyEx1[0] != -1)
        {
            handle->IQAPI20.EFFECT.bEnable = (MI_ISP_BOOL_e)IQ_MINMAX(s16DummyEx1[0], SS_FALSE, SS_TRUE);
            handle->IQAPI20.EFFECT.eStyle = (MI_ISP_IQ_EFFECT_e)IQ_MINMAX(s16DummyEx1[1], eEFFECT_Vivid, eEFFECT_MAX);
            handle->IQAPI20.EFFECT.u8Level = IQ_MINMAX(s16DummyEx1[2], 0, 100);
        }
        else
        {
            handle->IQAPI20.EFFECT.bEnable = SS_FALSE;
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_COR) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_COR);
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_GAIN) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_GAIN);
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_SFT) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_STATE_SFT);
        }
        handle->IQAPI20.EFFECT.bEnable = SS_FALSE;
    }

    IQ_API20_SET_EFFECT(handle, isoind);
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE);

    return 0;
}

MS_S32 IQ_API20_SET_TEMP(iq_handle_t *handle, MS_U8 isoind)
{
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_ALL, ENU_BLKMAX);
    return 0;
}

int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version == 3)
    {
        OBC_CALI_DATA_V3 *data = (OBC_CALI_DATA_V3 *)pData;
        MS_U8 idx;

        iq_handle->IQAPI20.OBC.bEnable = SS_TRUE;
        iq_handle->IQAPI20.OBC.enOpType = SS_OP_TYP_AUTO;
        for (idx = 0; idx < ISO_INDMAX; idx++)
        {
            iq_handle->IQAPI20.OBC.stAuto.stParaAPI[idx].u16ValR = data->result[idx].u2R;
            iq_handle->IQAPI20.OBC.stAuto.stParaAPI[idx].u16ValGr = data->result[idx].u2Gr;
            iq_handle->IQAPI20.OBC.stAuto.stParaAPI[idx].u16ValGb = data->result[idx].u2Gb;
            iq_handle->IQAPI20.OBC.stAuto.stParaAPI[idx].u16ValB = data->result[idx].u2B;
        }
        iq_handle->IQAPI20.OBC.stManual.stParaAPI.u16ValR = data->result[0].u2R;
        iq_handle->IQAPI20.OBC.stManual.stParaAPI.u16ValGr = data->result[0].u2Gr;
        iq_handle->IQAPI20.OBC.stManual.stParaAPI.u16ValGb = data->result[0].u2Gb;
        iq_handle->IQAPI20.OBC.stManual.stParaAPI.u16ValB = data->result[0].u2B;
        ret = IQ_API20_SET_OBC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[API20_OBC] = 1;
    }
    else
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        ret = -1;
    }

    return ret;
}

int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version == 5)
    {
        ALSC_CALI_DATA_V5 *data;
        MS_U8 idx;
        MS_U8 idx_total = 0;
        MS_U8 idx_result[3] = {0};
        MS_U8 ind;
        MS_U32 offset;
        MS_U8 flag[3] = {0};
        MS_U8 u8GridX, u8GridY;
        MS_U32 u32TableSize;
        MS_U8 u8CctNum;
        MS_U8 u8DelLutSize;
        ALSC_CALI_DATA_V5 *pDataPhyAddr = (ALSC_CALI_DATA_V5 *)pData;

        data = (ALSC_CALI_DATA_V5 *)CamOsMemCalloc(1, sizeof(ALSC_CALI_DATA_V5));
        u8CctNum = pDataPhyAddr->strHeader.u4Rsvd[0];
        u8GridX = pDataPhyAddr->strHeader.u4Rsvd[1] & 0xFF;
        u8GridY = (pDataPhyAddr->strHeader.u4Rsvd[1] >> 8) & 0xFF;
        u32TableSize = u8GridX * u8GridY;
        u8DelLutSize = (u8GridX > u8GridY) ? u8GridX : u8GridY;

        if (u8CctNum > 3)
        {
            CamOsPrintf("[%s][Error] CCT Numver (%d) is larger than %d !!\n", __FUNCTION__, u8CctNum, 3);
            ret = -1;
        }
        if (u8GridX > 27)
        {
            CamOsPrintf("[%s][Error] GridX (%d) is larger than %d !!\n", __FUNCTION__, u8GridX, 27);
            ret = -1;
        }
        if (u8GridY > 17)
        {
            CamOsPrintf("[%s][Error] GridY (%d) is larger than %d !!\n", __FUNCTION__, u8GridY, 17);
            ret = -1;
        }
        if (u32TableSize == 0)
        {
            CamOsPrintf("[%s][Error] Table size is 0 !!\n", __FUNCTION__);
            ret = -1;
        }
        if (ret != 0)
        {
            CamOsMemRelease(data);
            return -1;
        }

        data->param = (ALSC_CALI_CTRL *)CamOsMemCalloc(u8CctNum, sizeof(ALSC_CALI_CTRL));
        data->result = (ALSC_CALI_INFO_V5 *)CamOsMemCalloc(u8CctNum, sizeof(ALSC_CALI_INFO_V5));
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].u2Tbl = (u16 **)Callocate2dArray(3, u32TableSize, sizeof(u16));
            data->result[idx].uDelLUT[0] = (u8 *)CamOsMemCalloc(u8DelLutSize, sizeof(u8));
            data->result[idx].uDelLUT[1] = (u8 *)CamOsMemCalloc(u8DelLutSize, sizeof(u8));
        }

        data->strHeader = pDataPhyAddr->strHeader;
        offset = sizeof(ISP_CALI_HEADER);
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->param[idx] = *(ALSC_CALI_CTRL *)((MS_U8 *)pData + offset);
            offset += sizeof(ALSC_CALI_CTRL);
        }
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].uFlag = *((MS_U8 *)pData + offset);
            data->result[idx].u2CCT = *(u16 *)((MS_U8 *)pData + offset + 2);
            offset += 4;
            memcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(u16));
            offset += u32TableSize * 3 * sizeof(u16);
            memcpy(data->result[idx].uDelLUT[0], (MS_U8 *)pData + offset, u8DelLutSize);
            offset += u8DelLutSize;
            memcpy(data->result[idx].uDelLUT[1], (MS_U8 *)pData + offset, u8DelLutSize);
            offset += u8DelLutSize;
        }

        for (idx = 0; idx < u8CctNum; idx++)
        {
            flag[idx] = (data->result[idx].uFlag >> idx) & 0x1;
            idx_total += flag[idx];
        }

        if (idx_total < 1 || idx_total > 3)
        {
            ret = -1;
            CamOsPrintf("[%s][Error] Total table number is %d !!\n", __FUNCTION__, idx_total);
        }

        if (idx_total == 1)
        {
            ind = 0;
            if (flag[1] == 1)
            {
                ind = 1;
            }
            if (flag[2] == 1)
            {
                ind = 2;
            }
            idx_result[0] = ind;
            idx_result[1] = ind;
            idx_result[2] = ind;
        }
        else if (idx_total == 2)
        {
            if (flag[0] == 0)
            {
                idx_result[0] = 1;
            }
            idx_result[1] = (flag[1] == 0) ? 2 : 1;
            idx_result[2] = (flag[2] == 0) ? 1 : 2;
        }
        else
        {
            idx_result[1] = 1;
            idx_result[2] = 2;
        }

        if (ret == 0)
        {
            iq_handle->uALSCTblW = u8GridX;
            iq_handle->uALSCTblH = u8GridY;
            iq_handle->IQAPI20.ALSC.bEnable = SS_TRUE;
            iq_handle->IQAPI20.ALSC.bDeltaModeAdvEn = SS_TRUE;
            iq_handle->IQAPI20.ALSC.u8GridX = u8GridX;
            iq_handle->IQAPI20.ALSC.u8GridY = u8GridY;
            iq_handle->IQAPI20.ALSC.u8DeltaMode = 0;
            memset(iq_handle->IQAPI20.ALSC.u8DeltaLutX, 0, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutX));
            memset(iq_handle->IQAPI20.ALSC.u8DeltaLutY, 0, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutY));
            memcpy(iq_handle->IQAPI20.ALSC.u8DeltaLutX, data->result[idx_result[0]].uDelLUT[0], u8DelLutSize);
            memcpy(iq_handle->IQAPI20.ALSC.u8DeltaLutY, data->result[idx_result[0]].uDelLUT[1], u8DelLutSize);
            for (idx = 0; idx < 3; idx++)
            {
                memset(iq_handle->IQAPI20.ALSC.u16TableR[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableR[idx]));
                memset(iq_handle->IQAPI20.ALSC.u16TableG[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableG[idx]));
                memset(iq_handle->IQAPI20.ALSC.u16TableB[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableB[idx]));
            }
            for (idx = 0; idx < 3; idx++)
            {
                iq_handle->IQAPI20.ALSC.u16CCTthr[idx] = data->result[idx_result[idx]].u2CCT;
                for (ind = 0; ind < u8GridY; ind++)
                {
                    memcpy(&iq_handle->IQAPI20.ALSC.u16TableR[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[0][ind * u8GridX], u8GridX * sizeof(u16));
                    memcpy(&iq_handle->IQAPI20.ALSC.u16TableG[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[1][ind * u8GridX], u8GridX * sizeof(u16));
                    memcpy(&iq_handle->IQAPI20.ALSC.u16TableB[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[2][ind * u8GridX], u8GridX * sizeof(u16));
                }
            }
            ret = IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[API20_ALSC] = 1;
        }
        else
        {
            ret = -1;
        }

        for (idx = 0; idx < u8CctNum; idx++)
        {
            CamOsMemRelease(data->result[idx].uDelLUT[1]);
            CamOsMemRelease(data->result[idx].uDelLUT[0]);
            Decallocate2dArray((void **)data->result[idx].u2Tbl);
        }
        if (data->result)
        {
            CamOsMemRelease(data->result);
            data->result = NULL;
        }
        if (data->param)
        {
            CamOsMemRelease(data->param);
            data->param = NULL;
        }
        if (data)
        {
            CamOsMemRelease(data);
        }
    }
    else
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        ret = -1;
    }

    return ret;
}

int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version == 5)
    {
        LSC_CALI_DATA_V5 *data;
        MS_U8 idx;
        MS_U8 idx_total = 0;
        MS_U8 idx_result[3] = {0};
        MS_U8 ind;
        MS_U32 offset;
        MS_U8 flag[3] = {0};
        MS_U32 u32TableSize;
        MS_U8 u8CctNum;
        MS_U8 u8RefineDummy;
        LSC_CALI_DATA_V5 *pDataPhyAddr = (LSC_CALI_DATA_V5 *)pData;

        data = (LSC_CALI_DATA_V5 *)CamOsMemCalloc(1, sizeof(LSC_CALI_DATA_V5));
        u8CctNum = pDataPhyAddr->strHeader.u4Rsvd[0];
        u8RefineDummy = (pDataPhyAddr->strHeader.u4Rsvd[1] >> 16) & 0xFF;
        u32TableSize = pDataPhyAddr->strHeader.u4Rsvd[1] & 0xFF;

        if (u8CctNum > 3)
        {
            CamOsPrintf("[%s][Error] CCT Number (%d) is larger than %d !!\n", __FUNCTION__, u8CctNum, 3);
            ret = -1;
        }
        if (u32TableSize == 0)
        {
            CamOsPrintf("[%s][Error] Table size is 0 !!\n", __FUNCTION__);
            ret = -1;
        }
        else if (u32TableSize > 32)
        {
            CamOsPrintf("[%s][Error] Table size (%d) is larger than 32!!\n", __FUNCTION__, u32TableSize);
            ret = -1;
        }
        if (ret != 0)
        {
            CamOsMemRelease(data);
            return -1;
        }

        data->param = (LSC_CALI_CTRL *)CamOsMemCalloc(u8CctNum, sizeof(LSC_CALI_CTRL));
        data->result = (LSC_CALI_INFO_V5 *)CamOsMemCalloc(u8CctNum, sizeof(LSC_CALI_INFO_V5));
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].u2Tbl = (u16 **)Callocate2dArray(3, u32TableSize, sizeof(u16));
        }

        data->strHeader = pDataPhyAddr->strHeader;
        offset = sizeof(ISP_CALI_HEADER);
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->param[idx] = *(LSC_CALI_CTRL *)((MS_U8 *)pData + offset);
            offset += sizeof(LSC_CALI_CTRL);
        }
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].uFlag = *((MS_U8 *)pData + offset);
            offset += 1;
            data->result[idx].uIntervalShift = *((MS_U8 *)pData + offset);
            offset += 1;
            data->result[idx].uOutOrientation = *((MS_U8 *)pData + offset);
            offset += 1;
            if (u8RefineDummy == 1)
            {
                offset += 1;
            }
            data->result[idx].u2OutCenterX = *(u16 *)((MS_U8 *)pData + offset);
            offset += 2;
            data->result[idx].u2OutCenterY = *(u16 *)((MS_U8 *)pData + offset);
            offset += 2;
            data->result[idx].u2CCT = *(u16 *)((MS_U8 *)pData + offset);
            offset += 2;
            memcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(u16));
            offset += u32TableSize * 3 * sizeof(u16);
            if (u8RefineDummy == 1)
            {
                offset += 2;
            }
            else if (u8RefineDummy == 0)
            {
                offset += 3;
            }
        }

        for (idx = 0; idx < u8CctNum; idx++)
        {
            flag[idx] = (data->result[idx].uFlag >> idx) & 0x1;
            idx_total += flag[idx];
        }

        if (idx_total < 1 || idx_total > 3)
        {
            ret = -1;
            CamOsPrintf("[%s][Error] Total table number is %d !!\n", __FUNCTION__, idx_total);
        }

        if (idx_total == 1)
        {
            ind = 0;
            if (flag[1] == 1)
            {
                ind = 1;
            }
            if (flag[2] == 1)
            {
                ind = 2;
            }
            idx_result[0] = ind;
            idx_result[1] = ind;
            idx_result[2] = ind;
        }
        else if (idx_total == 2)
        {
            if (flag[0] == 0)
            {
                idx_result[0] = 1;
            }
            idx_result[1] = (flag[1] == 0) ? 2 : 1;
            idx_result[2] = (flag[2] == 0) ? 1 : 2;
        }
        else
        {
            idx_result[1] = 1;
            idx_result[2] = 2;
        }

        if (ret == 0)
        {
            iq_handle->IQAPI20.LSC.bEnable = SS_TRUE;
            iq_handle->IQAPI20.LSC.u16CenterX = data->result[idx_result[0]].u2OutCenterX;
            iq_handle->IQAPI20.LSC.u16CenterY = data->result[idx_result[0]].u2OutCenterY;
            iq_handle->IQAPI20.LSC.u8Shift = data->result[idx_result[0]].uIntervalShift;
            for (idx = 0; idx < 3; idx++)
            {
                iq_handle->IQAPI20.ALSC.u16CCTthr[idx] = data->result[idx_result[idx]].u2CCT;
                memset(&iq_handle->IQAPI20.LSC.u16RGainTable[idx * 32], 0, 32 * sizeof(u16));
                memcpy(&iq_handle->IQAPI20.LSC.u16RGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[0], u32TableSize * sizeof(u16));
                memset(&iq_handle->IQAPI20.LSC.u16GGainTable[idx * 32], 0, 32 * sizeof(u16));
                memcpy(&iq_handle->IQAPI20.LSC.u16GGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[1], u32TableSize * sizeof(u16));
                memset(&iq_handle->IQAPI20.LSC.u16BGainTable[idx * 32], 0, 32 * sizeof(u16));
                memcpy(&iq_handle->IQAPI20.LSC.u16BGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[2], u32TableSize * sizeof(u16));
            }
            IQ_API20_SET_LSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[API20_LSC] = 1;
            IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[API20_ALSC] = 1;
        }

        for (idx = 0; idx < u8CctNum; idx++)
        {
            Decallocate2dArray((void **)data->result[idx].u2Tbl);
        }
        if (data->result)
        {
            CamOsMemRelease(data->result);
            data->result = NULL;
        }
        if (data->param)
        {
            CamOsMemRelease(data->param);
            data->param = NULL;
        }
        if (data)
        {
            CamOsMemRelease(data);
        }
    }
    else
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        ret = -1;
    }

    return ret;
}

int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version == 4)
    {
        SDC_CALI_DATA_V4 *data = (SDC_CALI_DATA_V4 *)pData;
        MS_U32 idx;
        MS_U32 u32TableSize = data->param.u2TableSize;
        SDC_CALI_INFO_V4 *pPixelInfo;

        if (u32TableSize > 256)
        {
            CamOsPrintf("[%s][Error] Table size (%d) is larger than %d !!\n", __FUNCTION__, u32TableSize, 256);
            ret = -1;
        }

        if (data->param.eItem == eSDC_CALI_MIXER)
        {
            if (ret == 0)
            {
                pPixelInfo = (SDC_CALI_INFO_V4 *)((MS_U8 *)pData + sizeof(ISP_CALI_HEADER) + sizeof(SDC_CALI_CTRL_V4) + 2 * u32TableSize * sizeof(SDC_CALI_INFO_V4));
                IQCFG_U8(iq_handle->iq.IQ_SDC[0], IQ_SDC_EN) = 1;
                for (idx = 0; idx < 256; idx++)
                {
                    if (idx < u32TableSize)
                        IQCFG_U32A(iq_handle->iq.IQ_SDC[0], IQ_SDC_TBL, idx) = (pPixelInfo[idx].mode << 26) + (pPixelInfo[idx].y << 13) + pPixelInfo[idx].x;
                    else
                        IQCFG_U32A(iq_handle->iq.IQ_SDC[0], IQ_SDC_TBL, idx) = 0;
                }
                iq_handle->pIQ_IQTrigger(iq_handle, IQ_IP_TRIG_CCT, ENU_SDC);
            }
        }
        else
        {
            CamOsPrintf("[%s][Error] Item (%d) is not mixer mode !!\n", __FUNCTION__, data->param.eItem);
            ret = -1;
        }
    }
    else
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        ret = -1;
    }

    return ret;
}

MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind)
{
    return 0;
}

MS_U32 hal_IQ_API20_IP2API(MS_U32 blk_ind)
{
    MS_U32 retIP;

    switch (blk_ind)
    {
        case ENU_BNR:
            retIP = IQ_API4(API20_NR_NLM, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_NR3D:
            retIP = IQ_API4(API20_NR_3D, API20_NR_3D_EX, API20_NONE, API20_NONE);
            break;
        case ENU_NR3D_P1:
            retIP = IQ_API4(API20_NR_3D_P1, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_FPN:
            retIP = IQ_API4(API20_FPN, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_OBC:
            retIP = IQ_API4(API20_OBC, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_OBC_P1:
            retIP = IQ_API4(API20_OBC_P1, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_LSC:
            retIP = IQ_API4(API20_LSC, API20_LSC_CTRL, API20_NONE, API20_NONE);
            break;
        case ENU_ALSC:
            retIP = IQ_API4(API20_ALSC, API20_ALSC_CTRL, API20_ALSC_OFFSET, API20_NONE);
            break;
        case ENU_HDR:
            retIP = IQ_API4(API20_HDR, API20_HDR_EX, API20_NONE, API20_NONE);
            break;
        case ENU_DPC:
            retIP = IQ_API4(API20_DPC, API20_DPC_CLUSTER, API20_NONE, API20_NONE);
            break;
        case ENU_GE:
            retIP = IQ_API4(API20_CR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_ANTICT:
            retIP = IQ_API4(API20_CR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_RGBIR:
            retIP = IQ_API4(API20_RGBIR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_WDRLOC:
            retIP = IQ_API4(API20_WDR_LOC, API20_DEFOG, API20_WDRCurveAdv, API20_WDRCurveFull);
            break;
        case ENU_SpikeNR:
            retIP = IQ_API4(API20_NR_DeSpike, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_DM:
            retIP = IQ_API4(API20_DM, API20_FCOLOR, API20_NONE, API20_NONE);
            break;
        case ENU_CCM:
            retIP = IQ_API4(API20_CCM, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_HSV:
            retIP = IQ_API4(API20_HSV, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_GAMA_C2A_ISP:
            retIP = IQ_API4(API20_GMA, API20_BRI, API20_LIG, API20_CST);
            break;
        case ENU_R2Y:
            retIP = IQ_API4(API20_R2Y, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_NLM:
            retIP = IQ_API4(API20_NR_NLM, API20_NR_3D, API20_NONE, API20_NONE);
            break;
        case ENU_XNR:
            retIP = IQ_API4(API20_XNR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_YEE:
            retIP = IQ_API4(API20_SHP, API20_SHP_EX, API20_NONE, API20_NONE);
            break;
        case ENU_SIIR:
            retIP = IQ_API4(API20_SIIR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_ACLUT:
            retIP = IQ_API4(API20_SHP, API20_NR_3D, API20_NONE, API20_NONE);
            break;
        case ENU_PFC:
            retIP = IQ_API4(API20_PFC, API20_PFC_EX, API20_NONE, API20_NONE);
            break;
        case ENU_GNR:
            retIP = IQ_API4(API20_GNR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_UVM:
            retIP = IQ_API4(API20_SIIR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_ADJUV:
            retIP = IQ_API4(API20_SAT, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_MXNR:
            retIP = IQ_API4(API20_MXNR, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_YUVGAMA:
            retIP = IQ_API4(API20_YUVGMA, API20_DEFOG, API20_NONE, API20_NONE);
            break;
        case ENU_YCUVM10:
            retIP = IQ_API4(API20_SAT, API20_CTG, API20_NONE, API20_NONE);
            break;
        case ENU_COLORTRANS:
            retIP = IQ_API4(API20_COLORTRANS, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_EFFECT:
            retIP = IQ_API4(API20_EFFECT, API20_NONE, API20_NONE, API20_NONE);
            break;
        case ENU_DUMMY:
            retIP = IQ_API4(API20_DUMMY, API20_DUMMY_EX, API20_NONE, API20_NONE);
            break;
        default:
            retIP = 0xFFFFFFFF;
            break;
    }

    return retIP;
}

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr)
{
    IQAPI20_t *api20 = &handle->IQAPI20;
    MS_U8 bEnable;
    MS_U8 EFTbEnable;
    MS_S32 i;

    switch (omxind)
    {
        case API20_FPN:
            bEnable = api20->FPN.bEnable;
            break;
        case API20_CCM:
            bEnable = api20->CCM.bEnable;
            break;
        case API20_SAT:
            bEnable = api20->SAT.bEnable;
            break;
        case API20_OBC:
            bEnable = api20->OBC.bEnable;
            break;
        case API20_OBC_P1:
            bEnable = api20->OBC_P1.bEnable;
            break;
        case API20_FCOLOR:
            bEnable = api20->FCOLOR.bEnable;
            break;
        case API20_CR:
            bEnable = api20->CR.bEnable;
            break;
        case API20_NR_DeSpike:
            bEnable = api20->NRDeSpike.bEnable;
            break;
        case API20_SHP:
            bEnable = api20->SHP.bEnable;
            break;
        case API20_NR_3D:
            bEnable = api20->NR3D.bEnable;
            break;
        case API20_BRI:
            bEnable = api20->BRI.bEnable;
            break;
        case API20_LIG:
            bEnable = api20->LIG.bEnable;
            break;
        case API20_CST:
            bEnable = api20->CST.bEnable;
            break;
        case API20_GMA:
            EFTbEnable = (api20->BRI.bEnable || api20->LIG.bEnable || api20->CST.bEnable);
            if (EFTbEnable)
            {
                bEnable = 1;
            }
            else
            {
                bEnable = api20->GMA.bEnable;
            }
            break;
        case API20_CTG:
            bEnable = api20->CTG.bEnable;
            break;
        case API20_NR_NLM:
            bEnable = api20->NRNlm.bEnable;
            break;
        case API20_DEFOG:
            bEnable = api20->DEFOG.bEnable;
            break;
        case API20_DPC:
            bEnable = api20->DPC.bEnable;
            break;
        case API20_HSV:
            bEnable = api20->HSV.bEnable;
            break;
        case API20_WDR_LOC:
            bEnable = api20->WDR.bEnable;
            break;
        case API20_RGBIR:
            bEnable = api20->RGBIR.bEnable;
            break;
        case API20_YUVGMA:
            bEnable = api20->YUVGMA.bEnable;
            break;
        case API20_COLORTRANS:
            bEnable = api20->COLORTRANS.bEnable;
            break;
        case API20_HDR:
            bEnable = api20->HDR.bEnable;
            break;
        case API20_EFFECT:
            bEnable = api20->EFFECT.bEnable;
            break;
        case API20_PFC:
            bEnable = api20->PFC.bEnable;
            break;
        case API20_SIIR:
            bEnable = api20->SIIR.bEnable;
            break;
        case API20_DM:
            bEnable = api20->DM.bEnable;
            break;
        case API20_NR_3D_P1:
            bEnable = api20->NR3D_P1.bEnable;
            break;
        case API20_WDRCurveAdv:
            bEnable = api20->WDRCurveAdv.bEnable;
            break;
        case API20_MXNR:
            bEnable = api20->MXNR.bEnable;
            break;
        case API20_R2Y:
            bEnable = api20->R2Y.bEnable;
            break;
        case API20_LSC:
            bEnable = api20->LSC.bEnable;
            break;
        case API20_LSC_CTRL:
            bEnable = api20->LSC_CTRL.bEnable;
            break;
        case API20_ALSC:
            bEnable = api20->ALSC.bEnable;
            break;
        case API20_ALSC_CTRL:
            bEnable = api20->ALSC_CTRL.bEnable;
            break;
        case API20_DPC_CLUSTER:
            bEnable = api20->DPC_CLUSTER.bEnable;
            break;
        case API20_PFC_EX:
            bEnable = api20->PFC_EX.bEnable;
            break;
        case API20_HDR_EX:
            bEnable = api20->HDR_EX.bEnable;
            break;
        case API20_SHP_EX:
            bEnable = api20->SHP_EX.bEnable;
            break;
        case API20_NR_3D_EX:
            bEnable = api20->NR3D_EX.bEnable;
            break;
        case API20_GNR:
            bEnable = api20->GNR.bEnable;
            break;
        case API20_DUMMY:
            bEnable = api20->DUMMY.bEnable;
            break;
        case API20_DUMMY_EX:
            bEnable = api20->DUMMY_EX.bEnable;
            break;
        case API20_WDRCurveFull:
            bEnable = 0;
            for (i = 0; i < 3; i++)
            {
                if ((MS_U8)api20->WDRCurveFull.bEnable[i])
                {
                    bEnable = 1;
                    break;
                }
            }
            break;
        case API20_ADAPTIVE_GMA:
            bEnable = api20->ADAPT_GMA.bEnable;
            break;
        case API20_XNR:
            bEnable = api20->XNR.bEnable;
            break;
        case API20_TEMP:
            bEnable = api20->TEMP.bEnable;
            break;
        default:
            bEnable = 0;
            break;
    }

    if (handle->uIQapi_reset == omxind)
    {
        bEnable = 0;
    }
    else if (handle->uIQapi_reset == API20_MAX)
    {
        bEnable = 0;
    }
    handle->doAPIen[omxind] = (IQ_EN)bEnable;

    return bEnable;
}

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle)
{
}

MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2)
{
    int i, j;

    for (i = 0; i < API20_MAX; i++)
    {
        handle2->APITrigger.APICHK[i] = 0;
        handle2->BYPASS.BypassCHK[i] = 0;
    }

    memcpy(handle1->iq_api20.IQ_DM, handle1->iq.IQ_DM, sizeof(handle1->iq_api20.IQ_DM));
    handle2->DM.bEnable = SS_FALSE;
    handle2->DM.enOpType = SS_OP_TYP_AUTO;
    handle2->DM.stManual.stParaAPI.u8DbgMode = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DBG_MODE);
    handle2->DM.stManual.stParaAPI.u8IsoTh = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_ISO_TH);
    handle2->DM.stManual.stParaAPI.u8GradientTh = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_GRADIENT_THRD);
    handle2->DM.stManual.stParaAPI.bSmoEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_EN);
    handle2->DM.stManual.stParaAPI.u8SmoRange = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_RANGE);
    handle2->DM.stManual.stParaAPI.u8SmoStrength = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_STR);
    handle2->DM.stManual.stParaAPI.bDtlEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_HDTL_EN);
    handle2->DM.stManual.stParaAPI.bDtlBypassColorCheck = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_BYPASS_COLORCHECK);
    handle2->DM.stManual.stParaAPI.u8DtlColorRatio = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_COLOR_RATIO);
    handle2->DM.stManual.stParaAPI.u8DtlColorOft = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_COLOR_OFT);
    handle2->DM.stManual.stParaAPI.u8DtlHScale = 4;
    handle2->DM.stManual.stParaAPI.u8DtlMScale = 4;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DM.stAuto.stParaAPI[i].u8DbgMode = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DBG_MODE);
        handle2->DM.stAuto.stParaAPI[i].u8IsoTh = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_ISO_TH);
        handle2->DM.stAuto.stParaAPI[i].u8GradientTh = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_GRADIENT_THRD);
        handle2->DM.stAuto.stParaAPI[i].bSmoEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_EN);
        handle2->DM.stAuto.stParaAPI[i].u8SmoRange = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_RANGE);
        handle2->DM.stAuto.stParaAPI[i].u8SmoStrength = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_STR);
        handle2->DM.stAuto.stParaAPI[i].bDtlEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_HDTL_EN);
        handle2->DM.stAuto.stParaAPI[i].bDtlBypassColorCheck = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_BYPASS_COLORCHECK);
        handle2->DM.stAuto.stParaAPI[i].u8DtlColorRatio = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_COLOR_RATIO);
        handle2->DM.stAuto.stParaAPI[i].u8DtlColorOft = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_COLOR_OFT);
        handle2->DM.stAuto.stParaAPI[i].u8DtlHScale = 4;
        handle2->DM.stAuto.stParaAPI[i].u8DtlMScale = 4;
    }

    memcpy(handle1->iq_api20.IQ_PFC, handle1->iq.IQ_PFC, sizeof(handle1->iq_api20.IQ_PFC));
    handle2->PFC.bEnable = SS_FALSE;
    handle2->PFC.enOpType = SS_OP_TYP_AUTO;
    handle2->PFC.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_GBL_STR);
    handle2->PFC.stManual.stParaAPI.u8UStrength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_U_STR);
    handle2->PFC.stManual.stParaAPI.u8VStrength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_V_STR);
    memcpy(handle2->PFC.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_PFC, IQ_PFC_DY_SIGMA_Y_W), sizeof(handle2->PFC.stManual.stParaAPI.u8StrengthByY));
    handle2->PFC.stManual.stParaAPI.u8FlatProtect = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_CLIP_OFFSET);
    handle2->PFC.stManual.stParaAPI.u8SatByY[0] = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_YTH_ADD + 2);
    handle2->PFC.stManual.stParaAPI.u8SatByY[1] = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_YTH_SAT + 2);
    handle2->PFC.stManual.stParaAPI.u8SatSrcSel = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_GSAT_SWITCH);
    memcpy(handle2->PFC.stManual.stParaAPI.u8StrengthByContrast, IQCFG_PTR(handle1->iq_sub.IQ_PFC, IQ_PFC_CNT_SIGMA_Y_W), sizeof(handle2->PFC.stManual.stParaAPI.u8StrengthByContrast));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->PFC.stAuto.stParaAPI[i].u8Strength = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_GBL_STR);
        handle2->PFC.stAuto.stParaAPI[i].u8UStrength = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_U_STR);
        handle2->PFC.stAuto.stParaAPI[i].u8VStrength = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_V_STR);
        memcpy(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByY, IQCFG_PTR(handle1->iq.IQ_PFC[i], IQ_PFC_DY_SIGMA_Y_W), sizeof(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByY));
        handle2->PFC.stAuto.stParaAPI[i].u8FlatProtect = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_CLIP_OFFSET);
        handle2->PFC.stAuto.stParaAPI[i].u8SatByY[0] = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_YTH_ADD + 2);
        handle2->PFC.stAuto.stParaAPI[i].u8SatByY[1] = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_YTH_SAT + 2);
        handle2->PFC.stAuto.stParaAPI[i].u8SatSrcSel = IQCFG_U8(handle1->iq.IQ_PFC[i], IQ_PFC_GSAT_SWITCH);
        memcpy(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByContrast, IQCFG_PTR(handle1->iq.IQ_PFC[i], IQ_PFC_CNT_SIGMA_Y_W), sizeof(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByContrast));
    }
    handle2->PFC.bEnable = SS_FALSE;
    handle2->PFC_EX.stManual.stParaAPI.bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_DBG_EN);
    handle2->PFC_EX.stManual.stParaAPI.bGSkipEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_G_SKIP);
    handle2->PFC_EX.stManual.stParaAPI.u8SatMaskSel = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_SKIP_X);
    handle2->PFC_EX.stManual.stParaAPI.bSatAmpEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_SAT_AMP_EN);
    memcpy(handle2->PFC_EX.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_PFC, IQ_PFC_HUE_STR), sizeof(handle2->PFC_EX.stManual.stParaAPI.u8StrengthByHue));

    memcpy(handle1->iq_api20.IQ_NR3D, handle1->iq.IQ_NR3D, sizeof(handle1->iq_api20.IQ_NR3D));
    handle2->NR3D.bEnable = SS_FALSE;
    handle2->NR3D.enOpType = SS_OP_TYP_AUTO;
    handle2->NR3D.stManual.stParaAPI.u8MdThd = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K1);
    handle2->NR3D.stManual.stParaAPI.u16MdGain = IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K2);
    handle2->NR3D.stManual.stParaAPI.u8TfStr = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_STR);
    handle2->NR3D.stManual.stParaAPI.u8TfStrEx = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_STR_FIR);
    for (j = 0; j < 16; j++)
{
    handle2->NR3D.stManual.stParaAPI.u8MdThdByY[j] = 64;
    handle2->NR3D.stManual.stParaAPI.u8MdGainByY[j] = 64;
}
    memcpy(handle2->NR3D.stManual.stParaAPI.u8M2SLut, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_HISTW_LUT_M2S), sizeof(handle2->NR3D.stManual.stParaAPI.u8M2SLut));
    memcpy(handle2->NR3D.stManual.stParaAPI.u16TfLut, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_LUT), sizeof(handle2->NR3D.stManual.stParaAPI.u16TfLut));
    for (j = 0; j < 16; j++)
{
    handle2->NR3D.stManual.stParaAPI.u8YSfBlendLut[j] = 16 - IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_IIR_BLENDING_W + j);
}
    handle2->NR3D.stManual.stParaAPI.u8YSfBlendOffset = IQ_MINMAX(IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_IIR_BLENDING_WB_W) - IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_IIR_BLENDING_W), 0, 16);
    memcpy(handle2->NR3D.stManual.stParaAPI.u8MotHistDelayByDiff, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_HIST_UPDATE_PERIOD), sizeof(handle2->NR3D.stManual.stParaAPI.u8MotHistDelayByDiff));
    handle2->NR3D.stManual.stParaAPI.u16DeDotDiffOffset = IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_DIFF_BLUR_DF_OFST);
    handle2->NR3D.stManual.stParaAPI.u8DeDotDiffShift = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_DIFF_BLUR_DF_SFT);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->NR3D.stAuto.stParaAPI[i].u8MdThd = (MI_U8)IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K1);
        handle2->NR3D.stAuto.stParaAPI[i].u16MdGain = IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K2);
        handle2->NR3D.stAuto.stParaAPI[i].u8TfStr = IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_STR);
        handle2->NR3D.stAuto.stParaAPI[i].u8TfStrEx = IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_STR_FIR);
        for (j = 0; j < 16; j++)
        {
            handle2->NR3D.stAuto.stParaAPI[i].u8MdThdByY[j] = 64;
            handle2->NR3D.stAuto.stParaAPI[i].u8MdGainByY[j] = 64;
        }
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u8M2SLut, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_HISTW_LUT_M2S), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u8M2SLut));
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u16TfLut, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_LUT), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u16TfLut));
        for (j = 0; j < 16; j++)
        {
            handle2->NR3D.stAuto.stParaAPI[i].u8YSfBlendLut[j] = 16 - IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_IIR_BLENDING_W + j);
        }
        handle2->NR3D.stAuto.stParaAPI[i].u8YSfBlendOffset = IQ_MINMAX(IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_IIR_BLENDING_WB_W) - IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_IIR_BLENDING_W), 0, 16);
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u8MotHistDelayByDiff, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_HIST_UPDATE_PERIOD), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u8MotHistDelayByDiff));
        handle2->NR3D.stAuto.stParaAPI[i].u16DeDotDiffOffset = IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_DIFF_BLUR_DF_OFST);
        handle2->NR3D.stAuto.stParaAPI[i].u8DeDotDiffShift = IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_DIFF_BLUR_DF_SFT);
    }
    handle2->NR3D_EX.bEnable = SS_FALSE;
    handle2->NR3D_EX.stManual.stParaAPI.bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_DBG_EN);
    handle2->NR3D_EX.stManual.stParaAPI.u8WinSizeSel = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SAD_H_SEL);
    handle2->NR3D_EX.stManual.stParaAPI.u8MotHistMapSel = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_HIST_MOT_MAP_SW);
    handle2->NR3D_EX.stManual.stParaAPI.bAREn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_ALPHA_REFINE_ENABLE);
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8ARLumaTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_AR_LUMA_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8ARLumaTh));
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8ARMotTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_AR_MOT_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8ARMotTh));
    handle2->NR3D_EX.stManual.stParaAPI.bPREn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_PR_EN);
    handle2->NR3D_EX.stManual.stParaAPI.u16PRDiffTh = IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_PR_PFC_DIFF_TH);
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8PRRatioConf, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_PR_RATIO_CONF), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8PRRatioConf));
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8PRContrastTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_PR_CONTRAST_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8PRContrastTh));
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8PRMotTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_PR_MOT_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8PRMotTh));

    memcpy(handle1->iq_api20.IQ_SIIR, handle1->iq.IQ_SIIR, sizeof(handle1->iq_api20.IQ_SIIR));
    memcpy(handle1->iq_api20.IQ_UVM, handle1->iq.IQ_UVM, sizeof(handle1->iq_api20.IQ_UVM));
    handle2->SIIR.bEnable = SS_FALSE;
    handle2->SIIR.enOpType = SS_OP_TYP_AUTO;
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_WEIGHT_Y_Y), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByY));
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByYEdge, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_KER_DYLIM), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByYEdge));
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByCEdge, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_WEIGHT_Y_CB), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByCEdge));
    handle2->SIIR.stManual.stParaAPI.u8MaxStrength = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_SIGMAX_X);
    for (j = 0; j < 16; j++)
    {
        handle2->SIIR.stManual.stParaAPI.u8StrengthByMot[j] = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_KER_MOTLIM + 15 - j);
    }
    handle2->SIIR.stManual.stParaAPI.u8MotionClip = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_MOTION_CLIP);
    handle2->SIIR.stManual.stParaAPI.u8MotionColorRecover = 255;
    handle2->SIIR.stManual.stParaAPI.u8MotionColorReduce = ((128 - IQCFG_U8(handle1->iq_sub.IQ_UVM, IQ_UVM_DESAT_BYMOT)) * 255) / 128;
    handle2->SIIR.stManual.stParaAPI.u8PreStrength = IQCFG_U8(handle1->iq_sub.IQ_UVM, IQ_UVM_STRENGTH);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        memcpy(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByY, IQCFG_PTR(handle1->iq.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_Y), sizeof(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByY));
        memcpy(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByYEdge, IQCFG_PTR(handle1->iq.IQ_SIIR[i], IQ_SIIR_KER_DYLIM), sizeof(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByYEdge));
        memcpy(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByCEdge, IQCFG_PTR(handle1->iq.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CB), sizeof(handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByCEdge));
        handle2->SIIR.stAuto.stParaAPI[i].u8MaxStrength = IQCFG_U8(handle1->iq.IQ_SIIR[i], IQ_SIIR_SIGMAX_X);
        for (j = 0; j < 16; j++)
        {
            handle2->SIIR.stAuto.stParaAPI[i].u8StrengthByMot[j] = IQCFG_U8(handle1->iq.IQ_SIIR[i], IQ_SIIR_KER_MOTLIM + 15 - j);
        }
        handle2->SIIR.stAuto.stParaAPI[i].u8MotionClip = IQCFG_U8(handle1->iq.IQ_SIIR[i], IQ_SIIR_MOTION_CLIP);
        handle2->SIIR.stAuto.stParaAPI[i].u8MotionColorRecover = 255;
        handle2->SIIR.stAuto.stParaAPI[i].u8MotionColorReduce = ((128 - IQCFG_U8(handle1->iq.IQ_UVM[i], IQ_UVM_DESAT_BYMOT)) * 255) / 128;
        handle2->SIIR.stAuto.stParaAPI[i].u8PreStrength = IQCFG_U8(handle1->iq.IQ_UVM[i], IQ_UVM_STRENGTH);
    }

    memcpy(handle1->iq_api20.IQ_XNR, handle1->iq.IQ_XNR, sizeof(handle1->iq_api20.IQ_XNR));
    handle2->XNR.bEnable = SS_FALSE;
    handle2->XNR.enOpType = SS_OP_TYP_AUTO;
    handle2->XNR.stManual.stParaAPI.bDbgEn = SS_FALSE;
    handle2->XNR.stManual.stParaAPI.u16Strength = 256 - IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_BLEND);
    handle2->XNR.stManual.stParaAPI.u8MotionEnhance[0] = IQCFG_U8(handle1->iq_sub.IQ_XNR, IQ_XNR_MOT_Y_TH_INC);
    handle2->XNR.stManual.stParaAPI.u8MotionEnhance[1] = IQCFG_U8(handle1->iq_sub.IQ_XNR, IQ_XNR_MOT_U_TH_INC);
    handle2->XNR.stManual.stParaAPI.u16MaskGenTh = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_DW_TH_U);
    handle2->XNR.stManual.stParaAPI.u16MeanFilterTh[0] = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_MEAN_YTH);
    handle2->XNR.stManual.stParaAPI.u16MeanFilterTh[1] = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_MEAN_UTH);
    handle2->XNR.stManual.stParaAPI.u16MedianFilterTh[0] = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_MED_YTH);
    handle2->XNR.stManual.stParaAPI.u16MedianFilterTh[1] = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_MED_UTH);
    handle2->XNR.stManual.stParaAPI.u16BlendTh = IQCFG_U16(handle1->iq_sub.IQ_XNR, IQ_XNR_DUV_LW);
    handle2->XNR.stManual.stParaAPI.u8BlendGap = IQCFG_U8(handle1->iq_sub.IQ_XNR, IQ_XNR_DUV_GAP);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->XNR.stAuto.stParaAPI[i].bDbgEn = SS_FALSE;
        handle2->XNR.stAuto.stParaAPI[i].u16Strength = 256 - IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_BLEND);
        handle2->XNR.stAuto.stParaAPI[i].u8MotionEnhance[0] = IQCFG_U8(handle1->iq.IQ_XNR[i], IQ_XNR_MOT_Y_TH_INC);
        handle2->XNR.stAuto.stParaAPI[i].u8MotionEnhance[1] = IQCFG_U8(handle1->iq.IQ_XNR[i], IQ_XNR_MOT_U_TH_INC);
        handle2->XNR.stAuto.stParaAPI[i].u16MaskGenTh = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_DW_TH_U);
        handle2->XNR.stAuto.stParaAPI[i].u16MeanFilterTh[0] = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_MEAN_YTH);
        handle2->XNR.stAuto.stParaAPI[i].u16MeanFilterTh[1] = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_MEAN_UTH);
        handle2->XNR.stAuto.stParaAPI[i].u16MedianFilterTh[0] = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_MED_YTH);
        handle2->XNR.stAuto.stParaAPI[i].u16MedianFilterTh[1] = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_MED_UTH);
        handle2->XNR.stAuto.stParaAPI[i].u16BlendTh = IQCFG_U16(handle1->iq.IQ_XNR[i], IQ_XNR_DUV_LW);
        handle2->XNR.stAuto.stParaAPI[i].u8BlendGap = IQCFG_U8(handle1->iq.IQ_XNR[i], IQ_XNR_DUV_GAP);
    }

    memcpy(handle1->iq_api20.IQ_MXNR, handle1->iq.IQ_MXNR, sizeof(handle1->iq_api20.IQ_MXNR));
    handle2->MXNR.bEnable = SS_FALSE;
    handle2->MXNR.enOpType = SS_OP_TYP_AUTO;
    handle2->MXNR.stManual.stParaAPI.u8MatchRatio = 31 - IQCFG_U8(handle1->iq_sub.IQ_MXNR, IQ_MXNR_MATCH_CNT);
    handle2->MXNR.stManual.stParaAPI.u16UvTh = IQCFG_U16(handle1->iq_sub.IQ_MXNR, IQ_MXNR_UTH);
    for (j = 0; j < 6; j++)
{
    handle2->MXNR.stManual.stParaAPI.u16StrengthByCEdge[j] = 511 - IQCFG_U16A(handle1->iq_sub.IQ_MXNR, IQ_MXNR_WEI_Y, j);
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->MXNR.stAuto.stParaAPI[i].u8MatchRatio = 31 - IQCFG_U8(handle1->iq.IQ_MXNR[i], IQ_MXNR_MATCH_CNT);
        handle2->MXNR.stAuto.stParaAPI[i].u16UvTh = IQCFG_U16(handle1->iq.IQ_MXNR[i], IQ_MXNR_UTH);
        for (j = 0; j < 6; j++)
        {
            handle2->MXNR.stAuto.stParaAPI[i].u16StrengthByCEdge[j] = 511 - IQCFG_U16A(handle1->iq.IQ_MXNR[i], IQ_MXNR_WEI_Y, j);
        }
    }

    memcpy(handle1->iq_api20.IQ_YUVGAMA, handle1->iq.IQ_YUVGAMA, sizeof(handle1->iq_api20.IQ_YUVGAMA));
    handle2->YUVGMA.bEnable = SS_FALSE;
    handle2->YUVGMA.enOpType = SS_OP_TYP_AUTO;
    for (j = 0; j < 256; j++)
{
    handle2->YUVGMA.stManual.stParaAPI.u16LutY[j] = IQCFG_U16A(handle1->iq_sub.IQ_YUVGAMA, IQ_YUVGAMA_LUT_Y, j);
    if (j < 128)
    {
        handle2->YUVGMA.stManual.stParaAPI.u16LutU[j] = IQCFG_U16A(handle1->iq_sub.IQ_YUVGAMA, IQ_YUVGAMA_LUT_U, j);
        handle2->YUVGMA.stManual.stParaAPI.u16LutV[j] = IQCFG_U16A(handle1->iq_sub.IQ_YUVGAMA, IQ_YUVGAMA_LUT_V, j);
    }
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 256; j++)
        {
            handle2->YUVGMA.stAuto.stParaAPI[i].u16LutY[j] = IQCFG_U16A(handle1->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y, j);
            if (j < 128)
            {
                handle2->YUVGMA.stAuto.stParaAPI[i].u16LutU[j] = IQCFG_U16A(handle1->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_U, j);
                handle2->YUVGMA.stAuto.stParaAPI[i].u16LutV[j] = IQCFG_U16A(handle1->iq.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_V, j);
            }
        }
    }

    memcpy(handle1->iq_api20.IQ_SpikeNR, handle1->iq.IQ_SpikeNR, sizeof(handle1->iq_api20.IQ_SpikeNR));
    handle2->NRDeSpike.bEnable = SS_FALSE;
    handle2->NRDeSpike.enOpType = SS_OP_TYP_AUTO;
    handle2->NRDeSpike.stManual.stParaAPI.u8BlendRatio = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_NR_COEF);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCenterNeighbor = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_D_11_21_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthMeanStd = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_YP_22_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCornerCross = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_D_31_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainMeanStd = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD_1);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainCenterNeighbor = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD_2);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffThdCornerCross = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD);
    memcpy(handle2->NRDeSpike.stManual.stParaAPI.u16BlendLut, IQCFG_PTR(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_BLEND_OUT), sizeof(handle2->NRDeSpike.stManual.stParaAPI.u16BlendLut));
    memcpy(handle2->NRDeSpike.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_Y_LUT), sizeof(handle2->NRDeSpike.stManual.stParaAPI.u8StrengthByY));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8BlendRatio = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_NR_COEF);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthCenterNeighbor = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_D_11_21_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthMeanStd = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_YP_22_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthCornerCross = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_D_31_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffGainMeanStd = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_1);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffGainCenterNeighbor = (MI_U8)IQCFG_U16(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_2);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffThdCornerCross = (MI_U8)IQCFG_U16(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD);
        memcpy(handle2->NRDeSpike.stAuto.stParaAPI[i].u16BlendLut, IQCFG_PTR(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_BLEND_OUT), sizeof(handle2->NRDeSpike.stAuto.stParaAPI[i].u16BlendLut));
        memcpy(handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthByY, IQCFG_PTR(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_Y_LUT), sizeof(handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthByY));
    }

    memcpy(handle1->iq_api20.IQ_CCM, handle1->iq.IQ_CCM, sizeof(handle1->iq_api20.IQ_CCM));
    handle2->CCM.bEnable = SS_FALSE;
    handle2->CCM.enOpType = SS_OP_TYP_AUTO;
    for (j = 0; j < 9; j++)
    {
        handle2->CCM.stManual.u16CCM[j + j / 3] = IQCFG_U16A(handle1->iq.IQ_CCM[2], IQ_CCM_COEFF, j);
    }
    handle2->CCM.stManual.u8CCMSat = 100;
    handle2->CCM.stAuto.bISOActEn = SS_FALSE;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 9; j++)
        {
            handle2->CCM.stAuto.stParaAPI[i].u16CCM[j + j / 3] = IQCFG_U16A(handle1->iq.IQ_CCM[i], IQ_CCM_COEFF, j);
        }
        handle2->CCM.stAuto.stParaAPI[i].u16CCTthr = IQCFG_U16A(handle1->iq.IQ_CCM[0], IQ_CCM_CCT_THR, i);
        handle2->CCM.stAuto.stParaAPI[i].u8CCMSat = 100;
    }

    {
        MS_U16 u16CCM_Coef;
        MS_S16 s16CCM_Sum = 0;

        for (i = 0; i < ISO_INDMAX; i++)
        {
            for (j = 0; j < 12; j++)
            {
                if (j % 4 == 3)
                {
                    handle2->CCM.stAuto.stParaAPI[i].u16CCM[j] = s16CCM_Sum;
                    s16CCM_Sum = 0;
                }
                else
                {
                    u16CCM_Coef = handle2->CCM.stAuto.stParaAPI[i].u16CCM[j];
                    if (u16CCM_Coef > 0xFFF)
                    {
                        s16CCM_Sum += (MS_S16)u16CCM_Coef - 0x2000;
                    }
                    else
                    {
                        s16CCM_Sum += (MS_S16)u16CCM_Coef;
                    }
                }
            }
        }
        for (j = 0; j < 12; j++)
        {
            if (j % 4 == 3)
            {
                handle2->CCM.stManual.u16CCM[j] = s16CCM_Sum;
                s16CCM_Sum = 0;
            }
            else
            {
                u16CCM_Coef = handle2->CCM.stManual.u16CCM[j];
                if (u16CCM_Coef > 0xFFF)
                {
                    s16CCM_Sum += (MS_S16)u16CCM_Coef - 0x2000;
                }
                else
                {
                    s16CCM_Sum += (MS_S16)u16CCM_Coef;
                }
            }
        }
    }

    memcpy(handle1->iq_api20.IQ_YCUVM10, handle1->iq.IQ_YCUVM10, sizeof(handle1->iq_api20.IQ_YCUVM10));
    memcpy(handle1->iq_api20.IQ_ADJUV, handle1->iq.IQ_ADJUV, sizeof(handle1->iq_api20.IQ_ADJUV));
    handle2->SAT.bEnable = SS_FALSE;
    handle2->SAT.enOpType = SS_OP_TYP_AUTO;
    handle2->SAT.stManual.stParaAPI.u8SatAllStr = IQCFG_U8(handle1->iq_sub.IQ_YCUVM10, IQ_UVM10_M);
    handle2->SAT.stManual.stParaAPI.u8SatCoring = IQCFG_U8(handle1->iq_sub.IQ_ADJUV, IQ_ADJUV_CORING_UV_BY_UV);
    memcpy(handle2->SAT.stManual.stParaAPI.u8SatByYSFTAdv, IQCFG_PTR(handle1->iq_sub.IQ_ADJUV, IQ_ADJUV_UV_BY_Y_SFT_X), sizeof(handle2->SAT.stManual.stParaAPI.u8SatByYSFTAdv));
    memcpy(handle2->SAT.stManual.stParaAPI.u8SatByYLUTAdv, IQCFG_PTR(handle1->iq_sub.IQ_ADJUV, IQ_ADJUV_U_BY_Y_TBL_Y), sizeof(handle2->SAT.stManual.stParaAPI.u8SatByYLUTAdv));
    memcpy(handle2->SAT.stManual.stParaAPI.u8SatBySSFTAdv, IQCFG_PTR(handle1->iq_sub.IQ_ADJUV, IQ_ADJUV_UV_BY_UV_SHT_X), sizeof(handle2->SAT.stManual.stParaAPI.u8SatBySSFTAdv));
    memcpy(handle2->SAT.stManual.stParaAPI.u8SatBySLUTAdv, IQCFG_PTR(handle1->iq_sub.IQ_ADJUV, IQ_ADJUV_U_BY_UV_TBL_Y), sizeof(handle2->SAT.stManual.stParaAPI.u8SatBySLUTAdv));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->SAT.stAuto.stParaAPI[i].u8SatAllStr = IQCFG_U8(handle1->iq.IQ_YCUVM10[i], IQ_UVM10_M);
        handle2->SAT.stAuto.stParaAPI[i].u8SatCoring = IQCFG_U8(handle1->iq.IQ_ADJUV[i], IQ_ADJUV_CORING_UV_BY_UV);
        memcpy(handle2->SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv, IQCFG_PTR(handle1->iq.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_SFT_X), sizeof(handle2->SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv));
        memcpy(handle2->SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv, IQCFG_PTR(handle1->iq.IQ_ADJUV[i], IQ_ADJUV_U_BY_Y_TBL_Y), sizeof(handle2->SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv));
        memcpy(handle2->SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv, IQCFG_PTR(handle1->iq.IQ_ADJUV[i], IQ_ADJUV_UV_BY_UV_SHT_X), sizeof(handle2->SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv));
        memcpy(handle2->SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv, IQCFG_PTR(handle1->iq.IQ_ADJUV[i], IQ_ADJUV_U_BY_UV_TBL_Y), sizeof(handle2->SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv));
    }

    memcpy(handle1->iq_api20.IQ_OBC, handle1->iq.IQ_OBC, sizeof(handle1->iq_api20.IQ_OBC));
    handle2->OBC.bEnable = SS_FALSE;
    handle2->OBC.enOpType = SS_OP_TYP_AUTO;
    handle2->OBC.stManual.stParaAPI.u16ValR = IQCFG_U16(handle1->iq_sub.IQ_OBC, IQ_OBC_R_OFST);
    handle2->OBC.stManual.stParaAPI.u16ValGr = IQCFG_U16(handle1->iq_sub.IQ_OBC, IQ_OBC_GR_OFST);
    handle2->OBC.stManual.stParaAPI.u16ValGb = IQCFG_U16(handle1->iq_sub.IQ_OBC, IQ_OBC_GB_OFST);
    handle2->OBC.stManual.stParaAPI.u16ValB = IQCFG_U16(handle1->iq_sub.IQ_OBC, IQ_OBC_B_OFST);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->OBC.stAuto.stParaAPI[i].u16ValR = IQCFG_U16(handle1->iq.IQ_OBC[i], IQ_OBC_R_OFST);
        handle2->OBC.stAuto.stParaAPI[i].u16ValGr = IQCFG_U16(handle1->iq.IQ_OBC[i], IQ_OBC_GR_OFST);
        handle2->OBC.stAuto.stParaAPI[i].u16ValGb = IQCFG_U16(handle1->iq.IQ_OBC[i], IQ_OBC_GB_OFST);
        handle2->OBC.stAuto.stParaAPI[i].u16ValB = IQCFG_U16(handle1->iq.IQ_OBC[i], IQ_OBC_B_OFST);
    }

    memcpy(handle1->iq_api20.IQ_OBC_P1, handle1->iq.IQ_OBC_P1, sizeof(handle1->iq_api20.IQ_OBC_P1));
    handle2->OBC_P1.bEnable = SS_FALSE;
    handle2->OBC_P1.enOpType = SS_OP_TYP_AUTO;
    handle2->OBC_P1.stManual.stParaAPI.u16ValR = IQCFG_U16(handle1->iq_sub.IQ_OBC_P1, IQ_OBC_P1_R_OFST);
    handle2->OBC_P1.stManual.stParaAPI.u16ValGr = IQCFG_U16(handle1->iq_sub.IQ_OBC_P1, IQ_OBC_P1_GR_OFST);
    handle2->OBC_P1.stManual.stParaAPI.u16ValGb = IQCFG_U16(handle1->iq_sub.IQ_OBC_P1, IQ_OBC_P1_GB_OFST);
    handle2->OBC_P1.stManual.stParaAPI.u16ValB = IQCFG_U16(handle1->iq_sub.IQ_OBC_P1, IQ_OBC_P1_B_OFST);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->OBC_P1.stAuto.stParaAPI[i].u16ValR = IQCFG_U16(handle1->iq.IQ_OBC_P1[i], IQ_OBC_P1_R_OFST);
        handle2->OBC_P1.stAuto.stParaAPI[i].u16ValGr = IQCFG_U16(handle1->iq.IQ_OBC_P1[i], IQ_OBC_P1_GR_OFST);
        handle2->OBC_P1.stAuto.stParaAPI[i].u16ValGb = IQCFG_U16(handle1->iq.IQ_OBC_P1[i], IQ_OBC_P1_GB_OFST);
        handle2->OBC_P1.stAuto.stParaAPI[i].u16ValB = IQCFG_U16(handle1->iq.IQ_OBC_P1[i], IQ_OBC_P1_B_OFST);
    }

    handle2->FCOLOR.bEnable = SS_FALSE;
    handle2->FCOLOR.enOpType = SS_OP_TYP_AUTO;
    handle2->FCOLOR.stManual.stParaAPI.bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DBG_MODE);
    handle2->FCOLOR.stManual.stParaAPI.u8ColorSpaceSel = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_COLOR_SPACE_SEL);
    handle2->FCOLOR.stManual.stParaAPI.u8Preserve = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_PRESERVE);
    handle2->FCOLOR.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_STR);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->FCOLOR.stAuto.stParaAPI[i].bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DBG_MODE);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8ColorSpaceSel = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_COLOR_SPACE_SEL);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8Preserve = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_PRESERVE);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8Strength = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_STR);
    }

    memcpy(handle1->iq_api20.IQ_ANTICT, handle1->iq.IQ_ANTICT, sizeof(handle1->iq_api20.IQ_ANTICT));
    handle2->CR.bEnable = SS_FALSE;
    handle2->CR.enOpType = SS_OP_TYP_AUTO;
    handle2->CR.stManual.stParaAPI.u8Strength = 31 - IQCFG_U8(handle1->iq_sub.IQ_ANTICT, IQ_ANTICT_SFT);
    memcpy(handle2->CR.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_ANTICT, IQ_ANTICT_Y_LUT), sizeof(handle2->CR.stManual.stParaAPI.u8StrengthByY));
    handle2->CR.stManual.stParaAPI.u8Threshold = IQCFG_U8(handle1->iq_sub.IQ_ANTICT, IQ_ANTICT_TH);
    handle2->CR.stManual.stParaAPI.u16Offset = IQCFG_U16(handle1->iq_sub.IQ_ANTICT, IQ_ANTICT_TH_OFFSET);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->CR.stAuto.stParaAPI[i].u8Strength = 31 - IQCFG_U8(handle1->iq.IQ_ANTICT[i], IQ_ANTICT_SFT);
        memcpy(handle2->CR.stAuto.stParaAPI[i].u8StrengthByY, IQCFG_PTR(handle1->iq.IQ_ANTICT[i], IQ_ANTICT_Y_LUT), sizeof(handle2->CR.stAuto.stParaAPI[i].u8StrengthByY));
        handle2->CR.stAuto.stParaAPI[i].u8Threshold = IQCFG_U8(handle1->iq.IQ_ANTICT[i], IQ_ANTICT_TH);
        handle2->CR.stAuto.stParaAPI[i].u16Offset = IQCFG_U16(handle1->iq.IQ_ANTICT[i], IQ_ANTICT_TH_OFFSET);
    }

    handle2->BRI.bEnable = SS_FALSE;
    handle2->BRI.enOpType = SS_OP_TYP_AUTO;
    handle2->BRI.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->BRI.stAuto.stParaAPI[i].u32Lev = 50;
    }

    handle2->LIG.bEnable = SS_FALSE;
    handle2->LIG.enOpType = SS_OP_TYP_AUTO;
    handle2->LIG.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->LIG.stAuto.stParaAPI[i].u32Lev = 50;
    }

    handle2->CST.bEnable = SS_FALSE;
    handle2->CST.enOpType = SS_OP_TYP_AUTO;
    handle2->CST.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->CST.stAuto.stParaAPI[i].u32Lev = 50;
    }

    memcpy(handle1->iq_api20.IQ_GAMA_C2A_ISP, handle1->iq.IQ_GAMA_C2A_ISP, sizeof(handle1->iq_api20.IQ_GAMA_C2A_ISP));
    handle2->GMA.bEnable = SS_FALSE;
    handle2->GMA.enOpType = SS_OP_TYP_AUTO;
    for (j = 0; j < 256; j++)
{
    handle2->GMA.stManual.stParaAPI.u16LutR[j] = IQCFG_U16A(handle1->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_R, j);
    handle2->GMA.stManual.stParaAPI.u16LutG[j] = IQCFG_U16A(handle1->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_G, j);
    handle2->GMA.stManual.stParaAPI.u16LutB[j] = IQCFG_U16A(handle1->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_B, j);
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 256; j++)
        {
            handle2->GMA.stAuto.stParaAPI[i].u16LutR[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_R, j);
            handle2->GMA.stAuto.stParaAPI[i].u16LutG[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_G, j);
            handle2->GMA.stAuto.stParaAPI[i].u16LutB[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_B, j);
        }
    }
    for (j = 0; j < 256; j++)
    {
        handle2->ADAPT_GMA.bEnable = SS_FALSE;
        handle2->ADAPT_GMA.u16BTGamma[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
        handle2->ADAPT_GMA.u16DTGamma[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
    }

    handle2->CTG.bEnable = SS_FALSE;
    handle2->CTG_Flag.uEnable_pre = 0;
    handle2->CTG_Flag.uGrayToColor = 0;
    handle2->CTG_Flag.uColorToGray = 0;
    handle2->CTG_Flag.uKeepColor = 1;
    handle2->CTG_Flag.uKeepGray = 0;

    memcpy(handle1->iq_api20.IQ_BNR, handle1->iq.IQ_BNR, sizeof(handle1->iq_api20.IQ_BNR));
    handle2->NRNlm.bEnable = SS_FALSE;
    handle2->NRNlm.enOpType = SS_OP_TYP_AUTO;
    handle2->NRNlm.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_BNR, IQ_BNR_FILTER_STR);
    handle2->NRNlm.stManual.stParaAPI.u8KernelStr = IQCFG_U8(handle1->iq_sub.IQ_BNR, IQ_BNR_WEI_X);
    memcpy(handle2->NRNlm.stManual.stParaAPI.u8KernelStrByDiff, IQCFG_PTR(handle1->iq_sub.IQ_BNR, IQ_BNR_WEI_Y), sizeof(handle2->NRNlm.stManual.stParaAPI.u8KernelStrByDiff));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->NRNlm.stAuto.stParaAPI[i].u8Strength = IQCFG_U8(handle1->iq.IQ_BNR[i], IQ_BNR_FILTER_STR);
        handle2->NRNlm.stAuto.stParaAPI[i].u8KernelStr = IQCFG_U8(handle1->iq.IQ_BNR[i], IQ_BNR_WEI_X);
        memcpy(handle2->NRNlm.stAuto.stParaAPI[i].u8KernelStrByDiff, IQCFG_PTR(handle1->iq.IQ_BNR[i], IQ_BNR_WEI_Y), sizeof(handle2->NRNlm.stAuto.stParaAPI[i].u8KernelStrByDiff));
    }

    memcpy(handle1->iq_api20.IQ_GNR, handle1->iq.IQ_GNR, sizeof(handle1->iq_api20.IQ_GNR));
    handle2->GNR.bEnable = SS_FALSE;
    handle2->GNR.enOpType = SS_OP_TYP_AUTO;
    handle2->GNR.stManual.stParaAPI.u8DbgMode = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGE_DBG_EN);
    memcpy(handle2->GNR.stManual.stParaAPI.u16EdgeTh, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGT), sizeof(handle2->GNR.stManual.stParaAPI.u16EdgeTh));
    handle2->GNR.stManual.stParaAPI.u8SmoDeltaSft = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMOX);
    memcpy(handle2->GNR.stManual.stParaAPI.u16SmoDeltaTh, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_SMOT), sizeof(handle2->GNR.stManual.stParaAPI.u16SmoDeltaTh));
    memcpy(handle2->GNR.stManual.stParaAPI.u8SmoDeltaLut, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_SMOW), sizeof(handle2->GNR.stManual.stParaAPI.u8SmoDeltaLut));
    memcpy(handle2->GNR.stManual.stParaAPI.u8SmoByMot, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO_BY_MOT_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8SmoByMot));
    memcpy(handle2->GNR.stManual.stParaAPI.u16Strength, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_NRSTR), sizeof(handle2->GNR.stManual.stParaAPI.u16Strength));
    memcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_HUE_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8StrengthByHue));
    memcpy(handle2->GNR.stManual.stParaAPI.u8StrengthBySat, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_SAT_TH), sizeof(handle2->GNR.stManual.stParaAPI.u8StrengthBySat));
    memcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByMot, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_MOT_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8StrengthByMot));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->GNR.stAuto.stParaAPI[i].u8DbgMode = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_EDGE_DBG_EN);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u16EdgeTh, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_EDGT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u16EdgeTh));
        handle2->GNR.stAuto.stParaAPI[i].u8SmoDeltaSft = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMOX);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u16SmoDeltaTh, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_SMOT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u16SmoDeltaTh));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8SmoDeltaLut, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_SMOW), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8SmoDeltaLut));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8SmoByMot, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_SMO_BY_MOT_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8SmoByMot));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u16Strength, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_NRSTR), sizeof(handle2->GNR.stAuto.stParaAPI[i].u16Strength));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByHue, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_HUE_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByHue));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8StrengthBySat, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8StrengthBySat));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByMot, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_MOT_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByMot));
    }

    memcpy(handle1->iq_api20.IQ_HSV, handle1->iq.IQ_HSV, sizeof(handle1->iq_api20.IQ_HSV));
    handle2->HSV.bEnable = SS_FALSE;
    handle2->HSV.enOpType = SS_OP_TYP_AUTO;
    {
        MS_S16 tempHue;

        for (j = 0; j < 24; j++)
        {
            tempHue = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE + j);
            if (tempHue > 128)
            {
                tempHue = 128 - tempHue;
            }
            handle2->HSV.stManual.stParaAPI.s16HueLut[j] = tempHue;
            handle2->HSV.stManual.stParaAPI.u16SatLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT + j);
            handle2->HSV.stManual.stParaAPI.s16HueLut_ByIso[j] = 0;
            handle2->HSV.stManual.stParaAPI.u16SatLut_ByIso[j] = 64;
            handle2->HSV.stManual.stParaAPI.s16HueLut_ForUnitCCM[j] = 0;
            handle2->HSV.stManual.stParaAPI.u16SatLut_ForUnitCCM[j] = 64;
            handle2->HSV.stManual.stParaAPI.u8GlobalSat = 64;
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            for (j = 0; j < 24; j++)
            {
                tempHue = IQCFG_U8(handle1->iq.IQ_HSV[i], IQ_HSV_HUE + j);
                if (tempHue > 128)
                {
                    tempHue = 128 - tempHue;
                }
                handle2->HSV.stAuto.stParaAPI[i].s16HueLut[j] = tempHue;
                handle2->HSV.stAuto.stParaAPI[i].u16SatLut[j] = IQCFG_U8(handle1->iq.IQ_HSV[i], IQ_HSV_SAT + j);
                handle2->HSV.stAuto.stParaAPI[i].s16HueLut_ByIso[j] = 0;
                handle2->HSV.stAuto.stParaAPI[i].u16SatLut_ByIso[j] = 64;
                handle2->HSV.stAuto.stParaAPI[i].s16HueLut_ForUnitCCM[j] = 0;
                handle2->HSV.stAuto.stParaAPI[i].u16SatLut_ForUnitCCM[j] = 64;
                handle2->HSV.stAuto.stParaAPI[i].u8GlobalSat = 64;
            }
        }
    }
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle1->iq_api20.IQ_CCM_CCMSat[i] = 100;
        for (j = 0; j < 24; j++)
        {
            IQCFG_U8(handle1->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_HUE + j) = 0;
            IQCFG_U8(handle1->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_SAT + j) = 64;
        }
    }

    memcpy(handle1->iq_api20.IQ_YEE, handle1->iq.IQ_YEE, sizeof(handle1->iq_api20.IQ_YEE));
    handle2->SHP.bEnable = SS_FALSE;
    handle2->SHP.enOpType = SS_OP_TYP_AUTO;
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ALL_GAIN_H);
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ALL_GAIN_M);
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ALL_GAIN_ML);
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DIR_GAIN_H);
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DIR_GAIN_M);
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DIR_GAIN_ML);
    handle2->SHP.stManual.stParaAPI.u8PreCorUD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_ALL_H);
    handle2->SHP.stManual.stParaAPI.u8PreCorUD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_ALL_M);
    handle2->SHP.stManual.stParaAPI.u8PreCorUD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_ALL_ML);
    handle2->SHP.stManual.stParaAPI.u8PreCorD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_DIR_H);
    handle2->SHP.stManual.stParaAPI.u8PreCorD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_DIR_M);
    handle2->SHP.stManual.stParaAPI.u8PreCorD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_COR1_DIR_ML);
    memcpy(handle2->SHP.stManual.stParaAPI.u16MidRatioUDByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_MID_ALL_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u16MidRatioUDByMot));
    memcpy(handle2->SHP.stManual.stParaAPI.u16HighRatioUDByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_ALL_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u16HighRatioUDByMot));
    memcpy(handle2->SHP.stManual.stParaAPI.u16MidRatioDByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_MID_DIR_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u16MidRatioDByMot));
    memcpy(handle2->SHP.stManual.stParaAPI.u16HighRatioDByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_DIR_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u16HighRatioDByMot));
    handle2->SHP.stManual.stParaAPI.u16HighRatioUDByState[1] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_ALL, 0);
handle2->SHP.stManual.stParaAPI.u16HighRatioUDByState[0] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_ALL, 1);
handle2->SHP.stManual.stParaAPI.u16HighRatioUDByState[2] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_ALL, 2);
    handle2->SHP.stManual.stParaAPI.u16HighRatioDByState[1] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_DIR, 0);
handle2->SHP.stManual.stParaAPI.u16HighRatioDByState[0] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_DIR, 1);
handle2->SHP.stManual.stParaAPI.u16HighRatioDByState[2] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_HIGH_DIR, 2);
    for (j = 0; j < 16; j++)
{
    handle2->SHP.stManual.stParaAPI.u8DetailGainUDByMot[j] = IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_DTL_MOT_GAIN, j);
}
    memcpy(handle2->SHP.stManual.stParaAPI.u16DirRatioByState, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_LABELE_WEISTR), sizeof(handle2->SHP.stManual.stParaAPI.u16DirRatioByState));
    memcpy(handle2->SHP.stManual.stParaAPI.u8StdAdjByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_MOT_GAIN_STDV), sizeof(handle2->SHP.stManual.stParaAPI.u8StdAdjByMot));
    memcpy(handle2->SHP.stManual.stParaAPI.u8StdAdjByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDVY), sizeof(handle2->SHP.stManual.stParaAPI.u8StdAdjByY));
    memcpy(handle2->SHP.stManual.stParaAPI.u8GainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8GainByStd));
    memcpy(handle2->SHP.stManual.stParaAPI.u8CorByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_COR_P), sizeof(handle2->SHP.stManual.stParaAPI.u8CorByY));
    memcpy(handle2->SHP.stManual.stParaAPI.u8CorByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_COR_MOT_GAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8CorByMot));
    handle2->SHP.stManual.stParaAPI.u8OverShootGain = 64;
    handle2->SHP.stManual.stParaAPI.u8UnderShootGain = 64;
    memcpy(handle2->SHP.stManual.stParaAPI.u8SclByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_SCALE_P), sizeof(handle2->SHP.stManual.stParaAPI.u8SclByY));
    memcpy(handle2->SHP.stManual.stParaAPI.u16EdgeKillLut, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_P), sizeof(handle2->SHP.stManual.stParaAPI.u16EdgeKillLut));
    handle2->SHP.stManual.stParaAPI.u16OverShootLimit = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_OVERSHOOT_TH);
    handle2->SHP.stManual.stParaAPI.u16UnderShootLimit = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_UNDERSHOOT_TH);
    memcpy(handle2->SHP.stManual.stParaAPI.u8GainByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_GAIN_BYMOT), sizeof(handle2->SHP.stManual.stParaAPI.u8GainByMot));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ALL_GAIN_H);
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ALL_GAIN_M);
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ALL_GAIN_ML);
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DIR_GAIN_H);
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DIR_GAIN_M);
        handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DIR_GAIN_ML);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_ALL_H);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_ALL_M);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_ALL_ML);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_DIR_H);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_DIR_M);
        handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_COR1_DIR_ML);
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16MidRatioUDByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_MID_ALL_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16MidRatioUDByMot));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16HighRatioUDByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_ALL_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16HighRatioUDByMot));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16MidRatioDByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_MID_DIR_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16MidRatioDByMot));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16HighRatioDByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_DIR_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16HighRatioDByMot));
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioUDByState[1] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_ALL, 0);
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioUDByState[0] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_ALL, 1);
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioUDByState[2] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_ALL, 2);
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioDByState[1] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_DIR, 0);
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioDByState[0] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_DIR, 1);
        handle2->SHP.stAuto.stParaAPI[i].u16HighRatioDByState[2] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_HIGH_DIR, 2);
        for (j = 0; j < 16; j++)
        {
            handle2->SHP.stAuto.stParaAPI[i].u8DetailGainUDByMot[j] = IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_DTL_MOT_GAIN, j);
        }
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16DirRatioByState, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_LABELE_WEISTR), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16DirRatioByState));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StdAdjByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_MOT_GAIN_STDV), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StdAdjByMot));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StdAdjByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDVY), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StdAdjByY));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8GainByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8GainByStd));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8CorByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_COR_P), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8CorByY));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8CorByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_COR_MOT_GAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8CorByMot));
        handle2->SHP.stAuto.stParaAPI[i].u8OverShootGain = 64;
        handle2->SHP.stAuto.stParaAPI[i].u8UnderShootGain = 64;
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8SclByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_SCALE_P), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8SclByY));
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u16EdgeKillLut, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_P), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16EdgeKillLut));
        handle2->SHP.stAuto.stParaAPI[i].u16OverShootLimit = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_OVERSHOOT_TH);
        handle2->SHP.stAuto.stParaAPI[i].u16UnderShootLimit = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_UNDERSHOOT_TH);
        memcpy(handle2->SHP.stAuto.stParaAPI[i].u8GainByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8GainByMot));
    }

    handle2->SHP_EX.bEnable = SS_FALSE;
    handle2->SHP_EX.enOpType = SS_OP_TYP_AUTO;
    handle2->SHP_EX.stManual.stParaAPI.bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_DBG_EN);
    handle2->SHP_EX.stManual.stParaAPI.u8SmoNRFilterSel = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DNRSEL);
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u16SmoDiffThByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_SMOT), sizeof(handle2->SHP_EX.stManual.stParaAPI.u16SmoDiffThByY));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8SmoBlendByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_DN_RATIO), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8SmoBlendByStd));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8SmoBlendByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_MOT_NR_STR), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8SmoBlendByMot));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8SblLut, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_SBL_LUT_Y), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8SblLut));
    handle2->SHP_EX.stManual.stParaAPI.u8EdgeLabelSel = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_LABEL_SEL);
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByStdSft, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN_SFT_X), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8GainByStdSft));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8EdgeKillLutSft, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_SFT_X), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8EdgeKillLutSft));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_ADJBYHUE), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StrengthByHue));
    memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthBySat, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_SAT_TH), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StrengthBySat));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->SHP_EX.stAuto.stParaAPI[i].bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_EE_DBG_EN);
        handle2->SHP_EX.stAuto.stParaAPI[i].u8SmoNRFilterSel = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DNRSEL);
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u16SmoDiffThByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_SMOT), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u16SmoDiffThByY));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_DN_RATIO), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByStd));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_MOT_NR_STR), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8SmoBlendByMot));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8SblLut, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_SBL_LUT_Y), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8SblLut));
        handle2->SHP_EX.stAuto.stParaAPI[i].u8EdgeLabelSel = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_LABEL_SEL);
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN_SFT_X), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8EdgeKillLutSft, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_SFT_X), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8EdgeKillLutSft));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_EE_ADJBYHUE), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue));
        memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_EE_SAT_TH), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat));
    }

    memcpy(handle1->iq_api20.IQ_DPC, handle1->iq.IQ_DPC, sizeof(handle1->iq_api20.IQ_DPC));
    handle2->DPC.bEnable = SS_FALSE;
    handle2->DPC.enOpType = SS_OP_TYP_AUTO;
    handle2->DPC.stManual.stParaAPI.bHotPixEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_LIGHT_EN);
    handle2->DPC.stManual.stParaAPI.bDarkPixEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_DARK_EN);
    handle2->DPC.stManual.stParaAPI.u16HotPixCompSlpoe = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_COLOR_RATIO_LR) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DarkPixCompSlpoe = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_COLOR_RATIO_DR) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DPCTH = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_TH_R) >> 4;
    handle2->DPC.stManual.stParaAPI.bBlendEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_BLEND_EN);
    for (j = 0; j < 5; j++)
{
    handle2->DPC.stManual.stParaAPI.u16DiffLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_THR_LUT_OUT, j);
    handle2->DPC.stManual.stParaAPI.u16YLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_Y_LUT_OUT, j);
}
    handle2->DPC.stManual.stParaAPI.u16DiffLut[5] = 1024;
    handle2->DPC.stManual.stParaAPI.u16YLut[5] = 200;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DPC.stAuto.stParaAPI[i].bHotPixEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_LIGHT_EN);
        handle2->DPC.stAuto.stParaAPI[i].bDarkPixEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_DARK_EN);
        handle2->DPC.stAuto.stParaAPI[i].u16HotPixCompSlpoe = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LR) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].u16DarkPixCompSlpoe = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DR) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].u16DPCTH = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_TH_R) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].bBlendEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_BLEND_EN);
        for (j = 0; j < 5; j++)
        {
            handle2->DPC.stAuto.stParaAPI[i].u16DiffLut[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_THR_LUT_OUT, j);
            handle2->DPC.stAuto.stParaAPI[i].u16YLut[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_Y_LUT_OUT, j);
        }
        handle2->DPC.stAuto.stParaAPI[i].u16DiffLut[5] = 1024;
        handle2->DPC.stAuto.stParaAPI[i].u16YLut[5] = 200;
    }

    handle2->DPC_CLUSTER.bEnable = SS_FALSE;
    handle2->DPC_CLUSTER.enOpType = SS_OP_TYP_AUTO;
    handle2->DPC_CLUSTER.stManual.stParaAPI.bEdgeMode = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_EDGE_MODE);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16NeiDeltaTh = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_NEI_DELTA_TH);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u8NeiSmooth = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_NEI_SMOOTH);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortEn = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_R_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_GR_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_GB_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_B_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSort1x3ModeEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_1x3_MODE_EN);
    for (j = 0; j < 6; j++)
{
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_L, j);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblD[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_D, j);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblS[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_S, j);
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bEdgeMode = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_EDGE_MODE);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16NeiDeltaTh = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_NEI_DELTA_TH);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u8NeiSmooth = (MI_U8)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_NEI_SMOOTH);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortEn = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[0] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_R_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[1] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_GR_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[2] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_GB_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[3] = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_B_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSort1x3ModeEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_1x3_MODE_EN);
        for (j = 0; j < 6; j++)
        {
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblL[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_L, j);
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblD[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_D, j);
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblS[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_S, j);
        }
    }

    memcpy(handle1->iq_api20.IQ_RGBIR, handle1->iq.IQ_RGBIR, sizeof(handle1->iq_api20.IQ_RGBIR));
    handle2->RGBIR.bEnable = SS_FALSE;
    handle2->RGBIR.enOpType = SS_OP_TYP_AUTO;
    handle2->RGBIR.stManual.stParaAPI.u8IrPosType = IQCFG_U8(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_MODE4x4);
    handle2->RGBIR.stManual.stParaAPI.bRemovelEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFFSET_EN);
    for (j = 0; j < 6; j++)
{
    handle2->RGBIR.stManual.stParaAPI.u16Ratio_R[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_R_RATIO_BY_Y, j);
    handle2->RGBIR.stManual.stParaAPI.u16Ratio_G[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_G_RATIO_BY_Y, j);
    handle2->RGBIR.stManual.stParaAPI.u16Ratio_B[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_B_RATIO_BY_Y, j);
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->RGBIR.stAuto.stParaAPI[i].u8IrPosType = IQCFG_U8(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_MODE4x4);
        handle2->RGBIR.stAuto.stParaAPI[i].bRemovelEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFFSET_EN);
        for (j = 0; j < 6; j++)
        {
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_R[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_R_RATIO_BY_Y, j);
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_G[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_G_RATIO_BY_Y, j);
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_B[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_B_RATIO_BY_Y, j);
        }
    }

    memcpy(handle1->iq_api20.IQ_WDRLOC, handle1->iq.IQ_WDRLOC, sizeof(handle1->iq_api20.IQ_WDRLOC));
    handle2->WDR.bEnable = SS_FALSE;
    handle2->WDR.enOpType = SS_OP_TYP_AUTO;
    handle2->WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance = 0;
    handle2->WDR.stManual.stParaAPI.u8DarkLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8BrightLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8BoxNum = 3;
    handle2->WDR.stManual.stParaAPI.bAutoDetailEnhance = SS_TRUE;
    handle2->WDR.stManual.stParaAPI.u8Strength = 128;
    handle2->WDR.stManual.stParaAPI.u8ManualDetailEnhance = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_ACGAIN);
    memcpy(handle2->WDR.stManual.stParaAPI.u16StrengthByOpsCnt, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_OPS_V), sizeof(handle2->WDR.stManual.stParaAPI.u16StrengthByOpsCnt));
    handle2->WDR.stManual.stParaAPI.u8DeSatSrcSel = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SAT_SRC);
    memcpy(handle2->WDR.stManual.stParaAPI.u8DeSatLut, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SAT_C), sizeof(handle2->WDR.stManual.stParaAPI.u8DeSatLut));
    for (j = 0; j < 33; j++)
{
    handle2->WDR.stManual.stParaAPI.u8WDRStrByY[j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_ALPHA_C, j) >> 4;
}
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8DarkLimit = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8BrightLimit = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8BoxNum = 3;
        handle2->WDR.stAuto.stParaAPI[i].bAutoDetailEnhance = SS_TRUE;
        handle2->WDR.stAuto.stParaAPI[i].u8Strength = 128;
        handle2->WDR.stAuto.stParaAPI[i].u8ManualDetailEnhance = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_ACGAIN);
        memcpy(handle2->WDR.stAuto.stParaAPI[i].u16StrengthByOpsCnt, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_OPS_V), sizeof(handle2->WDR.stAuto.stParaAPI[i].u16StrengthByOpsCnt));
        handle2->WDR.stAuto.stParaAPI[i].u8DeSatSrcSel = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC);
        memcpy(handle2->WDR.stAuto.stParaAPI[i].u8DeSatLut, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SAT_C), sizeof(handle2->WDR.stAuto.stParaAPI[i].u8DeSatLut));
        for (j = 0; j < 33; j++)
        {
            handle2->WDR.stAuto.stParaAPI[i].u8WDRStrByY[j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) >> 4;
        }
    }

    {
        MS_U8 u8GlobalToneSft[31] = {5, 4, 5, 4, 4, 5, 4, 5, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 11, 12, 12, 12, 13, 13, 13, 13, 14};
        MS_U16 u16GlobalToneLut[32] = {0x0, 0x68, 0x98, 0xED, 0x115, 0x13A, 0x17F, 0x19F, 0x1DB, 0x213, 0x246, 0x2A3, 0x2F5, 0x381, 0x3F6, 0x4B2,
                                       0x546, 0x629, 0x6D5, 0x7D2, 0x88C, 0x999, 0xA5B, 0xAF4, 0xBDB, 0xC89, 0xD15, 0xDED, 0xE93, 0xF19, 0xF89, 0xBF};
        MS_U16 u16Curve[33] = {0x0, 0x80, 0x100, 0x180, 0x200, 0x280, 0x300, 0x380, 0x400, 0x480, 0x500, 0x580, 0x600, 0x680, 0x700, 0x780,
                               0x800, 0x880, 0x900, 0x980, 0xA00, 0xA80, 0xB00, 0xB80, 0xC00, 0xC80, 0xD00, 0xD80, 0xE00, 0xE80, 0xF00, 0xF80, 0x1000};

        handle2->WDRCurveFull.bEnable[0] = SS_FALSE;
        handle2->WDRCurveFull.enOpType[0] = SS_OP_TYP_AUTO;
        handle2->WDRCurveFull.bEnable[1] = SS_FALSE;
        handle2->WDRCurveFull.enOpType[1] = SS_OP_TYP_AUTO;
        handle2->WDRCurveFull.bEnable[2] = SS_FALSE;
        handle2->WDRCurveFull.enOpType[2] = SS_OP_TYP_AUTO;
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft, u8GlobalToneSft, sizeof(u8GlobalToneSft));
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut, u16GlobalToneLut, sizeof(u16GlobalToneLut));
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16Curve1, u16Curve, sizeof(u16Curve));
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16Curve2, u16Curve, sizeof(u16Curve));
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft, u8GlobalToneSft, sizeof(u8GlobalToneSft));
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut, u16GlobalToneLut, sizeof(u16GlobalToneLut));
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16Curve1, u16Curve, sizeof(u16Curve));
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16Curve2, u16Curve, sizeof(u16Curve));
        }
    }

    memcpy(handle1->iq_api20.IQ_R2Y, handle1->iq.IQ_R2Y, sizeof(handle1->iq_api20.IQ_R2Y));
    handle2->R2Y.bEnable = SS_FALSE;
    handle2->R2Y.stManual.stParaAPI.u8AddY16 = IQCFG_U8(handle1->iq.IQ_R2Y[0], IQ_R2Y_Y_ADD_16_POST_EN);
    for (j = 0; j < 9; j++)
    {
        handle2->R2Y.stManual.stParaAPI.u16Matrix[j] = IQCFG_U16A(handle1->iq.IQ_R2Y[0], IQ_R2Y_COEFF, j);
    }

    {
        MS_U16 R2Y[9] = {0x42, 0x81, 0x19, 0x3DA, 0x3B6, 0x70, 0x70, 0x3A2, 0x3EE};

        memcpy(handle1->iq_api20.IQ_COLORTRANS, handle1->iq.IQ_COLORTRANS, sizeof(handle1->iq_api20.IQ_COLORTRANS));
        handle2->COLORTRANS.bEnable = SS_FALSE;
        handle2->COLORTRANS.stManual.stParaAPI.u16Y_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_Y_OFFSET);
        handle2->COLORTRANS.stManual.stParaAPI.u16U_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_U_OFFSET);
        handle2->COLORTRANS.stManual.stParaAPI.u16V_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_V_OFFSET);
        for (j = 0; j < 9; j++)
        {
            handle2->COLORTRANS.stManual.stParaAPI.u16Matrix[j] = R2Y[j];
        }
    }

    handle2->DEFOG.bEnable = SS_FALSE;
    handle2->DEFOG.enOpType = SS_OP_TYP_AUTO;
    handle2->DEFOG.stManual.stParaAPI.u8Strength = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DEFOG.stAuto.stParaAPI[i].u8Strength = 50;
    }

    memcpy(handle1->iq_api20.IQ_HDR, handle1->iq.IQ_HDR, sizeof(handle1->iq_api20.IQ_HDR));
    handle2->HDR.bEnable = SS_FALSE;
    handle2->HDR.enOpType = SS_OP_TYP_AUTO;
    handle2->HDR.stManual.stParaAPI.bNrEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_NR_EN);
    handle2->HDR.stManual.stParaAPI.u16YwtTh1 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_TH1);
    handle2->HDR.stManual.stParaAPI.u16YwtTh2 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_TH2);
    memcpy(handle2->HDR.stManual.stParaAPI.u16NoiseLevel, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_NOISE_LEVEL), sizeof(handle2->HDR.stManual.stParaAPI.u16NoiseLevel));
    handle2->HDR.stManual.stParaAPI.u16MotionTh = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTION_TH);
    memcpy(handle2->HDR.stManual.stParaAPI.u16MotionAdjLut, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONP_ADJ_Y), sizeof(handle2->HDR.stManual.stParaAPI.u16MotionAdjLut));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->HDR.stAuto.stParaAPI[i].bNrEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_NR_EN);
        handle2->HDR.stAuto.stParaAPI[i].u16YwtTh1 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_TH1);
        handle2->HDR.stAuto.stParaAPI[i].u16YwtTh2 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_TH2);
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16NoiseLevel, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_NOISE_LEVEL), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16NoiseLevel));
        handle2->HDR.stAuto.stParaAPI[i].u16MotionTh = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_MOTION_TH);
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16MotionAdjLut, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16MotionAdjLut));
    }
    handle2->HDR_EX.bEnable = SS_FALSE;
    handle2->HDR_EX.stManual.stParaAPI.bDbgEn = (MI_ISP_BOOL_e)IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_DBG_MODE);
    handle2->HDR_EX.stManual.stParaAPI.u16SensorExpRatio = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_SENSOR_EXP_RATIO);
    handle2->HDR_EX.stManual.stParaAPI.bDynRatioEn = (MI_ISP_BOOL_e)IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_DYN_RATIO_EN);
    handle2->HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_C_REF_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8YSrcSel = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_Y_SRC_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_NOISE_LEVEL_LUMA_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8MotionMaxVal = (MI_U8)IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTION_MAXVAL_MODE);
    handle2->HDR_EX.stManual.stParaAPI.u16MotionLumaTh = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTION_BLEND_LUMA_TH);
    memcpy(handle2->HDR_EX.stManual.stParaAPI.u8MotionAdjSft, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONP_ADJ_X), sizeof(handle2->HDR_EX.stManual.stParaAPI.u8MotionAdjSft));

    memcpy(handle1->iq_api20.IQ_LSC, handle1->iq.IQ_LSC, sizeof(handle1->iq_api20.IQ_LSC));
    handle2->LSC.bEnable = SS_FALSE;
    if (IQCFG_U8(handle1->iq.IQ_LSC[0], IQ_LSC_SHIFT) == 0)
    {
        int ImgWidth = handle1->IqInput->nCropSizeW;
        int ImgHeight = handle1->IqInput->nCropSizeH;
        int Dx, Dy, distance, log2_distance;

        Dx = ImgWidth / 2;
        Dy = ImgHeight / 2;
        log2_distance = 0;
        for (distance = Dx * Dx + Dy * Dy; distance > 1; distance >>= 1)
        {
            log2_distance++;
        }
        log2_distance -= 8;
        handle2->LSC.u16CenterX = Dx;
        handle2->LSC.u16CenterY = Dy;
        handle2->LSC.u8Shift = IQ_MINMAX(log2_distance, 0, 31);
    }
    else
    {
        handle2->LSC.u16CenterX = IQCFG_U16(handle1->iq.IQ_LSC[0], IQ_LSC_CENTER_X);
        handle2->LSC.u16CenterY = IQCFG_U16(handle1->iq.IQ_LSC[0], IQ_LSC_CENTER_Y);
        handle2->LSC.u8Shift = IQCFG_U8(handle1->iq.IQ_LSC[0], IQ_LSC_SHIFT);
    }
    handle2->LSC.u16RateX = IQCFG_U16(handle1->iq.IQ_LSC[0], IQ_LSC_RATE_X);
    handle2->LSC.u16RateY = IQCFG_U16(handle1->iq.IQ_LSC[0], IQ_LSC_RATE_Y);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 32; j++)
        {
            handle2->LSC.u16RGainTable[i * 32 + j] = IQCFG_U16A(handle1->iq.IQ_LSC[i], IQ_LSC_R_GAIN_TABLE, j);
            handle2->LSC.u16GGainTable[i * 32 + j] = IQCFG_U16A(handle1->iq.IQ_LSC[i], IQ_LSC_G_GAIN_TABLE, j);
            handle2->LSC.u16BGainTable[i * 32 + j] = IQCFG_U16A(handle1->iq.IQ_LSC[i], IQ_LSC_B_GAIN_TABLE, j);
        }
    }
    handle2->LSC_CTRL.bEnable = SS_FALSE;
    for (j = 0; j < 3; j++)
    {
        handle2->LSC_CTRL.u8RRatioByCct[j] = 128;
        handle2->LSC_CTRL.u8GRatioByCct[j] = 128;
        handle2->LSC_CTRL.u8BRatioByCct[j] = 128;
    }
    handle2->LSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->LSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->LSC_CTRL.RatioByBv.s32X[1] = -130000;
    handle2->LSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->LSC_CTRL.RatioByBv.s32Y[1] = 128;

    memcpy(handle1->iq_api20.IQ_ALSC, handle1->iq.IQ_ALSC, sizeof(handle1->iq_api20.IQ_ALSC));
    handle2->ALSC.bEnable = SS_FALSE;
    handle2->ALSC.u8GridX = IQCFG_U8(handle1->iq.IQ_ALSC[0], IQ_ALSC_GTBL_WIDTH_M1) + 1;
    handle2->ALSC.u8GridY = IQCFG_U8(handle1->iq.IQ_ALSC[0], IQ_ALSC_GTBL_HEIGHT_M1) + 1;
    handle2->ALSC.u8DeltaMode = 0;
    handle2->ALSC.bDeltaModeAdvEn = SS_FALSE;
    memcpy(handle2->ALSC.u8DeltaLutX, IQCFG_PTR(handle1->iq.IQ_ALSC[0], IQ_ALSC_DEL_X_LUT), sizeof(handle2->ALSC.u8DeltaLutX));
    memcpy(handle2->ALSC.u8DeltaLutY, IQCFG_PTR(handle1->iq.IQ_ALSC[0], IQ_ALSC_DEL_Y_LUT), sizeof(handle2->ALSC.u8DeltaLutY));
    for (i = 0; i < 3; i++)
    {
        handle2->ALSC.u16CCTthr[i] = IQCFG_U16(handle1->iq.IQ_ALSC[i], IQ_ALSC_CCT_THR);
        memcpy(handle2->ALSC.u16TableR[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_R_GAIN_TABLE), sizeof(handle2->ALSC.u16TableR[i]));
        memcpy(handle2->ALSC.u16TableG[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_G_GAIN_TABLE), sizeof(handle2->ALSC.u16TableG[i]));
        memcpy(handle2->ALSC.u16TableB[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_B_GAIN_TABLE), sizeof(handle2->ALSC.u16TableB[i]));
    }
    handle2->ALSC_CTRL.bEnable = SS_FALSE;
    for (j = 0; j < 3; j++)
    {
        handle2->ALSC_CTRL.u8RRatioByCct[j] = 128;
        handle2->ALSC_CTRL.u8GRatioByCct[j] = 128;
        handle2->ALSC_CTRL.u8BRatioByCct[j] = 128;
    }
    handle2->ALSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->ALSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->ALSC_CTRL.RatioByBv.s32X[1] = -130000;
    handle2->ALSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->ALSC_CTRL.RatioByBv.s32Y[1] = 128;

    handle2->EFFECT.bEnable = SS_FALSE;
    handle2->EFFECT.eStyle = eEFFECT_MAX;
    handle2->EFFECT.u8Level = 50;

    handle2->DUMMY.bEnable = SS_FALSE;
    handle2->DUMMY.enOpType = SS_OP_TYP_AUTO;
    handle2->DUMMY.bLogEn = SS_FALSE;
    for (j = 0; j < 256; j++)
    {
        handle2->DUMMY.stManual.stParaAPI.s16Dummy0[j] = -1;
        handle2->DUMMY.stManual.stParaAPI.s16Dummy1[j] = -1;
        handle2->DUMMY.stManual.stParaAPI.s16Dummy2[j] = -1;
    }
    handle2->DUMMY.stManual.stParaAPI.s16Dummy3 = -1;
    handle2->DUMMY.stManual.stParaAPI.s16Dummy4 = -1;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 256; j++)
        {
            handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy0[j] = -1;
            handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy1[j] = -1;
            handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy2[j] = -1;
        }
        handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy3 = -1;
        handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy4 = -1;
    }

    handle2->ALSC_ADJ.bEnable = SS_FALSE;
    handle2->ALSC_ADJ.u16ComplexTH = 0;
    handle2->ALSC_ADJ.u16MaxAdjustR = 256;
    handle2->ALSC_ADJ.u16MinAdjustR = 256;
    handle2->ALSC_ADJ.u16MaxAdjustB = 256;
    handle2->ALSC_ADJ.u16MinAdjustB = 256;
    handle2->ALSC_ADJ.u8CheckRange = 8;
    handle2->ALSC_ADJ.u8UniformLineTH = 8;
    handle2->ALSC_ADJ.u8DebugLevel = 0;
    handle2->ALSC_ADJ.GlobalStrengthByBv.u16NumOfPoints = 1;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32X[0] = 0;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32Y[0] = 100;

    memset(&handle2->ALSC_OFFSET, 0, sizeof(handle2->ALSC_OFFSET));
    handle2->ALSC_OFFSET.bEnable = SS_FALSE;

    handle2->STITCH_LPF.bEnable = SS_FALSE;
    handle2->STITCH_LPF.stParam.u16Coeff[0] = 56;
    handle2->STITCH_LPF.stParam.u16Coeff[1] = 40;
    handle2->STITCH_LPF.stParam.u16Coeff[2] = 40;
    handle2->STITCH_LPF.stParam.u16Coeff[3] = 20;
    handle2->STITCH_LPF.stParam.u8EnCycleStitch = 0;

    handle2->AWBALIGN.bEnable = SS_FALSE;
    handle2->AWBALIGN.u16Rgain = 1024;
    handle2->AWBALIGN.u16Grgain = 1024;
    handle2->AWBALIGN.u16Gbgain = 1024;
    handle2->AWBALIGN.u16Bgain = 1024;
    handle2->AWBALIGN.u32YCompensate = 1024;

    handle2->DUMMY_EX.bEnable = SS_FALSE;
    handle2->DUMMY_EX.bLogEn = SS_FALSE;
    for (j = 0; j < 256; j++)
    {
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx0[j] = -1;
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx1[j] = -1;
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[j] = -1;
    }
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx3 = -1;
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx4 = -1;

    {
        MS_U8 u8TemperatureLut[16] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150};

        handle2->TEMP.bEnable = SS_FALSE;
        for (j = 0; j < 16; j++)
        {
            handle2->TEMP.u8TemperatureLut[j] = u8TemperatureLut[j];
        }
        handle2->TEMP.enOpType = SS_OP_TYP_AUTO;

        handle2->TEMP.stManual.stParaAPI.s16ObcOffset = 0;
        handle2->TEMP.stManual.stParaAPI.u8DynamicDPRatio = 50;
        handle2->TEMP.stManual.stParaAPI.u8CrosstalkRatio = 50;
        handle2->TEMP.stManual.stParaAPI.u8NRDeSpikeRatio = 50;
        handle2->TEMP.stManual.stParaAPI.u8NR3DRatio[0] = 50;
        handle2->TEMP.stManual.stParaAPI.u8NR3DRatio[1] = 50;
        handle2->TEMP.stManual.stParaAPI.u8NRLumaRatio = 50;
        handle2->TEMP.stManual.stParaAPI.u8SharpnessRatio[0] = 50;
        handle2->TEMP.stManual.stParaAPI.u8SharpnessRatio[1] = 50;
        handle2->TEMP.stManual.stParaAPI.u8SaturationRatio = 50;
        handle2->TEMP.stManual.stParaAPI.u8ColorToneRatio[0] = 50;
        handle2->TEMP.stManual.stParaAPI.u8ColorToneRatio[1] = 50;
        handle2->TEMP.stManual.stParaAPI.u8ColorToneRatio[2] = 50;
        for (i = 0; i < ISO_INDMAX; i++)
        {
            handle2->TEMP.stAuto.stParaAPI[i].s16ObcOffset = 0;
            handle2->TEMP.stAuto.stParaAPI[i].u8DynamicDPRatio = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8CrosstalkRatio = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8NRDeSpikeRatio = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8NR3DRatio[0] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8NR3DRatio[1] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8NRLumaRatio = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8SharpnessRatio[0] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8SharpnessRatio[1] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8SaturationRatio = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8ColorToneRatio[0] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8ColorToneRatio[1] = 50;
            handle2->TEMP.stAuto.stParaAPI[i].u8ColorToneRatio[2] = 50;
        }
    }

    handle2->SYS_MCNR.bEnable = SS_TRUE;

    return 0;
}

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind)
{
    MS_S32 ret = 1;

    switch (omx_ind)
    {
        case API20_CCM:
            IQ_API20_SET_CCM(handle, isoind);
            break;
        case API20_SAT:
            IQ_API20_SET_YCUVM10(handle, isoind);
            IQ_API20_SET_ADJUV(handle, isoind);
            break;
        case API20_OBC:
            IQ_API20_SET_OBC(handle, isoind);
            break;
        case API20_OBC_P1:
            IQ_API20_SET_OBC_P1(handle, isoind);
            break;
        case API20_FCOLOR:
            IQ_API20_SET_FCOLOR(handle, isoind);
            break;
        case API20_CR:
            IQ_API20_SET_GE(handle, isoind);
            break;
        case API20_NR_DeSpike:
            IQ_API20_SET_SpikeNR(handle, isoind);
            break;
        case API20_SHP:
            IQ_API20_SET_YEE(handle, isoind);
            break;
        case API20_NR_3D:
            IQ_API20_SET_NR3D(handle, isoind);
            break;
        case API20_BRI:
        case API20_LIG:
        case API20_CST:
        case API20_GMA:
        case API20_ADAPTIVE_GMA:
            IQ_API20_SET_GAMA_C2A_ISP(handle, isoind);
            break;
        case API20_CTG:
            IQ_API20_SET_CTG(handle, isoind);
            break;
        case API20_NR_NLM:
            IQ_API20_SET_NLM(handle, isoind);
            break;
        case API20_DEFOG:
            IQ_API20_SET_DEFOG(handle, isoind);
            break;
        case API20_DPC:
            IQ_API20_SET_DPC(handle, isoind);
            break;
        case API20_HSV:
            IQ_API20_SET_HSV(handle, isoind);
            break;
        case API20_WDR_LOC:
            IQ_API20_SET_WDR_LOC(handle, isoind);
            break;
        case API20_RGBIR:
            IQ_API20_SET_RGBIR(handle, isoind);
            break;
        case API20_YUVGMA:
            IQ_API20_SET_YUVGAMA(handle, isoind);
            break;
        case API20_COLORTRANS:
            IQ_API20_SET_COLORTRANS(handle, isoind);
            break;
        case API20_HDR:
            IQ_API20_SET_HDR(handle, isoind);
            break;
        case API20_EFFECT:
            IQ_API20_SET_EFFECT(handle, isoind);
            break;
        case API20_PFC:
            IQ_API20_SET_PFC(handle, isoind);
            break;
        case API20_SIIR:
            IQ_API20_SET_SIIR(handle, isoind);
            break;
        case API20_DM:
            IQ_API20_SET_DEMOSAIC(handle, isoind);
            break;
        case API20_MXNR:
            IQ_API20_SET_MXNR(handle, isoind);
            break;
        case API20_R2Y:
            IQ_API20_SET_R2Y(handle, isoind);
            break;
        case API20_LSC:
            IQ_API20_SET_LSC(handle, isoind);
            break;
        case API20_ALSC:
            IQ_API20_SET_ALSC(handle, isoind);
            break;
        case API20_DPC_CLUSTER:
            IQ_API20_SET_DPC_CLUSTER(handle, isoind);
            break;
        case API20_PFC_EX:
            IQ_API20_SET_PFC_EX(handle, isoind);
            break;
        case API20_HDR_EX:
            IQ_API20_SET_HDR_EX(handle, isoind);
            break;
        case API20_SHP_EX:
            IQ_API20_SET_YEE_EX(handle, isoind);
            break;
        case API20_NR_3D_EX:
            IQ_API20_SET_NR3D_EX(handle, isoind);
            break;
        case API20_GNR:
            IQ_API20_SET_GNR(handle, isoind);
            break;
        case API20_DUMMY:
            IQ_API20_SET_DUMMY(handle, isoind);
            break;
        case API20_DUMMY_EX:
            IQ_API20_SET_DUMMY_EX(handle, isoind);
            break;
        case API20_WDRCurveFull:
            IQ_API20_SET_WDRCurveFull(handle, isoind);
            break;
        case API20_XNR:
            IQ_API20_SET_XNR(handle, isoind);
            break;
        case API20_TEMP:
            IQ_API20_SET_TEMP(handle, isoind);
            break;
        default:
            break;
    }

    return ret;
}
