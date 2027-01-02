#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../inc/common/dbg_id.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../../../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/pub/mi_isp_3a_datatype.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"
#include "../../inc/camalgo/calibration_api.h"
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/iq_api.h"
#include "cam_os_wrapper.h"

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
#define IQ_DM_GRADIENT_THRD                      0x008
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
#define IQ_GNR_EDGE_DBG_EN                       0x00A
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
#define IQ_HDR_SENSOR_EXP_RATIO                  0x00C
#define IQ_HDR_NR_EN                             0x010
#define IQ_HDR_C_REF_SEL                         0x01E
#define IQ_HDR_DYN_RATIO_EN                      0x020
#define IQ_HDR_Y_SRC_SEL                         0x04C
#define IQ_HDR_MOTION_MAXVAL_MODE                0x050
#define IQ_HDR_NOISE_LEVEL_LUMA_SEL              0x052
#define IQ_HDR_YWT_TH1                           0x056
#define IQ_HDR_YWT_TH2                           0x058
#define IQ_HDR_MOTION_TH                         0x05C
#define IQ_HDR_NOISE_LEVEL                       0x05E
#define IQ_HDR_MOTION_BLEND_LUMA_TH              0x080
#define IQ_HDR_MOTIONP_ADJ_X                     0x082
#define IQ_HDR_MOTIONP_ADJ_Y                     0x088
#define IQ_HDR_MOTIONN_ADJ_X                     0x096
#define IQ_HDR_MOTIONN_ADJ_Y                     0x09C
#define IQ_HSV_EN                                0x000
#define IQ_HSV_HUE                               0x002
#define IQ_HSV_SAT                               0x01A
#define IQ_LSC_EN                                0x000
#define IQ_LSC_CENTER_X                          0x004
#define IQ_LSC_CENTER_Y                          0x006
#define IQ_LSC_SHIFT                             0x008
#define IQ_LSC_RATE_X                            0x00C
#define IQ_LSC_RATE_Y                            0x00E
#define IQ_LSC_R_GAIN_TABLE                      0x00C
#define IQ_LSC_G_GAIN_TABLE                      0x04C
#define IQ_LSC_B_GAIN_TABLE                      0x08C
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
#define IQ_NR3D_STR                              0x010
#define IQ_NR3D_STR_FIR                          0x012
#define IQ_NR3D_HISTW_LUT_M2S                    0x01A
#define IQ_NR3D_HIST_MOT_MAP_SW                  0x006
#define IQ_NR3D_HIST_UPDATE_PERIOD               0x028
#define IQ_NR3D_ALPHA_REFINE_ENABLE              0x002
#define IQ_NR3D_AR_MOT_TH                        0x008
#define IQ_NR3D_AR_LUMA_TH                       0x00A
#define IQ_NR3D_IIR_BLENDING_W                   0x02A
#define IQ_NR3D_IIR_BLENDING_WB_W                0x03A
#define IQ_NR3D_PR_EN                            0x21E
#define IQ_NR3D_PR_PFC_DIFF_TH                   0x220
#define IQ_NR3D_PR_MOT_TH                        0x222
#define IQ_NR3D_PR_CONTRAST_TH                   0x226
#define IQ_NR3D_PR_RATIO_CONF                    0x22A
#define IQ_NR3D_SW_K1                            0x16A
#define IQ_NR3D_SW_K2                            0x16C
#define IQ_NR3D_LUT                              0x1FE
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
#define IQ_SIIR_SIGMAX                         0x008
#define IQ_SIIR_SIG_DEC                         0x00C
#define IQ_SIIR_MOTION_CLIP_GAIN                 0x00E
#define IQ_SIIR_MOTION_CLIP                      0x010
#define IQ_SIIR_KER_DYLIM                        0x012
#define IQ_SIIR_WEIGHT_Y_Y                       0x01A
#define IQ_SIIR_WEIGHT_Y_CB                      0x022
#define IQ_SIIR_WEIGHT_Y_CR                      0x02A
#define IQ_SIIR_WEIGHT_Y_DY                      0x032
#define IQ_SIIR_MOTION_CGAIN                     0x03A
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
#define IQ_UVM_SAT_EN                                0x000
#define IQ_UVM_MED_STRENGTH                          0x002
#define IQ_UVM_SAT_MOT_LUT                       0x004
#define IQ_WDRLOC_EN                             0x000
#define IQ_WDRLOC_BOXNUM                         0x002
#define IQ_WDRLOC_ACDC_EN                        0x00C
#define IQ_WDRLOC_STRENGTH                       0x014
#define IQ_WDRLOC_SYN_SLP                        0x02C
#define IQ_WDRLOC_AMPLIMIT_BRIGHT                0x02E
#define IQ_WDRLOC_AMPLIMIT_DARK                  0x030
#define IQ_WDRLOC_ACGAIN                         0x032
#define IQ_WDRLOC_F_C                            0x034
#define IQ_WDRLOC_F_C_HDR                        0x234
#define IQ_WDRLOC_F_C256                         0x434
#define IQ_WDRLOC_ALPHA_C                        0x436
#define IQ_WDRLOC_LINEAR_C                       0x478
#define IQ_WDRLOC_NONLINEAR_C                    0x4BA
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
#define IQ_YEE_EE_MERGE_EN                       0x03E
#define IQ_YEE_OVERSHOOT_TH                      0x044
#define IQ_YEE_UNDERSHOOT_TH                     0x046
#define IQ_YEE_COR_P                             0x04E
#define IQ_YEE_COR_M                             0x054
#define IQ_YEE_SCALE_P                           0x060
#define IQ_YEE_SCALE_M                           0x066
#define IQ_YEE_ETC_P                             0x072
#define IQ_YEE_ETC_M                             0x07E
#define IQ_YEE_DIR_THL                           0x08A
#define IQ_YEE_SCL_PGAIN                         0x092
#define IQ_YEE_SCL_MGAIN                         0x094
#define IQ_YEE_COF_ALL                           0x096
#define IQ_YEE_COF_DIR                           0x098
#define IQ_YEE_DTL_THL                           0x09C
#define IQ_YEE_YNR_DIST_LUT_Y                         0x0A8
#define IQ_YEE_LPF_DEDGE_GAIN                    0x0D4
#define IQ_YEE_LPF_AEDGE_GAIN                    0x0D6
#define IQ_YEE_COF_ALL_LPF                       0x0D8
#define IQ_YEE_COF_DIR_LPF                       0x0DA
#define IQ_YEE_COR1_ALL                          0x0DC
#define IQ_YEE_COR1_ALL_LPF                      0x0DE
#define IQ_YEE_COR1_DIR                          0x0E0
#define IQ_YEE_COR1_DIR_LPF                      0x0E2
#define IQ_YEE_FIL_CLP_MIN                       0x0E6
#define IQ_YEE_COR1_MOT_GAIN                     0x0F0
#define IQ_YEE_DTL_Y                             0x106
#define IQ_YEE_GAIN_BYMOT                        0x110
#define IQ_YEE_DTL_OFFSET                        0x120
#define IQ_YUVGAMA_EN                            0x000
#define IQ_YUVGAMA_LUT_Y                         0x004
#define IQ_YUVGAMA_LUT_U                         0x204
#define IQ_YUVGAMA_LUT_V                         0x304

inline int IQ_API20_LogPrint(IQAPI20_t *handle, unsigned char api_id, unsigned char tblscl, unsigned char isoind);
int IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_FCOLOR(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_FPN(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_SIIR(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_XNR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_MXNR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_NR3D(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_NR3D_EX(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_NR3D_P1(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_CCM(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_CTG(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_YCUVM10(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_ADJUV(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_OBC(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_OBC_P1(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_GE(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_SpikeNR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_YEE(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_YEE_EX(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_YUVGAMA(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_NLM(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_GNR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_DPC(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_HSV(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_WDR_LOC(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_WDRCurveAdv_RecoveryToEasyModeCurve(iq_handle_t *handle);
int IQ_API20_WDRCurveAdv_CalLine1Line2(short unsigned int u16Slope, short unsigned int u16Point0, short unsigned int u16SaturatedPoint, short unsigned int *u16Line1, short unsigned int *u16Line2);
int IQ_API20_WDRCurveAdv_CalCurve0(short unsigned int u16Point0, short unsigned int *u16Line1, short unsigned int *u16Line2, short unsigned int *u16Curve0);
int IQ_API20_WDRCurveAdv_CalCurveBezier1(short unsigned int u16Point0, short unsigned int u16Slope, short unsigned int u16Point1, short unsigned int u16SaturatedPoint, short unsigned int *u16BezierX, short unsigned int *u16BezierY, short unsigned int *u16Curve0);
int IQ_API20_WDRCurveAdv_CalCurveBezier2(short unsigned int u16Point0, short unsigned int u16Slope, short unsigned int u16Point1, short unsigned int u16SaturatedPoint, short unsigned int *u16BezierX, short unsigned int *u16BezierY, short unsigned int *u16Curve0);
int IQ_API20_WDRCurveAdv_SelAndCalCurve(iq_handle_t *handle, unsigned char u8CueveModeSel, short unsigned int u16Slope, short unsigned int u16Point0, short unsigned int u16Point1, short unsigned int u16SaturatedPoint);
int IQ_API20_WDRCurveAdv_TransformFcCurveToGammaDomain(iq_handle_t *handle, int isoIdx);
int IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, unsigned char isoind);
int LutGen_GAMA_EFFECT(iq_handle_t *handle, short unsigned int *LutO, short unsigned int *LutI, short unsigned int *u16GamaLut, unsigned int Lev_bri, unsigned int Lev_lig, unsigned int Lev_cst);
int IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_WDR_GBL(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_PFC(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_PFC_EX(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_DEFOG(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_RGBIR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_R2Y(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_COLORTRANS(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_HDR(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_HDR_EX(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_LSC(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_ALSC(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, unsigned char isoind);
inline int IQ_API20_SET_EFFECT(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_DUMMY(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, unsigned char isoind);
int IQ_API20_SET_TEMP(iq_handle_t *handle, unsigned char isoind);
int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
unsigned int hal_IQ_API20_API2IP(unsigned int omxind);
unsigned int hal_IQ_API20_IP2API(unsigned int blk_ind);
short unsigned int hal_IQ_API20_EnGet(iq_handle_t *handle, unsigned char omxind, short unsigned int *LevArr);
void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);
int hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);
int hal_IQ_API20_SET_ALL(iq_handle_t *handle, unsigned char omx_ind, unsigned char isoind);

short unsigned int NonlinearCurve_1[33] = {
    0, 500, 816, 1052, 1223, 1373, 1514, 1656, 1795, 1926, 2049, 2166, 2278, 2386, 2489, 2589, 2686, 2779, 2870, 2959,
    3045, 3139, 3221, 3310, 3408, 3489, 3575, 3660, 3739, 3819, 3909, 3999, 4095,
};

short unsigned int LinearCurve_1[33] = {
    0, 524, 1049, 1573, 2126, 2955, 3785, 0x12B6, 0x170D, 0x1CAE, 0x230A, 0x29FC, 0x313D, 0x3876, 0x3FD4, 0x47A2,
    0x4FEF, 0x58B7, 0x61ED, 0x6B93, 0x75AE, 0x802C, 0x8B41, 0x96A7, 0xA24C, 0xADF4, 0xB978, 0xC4BE, 0xD0D9, 0xDD44,
    0xE9DE, 0xF53F, 0xFFFF,
};

short unsigned int NonlinearCurve_2[33] = {
    0, 512, 896, 1152, 1323, 1493, 1664, 1806, 1945, 2076, 2199, 2316, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_2[33] = {
    0, 512, 1024, 1536, 2048, 2731, 3413, 0x1000, 0x1400, 0x1800, 0x1E00, 0x2400, 0x2A00, 0x3000, 0x372F, 0x3E7C,
    0x463D, 0x4E72, 0x571C, 0x603A, 0x69CB, 0x73D1, 0x7E4B, 0x8939, 0x949B, 0xA071, 0xACBC, 0xB97A, 0xC6AC, 0xD453,
    0xE26E, 0xF0FD, 0xFFFF,
};

short unsigned int NonlinearCurve_3[33] = {
    0, 548, 992, 1274, 1487, 1669, 1843, 1993, 2132, 2262, 2382, 2496, 2603, 2705, 2801, 2894, 2984, 3069, 3152, 3232,
    3309, 3384, 3457, 3528, 3597, 3665, 3729, 3793, 3861, 3929, 3985, 4041, 4095,
};

short unsigned int LinearCurve_3[33] = {
    0, 478, 957, 1435, 1913, 2472, 3063, 3653, 0x10E8, 0x148A, 0x183A, 0x1D08, 0x2227, 0x27C8, 0x2DA8, 0x341B, 0x3B2A,
    0x42B5, 0x4ACD, 0x5382, 0x5CC9, 0x66AB, 0x714A, 0x7C72, 0x884A, 0x94CD, 0xA207, 0xAFE4, 0xBE7E, 0xCDE0, 0xDD88,
    0xED92, 0xFFFF,
};

short unsigned int NonlinearCurve_4[33] = {
    0, 584, 1088, 1395, 1650, 1844, 2022, 2179, 2319, 2448, 2565, 2675, 2777, 2873, 2963, 3049, 3131, 3209, 3283,
    3355, 3423, 3489, 3553, 3615, 3675, 3733, 3787, 3840, 3904, 3968, 4010, 4053, 4095,
};

short unsigned int LinearCurve_4[33] = {
    0, 448, 896, 1345, 1793, 2265, 2800, 3320, 3825, 0x110D, 0x1536, 0x1851, 0x1C70, 0x206C, 0x25DA, 0x2B5C, 0x313F,
    0x37D4, 0x3F0E, 0x46F5, 0x4F95, 0x58F8, 0x632A, 0x6E36, 0x7A28, 0x870C, 0x94EF, 0xA3FC, 0xB3FB, 0xC4FE, 0xD7F0,
    0xE800, 0xFFFF,
};

short unsigned int NonlinearCurve_5[33] = {
    0, 571, 1120, 1505, 1788, 2014, 2201, 2363, 2505, 2632, 2746, 2851, 2947, 3037, 3121, 3199, 3273, 3342, 3408,
    3471, 3531, 3589, 3644, 3696, 3747, 3796, 3843, 3888, 3933, 3975, 4016, 4057, 4095,
};

short unsigned int LinearCurve_5[33] = {
    0, 459, 918, 1377, 1836, 2305, 2783, 3260, 3738, 0x10AA, 0x1353, 0x15FC, 0x18E0, 0x1C7F, 0x2024, 0x24AC, 0x2974,
    0x2EEE, 0x3516, 0x3BE3, 0x4377, 0x4BEE, 0x5555, 0x5FC0, 0x6B55, 0x781C, 0x8660, 0x9618, 0xA74F, 0xBA83, 0xCF7D,
    0xE6AB, 0xFFFF,
};

short unsigned int NonlinearCurve_6[33] = {
    0, 591, 1150, 1605, 1888, 2114, 2301, 2463, 2605, 2732, 2846, 2951, 3047, 3137, 3221, 3299, 3363, 3442, 3508,
    3571, 3631, 3682, 3724, 3769, 3817, 3856, 3883, 3918, 3950, 3990, 4026, 4060, 4095,
};

short unsigned int LinearCurve_6[33] = {
    0, 444, 887, 1331, 1774, 2228, 2696, 3165, 3634, 0x1009, 0x1249, 0x1489, 0x16C9, 0x19AB, 0x1D49, 0x2122, 0x25AA,
    0x2AA7, 0x3026, 0x3678, 0x3D77, 0x453A, 0x4DE5, 0x5777, 0x6239, 0x6E00, 0x7BA0, 0x89B2, 0x99BC, 0xADB7, 0xC4B8,
    0xE39A, 0xFFFF,
};

short unsigned int NonlinearCurve_11[33] = {
    0, 400, 740, 1023, 1240, 1440, 1630, 1806, 1945, 2076, 2199, 2316, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_11[33] = {
    0, 655, 1311, 1966, 2723, 3494, 0x10CB, 0x1469, 0x1809, 0x1CC1, 0x219A, 0x26B8, 0x2C0B, 0x318C, 0x375D, 0x3E90,
    0x464A, 0x4E81, 0x572E, 0x604C, 0x69DD, 0x73EC, 0x7E5A, 0x8952, 0x94AD, 0xA07A, 0xACC8, 0xB98A, 0xC6C1, 0xD46F,
    0xE27B, 0xF10B, 0xFFFF,
};

short unsigned int NonlinearCurve_12[33] = {
    0, 350, 680, 950, 1200, 1420, 1630, 1806, 1945, 2076, 2199, 2316, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_12[33] = {
    0, 749, 1498, 2259, 3053, 3848, 0x129B, 0x1666, 0x1A5E, 0x1E77, 0x22E9, 0x2790, 0x2C6B, 0x318C, 0x375D, 0x3E90,
    0x464A, 0x4E81, 0x572E, 0x604C, 0x69DD, 0x73EC, 0x7E5A, 0x8952, 0x94AD, 0xA07A, 0xACC8, 0xB98A, 0xC6C1, 0xD46F,
    0xE27B, 0xF10B, 0xFFFF,
};

short unsigned int NonlinearCurve_13[33] = {
    0, 300, 600, 870, 1120, 1350, 1570, 1780, 1945, 2076, 2199, 2316, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_13[33] = {
    0, 874, 1748, 2621, 3495, 0x112F, 0x14FA, 0x18D5, 0x1CEE, 0x211D, 0x2591, 0x2A1C, 0x2EC3, 0x3395, 0x3895, 0x3ECA,
    0x464A, 0x4E81, 0x572E, 0x604C, 0x69DD, 0x73EC, 0x7E5A, 0x8952, 0x94AD, 0xA07A, 0xACC8, 0xB98A, 0xC6C1, 0xD46F,
    0xE27B, 0xF10B, 0xFFFF,
};

short unsigned int NonlinearCurve_14[33] = {
    0, 270, 550, 810, 1060, 1290, 1515, 1725, 1910, 2060, 2190, 2310, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_14[33] = {
    0, 971, 1942, 2882, 3818, 0x12C5, 0x16B5, 0x1AC1, 0x1ED9, 0x2333, 0x27A7, 0x2C32, 0x30CD, 0x35AD, 0x3AE6, 0x4089,
    0x475C, 0x4F23, 0x579A, 0x604C, 0x69DD, 0x73EC, 0x7E5A, 0x8952, 0x94AD, 0xA07A, 0xACC8, 0xB98A, 0xC6C1, 0xD46F,
    0xE27B, 0xF10B, 0xFFFF,
};

short unsigned int NonlinearCurve_15[33] = {
    0, 230, 500, 750, 1020, 1260, 1480, 1700, 1890, 2040, 2170, 2300, 2428, 2536, 2639, 2739, 2836, 2929, 3020, 3109,
    3195, 3279, 3361, 3441, 3519, 3596, 3671, 3745, 3818, 3889, 3959, 4028, 4095,
};

short unsigned int LinearCurve_15[33] = {
    0, 1140, 2245, 3216, 0x1062, 0x147B, 0x1889, 0x1C53, 0x2022, 0x2466, 0x28BA, 0x2D62, 0x3209, 0x36B1, 0x3BE0,
    0x419A, 0x487E, 0x505F, 0x5840, 0x604C, 0x69DD, 0x73EC, 0x7E5A, 0x8952, 0x94AD, 0xA07A, 0xACC8, 0xB98A, 0xC6C1,
    0xD46F, 0xE27B, 0xF10B, 0xFFFF,
};

inline int IQ_API20_LogPrint(IQAPI20_t *handle, unsigned char api_id, unsigned char tblscl, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, unsigned char isoind)
{
    MI_U8 MVar1;
    MI_U8 MVar2;
    MI_U8 MVar3;
    int iVar5;
    IQ_DM_CFG *pIVar6;
    IQ_DM_CFG *pIVar7;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[6] != 1 && (handle->IQAPI20).FCOLOR.bEnable != SS_TRUE)
        {
            memcpy((handle->iq_api20).IQ_DM,(handle->iq).IQ_DM,0x1e0);
        }
        else if (isoind != 0xff)
            hal_IQ_API20_SET_ALL(handle,6,0xff);
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x1e] == 1)
        {
            for (iVar5 = 0; iVar5 < 0x1e0; iVar5 += 0x1e)
                ((u8 *)handle->iq_api20.IQ_DM)[iVar5] = 0;
        }
        else if ((handle->IQAPI20).DM.bEnable == SS_TRUE)
        {
            MVar1 = (handle->IQAPI20).DM.stManual.stParaAPI.u8DirThrd;
            MVar2 = (handle->IQAPI20).DM.stManual.stParaAPI.u8EdgeSmoothThrdY;
            MVar3 = (handle->IQAPI20).DM.stManual.stParaAPI.u8EdgeSmoothThrdC;
            pIVar6 = (handle->iq_api20).IQ_DM;
            do
            {
                pIVar6->data[8] = MVar1;
                pIVar6->data[0xc] = MVar2;
                pIVar6->data[10] = MVar3;
                pIVar7 = pIVar6 + 1;
                pIVar6->data[0] = 1;
                pIVar6 = pIVar7;
            } while ((handle->iq_api20).IQ_CCM != (IQ_CCM_CFG *)pIVar7);
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_FCOLOR(iq_handle_t *handle, unsigned char isoind)
{
    FALSECOLOR_AUTO_ATTR_t *pFVar2;
    int iVar3;
    MS_U8 *pMVar4;
    MS_U8 *pMVar5;
    MI_ISP_OP_TYPE_e MVar6;
    MS_U8 MVar7;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x1e] != 1 && (handle->IQAPI20).DM.bEnable != SS_TRUE)
        {
            memcpy((handle->iq_api20).IQ_DM,(handle->iq).IQ_DM,0x1e0);
        }
        else if (isoind != 0xff)
            hal_IQ_API20_SET_ALL(handle,30,0xff);
        if ((handle->IQAPI20).BYPASS.BypassCHK[6] == 1)
        {
            for (iVar3 = 0; iVar3 < 0x1e0; iVar3 += 0x1e)
                ((u8 *)handle->iq_api20.IQ_DM)[iVar3 + 2] = 0;
        }
        else if ((handle->IQAPI20).FCOLOR.bEnable == SS_TRUE)
        {
            MVar6 = (handle->IQAPI20).FCOLOR.enOpType;
            pFVar2 = &(handle->IQAPI20).FCOLOR.stAuto;
            pMVar4 = (handle->iq_api20).IQ_DM[0].data + 2;
            do
            {
                if (MVar6 == SS_OP_TYP_AUTO)
                {
                    pMVar4[0xe] = pFVar2->stParaAPI[0].u8FreqThrd;
                    pMVar4[0xc] = pFVar2->stParaAPI[0].u8EdgeScoreThrd;
                    pMVar4[0x10] = pFVar2->stParaAPI[0].u8ChromaThrdOfStrengthMax;
                    pMVar4[0x12] = pFVar2->stParaAPI[0].u8ChromaThrdOfStrengthMid;
                    pMVar4[0x14] = pFVar2->stParaAPI[0].u8ChromaThrdOfStrengthMin;
                    pMVar4[0x16] = pFVar2->stParaAPI[0].u8StrengthMid;
                    MVar7 = pFVar2->stParaAPI[0].u8StrengthMin;
                }
                else
                {
                    pMVar4[0xe] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8FreqThrd;
                    pMVar4[0xc] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8EdgeScoreThrd;
                    pMVar4[0x10] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8ChromaThrdOfStrengthMax;
                    pMVar4[0x12] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8ChromaThrdOfStrengthMid;
                    pMVar4[0x14] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8ChromaThrdOfStrengthMin;
                    pMVar4[0x16] = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8StrengthMid;
                    MVar7 = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8StrengthMin;
                }
                pMVar4[0x18] = MVar7;
                pFVar2 = (FALSECOLOR_AUTO_ATTR_t *)(pFVar2->stParaAPI + 1);
                pMVar5 = pMVar4 + 0x1e;
                *pMVar4 = 1;
                pMVar4 = pMVar5;
            } while (pMVar5 != (handle->iq_api20).IQ_CCM[0].data + 2);
        }
        return 0;
    }
    return -1;
}

inline int IQ_API20_SET_FPN(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_SIIR(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_U8 u8StrengthByY[8];
    MS_U8 u8StrengthByYEdge[8];
    MS_U8 u8StrengthByCEdge[8];
    MS_U8 u8MaxStrength;
    MS_U8 u8StaticLimitRatio;
    MS_U8 u8MotionClip;
    MS_U8 u8MotionColorReduce;
    MS_U8 u8MotionColorRecover;
    MS_U8 u8PreStrength;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_SIIR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_EN) = 0;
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
                u8StaticLimitRatio = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StaticLimitRatio;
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
                u8StaticLimitRatio = handle->IQAPI20.SIIR.stManual.stParaAPI.u8StaticLimitRatio;
                u8MotionClip = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionClip;
                u8MotionColorReduce = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorReduce;
                u8MotionColorRecover = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorRecover;
                u8PreStrength = handle->IQAPI20.SIIR.stManual.stParaAPI.u8PreStrength;
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_Y), u8StrengthByY, sizeof(u8StrengthByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_KER_DYLIM), u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
            for (j = 0; j < 8; j++)
            {
                if (j != 0)
                {
                    IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_DY + j) = IQ_MIN(u8StrengthByYEdge[j] * 32 / 10, 255);
                }
                else
                    IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_DY + j) = IQ_MIN(u8StrengthByYEdge[j] * 4, 255);
            }
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_SIGMAX) = u8MaxStrength;
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_SIG_DEC) = u8StaticLimitRatio;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CB), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CR), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CLIP) = u8MotionClip;
            IQCFG_U16(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CLIP_GAIN) = (u8MotionClip * 3) >> 1;
            {
                MS_U8 u8MotionColorReduceLutMax[16] = {0, 0, 1, 2, 3, 5, 6, 9, 12, 16, 21, 27, 42, 64, 95, 128};
                MS_U8 u8MotionColorReduceLut[16];
                for (j = 0; j < 16; j++)
                    u8MotionColorReduceLut[j] = 128 - u8MotionColorReduce * (128 - u8MotionColorReduceLutMax[j]) / 255;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_MOT_LUT), u8MotionColorReduceLut, sizeof(u8MotionColorReduceLut));
            }
            {
                MS_U8 u8MotionColorRecoverLutMax[16];
                MS_U8 u8MotionColorRecoverLut[16];
                memcpy(u8MotionColorRecoverLutMax, IQCFG_PTR(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_MOT_LUT), sizeof(u8MotionColorRecoverLutMax));
                for (j = 0; j < 16; j++)
                    u8MotionColorRecoverLut[j] = IQ_MIN(u8MotionColorRecover * (16384 / IQ_MAX(u8MotionColorRecoverLutMax[15 - j], 1) - 128) / 255 + 128, 255);
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CGAIN), u8MotionColorRecoverLut, sizeof(u8MotionColorRecoverLut));
            }
            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_MED_STRENGTH) = u8PreStrength;
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_UVM[i], IQ_UVM_SAT_EN) = 1;
        }
    }
    return 0;
}

inline int IQ_API20_SET_XNR(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_MXNR(iq_handle_t *handle, unsigned char isoind)
{
    MS_U8 u8MatchRatio;
    MS_U16 u16UvTh;
    MS_U16 u16StrengthByCEdge[6] = {0};
    MS_S32 i, j;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_MXNR] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_EN) = 0;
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
                        u16StrengthByCEdge[j] = handle->IQAPI20.MXNR.stAuto.stParaAPI[i].u16StrengthByCEdge[j];
                }
                else
                {
                    u8MatchRatio = handle->IQAPI20.MXNR.stManual.stParaAPI.u8MatchRatio;
                    u16UvTh = handle->IQAPI20.MXNR.stManual.stParaAPI.u16UvTh;
                    for (j = 0; j < 6; j++)
                        u16StrengthByCEdge[j] = handle->IQAPI20.MXNR.stManual.stParaAPI.u16StrengthByCEdge[j];
                }
                IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_EN) = 1;
                IQCFG_U8(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_MATCH_CNT) = 31 - u8MatchRatio;
                IQCFG_U16(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_UTH) = u16UvTh;
                IQCFG_U16(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_VTH) = u16UvTh;
                for (j = 0; j < 6; j++)
                    IQCFG_U16A(handle->iq_api20.IQ_MXNR[i], IQ_MXNR_WEI_Y, j) = 511 - u16StrengthByCEdge[j];
            }
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_NR3D(iq_handle_t *handle, unsigned char isoind)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    int iVar4;
    MS_U8 omx_ind;
    u8 bVar5;
    u32 uVar6;
    u32 uVar7;
    int iVar8;
    MS_U8 *pMVar9;
    MI_U16 *pMVar10;
    MI_U16 *pMVar11;
    MI_U16 *pMVar12;
    ISPNoiseEst_t *pIVar13;
    u8 *pbVar14;
    MI_U8 *pMVar15;

    int iVar18;
    MI_U8 *pMVar19;
    MS_U16 *pMVar21;
    MI_U16 MVar22;
    MS_U8 *pMVar23;
    MS_U16 u16TfLut [16];
    MS_U8 u8MdThdByY [16];
    MS_U8 u8MdGainByY [16];
    MS_U8 u8M2SLut [16];
    MS_U8 u8YSfBlendLut [16];
    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x2b] != 1 && (handle->IQAPI20).NR3D_EX.bEnable != SS_TRUE)
    {
        memcpy((handle->iq_api20).IQ_NR3D,(handle->iq).IQ_NR3D,0x24e0);
        omx_ind = '.';
    }
    else
    {
        if (isoind == 0xff)
            goto LAB_000a035c;
        omx_ind = '+';
    }
    hal_IQ_API20_SET_ALL(handle,omx_ind,0xff);
LAB_000a035c:
    if ((handle->IQAPI20).BYPASS.BypassCHK[10] == 1)
    {
        pMVar9 = (handle->iq_api20).IQ_NR3D[0].data + 0x10;
        do
        {
            *pMVar9 = 0;
            pMVar9[2] = 0;
            pMVar9 = pMVar9 + 0x24e;
        } while ((handle->iq_api20).IQ_FPN != (IQ_FPN_CFG *)pMVar9);
        handle->doIP1st[2] = 0;
    }
    else if ((handle->IQAPI20).NR3D.bEnable == SS_TRUE)
    {
        pMVar9 = (handle->iq_api20).IQ_NR3D[0].data + 0x2a;
        pIVar13 = &handle->ne0;
        pMVar10 = (handle->IQAPI20).NR3D.stAuto.stParaAPI[0].u16TfLut;
        do
        {
            if ((handle->IQAPI20).NR3D.enOpType == SS_OP_TYP_AUTO)
            {
                bVar5 = *(u8 *)(pMVar10 + -0x19);
                bVar2 = ((NR3D_PARAM_t *)(pMVar10 + -0x1b))->u8MdThd;
                pMVar23 = u8MdThdByY;
                MVar22 = pMVar10[-0x1a];
                bVar3 = *(MI_U8 *)((int)pMVar10 + -0x31);
                pMVar19 = (MI_U8 *)(pMVar10 + -0x18);
                do
                {
                    pMVar15 = pMVar19 + 8;
                    uVar6 = *(u32 *)(pMVar19 + 4);
                    *(u32 *)pMVar23 = *(u32 *)pMVar19;
                    *(u32 *)(pMVar23 + 4) = uVar6;
                    pMVar23 = pMVar23 + 8;
                    pMVar19 = pMVar15;
                } while ((MI_U16 *)pMVar15 != pMVar10 + -0x10);
                memcpy(u8MdGainByY, (MI_U8 *)(pMVar10 + -0x10), sizeof(u8MdGainByY));
                memcpy(u8M2SLut, (MI_U8 *)(pMVar10 + -8), sizeof(u8M2SLut));
                memcpy(u16TfLut, pMVar10, sizeof(u16TfLut));
                memcpy(u8YSfBlendLut, (MI_U8 *)(pMVar10 + 0x10), sizeof(u8YSfBlendLut));
                bVar1 = *(u8 *)(pMVar10 + 0x18);
            }
            else
            {
                bVar5 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u8TfStr;
                pMVar19 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u8MdThdByY;
                bVar2 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u8MdThd;
                pMVar23 = u8MdThdByY;
                MVar22 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u16MdGain;
                bVar3 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u8TfStrEx;
                do
                {
                    uVar7 = *(u32 *)(pMVar19 + 4);
                    uVar6 = *(u32 *)pMVar19;
                    pMVar19 = pMVar19 + 8;
                    *(u32 *)pMVar23 = uVar6;
                    *(u32 *)(pMVar23 + 4) = uVar7;
                    pMVar23 = pMVar23 + 8;
                } while (pMVar19 != (handle->IQAPI20).NR3D.stManual.stParaAPI.u8MdGainByY);
                memcpy(u8MdGainByY, (handle->IQAPI20).NR3D.stManual.stParaAPI.u8MdGainByY, sizeof(u8MdGainByY));
                memcpy(u8M2SLut, (handle->IQAPI20).NR3D.stManual.stParaAPI.u8M2SLut, sizeof(u8M2SLut));
                memcpy(u16TfLut, (handle->IQAPI20).NR3D.stManual.stParaAPI.u16TfLut, sizeof(u16TfLut));
                memcpy(u8YSfBlendLut, (handle->IQAPI20).NR3D.stManual.stParaAPI.u8YSfBlendLut, sizeof(u8YSfBlendLut));
                bVar1 = (handle->IQAPI20).NR3D.stManual.stParaAPI.u8YSfBlendOffset;
            }
            *(u16 *)(pMVar9 + 0x140) = (u16)bVar2;
            *(MI_U16 *)(pMVar9 + 0x142) = MVar22;
            pMVar9[-0x1a] = bVar5;
            pMVar9[-0x18] = bVar3;
            memcpy(pIVar13->cal_motion_th[0], u8MdThdByY, sizeof(u8MdThdByY));
            memcpy(pIVar13->cal_motion_gain[0], u8MdGainByY, sizeof(u8MdGainByY));
            memcpy(pMVar9 - 0x10, u8M2SLut, sizeof(u8M2SLut));
            memcpy(pMVar9 + 0x1d4, u16TfLut, sizeof(u16TfLut));
            pbVar14 = u8YSfBlendLut;
            pMVar23 = pMVar9;
            for (iVar4 = 0; iVar4 < 0x10; iVar4++)
            {
                iVar18 = 0x10 - (u32)*pbVar14;
                iVar8 = (bVar1 + 0x10) - (u32)*pbVar14;
                *pMVar23 = iVar18 & ~(u8)(iVar18 >> 0x1f);
                if (iVar8 >= 0)
                {
                    if (0xf < iVar8)
                        iVar8 = 0x10;
                    bVar5 = iVar8;
                }
                else
                    bVar5 = 0;
                pMVar23[0x10] = bVar5;
                pbVar14 = pbVar14 + 1;
                pMVar23 = pMVar23 + 1;
            }
            pIVar13 = (ISPNoiseEst_t *)(pIVar13->cal_motion_gain + 1);
            ((IQ_NR3D_CFG *)(pMVar9 + -0x2a))->data[0] = 1;
            pMVar9 = pMVar9 + 0x24e;
            pMVar10 = pMVar10 + 0x34;
        } while ((IQ_FPN_P1_CFG *)pMVar9 != (handle->iq_api20).IQ_FPN_P1 + 10);
    }
    return 0;
}

int IQ_API20_SET_NR3D_EX(iq_handle_t *handle, unsigned char isoind)
{
    u16 uVar1;
    MS_U8 omx_ind;
    MS_U8 *pMVar2;
    MS_U8 *pMVar3;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[10] != 1)
        {
            if ((handle->IQAPI20).NR3D.bEnable != SS_TRUE)
            {
                memcpy((handle->iq_api20).IQ_NR3D,(handle->iq).IQ_NR3D,0x24e0);
                omx_ind = '.';
            LAB_000a0676:
                hal_IQ_API20_SET_ALL(handle,omx_ind,0xff);
                if ((handle->IQAPI20).BYPASS.BypassCHK[10] == 1)
                    goto LAB_000a0684;
            }
            else if (isoind != 0xff)
            {
                omx_ind = '\n';
                goto LAB_000a0676;
            }
            if ((handle->IQAPI20).NR3D_EX.bEnable == SS_TRUE)
            {
                pMVar2 = (handle->iq_api20).IQ_NR3D[0].data + 10;
                do
                {
                    pMVar2[-8] = (MS_U8)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.bAREn;
                    *(u16 *)pMVar2 = *(u16 *)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u8ARLumaTh;
                    *(u16 *)(pMVar2 + -2) = *(u16 *)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u8ARMotTh;
                    pMVar2[0x214] = (MS_U8)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.bPREn;
                    *(MI_U16 *)(pMVar2 + 0x216) = (handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u16PRDiffTh;
                    *(u32 *)(pMVar2 + 0x220) = *(u32 *)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u8PRRatioConf;
                    *(u16 *)(pMVar2 + 0x21c) = *(u16 *)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u8PRContrastTh;
                    uVar1 = *(u16 *)(handle->IQAPI20).NR3D_EX.stManual.stParaAPI.u8PRMotTh;
                    ((IQ_NR3D_CFG *)(pMVar2 + -10))->data[0] = 1;
                    pMVar3 = pMVar2 + 0x24e;
                    *(u16 *)(pMVar2 + 0x218) = uVar1;
                    pMVar2 = pMVar3;
                } while ((IQ_NR3D_P1_CFG *)pMVar3 != (handle->iq_api20).IQ_NR3D_P1 + 10);
            }
        }
        else
        {
            if (isoind != 0xff)
            {
                omx_ind = '\n';
                goto LAB_000a0676;
            }
        LAB_000a0684:
            pMVar2 = (handle->iq_api20).IQ_NR3D[0].data + 0x10;
            do
            {
                *pMVar2 = 0;
                pMVar2[2] = 0;
                pMVar2 = pMVar2 + 0x24e;
            } while ((handle->iq_api20).IQ_FPN != (IQ_FPN_CFG *)pMVar2);
        }
        return 0;
    }
    return -1;
}

inline int IQ_API20_SET_NR3D_P1(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_CCM(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_CTG(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_YCUVM10(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_ADJUV(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_U8 SatCoring_LUT[6] = {0};
    u16 CheckY = 0;
    u16 CheckS = 0;

    if (handle->iq_op != IQ_OP_STOP)
    {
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
                        SatCoring_LUT[j] = handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatCoring;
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
                        SatCoring_LUT[j] = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatCoring;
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
    return -1;
}

int IQ_API20_SET_OBC(iq_handle_t *handle, unsigned char isoind)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    int iVar6;
    IQ_OBC_CFG *pIVar7;
    IQ_OBC_CFG *pIVar8;
    OBC_AUTO_ATTR_t *pOVar9;
    int b;
    int b_00;
    int b_01;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[4] == 1)
        {
            for (iVar6 = 0; iVar6 < 0x160; iVar6 += 0x16)
                ((u8 *)handle->iq_api20.IQ_OBC)[iVar6] = 0;
        }
        else if ((handle->IQAPI20).OBC.bEnable == SS_TRUE)
        {
            pOVar9 = &(handle->IQAPI20).OBC.stAuto;
            pIVar7 = (handle->iq_api20).IQ_OBC;
            do
            {
                if ((handle->IQAPI20).OBC.enOpType == SS_OP_TYP_AUTO)
                {
                    uVar3 = pOVar9->stParaAPI[0].u16ValR;
                    uVar4 = pOVar9->stParaAPI[0].u16ValGr;
                    uVar1 = pOVar9->stParaAPI[0].u16ValGb;
                    uVar2 = pOVar9->stParaAPI[0].u16ValB;
                }
                else
                {
                    uVar3 = (handle->IQAPI20).OBC.stManual.stParaAPI.u16ValR;
                    uVar4 = (handle->IQAPI20).OBC.stManual.stParaAPI.u16ValGr;
                    uVar1 = (handle->IQAPI20).OBC.stManual.stParaAPI.u16ValGb;
                    uVar2 = (handle->IQAPI20).OBC.stManual.stParaAPI.u16ValB;
                }
                iVar6 = 0xffff - uVar3;
                *(u16 *)(pIVar7->data + 8) = uVar1;
                if (iVar6 == 0)
                    iVar6 = 1;
                b_01 = 0xffff - uVar4;
                if (b_01 == 0)
                    b_01 = 1;
                b_00 = 0xffff - uVar1;
                if (b_00 == 0)
                    b_00 = 1;
                b = 0xffff - uVar2;
                *(u16 *)(pIVar7->data + 4) = uVar3;
                *(u16 *)(pIVar7->data + 6) = uVar4;
                if (b == 0)
                    b = 1;
                *(u16 *)(pIVar7->data + 10) = uVar2;
                pOVar9 = (OBC_AUTO_ATTR_t *)(pOVar9->stParaAPI + 1);
                iVar6 = ((iVar6 + 0x3fffbff) / (iVar6));
                *(short *)(pIVar7->data + 0xc) = (short)iVar6;
                iVar6 = ((b_01 + 0x3fffbff) / (b_01));
                *(short *)(pIVar7->data + 0xe) = (short)iVar6;
                iVar6 = ((b_00 + 0x3fffbff) / (b_00));
                *(short *)(pIVar7->data + 0x10) = (short)iVar6;
                iVar6 = ((b + 0x3fffbff) / (b));
                *(short *)(pIVar7->data + 0x12) = (short)iVar6;
                pIVar8 = pIVar7 + 1;
                pIVar7->data[0] = 1;
                pIVar7 = pIVar8;
            } while ((handle->iq_api20).IQ_OBC_P1 != (IQ_OBC_P1_CFG *)pIVar8);
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_OBC_P1(iq_handle_t *handle, unsigned char isoind)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    int iVar6;
    IQ_OBC_P1_CFG *pIVar7;
    IQ_OBC_P1_CFG *pIVar8;
    OBC_AUTO_ATTR_t *pOVar9;
    int b;
    int b_00;
    int b_01;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[5] == 1)
        {
            for (iVar6 = 0; iVar6 < 0x160; iVar6 += 0x16)
                ((u8 *)handle->iq_api20.IQ_OBC_P1)[iVar6] = 0;
        }
        else if ((handle->IQAPI20).OBC_P1.bEnable == SS_TRUE)
        {
            pOVar9 = &(handle->IQAPI20).OBC_P1.stAuto;
            pIVar7 = (handle->iq_api20).IQ_OBC_P1;
            do
            {
                if ((handle->IQAPI20).OBC_P1.enOpType == SS_OP_TYP_AUTO)
                {
                    uVar3 = pOVar9->stParaAPI[0].u16ValR;
                    uVar4 = pOVar9->stParaAPI[0].u16ValGr;
                    uVar1 = pOVar9->stParaAPI[0].u16ValGb;
                    uVar2 = pOVar9->stParaAPI[0].u16ValB;
                }
                else
                {
                    uVar3 = (handle->IQAPI20).OBC_P1.stManual.stParaAPI.u16ValR;
                    uVar4 = (handle->IQAPI20).OBC_P1.stManual.stParaAPI.u16ValGr;
                    uVar1 = (handle->IQAPI20).OBC_P1.stManual.stParaAPI.u16ValGb;
                    uVar2 = (handle->IQAPI20).OBC_P1.stManual.stParaAPI.u16ValB;
                }
                iVar6 = 0xffff - uVar3;
                *(u16 *)(pIVar7->data + 8) = uVar1;
                if (iVar6 == 0)
                    iVar6 = 1;
                b_01 = 0xffff - uVar4;
                if (b_01 == 0)
                    b_01 = 1;
                b_00 = 0xffff - uVar1;
                if (b_00 == 0)
                    b_00 = 1;
                b = 0xffff - uVar2;
                *(u16 *)(pIVar7->data + 4) = uVar3;
                *(u16 *)(pIVar7->data + 6) = uVar4;
                if (b == 0)
                    b = 1;
                *(u16 *)(pIVar7->data + 10) = uVar2;
                pOVar9 = (OBC_AUTO_ATTR_t *)(pOVar9->stParaAPI + 1);
                iVar6 = ((iVar6 + 0x3fffbff) / (iVar6));
                *(short *)(pIVar7->data + 0xc) = (short)iVar6;
                iVar6 = ((b_01 + 0x3fffbff) / (b_01));
                *(short *)(pIVar7->data + 0xe) = (short)iVar6;
                iVar6 = ((b_00 + 0x3fffbff) / (b_00));
                *(short *)(pIVar7->data + 0x10) = (short)iVar6;
                iVar6 = ((b + 0x3fffbff) / (b));
                *(short *)(pIVar7->data + 0x12) = (short)iVar6;
                pIVar8 = pIVar7 + 1;
                pIVar7->data[0] = 1;
                pIVar7 = pIVar8;
            } while ((IQ_OBC_P1_CFG *)(handle->iq_api20).IQ_GAMA_16to16_ISP != pIVar8);
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_GE(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i;
    MS_U8 u8Strength;
    MS_U8 u8StrengthByY[15];
    MS_U8 u8Threshold;
    MS_U16 u16Offset;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_CR] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_EN) = 0;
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
    return -1;
}

int IQ_API20_SET_SpikeNR(iq_handle_t *handle, unsigned char isoind)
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

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_NR_DeSpike] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_EN) = 0;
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
    return -1;
}

int IQ_API20_SET_YEE(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_U8 u8OverShootGain;
    MS_U8 u8UnderShootGain;
    MS_U8 u8CorLUT[6];
    MS_U8 u8SclLUT[6];
    MS_U16 u16EdgeKillLUT[6];
    MS_U8 u8CornerReduce;
    MS_U8 u8DirTh;
    MS_U16 u16SharpnessUD[2];
    MS_U16 u16SharpnessD[2];
    MS_U8 u8PreCorUD[2];
    MS_U8 u8PreCorD[2];
    MS_U8 u8PreCorMotGain;
    MS_U8 u8LpfEdgeGainUD;
    MS_U8 u8LpfEdgeGainD;
    MS_U8 u8WeakDetailEnhance;
    MS_U16 u16DetailTh;
    MS_U8 u8DetailMotOffset;
    MS_U8 u8DetailByY[6];
    MS_U16 u16OverShootLimit;
    MS_U16 u16UnderShootLimit;
    MS_U8 u8MotGain[16];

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
        hal_IQ_API20_SET_ALL(handle, API20_DUMMY, 0xFF);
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
                u8OverShootGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8OverShootGain;
                u8UnderShootGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8UnderShootGain;
                memcpy(u8CorLUT, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8CorLUT, sizeof(u8CorLUT));
                memcpy(u8SclLUT, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SclLUT, sizeof(u8SclLUT));
                memcpy(u16EdgeKillLUT, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16EdgeKillLUT, sizeof(u16EdgeKillLUT));
                u8CornerReduce = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8CornerReduce;
                u8DirTh = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DirTh;
                memcpy(u16SharpnessUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16SharpnessUD, sizeof(u16SharpnessUD));
                memcpy(u16SharpnessD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16SharpnessD, sizeof(u16SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorUD, sizeof(u8PreCorD));
                u8PreCorMotGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorMotGain;
                u8LpfEdgeGainUD = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8LpfEdgeGainUD;
                u8LpfEdgeGainD = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8LpfEdgeGainD;
                u8WeakDetailEnhance = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8WeakDetailEnhance;
                u16DetailTh = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DetailTh;
                u8DetailMotOffset = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DetailMotOffset;
                memcpy(u8DetailByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DetailByY, sizeof(u8DetailByY));
                u16OverShootLimit = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16OverShootLimit;
                u16UnderShootLimit = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UnderShootLimit;
                memcpy(u8MotGain, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8MotGain, sizeof(u8MotGain));
            }
            else
            {
                u8OverShootGain = handle->IQAPI20.SHP.stManual.stParaAPI.u8OverShootGain;
                u8UnderShootGain = handle->IQAPI20.SHP.stManual.stParaAPI.u8UnderShootGain;
                memcpy(u8CorLUT, handle->IQAPI20.SHP.stManual.stParaAPI.u8CorLUT, sizeof(u8CorLUT));
                memcpy(u8SclLUT, handle->IQAPI20.SHP.stManual.stParaAPI.u8SclLUT, sizeof(u8SclLUT));
                memcpy(u16EdgeKillLUT, handle->IQAPI20.SHP.stManual.stParaAPI.u16EdgeKillLUT, sizeof(u16EdgeKillLUT));
                u8CornerReduce = handle->IQAPI20.SHP.stManual.stParaAPI.u8CornerReduce;
                u8DirTh = handle->IQAPI20.SHP.stManual.stParaAPI.u8DirTh;
                memcpy(u16SharpnessUD, handle->IQAPI20.SHP.stManual.stParaAPI.u16SharpnessUD, sizeof(u16SharpnessUD));
                memcpy(u16SharpnessD, handle->IQAPI20.SHP.stManual.stParaAPI.u16SharpnessD, sizeof(u16SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorD, sizeof(u8PreCorD));
                u8PreCorMotGain = handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorMotGain;
                u8LpfEdgeGainUD = handle->IQAPI20.SHP.stManual.stParaAPI.u8LpfEdgeGainUD;
                u8LpfEdgeGainD = handle->IQAPI20.SHP.stManual.stParaAPI.u8LpfEdgeGainD;
                u8WeakDetailEnhance = handle->IQAPI20.SHP.stManual.stParaAPI.u8WeakDetailEnhance;
                u16DetailTh = handle->IQAPI20.SHP.stManual.stParaAPI.u16DetailTh;
                u8DetailMotOffset = handle->IQAPI20.SHP.stManual.stParaAPI.u8DetailMotOffset;
                memcpy(u8DetailByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8DetailByY, sizeof(u8DetailByY));
                u16OverShootLimit = handle->IQAPI20.SHP.stManual.stParaAPI.u16OverShootLimit;
                u16UnderShootLimit = handle->IQAPI20.SHP.stManual.stParaAPI.u16UnderShootLimit;
                memcpy(u8MotGain, handle->IQAPI20.SHP.stManual.stParaAPI.u8MotGain, sizeof(u8MotGain));
            }

            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCL_PGAIN) = (u8OverShootGain & 0x80) ? ((u8OverShootGain - 128) * 511 / 127 + 512) : (u8OverShootGain * 511 / 127);
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCL_MGAIN) = (u8UnderShootGain & 0x80) ? ((u8UnderShootGain - 128) * 511 / 127 + 512) : (u8UnderShootGain * 511 / 127);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_P), u8CorLUT, sizeof(u8CorLUT));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_M), u8CorLUT, sizeof(u8CorLUT));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_P), u8SclLUT, sizeof(u8SclLUT));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_M), u8SclLUT, sizeof(u8SclLUT));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P), u16EdgeKillLUT, sizeof(u16EdgeKillLUT));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_M), u16EdgeKillLUT, sizeof(u16EdgeKillLUT));

            {
                MS_S32 P0 = 32;
                MS_S32 P1 = 32;
                MS_S32 P2 = IQ_MIN(u8CornerReduce, 32);
                MS_S32 Sft_x[3] = {6, 3, 2};
                MS_S32 t;

                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_YNR_DIST_LUT_Y + 0) = P0;
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_YNR_DIST_LUT_Y + 1) = P1;
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_YNR_DIST_LUT_Y + 5) = P2;
                for (j = 0; j < 3; j++)
                {
                    t = 256 / Sft_x[j];
                    t = (_exp(256 - t, 2) * P0 + 2 * (256 - t) * t * P1 + _exp(t, 2) * P2) / 65536;
                    IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_YNR_DIST_LUT_Y + 2 + j) = IQ_MINMAX(t, 0, 32);
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DIR_THL) = u8DirTh;
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_COF_ALL) = u16SharpnessUD[0];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_COF_ALL_LPF) = u16SharpnessUD[1];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_COF_DIR) = u16SharpnessD[0];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_COF_DIR_LPF) = u16SharpnessD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_ALL) = u8PreCorUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_ALL_LPF) = u8PreCorUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_DIR) = u8PreCorD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_DIR_LPF) = u8PreCorD[1];

            {
                MS_U8 u8PreCorMotGainLutMax[16] = {136, 128, 120, 112, 104, 96, 88, 80, 72, 64, 56, 48, 40, 32, 24, 16};
                MS_U8 u8PreCorMotGainLut[16];

                for (j = 0; j < 16; j++)
                {
                    u8PreCorMotGainLut[j] = u8PreCorMotGain * (u8PreCorMotGainLutMax[j] - 16) / 255 + 16;
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR1_MOT_GAIN), u8PreCorMotGainLut, sizeof(u8PreCorMotGainLut));
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_LPF_AEDGE_GAIN) = u8LpfEdgeGainUD;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_LPF_DEDGE_GAIN) = u8LpfEdgeGainD;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_FIL_CLP_MIN) = 15 - u8WeakDetailEnhance;
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_THL) = u16DetailTh;

            if (handle->IQAPI20.DUMMY.bEnable == SS_FALSE
                || !((handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO && handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy2[0] != -1)
                     || (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_MANUAL && handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2[0] != -1)))
            {
                MS_U8 u8DetailMotOffsetLutMax[16] = {0, 1, 2, 4, 6, 10, 12, 18, 24, 32, 42, 55, 85, 128, 190, 255};
                MS_U8 u8DetailMotOffsetLut[16];

                for (j = 0; j < 16; j++)
                {
                    u8DetailMotOffsetLut[j] = u8DetailMotOffset * u8DetailMotOffsetLutMax[j] / 255;
                }
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET), u8DetailMotOffsetLut, sizeof(u8DetailMotOffsetLut));
            }

            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_Y), u8DetailByY, sizeof(u8DetailByY));
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_OVERSHOOT_TH) = u16OverShootLimit;
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_UNDERSHOOT_TH) = u16UnderShootLimit;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), u8MotGain, sizeof(u8MotGain));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_MERGE_EN) = 1;
        }
    }

    return 0;
}

int IQ_API20_SET_YEE_EX(iq_handle_t *handle, unsigned char isoind)
{
    MS_U8 *pMVar1;
    MS_U8 omx_ind;
    MS_U8 *pMVar2;
    int iVar3;
    MI_U8 *pMVar4;
    MI_U8 *pMVar5;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if ((handle->IQAPI20).BYPASS.BypassCHK[9] != 1 && (handle->IQAPI20).SHP.bEnable != SS_TRUE)
    {
        memcpy((handle->iq_api20).IQ_YEE,(handle->iq).IQ_YEE,0x1340);
        hal_IQ_API20_SET_ALL(handle,'-',0xff);
        omx_ind = '.';
    }
    else
    {
        if (isoind == 0xff)
            goto LAB_000a0caa;
        omx_ind = '\t';
    }
    hal_IQ_API20_SET_ALL(handle,omx_ind,0xff);
LAB_000a0caa:
    if ((handle->IQAPI20).BYPASS.BypassCHK[9] == 1)
    {
        for (iVar3 = 0; iVar3 < 0x1340; iVar3 += 0x134)
            ((u8 *)handle->iq_api20.IQ_YEE)[iVar3 + 0x3e] = 0;
    }
    else if ((handle->IQAPI20).SHP_EX.bEnable == SS_TRUE)
    {
        pMVar2 = (handle->iq_api20).IQ_YEE[0].data + 0xb6;
        do
        {
            pMVar2[-0x74] = (MS_U8)(handle->IQAPI20).SHP_EX.stManual.stParaAPI.bDbgEn;
            pMVar2[0x14] = (handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8DirSel;
            pMVar2[0x56] = (handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8DirOffA;
            pMVar2[0x7a] = (handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8MaxRatio;
            pMVar2[0x16] = (handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8LpfY;
            *(u32 *)pMVar2 = *(u32 *)(handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8SblLutY;
            *(u16 *)(pMVar2 + 4) = *(u16 *)((handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8SblLutY + 4);
            *(u32 *)(pMVar2 + 0xe) = *(u32 *)(handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8Sbl2LutY;
            *(u16 *)(pMVar2 + 0x12) = *(u16 *)((handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8Sbl2LutY + 4);
            pMVar1 = pMVar2 + -0xb4;
            pMVar5 = (handle->IQAPI20).SHP_EX.stManual.stParaAPI.u8StrengthByHue;
            do
            {
                pMVar4 = pMVar5 + 4;
                *(u32 *)pMVar1 = *(u32 *)pMVar5;
                pMVar1 = pMVar1 + 4;
                pMVar5 = pMVar4;
            } while ((MI_ISP_IQ_BRIGHTNESS_TYPE_t *)pMVar4 != &(handle->IQAPI20).BRI);
            pMVar2[-0x78] = 1;
            pMVar2 = pMVar2 + 0x134;
        } while (pMVar2 != (handle->iq_api20).IQ_SIIR[2].data + 0x1e);
    }
    return 0;
}

int IQ_API20_SET_YUVGAMA(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_YUVGMA] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
                for (j = 0; j < 256; j++)
                    IQCFG_U16A(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y, j) = (j * 1024) >> 8;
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
                IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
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
            hal_IQ_API20_SET_ALL(handle, API20_DEFOG, 0xFF);
        return 0;
    }
    return -1;
}

int IQ_API20_SET_NLM(iq_handle_t *handle, unsigned char isoind)
{
    MI_U16 *pMVar2;
    int iVar3;
    MS_U8 *pMVar4;
    MS_U8 *pMVar5;
    u32 uVar6;
    MS_U8 MVar7;
    MS_U8 MVar8;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x10] == 1)
    {
        for (iVar3 = 0; iVar3 < 0x380; iVar3 += 0x38)
            ((u8 *)handle->iq_api20.IQ_BNR)[iVar3] = 0;
    }
    else if ((handle->IQAPI20).NRNlm.bEnable == SS_TRUE)
    {
        pMVar2 = (handle->IQAPI20).NRNlm.stAuto.stParaAPI[0].u16SpfBlendLut;
        pMVar4 = (handle->iq_api20).IQ_BNR[0].data + 0xe;
        do
        {
            if ((handle->IQAPI20).NRNlm.enOpType == SS_OP_TYP_AUTO)
            {
                MVar8 = ((NRLUMA_PARAM_t *)(pMVar2 + -1))->u8Strength;
                MVar7 = *(MI_U8 *)((int)pMVar2 + -1);
                uVar6 = *(u32 *)pMVar2;
            }
            else
            {
                MVar8 = (handle->IQAPI20).NRNlm.stManual.stParaAPI.u8Strength;
                MVar7 = (handle->IQAPI20).NRNlm.stManual.stParaAPI.u8GMaskSel;
                uVar6 = *(u32 *)(handle->IQAPI20).NRNlm.stManual.stParaAPI.u16SpfBlendLut;
            }
            pMVar4[-6] = MVar8;
            pMVar5 = pMVar4 + 0x38;
            pMVar4[-8] = MVar7;
            pMVar2 = pMVar2 + 3;
            *(u32 *)pMVar4 = uVar6;
            ((IQ_BNR_CFG *)(pMVar4 + -0xe))->data[0] = 1;
            pMVar4 = pMVar5;
        } while (pMVar5 != (handle->iq_api20).IQ_NR3D[0].data + 0xe);
    }
    return 0;
}

int IQ_API20_SET_GNR(iq_handle_t *handle, unsigned char isoind)
{
    int i, j;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;

    if (handle->IQAPI20.BYPASS.BypassCHK[0x2c] == 1)
    {
        for (i = 0; i < 16; i++)
            handle->iq_api20.IQ_GNR[i].data[0] = 0;
    }
    else if (handle->IQAPI20.GNR.bEnable == SS_TRUE)
    {
        for (i = 0; i < 16; i++)
        {
            MS_U8 *data = handle->iq_api20.IQ_GNR[i].data;
            MS_U8 u8DbgEn;
            MS_U8 u8Strength;
            MS_U8 u8StrengthByType[2];
            MS_U16 u16EdgeTh[8];
            MS_U32 u32EdgeGain[8];
            MS_U8 u8StrengthByY[10];
            MS_U8 u8StrengthByMot[16];

            if (handle->IQAPI20.GNR.enOpType == SS_OP_TYP_AUTO)
            {
                u8DbgEn = handle->IQAPI20.GNR.stAuto.stParaAPI[i].bDbgEn;
                u8Strength = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8Strength;
                memcpy(u8StrengthByY, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByMot, sizeof(u8StrengthByMot));
                memcpy(u16EdgeTh, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16EdgeTh, sizeof(u16EdgeTh));
                memcpy(u32EdgeGain, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u32EdgeGain, sizeof(u32EdgeGain));
                memcpy(u8StrengthByType, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByType, sizeof(u8StrengthByType));
            }
            else
            {
                u8DbgEn = handle->IQAPI20.GNR.stManual.stParaAPI.bDbgEn;
                u8Strength = handle->IQAPI20.GNR.stManual.stParaAPI.u8Strength;
                memcpy(u8StrengthByY, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
                memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByMot, sizeof(u8StrengthByMot));
                memcpy(u16EdgeTh, handle->IQAPI20.GNR.stManual.stParaAPI.u16EdgeTh, sizeof(u16EdgeTh));
                memcpy(u32EdgeGain, handle->IQAPI20.GNR.stManual.stParaAPI.u32EdgeGain, sizeof(u32EdgeGain));
                memcpy(u8StrengthByType, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByType, sizeof(u8StrengthByType));
            }
            data[0x0a] = u8DbgEn;
            data[0x0c] = u8Strength;
            for (j = 0; j < 10; j++)
                data[0x7c + j] = 32 - u8StrengthByY[j];
            for (j = 0; j < 16; j++)
                data[0x62 + j] = 32 - u8StrengthByMot[j];
            memcpy(&data[0x22], u16EdgeTh, sizeof(u16EdgeTh));
            memcpy(&data[0x32], u32EdgeGain, sizeof(u32EdgeGain));
            data[0x10] = min_t(MS_U8, u8StrengthByType[0], 15);
            data[0x0e] = min_t(MS_U8, u8StrengthByType[1], 15);
            data[0] = 1;
        }
    }
    return 0;
}

int IQ_API20_SET_DPC(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, unsigned char isoind)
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
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC] != 1 && handle->IQAPI20.DPC.bEnable != SS_TRUE)
    {
        memcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }
    else if (isoind != 0xFF)
        hal_IQ_API20_SET_ALL(handle, API20_DPC, 0xFF);
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_DPC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 0;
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

int IQ_API20_SET_HSV(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_WDR_LOC(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_S32 WDRTotalStrength;
    INTP_LUT_IQ WDRStrengthMapping = {3, {0, 128, 255}, {0, 40, 255}};
    INTP_LUT_IQ WDRSlopeMapping = {3, {0, 138, 255}, {0, 40, 255}};
    MS_U8 u8PreEnhance[16] = {0};

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_WDR_LOC] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 0;
        }
        else if (handle->IQAPI20.WDR.bEnable == SS_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                if (handle->IQAPI20.WDR.enOpType == SS_OP_TYP_AUTO)
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BOXNUM) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8BoxNum;
                    u8PreEnhance[i] = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8PreEnhance;
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACDC_EN) = ~handle->IQAPI20.WDR.stAuto.stParaAPI[i].bAutoDetailEnhance;
                    WDRTotalStrength = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8Strength;
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, WDRTotalStrength);
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, WDRTotalStrength);
                    if (handle->IqInput->nMode == IQ_MODE_HDR)
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8BrightLimit) * 16 + 16, 0xFFF);
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DarkLimit) * 16 + 16, 0xFFF);
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACGAIN) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8ManualDetailEnhance;
                    for (j = 0; j < 33; j++)
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8WDRStrByY[j] << 4;
                    if (handle->IQAPI20.WDRCurveAdv.bEnable == SS_FALSE && handle->IQAPI20.WDRCurveFull.bEnable == SS_FALSE)
                    {
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C), 512);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C_HDR), 512);
                    }
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C256) = IQCFG_U16(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C256);
                }
                else
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BOXNUM) = handle->IQAPI20.WDR.stManual.stParaAPI.u8BoxNum;
                    u8PreEnhance[i] = handle->IQAPI20.WDR.stManual.stParaAPI.u8PreEnhance;
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACDC_EN) = ~handle->IQAPI20.WDR.stManual.stParaAPI.bAutoDetailEnhance;
                    WDRTotalStrength = handle->IQAPI20.WDR.stManual.stParaAPI.u8Strength;
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, WDRTotalStrength);
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, WDRTotalStrength);
                    if (handle->IqInput->nMode == IQ_MODE_HDR)
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8BrightLimit) * 16 + 16, 0xFFF);
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8DarkLimit) * 16 + 16, 0xFFF);
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACGAIN) = handle->IQAPI20.WDR.stManual.stParaAPI.u8ManualDetailEnhance;
                    for (j = 0; j < 33; j++)
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8WDRStrByY[j] << 4;
                    if (handle->IQAPI20.WDRCurveAdv.bEnable == SS_FALSE && handle->IQAPI20.WDRCurveFull.bEnable == SS_FALSE)
                    {
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C), 512);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C_HDR), 512);
                    }
                    IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_F_C256) = IQCFG_U16(handle->iq.IQ_WDRLOC[handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance], IQ_WDRLOC_F_C256);
                }
                switch (u8PreEnhance[i])
                {
                    case 1:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_1, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_1, 66);
                        break;
                    case 2:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_2, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_2, 66);
                        break;
                    case 3:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_3, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_3, 66);
                        break;
                    case 4:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_4, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_4, 66);
                        break;
                    case 5:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_5, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_5, 66);
                        break;
                    case 6:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_6, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_6, 66);
                        break;
                    case 11:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_11, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_11, 66);
                        break;
                    case 12:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_12, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_12, 66);
                        break;
                    case 13:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_13, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_13, 66);
                        break;
                    case 14:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_14, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_14, 66);
                        break;
                    case 15:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), NonlinearCurve_15, 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), LinearCurve_15, 66);
                        break;
                    default:
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), 66);
                        memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), 66);
                        break;
                }
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
            }
        }
        return 0;
    }
    return -1;
}

int IQ_API20_WDRCurveAdv_RecoveryToEasyModeCurve(iq_handle_t *handle)
{
    int iVar1;
    int iVar2;
    u16 *puVar3;
    int iVar4;
    int iVar5;

    iVar2 = 0;
    for (iVar1 = 0x24304; iVar1 < 0x292e4; iVar1 += 0x4fe)
    {
        puVar3 = (u16 *)((int)((handle->iq).IRISOTbl + -1) + 0xe + iVar1);
        iVar5 = 0x234;
        if ((handle->IQAPI20).WDR.enOpType == SS_OP_TYP_AUTO)
        {
            do
            {
                puVar3[1] = *(u16 *) ((int)(handle->iq).IQ_RGBIR + iVar5 + (u32)(((MI_ISP_IQ_WDR_TYPE_t *)(&(handle->IQAPI20).HSV + 1))->stAuto). stParaAPI[0].u8WDRStrByY[iVar2 + -1] * 0x4fe + 0x1c0);
                iVar4 = iVar5 + 2;
                puVar3[0x101] = *(u16 *) ((handle->iq).IQ_WDRLOC [(((MI_ISP_IQ_WDR_TYPE_t *)(&(handle->IQAPI20).HSV + 1))->stAuto).stParaAPI[0]. u8WDRStrByY[iVar2 + -1]].data + iVar5);
                puVar3 = puVar3 + 1;
                iVar5 = iVar4;
            } while (iVar4 != 0x434);
        }
        else
        {
            do
            {
                puVar3[1] = *(u16 *) ((int)(handle->iq).IQ_RGBIR + iVar5 + (u32)(handle->IQAPI20).WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance * 0x4fe + 0x1c0);
                iVar4 = iVar5 + 2;
                puVar3[0x101] = *(u16 *) ((handle->iq).IQ_WDRLOC [(handle->IQAPI20).WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance].data + iVar5);
                puVar3 = puVar3 + 1;
                iVar5 = iVar4;
            } while (iVar4 != 0x434);
        }
        iVar2 = iVar2 + 0x34;
    }
    return 0;
}

int IQ_API20_WDRCurveAdv_CalLine1Line2(short unsigned int u16Slope, short unsigned int u16Point0, short unsigned int u16SaturatedPoint, short unsigned int *u16Line1, short unsigned int *u16Line2)
{
    u16 uVar1;
    u32 uVar2;
    MS_U16 *pMVar4;
    MS_U16 MVar5;
    u32 uVar6;
    u32 uVar7;

    uVar2 = u16Slope;
    memset(u16Line1,0,0x200);
    memset(u16Line2,0,0x200);
    pMVar4 = u16Line1 + -1;
    uVar6 = 0;
    do
    {
        MVar5 = (uVar6 < 0x3ffc00) ? (MS_U16)((uVar6 & 0x3ffffff) >> 10) : 0xfff;
        pMVar4 = pMVar4 + 1;
        *pMVar4 = MVar5;
        uVar6 = uVar6 + uVar2 * 0x10;
    } while (pMVar4 != u16Line1 + 0xff);
    uVar1 = ((0x3fc00 - (uVar2 * (u16Point0) & 0xfffffc00)) / (u16SaturatedPoint - (u16Point0)));
    pMVar4 = u16Line2 + -1;
    uVar6 = 0;
    do
    {
        uVar7 = ((uVar2 - uVar1) * (u16Point0) >> 10 & 0xfff) * 0x10 + (uVar6 >> 10);
        uVar6 = uVar6 + uVar1 * 0x10;
        MVar5 = (uVar7 < 0xfff) ? (MS_U16)uVar7 : 0xfff;
        pMVar4 = pMVar4 + 1;
        *pMVar4 = MVar5;
    } while (pMVar4 != u16Line2 + 0xff);
    return 0;
}

int IQ_API20_WDRCurveAdv_CalCurve0(short unsigned int u16Point0, short unsigned int *u16Line1, short unsigned int *u16Line2, short unsigned int *u16Curve0)
{
    u32 uVar1;
    u32 a;
    u32 uVar2;
    u32 uVar3;

    uVar1 = (u32)u16Point0;
    __memzero(u16Curve0,0x200);
    uVar3 = 0;
    do
    {
        if ((uVar3 & 0xffff) < uVar1)
        {
            a = uVar3 * u16Line2[uVar3] + (u32)u16Line1[uVar3] * (uVar1 - uVar3);
            uVar2 = uVar1;
        }
        else
        {
            a = (u32)u16Line2[uVar3] * (0x100 - uVar3) + uVar3 * 0xfff + uVar1 * -0xfff;
            uVar2 = 0x100 - uVar1;
        }
        uVar2 = ((u32)(a) / (u32)(uVar2));
        u16Curve0[uVar3] = (u16)uVar2;
        uVar3 = uVar3 + 1;
    } while (uVar3 != 0x100);
    return 0;
}

int IQ_API20_WDRCurveAdv_CalCurveBezier1(short unsigned int u16Point0, short unsigned int u16Slope, short unsigned int u16Point1, short unsigned int u16SaturatedPoint, short unsigned int *u16BezierX, short unsigned int *u16BezierY, short unsigned int *u16Curve0)
{
    s64 lVar1;
    s64 lVar2;
    INTP_LUT_IQ_P strLUT;
    u32 uVar3;
    MS_S32 MVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    u32 uVar10;
    int iVar11;
    u32 uVar12;
    u32 uVar13;
    int iVar14;
    bool bVar15;
    u64 uVar16;
    u64 uVar17;
    u32 local_78;
    int local_74;
    u32 local_70;
    int local_6c;
    u32 local_50;
    int local_4c;
    u64 nRemainder;
    INTP_LUT_IQ_P Bezier_Curve;

    uVar12 = (u32)u16Point0;
    uVar13 = uVar12 * 0x10;
    uVar5 = uVar13 * u16Slope;
    *(u32 *)&nRemainder = 0;
    *(u32 *)((char *)&nRemainder + 4) = 0;
    if ((int)uVar5 < 0x400000)
    {
        uVar13 = (uVar5 & 0x3ffffff) >> 10;
    }
    if (0x3fffff < (int)uVar5)
    {
        uVar13 = 0xfff;
    }
    uVar5 = (0x100 - uVar12) * 2;
    if (uVar5 != 0)
    {
        __memzero(u16Curve0 + uVar12,uVar5);
    }
    __memzero(u16BezierX,0x200);
    __memzero(u16BezierY,0x200);
    Bezier_Curve.u2NumOfPoints = 0x200;
    local_78 = 0x400;
    local_74 = 0;
    local_70 = 0;
    local_6c = 0;
    uVar5 = 0;
    iVar14 = 0;
    do
    {
        lVar1 = (u64)(uVar5 - 0x400) * (u64)uVar5;
        uVar10 = (u32)lVar1;
        uVar6 = uVar10 + 0x40000;
        iVar9 = (int)((u64)lVar1 >> 0x20) + uVar5 * (iVar14 + -1 + (u32)(0x3ff < uVar5)) + (uVar5 - 0x400) * iVar14 + (u32)(0xfffbffff < uVar10);
        uVar17 = (u64)uVar5 * (u64)uVar5;
        iVar11 = (int)(uVar17 >> 0x20) + uVar5 * iVar14 * 2;
        lVar1 = (uVar17 & 0xffffffff) * (u64)u16SaturatedPoint * 4;
        uVar10 = (u32)lVar1;
        uVar7 = (u32)((u64)local_70 * (u64)local_78);
        uVar8 = uVar7 + uVar10;
        lVar2 = (u64)uVar6 * (u64)u16Point0 * 4;
        uVar3 = (u32)lVar2;
        uVar16 = CamOsMathDivU64((((u64)(u32)((int)((u64)lVar2 >> 0x20) + uVar12 * 4 * iVar9 + (int)((u64)local_70 * (u64)local_78 >> 0x20) + local_78 * local_6c + local_70 * local_74 + (int)((u64)lVar1 >> 0x20) + (u32)u16SaturatedPoint * 4 * iVar11 + (u32)((u32)(uVar7) + (u32)(uVar10) < (u32)(uVar7)) + (u32)((u32)(uVar3) + (u32)(uVar8) < (u32)(uVar3))) << 32) | (u32)(uVar3 + uVar8)),0x40000,&nRemainder);
        u16BezierX[uVar5] = (u16)uVar16;
        lVar1 = (u64)uVar6 * (u64)uVar13;
        local_4c = (int)((u64)lVar1 >> 0x20);
        local_50 = (u32)lVar1;
        uVar3 = (u32)((u64)uVar5 * (u64)local_78);
        lVar1 = (u64)(uVar3 + (u32)uVar17) * 0xfff;
        uVar10 = (u32)lVar1;
        uVar17 = CamOsMathDivU64((((u64)(u32)(uVar13 * iVar9 + local_4c + ((int)((u64)uVar5 * (u64)local_78 >> 0x20) + local_78 * iVar14 + uVar5 * local_74 + iVar11 + (u32)((u32)(uVar3) + (u32)((u32)uVar17) < (u32)(uVar3))) * 0xfff + (int)((u64)lVar1 >> 0x20) + (u32)((u32)(local_50) + (u32)(uVar10) < (u32)(local_50))) << 32) | (u32)(local_50 + uVar10)),0x40000, &nRemainder);
        u16BezierY[uVar5] = (u16)uVar17;
        bVar15 = 0xfffffffe < uVar5;
        uVar5 = uVar5 + 1;
        iVar14 = iVar14 + (u32)bVar15;
        bVar15 = ((u32)((u32)u16Point1 * 4) + (u32)(local_70) < (u32)((u32)u16Point1 * 4));
        local_70 = (u32)u16Point1 * 4 + local_70;
        local_6c = local_6c + (u32)bVar15;
        bVar15 = 1 < local_78;
        local_78 = local_78 - 2;
        local_74 = local_74 + -1 + (u32)bVar15;
    } while (iVar14 != 0 || uVar5 != 0x200);
    for (; uVar12 < 0x100; uVar12 = uVar12 + 1 & 0xffff)
    {
        Bezier_Curve.u16Y = u16BezierY;
        Bezier_Curve.u16X = u16BezierX;
        strLUT.u2NumOfPoints = Bezier_Curve.u2NumOfPoints;
        strLUT.u16Y = u16BezierY;
        strLUT.u16X = u16BezierX;
        MVar4 = Interp_LUT_IQ_P(strLUT,uVar12 << 2);
        u16Curve0[uVar12] = (u16)MVar4;
    }
    return 0;
}

int IQ_API20_WDRCurveAdv_CalCurveBezier2(short unsigned int u16Point0, short unsigned int u16Slope, short unsigned int u16Point1, short unsigned int u16SaturatedPoint, short unsigned int *u16BezierX, short unsigned int *u16BezierY, short unsigned int *u16Curve0)
{
    s64 lVar1;
    s64 lVar2;
    u64 uVar3;
    INTP_LUT_IQ_P strLUT;
    u32 uVar4;
    MS_S32 MVar5;
    u32 uVar6;
    u32 uVar7;
    int iVar8;
    u32 uVar9;
    int iVar10;
    u32 uVar11;
    int iVar12;
    u32 uVar13;
    int iVar14;
    bool bVar15;
    u64 uVar16;
    u64 uVar17;
    u64 local_68;
    u32 local_60;
    int local_5c;
    u64 local_40;
    u32 local_3c;
    INTP_LUT_IQ_P Bezier_Curve;

    uVar4 = (u32)u16Point0;
    uVar6 = uVar4 * 0x10 * (u32)u16Slope;
    local_40 = 0;
    local_3c = 0;
    if ((int)uVar6 < 0x400000)
    {
        uVar6 = (uVar6 & 0x3ffffff) >> 10;
    }
    else
    {
        uVar6 = 0xfff;
    }
    __memzero(u16Curve0,0x200);
    uVar13 = uVar4 << 9;
    __memzero(u16BezierX,0x200);
    __memzero(u16BezierY,0x200);
    local_68 = 0;
    iVar14 = 0;
    *(u32 *)&local_68 = 0;
    *(u32 *)((char *)&local_68 + 4) = 0;
    uVar7 = u16Point1 - uVar4;
    Bezier_Curve.u2NumOfPoints = 0x200;
    local_60 = 0x600;
    local_5c = 0;
    uVar9 = (u32)local_68;
    iVar10 = *(u32 *)((char *)&local_68 + 4);
    do
    {
        uVar17 = (u64)uVar9 * (u64)uVar9;
        uVar11 = 0x200 - uVar9;
        iVar8 = (int)(uVar17 >> 0x20) + uVar9 * iVar10 * 2;
        iVar12 = -(u32)(0x200 < uVar9) - iVar10;
        lVar1 = (uVar17 & 0xffffffff) * (u64)(u32)u16SaturatedPoint;
        uVar16 = (u64)local_60 * (u64)uVar13 + (((u64)(u32)(uVar13 * local_5c + local_60 * iVar14) << 32) | (u32)((int)lVar1));
        lVar2 = (uVar16 & 0xffffffff) * (u64)uVar9;
        uVar16 = CamOsMathDivU64((((u64)(u32)((int)((u64)lVar2 >> 0x20) + uVar9 * ((u32)u16SaturatedPoint * iVar8 + (int)((u64)lVar1 >> 0x20) + (int)(uVar16 >> 0x20)) + (int)uVar16 * iVar10) << 32) | (u32)((int)lVar2)),0x8000000,&local_40);
        u16BezierX[uVar9] = (u16)uVar16;
        lVar1 = (uVar17 & 0xffffffff) * 0x2ffd;
        uVar3 = (local_68 & 0xffffffff) * (u64)uVar11 + (((u64)(u32)(uVar11 * *(u32 *)((char *)&local_68 + 4) + (u32)local_68 * iVar12) << 32) | (u32)((int)lVar1));
        uVar16 = (u64)uVar9 * 0xfff;
        lVar2 = (uVar16 & 0xffffffff) * (uVar17 & 0xffffffff);
        lVar1 = (uVar3 & 0xffffffff) * (u64)uVar11 + (((u64)(u32)(uVar11 * (iVar8 * 0x2ffd + (int)((u64)lVar1 >> 0x20) + (int)(uVar3 >> 0x20)) + (int)uVar3 * iVar12) << 32) | (u32)((int)lVar2));
        uVar17 = CamOsMathDivU64((((u64)(u32)((int)((u64)lVar2 >> 0x20) + (int)uVar17 * (iVar10 * 0xfff + (int)(uVar16 >> 0x20)) + (int)uVar16 * iVar8 + (int)((u64)lVar1 >> 0x20)) << 32) | (u32)((int)lVar1)),0x8000000,&local_40);
        u16BezierY[uVar9] = (u16)uVar17;
        bVar15 = ((u32)(uVar7) + (u32)(uVar13) < (u32)(uVar7));
        uVar13 = uVar7 + uVar13;
        iVar14 = (iVar14 + (u32)bVar15) - (u32)(u16Point1 < uVar4);
        bVar15 = 0xfffffffe < uVar9;
        uVar9 = uVar9 + 1;
        iVar10 = iVar10 + (u32)bVar15;
        bVar15 = 2 < local_60;
        local_60 = local_60 - 3;
        local_5c = local_5c + -1 + (u32)bVar15;
        local_68 = (u64)uVar6 * 3 + local_68;
    } while (iVar10 != 0 || uVar9 != 0x200);
    iVar10 = 0;
    do
    {
        Bezier_Curve.u16Y = u16BezierY;
        Bezier_Curve.u16X = u16BezierX;
        strLUT.u2NumOfPoints = Bezier_Curve.u2NumOfPoints;
        strLUT.u16Y = u16BezierY;
        strLUT.u16X = u16BezierX;
        MVar5 = Interp_LUT_IQ_P(strLUT,iVar10);
        u16Curve0[iVar10] = (u16)MVar5;
        iVar10 = iVar10 + 1;
    } while (iVar10 != 0x100);
    return 0;
}

int IQ_API20_WDRCurveAdv_SelAndCalCurve(iq_handle_t *handle, unsigned char u8CueveModeSel, short unsigned int u16Slope, short unsigned int u16Point0, short unsigned int u16Point1, short unsigned int u16SaturatedPoint)
{
    u16 uVar1;
    MS_U16 *pMVar2;
    MI_U16 *pMVar3;
    MS_U16 *pMVar4;
    MS_U16 *u16Line1;

    switch (u8CueveModeSel)
    {
        case 0:
            pMVar4 = (handle->IQAPI20).u16WDRCurveAdv_Line1;
            pMVar2 = (handle->IQAPI20).u16WDRCurveAdv_Line2;
            IQ_API20_WDRCurveAdv_CalLine1Line2(u16Slope,u16Point0,u16SaturatedPoint,pMVar4,pMVar2);
            IQ_API20_WDRCurveAdv_CalCurve0(u16Point0,pMVar4,pMVar2,(handle->IQAPI20).u16WDRCurveAdv_Curve0);
            break;
        case 1:
            u16Line1 = (handle->IQAPI20).u16WDRCurveAdv_Line1;
            pMVar4 = (handle->IQAPI20).u16WDRCurveAdv_Line2;
            IQ_API20_WDRCurveAdv_CalLine1Line2(u16Slope,u16Point0,u16SaturatedPoint,u16Line1,pMVar4);
            pMVar2 = (handle->IQAPI20).u16WDRCurveAdv_Curve0;
            IQ_API20_WDRCurveAdv_CalCurve0(u16Point0,u16Line1,pMVar4,pMVar2);
            IQ_API20_WDRCurveAdv_CalCurveBezier1 (u16Point0,u16Slope,u16Point1,u16SaturatedPoint, (handle->IQAPI20).u16WDRCurveAdv_BezierX,(handle->IQAPI20).u16WDRCurveAdv_BezierY, pMVar2);
            break;
        case 2:
            IQ_API20_WDRCurveAdv_CalCurveBezier2 (u16Point0,u16Slope,u16Point1,u16SaturatedPoint, (handle->IQAPI20).u16WDRCurveAdv_BezierX,(handle->IQAPI20).u16WDRCurveAdv_BezierY, (handle->IQAPI20).u16WDRCurveAdv_Curve0);
            break;
        case 3:
            pMVar2 = (handle->IQAPI20).u16WDRCurveAdv_Line1;
            pMVar4 = (handle->IQAPI20).u16WDRCurveAdv_Line2;
            IQ_API20_WDRCurveAdv_CalLine1Line2(u16Slope,u16Point0,u16SaturatedPoint,pMVar2,pMVar4);
            IQ_API20_WDRCurveAdv_CalCurve0(u16Point0,pMVar2,pMVar4,(handle->IQAPI20).u16WDRCurveAdv_Curve0);
            pMVar3 = (handle->IQAPI20).WDRCurveFull.stManual.stParaAPI.u16FCurve + 0xff;
            for (uVar1 = 0; uVar1 < u16Point0; uVar1 = uVar1 + 1)
            {
                pMVar3[0x201] = pMVar3[1];
                pMVar3 = pMVar3 + 1;
            }
            break;
        case 4:
            IQ_API20_WDRCurveAdv_CalLine1Line2 (u16Slope,u16Point0,u16SaturatedPoint,(handle->IQAPI20).u16WDRCurveAdv_Line1, (handle->IQAPI20).u16WDRCurveAdv_Line2);
            IQ_API20_WDRCurveAdv_CalCurveBezier1 (u16Point0,u16Slope,u16Point1,u16SaturatedPoint, (handle->IQAPI20).u16WDRCurveAdv_BezierX,(handle->IQAPI20).u16WDRCurveAdv_BezierY, (handle->IQAPI20).u16WDRCurveAdv_Curve0);
            pMVar3 = (handle->IQAPI20).WDRCurveFull.stManual.stParaAPI.u16FCurve + 0xff;
            for (uVar1 = 0; uVar1 < u16Point0; uVar1 = uVar1 + 1)
            {
                pMVar3[0x201] = pMVar3[1];
                pMVar3 = pMVar3 + 1;
            }
    }
    return 0;
}

int IQ_API20_WDRCurveAdv_TransformFcCurveToGammaDomain(iq_handle_t *handle, int isoIdx)
{
    u16 uVar1;
    INTP_LUT_IQ_P strLUT;
    INTP_LUT_IQ_P strLUT_00;
    IQ_GAMA_C2A_ISP_CFG *pIVar2;
    MS_S32 MVar3;
    u16 *puVar4;
    u16 *puVar5;
    u16 *puVar6;
    MS_U8 *pMVar7;
    INTP_LUT_IQ_P Transform1;
    INTP_LUT_IQ_P Transform2;

    pIVar2 = (handle->iq).IQ_GAMA_C2A_ISP;
    if ((((((*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x202) != 0) || (*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x204) != 0)) || (*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x206) != 0)) || ((*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x300) != 0 || (*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x302) != 0)))) || ((*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x304) != 0 || ((*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x3fc) != 0 || (*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x3fe) != 0)))))) || (*(short *)((handle->iq).IQ_GAMA_C2A_ISP[isoIdx].data + 0x400) != 0))
    {
        puVar4 = (handle->IQAPI20).u16WDRCurveAdv_Line1;
        if ((handle->IQAPI20).GMA.bEnable == SS_TRUE)
        {
            pIVar2 = (handle->iq_api20).IQ_GAMA_C2A_ISP;
        }
        puVar5 = puVar4;
        do
        {
            if ((handle->IQAPI20).GMA.bEnable == SS_TRUE)
            {
                uVar1 = puVar5[isoIdx * 0x304 + -0xeaff];
            }
            else
            {
                uVar1 = puVar5[isoIdx * 0x304 + -0x1d379];
            }
            puVar6 = puVar5 + 1;
            *puVar5 = uVar1 << 2;
            strLUT.u2NumOfPoints = 0x100;
            strLUT.u16Y = (MS_U16 *)(pIVar2[isoIdx].data + 0x202);
            strLUT.u16X = (MS_U16 *)((handle->iq).IQ_WDRLOC[0].data + 0x34);
            MVar3 = Interp_LUT_IQ_P(strLUT,(u32)puVar5[0x200]);
            puVar5[0x100] = (u16)(MVar3 << 2);
            puVar5 = puVar6;
        } while (puVar6 != (handle->IQAPI20).u16WDRCurveAdv_Line2);
        pMVar7 = (handle->iq).IQ_WDRLOC[0].data + 0x32;
        puVar5 = (handle->IQAPI20).u16WDRCurveAdv_Curve0 + 0xff;
        do
        {
            strLUT_00.u2NumOfPoints = 0x100;
            strLUT_00.u16Y = puVar6;
            strLUT_00.u16X = puVar4;
            pMVar7 = pMVar7 + 2;
            MVar3 = Interp_LUT_IQ_P(strLUT_00,(u32)*(u16 *)pMVar7);
            puVar5 = puVar5 + 1;
            *puVar5 = (u16)MVar3;
        } while (puVar5 != (handle->IQAPI20).u16WDRCurveAdv_Curvefinal + 0xff);
    }
    return 0;
}

int IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, unsigned char isoind)
{
    u16 uVar2;
    MS_U8 *pMVar3;
    MS_U16 *pMVar4;
    MS_U16 *pMVar5;
    WDRCurveAdv_AUTO_ATTR_t *pWVar6;
    MS_U8 *pMVar7;
    MS_U16 *pMVar8;
    int iVar9;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).WDRCurveFull.bEnable == SS_TRUE)
            return 0;
        if ((handle->IQAPI20).WDRCurveAdv.bEnable == SS_TRUE)
        {
            pMVar7 = (handle->iq_api20).IQ_WDRLOC[0].data + 0x32;
            pMVar8 = (handle->IQAPI20).u16WDRCurveAdv_Curvefinal;
            if ((handle->IQAPI20).WDRCurveAdv.enOpType == SS_OP_TYP_AUTO)
            {
                pWVar6 = &(handle->IQAPI20).WDRCurveAdv.stAuto;
                for (iVar9 = 0; iVar9 < 0x10; iVar9++)
                {
                    IQ_API20_WDRCurveAdv_SelAndCalCurve (handle,pWVar6->stParaAPI[0].u8CurveModeSel,pWVar6->stParaAPI[0].u16Slope, pWVar6->stParaAPI[0].u8TransitionPoint0, pWVar6->stParaAPI[0].u8TransitionPoint1, pWVar6->stParaAPI[0].u8SaturatedPoint);
                    IQ_API20_WDRCurveAdv_TransformFcCurveToGammaDomain(handle,iVar9);
                    pMVar3 = pMVar7;
                    pMVar4 = pMVar8;
                    do
                    {
                        uVar2 = *pMVar4;
                        if (0xffe < uVar2)
                            uVar2 = 0xfff;
                        *(u16 *)(pMVar3 + 2) = uVar2;
                        pMVar5 = pMVar4 + 1;
                        uVar2 = *pMVar4;
                        if (0xffe < uVar2)
                            uVar2 = 0xfff;
                        *(u16 *)(pMVar3 + 0x202) = uVar2;
                        pMVar3 = pMVar3 + 2;
                        pMVar4 = pMVar5;
                    } while ((handle->IQAPI20).u16WDRCurveAdv_BezierX != pMVar5);
                    pWVar6 = (WDRCurveAdv_AUTO_ATTR_t *)(pWVar6->stParaAPI + 1);
                    pMVar7 = pMVar7 + 0x4fe;
                }
            }
            else
            {
                IQ_API20_WDRCurveAdv_SelAndCalCurve (handle,(handle->IQAPI20).WDRCurveAdv.stManual.stParaAPI.u8CurveModeSel, (handle->IQAPI20).WDRCurveAdv.stManual.stParaAPI.u16Slope, (u16)(handle->IQAPI20).WDRCurveAdv.stManual.stParaAPI.u8TransitionPoint0, (u16)(handle->IQAPI20).WDRCurveAdv.stManual.stParaAPI.u8TransitionPoint1, (u16)(handle->IQAPI20).WDRCurveAdv.stManual.stParaAPI.u8SaturatedPoint);
                IQ_API20_WDRCurveAdv_TransformFcCurveToGammaDomain(handle,0);
                for (iVar9 = 0; iVar9 < 0x4fe0; iVar9 += 0x4fe)
                {
                    pMVar3 = pMVar7 + iVar9;
                    pMVar4 = pMVar8;
                    do
                    {
                        uVar2 = *pMVar4;
                        if (0xffe < uVar2)
                            uVar2 = 0xfff;
                        *(u16 *)(pMVar3 + 2) = uVar2;
                        pMVar5 = pMVar4 + 1;
                        uVar2 = *pMVar4;
                        if (0xffe < uVar2)
                            uVar2 = 0xfff;
                        *(u16 *)(pMVar3 + 0x202) = uVar2;
                        pMVar3 = pMVar3 + 2;
                        pMVar4 = pMVar5;
                    } while ((handle->IQAPI20).u16WDRCurveAdv_BezierX != pMVar5);
                }
            }
        }
        else
            IQ_API20_SET_WDR_LOC(handle,0);
        return 0;
    }
    return -1;
}

int IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, unsigned char isoind)
{
    WDRCurveFull_AUTO_ATTR_t *__src;
    WDRCurveFull_MANUAL_ATTR_t *__src_00;
    MS_U8 *__dest;
    WDRCurveFull_AUTO_ATTR_t *__src_01;
    MS_U8 *__dest_00;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).WDRCurveFull.bEnable == SS_TRUE)
        {
            __dest = (handle->iq_api20).IQ_WDRLOC[0].data + 0x34;
            __src_01 = &(handle->IQAPI20).WDRCurveFull.stAuto;
            __src_00 = &(handle->IQAPI20).WDRCurveFull.stManual;
            do
            {
                __dest_00 = __dest + 0x200;
                if ((handle->IQAPI20).WDRCurveFull.enOpType == SS_OP_TYP_AUTO)
                {
                    memcpy(__dest,__src_01,0x200);
                    __src = __src_01;
                }
                else
                {
                    memcpy(__dest,__src_00,0x200);
                    __src = (WDRCurveFull_AUTO_ATTR_t *)__src_00;
                }
                __dest = __dest + 0x4fe;
                memcpy(__dest_00,__src,0x200);
                __src_01 = (WDRCurveFull_AUTO_ATTR_t *)(__src_01->stParaAPI + 1);
            } while ((handle->iq_api20).IQ_SpikeNR[0].data + 0x34 != __dest);
        }
        else if ((handle->IQAPI20).WDRCurveAdv.bEnable == SS_TRUE)
        {
            IQ_API20_SET_WDRCurveAdv(handle,0);
        }
        else
            IQ_API20_SET_WDR_LOC(handle,0);
        return 0;
    }
    return -1;
}

int LutGen_GAMA_EFFECT(iq_handle_t *handle, short unsigned int *LutO, short unsigned int *LutI, short unsigned int *u16GamaLut, unsigned int Lev_bri, unsigned int Lev_lig, unsigned int Lev_cst)
{
    MS_S32 i;
    MS_S32 Lev_cst2, Lev_bri2, Lev_lig2;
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
    if (Lev_cst >= 50)
    {
        for (i = 0; i < 256; i++)
        {
            u16GamaLinI3 = (i == 255) ? 1023 : (i << 2);
            temp = CstMAXI3[i] * (Lev_cst2 - 64) + u16GamaLinI3 * (128 - Lev_cst2);
            u16GamaLut[i] = temp >> 6;
            if (i > 0 && u16GamaLut[i] == u16GamaLut[i - 1])
                u16GamaLut[i] = IQ_MIN(u16GamaLut[i - 1] + 1, 1023);
        }
    }
    else
    {
        for (i = 0; i < 256; i++)
        {
            u16GamaLinI3 = (i == 255) ? 1023 : (i << 2);
            temp = CstMINI3[i] * (64 - Lev_cst2) + u16GamaLinI3 * Lev_cst2;
            u16GamaLut[i] = temp >> 6;
            if (i > 0 && u16GamaLut[i] <= u16GamaLut[i - 1])
                u16GamaLut[i] = IQ_MIN(u16GamaLut[i - 1] + 1, 1023);
        }
    }
    gain = (Lev_bri2 > 64) ? (Lev_bri2 - 64) * BriMaxGain / 50 : -((64 - Lev_bri2) * BriMinGain / 50);
    offset = (Lev_lig2 - 64) * 6;
    for (i = 0; i < 256; i++)
        u16GamaLut[i] = IQ_MAX(IQ_MIN(((BriGainBase + gain) * u16GamaLut[i] + 500) / 1000 + offset, 1023), 0);
    for (i = 0; i < 256; i++)
    {
        LutO[i] = IQ_MIN(LutI[(u16GamaLut[i] * 255 + 511) / 1023], 1023);
        if (i > 0 && LutO[i] <= LutO[i - 1])
            LutO[i] = IQ_MIN(LutO[i - 1] + 1, 1023);
    }
    return 0;
}

int IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_U16 *srcG, *dstG, *tmpG;
    MS_U32 TempR, TempG, TempB;
    MS_U16 GMBlendRatio;
    MS_U32 Lev_cst = 50;
    MS_U32 Lev_bri = 50;
    MS_U32 Lev_lig = 50;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_GMA] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_EN) = 0;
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
            memcpy(handle->iq_api20.IQ_GAMA_C2A_ISP, handle->iq.IQ_GAMA_C2A_ISP, sizeof(handle->iq_api20.IQ_GAMA_C2A_ISP));
        if (handle->IQAPI20.BRI.bEnable != SS_FALSE || handle->IQAPI20.LIG.bEnable != SS_FALSE || handle->IQAPI20.CST.bEnable != SS_FALSE)
        {
            if (handle->IQAPI20.BRI.bEnable == SS_TRUE)
            {
                if (handle->IQAPI20.BRI.enOpType == SS_OP_TYP_AUTO)
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_BRI[i] = handle->IQAPI20.BRI.stAuto.stParaAPI[i].u32Lev;
                }
                else
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_BRI[i] = handle->IQAPI20.BRI.stManual.stParaAPI.u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                    handle->iq_api20.IQ_LEV_BRI[i] = 50;
            }
            if (handle->IQAPI20.LIG.bEnable == SS_TRUE)
            {
                if (handle->IQAPI20.LIG.enOpType == SS_OP_TYP_AUTO)
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_LIG[i] = handle->IQAPI20.LIG.stAuto.stParaAPI[i].u32Lev;
                }
                else
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_LIG[i] = handle->IQAPI20.LIG.stManual.stParaAPI.u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                    handle->iq_api20.IQ_LEV_LIG[i] = 50;
            }
            if (handle->IQAPI20.CST.bEnable == SS_TRUE)
            {
                if (handle->IQAPI20.CST.enOpType == SS_OP_TYP_AUTO)
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_CST[i] = handle->IQAPI20.CST.stAuto.stParaAPI[i].u32Lev;
                }
                else
                {
                    for (i = 0; i < ISO_INDMAX; i++)
                        handle->iq_api20.IQ_LEV_CST[i] = handle->IQAPI20.CST.stManual.stParaAPI.u32Lev;
                }
            }
            else
            {
                for (i = 0; i < ISO_INDMAX; i++)
                    handle->iq_api20.IQ_LEV_CST[i] = 50;
            }
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            dstG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_R);
            srcG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_G);
            tmpG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_LUT_B);
            if (handle->IQAPI20.BRI.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_BRI] == 0)
                Lev_bri = handle->iq_api20.IQ_LEV_BRI[i];
            if (handle->IQAPI20.LIG.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_LIG] == 0)
                Lev_lig = handle->iq_api20.IQ_LEV_LIG[i];
            if (handle->IQAPI20.CST.bEnable == SS_TRUE && handle->IQAPI20.BYPASS.BypassCHK[API20_CST] == 0)
                Lev_cst = handle->iq_api20.IQ_LEV_CST[i];
            if (handle->IQAPI20.BRI.bEnable == SS_TRUE || handle->IQAPI20.LIG.bEnable == SS_TRUE || handle->IQAPI20.CST.bEnable == SS_TRUE)
                LutGen_GAMA_EFFECT(handle, dstG, srcG, tmpG, Lev_bri, Lev_lig, Lev_cst);
            memcpy(srcG, dstG, 512);
            memcpy(tmpG, dstG, 512);
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_WDR_GBL(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_PFC(iq_handle_t *handle, unsigned char isoind)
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
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC_EX] != 1 && handle->IQAPI20.PFC_EX.bEnable != SS_TRUE)
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }
    else if (isoind != 0xFF)
        hal_IQ_API20_SET_ALL(handle, API20_PFC_EX, 0xFF);
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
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

int IQ_API20_SET_PFC_EX(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] != 1 && handle->IQAPI20.PFC.bEnable != SS_TRUE)
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }
    else if (isoind != 0xFF)
        hal_IQ_API20_SET_ALL(handle, API20_PFC, 0xFF);
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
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
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A0, sizeof(u8SatSft_M0A0));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_HUE_STR), handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8StrengthByHue, sizeof(handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8StrengthByHue));
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 1;
        }
    }
    return 0;
}

int IQ_API20_SET_DEFOG(iq_handle_t *handle, unsigned char isoind)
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

int IQ_API20_SET_RGBIR(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_U8 IrPosType;
    MS_U8 RemovelEn;
    MS_U16 RatioR[6] = {0};
    MS_U16 RatioG[6] = {0};
    MS_U16 RatioB[6] = {0};

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_RGBIR] == 1)
        {
            for (i = 0; i < ISO_INDMAX; i++)
                IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_EN) = 0;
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
    return -1;
}

int IQ_API20_SET_R2Y(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[API20_R2Y] == 1)
        {
            IQCFG_U8(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_EN) = 0;
        }
        else if (handle->IQAPI20.R2Y.bEnable == SS_TRUE)
        {
            IQCFG_U16(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_Y_ADD_16_POST_EN) = handle->IQAPI20.R2Y.stManual.stParaAPI.u8AddY16;
            for (i = 0; i < 9; i++)
                IQCFG_U16A(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_COEFF, i) = handle->IQAPI20.R2Y.stManual.stParaAPI.u16Matrix[i];
            IQCFG_U8(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_EN) = 1;
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_COLORTRANS(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j, k;
    MS_U16 Y_OFST;
    MS_U16 U_OFST;
    MS_U16 V_OFST;
    MS_S32 Y2R[3][3] = {{256, 0, 359}, {256, -88, -183}, {256, 453, 0}};
    MS_S32 R2Y[3][3] = {{77, 150, 29}, {-43, -85, 128}, {128, -107, -21}};
    MS_S32 Matrix[9] = {0};

    if (handle->iq_op != IQ_OP_STOP)
    {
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
                R2Y[i / 3][i % 3] = TwoComp2Int(handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16Matrix[i], 0x1FF);
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    for (k = 0; k < 3; k++)
                        Matrix[i * 3 + j] += roundRSl((MS_S64)(R2Y[i][k] * Y2R[k][j]), 8);
                }
            }
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_Y_OFFSET) = Y_OFST;
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_U_OFFSET) = U_OFST;
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_V_OFFSET) = V_OFST;
            for (i = 0; i < 9; i++)
                IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = interto_twos_complement(Matrix[i]);
            IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
            return 0;
        }
        return 0;
    }
    return -1;
}

int IQ_API20_SET_HDR(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i;
    MS_CAM_BOOL bNrEn;
    MS_U16 u16YwtTh1;
    MS_U16 u16YwtTh2;
    MS_U16 u16NoiseLevel[16];
    MS_U16 u16MotionTh;
    MS_U16 u16MotionAdjLut[7];

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR_EX] != 1 && handle->IQAPI20.HDR_EX.bEnable != SS_TRUE)
    {
        memcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }
    else if (isoind != 0xFF)
        hal_IQ_API20_SET_ALL(handle, API20_HDR_EX, 0xFF);
    if (handle->IQAPI20.BYPASS.BypassCHK[API20_HDR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 0;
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

int IQ_API20_SET_HDR_EX(iq_handle_t *handle, unsigned char isoind)
{
    MI_U8 *pMVar1;
    u16 uVar2;
    MS_U8 *pMVar3;
    MS_U8 *pMVar4;
    int iVar5;
    int iVar6;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x1a] == 1)
    {
        if (isoind != 0xff)
        {
LAB_00094dac:
            hal_IQ_API20_SET_ALL(handle,26,0xff);
            goto LAB_00094db6;
        }
LAB_00094e42:
        for (iVar5 = 0; iVar5 < 16; iVar5++)
            (handle->iq_api20).IQ_HDR[iVar5].data[0] = 0;
    }
    else
    {
        if ((handle->IQAPI20).HDR.bEnable == SS_TRUE)
        {
            if (isoind != 0xff) goto LAB_00094dac;
        }
        else
        {
            memcpy((handle->iq_api20).IQ_HDR,(handle->iq).IQ_HDR,0xec0);
LAB_00094db6:
            if ((handle->IQAPI20).BYPASS.BypassCHK[0x1a] == 1) goto LAB_00094e42;
        }
        if ((handle->IQAPI20).HDR_EX.bEnable == SS_TRUE)
        {
            pMVar3 = (handle->iq_api20).IQ_HDR[0].data + 0x82;
            do
            {
                *(MI_U16 *)(pMVar3 + -0x76) = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u16SensorExpRatio;
                pMVar3[-0x62] = (MS_U8)(handle->IQAPI20).HDR_EX.stManual.stParaAPI.bDynRatioEn;
                pMVar3[-100] = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel;
                pMVar3[-0x36] = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8YSrcSel;
                pMVar3[-0x30] = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel;
                pMVar3[-0x32] = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8MotionMaxVal;
                *(MI_U16 *)(pMVar3 + -2) = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u16MotionLumaTh;
                pMVar1 = (handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8MotionAdjSft;
                *(u32 *)pMVar3 = *(u32 *)pMVar1;
                *(u16 *)(pMVar3 + 4) = *(u16 *)((handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8MotionAdjSft + 4);
                *(u32 *)(pMVar3 + 0x14) = *(u32 *)pMVar1;
                uVar2 = *(u16 *)((handle->IQAPI20).HDR_EX.stManual.stParaAPI.u8MotionAdjSft + 4);
                ((IQ_HDR_CFG *)(pMVar3 + -0x82))->data[0] = 1;
                pMVar4 = pMVar3 + 0xec;
                *(u16 *)(pMVar3 + 0x18) = uVar2;
                pMVar3 = pMVar4;
            } while (pMVar4 != (handle->iq_api20).IQ_GAMA_16to12[0].data + 0x82);
        }
    }
    return 0;
}

int IQ_API20_SET_LSC(iq_handle_t *handle, unsigned char isoind)
{
    MS_U8 *pMVar2;
    MI_U16 *pMVar3;
    MI_U16 *pMVar4;
    MS_U8 *pMVar6;
    int iVar7;
    MI_U16 *pMVar5;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x23] == 1)
    {
        (handle->iq_api20).IQ_LSC[0].data[0] = 0;
        (handle->iq_api20).IQ_LSC[1].data[0] = 0;
        (handle->iq_api20).IQ_LSC[2].data[0] = 0;
    }
    else if ((handle->IQAPI20).LSC.bEnable == SS_TRUE)
    {
        pMVar3 = (handle->IQAPI20).LSC.u16RGainTable;
        pMVar2 = (handle->iq_api20).IQ_LSC[0].data + 10;
        for (iVar7 = 0; iVar7 < 3; iVar7++)
        {
            pMVar3 = pMVar3 + 0x20;
            *(MI_U16 *)(pMVar2 + -6) = (handle->IQAPI20).LSC.u16CenterX;
            *(MI_U16 *)(pMVar2 + -4) = (handle->IQAPI20).LSC.u16CenterY;
            *(u16 *)(pMVar2 + -2) = (u16)(handle->IQAPI20).LSC.u8Shift;
            pMVar4 = pMVar3 + -0x20;
            pMVar6 = pMVar2;
            do
            {
                pMVar5 = pMVar4 + 1;
                *(MI_U16 *)(pMVar6 + 2) = *pMVar4;
                *(MI_U16 *)(pMVar6 + 0x42) = pMVar4[0x60];
                *(MI_U16 *)(pMVar6 + 0x82) = pMVar4[0xc0];
                pMVar4 = pMVar5;
                pMVar6 = pMVar6 + 2;
            } while (pMVar3 != pMVar5);
            ((IQ_LSC_CFG *)(pMVar2 + -10))->data[0] = 1;
            pMVar2 = pMVar2 + 0xce;
        }
    }
    return 0;
}

inline int IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_ALSC(iq_handle_t *handle, unsigned char isoind)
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

inline int IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

inline int IQ_API20_SET_EFFECT(iq_handle_t *handle, unsigned char isoind)
{
    return 0;
}

int IQ_API20_SET_DUMMY(iq_handle_t *handle, unsigned char isoind)
{
    MS_S32 i, j;
    MS_S16 s16Dummy1[256];
    MS_S16 s16Dummy2[256];

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.DUMMY.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[255] == 255)
        {
            CamOsPrintf("[%s] Dummy0[0~3] = AE acc controls 3DNR MdTh and MdGain. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[0] = AEDiff_Th. If max of AE acc difference smaller than the value, MdTh and MdGain would be adjusted by the following ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[1] = MdTh_Ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[2] = MdGain_Ratio. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy0[3] = Log_En. \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy1[0] = IQ_BNR_WEI_X \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy1[1~32] = IQ_BNR_WEI_Y \n", __FUNCTION__);
            CamOsPrintf("[%s] Dummy2[0~15] = IQ_YEE_DTL_OFFSET \n", __FUNCTION__);
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
            {
                memcpy(s16Dummy1, handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1, sizeof(s16Dummy1));
                memcpy(s16Dummy2, handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy2, sizeof(s16Dummy2));
            }
            else
            {
                memcpy(s16Dummy1, handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1, sizeof(s16Dummy1));
                memcpy(s16Dummy2, handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2, sizeof(s16Dummy2));
            }
            if (s16Dummy1[0] != -1)
            {
                IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_X) = IQ_MINMAX(s16Dummy1[0], 0, 7);
            }
            else
                IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_X) = IQCFG_U8(handle->iq.IQ_BNR[i], IQ_BNR_WEI_X);
            if (s16Dummy1[1] != -1)
            {
                for (j = 0; j < 32; j++)
                    IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_Y + j) = IQ_MINMAX(s16Dummy1[j + 1], 0, 31);
            }
            else
            {
                for (j = 0; j < 32; j++)
                    IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_Y + j) = IQCFG_U8(handle->iq.IQ_BNR[i], IQ_BNR_WEI_Y + j);
            }
            if (s16Dummy2[0] != -1)
            {
                for (j = 0; j < 16; j++)
                    IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET + j) = IQ_MINMAX(s16Dummy2[j], 0, 255);
            }
            else if (handle->IQAPI20.SHP.bEnable == SS_TRUE || handle->IQAPI20.SHP_EX.bEnable == SS_TRUE)
            {
                MS_U8 u8DetailMotOffsetLutMax[16] = {0, 1, 2, 4, 6, 10, 12, 18, 24, 32, 42, 55, 85, 128, 190, 255};
                MS_U8 u8DetailMotOffsetLut[16];
                MS_U8 u8DetailMotOffset;
                u8DetailMotOffset = (handle->IQAPI20.SHP.enOpType == SS_OP_TYP_AUTO) ? handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DetailMotOffset : handle->IQAPI20.SHP.stManual.stParaAPI.u8DetailMotOffset;
                for (j = 0; j < 16; j++)
                    u8DetailMotOffsetLut[j] = u8DetailMotOffset * u8DetailMotOffsetLutMax[j] / 255;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET), u8DetailMotOffsetLut, sizeof(u8DetailMotOffsetLut));
            }
            else
            {
                for (j = 0; j < 16; j++)
                    IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET + j) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_DTL_OFFSET + j);
            }
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_X) = IQCFG_U8(handle->iq.IQ_BNR[i], IQ_BNR_WEI_X);
            for (j = 0; j < 32; j++)
                IQCFG_U8(handle->iq_api20.IQ_BNR[i], IQ_BNR_WEI_Y + j) = IQCFG_U8(handle->iq.IQ_BNR[i], IQ_BNR_WEI_Y + j);
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SHP.bEnable == SS_TRUE || handle->IQAPI20.SHP_EX.bEnable == SS_TRUE)
            {
                MS_U8 u8DetailMotOffsetLutMax[16] = {0, 1, 2, 4, 6, 10, 12, 18, 24, 32, 42, 55, 85, 128, 190, 255};
                MS_U8 u8DetailMotOffsetLut[16];
                MS_U8 u8DetailMotOffset;
                u8DetailMotOffset = (handle->IQAPI20.SHP.enOpType == SS_OP_TYP_AUTO) ? handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DetailMotOffset : handle->IQAPI20.SHP.stManual.stParaAPI.u8DetailMotOffset;
                for (j = 0; j < 16; j++)
                    u8DetailMotOffsetLut[j] = u8DetailMotOffset * u8DetailMotOffsetLutMax[j] / 255;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET), u8DetailMotOffsetLut, sizeof(u8DetailMotOffsetLut));
            }
            else
            {
                for (j = 0; j < 16; j++)
                    IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DTL_OFFSET + j) = IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_DTL_OFFSET + j);
            }
        }
    }
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_BNR);
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE);
    return 0;
}

int IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, unsigned char isoind)
{
    MS_U8 *pMVar1;
    short sVar2;
    char cVar3;
    short sVar4;
    u8 uVar5;
    short sVar6;
    MS_U8 *pMVar7;
    iq_handle_t *piVar8;
    iq_handle_t *piVar9;
    MS_U8 *pMVar10;
    int iVar11;
    IQ_SetMirrorFlip p_Var12;
    int iVar13;
    MS_U8 MVar14;
    MS_U8 *pMVar15;
    u16 uVar16;
    u8 *puVar17;
    short s16DummyEx0[256];
    short s16DummyEx1[256];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }
    pMVar10 = (handle->iq).IQ_YEE[0].data + 0x6b;
    pMVar15 = (handle->iq).IQ_SIIR[1].data + 0x1f;
    if ((handle->IQAPI20).DUMMY_EX.bEnable == SS_TRUE)
    {
        if ((handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx0[0xff] == 0xff)
        {
            CamOsPrintf("[%s] Dummy0[0~5] = IQ_YEE_SCALE_SFT_X \n",__FUNCTION__);
            CamOsPrintf("[%s] Dummy1[0~2] = IQ_NR3D_STICKY_SOLVER_EN, IQ_NR3D_STICKY_SOLVER_TH, IQ_NR3D_STICKY_SOLVER_EN_TH \n" ,__FUNCTION__);
            CamOsPrintf("[%s] Dummy3 = IQ_NR3D_HIST_MOT_MAP_SW \n",__FUNCTION__);
            CamOsPrintf("[%s] Dummy4 = ALSC table mirror/flip/rotate \n",__FUNCTION__);
        }
        memcpy(s16DummyEx0,&(handle->IQAPI20).DUMMY_EX.stManual,0x200);
        memcpy(s16DummyEx1,(handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx1,0x200);
        sVar2 = (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx3;
        sVar4 = (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx4;
        do
        {
            if (s16DummyEx0[0] == -1)
            {
                pMVar7 = pMVar10;
                do
                {
                    pMVar1 = pMVar7 + 1;
                    pMVar7[0x1d0f5] = *pMVar1;
                    pMVar7 = pMVar1;
                } while (pMVar1 != pMVar10 + 5);
            }
            else
            {
                iVar13 = 0;
                puVar17 = pMVar10 + 0x1d0f4;
                do
                {
                    sVar6 = s16DummyEx0[iVar13];
                    if (sVar6 < 0)
                    {
                        uVar5 = 0;
                    }
                    else
                    {
                        if (0xe < sVar6)
                        {
                            sVar6 = 0xf;
                        }
                        uVar5 = (u8)sVar6;
                    }
                    iVar13 = iVar13 + 1;
                    puVar17 = puVar17 + 1;
                    *puVar17 = uVar5;
                } while (iVar13 != 5);
            }
            pMVar10 = pMVar10 + 0x134;
        } while (pMVar10 != pMVar15);
        sVar6 = s16DummyEx1[0];
        if (0 < s16DummyEx1[0])
        {
            sVar6 = 1;
        }
        MVar14 = (MS_U8)sVar6;
        if (s16DummyEx1[0] < 0)
        {
            MVar14 = 0;
        }
        uVar16 = s16DummyEx1[1];
        if (0xffe < s16DummyEx1[1])
        {
            uVar16 = 0xfff;
        }
        if (s16DummyEx1[1] < 0)
        {
            uVar16 = 0;
        }
        sVar6 = 0xfff;
        if (s16DummyEx1[2] < 0x1000)
        {
            sVar6 = s16DummyEx1[2];
        }
        if (s16DummyEx1[2] < 0)
        {
            sVar6 = 0;
        }
        pMVar10 = (handle->iq_api20).IQ_NR3D[0].data + 0x14;
        piVar8 = handle;
        do
        {
            if (s16DummyEx1[0] == -1)
            {
                *pMVar10 = (piVar8->iq).IQ_NR3D[0].data[0x14];
                *(u16 *)(pMVar10 + 2) = *(u16 *)((piVar8->iq).IQ_NR3D[0].data + 0x16);
                *(u16 *)(pMVar10 + 4) = *(u16 *)((piVar8->iq).IQ_NR3D[0].data + 0x18);
            }
            else
            {
                *pMVar10 = MVar14;
                *(u16 *)(pMVar10 + 2) = uVar16;
                *(short *)(pMVar10 + 4) = sVar6;
            }
            piVar8 = (iq_handle_t *)((piVar8->iq).IQ_INIT[0].data + 200);
            pMVar10 = pMVar10 + 0x24e;
        } while ((IQ_FPN_CFG *)pMVar10 != (handle->iq_api20).IQ_FPN + 4);
        sVar6 = sVar2;
        if (0 < sVar2)
        {
            sVar6 = 1;
        }
        MVar14 = (MS_U8)sVar6;
        if (sVar2 < 0)
        {
            MVar14 = 0;
        }
        iVar13 = 0;
        do
        {
            if (sVar2 == -1)
            {
                uVar16 = (u16)(handle->iq).IQ_NR3D[0].data[iVar13 + 6];
                pMVar10 = (handle->iq_api20).IQ_BNR[0xb].data + iVar13;
            }
            else
            {
                pMVar10 = (MS_U8 *)(iVar13 + 0x1d71e);
            }
            iVar13 = iVar13 + 0x24e;
            if (sVar2 == -1)
            {
                pMVar10[0x11e] = (char)uVar16;
            }
            else
            {
                pMVar10[(int)((handle->iq).IRISOTbl + -1) + 0xe] = MVar14;
            }
        } while (iVar13 != 0x24e0);
        p_Var12 = handle->pIQ_SetMirrorFlip;
        if (sVar4 != -1)
        {
            if (sVar4 < 0)
            {
                cVar3 = 0;
            }
            else
            {
                if (6 < sVar4)
                {
                    sVar4 = 7;
                }
                cVar3 = (char)sVar4;
            }
            goto LAB_0009081a;
        }
    }
    else
    {
        do
        {
            pMVar7 = pMVar10;
            do
            {
                pMVar1 = pMVar7 + 1;
                pMVar7[0x1d0f5] = *pMVar1;
                pMVar7 = pMVar1;
            } while (pMVar1 != pMVar10 + 5);
            pMVar10 = pMVar10 + 0x134;
        } while (pMVar10 != pMVar15);
        pMVar10 = (handle->iq_api20).IQ_NR3D[0].data + 0x14;
        piVar8 = handle;
        do
        {
            piVar9 = (iq_handle_t *)((piVar8->iq).IQ_INIT[0].data + 200);
            *pMVar10 = (piVar8->iq).IQ_NR3D[0].data[0x14];
            *(u16 *)(pMVar10 + 2) = *(u16 *)((piVar8->iq).IQ_NR3D[0].data + 0x16);
            *(u16 *)(pMVar10 + 4) = *(u16 *)((piVar8->iq).IQ_NR3D[0].data + 0x18);
            pMVar10 = pMVar10 + 0x24e;
            piVar8 = piVar9;
        } while (piVar9 != (iq_handle_t *)((handle->iq).IQ_NR3D[0xd].data + 0xc6));
        for (iVar13 = 0; iVar13 < 16; iVar13++)
            (handle->iq_api20).IQ_NR3D[iVar13].data[6] = (handle->iq).IQ_NR3D[iVar13].data[6];
        p_Var12 = handle->pIQ_SetMirrorFlip;
    }
    cVar3 = 0;
LAB_0009081a:
    (*p_Var12)(handle,cVar3);
    (*handle->pIQ_IQTrigger)(handle,4,30);
    (*handle->pIQ_IQTrigger)(handle,4,2);
    (*handle->pIQ_IQTrigger)(handle,4,2);
    (*handle->pIQ_IQTrigger)(handle,4,'\f');
    return 0;
}

int IQ_API20_SET_TEMP(iq_handle_t *handle, unsigned char isoind)
{
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_ALL, ENU_BLKMAX);
    return 0;
}

int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version != 3)
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        return -1;
    }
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
    return ret;
}

int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version != 5)
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        return -1;
    }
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
    if (idx_total != 1)
    {
        if (idx_total == 2)
        {
            if (flag[0] == 0)
                idx_result[0] = 1;
            idx_result[1] = (flag[1] == 0) ? 2 : 1;
            idx_result[2] = (flag[2] == 0) ? 1 : 2;
        }
        else
        {
            idx_result[1] = 1;
            idx_result[2] = 2;
        }
    }
    else
    {
        ind = 0;
        if (flag[1] == 1)
            ind = 1;
        if (flag[2] == 1)
            ind = 2;
        idx_result[0] = ind;
        idx_result[1] = ind;
        idx_result[2] = ind;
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
        ret = -1;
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
        CamOsMemRelease(data);
    return ret;
}

int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version != 5)
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        return -1;
    }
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
    data->param = (LSC_CALI_CTRL *)CamOsMemCalloc(u8CctNum, sizeof(LSC_CALI_CTRL));
    data->result = (LSC_CALI_INFO_V5 *)CamOsMemCalloc(u8CctNum, sizeof(LSC_CALI_INFO_V5));
    for (idx = 0; idx < u8CctNum; idx++)
        data->result[idx].u2Tbl = (u16 **)Callocate2dArray(3, u32TableSize, sizeof(u16));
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
            offset += 1;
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
            offset += 3;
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
    if (idx_total != 1)
    {
        if (idx_total == 2)
        {
            if (flag[0] == 0)
                idx_result[0] = 1;
            idx_result[1] = (flag[1] == 0) ? 2 : 1;
            idx_result[2] = (flag[2] == 0) ? 1 : 2;
        }
        else
        {
            idx_result[1] = 1;
            idx_result[2] = 2;
        }
    }
    else
    {
        ind = 0;
        if (flag[1] == 1)
            ind = 1;
        if (flag[2] == 1)
            ind = 2;
        idx_result[0] = ind;
        idx_result[1] = ind;
        idx_result[2] = ind;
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
            memcpy(&iq_handle->IQAPI20.LSC.u16RGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[0], 32 * sizeof(u16));
            memcpy(&iq_handle->IQAPI20.LSC.u16GGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[1], 32 * sizeof(u16));
            memcpy(&iq_handle->IQAPI20.LSC.u16BGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[2], 32 * sizeof(u16));
        }
        IQ_API20_SET_LSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[API20_LSC] = 1;
        IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[API20_ALSC] = 1;
    }
    for (idx = 0; idx < u8CctNum; idx++)
        Decallocate2dArray((void **)data->result[idx].u2Tbl);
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
        CamOsMemRelease(data);
    return ret;
}

int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version != 4)
    {
        CamOsPrintf("[%s] not support version %d", __FUNCTION__, calibration_version);
        return -1;
    }
    SDC_CALI_DATA_V4 *data = (SDC_CALI_DATA_V4 *)pData;
    MS_U32 idx;
    MS_U32 u32TableSize = data->param.u2TableSize;
    SDC_CALI_INFO_V4 *pPixelInfo;
    if (u32TableSize > 256)
    {
        CamOsPrintf("[%s][Error] Table size (%d) is larger than %d !!\n", __FUNCTION__, u32TableSize, 256);
        ret = -1;
    }
    if (data->param.eItem != eSDC_CALI_MIXER)
    {
        CamOsPrintf("[%s][Error] Item (%d) is not mixer mode !!\n", __FUNCTION__, data->param.eItem);
        return -1;
    }
    if (ret == 0)
    {
        pPixelInfo = (SDC_CALI_INFO_V4 *)((MS_U8 *)pData + sizeof(ISP_CALI_HEADER) + sizeof(SDC_CALI_CTRL_V4) + 2 * u32TableSize * sizeof(SDC_CALI_INFO_V4));
        IQCFG_U8(iq_handle->iq.IQ_SDC[0], IQ_SDC_EN) = 1;
        for (idx = 0; idx < 256; idx++)
            IQCFG_U32A(iq_handle->iq.IQ_SDC[0], IQ_SDC_TBL, idx) = (pPixelInfo[idx].mode << 24) + (pPixelInfo[idx].y << 12) + pPixelInfo[idx].x;
        iq_handle->pIQ_IQTrigger(iq_handle, IQ_IP_TRIG_CCT, ENU_SDC);
        return ret;
    }
    return ret;
}

unsigned int hal_IQ_API20_API2IP(unsigned int omxind)
{
    return 0;
}

unsigned int hal_IQ_API20_IP2API(unsigned int blk_ind)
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
            retIP = IQ_API4(API20_ALSC, API20_ALSC_CTRL, API20_NONE, API20_NONE);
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

short unsigned int hal_IQ_API20_EnGet(iq_handle_t *handle, unsigned char omxind, short unsigned int *LevArr)
{
    IQ_EN IVar5;

    switch (omxind)
    {
        case API20_FPN:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.FPN.bEnable;
            break;
        case API20_CCM:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.CCM.bEnable;
            break;
        case API20_SAT:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.SAT.bEnable;
            break;
        case API20_OBC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.OBC.bEnable;
            break;
        case API20_OBC_P1:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.OBC_P1.bEnable;
            break;
        case API20_FCOLOR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.FCOLOR.bEnable;
            break;
        case API20_CR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.CR.bEnable;
            break;
        case API20_NR_DeSpike:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.NRDeSpike.bEnable;
            break;
        case API20_SHP:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.SHP.bEnable;
            break;
        case API20_NR_3D:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.NR3D.bEnable;
            break;
        case API20_BRI:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.BRI.bEnable;
            break;
        case API20_LIG:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.LIG.bEnable;
            break;
        case API20_CST:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.CST.bEnable;
            break;
        case API20_GMA:
            IVar5 = ((((handle->IQAPI20).BRI.bEnable == SS_FALSE) && ((handle->IQAPI20).LIG.bEnable == SS_FALSE)) && ((handle->IQAPI20).CST.bEnable == SS_FALSE)) ? (handle->IQAPI20).GMA.bEnable & 0xff : IQ_ON;
            break;
        case API20_CTG:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.CTG.bEnable;
            break;
        case API20_NR_NLM:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.NRNlm.bEnable;
            break;
        case API20_DEFOG:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DEFOG.bEnable;
            break;
        case API20_DPC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DPC.bEnable;
            break;
        case API20_HSV:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.HSV.bEnable;
            break;
        case API20_WDR_LOC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.WDR.bEnable;
            break;
        case API20_RGBIR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.RGBIR.bEnable;
            break;
        case API20_YUVGMA:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.YUVGMA.bEnable;
            break;
        case API20_COLORTRANS:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.COLORTRANS.bEnable;
            break;
        case API20_HDR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.HDR.bEnable;
            break;
        case API20_EFFECT:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.EFFECT.bEnable;
            break;
        case API20_PFC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.PFC.bEnable;
            break;
        case API20_SIIR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.SIIR.bEnable;
            break;
        case API20_DM:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DM.bEnable;
            break;
        case API20_NR_3D_P1:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.NR3D_P1.bEnable;
            break;
        case API20_WDRCurveAdv:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.WDRCurveAdv.bEnable;
            break;
        case API20_MXNR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.MXNR.bEnable;
            break;
        case API20_R2Y:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.R2Y.bEnable;
            break;
        case API20_LSC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.LSC.bEnable;
            break;
        case API20_LSC_CTRL:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.LSC_CTRL.bEnable;
            break;
        case API20_ALSC:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.ALSC.bEnable;
            break;
        case API20_ALSC_CTRL:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.ALSC_CTRL.bEnable;
            break;
        case API20_DPC_CLUSTER:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DPC_CLUSTER.bEnable;
            break;
        case API20_PFC_EX:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.PFC_EX.bEnable;
            break;
        case API20_HDR_EX:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.HDR_EX.bEnable;
            break;
        case API20_SHP_EX:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.SHP_EX.bEnable;
            break;
        case API20_NR_3D_EX:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.NR3D_EX.bEnable;
            break;
        case API20_GNR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.GNR.bEnable;
            break;
        case API20_DUMMY:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DUMMY.bEnable;
            break;
        case API20_DUMMY_EX:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.DUMMY_EX.bEnable;
            break;
        case API20_WDRCurveFull:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.WDRCurveFull.bEnable;
            break;
        case API20_ADAPTIVE_GMA:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.ADAPT_GMA.bEnable;
            break;
        case API20_XNR:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.XNR.bEnable;
            break;
        case API20_TEMP:
            IVar5 = (IQ_EN)(u8)handle->IQAPI20.TEMP.bEnable;
            break;
        default:
            IVar5 = IQ_OFF;
            break;
    }
    if (handle->uIQapi_reset == (omxind))
    {
        IVar5 = IQ_OFF;
    }
    else if (handle->uIQapi_reset == 0x34)
        IVar5 = IQ_OFF;
    handle->doAPIen[(omxind)] = IVar5;
    return (MS_U16)IVar5;
}

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle)
{
}

int hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2)
{
    IQ_GAMA_C2A_ISP_CFG *pIVar1;
    MS_U8 MVar2;
    u8 bVar3;
    MS_U32 *pMVar5;
    NRChroma_Adv_PARAM_t *pNVar6;
    MI_ISP_IQ_OBC_TYPE_t *pMVar7;
    LEVEL_BASE_PARAM_t *pLVar8;
    WDRCurveAdv_PARAM_t *pWVar9;
    DEFOG_PARAM_t *pDVar10;
    DUMMY_ATTR_t *pDVar11;
    TEMP_PARAM_t *pTVar12;
    TEMP_MANUAL_ATTR_t *pTVar13;
    MI_U8 MVar14;
    u16 uVar15;
    MI_U32 *pMVar16;
    MI_U16 *pMVar17;
    IQ_R2Y_CFG *pIVar19;
    IQ_COLORTRANS_CFG *pIVar20;
    MI_U16 *pMVar21;
    MI_U16 *pMVar22;

    MI_U16 (*__dest) [459];
    DUMMY_AUTO_ATTR_t *pDVar23;
    MI_U8 *pMVar24;
    int iVar25;
    YUVGAMMA_MANUAL_ATTR_t *pYVar26;
    YUVGAMMA_AUTO_ATTR_t *pYVar27;
    IQAPI20_t *pIVar28;
    BRIGHTNESS_MANUAL_ATTR_t *pBVar29;
    RGBGAMMA_AUTO_ATTR_t *pRVar30;
    HSV_AUTO_ATTR_t *pHVar31;
    IQ_R2Y_CFG *pIVar32;
    R2Y_MANUAL_ATTR_t *pRVar33;
    IQ_COLORTRANS_CFG *pIVar34;
    DEFOG_AUTO_ATTR_t *pDVar35;
    MI_U16 *pMVar36;
    u32 uVar37;
    MI_U16 MVar38;
    NRChroma_Adv_AUTO_ATTR_t *pNVar39;
    int iVar40;
    u32 uVar41;
    RGBMATRIX_MANUAL_ATTR_t *pRVar42;
    BRIGHTNESS_AUTO_ATTR_t *pBVar43;
    RGBGAMMA_MANUAL_ATTR_t *pRVar44;
    IQ_R2Y_CFG *pIVar45;
    int iVar46;
    DUMMY_AUTO_ATTR_t *pDVar47;
    MI_U16 MVar48;
    IQAPI20_Trigger *pIVar49;
    MI_U8 *pMVar50;
    MS_U8 *pMVar51;
    int iVar52;
    MS_U8 *pMVar53;
    YUVGAMMA_AUTO_ATTR_t *pYVar54;
    u32 uVar55;
    OBC_AUTO_ATTR_t *pOVar56;
    FALSECOLOR_AUTO_ATTR_t *pFVar57;
    MI_U8 *pMVar58;
    LIGHTNESS_AUTO_ATTR_t *pLVar59;
    CONTRAST_AUTO_ATTR_t *pCVar60;
    IQ_GAMA_C2A_ISP_CFG *pIVar61;
    MS_U8 *pMVar62;
    HSV_MANUAL_ATTR_t *pHVar63;
    HSV_MANUAL_ATTR_t *pHVar64;
    HSV_MANUAL_ATTR_t *pHVar65;
    HSV_AUTO_ATTR_t *pHVar66;
    WDRCurveAdv_AUTO_ATTR_t *pWVar67;
    WDRCurveFull_AUTO_ATTR_t *__dest_00;
    u32 *puVar68;
    DUMMY_MANUAL_ATTR_t *pDVar69;
    DUMMY_MANUAL_ATTR_t *pDVar70;
    DUMMY_EX_MANUAL_ATTR_S *pDVar72;
    u32 *puVar74;
    TEMP_AUTO_ATTR_t *pTVar75;
    IQAPI20_t *pIVar76;
    RGBGAMMA_AUTO_ATTR_t *pRVar77;
    WDRCurveFull_MANUAL_ATTR_t *__dest_01;
    MI_U16 (*__dest_02) [459];
    MI_U8 *pMVar78;
    MS_U8 *pMVar79;
    MS_U8 *local_5c;
    MI_U16 R2Y[9] = {66, 129, 25, 986, 950, 112, 112, 930, 1006};
    MI_U8 u8TemperatureLut[16] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150};
    DUMMY_MANUAL_ATTR_t *pDVar71;
    DUMMY_EX_MANUAL_ATTR_S *pDVar73;
    pIVar49 = &handle2->APITrigger;
    do
    {
        pMVar5 = pIVar49->APICHK;
        pIVar49->APICHK[0] = 0;
        ((IQAPI_Bypass *)(pIVar49 + 1))->BypassCHK[0] = 0;
        pIVar49 = (IQAPI20_Trigger *)(pMVar5 + 1);
    } while ((IQAPI20_Trigger *)(pMVar5 + 1) != (IQAPI20_Trigger *)&handle2->BYPASS);
    memcpy((handle1->iq_api20).IQ_DM,(handle1->iq).IQ_DM,0x1e0);
    (handle2->DM).bEnable = SS_FALSE;
    (handle2->DM).stManual.stParaAPI.u8DirThrd = (handle1->iq_sub).IQ_DM.data[8];
    (handle2->DM).stManual.stParaAPI.u8EdgeSmoothThrdY = (handle1->iq_sub).IQ_DM.data[0xc];
    (handle2->DM).stManual.stParaAPI.u8EdgeSmoothThrdC = (handle1->iq_sub).IQ_DM.data[10];
    memcpy((handle1->iq_api20).IQ_PFC,(handle1->iq).IQ_PFC,0x660);
    (handle2->PFC).bEnable = SS_FALSE;
    (handle2->PFC).enOpType = SS_OP_TYP_AUTO;
    (handle2->PFC).stManual.stParaAPI.u8Strength = (handle1->iq_sub).IQ_PFC.data[0x5c];
    (handle2->PFC).stManual.stParaAPI.u8UStrength = (handle1->iq_sub).IQ_PFC.data[0x5e];
    (handle2->PFC).stManual.stParaAPI.u8VStrength = (handle1->iq_sub).IQ_PFC.data[0x60];
    *(u32 *)(handle2->PFC).stManual.stParaAPI.u8StrengthByY = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x3e);
    *(u32 *)((handle2->PFC).stManual.stParaAPI.u8StrengthByY + 4) = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x42);
    (handle2->PFC).stManual.stParaAPI.u8FlatProtect = (handle1->iq_sub).IQ_PFC.data[0x5a];
    (handle2->PFC).stManual.stParaAPI.u8SatByY[0] = (handle1->iq_sub).IQ_PFC.data[0x28];
    (handle2->PFC).stManual.stParaAPI.u8SatByY[1] = (handle1->iq_sub).IQ_PFC.data[0x24];
    (handle2->PFC).stManual.stParaAPI.u8SatSrcSel = (handle1->iq_sub).IQ_PFC.data[0x46];
    *(u32 *)(handle2->PFC).stManual.stParaAPI.u8StrengthByContrast = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x50);
    *(u32 *)((handle2->PFC).stManual.stParaAPI.u8StrengthByContrast + 4) = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x54);
    pMVar53 = (handle1->iq).IQ_PFC[0].data + 0x3e;
    pMVar24 = (handle2->PFC).stAuto.stParaAPI[0].u8StrengthByY;
    do
    {
        pMVar50 = pMVar24 + 0x17;
        ((PFC_PARAM_t *)(pMVar24 + -3))->u8Strength = pMVar53[0x1e];
        pMVar24[-2] = pMVar53[0x20];
        pMVar24[-1] = pMVar53[0x22];
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        *(u32 *)(pMVar24 + 4) = *(u32 *)(pMVar53 + 4);
        pMVar24[8] = pMVar53[0x1c];
        pMVar24[9] = pMVar53[-0x16];
        pMVar24[10] = pMVar53[-0x1a];
        pMVar24[0xb] = pMVar53[8];
        *(u32 *)(pMVar24 + 0xc) = *(u32 *)(pMVar53 + 0x12);
        *(u32 *)(pMVar24 + 0x10) = *(u32 *)(pMVar53 + 0x16);
        pMVar53 = pMVar53 + 0x66;
        pMVar24 = pMVar50;
    } while (pMVar50 != (handle2->PFC).stManual.stParaAPI.u8StrengthByY);
    (handle2->PFC).bEnable = SS_FALSE;
    (handle2->PFC_EX).stManual.stParaAPI.bDbgEn = (u32)(handle1->iq_sub).IQ_PFC.data[6];
    (handle2->PFC_EX).stManual.stParaAPI.bGSkipEn = (u32)(handle1->iq_sub).IQ_PFC.data[0x62];
    (handle2->PFC_EX).stManual.stParaAPI.u8SatMaskSel = (handle1->iq_sub).IQ_PFC.data[0x20];
    (handle2->PFC_EX).stManual.stParaAPI.bSatAmpEn = (u32)(handle1->iq_sub).IQ_PFC.data[4];
    *(u32 *)(handle2->PFC_EX).stManual.stParaAPI.u8StrengthByHue = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x2a);
    *(u32 *)((handle2->PFC_EX).stManual.stParaAPI.u8StrengthByHue + 4) = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x2e);
    *(u32 *)((handle2->PFC_EX).stManual.stParaAPI.u8StrengthByHue + 8) = *(u32 *)((handle1->iq_sub).IQ_PFC.data + 0x32);
    memcpy((handle1->iq_api20).IQ_NR3D,(handle1->iq).IQ_NR3D,0x24e0);
    (handle2->NR3D).bEnable = SS_FALSE;
    (handle2->NR3D).enOpType = SS_OP_TYP_AUTO;
    (handle2->NR3D).stManual.stParaAPI.u8MdThd = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_NR3D.data + 0x16a);
    (handle2->NR3D).stManual.stParaAPI.u16MdGain = *(MI_U16 *)((handle1->iq_sub).IQ_NR3D.data + 0x16c) ;
    (handle2->NR3D).stManual.stParaAPI.u8TfStr = (handle1->iq_sub).IQ_NR3D.data[0x10];
    (handle2->NR3D).stManual.stParaAPI.u8TfStrEx = (handle1->iq_sub).IQ_NR3D.data[0x12];
    pMVar24 = (handle2->NR3D).stManual.stParaAPI.u8MdThdByY;
    do
    {
        pMVar50 = pMVar24 + 1;
        *pMVar24 = '@';
        pMVar24[0x10] = '@';
        pMVar24 = pMVar50;
    } while (pMVar50 != (handle2->NR3D).stManual.stParaAPI.u8MdGainByY);
    pMVar24 = (handle2->NR3D).stManual.stParaAPI.u8M2SLut;
    pMVar53 = (handle1->iq_sub).IQ_NR3D.data + 0x1a;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar24 = pMVar24 + 4;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_NR3D.data + 0x2a);
    pMVar36 = (handle2->NR3D).stManual.stParaAPI.u16TfLut;
    pMVar53 = (handle1->iq_sub).IQ_NR3D.data + 0x1fe;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        pMVar36 = pMVar36 + 2;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_NR3D.data + 0x21e);
    pMVar53 = (handle1->iq_sub).IQ_NR3D.data + 0x2a;
    pMVar24 = (handle2->NR3D).stManual.stParaAPI.u8YSfBlendLut;
    do
    {
        pMVar51 = pMVar53 + 1;
        *pMVar24 = 16 - *pMVar53;
        pMVar53 = pMVar51;
        pMVar24 = pMVar24 + 1;
    } while (pMVar51 != (handle1->iq_sub).IQ_NR3D.data + 0x3a);
    iVar52 = (u32)(handle1->iq_sub).IQ_NR3D.data[0x3a] - (u32)(handle1->iq_sub).IQ_NR3D.data[0x2a];
    if (iVar52 >= 0)
    {
        if (0xf < iVar52)
            iVar52 = 0x10;
        MVar14 = (MI_U8)iVar52;
    }
    else
        MVar14 = 0;
    (handle2->NR3D).stManual.stParaAPI.u8YSfBlendOffset = MVar14;
    pMVar24 = (handle2->NR3D).stAuto.stParaAPI[0].u8YSfBlendLut;
    pMVar53 = (handle1->iq).IQ_NR3D[0].data + 0x1a;
    do
    {
        ((NR3D_PARAM_t *)(pMVar24 + -0x56))->u8MdThd = (MI_U8)*(u16 *)(pMVar53 + 0x150);
        *(MI_U16 *)(pMVar24 + -0x54) = *(MI_U16 *)(pMVar53 + 0x152);
        pMVar24[-0x52] = pMVar53[-10];
        pMVar24[-0x51] = pMVar53[-8];
        pMVar50 = pMVar24 + -0x50;
        for (iVar52 = 0; iVar52 < 0x10; iVar52++)
        {
            *pMVar50 = '@';
            pMVar50[0x10] = '@';
            pMVar50 = pMVar50 + 1;
        }
        pMVar50 = pMVar24 + -0x30;
        pMVar51 = pMVar53;
        do
        {
            pMVar79 = pMVar51 + 4;
            *(u32 *)pMVar50 = *(u32 *)pMVar51;
            pMVar50 = pMVar50 + 4;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0x10);
        pMVar36 = (MI_U16 *)(pMVar24 + -0x20);
        pMVar51 = pMVar53 + 0x1e4;
        do
        {
            pMVar79 = pMVar51 + 4;
            *(u32 *)pMVar36 = *(u32 *)pMVar51;
            pMVar36 = pMVar36 + 2;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0x204);
        pMVar50 = pMVar24;
        pMVar51 = pMVar53 + 0x10;
        for (iVar52 = 0; iVar52 < 0x10; iVar52++)
        {
            *pMVar50 = 16 - *pMVar51;
            pMVar50 = pMVar50 + 1;
            pMVar51 = pMVar51 + 1;
        }
        iVar52 = (u32)pMVar53[0x20] - (u32)pMVar53[0x10];
        if (iVar52 >= 0)
        {
            if (0xf < iVar52)
                iVar52 = 0x10;
            MVar14 = (MI_U8)iVar52;
        }
        else
            MVar14 = 0;
        pMVar53 = pMVar53 + 0x24e;
        pMVar24[0x10] = MVar14;
        pMVar24 = pMVar24 + 0x68;
    } while ((IQ_FPN_CFG *)pMVar53 != (handle1->iq).IQ_FPN + 10);
    (handle2->NR3D_EX).bEnable = SS_FALSE;
    (handle2->NR3D_EX).stManual.stParaAPI.bAREn = (u32)(handle1->iq_sub).IQ_NR3D.data[2];
    *(u16 *)(handle2->NR3D_EX).stManual.stParaAPI.u8ARLumaTh = *(u16 *)((handle1->iq_sub).IQ_NR3D.data + 10);
    *(u16 *)(handle2->NR3D_EX).stManual.stParaAPI.u8ARMotTh = *(u16 *)((handle1->iq_sub).IQ_NR3D.data + 8);
    (handle2->NR3D_EX).stManual.stParaAPI.bPREn = (u32)(handle1->iq_sub).IQ_NR3D.data[0x21e];
    (handle2->NR3D_EX).stManual.stParaAPI.u16PRDiffTh = *(MI_U16 *)((handle1->iq_sub).IQ_NR3D.data + 0x220);
    *(u32 *)(handle2->NR3D_EX).stManual.stParaAPI.u8PRRatioConf = *(u32 *)((handle1->iq_sub).IQ_NR3D.data + 0x22a);
    *(u16 *)(handle2->NR3D_EX).stManual.stParaAPI.u8PRContrastTh = *(u16 *)((handle1->iq_sub).IQ_NR3D.data + 0x226);
    *(u16 *)(handle2->NR3D_EX).stManual.stParaAPI.u8PRMotTh = *(u16 *)((handle1->iq_sub).IQ_NR3D.data + 0x222);
    memcpy((handle1->iq_api20).IQ_SIIR,(handle1->iq).IQ_SIIR,0x4c0);
    memcpy((handle1->iq_api20).IQ_UVM,(handle1->iq).IQ_UVM,0x160);
    (handle2->SIIR).bEnable = SS_FALSE;
    (handle2->SIIR).enOpType = SS_OP_TYP_AUTO;
    *(u32 *)(handle2->SIIR).stManual.stParaAPI.u8StrengthByY = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x1a);
    *(u32 *)((handle2->SIIR).stManual.stParaAPI.u8StrengthByY + 4) = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x1e);
    *(u32 *)(handle2->SIIR).stManual.stParaAPI.u8StrengthByYEdge = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x12);
    *(u32 *)((handle2->SIIR).stManual.stParaAPI.u8StrengthByYEdge + 4) = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x16);
    *(u32 *)(handle2->SIIR).stManual.stParaAPI.u8StrengthByCEdge = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x22);
    *(u32 *)((handle2->SIIR).stManual.stParaAPI.u8StrengthByCEdge + 4) = *(u32 *)((handle1->iq_sub).IQ_SIIR.data + 0x26);
    (handle2->SIIR).stManual.stParaAPI.u8MaxStrength = (handle1->iq_sub).IQ_SIIR.data[8];
    (handle2->SIIR).stManual.stParaAPI.u8StaticLimitRatio = (handle1->iq_sub).IQ_SIIR.data[0xc];
    (handle2->SIIR).stManual.stParaAPI.u8MotionClip = (handle1->iq_sub).IQ_SIIR.data[0x10];
    bVar3 = (handle1->iq_sub).IQ_UVM.data[4];
    (handle2->SIIR).stManual.stParaAPI.u8MotionColorRecover = 0xff;
    iVar52 = (u32)bVar3 * -0xff;
    iVar25 = iVar52 + 0x7f80;
    if (iVar25 < 0)
        iVar25 = iVar52 + 0x7fff;
    (handle2->SIIR).stManual.stParaAPI.u8MotionColorReduce = (MI_U8)(iVar25 >> 7);
    (handle2->SIIR).stManual.stParaAPI.u8PreStrength = (handle1->iq_sub).IQ_UVM.data[2];
    pNVar39 = &(handle2->SIIR).stAuto;
    pMVar53 = (handle1->iq).IQ_UVM[0].data + 2;
    pMVar51 = (handle1->iq).IQ_SIIR[0].data + 0x1a;
    do
    {
        pNVar6 = pNVar39->stParaAPI;
        *(u32 *)pNVar39->stParaAPI[0].u8StrengthByY = *(u32 *)pMVar51;
        *(u32 *)(pNVar39->stParaAPI[0].u8StrengthByY + 4) = *(u32 *)(pMVar51 + 4);
        *(u32 *)pNVar39->stParaAPI[0].u8StrengthByYEdge = *(u32 *)(pMVar51 + -8);
        *(u32 *)(pNVar39->stParaAPI[0].u8StrengthByYEdge + 4) = *(u32 *)(pMVar51 + -4);
        *(u32 *)pNVar39->stParaAPI[0].u8StrengthByCEdge = *(u32 *)(pMVar51 + 8);
        *(u32 *)(pNVar39->stParaAPI[0].u8StrengthByCEdge + 4) = *(u32 *)(pMVar51 + 0xc);
        pNVar39->stParaAPI[0].u8MaxStrength = pMVar51[-0x12];
        pNVar39->stParaAPI[0].u8StaticLimitRatio = pMVar51[-0xe];
        pNVar39->stParaAPI[0].u8MotionClip = pMVar51[-10];
        bVar3 = pMVar53[2];
        pNVar39->stParaAPI[0].u8MotionColorRecover = 0xff;
        iVar52 = (u32)bVar3 * -0xff + 0x7f80;
        if (iVar52 < 0)
            iVar52 = (u32)bVar3 * -0xff + 0x7fff;
        pNVar39->stParaAPI[0].u8MotionColorReduce = (MI_U8)(iVar52 >> 7);
        pNVar39->stParaAPI[0].u8PreStrength = *pMVar53;
        pNVar39 = (NRChroma_Adv_AUTO_ATTR_t *)(pNVar6 + 1);
        pMVar53 = pMVar53 + 0x16;
        pMVar51 = pMVar51 + 0x4c;
    } while ((NRChroma_Adv_AUTO_ATTR_t *)(pNVar6 + 1) != (NRChroma_Adv_AUTO_ATTR_t *)&(handle2->SIIR).stManual);
    memcpy((handle1->iq_api20).IQ_MXNR,(handle1->iq).IQ_MXNR,0x1a0);
    (handle2->MXNR).bEnable = SS_FALSE;
    (handle2->MXNR).enOpType = SS_OP_TYP_AUTO;
    (handle2->MXNR).stManual.stParaAPI.u8MatchRatio = 31 - (handle1->iq_sub).IQ_MXNR.data[4];
    (handle2->MXNR).stManual.stParaAPI.u16UvTh = *(MI_U16 *)((handle1->iq_sub).IQ_MXNR.data + 8);
    pMVar53 = (handle1->iq_sub).IQ_MXNR.data + 10;
    pMVar36 = (handle2->MXNR).stManual.stParaAPI.u16StrengthByCEdge;
    do
    {
        pMVar53 = pMVar53 + 2;
        *pMVar36 = 0x1ff - *(short *)pMVar53;
        pMVar36 = pMVar36 + 1;
    } while (pMVar53 != (handle1->iq_sub).IQ_MXNR.data + 0x16);
    pMVar36 = (handle2->MXNR).stAuto.stParaAPI[0].u16StrengthByCEdge;
    pMVar53 = (handle1->iq).IQ_MXNR[0].data + 0x16;
    for (iVar52 = 0; iVar52 < 0x1a0; iVar52 += 0x1a)
    {
        ((NRChroma_PARAM_t *)(pMVar36 + -2))->u8MatchRatio = 31 - pMVar53[-0x12];
        pMVar36[-1] = *(MI_U16 *)(pMVar53 + -0xe);
        pMVar51 = pMVar53 + -0xc;
        pMVar17 = pMVar36;
        do
        {
            pMVar79 = pMVar51;
            pMVar51 = pMVar79 + 2;
            *pMVar17 = 0x1ff - *(short *)pMVar51;
            pMVar17 = pMVar17 + 1;
        } while (pMVar51 != pMVar53);
        pMVar36 = pMVar36 + 8;
        pMVar53 = pMVar79 + 0x1c;
    }
    memcpy((handle1->iq_api20).IQ_YUVGAMA,(handle1->iq).IQ_YUVGAMA,0x40e0);
    (handle2->YUVGMA).bEnable = SS_FALSE;
    (handle2->YUVGMA).enOpType = SS_OP_TYP_AUTO;
    pYVar26 = &(handle2->YUVGMA).stManual;
    pMVar53 = (handle1->iq_sub).IQ_YUVGAMA.data + 2;
    for (iVar52 = 0; iVar52 < 0x100; iVar52++)
    {
        (pYVar26->stParaAPI).u16LutY[0] = *(MI_U16 *)(pMVar53 + 2);
        if (iVar52 < 0x80)
        {
            (pYVar26->stParaAPI).u16LutU[0] = *(MI_U16 *)(pMVar53 + 0x202);
            (pYVar26->stParaAPI).u16LutV[0] = *(MI_U16 *)(pMVar53 + 0x302);
        }
        pYVar26 = (YUVGAMMA_MANUAL_ATTR_t *)((pYVar26->stParaAPI).u16LutY + 1);
        pMVar53 = pMVar53 + 2;
    }
    pYVar54 = &(handle2->YUVGMA).stAuto;
    for (iVar52 = 0; iVar52 < 0x40e0; iVar52 += 0x40e)
    {
        pMVar53 = (handle1->iq).IQ_YUVGAMA[0].data + iVar52 + 2;
        pYVar27 = pYVar54;
        for (iVar25 = 0; iVar25 < 0x100; iVar25++)
        {
            pYVar27->stParaAPI[0].u16LutY[0] = *(MI_U16 *)(pMVar53 + 2);
            if (iVar25 < 0x80)
            {
                pYVar27->stParaAPI[0].u16LutU[0] = *(MI_U16 *)(pMVar53 + 0x202);
                pYVar27->stParaAPI[0].u16LutV[0] = *(MI_U16 *)(pMVar53 + 0x302);
            }
            pMVar53 = pMVar53 + 2;
            pYVar27 = (YUVGAMMA_AUTO_ATTR_t *)(pYVar27->stParaAPI[0].u16LutY + 1);
        }
        pYVar54 = (YUVGAMMA_AUTO_ATTR_t *)(pYVar54->stParaAPI + 1);
    }
    memcpy((handle1->iq_api20).IQ_SpikeNR,(handle1->iq).IQ_SpikeNR,0x480);
    (handle2->NRDeSpike).bEnable = SS_FALSE;
    (handle2->NRDeSpike).enOpType = SS_OP_TYP_AUTO;
    (handle2->NRDeSpike).stManual.stParaAPI.u8BlendRatio = (handle1->iq_sub).IQ_SpikeNR.data[4];
    (handle2->NRDeSpike).stManual.stParaAPI.u8StrengthCenterNeighbor = (handle1->iq_sub).IQ_SpikeNR.data[0xc];
    (handle2->NRDeSpike).stManual.stParaAPI.u8StrengthMeanStd = (handle1->iq_sub).IQ_SpikeNR.data[0x10];
    (handle2->NRDeSpike).stManual.stParaAPI.u8StrengthCornerCross = (handle1->iq_sub).IQ_SpikeNR.data[0xe];
    (handle2->NRDeSpike).stManual.stParaAPI.u8DiffGainMeanStd = (handle1->iq_sub).IQ_SpikeNR.data[8];
    (handle2->NRDeSpike).stManual.stParaAPI.u8DiffGainCenterNeighbor = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_SpikeNR.data + 10);
    (handle2->NRDeSpike).stManual.stParaAPI.u8DiffThdCornerCross = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_SpikeNR.data + 6);
    *(u32 *)(handle2->NRDeSpike).stManual.stParaAPI.u16BlendLut = *(u32 *)((handle1->iq_sub).IQ_SpikeNR.data + 0x1e);
    *(u32 *)((handle2->NRDeSpike).stManual.stParaAPI.u16BlendLut + 2) = *(u32 *)((handle1->iq_sub).IQ_SpikeNR.data + 0x22);
    (handle2->NRDeSpike).stManual.stParaAPI.u16BlendLut[4] = *(MI_U16 *)((handle1->iq_sub).IQ_SpikeNR.data + 0x26);
    pMVar24 = (handle2->NRDeSpike).stManual.stParaAPI.u8StrengthByY;
    pMVar53 = (handle1->iq_sub).IQ_SpikeNR.data + 0x36;
    do
    {
        pMVar51 = pMVar53;
        pMVar50 = pMVar24;
        pMVar53 = pMVar51 + 4;
        *(u32 *)pMVar50 = *(u32 *)pMVar51;
        pMVar24 = pMVar50 + 4;
    } while (pMVar53 != (handle1->iq_sub).IQ_SpikeNR.data + 0x42);
    *(u16 *)(pMVar50 + 4) = *(u16 *)pMVar53;
    pMVar36 = (handle2->NRDeSpike).stAuto.stParaAPI[0].u16BlendLut;
    pMVar50[6] = pMVar51[6];
    pMVar53 = (handle1->iq).IQ_SpikeNR[0].data + 0x1e;
    do
    {
        ((NRDESPIKE_PARAM_t *)(pMVar36 + -4))->u8BlendRatio = pMVar53[-0x1a];
        *(MS_U8 *)((int)pMVar36 + -7) = pMVar53[-0x12];
        *(MS_U8 *)(pMVar36 + -3) = pMVar53[-0xe];
        *(MS_U8 *)((int)pMVar36 + -5) = pMVar53[-0x10];
        *(MS_U8 *)(pMVar36 + -2) = pMVar53[-0x16];
        *(MI_U8 *)((int)pMVar36 + -3) = (MI_U8)*(u16 *)(pMVar53 + -0x14);
        *(MI_U8 *)(pMVar36 + -1) = (MI_U8)*(u16 *)(pMVar53 + -0x18);
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        *(u32 *)(pMVar36 + 2) = *(u32 *)(pMVar53 + 4);
        pMVar36[4] = *(MI_U16 *)(pMVar53 + 8);
        pMVar24 = (MI_U8 *)(pMVar36 + 5);
        pMVar51 = pMVar53 + 0x18;
        do
        {
            pMVar79 = pMVar51;
            pMVar50 = pMVar24;
            pMVar51 = pMVar79 + 4;
            *(u32 *)pMVar50 = *(u32 *)pMVar79;
            pMVar24 = pMVar50 + 4;
        } while (pMVar51 != pMVar53 + 0x24);
        pMVar36 = pMVar36 + 0x11;
        pMVar53 = pMVar53 + 0x48;
        *(u16 *)(pMVar50 + 4) = *(u16 *)pMVar51;
        pMVar50[6] = pMVar79[6];
    } while (pMVar36 != (handle2->NRDeSpike).stManual.stParaAPI.u16BlendLut);
    memcpy((handle1->iq_api20).IQ_CCM,(handle1->iq).IQ_CCM,0x3c0);
    pMVar53 = (handle1->iq).IQ_CCM[2].data + 4;
    (handle2->CCM).bEnable = SS_FALSE;
    (handle2->CCM).enOpType = SS_OP_TYP_AUTO;
    for (uVar55 = 0; uVar55 < 9; uVar55++)
    {
        pMVar53 = pMVar53 + 2;
        *(u16 *) ((int)(handle2->CCM).stManual.u16CCM + ((u32)(((u64)uVar55) * 0x2aaaaaaab >> 0x20) & 0xfffffffe)) = *(u16 *)pMVar53;
    }
    pMVar53 = (handle1->iq).IQ_CCM[0].data + 0x18;
    (handle2->CCM).stManual.u8CCMSat = 'd';
    local_5c = (handle1->iq).IQ_CCM[0].data + 4;
    (handle2->CCM).stAuto.bISOActEn = SS_FALSE;
    pIVar76 = handle2;
    for (iVar52 = 0; iVar52 < 0x10; iVar52++)
    {
        uVar55 = 0;
        pMVar51 = local_5c;
        do
        {
            pMVar51 = pMVar51 + 2;
            uVar41 = uVar55 + 1;
            *(u16 *) ((&handle2->NR3D_EX)[iVar52 + 1].stManual.stParaAPI.u8PRRatioConf + (uVar55 / 3) * 2 + uVar55 * 2) = *(u16 *)pMVar51;
            uVar55 = uVar41;
        } while (uVar41 != 9);
        pMVar53 = pMVar53 + 2;
        MVar48 = *(MI_U16 *)pMVar53;
        (pIVar76->CCM).stAuto.stParaAPI[0].u8CCMSat = 'd';
        (pIVar76->CCM).stAuto.stParaAPI[0].u16CCTthr = MVar48;
        local_5c = local_5c + 0x3c;
        pIVar76 = (IQAPI20_t *)((pIVar76->NRDeSpike).stAuto.stParaAPI[0].u16BlendLut + 2);
    }
    MVar48 = 0;
    pIVar76 = handle2;
    do
    {
        pIVar28 = pIVar76;
        for (uVar55 = 0; uVar55 < 0xc; uVar55++)
        {
            if ((uVar55 & 3) == 3)
            {
                (pIVar28->CCM).stAuto.stParaAPI[0].u16CCM[0] = MVar48;
                MVar48 = 0;
            }
            else
            {
                MVar38 = (pIVar28->CCM).stAuto.stParaAPI[0].u16CCM[0];
                if (0xfff < (pIVar28->CCM).stAuto.stParaAPI[0].u16CCM[0])
                    MVar38 = MVar38 + 0xe000;
                MVar48 = MVar48 + MVar38;
            }
            pIVar28 = (IQAPI20_t *)((int)&(pIVar28->DM).bEnable + 2);
        }
        pIVar76 = (IQAPI20_t *)((pIVar76->NRDeSpike).stAuto.stParaAPI[0].u16BlendLut + 2);
    } while (pIVar76 != (IQAPI20_t *)((handle2->NRDeSpike).stAuto.stParaAPI[0xc].u8StrengthByY + 6));
    pRVar42 = &(handle2->CCM).stManual;
    for (uVar55 = 0; uVar55 < 0xc; uVar55++)
    {
        if ((uVar55 & 3) == 3)
        {
            pRVar42->u16CCM[0] = MVar48;
            MVar48 = 0;
        }
        else
        {
            MVar38 = pRVar42->u16CCM[0];
            if (0xfff < pRVar42->u16CCM[0])
                MVar38 = MVar38 + 0xe000;
            MVar48 = MVar48 + MVar38;
        }
        pRVar42 = (RGBMATRIX_MANUAL_ATTR_t *)(pRVar42->u16CCM + 1);
    }
    memcpy((handle1->iq_api20).IQ_YCUVM10,(handle1->iq).IQ_YCUVM10,0xe0);
    memcpy((handle1->iq_api20).IQ_ADJUV,(handle1->iq).IQ_ADJUV,0x500);
    iVar52 = 0;
    (handle2->SAT).bEnable = SS_FALSE;
    (handle2->SAT).enOpType = SS_OP_TYP_AUTO;
    (handle2->SAT).stManual.stParaAPI.u8SatAllStr = (handle1->iq_sub).IQ_YCUVM10.data[8];
    (handle2->SAT).stManual.stParaAPI.u8SatCoring = (handle1->iq_sub).IQ_ADJUV.data[0x48];
    *(u32 *)(handle2->SAT).stManual.stParaAPI.u8SatByYSFTAdv = *(u32 *)((handle1->iq_sub).IQ_ADJUV.data + 0xc);
    (handle2->SAT).stManual.stParaAPI.u8SatByYSFTAdv[4] = (handle1->iq_sub).IQ_ADJUV.data[0x10];
    *(u32 *)(handle2->SAT).stManual.stParaAPI.u8SatByYLUTAdv = *(u32 *)((handle1->iq_sub).IQ_ADJUV.data + 0x24);
    *(u16 *)((handle2->SAT).stManual.stParaAPI.u8SatByYLUTAdv + 4) = *(u16 *)((handle1->iq_sub).IQ_ADJUV.data + 0x28);
    *(u32 *)(handle2->SAT).stManual.stParaAPI.u8SatBySSFTAdv = *(u32 *)((handle1->iq_sub).IQ_ADJUV.data + 0x12);
    (handle2->SAT).stManual.stParaAPI.u8SatBySSFTAdv[4] = (handle1->iq_sub).IQ_ADJUV.data[0x16];
    *(u32 *)(handle2->SAT).stManual.stParaAPI.u8SatBySLUTAdv = *(u32 *)((handle1->iq_sub).IQ_ADJUV.data + 0x30);
    *(u16 *)((handle2->SAT).stManual.stParaAPI.u8SatBySLUTAdv + 4) = *(u16 *)((handle1->iq_sub).IQ_ADJUV.data + 0x34);
    pMVar53 = (handle1->iq).IQ_ADJUV[0].data + 0xc;
    pMVar24 = (handle2->SAT).stAuto.stParaAPI[0].u8SatByYSFTAdv;
    do
    {
        iVar25 = iVar52 + 8;
        iVar52 = iVar52 + 0xe;
        ((SATURATION_PARAM_t *)(pMVar24 + -1))->u8SatAllStr = ((u8 *)handle1->iq.IQ_YCUVM10)[iVar25];
        pMVar24[0x16] = pMVar53[0x3c];
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar24[4] = pMVar53[4];
        *(u32 *)(pMVar24 + 5) = *(u32 *)(pMVar53 + 0x18);
        *(u16 *)(pMVar24 + 9) = *(u16 *)(pMVar53 + 0x1c);
        *(u32 *)(pMVar24 + 0xb) = *(u32 *)(pMVar53 + 6);
        pMVar24[0xf] = pMVar53[10];
        *(u32 *)(pMVar24 + 0x10) = *(u32 *)(pMVar53 + 0x24);
        *(u16 *)(pMVar24 + 0x14) = *(u16 *)(pMVar53 + 0x28);
        pMVar53 = pMVar53 + 0x50;
        pMVar24 = pMVar24 + 0x18;
    } while (iVar52 != 0xe0);
    memcpy((handle1->iq_api20).IQ_OBC,(handle1->iq).IQ_OBC,0x160);
    (handle2->OBC).bEnable = SS_FALSE;
    (handle2->OBC).enOpType = SS_OP_TYP_AUTO;
    (handle2->OBC).stManual.stParaAPI.u16ValR = *(MI_U16 *)((handle1->iq_sub).IQ_OBC.data + 4);
    (handle2->OBC).stManual.stParaAPI.u16ValGr = *(MI_U16 *)((handle1->iq_sub).IQ_OBC.data + 6);
    (handle2->OBC).stManual.stParaAPI.u16ValGb = *(MI_U16 *)((handle1->iq_sub).IQ_OBC.data + 8);
    (handle2->OBC).stManual.stParaAPI.u16ValB = *(MI_U16 *)((handle1->iq_sub).IQ_OBC.data + 10);
    pMVar7 = &handle2->OBC;
    pMVar53 = (handle1->iq).IQ_OBC[0].data + 4;
    do
    {
        pOVar56 = &pMVar7->stAuto;
        pMVar51 = pMVar53 + 0x16;
        pMVar7 = (MI_ISP_IQ_OBC_TYPE_t *)pOVar56->stParaAPI;
        pOVar56->stParaAPI[0].u16ValR = *(MI_U16 *)pMVar53;
        pOVar56->stParaAPI[0].u16ValGr = *(MI_U16 *)(pMVar53 + 2);
        pOVar56->stParaAPI[0].u16ValGb = *(MI_U16 *)(pMVar53 + 4);
        pOVar56->stParaAPI[0].u16ValB = *(MI_U16 *)(pMVar53 + 6);
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq).IQ_OBC_P1[0].data + 4);
    memcpy((handle1->iq_api20).IQ_OBC_P1,(handle1->iq).IQ_OBC_P1,0x160);
    (handle2->OBC_P1).bEnable = SS_FALSE;
    (handle2->OBC_P1).enOpType = SS_OP_TYP_AUTO;
    (handle2->OBC_P1).stManual.stParaAPI.u16ValR = *(MI_U16 *)((handle1->iq_sub).IQ_OBC_P1.data + 4);
    (handle2->OBC_P1).stManual.stParaAPI.u16ValGr = *(MI_U16 *)((handle1->iq_sub).IQ_OBC_P1.data + 6);
    (handle2->OBC_P1).stManual.stParaAPI.u16ValGb = *(MI_U16 *)((handle1->iq_sub).IQ_OBC_P1.data + 8);
    (handle2->OBC_P1).stManual.stParaAPI.u16ValB = *(MI_U16 *)((handle1->iq_sub).IQ_OBC_P1.data + 10);
    pMVar7 = &handle2->OBC_P1;
    do
    {
        pOVar56 = &pMVar7->stAuto;
        pMVar53 = pMVar51 + 0x16;
        pMVar7 = (MI_ISP_IQ_OBC_TYPE_t *)pOVar56->stParaAPI;
        pOVar56->stParaAPI[0].u16ValR = *(MI_U16 *)pMVar51;
        pOVar56->stParaAPI[0].u16ValGr = *(MI_U16 *)(pMVar51 + 2);
        pOVar56->stParaAPI[0].u16ValGb = *(MI_U16 *)(pMVar51 + 4);
        pOVar56->stParaAPI[0].u16ValB = *(MI_U16 *)(pMVar51 + 6);
        pMVar51 = pMVar53;
    } while ((IQ_GAMA_16to16_ISP_CFG *)pMVar53 != (handle1->iq).IQ_GAMA_16to16_ISP + 4);
    (handle2->FCOLOR).bEnable = SS_FALSE;
    (handle2->FCOLOR).enOpType = SS_OP_TYP_AUTO;
    (handle2->FCOLOR).stManual.stParaAPI.u8FreqThrd = (handle1->iq_sub).IQ_DM.data[0x10];
    (handle2->FCOLOR).stManual.stParaAPI.u8EdgeScoreThrd = (handle1->iq_sub).IQ_DM.data[0xe];
    (handle2->FCOLOR).stManual.stParaAPI.u8ChromaThrdOfStrengthMax = (handle1->iq_sub).IQ_DM.data[0x12];
    (handle2->FCOLOR).stManual.stParaAPI.u8ChromaThrdOfStrengthMid = (handle1->iq_sub).IQ_DM.data[0x14];
    (handle2->FCOLOR).stManual.stParaAPI.u8ChromaThrdOfStrengthMin = (handle1->iq_sub).IQ_DM.data[0x16];
    (handle2->FCOLOR).stManual.stParaAPI.u8StrengthMid = (handle1->iq_sub).IQ_DM.data[0x18];
    (handle2->FCOLOR).stManual.stParaAPI.u8StrengthMin = (handle1->iq_sub).IQ_DM.data[0x1a];
    pMVar53 = (handle1->iq).IQ_DM[0].data + 0xe;
    pFVar57 = &(handle2->FCOLOR).stAuto;
    do
    {
        pMVar51 = pMVar53 + 0x1e;
        pFVar57->stParaAPI[0].u8FreqThrd = pMVar53[2];
        pFVar57->stParaAPI[0].u8EdgeScoreThrd = *pMVar53;
        pFVar57->stParaAPI[0].u8ChromaThrdOfStrengthMax = pMVar53[4];
        pFVar57->stParaAPI[0].u8ChromaThrdOfStrengthMid = pMVar53[6];
        pFVar57->stParaAPI[0].u8ChromaThrdOfStrengthMin = pMVar53[8];
        pFVar57->stParaAPI[0].u8StrengthMid = pMVar53[10];
        pFVar57->stParaAPI[0].u8StrengthMin = pMVar53[0xc];
        pMVar53 = pMVar51;
        pFVar57 = (FALSECOLOR_AUTO_ATTR_t *)(pFVar57->stParaAPI + 1);
    } while (pMVar51 != (handle1->iq).IQ_CCM[0].data + 0xe);
    memcpy((handle1->iq_api20).IQ_ANTICT,(handle1->iq).IQ_ANTICT,0x200);
    (handle2->CR).bEnable = SS_FALSE;
    (handle2->CR).enOpType = SS_OP_TYP_AUTO;
    pMVar50 = (handle2->CR).stManual.stParaAPI.u8StrengthByY;
    (handle2->CR).stManual.stParaAPI.u8Strength = 31 - (handle1->iq_sub).IQ_ANTICT.data[8];
    pMVar24 = pMVar50;
    pMVar53 = (handle1->iq_sub).IQ_ANTICT.data + 0xe;
    do
    {
        pMVar51 = pMVar53;
        pMVar58 = pMVar24;
        pMVar53 = pMVar51 + 4;
        *(u32 *)pMVar58 = *(u32 *)pMVar51;
        pMVar24 = pMVar58 + 4;
    } while (pMVar53 != (handle1->iq_sub).IQ_ANTICT.data + 0x1a);
    *(u16 *)(pMVar58 + 4) = *(u16 *)pMVar53;
    pMVar58[6] = pMVar51[6];
    (handle2->CR).stManual.stParaAPI.u8Threshold = (handle1->iq_sub).IQ_ANTICT.data[6];
    (handle2->CR).stManual.stParaAPI.u16Offset = *(MI_U16 *)((handle1->iq_sub).IQ_ANTICT.data + 10);
    pMVar53 = (handle1->iq).IQ_ANTICT[0].data + 0xe;
    pMVar24 = (handle2->CR).stAuto.stParaAPI[0].u8StrengthByY;
    do
    {
        ((CROSSTALK_PARAM_t *)(pMVar24 + -1))->u8Strength = 31 - pMVar53[-6];
        pMVar51 = pMVar53;
        pMVar58 = pMVar24;
        do
        {
            pMVar78 = pMVar58;
            pMVar79 = pMVar51;
            pMVar51 = pMVar79 + 4;
            *(u32 *)pMVar78 = *(u32 *)pMVar79;
            pMVar58 = pMVar78 + 4;
        } while (pMVar51 != pMVar53 + 0xc);
        pMVar58 = pMVar24 + 0x14;
        *(u16 *)(pMVar78 + 4) = *(u16 *)pMVar51;
        pMVar78[6] = pMVar79[6];
        pMVar24[0xf] = pMVar53[-8];
        *(MI_U16 *)(pMVar24 + 0x11) = *(MI_U16 *)(pMVar53 + -4);
        pMVar53 = pMVar53 + 0x20;
        pMVar24 = pMVar58;
    } while (pMVar58 != pMVar50);
    (handle2->BRI).bEnable = SS_FALSE;
    (handle2->BRI).enOpType = SS_OP_TYP_AUTO;
    pBVar29 = &(handle2->BRI).stManual;
    (pBVar29->stParaAPI).u32Lev = 0x32;
    pBVar43 = &(handle2->BRI).stAuto;
    do
    {
        pLVar8 = pBVar43->stParaAPI;
        pBVar43->stParaAPI[0].u32Lev = 0x32;
        pBVar43 = (BRIGHTNESS_AUTO_ATTR_t *)(pLVar8 + 1);
    } while ((BRIGHTNESS_AUTO_ATTR_t *)(pLVar8 + 1) != (BRIGHTNESS_AUTO_ATTR_t *)pBVar29);
    (handle2->LIG).bEnable = SS_FALSE;
    (handle2->LIG).enOpType = SS_OP_TYP_AUTO;
    (handle2->LIG).stManual.stParaAPI.u32Lev = 0x32;
    pLVar59 = &(handle2->LIG).stAuto;
    do
    {
        pLVar8 = pLVar59->stParaAPI;
        pLVar59->stParaAPI[0].u32Lev = 0x32;
        pLVar59 = (LIGHTNESS_AUTO_ATTR_t *)(pLVar8 + 1);
    } while ((LIGHTNESS_AUTO_ATTR_t *)(pLVar8 + 1) != (LIGHTNESS_AUTO_ATTR_t *)&(handle2->LIG).stManual);
    (handle2->CST).bEnable = SS_FALSE;
    (handle2->CST).enOpType = SS_OP_TYP_AUTO;
    (handle2->CST).stManual.stParaAPI.u32Lev = 0x32;
    pCVar60 = &(handle2->CST).stAuto;
    do
    {
        pLVar8 = pCVar60->stParaAPI;
        pCVar60->stParaAPI[0].u32Lev = 0x32;
        pCVar60 = (CONTRAST_AUTO_ATTR_t *)(pLVar8 + 1);
    } while ((CONTRAST_AUTO_ATTR_t *)(pLVar8 + 1) != (CONTRAST_AUTO_ATTR_t *)&(handle2->CST).stManual);
    memcpy((handle1->iq_api20).IQ_GAMA_C2A_ISP,(handle1->iq).IQ_GAMA_C2A_ISP,0x6080);
    (handle2->GMA).bEnable = SS_FALSE;
    (handle2->GMA).enOpType = SS_OP_TYP_AUTO;
    pRVar44 = &(handle2->GMA).stManual;
    pIVar61 = &(handle1->iq_sub).IQ_GAMA_C2A_ISP;
    do
    {
        pIVar1 = (IQ_GAMA_C2A_ISP_CFG *)(pIVar61->data + 2);
        (pRVar44->stParaAPI).u16LutR[0] = *(MI_U16 *)pIVar1->data;
        (pRVar44->stParaAPI).u16LutG[0] = *(MI_U16 *)(pIVar61->data + 0x202);
        (pRVar44->stParaAPI).u16LutB[0] = *(MI_U16 *)(pIVar61->data + 0x402);
        pRVar44 = (RGBGAMMA_MANUAL_ATTR_t *)((pRVar44->stParaAPI).u16LutR + 1);
        pIVar61 = pIVar1;
    } while (pIVar1 != (IQ_GAMA_C2A_ISP_CFG *)((handle1->iq_sub).IQ_GAMA_C2A_ISP.data + 0x200));
    pMVar53 = (handle1->iq).IQ_GAMA_C2A_ISP[0].data + 0x200;
    pRVar30 = &(handle2->GMA).stAuto;
    pMVar51 = pMVar53;
    for (iVar52 = 0; iVar52 < 0x6080; iVar52 += 0x608)
    {
        pMVar79 = pMVar51 + -0x200;
        pRVar77 = pRVar30;
        do
        {
            pMVar62 = pMVar79;
            pMVar79 = pMVar62 + 2;
            pRVar77->stParaAPI[0].u16LutR[0] = *(MI_U16 *)pMVar79;
            pRVar77->stParaAPI[0].u16LutG[0] = *(MI_U16 *)(pMVar62 + 0x202);
            pRVar77->stParaAPI[0].u16LutB[0] = *(MI_U16 *)(pMVar62 + 0x402);
            pRVar77 = (RGBGAMMA_AUTO_ATTR_t *)(pRVar77->stParaAPI[0].u16LutR + 1);
        } while (pMVar79 != pMVar51);
        pRVar30 = (RGBGAMMA_AUTO_ATTR_t *)(pRVar30->stParaAPI + 1);
        pMVar51 = pMVar62 + 0x60a;
    }
    pMVar36 = (handle2->ADAPT_GMA).u16BTGamma;
    do
    {
        (handle2->ADAPT_GMA).bEnable = SS_FALSE;
        pMVar53 = pMVar53 + 2;
        MVar48 = *(MI_U16 *)pMVar53;
        pMVar17 = pMVar36 + 1;
        *pMVar36 = MVar48;
        pMVar36[0x100] = MVar48;
        pMVar36 = pMVar17;
    } while (pMVar17 != (handle2->ADAPT_GMA).u16DTGamma);
    (handle2->CTG).bEnable = SS_FALSE;
    (handle2->CTG_Flag).uEnable_pre = 0;
    (handle2->CTG_Flag).uGrayToColor = 0;
    (handle2->CTG_Flag).uColorToGray = 0;
    (handle2->CTG_Flag).uKeepColor = 1;
    (handle2->CTG_Flag).uKeepGray = 0;
    memcpy((handle1->iq_api20).IQ_BNR,(handle1->iq).IQ_BNR,0x380);
    (handle2->NRNlm).bEnable = SS_FALSE;
    (handle2->NRNlm).enOpType = SS_OP_TYP_AUTO;
    (handle2->NRNlm).stManual.stParaAPI.u8Strength = (handle1->iq_sub).IQ_BNR.data[8];
    (handle2->NRNlm).stManual.stParaAPI.u8GMaskSel = (handle1->iq_sub).IQ_BNR.data[6];
    *(u32 *)(handle2->NRNlm).stManual.stParaAPI.u16SpfBlendLut = *(u32 *)((handle1->iq_sub).IQ_BNR.data + 0xe);
    pMVar36 = (handle2->NRNlm).stAuto.stParaAPI[0].u16SpfBlendLut;
    pMVar53 = (handle1->iq).IQ_BNR[0].data + 0xe;
    do
    {
        ((NRLUMA_PARAM_t *)(pMVar36 + -1))->u8Strength = pMVar53[-6];
        *(MS_U8 *)((int)pMVar36 + -1) = pMVar53[-8];
        pMVar51 = pMVar53 + 0x38;
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        pMVar36 = pMVar36 + 3;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq).IQ_NR3D[0].data + 0xe);
    memcpy((handle1->iq_api20).IQ_GNR,(handle1->iq).IQ_GNR,0xa80);
    (handle2->GNR).bEnable = SS_FALSE;
    (handle2->GNR).enOpType = SS_OP_TYP_AUTO;
    (handle2->GNR).stManual.stParaAPI.bDbgEn = (u32)(handle1->iq_sub).IQ_GNR.data[10];
    (handle2->GNR).stManual.stParaAPI.u8Strength = (handle1->iq_sub).IQ_GNR.data[0xc];
    pMVar24 = (handle2->GNR).stManual.stParaAPI.u8StrengthByY;
    pMVar53 = (handle1->iq_sub).IQ_GNR.data + 0x7c;
    do
    {
        pMVar51 = pMVar53 + 1;
        *pMVar24 = ' ' - *pMVar53;
        pMVar24 = pMVar24 + 1;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_GNR.data + 0x86);
    pMVar24 = (handle2->GNR).stManual.stParaAPI.u8StrengthByMot;
    pMVar53 = (handle1->iq_sub).IQ_GNR.data + 0x62;
    do
    {
        pMVar51 = pMVar53 + 1;
        *pMVar24 = ' ' - *pMVar53;
        pMVar24 = pMVar24 + 1;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_GNR.data + 0x72);
    pMVar17 = (handle2->GNR).stManual.stParaAPI.u16EdgeTh;
    pMVar36 = pMVar17;
    pMVar53 = (handle1->iq_sub).IQ_GNR.data + 0x22;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        pMVar36 = pMVar36 + 2;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_GNR.data + 0x32);
    pMVar16 = (handle2->GNR).stManual.stParaAPI.u32EdgeGain;
    pMVar53 = (handle1->iq_sub).IQ_GNR.data + 0x32;
    do
    {
        pMVar51 = pMVar53 + 4;
        *pMVar16 = *(MI_U32 *)pMVar53;
        pMVar16 = pMVar16 + 1;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_GNR.data + 0x52);
    (handle2->GNR).stManual.stParaAPI.u8StrengthByType[0] = (handle1->iq_sub).IQ_GNR.data[0x10];
    (handle2->GNR).stManual.stParaAPI.u8StrengthByType[1] = (handle1->iq_sub).IQ_GNR.data[0xe];
    pMVar53 = (handle1->iq).IQ_GNR[0].data + 0x22;
    pMVar36 = (handle2->GNR).stAuto.stParaAPI[0].u16EdgeTh;
    do
    {
        ((NRLUMA_Adv_PARAM_t *)(pMVar36 + -0x10))->bDbgEn = (u32)pMVar53[-0x18];
        *(MS_U8 *)(pMVar36 + -0xe) = pMVar53[-0x16];
        pMVar24 = (MI_U8 *)((int)pMVar36 + -0x1b);
        pMVar51 = pMVar53 + 0x5a;
        for (iVar52 = 0; iVar52 < 10; iVar52++)
        {
            *pMVar24 = ' ' - *pMVar51;
            pMVar24 = pMVar24 + 1;
            pMVar51 = pMVar51 + 1;
        }
        iVar52 = 0;
        pMVar24 = (MI_U8 *)((int)pMVar36 + -0x11);
        pMVar51 = pMVar53 + 0x40;
        do
        {
            iVar52 = iVar52 + 1;
            *pMVar24 = ' ' - *pMVar51;
            pMVar24 = pMVar24 + 1;
            pMVar51 = pMVar51 + 1;
        } while (iVar52 != 0x10);
        pMVar21 = pMVar36;
        pMVar51 = pMVar53;
        do
        {
            pMVar79 = pMVar51 + 4;
            *(u32 *)pMVar21 = *(u32 *)pMVar51;
            pMVar21 = pMVar21 + 2;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0x10);
        pMVar16 = (MI_U32 *)(pMVar36 + 8);
        do
        {
            pMVar51 = pMVar79 + 4;
            *pMVar16 = *(MI_U32 *)pMVar79;
            pMVar16 = pMVar16 + 1;
            pMVar79 = pMVar51;
        } while (pMVar51 != pMVar53 + 0x30);
        pMVar21 = pMVar36 + 0x2a;
        *(MS_U8 *)(pMVar36 + 0x18) = pMVar53[-0x12];
        *(MS_U8 *)((int)pMVar36 + 0x31) = pMVar53[-0x14];
        pMVar53 = pMVar53 + 0xa8;
        pMVar36 = pMVar21;
    } while (pMVar21 != pMVar17);
    memcpy((handle1->iq_api20).IQ_HSV,(handle1->iq).IQ_HSV,0x340);
    (handle2->HSV).bEnable = SS_FALSE;
    (handle2->HSV).enOpType = SS_OP_TYP_AUTO;
    pHVar63 = &(handle2->HSV).stManual;
    pMVar53 = (handle1->iq_sub).IQ_HSV.data + 2;
    pHVar64 = pHVar63;
    do
    {
        bVar3 = *pMVar53;
        uVar15 = (u16)bVar3;
        if (0x80 < bVar3)
            uVar15 = 0x80 - bVar3;
        pHVar65 = (HSV_MANUAL_ATTR_t *)((pHVar64->stParaAPI).s16HueLut + 1);
        (pHVar64->stParaAPI).s16HueLut[0] = uVar15;
        bVar3 = pMVar53[0x18];
        (pHVar64->stParaAPI).s16HueLut_ForUnitCCM[0] = 0;
        (pHVar64->stParaAPI).u16SatLut_ForUnitCCM[0] = 0x40;
        (pHVar64->stParaAPI).u16SatLut[0] = (u16)bVar3;
        (handle2->HSV).stManual.stParaAPI.u8GlobalSat = '@';
        pMVar53 = pMVar53 + 1;
        pHVar64 = pHVar65;
    } while (pHVar65 != (HSV_MANUAL_ATTR_t *)(handle2->HSV).stManual.stParaAPI.u16SatLut);
    pMVar53 = (handle1->iq).IQ_HSV[0].data + 2;
    pHVar66 = &(handle2->HSV).stAuto;
    do
    {
        iVar52 = 0;
        pHVar31 = pHVar66;
        pMVar51 = pMVar53;
        do
        {
            bVar3 = *pMVar51;
            uVar15 = (u16)bVar3;
            iVar52 = iVar52 + 1;
            if (0x80 < bVar3)
                uVar15 = 0x80 - bVar3;
            pHVar31->stParaAPI[0].s16HueLut[0] = uVar15;
            bVar3 = pMVar51[0x18];
            pHVar31->stParaAPI[0].s16HueLut_ForUnitCCM[0] = 0;
            pHVar31->stParaAPI[0].u16SatLut_ForUnitCCM[0] = 0x40;
            pHVar31->stParaAPI[0].u16SatLut[0] = (u16)bVar3;
            pHVar66->stParaAPI[0].u8GlobalSat = '@';
            pHVar31 = (HSV_AUTO_ATTR_t *)(pHVar31->stParaAPI[0].s16HueLut + 1);
            pMVar51 = pMVar51 + 1;
        } while (iVar52 != 0x18);
        pHVar66 = (HSV_AUTO_ATTR_t *)(pHVar66->stParaAPI + 1);
        pMVar53 = pMVar53 + 0x34;
    } while (pHVar66 != (HSV_AUTO_ATTR_t *)pHVar63);
    pMVar51 = (handle1->iq_api20).IQ_HSV_UnitCCM[0].data + 2;
    pMVar53 = (handle1->iq_api20).IQ_CCM_CCMSat;
    do
    {
        pMVar79 = pMVar53 + 1;
        *pMVar53 = 'd';
        pMVar53 = pMVar51;
        for (iVar52 = 0; iVar52 < 0x18; iVar52++)
        {
            *pMVar53 = 0;
            pMVar53[0x18] = '@';
            pMVar53 = pMVar53 + 1;
        }
        pMVar51 = pMVar51 + 0x34;
        pMVar53 = pMVar79;
    } while ((handle1->iq_api20).IQ_HSV_UnitCCM != (IQ_HSV_CFG *)pMVar79);
    memcpy((handle1->iq_api20).IQ_YEE,(handle1->iq).IQ_YEE,0x1340);
    (handle2->SHP).bEnable = SS_FALSE;
    (handle2->SHP).enOpType = SS_OP_TYP_AUTO;
    uVar55 = (u32)*(u16 *)((handle1->iq_sub).IQ_YEE.data + 0x92);
    uVar41 = (u32)*(u16 *)((handle1->iq_sub).IQ_YEE.data + 0x94);
    if (uVar55 < 0x200)
    {
        iVar52 = ((int)(uVar55 * 0x7f) / (int)(0x1ff));
        MVar14 = (MI_U8)iVar52;
    }
    else
    {
        iVar52 = ((int)(uVar55 * 0x7f + -0xfe00) / (int)(0x1ff));
        MVar14 = (s8)iVar52 + 0x80;
    }
    (handle2->SHP).stManual.stParaAPI.u8OverShootGain = MVar14;
    iVar52 = uVar41 * 0x7f;
    if (uVar41 < 0x200)
    {
        iVar52 = ((int)(iVar52) / (int)(0x1ff));
        MVar14 = (MI_U8)iVar52;
    }
    else
    {
        iVar52 = ((int)(iVar52 + -0xfe00) / (int)(0x1ff));
        MVar14 = (s8)iVar52 + 0x80;
    }
    (handle2->SHP).stManual.stParaAPI.u8UnderShootGain = MVar14;
    *(u32 *)(handle2->SHP).stManual.stParaAPI.u8CorLUT = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x4e);
    *(u16 *)((handle2->SHP).stManual.stParaAPI.u8CorLUT + 4) = *(u16 *)((handle1->iq_sub).IQ_YEE.data + 0x52);
    *(u32 *)(handle2->SHP).stManual.stParaAPI.u8SclLUT = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x60);
    *(u16 *)((handle2->SHP).stManual.stParaAPI.u8SclLUT + 4) = *(u16 *)((handle1->iq_sub).IQ_YEE.data + 100);
    *(u32 *)(handle2->SHP).stManual.stParaAPI.u16EdgeKillLUT = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x72);
    *(u32 *)((handle2->SHP).stManual.stParaAPI.u16EdgeKillLUT + 2) = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x76);
    *(u32 *)((handle2->SHP).stManual.stParaAPI.u16EdgeKillLUT + 4) = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x7a);
    (handle2->SHP).stManual.stParaAPI.u8CornerReduce = (handle1->iq_sub).IQ_YEE.data[0xad];
    (handle2->SHP).stManual.stParaAPI.u8DirTh = (handle1->iq_sub).IQ_YEE.data[0x8a];
    (handle2->SHP).stManual.stParaAPI.u16SharpnessUD[0] = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0x96);
    (handle2->SHP).stManual.stParaAPI.u16SharpnessUD[1] = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0xd8);
    (handle2->SHP).stManual.stParaAPI.u16SharpnessD[0] = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0x98);
    (handle2->SHP).stManual.stParaAPI.u16SharpnessD[1] = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0xda);
    (handle2->SHP).stManual.stParaAPI.u8PreCorUD[0] = (handle1->iq_sub).IQ_YEE.data[0xdc];
    (handle2->SHP).stManual.stParaAPI.u8PreCorUD[1] = (handle1->iq_sub).IQ_YEE.data[0xde];
    (handle2->SHP).stManual.stParaAPI.u8PreCorD[0] = (handle1->iq_sub).IQ_YEE.data[0xe0];
    (handle2->SHP).stManual.stParaAPI.u8PreCorD[1] = (handle1->iq_sub).IQ_YEE.data[0xe2];
    iVar52 = ((int)((u32)(handle1->iq_sub).IQ_YEE.data[0xf0] * 0xff + -0xff0) / (int)(0x78));
    (handle2->SHP).stManual.stParaAPI.u8PreCorMotGain = (MI_U8)iVar52;
    (handle2->SHP).stManual.stParaAPI.u8LpfEdgeGainUD = (handle1->iq_sub).IQ_YEE.data[0xd6];
    (handle2->SHP).stManual.stParaAPI.u8LpfEdgeGainD = (handle1->iq_sub).IQ_YEE.data[0xd4];
    (handle2->SHP).stManual.stParaAPI.u8WeakDetailEnhance = 15 - (handle1->iq_sub).IQ_YEE.data[0xe6];
    (handle2->SHP).stManual.stParaAPI.u16DetailTh = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0x9c);
    iVar52 = ((int)((u32)(handle1->iq_sub).IQ_YEE.data[0x12f] * 0xff) / (int)(0xff));
    (handle2->SHP).stManual.stParaAPI.u8DetailMotOffset = (MI_U8)iVar52;
    *(u32 *)(handle2->SHP).stManual.stParaAPI.u8DetailByY = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0x106);
    *(u16 *)((handle2->SHP).stManual.stParaAPI.u8DetailByY + 4) = *(u16 *)((handle1->iq_sub).IQ_YEE.data + 0x10a);
    (handle2->SHP).stManual.stParaAPI.u16OverShootLimit = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0x44);
    (handle2->SHP).stManual.stParaAPI.u16UnderShootLimit = *(MI_U16 *)((handle1->iq_sub).IQ_YEE.data + 0x46);
    pMVar53 = (handle1->iq_sub).IQ_YEE.data + 0x110;
    pMVar24 = (handle2->SHP).stManual.stParaAPI.u8MotGain;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar53 = pMVar51;
        pMVar24 = pMVar24 + 4;
    } while (pMVar51 != (handle1->iq_sub).IQ_YEE.data + 0x120);
    pMVar24 = (handle2->SHP).stAuto.stParaAPI[0].u8CorLUT;
    pMVar53 = (handle1->iq).IQ_YEE[0].data + 0x4e;
    do
    {
        uVar15 = *(u16 *)(pMVar53 + 0x46);
        iVar52 = (u32)*(u16 *)(pMVar53 + 0x44) * 0x7f;
        if (*(u16 *)(pMVar53 + 0x44) < 0x200)
        {
            iVar52 = ((int)(iVar52) / (int)(0x1ff));
            MVar14 = (MI_U8)iVar52;
        }
        else
        {
            iVar52 = ((int)(iVar52 + -0xfe00) / (int)(0x1ff));
            MVar14 = (s8)iVar52 + 0x80;
        }
        ((SHARPNESS_PARAM_t *)(pMVar24 + -2))->u8OverShootGain = MVar14;
        iVar52 = (u32)uVar15 * 0x7f;
        if (uVar15 < 0x200)
        {
            iVar52 = ((int)(iVar52) / (int)(0x1ff));
            MVar14 = (MI_U8)iVar52;
        }
        else
        {
            iVar52 = ((int)(iVar52 + -0xfe00) / (int)(0x1ff));
            MVar14 = (s8)iVar52 + 0x80;
        }
        pMVar24[-1] = MVar14;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        *(u16 *)(pMVar24 + 4) = *(u16 *)(pMVar53 + 4);
        *(u32 *)(pMVar24 + 6) = *(u32 *)(pMVar53 + 0x12);
        *(u16 *)(pMVar24 + 10) = *(u16 *)(pMVar53 + 0x16);
        *(u32 *)(pMVar24 + 0xc) = *(u32 *)(pMVar53 + 0x24);
        *(u32 *)(pMVar24 + 0x10) = *(u32 *)(pMVar53 + 0x28);
        *(u32 *)(pMVar24 + 0x14) = *(u32 *)(pMVar53 + 0x2c);
        pMVar24[0x18] = pMVar53[0x5f];
        pMVar24[0x19] = pMVar53[0x3c];
        *(MI_U16 *)(pMVar24 + 0x1a) = *(MI_U16 *)(pMVar53 + 0x48);
        *(MI_U16 *)(pMVar24 + 0x1c) = *(MI_U16 *)(pMVar53 + 0x8a);
        *(MI_U16 *)(pMVar24 + 0x1e) = *(MI_U16 *)(pMVar53 + 0x4a);
        *(MI_U16 *)(pMVar24 + 0x20) = *(MI_U16 *)(pMVar53 + 0x8c);
        pMVar24[0x22] = pMVar53[0x8e];
        pMVar24[0x23] = pMVar53[0x90];
        pMVar24[0x24] = pMVar53[0x92];
        pMVar24[0x25] = pMVar53[0x94];
        iVar52 = ((int)((u32)pMVar53[0xa2] * 0xff + -0xff0) / (int)(0x78));
        pMVar24[0x26] = (MI_U8)iVar52;
        pMVar24[0x27] = pMVar53[0x88];
        pMVar24[0x28] = pMVar53[0x86];
        pMVar24[0x29] = 15 - pMVar53[0x98];
        *(MI_U16 *)(pMVar24 + 0x2a) = *(MI_U16 *)(pMVar53 + 0x4e);
        iVar52 = ((int)((u32)pMVar53[0xe1] * 0xff) / (int)(0xff));
        pMVar24[0x2c] = (MI_U8)iVar52;
        *(u32 *)(pMVar24 + 0x2d) = *(u32 *)(pMVar53 + 0xb8);
        *(u16 *)(pMVar24 + 0x31) = *(u16 *)(pMVar53 + 0xbc);
        *(MI_U16 *)(pMVar24 + 0x34) = *(MI_U16 *)(pMVar53 + -10);
        *(MI_U16 *)(pMVar24 + 0x36) = *(MI_U16 *)(pMVar53 + -8);
        pMVar50 = pMVar24 + 0x38;
        pMVar51 = pMVar53 + 0xc2;
        do
        {
            pMVar79 = pMVar51 + 4;
            *(u32 *)pMVar50 = *(u32 *)pMVar51;
            pMVar50 = pMVar50 + 4;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0xd2);
        pMVar24 = pMVar24 + 0x4a;
        pMVar53 = pMVar53 + 0x134;
    } while (pMVar24 != (handle2->SHP).stManual.stParaAPI.u8CorLUT);
    (handle2->SHP_EX).bEnable = SS_FALSE;
    (handle2->SHP_EX).stManual.stParaAPI.bDbgEn = (u32)(handle1->iq_sub).IQ_YEE.data[0x42];
    (handle2->SHP_EX).stManual.stParaAPI.u8DirSel = (handle1->iq_sub).IQ_YEE.data[0xca];
    (handle2->SHP_EX).stManual.stParaAPI.u8DirOffA = (handle1->iq_sub).IQ_YEE.data[0x10c];
    (handle2->SHP_EX).stManual.stParaAPI.u8MaxRatio = (handle1->iq_sub).IQ_YEE.data[0x130];
    (handle2->SHP_EX).stManual.stParaAPI.u8LpfY = (handle1->iq_sub).IQ_YEE.data[0xcc];
    *(u32 *)(handle2->SHP_EX).stManual.stParaAPI.u8SblLutY = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0xb6);
    *(u16 *)((handle2->SHP_EX).stManual.stParaAPI.u8SblLutY + 4) = *(u16 *)((handle1->iq_sub).IQ_YEE.data + 0xba);
    *(u32 *)(handle2->SHP_EX).stManual.stParaAPI.u8Sbl2LutY = *(u32 *)((handle1->iq_sub).IQ_YEE.data + 0xc4);
    *(u16 *)((handle2->SHP_EX).stManual.stParaAPI.u8Sbl2LutY + 4) = *(u16 *)((handle1->iq_sub).IQ_YEE.data + 200);
    pMVar24 = (handle2->SHP_EX).stManual.stParaAPI.u8StrengthByHue;
    pMVar53 = (handle1->iq_sub).IQ_YEE.data + 2;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar24 = pMVar24 + 4;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_YEE.data + 0x1a);
    memcpy((handle1->iq_api20).IQ_DPC,(handle1->iq).IQ_DPC,0xb00);
    (handle2->DPC).bEnable = SS_FALSE;
    (handle2->DPC).enOpType = SS_OP_TYP_AUTO;
    (handle2->DPC).stManual.stParaAPI.bHotPixEn = (u32)(handle1->iq_sub).IQ_DPC.data[6];
    (handle2->DPC).stManual.stParaAPI.bDarkPixEn = (u32)(handle1->iq_sub).IQ_DPC.data[8];
    (handle2->DPC).stManual.stParaAPI.u16HotPixCompSlpoe = *(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x24) >> 4;
    (handle2->DPC).stManual.stParaAPI.u16DarkPixCompSlpoe = *(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x2e) >> 4;
    (handle2->DPC).stManual.stParaAPI.u16DPCTH = *(u16 *)((handle1->iq_sub).IQ_DPC.data + 0xc) >> 4 ;
    (handle2->DPC).stManual.stParaAPI.bBlendEn = (u32)(handle1->iq_sub).IQ_DPC.data[10];
    pMVar53 = (handle1->iq_sub).IQ_DPC.data + 0x40;
    pMVar36 = (handle2->DPC).stManual.stParaAPI.u16DiffLut;
    do
    {
        pMVar51 = pMVar53 + 2;
        *pMVar36 = *(MI_U16 *)pMVar51;
        pMVar36[6] = *(MI_U16 *)(pMVar53 + 0x22);
        pMVar53 = pMVar51;
        pMVar36 = pMVar36 + 1;
    } while ((handle1->iq_sub).IQ_DPC.data + 0x4a != pMVar51);
    (handle2->DPC).stManual.stParaAPI.u16DiffLut[5] = 0x400;
    (handle2->DPC).stManual.stParaAPI.u16YLut[5] = 200;
    pMVar36 = (handle2->DPC).stAuto.stParaAPI[0].u16DiffLut;
    pMVar53 = (handle1->iq).IQ_DPC[0].data + 0x4a;
    for (iVar52 = 0; iVar52 < 0xb00; iVar52 += 0xb0)
    {
        ((DYNAMIC_DP_PARAM_t *)(pMVar36 + -10))->bHotPixEn = (u32)pMVar53[-0x44];
        *(u32 *)(pMVar36 + -6) = (u32)pMVar53[-0x42];
        pMVar36[-8] = *(u16 *)(pMVar53 + -0x26) >> 4;
        pMVar36[-4] = *(u16 *)(pMVar53 + -0x1c) >> 4;
        pMVar36[-3] = *(u16 *)(pMVar53 + -0x3e) >> 4;
        *(u32 *)(pMVar36 + -2) = (u32)pMVar53[-0x40];
        pMVar51 = pMVar53 + -10;
        pMVar17 = pMVar36;
        do
        {
            pMVar79 = pMVar51 + 2;
            *pMVar17 = *(MI_U16 *)pMVar79;
            pMVar17[6] = *(MI_U16 *)(pMVar51 + 0x22);
            pMVar51 = pMVar79;
            pMVar17 = pMVar17 + 1;
        } while (pMVar53 != pMVar79);
        pMVar36[5] = 0x400;
        pMVar36[0xb] = 200;
        pMVar53 = pMVar53 + 0xb0;
        pMVar36 = pMVar36 + 0x16;
    }
    (handle2->DPC_CLUSTER).bEnable = SS_FALSE;
    (handle2->DPC_CLUSTER).enOpType = SS_OP_TYP_AUTO;
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bEdgeMode = (u32)(handle1->iq_sub).IQ_DPC.data[4];
    (handle2->DPC_CLUSTER).stManual.stParaAPI.u16NeiDeltaTh = (u16)(handle1->iq_sub).IQ_DPC.data[0x16];
    (handle2->DPC_CLUSTER).stManual.stParaAPI.u8NeiSmooth = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x14);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSortEn = (u32)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x78);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSortRGGBEn[0] = (u32)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x7a);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSortRGGBEn[1] = (u32)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x7c);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSortRGGBEn[2] = (u32)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x7e);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSortRGGBEn[3] = (u32)*(u16 *)((handle1->iq_sub).IQ_DPC.data + 0x80);
    (handle2->DPC_CLUSTER).stManual.stParaAPI.bSort1x3ModeEn = (u32)(handle1->iq_sub).IQ_DPC.data[0x82];
    pMVar53 = (handle1->iq_sub).IQ_DPC.data + 0x88;
    pMVar36 = (handle2->DPC_CLUSTER).stManual.stParaAPI.u16SortLumTblL;
    do
    {
        pMVar51 = pMVar53 + 2;
        *pMVar36 = *(MI_U16 *)pMVar51;
        pMVar36[6] = *(MI_U16 *)(pMVar53 + 0xe);
        pMVar36[0xc] = *(MI_U16 *)(pMVar53 + 0x1a);
        pMVar53 = pMVar51;
        pMVar36 = pMVar36 + 1;
    } while ((handle1->iq_sub).IQ_DPC.data + 0x94 != pMVar51);
    pMVar36 = (handle2->DPC_CLUSTER).stAuto.stParaAPI[0].u16SortLumTblL;
    pMVar53 = (handle1->iq).IQ_DPC[0].data + 0x94;
    for (iVar52 = 0; iVar52 < 0xb00; iVar52 += 0xb0)
    {
        ((DYNAMIC_DP_CLUSTER_ATTR_S *)(pMVar36 + -0x10))->bEdgeMode = (u32)pMVar53[-0x90];
        pMVar36[-0xe] = (u16)pMVar53[-0x7e];
        *(MI_U8 *)(pMVar36 + -0xd) = (MI_U8)*(u16 *)(pMVar53 + -0x80);
        *(u32 *)(pMVar36 + -0xc) = (u32)*(u16 *)(pMVar53 + -0x1c);
        *(u32 *)(pMVar36 + -10) = (u32)*(u16 *)(pMVar53 + -0x1a);
        *(u32 *)(pMVar36 + -8) = (u32)*(u16 *)(pMVar53 + -0x18);
        *(u32 *)(pMVar36 + -6) = (u32)*(u16 *)(pMVar53 + -0x16);
        *(u32 *)(pMVar36 + -4) = (u32)*(u16 *)(pMVar53 + -0x14);
        *(u32 *)(pMVar36 + -2) = (u32)pMVar53[-0x12];
        pMVar17 = pMVar36;
        pMVar51 = pMVar53 + -0xc;
        do
        {
            pMVar79 = pMVar51 + 2;
            *pMVar17 = *(MI_U16 *)pMVar79;
            pMVar17[6] = *(MI_U16 *)(pMVar51 + 0xe);
            pMVar17[0xc] = *(MI_U16 *)(pMVar51 + 0x1a);
            pMVar17 = pMVar17 + 1;
            pMVar51 = pMVar79;
        } while (pMVar53 != pMVar79);
        pMVar36 = pMVar36 + 0x22;
        pMVar53 = pMVar53 + 0xb0;
    }
    memcpy((handle1->iq_api20).IQ_RGBIR,(handle1->iq).IQ_RGBIR,0x3c0);
    (handle2->RGBIR).bEnable = SS_FALSE;
    (handle2->RGBIR).enOpType = SS_OP_TYP_AUTO;
    (handle2->RGBIR).stManual.stParaAPI.u8IrPosType = (handle1->iq_sub).IQ_RGBIR.data[2];
    (handle2->RGBIR).stManual.stParaAPI.bRemovelEn = (u32)(handle1->iq_sub).IQ_RGBIR.data[6];
    pMVar53 = (handle1->iq_sub).IQ_RGBIR.data + 0x10;
    pMVar36 = (handle2->RGBIR).stManual.stParaAPI.u16Ratio_R;
    do
    {
        pMVar51 = pMVar53 + 2;
        *pMVar36 = *(MI_U16 *)pMVar51;
        pMVar36[6] = *(MI_U16 *)(pMVar53 + 0xe);
        pMVar36[0xc] = *(MI_U16 *)(pMVar53 + 0x1a);
        pMVar53 = pMVar51;
        pMVar36 = pMVar36 + 1;
    } while ((handle1->iq_sub).IQ_RGBIR.data + 0x1c != pMVar51);
    pMVar36 = (handle2->RGBIR).stAuto.stParaAPI[0].u16Ratio_R;
    pMVar53 = (handle1->iq).IQ_RGBIR[0].data + 0x1c;
    iVar52 = 0;
    do
    {
        ((RGBIR_PARAM_t *)(pMVar36 + -4))->u8IrPosType = pMVar53[-0x1a];
        *(u32 *)(pMVar36 + -2) = (u32)pMVar53[-0x16];
        pMVar17 = pMVar36;
        pMVar51 = pMVar53 + -0xc;
        do
        {
            pMVar79 = pMVar51 + 2;
            *pMVar17 = *(MI_U16 *)pMVar79;
            pMVar17[6] = *(MI_U16 *)(pMVar51 + 0xe);
            pMVar17[0xc] = *(MI_U16 *)(pMVar51 + 0x1a);
            pMVar17 = pMVar17 + 1;
            pMVar51 = pMVar79;
        } while (pMVar53 != pMVar79);
        iVar52 = iVar52 + 0x3c;
        pMVar36 = pMVar36 + 0x16;
        pMVar53 = pMVar53 + 0x3c;
    } while (iVar52 != 0x3c0);
    memcpy((handle1->iq_api20).IQ_WDRLOC,(handle1->iq).IQ_WDRLOC,0x4fe0);
    (handle2->WDR).bEnable = SS_FALSE;
    (handle2->WDR).enOpType = SS_OP_TYP_AUTO;
    (handle2->WDR).stManual.stParaAPI.u8BoxNum = 3;
    (handle2->WDR).stManual.stParaAPI.u8PreEnhance = 0;
    (handle2->WDR).stManual.stParaAPI.bAutoDetailEnhance = SS_TRUE;
    (handle2->WDR).stManual.stParaAPI.u8GlobalDarkToneEnhance = 0;
    (handle2->WDR).stManual.stParaAPI.u8Strength = 0x80;
    (handle2->WDR).stManual.stParaAPI.u8DarkLimit = 0;
    (handle2->WDR).stManual.stParaAPI.u8BrightLimit = 0;
    (handle2->WDR).stManual.stParaAPI.bGammaSyncEn = SS_FALSE;
    (handle2->WDR).stManual.stParaAPI.u8ManualDetailEnhance = (handle1->iq_sub).IQ_WDRLOC.data[0x32];
    pMVar53 = (handle1->iq_sub).IQ_WDRLOC.data + 0x434;
    pMVar24 = (handle2->WDR).stManual.stParaAPI.u8WDRStrByY;
    do
    {
        pMVar53 = pMVar53 + 2;
        *pMVar24 = (MI_U8)(*(u16 *)pMVar53 >> 4);
        pMVar24 = pMVar24 + 1;
    } while ((handle1->iq_sub).IQ_WDRLOC.data + 0x476 != pMVar53);
    iVar52 = 0;
    pMVar24 = (handle2->WDR).stAuto.stParaAPI[0].u8WDRStrByY;
    pMVar53 = (handle1->iq).IQ_WDRLOC[0].data + 0x476;
    do
    {
        ((WDR_PARAM_t *)(pMVar24 + -10))->u8BoxNum = 3;
        pMVar24[-9] = 0;
        *(MI_ISP_BOOL_e *)(pMVar24 + -6) = SS_TRUE;
        pMVar24[-1] = 0;
        pMVar24[0x21] = 0x80;
        pMVar24[0x22] = 0;
        pMVar24[0x23] = 0;
        *(MI_ISP_BOOL_e *)(pMVar24 + 0x26) = SS_FALSE;
        pMVar24[-2] = ((u8 *)handle1->iq.IQ_WDRLOC)[iVar52 + 0x32];
        pMVar51 = pMVar53 + -0x42;
        pMVar50 = pMVar24;
        do
        {
            pMVar51 = pMVar51 + 2;
            *pMVar50 = (MI_U8)(*(u16 *)pMVar51 >> 4);
            pMVar50 = pMVar50 + 1;
        } while (pMVar53 != pMVar51);
        iVar52 = iVar52 + 0x4fe;
        pMVar24 = pMVar24 + 0x34;
        pMVar53 = pMVar53 + 0x4fe;
    } while (iVar52 != 0x4fe0);
    (handle2->WDRCurveAdv).bEnable = SS_FALSE;
    (handle2->WDRCurveAdv).enOpType = SS_OP_TYP_AUTO;
    (handle2->WDRCurveAdv).stManual.stParaAPI.u16Slope = 0x2800;
    (handle2->WDRCurveAdv).stManual.stParaAPI.u8TransitionPoint0 = '\n';
    (handle2->WDRCurveAdv).stManual.stParaAPI.u8TransitionPoint1 = '2';
    (handle2->WDRCurveAdv).stManual.stParaAPI.u8SaturatedPoint = 0xff;
    (handle2->WDRCurveAdv).stManual.stParaAPI.u8CurveModeSel = 0;
    pWVar67 = &(handle2->WDRCurveAdv).stAuto;
    do
    {
        pWVar67->stParaAPI[0].u16Slope = 0x2800;
        pWVar9 = pWVar67->stParaAPI;
        pWVar67->stParaAPI[0].u8TransitionPoint0 = '\n';
        pWVar67->stParaAPI[0].u8TransitionPoint1 = '2';
        pWVar67->stParaAPI[0].u8SaturatedPoint = 0xff;
        pWVar67->stParaAPI[0].u8CurveModeSel = 0;
        pWVar67 = (WDRCurveAdv_AUTO_ATTR_t *)(pWVar9 + 1);
    } while ((WDRCurveAdv_AUTO_ATTR_t *)&(handle2->WDRCurveAdv).stManual != (WDRCurveAdv_AUTO_ATTR_t *)(pWVar9 + 1));
    (handle2->WDRCurveFull).bEnable = SS_FALSE;
    pMVar53 = (handle1->iq).IQ_WDRLOC[6].data + 0x34;
    __dest_01 = &(handle2->WDRCurveFull).stManual;
    (handle2->WDRCurveFull).enOpType = SS_OP_TYP_MANUAL;
    memcpy(__dest_01,pMVar53,0x200);
    __dest_00 = &(handle2->WDRCurveFull).stAuto;
    do
    {
        __dest_00 = (WDRCurveFull_AUTO_ATTR_t *)((int)memcpy(__dest_00,pMVar53,0x200) + 0x200);
    } while ((WDRCurveFull_AUTO_ATTR_t *)__dest_01 != __dest_00);
    pIVar45 = (handle1->iq).IQ_R2Y;
    pIVar19 = (handle1->iq_api20).IQ_R2Y;
    pIVar32 = pIVar45;
    do
    {
        pMVar53 = pIVar32->data;
        *(u32 *)pIVar19->data = *(u32 *)pIVar32->data;
        pIVar19 = (IQ_R2Y_CFG *)(pIVar19->data + 4);
        pIVar32 = (IQ_R2Y_CFG *)(pMVar53 + 4);
    } while ((IQ_R2Y_CFG *)(pMVar53 + 4) != (IQ_R2Y_CFG *)(handle1->iq).IQ_NLM);
    (handle2->R2Y).bEnable = SS_FALSE;
    (handle2->R2Y).stManual.stParaAPI.u8AddY16 = (handle1->iq).IQ_R2Y[0].data[0x14];
    pRVar33 = &(handle2->R2Y).stManual;
    do
    {
        pIVar45 = (IQ_R2Y_CFG *)(pIVar45->data + 2);
        (pRVar33->stParaAPI).u16Matrix[0] = *(MI_U16 *)pIVar45->data;
        pRVar33 = (R2Y_MANUAL_ATTR_t *)((pRVar33->stParaAPI).u16Matrix + 1);
    } while ((IQ_R2Y_CFG *)((handle1->iq).IQ_R2Y[0].data + 0x12) != pIVar45);
    pMVar36 = R2Y;
    pIVar20 = (handle1->iq).IQ_COLORTRANS;
    pIVar34 = (handle1->iq_api20).IQ_COLORTRANS;
    do
    {
        pMVar53 = pIVar20->data;
        *(u32 *)pIVar34->data = *(u32 *)pIVar20->data;
        pIVar20 = (IQ_COLORTRANS_CFG *)(pMVar53 + 4);
        pIVar34 = (IQ_COLORTRANS_CFG *)(pIVar34->data + 4);
    } while ((IQ_COLORTRANS_CFG *)(pMVar53 + 4) != (IQ_COLORTRANS_CFG *)((u8 *)&(handle1->iq) + 0x1a6b5));
    (handle2->COLORTRANS).bEnable = SS_FALSE;
    (handle2->COLORTRANS).stManual.stParaAPI.u16Y_OFST = (u16)(handle1->iq_sub).IQ_COLORTRANS.data[0x18];
    (handle2->COLORTRANS).stManual.stParaAPI.u16U_OFST = (u16)(handle1->iq_sub).IQ_COLORTRANS.data[0x1a];
    (handle2->COLORTRANS).stManual.stParaAPI.u16V_OFST = (u16)(handle1->iq_sub).IQ_COLORTRANS.data[0x1c];
    pMVar36 = (handle2->COLORTRANS).stManual.stParaAPI.u16Matrix;
    pMVar17 = R2Y;
    do
    {
        pMVar21 = pMVar36 + 1;
        *pMVar36 = *pMVar17;
        pMVar36 = pMVar21;
        pMVar17 = pMVar17 + 1;
    } while (&handle2->HDR != (MI_ISP_IQ_HDR_TYPE_t *)pMVar21);
    (handle2->DEFOG).bEnable = SS_FALSE;
    (handle2->DEFOG).enOpType = SS_OP_TYP_AUTO;
    (handle2->DEFOG).stManual.stParaAPI.u8Strength = '2';
    pDVar35 = &(handle2->DEFOG).stAuto;
    do
    {
        pDVar10 = pDVar35->stParaAPI;
        pDVar35->stParaAPI[0].u8Strength = '2';
        pDVar35 = (DEFOG_AUTO_ATTR_t *)(pDVar10 + 1);
    } while ((DEFOG_AUTO_ATTR_t *)&(handle2->DEFOG).stManual != (DEFOG_AUTO_ATTR_t *)(pDVar10 + 1));
    memcpy((handle1->iq_api20).IQ_HDR,(handle1->iq).IQ_HDR,0xec0);
    pMVar17 = (handle2->HDR).stManual.stParaAPI.u16NoiseLevel;
    (handle2->HDR).bEnable = SS_FALSE;
    (handle2->HDR).enOpType = SS_OP_TYP_AUTO;
    (handle2->HDR).stManual.stParaAPI.bNrEn = (u32)(handle1->iq_sub).IQ_HDR.data[0x10];
    (handle2->HDR).stManual.stParaAPI.u16YwtTh1 = *(MI_U16 *)((handle1->iq_sub).IQ_HDR.data + 0x56);
    (handle2->HDR).stManual.stParaAPI.u16YwtTh2 = *(MI_U16 *)((handle1->iq_sub).IQ_HDR.data + 0x58);
    pMVar36 = pMVar17;
    pMVar53 = (handle1->iq_sub).IQ_HDR.data + 0x5e;
    do
    {
        pMVar51 = pMVar53 + 4;
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        pMVar36 = pMVar36 + 2;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_HDR.data + 0x7e);
    (handle2->HDR).stManual.stParaAPI.u16MotionTh = *(MI_U16 *)((handle1->iq_sub).IQ_HDR.data + 0x5c);
    pMVar36 = (handle2->HDR).stManual.stParaAPI.u16MotionAdjLut;
    pMVar53 = (handle1->iq_sub).IQ_HDR.data + 0x88;
    do
    {
        pMVar51 = pMVar53 + 4;
        pMVar21 = pMVar36 + 2;
        *(u32 *)pMVar36 = *(u32 *)pMVar53;
        pMVar36 = pMVar21;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq_sub).IQ_HDR.data + 0x94);
    pMVar36 = (handle2->HDR).stAuto.stParaAPI[0].u16NoiseLevel;
    *pMVar21 = *(MI_U16 *)pMVar51;
    pMVar53 = (handle1->iq).IQ_HDR[0].data + 0x5e;
    do
    {
        ((HDR_PARAM_t *)(pMVar36 + -4))->bNrEn = (u32)pMVar53[-0x4e];
        pMVar36[-2] = *(MI_U16 *)(pMVar53 + -8);
        pMVar36[-1] = *(MI_U16 *)(pMVar53 + -6);
        pMVar21 = pMVar36;
        pMVar51 = pMVar53;
        do
        {
            pMVar79 = pMVar51 + 4;
            *(u32 *)pMVar21 = *(u32 *)pMVar51;
            pMVar21 = pMVar21 + 2;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0x20);
        pMVar36[0x10] = *(MI_U16 *)(pMVar53 + -2);
        pMVar21 = pMVar36 + 0x11;
        pMVar51 = pMVar53 + 0x2a;
        do
        {
            pMVar79 = pMVar51 + 4;
            pMVar22 = pMVar21 + 2;
            *(u32 *)pMVar21 = *(u32 *)pMVar51;
            pMVar21 = pMVar22;
            pMVar51 = pMVar79;
        } while (pMVar79 != pMVar53 + 0x36);
        pMVar36 = pMVar36 + 0x1c;
        pMVar53 = pMVar53 + 0xec;
        *pMVar22 = *(MI_U16 *)pMVar79;
    } while (pMVar17 != pMVar36);
    (handle2->HDR_EX).bEnable = SS_FALSE;
    (handle2->HDR_EX).stManual.stParaAPI.u16SensorExpRatio = *(MI_U16 *)((handle1->iq_sub).IQ_HDR.data + 0xc);
    (handle2->HDR_EX).stManual.stParaAPI.bDynRatioEn = (u32)*(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x20);
    (handle2->HDR_EX).stManual.stParaAPI.u8DynRatioSrcSel = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x1e);
    (handle2->HDR_EX).stManual.stParaAPI.u8YSrcSel = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x4c);
    (handle2->HDR_EX).stManual.stParaAPI.u8NoiseLevelSrcSel = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x52);
    (handle2->HDR_EX).stManual.stParaAPI.u8MotionMaxVal = (MI_U8)*(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x50);
    (handle2->HDR_EX).stManual.stParaAPI.u16MotionLumaTh = *(MI_U16 *)((handle1->iq_sub).IQ_HDR.data + 0x80);
    *(u32 *)(handle2->HDR_EX).stManual.stParaAPI.u8MotionAdjSft = *(u32 *)((handle1->iq_sub).IQ_HDR.data + 0x82);
    *(u16 *)((handle2->HDR_EX).stManual.stParaAPI.u8MotionAdjSft + 4) = *(u16 *)((handle1->iq_sub).IQ_HDR.data + 0x86);
    memcpy((handle1->iq_api20).IQ_LSC,(handle1->iq).IQ_LSC,0x26a);
    (handle2->LSC).bEnable = SS_FALSE;
    if ((handle1->iq).IQ_LSC[0].data[8] == 0)
    {
        iVar46 = (int)handle1->IqInput->nCropSizeH / 2;
        iVar40 = (int)handle1->IqInput->nCropSizeW / 2;
        iVar52 = 0;
        for (iVar25 = iVar40 * iVar40 + iVar46 * iVar46; 1 < iVar25; iVar25 = iVar25 >> 1)
            iVar52 = iVar52 + 1;
        iVar52 = iVar52 + -8;
        (handle2->LSC).u16CenterX = (MI_U16)iVar40;
        (handle2->LSC).u16CenterY = (MI_U16)iVar46;
        MVar14 = 0;
        if (-1 < iVar52)
        {
            if (0x1e < iVar52)
                iVar52 = 0x1f;
            MVar14 = (MI_U8)iVar52;
        }
        (handle2->LSC).u8Shift = MVar14;
    }
    else
    {
        (handle2->LSC).u16CenterX = *(MI_U16 *)((handle1->iq).IQ_LSC[0].data + 4);
        (handle2->LSC).u16CenterY = *(MI_U16 *)((handle1->iq).IQ_LSC[0].data + 6);
        (handle2->LSC).u8Shift = (handle1->iq).IQ_LSC[0].data[8];
    }
    pMVar36 = (handle2->LSC).u16RGainTable;
    pMVar53 = (handle1->iq).IQ_LSC[0].data + 0x4a;
    iVar52 = 0;
    do
    {
        pMVar17 = pMVar36;
        pMVar51 = pMVar53 + -0x40;
        do
        {
            pMVar79 = pMVar51 + 2;
            *pMVar17 = *(MI_U16 *)pMVar79;
            pMVar17[0x60] = *(MI_U16 *)(pMVar51 + 0x42);
            pMVar17[0xc0] = *(MI_U16 *)(pMVar51 + 0x82);
            pMVar17 = pMVar17 + 1;
            pMVar51 = pMVar79;
        } while (pMVar53 != pMVar79);
        iVar52 = iVar52 + 1;
        pMVar36 = pMVar36 + 0x20;
        pMVar53 = pMVar53 + 0xce;
    } while (iVar52 != 3);
    (handle2->LSC_CTRL).RatioByBv.u16NumOfPoints = 2;
    (handle2->LSC_CTRL).bEnable = SS_FALSE;
    (handle2->LSC_CTRL).u8RRatioByCct[0] = 0x80;
    (handle2->LSC_CTRL).u8RRatioByCct[1] = 0x80;
    (handle2->LSC_CTRL).u8RRatioByCct[2] = 0x80;
    (handle2->LSC_CTRL).u8GRatioByCct[0] = 0x80;
    *(u32 *)((handle2->LSC_CTRL).u8GRatioByCct + 1) = 0x80808080;
    (handle2->LSC_CTRL).u8BRatioByCct[2] = 0x80;
    (handle2->LSC_CTRL).RatioByBv.s32X[0] = -150000;
    (handle2->LSC_CTRL).RatioByBv.s32X[1] = -130000;
    (handle2->LSC_CTRL).RatioByBv.s32Y[0] = 0;
    (handle2->LSC_CTRL).RatioByBv.s32Y[1] = 0x80;
    memcpy((handle1->iq_api20).IQ_ALSC,(handle1->iq).IQ_ALSC,0x212a);
    (handle2->ALSC).bEnable = SS_FALSE;
    (handle2->ALSC).u8GridX = (handle1->iq).IQ_ALSC[0].data[10] + 1;
    MVar2 = (handle1->iq).IQ_ALSC[0].data[0xc];
    (handle2->ALSC).u8DeltaMode = 0;
    (handle2->ALSC).bDeltaModeAdvEn = SS_FALSE;
    (handle2->ALSC).u8GridY = MVar2 + 1;
    pMVar24 = (handle2->ALSC).u8DeltaLutX;
    pMVar53 = (handle1->iq).IQ_ALSC[0].data + 0x14;
    do
    {
        pMVar51 = pMVar53 + 4;
        pMVar50 = pMVar24 + 4;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar24 = pMVar50;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq).IQ_ALSC[0].data + 0x2c);
    *(u16 *)pMVar50 = *(u16 *)pMVar51;
    pMVar24 = (handle2->ALSC).u8DeltaLutY;
    pMVar53 = (handle1->iq).IQ_ALSC[0].data + 0x2e;
    do
    {
        pMVar51 = pMVar53 + 4;
        pMVar50 = pMVar24 + 4;
        *(u32 *)pMVar24 = *(u32 *)pMVar53;
        pMVar24 = pMVar50;
        pMVar53 = pMVar51;
    } while (pMVar51 != (handle1->iq).IQ_ALSC[0].data + 0x46);
    pMVar53 = (handle1->iq).IQ_ALSC[0].data + 0x4a;
    __dest_02 = (handle2->ALSC).u16TableR;
    *(u16 *)pMVar50 = *(u16 *)pMVar51;
    pMVar36 = (handle2->ALSC).u16CCTthr;
    do
    {
        *pMVar36 = *(MI_U16 *)(pMVar53 + -2);
        memcpy(__dest_02,pMVar53,0x396);
        memcpy(__dest_02 + 3,pMVar53 + 0x396,0x396);
        __dest = __dest_02 + 6;
        __dest_02 = __dest_02 + 1;
        memcpy(__dest,pMVar53 + 0x72c,0x396);
        pMVar53 = pMVar53 + 0xb0e;
        pMVar36 = pMVar36 + 1;
    } while ((handle2->ALSC).u16TableG != __dest_02);
    (handle2->ALSC_CTRL).RatioByBv.u16NumOfPoints = 2;
    (handle2->ALSC_CTRL).bEnable = SS_FALSE;
    (handle2->ALSC_CTRL).u8RRatioByCct[0] = 0x80;
    (handle2->ALSC_CTRL).u8RRatioByCct[1] = 0x80;
    (handle2->ALSC_CTRL).u8RRatioByCct[2] = 0x80;
    (handle2->ALSC_CTRL).u8GRatioByCct[0] = 0x80;
    *(u32 *)((handle2->ALSC_CTRL).u8GRatioByCct + 1) = 0x80808080;
    (handle2->ALSC_CTRL).u8BRatioByCct[2] = 0x80;
    (handle2->ALSC_CTRL).RatioByBv.s32X[0] = -150000;
    (handle2->ALSC_CTRL).RatioByBv.s32X[1] = -130000;
    (handle2->ALSC_CTRL).RatioByBv.s32Y[0] = 0;
    (handle2->ALSC_CTRL).RatioByBv.s32Y[1] = 0x80;
    pDVar69 = &(handle2->DUMMY).stManual;
    (handle2->DUMMY).bEnable = SS_FALSE;
    (handle2->DUMMY).enOpType = SS_OP_TYP_AUTO;
    pDVar70 = pDVar69;
    do
    {
        pDVar71 = (DUMMY_MANUAL_ATTR_t *)((pDVar70->stParaAPI).s16Dummy0 + 1);
        (pDVar70->stParaAPI).s16Dummy0[0] = -1;
        (pDVar70->stParaAPI).s16Dummy1[0] = -1;
        (pDVar70->stParaAPI).s16Dummy2[0] = -1;
        pDVar70 = pDVar71;
    } while ((DUMMY_MANUAL_ATTR_t *)(handle2->DUMMY).stManual.stParaAPI.s16Dummy1 != pDVar71);
    (handle2->DUMMY).stManual.stParaAPI.s16Dummy3 = -1;
    (handle2->DUMMY).stManual.stParaAPI.s16Dummy4 = -1;
    pDVar47 = &(handle2->DUMMY).stAuto;
    do
    {
        iVar52 = 0;
        pDVar23 = pDVar47;
        do
        {
            iVar52 = iVar52 + 1;
            pDVar23->stParaAPI[0].s16Dummy0[0] = -1;
            pDVar23->stParaAPI[0].s16Dummy1[0] = -1;
            pDVar23->stParaAPI[0].s16Dummy2[0] = -1;
            pDVar23 = (DUMMY_AUTO_ATTR_t *)(pDVar23->stParaAPI[0].s16Dummy0 + 1);
        } while (iVar52 != 0x100);
        pDVar47->stParaAPI[0].s16Dummy3 = -1;
        pDVar11 = pDVar47->stParaAPI;
        pDVar47->stParaAPI[0].s16Dummy4 = -1;
        pDVar47 = (DUMMY_AUTO_ATTR_t *)(pDVar11 + 1);
    } while ((DUMMY_AUTO_ATTR_t *)pDVar69 != (DUMMY_AUTO_ATTR_t *)(pDVar11 + 1));
    (handle2->DUMMY_EX).bEnable = SS_FALSE;
    pDVar72 = &(handle2->DUMMY_EX).stManual;
    do
    {
        pDVar73 = (DUMMY_EX_MANUAL_ATTR_S *)((pDVar72->stParaAPI).s16DummyEx0 + 1);
        (pDVar72->stParaAPI).s16DummyEx0[0] = -1;
        (pDVar72->stParaAPI).s16DummyEx1[0] = -1;
        (pDVar72->stParaAPI).s16DummyEx2[0] = -1;
        pDVar72 = pDVar73;
    } while ((DUMMY_EX_MANUAL_ATTR_S *)(handle2->DUMMY_EX).stManual.stParaAPI.s16DummyEx1 != pDVar73);
    (handle2->DUMMY_EX).stManual.stParaAPI.s16DummyEx3 = -1;
    (handle2->DUMMY_EX).stManual.stParaAPI.s16DummyEx4 = -1;
    (handle2->TEMP).bEnable = SS_FALSE;
    pMVar24 = (handle2->TEMP).u8TemperatureLut;
    pMVar50 = u8TemperatureLut;
    do
    {
        pMVar58 = pMVar24 + 1;
        *pMVar24 = *pMVar50;
        pMVar24 = pMVar58;
        pMVar50 = pMVar50 + 1;
    } while (&(handle2->TEMP).enOpType != (MI_ISP_OP_TYPE_e *)pMVar58);
    (handle2->TEMP).stManual.stParaAPI.u8SharpnessRatio[0] = '2';
    (handle2->TEMP).stManual.stParaAPI.u8SharpnessRatio[1] = '2';
    (handle2->TEMP).stManual.stParaAPI.u8SaturationRatio = '2';
    (handle2->TEMP).stManual.stParaAPI.u8ColorToneRatio[0] = '2';
    (handle2->TEMP).enOpType = SS_OP_TYP_AUTO;
    (handle2->TEMP).stManual.stParaAPI.s16ObcOffset = 0;
    (handle2->TEMP).stManual.stParaAPI.u8DynamicDPRatio = '2';
    (handle2->TEMP).stManual.stParaAPI.u8CrosstalkRatio = '2';
    (handle2->TEMP).stManual.stParaAPI.u8NRDeSpikeRatio = '2';
    (handle2->TEMP).stManual.stParaAPI.u8NR3DRatio[0] = '2';
    (handle2->TEMP).stManual.stParaAPI.u8NR3DRatio[1] = '2';
    (handle2->TEMP).stManual.stParaAPI.u8NRLumaRatio = '2';
    pTVar13 = &(handle2->TEMP).stManual;
    (pTVar13->stParaAPI).u8ColorToneRatio[1] = '2';
    (pTVar13->stParaAPI).u8ColorToneRatio[2] = '2';
    pTVar75 = &(handle2->TEMP).stAuto;
    do
    {
        pTVar75->stParaAPI[0].s16ObcOffset = 0;
        pTVar12 = pTVar75->stParaAPI;
        pTVar75->stParaAPI[0].u8DynamicDPRatio = '2';
        pTVar75->stParaAPI[0].u8CrosstalkRatio = '2';
        pTVar75->stParaAPI[0].u8NRDeSpikeRatio = '2';
        pTVar75->stParaAPI[0].u8NR3DRatio[0] = '2';
        pTVar75->stParaAPI[0].u8NR3DRatio[1] = '2';
        pTVar75->stParaAPI[0].u8NRLumaRatio = '2';
        pTVar75->stParaAPI[0].u8SharpnessRatio[0] = '2';
        pTVar75->stParaAPI[0].u8SharpnessRatio[1] = '2';
        pTVar75->stParaAPI[0].u8SaturationRatio = '2';
        pTVar75->stParaAPI[0].u8ColorToneRatio[0] = '2';
        pTVar75->stParaAPI[0].u8ColorToneRatio[1] = '2';
        pTVar75->stParaAPI[0].u8ColorToneRatio[2] = '2';
        pTVar75 = (TEMP_AUTO_ATTR_t *)(pTVar12 + 1);
    } while ((TEMP_AUTO_ATTR_t *)&(handle2->TEMP).stManual != (TEMP_AUTO_ATTR_t *)(pTVar12 + 1));
    (handle2->SYS_MCNR).bEnable = SS_TRUE;
    return 0;
}

int hal_IQ_API20_SET_ALL(iq_handle_t *handle, unsigned char omx_ind, unsigned char isoind)
{
    switch (omx_ind)
    {
        case 2:
            IQ_API20_SET_CCM(handle,isoind);
            break;
        case 3:
            IQ_API20_SET_YCUVM10(handle,isoind);
            IQ_API20_SET_ADJUV(handle,isoind);
            break;
        case 4:
            IQ_API20_SET_OBC(handle,isoind);
            break;
        case 5:
            IQ_API20_SET_OBC_P1(handle,isoind);
            break;
        case 6:
            IQ_API20_SET_FCOLOR(handle,isoind);
            break;
        case '\a':
            IQ_API20_SET_GE(handle,isoind);
            break;
        case '\b':
            IQ_API20_SET_SpikeNR(handle,isoind);
            break;
        case '\t':
            IQ_API20_SET_YEE(handle,isoind);
            break;
        case '\n':
            IQ_API20_SET_NR3D(handle,isoind);
            break;
        case '\v':
        case '\f':
        case '\r':
        case 14:
        case '0':
            IQ_API20_SET_GAMA_C2A_ISP(handle,isoind);
            break;
        case 15:
            IQ_API20_SET_CTG(handle,isoind);
            break;
        case 16:
            IQ_API20_SET_NLM(handle,isoind);
            break;
        case 17:
            IQ_API20_SET_DEFOG(handle,isoind);
            break;
        case 19:
            IQ_API20_SET_DPC(handle,isoind);
            break;
        case 20:
            IQ_API20_SET_HSV(handle,isoind);
            break;
        case 21:
            IQ_API20_SET_WDR_LOC(handle,isoind);
            break;
        case 22:
            IQ_API20_SET_RGBIR(handle,isoind);
            break;
        case 23:
            IQ_API20_SET_YUVGAMA(handle,isoind);
            break;
        case 25:
            IQ_API20_SET_COLORTRANS(handle,isoind);
            break;
        case 26:
            IQ_API20_SET_HDR(handle,isoind);
            break;
        case 28:
            IQ_API20_SET_PFC(handle,isoind);
            break;
        case 29:
            IQ_API20_SET_SIIR(handle,isoind);
            break;
        case 30:
            IQ_API20_SET_DEMOSAIC(handle,isoind);
            break;
        case ' ':
            IQ_API20_SET_WDRCurveAdv(handle,isoind);
            break;
        case '!':
            IQ_API20_SET_MXNR(handle,isoind);
            break;
        case '\"':
            IQ_API20_SET_R2Y(handle,isoind);
            break;
        case '#':
            IQ_API20_SET_LSC(handle,isoind);
            break;
        case '%':
            IQ_API20_SET_ALSC(handle,isoind);
            break;
        case '\'':
            IQ_API20_SET_DPC_CLUSTER(handle,isoind);
            break;
        case '(':
            IQ_API20_SET_PFC_EX(handle,isoind);
            break;
        case ')':
            IQ_API20_SET_HDR_EX(handle,isoind);
            break;
        case '*':
            IQ_API20_SET_YEE_EX(handle,isoind);
            break;
        case '+':
            IQ_API20_SET_NR3D_EX(handle,isoind);
            break;
        case ',':
            IQ_API20_SET_GNR(handle,isoind);
            break;
        case '-':
            IQ_API20_SET_DUMMY(handle,isoind);
            break;
        case '.':
            IQ_API20_SET_DUMMY_EX(handle,isoind);
            break;
        case '/':
            IQ_API20_SET_WDRCurveFull(handle,isoind);
            break;
        case '2':
            IQ_API20_SET_TEMP(handle,isoind);
    }
    return 1;
}
