#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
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

#define IQ_NR3D_EN                               0x000
#define IQ_NR3D_HISTW_LUT_M2S                    0x012
#define IQ_NR3D_HIST_UPDATE_PERIOD_M2S           0x02A
#define IQ_NR3D_BM_EN                            0x086
#define IQ_NR3D_BM_MOT_TH                        0x08A
#define IQ_NR3D_BM_LUMA_TH                       0x08C
#define IQ_NR3D_LUT                              0x1B2
#define IQ_NR3D_NPF_NODE_DIST                    0x1D2
#define IQ_NR3D_TNR_STR_Y                        0x1E2
#define IQ_NR3D_TNR_STR_C                        0x1E4
#define IQ_NR3D_TNR_DBG                          0x1E6
#define IQ_NR3D_TNR_EE_BLENDING_W                0x1E8
#define IQ_NR3D_NOISE_MEAN_R                     0x1F8
#define IQ_NR3D_NOISE_MEAN_G                     0x210
#define IQ_NR3D_NOISE_MEAN_B                     0x228
#define IQ_NR3D_NOISE_STD_R                      0x240
#define IQ_NR3D_NOISE_STD_G                      0x258
#define IQ_NR3D_NOISE_STD_B                      0x270
#define IQ_NR3D_NOISE_MEAN_R_HDR                 0x288
#define IQ_NR3D_NOISE_MEAN_G_HDR                 0x2A0
#define IQ_NR3D_NOISE_MEAN_B_HDR                 0x2B8
#define IQ_NR3D_NOISE_STD_R_HDR                  0x2D0
#define IQ_NR3D_NOISE_STD_G_HDR                  0x2E8
#define IQ_NR3D_NOISE_STD_B_HDR                  0x300
#define IQ_NR3D_SW_K1                            0x318
#define IQ_NR3D_SW_K2                            0x31A
#define IQ_NR3D_SW_K1_X                          0x31C
#define IQ_NR3D_SW_K2_X                          0x31E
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
#define IQ_LSC_EN                                0x000
#define IQ_LSC_CENTER_X                          0x004
#define IQ_LSC_CENTER_Y                          0x006
#define IQ_LSC_SHIFT                             0x008
#define IQ_LSC_RATE_X                            0x00C
#define IQ_LSC_RATE_Y                            0x00E
#define IQ_LSC_R_GAIN_TABLE                      0x010
#define IQ_LSC_G_GAIN_TABLE                      0x050
#define IQ_LSC_B_GAIN_TABLE                      0x090
#define IQ_ALSC_EN                               0x000
#define IQ_ALSC_GTBL_WIDTH_M1                    0x00A
#define IQ_ALSC_GTBL_HEIGHT_M1                   0x00C
#define IQ_ALSC_DEL_X_LUT                        0x014
#define IQ_ALSC_DEL_Y_LUT                        0x02E
#define IQ_ALSC_CCT_THR                          0x048
#define IQ_ALSC_R_GAIN_TABLE                     0x04A
#define IQ_ALSC_G_GAIN_TABLE                     0x3E0
#define IQ_ALSC_B_GAIN_TABLE                     0x776
#define IQ_HDR_EN                                0x000
#define IQ_HDR_DBG_MODE                          0x00E
#define IQ_HDR_SENSOR_EXP_RATIO                  0x010
#define IQ_HDR_L_BLEND_V                         0x014
#define IQ_HDR_S_BLEND_V                         0x016
#define IQ_HDR_C_REF_SEL                         0x01A
#define IQ_HDR_DYN_RATIO_EN                      0x01C
#define IQ_HDR_Y_SRC_SEL                         0x048
#define IQ_HDR_MOTION_MAXVAL_MODE                0x04A
#define IQ_HDR_NOISE_LEVEL_LUMA_SEL              0x04C
#define IQ_HDR_YWT_TH1                           0x04E
#define IQ_HDR_YWT_TH2                           0x050
#define IQ_HDR_NOISE_LEVEL                       0x054
#define IQ_HDR_MOTIONP_ADJ_X                     0x074
#define IQ_HDR_MOTIONP_ADJ_Y                     0x07A
#define IQ_HDR_MOTIONN_ADJ_X                     0x088
#define IQ_HDR_MOTIONN_ADJ_Y                     0x08E
#define IQ_HDR_YWT_NR_TH1                        0x0DC
#define IQ_HDR_YWT_NR_TH2                        0x0DE
#define IQ_HDR_BLEND_RATIO_X                     0x0E2
#define IQ_HDR_BLEND_RATIO_Y                     0x0E8
#define IQ_HDR_MOTIONL_ADJ_X                     0x112
#define IQ_HDR_MOTIONL_ADJ_Y                     0x118
#define IQ_HDR_BNR_EN                            0x126
#define IQ_HDR_BNR_FILTER_STR                    0x128
#define IQ_HDR_BNR_PREFLT_STR                    0x12A
#define IQ_HDR_BNR_LUMA_DIST_X                   0x12C
#define IQ_HDR_BNR_LUMA_GAIN_Y                   0x132
#define IQ_HDR_BNR_WEI_X                         0x148
#define IQ_HDR_BNR_WEI_Y                         0x14A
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
#define IQ_ANTICT_EN                             0x000
#define IQ_ANTICT_TH                             0x006
#define IQ_ANTICT_SFT                            0x008
#define IQ_ANTICT_TH_OFFSET                      0x00A
#define IQ_ANTICT_Y_LUT                          0x00E
#define IQ_RGBIR_EN                              0x000
#define IQ_RGBIR_MODE4x4                         0x002
#define IQ_RGBIR_OFFSET_EN                       0x006
#define IQ_RGBIR_OFT_R_RATIO_BY_Y                0x018
#define IQ_RGBIR_OFT_G_RATIO_BY_Y                0x024
#define IQ_RGBIR_OFT_B_RATIO_BY_Y                0x030
#define IQ_WDRLOC_EN                             0x000
#define IQ_WDRLOC_SAT_SRC                        0x012
#define IQ_WDRLOC_NR_EN                          0x016
#define IQ_WDRLOC_NR_STR                         0x020
#define IQ_WDRLOC_STRENGTH                       0x02C
#define IQ_WDRLOC_VND_BYPASS                     0x03A
#define IQ_WDRLOC_SYN_L                          0x03E
#define IQ_WDRLOC_SYN_C1                         0x042
#define IQ_WDRLOC_SYN_SLP                        0x046
#define IQ_WDRLOC_AMPLIMIT_BRIGHT                0x048
#define IQ_WDRLOC_AMPLIMIT_DARK                  0x04A
#define IQ_WDRLOC_SYN_C2                         0x04C
#define IQ_WDRLOC_NR_STR_MOT                     0x054
#define IQ_WDRLOC_NR_NOS_MOT                     0x064
#define IQ_WDRLOC_BG1_BOXNUM                     0x074
#define IQ_WDRLOC_BG2_BOXNUM                     0x076
#define IQ_WDRLOC_BG1_SIGMA                      0x078
#define IQ_WDRLOC_SW_K1                          0x0AE
#define IQ_WDRLOC_SW_K2                          0x0B0
#define IQ_WDRLOC_NOSR_S                         0x0B4
#define IQ_WDRLOC_NOSR_VTH                       0x0C0
#define IQ_WDRLOC_NOSR_VGN                       0x0DA
#define IQ_WDRLOC_NOSG_S                         0x0F6
#define IQ_WDRLOC_NOSG_VTH                       0x102
#define IQ_WDRLOC_NOSG_VGN                       0x11C
#define IQ_WDRLOC_NOSB_S                         0x138
#define IQ_WDRLOC_NOSB_VTH                       0x144
#define IQ_WDRLOC_NOSB_VGN                       0x15E
#define IQ_WDRLOC_FB_S                           0x178
#define IQ_WDRLOC_FB_V                           0x198
#define IQ_WDRLOC_FB_S_HDR                       0x1D8
#define IQ_WDRLOC_FB_V_HDR                       0x1F8
#define IQ_WDRLOC_ALPHA_C                        0x238
#define IQ_WDRLOC_BG1_WS                         0x27C
#define IQ_WDRLOC_BG1_WV                         0x288
#define IQ_WDRLOC_BG2_WS                         0x2A4
#define IQ_WDRLOC_BG2_WV                         0x2B0
#define IQ_WDRLOC_LINEAR_C                       0x2CA
#define IQ_WDRLOC_NONLINEAR_C                    0x30C
#define IQ_WDRLOC_SAT_CB                         0x34E
#define IQ_WDRLOC_SAT_CR                         0x390
#define IQ_WDRLOC_VND_S                          0x3D4
#define IQ_WDRLOC_VND_VTH                        0x3DC
#define IQ_WDRLOC_VND_VGN                        0x3EE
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
#define IQ_SDC_EN                                0x000
#define IQ_SDC_TBL                               0x00C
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
#define IQ_CCM_EN                                0x000
#define IQ_CCM_COEFF                             0x002
#define IQ_CCM_SAT_GAIN                          0x014
#define IQ_CCM_CCT_THR                           0x016
#define IQ_HSV_EN                                0x000
#define IQ_HSV_SAT_INCREASE_MODE                 0x01E
#define IQ_HSV_SAT_DECREASE_MODE                 0x020
#define IQ_HSV_HUE_BY_SAT_TABLE_X                0x034
#define IQ_HSV_HUE_BY_LIG_TABLE_X                0x03E
#define IQ_HSV_DEBUG_MODE                        0x05A
#define IQ_HSV_SAT_BY_HUE_TABLE_X                0x05C
#define IQ_HSV_SAT_BY_SAT_TABLE_X                0x080
#define IQ_HSV_MAXSAT_BY_SAT_TABLE_X             0x092
#define IQ_HSV_MINSAT_BY_SAT_TABLE_X             0x0A4
#define IQ_HSV_SAT_BY_SY_TABLE_X                 0x0B6
#define IQ_HSV_SAT_BY_LIG_TABLE_X                0x0D4
#define IQ_HSV_SAT_BY_LIG_SFT_X                  0x0E8
#define IQ_HSV_LIG_BY_HUE_TABLE_X                0x0F0
#define IQ_HSV_LIG_BY_SAT_TABLE_X                0x13C
#define IQ_HSV_LIG_BY_LIG_TABLE_X                0x146
#define IQ_HSV_LIG_GP_TH                         0x170
#define IQ_HSV_LIG_GP_SLOPE                      0x174
#define IQ_HSV_HUE_BY_HUE_TABLE_X                0x18C
#define IQ_GAMA_C2A_ISP_EN                       0x000
#define IQ_GAMA_C2A_ISP_LUT_R                    0x002
#define IQ_GAMA_C2A_ISP_LUT_G                    0x202
#define IQ_GAMA_C2A_ISP_LUT_B                    0x402
#define IQ_R2Y_EN                                0x000
#define IQ_R2Y_COEFF                             0x002
#define IQ_R2Y_Y_ADD_16_POST_EN                  0x014
#define IQ_YEE_EN                                0x000
#define IQ_YEE_STATE_SEL                         0x00C
#define IQ_YEE_H_DIR_GAIN                        0x010
#define IQ_YEE_H_ALL_GAIN                        0x012
#define IQ_YEE_M_DIR_GAIN                        0x014
#define IQ_YEE_M_ALL_GAIN                        0x016
#define IQ_YEE_H_COR1_DIR                        0x01C
#define IQ_YEE_H_COR1_ALL                        0x01E
#define IQ_YEE_M_COR1_DIR                        0x020
#define IQ_YEE_M_COR1_ALL                        0x022
#define IQ_YEE_ML_DIR_GAIN                       0x024
#define IQ_YEE_ML_ALL_GAIN                       0x026
#define IQ_YEE_ML_COR1_DIR                       0x02A
#define IQ_YEE_ML_COR1_ALL                       0x02C
#define IQ_YEE_FREQ_WEI_MOT_DIR                  0x02E
#define IQ_YEE_FREQ_WEI_MOT_ALL                  0x04E
#define IQ_YEE_FREQ_STATE_COR                    0x06E
#define IQ_YEE_FREQ_STATE_GAIN                   0x070
#define IQ_YEE_DA_STATE_COR                      0x074
#define IQ_YEE_DA_STATE_GAIN                     0x076
#define IQ_YEE_FREQ_WEI_DIR_S                    0x07A
#define IQ_YEE_FREQ_WEI_DIR_M                    0x07E
#define IQ_YEE_FREQ_WEI_ALL_S                    0x082
#define IQ_YEE_FREQ_WEI_ALL_M                    0x086
#define IQ_YEE_LABELE_WEI_STR                    0x08C
#define IQ_YEE_STDV_GAIN_MOT                     0x09E
#define IQ_YEE_STDV_Y                            0x0CE
#define IQ_YEE_STDV_GAIN_D                       0x0F4
#define IQ_YEE_STDV_GAIN_A                       0x102
#define IQ_YEE_STDV_GAIN_SFT_X                   0x10A
#define IQ_YEE_STDV_GAIN                         0x110
#define IQ_YEE_ETC_P_D                           0x11E
#define IQ_YEE_ETC_N_D                           0x12C
#define IQ_YEE_ETC_P_A                           0x140
#define IQ_YEE_ETC_N_A                           0x14E
#define IQ_YEE_COR_P                             0x15C
#define IQ_YEE_COR_N                             0x166
#define IQ_YEE_EDGE_GAIN                         0x170
#define IQ_YEE_SCALE_P                           0x172
#define IQ_YEE_SCALE_N                           0x17C
#define IQ_YEE_DERING_UB                         0x1BC
#define IQ_YEE_DERING_LB                         0x1CE
#define IQ_YEE_DERING_SFT_X                      0x1E0
#define IQ_YEE_DERING_PGAIN                      0x1EE
#define IQ_YEE_DERING_NGAIN                      0x1F6
#define IQ_YEE_DERING_MOT                        0x1FE
#define IQ_YEE_DERING_YMAX_IDX                   0x20E
#define IQ_YEE_DERING_YMIN_IDX                   0x210
#define IQ_YEE_GAIN_BYMOT                        0x212
#define IQ_YEE_EE_DBG_EN                         0x242
#define IQ_YEE_EE_ADJBYHUE                       0x256
#define IQ_YEE_EE_SAT_TH                         0x26E
#define IQ_YEE_EE_BRANCH_STR                     0x276
#define IQ_YEE_EE_BRANCH_STDV_GAIN               0x27E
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
#define IQ_XNR_UVM_STRENGTH                      0x022
#define IQ_XNR_BLEND                             0x024
#define IQ_XNR_SAT_MOT_EN                        0x026
#define IQ_XNR_DESAT_BYMOT                       0x028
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
#define IQ_PFC_EN                                0x000
#define IQ_PFC_SKIP_X                            0x002
#define IQ_PFC_SAT_AMP_EN                        0x004
#define IQ_PFC_DBG_EN                            0x006
#define IQ_PFC_YTH_SAT                           0x00A
#define IQ_PFC_YTH_ADD                           0x00E
#define IQ_PFC_HUE_STR                           0x012
#define IQ_PFC_DY_SIGMA_Y_W                      0x028
#define IQ_PFC_CNT_SIGMA_X                       0x030
#define IQ_PFC_CNT_SIGMA_Y_W                     0x038
#define IQ_PFC_CLIP_OFFSET                       0x052
#define IQ_PFC_GBL_STR                           0x054
#define IQ_PFC_U_STR                             0x056
#define IQ_PFC_V_STR                             0x058
#define IQ_GNR_EN                                0x000
#define IQ_GNR_EDGE_DBG_EN                       0x008
#define IQ_GNR_NRSTR_BY_MOT_LUT                  0x01E
#define IQ_GNR_SMO_STR_BY_LUMA_LUT               0x02E
#define IQ_GNR_NRSTR                             0x03E
#define IQ_GNR_SMOX                              0x042
#define IQ_GNR_SMOW                              0x044
#define IQ_GNR_EDGT_BY_MOT_LUT                   0x054
#define IQ_GNR_EDGT_BY_MOT_LUT1                  0x064
#define IQ_GNR_DFT_LTH                           0x074
#define IQ_GNR_DFT_DTH                           0x078
#define IQ_GNR_SMO1_STR_BY_MOT_LUT               0x07C
#define IQ_GNR_SMO1W                             0x08C
#define IQ_GNR_STR_BY_HUE_LUT                    0x09C
#define IQ_GNR_STR_BY_SAT_TH                     0x0B4
#define IQ_GNR_DFT_LCNT                          0x0C4
#define IQ_GNR_DFT_DCNT                          0x0C6
#define IQ_GNR_DIST_SFT_X                        0x0CA
#define IQ_GNR_SMO_STR_BY_MOT_LUT                0x0E0
#define IQ_GNR_SMO_STR                           0x0F0
#define IQ_GNR_SMO1X                             0x0F2
#define IQ_GNR_DIST_LUT_Y                        0x0F4
#define IQ_GNR_EDGT                              0x0FA
#define IQ_GNR_LUMA_DIST                         0x10A
#define IQ_GNR_NRSTR_BY_LUMA_LUT                 0x112
#define IQ_YEE1_EN                               0x000
#define IQ_YEE1_H_ALL_GAIN                       0x00C
#define IQ_YEE1_M_ALL_GAIN                       0x00E
#define IQ_YEE1_H_COR1_ALL                       0x014
#define IQ_YEE1_M_COR1_ALL                       0x016
#define IQ_YEE1_FREQ_WEI_MOT_ALL                 0x018
#define IQ_YEE1_FREQ_STATE_COR                   0x038
#define IQ_YEE1_FREQ_STATE_GAIN                  0x03A
#define IQ_YEE1_FREQ_WEI_ALL_S                   0x03E
#define IQ_YEE1_FREQ_WEI_ALL_M                   0x042
#define IQ_YEE1_STDV_GAIN_MOT                    0x046
#define IQ_YEE1_STDV_Y                           0x076
#define IQ_YEE1_STDV_GAIN_SFT_X                  0x096
#define IQ_YEE1_STDV_GAIN                        0x09C
#define IQ_YEE1_COR_P                            0x0A4
#define IQ_YEE1_COR_N                            0x0AE
#define IQ_YEE1_EDGE_GAIN                        0x0B8
#define IQ_YEE1_SCALE_P                          0x0BA
#define IQ_YEE1_SCALE_N                          0x0C4
#define IQ_YEE1_ETC_SFT_X                        0x0E2
#define IQ_YEE1_ETC_P                            0x0E8
#define IQ_YEE1_ETC_N                            0x0F6
#define IQ_YEE1_DERING_UB                        0x104
#define IQ_YEE1_DERING_LB                        0x116
#define IQ_YEE1_DERING_SFT_X                     0x128
#define IQ_YEE1_DERING_PGAIN                     0x136
#define IQ_YEE1_DERING_NGAIN                     0x13E
#define IQ_YEE1_DERING_MOT                       0x146
#define IQ_YEE1_GAIN_BYMOT                       0x156
#define IQ_YEE1_EE_DBG_EN                        0x186
#define IQ_YEE1_EE_ADJBYHUE                      0x198
#define IQ_YEE1_EE_SAT_TH                        0x1B0
#define IQ_DARK_SHADING_EN                       0x000
#define IQ_DARK_SHADING_RADIUS                   0x00A
#define IQ_DARK_SHADING_BLEND_R                  0x012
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
#define IQ_YUVGAMA_EN                            0x000
#define IQ_YUVGAMA_LUT_Y                         0x004
#define IQ_YUVGAMA_LUT_U                         0x204
#define IQ_YUVGAMA_LUT_V                         0x304
#define IQ_YC10_EN                               0x000
#define IQ_YC10_OFFSET                           0x004
#define IQ_YC10_GAIN                             0x006
#define IQ_UVM10_M                               0x008
#define IQ_COLORTRANS_MIX_EN                     0x000
#define IQ_COLORTRANS_M                          0x006
#define IQ_COLORTRANS_Y_OFFSET                   0x018
#define IQ_COLORTRANS_U_OFFSET                   0x01A
#define IQ_COLORTRANS_V_OFFSET                   0x01C

inline int IQ_API20_LogPrint(IQAPI20_t *handle, MS_U8 api_id, MS_U8 tblscl, MS_U8 isoind);
MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind);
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
MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DARKSHADING(iq_handle_t *handle, MS_U8 isoind);
MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst, MS_BOOL IsYUVGAMMA);
MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 LutGen_WDR_BG_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_BG2_TRANS(MS_U8 *LutSft, MS_U16 *LutV);
inline MS_S32 LutGen_WDR_BG2_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_LTM_ETC(MS_U16 EnhRange, MS_U16 EnhStr, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_LTM_BY(MS_U8 BrtDecayLvl, MS_U8 DrkDecayLvl, MS_U16 *LutVP, MS_U16 *LutVN, MS_U8 *LutSft);
MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_LTM(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_NR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_GBL(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_PFC_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_DEFOG(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_RGBIR(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_R2Y(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_COLORTRANS(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_COLORTRANS_EX(iq_handle_t *handle, MS_U8 isoind);
inline MS_S32 IQ_API20_SET_ROI(iq_handle_t *handle, MS_U8 isoind);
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
inline MS_S32 IQ_API20_SET_CSA(iq_handle_t *handle, MS_U8 isoind);
int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_FPN_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_NE_Apply(iq_handle_t *iq_handle, void *pData);
MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind);
void bit_set(MS_U32 *number, MS_U8 n);
void hal_IQ_API20_IP2API(iq_handle_t *handle, MS_U32 blk_ind);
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_FCOLOR] == 1 || handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_FCOLOR, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DM] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DM.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DM] == 1 || handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_DM, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_FCOLOR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DEMOIRE_EN) = 0;
        }
    }
    else if (handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.FCOLOR.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SIIR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_SAT_MOT_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SIIR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SIIR.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_XNR[i], IQ_XNR_DESAT_BYMOT), u8MotionColorReduceLut, sizeof(u8MotionColorReduceLut));
            }

            {
                MS_U8 u8MotionColorRecoverLutMax[16];
                MS_U8 u8MotionColorRecoverLut[16];

                memcpy(u8MotionColorRecoverLutMax, IQCFG_PTR(handle->iq_api20.IQ_XNR[i], IQ_XNR_DESAT_BYMOT), sizeof(u8MotionColorRecoverLutMax));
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

            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_UVM_STRENGTH) = u8PreStrength;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_SAT_MOT_EN) = 1;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_XNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.XNR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.XNR.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

inline MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8MdThd;
    MS_U8 u8MdThdX;
    MS_U16 u16MdGain;
    MS_U16 u16MdGainX;
    MS_U16 u16MotEdgeRefineStr;
    MS_U8 u8TfStrY;
    MS_U8 u8TfStrC;
    MS_U8 u8MdThdByY[12];
    MS_U8 u8MdGainByY[12];
    MS_U8 u8M2SLut[16];
    MS_U8 u8M2SHistDelayByDiff[16];
    MS_U16 u16TfLut[16];
    MS_U8 u8MotShpBlendLut[16];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_3D] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_Y) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_C) = 0;
        }
        handle->doIP1st[ENU_NR3D] = 0;
    }
    else if (handle->IQAPI20.NR3D.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.NR3D.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                u8TfStrY = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8TfStrY;
                u8TfStrC = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8TfStrC;
                u8MdThd = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdThd;
                u16MdGain = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16MdGain;
                u16MotEdgeRefineStr = handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16MotEdgeRefineStr;
                memcpy(u8MdThdByY, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdThdByY, sizeof(u8MdThdByY));
                memcpy(u8MdGainByY, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MdGainByY, sizeof(u8MdGainByY));
                memcpy(u8M2SLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8M2SLut, sizeof(u8M2SLut));
                memcpy(u8M2SHistDelayByDiff, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8M2SHistDelayByDiff, sizeof(u8M2SHistDelayByDiff));
                memcpy(u16TfLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u16TfLut, sizeof(u16TfLut));
                memcpy(u8MotShpBlendLut, handle->IQAPI20.NR3D.stAuto.stParaAPI[i].u8MotShpBlendLut, sizeof(u8MotShpBlendLut));
            }
            else
            {
                u8TfStrY = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStrY;
                u8TfStrC = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStrC;
                u8MdThd = handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThd;
                u16MdGain = handle->IQAPI20.NR3D.stManual.stParaAPI.u16MdGain;
                u16MotEdgeRefineStr = handle->IQAPI20.NR3D.stManual.stParaAPI.u16MotEdgeRefineStr;
                memcpy(u8MdThdByY, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThdByY, sizeof(u8MdThdByY));
                memcpy(u8MdGainByY, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdGainByY, sizeof(u8MdGainByY));
                memcpy(u8M2SLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u8M2SLut, sizeof(u8M2SLut));
                memcpy(u8M2SHistDelayByDiff, handle->IQAPI20.NR3D.stManual.stParaAPI.u8M2SHistDelayByDiff, sizeof(u8M2SHistDelayByDiff));
                memcpy(u16TfLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u16TfLut, sizeof(u16TfLut));
                memcpy(u8MotShpBlendLut, handle->IQAPI20.NR3D.stManual.stParaAPI.u8MotShpBlendLut, sizeof(u8MotShpBlendLut));
            }

            if (u16MotEdgeRefineStr == 0x3FF)
            {
                u8MdThdX = 0;
                u16MdGainX = 0;
            }
            else
            {
                u8MdThdX = u8MdThd;
                u16MdGainX = u16MdGain + u16MotEdgeRefineStr;
            }

            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_Y) = u8TfStrY;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_C) = u8TfStrC;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1) = u8MdThd;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2) = u16MdGain;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1_X) = u8MdThdX;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2_X) = u16MdGainX;
            memcpy(handle->ne0.cal_motion_th[i], u8MdThdByY, sizeof(u8MdThdByY));
            memcpy(handle->ne0.cal_motion_gain[i], u8MdGainByY, sizeof(u8MdGainByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HISTW_LUT_M2S), u8M2SLut, sizeof(u8M2SLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HIST_UPDATE_PERIOD_M2S), u8M2SHistDelayByDiff, sizeof(u8M2SHistDelayByDiff));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_LUT), u16TfLut, sizeof(u16TfLut));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_EE_BLENDING_W), u8MotShpBlendLut, sizeof(u8MotShpBlendLut));
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
        if (handle->IQAPI20.NR3D_EX.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_NR_3D_EX, isoind);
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_3D] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_Y) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_C) = 0;
        }
    }
    else if (handle->IQAPI20.NR3D_EX.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_DBG) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_BM_EN) = handle->IQAPI20.NR3D_EX.stManual.stParaAPI.bAREn;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_BM_LUMA_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARLumaTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARLumaTh));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_BM_MOT_TH), handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARMotTh, sizeof(handle->IQAPI20.NR3D_EX.stManual.stParaAPI.u8ARMotTh));
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
        if (handle->IQAPI20.NR3D.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_NR_3D, isoind);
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CCM] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_CCM[i], IQ_CCM_EN) = 0;
        }
    }
    else
    {
        if (handle->IQAPI20.CCM.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                if (handle->IQAPI20.CCM.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    for (j = 0; j < 9; j++)
                    {
                        if (handle->IQAPI20.CCM.stAuto.bISOActEn == E_SS_IQ_TRUE && handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CTG] == 1)
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = 0;
    }
    else
    {
        handle->IQAPI20.CTG_Flag.uColorToGray = (handle->IQAPI20.CTG.bEnable == E_SS_IQ_TRUE) ? 1 : 0;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SAT] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M) = 0x20;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 1) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 2) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_UVM10_M + 3) = 0x20;
        }
    }
    else if (handle->IQAPI20.SAT.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SAT.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SAT] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_S_OPT) = 0;
        }
    }
    else if (handle->IQAPI20.SAT.bEnable == E_SS_IQ_TRUE)
    {
        for (j = 0; j < 5; j++)
        {
            CheckY += _exp(2, handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv[j]);
            CheckS += _exp(2, handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv[j]);
            if ((j == 3 && (CheckY > 255 || CheckS > 255)) || (j == 4 && (CheckY < 256 || CheckS < 256)))
            {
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
                    return 0x100;
                }
            }
        }

        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SAT.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_OBC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_OBC[i], IQ_OBC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.OBC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.OBC.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_OBC_P1] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_OBC_P1[i], IQ_OBC_P1_EN) = 0;
        }
    }
    else if (handle->IQAPI20.OBC_P1.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.OBC_P1.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_CR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_EN) = 0;
        }
    }
    else if (handle->IQAPI20.CR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.CR.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_DESPIKE] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.NRDeSpike.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.NRDeSpike.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U16 u16ShiftByYBase[16] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
    MS_U8 u8SharpnessUD[3];
    MS_U8 u8SharpnessD[3];
    MS_U8 u8PreCorUD[3];
    MS_U8 u8PreCorD[3];
    MS_U8 u8FilterSel;
    MS_U8 u8StateByGain[2];
    MS_U8 u8StateByOffset[2];
    MS_U8 u8StdvByY[9];
    MS_U8 u8StdvByMot[16];
    MS_U16 u16UDWeiByState[4];
    MS_U16 u16DWeiByState[4];
    MS_U16 u16UDWeiByMot[16];
    MS_U16 u16DWeiByMot[16];
    MS_U8 u8UDGainByStd[7];
    MS_U8 u8DGainByStd[7];
    MS_U16 u16UDEdgeKillLutUp[7];
    MS_U16 u16UDEdgeKillLutDown[7];
    MS_U16 u16DEdgeKillLutUp[7];
    MS_U16 u16DEdgeKillLutDown[7];
    MS_U16 u16DRatioByState[9];
    MS_U16 u16EdgeGain;
    MS_U8 u8GainByStd[7];
    MS_U8 u8GainByStdSft[6];
    MS_U8 u8CorByY[9];
    MS_U8 u8SclByY[9];
    MS_U8 u8GainByMot[16];
    MS_U8 u8DerRmNRCnt[2];
    MS_U8 u8DerOverShootGain[7];
    MS_U8 u8DerUnderShootGain[7];
    MS_U8 u8DerGainByMot[16];
    MS_U16 u16DerOverShootLimitByY[9];
    MS_U16 u16DerUnderShootLimitByY[9];
    MS_U8 u8StrengthByHue[24];
    MS_U8 u8StrengthBySat[2];
    MS_U8 u8BranchStrength;
    MS_U8 u8BranchGainByStd[7];
    MS_CAM_BOOL bDbgEn;
    MS_U16 u16DerShiftByY[9];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SHP] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SHP.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                memcpy(u8SharpnessUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SharpnessUD, sizeof(u8SharpnessUD));
                memcpy(u8SharpnessD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SharpnessD, sizeof(u8SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8PreCorD, sizeof(u8PreCorD));
                u8FilterSel = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8FilterSel;
                memcpy(u8StateByGain, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StateByGain, sizeof(u8StateByGain));
                memcpy(u8StateByOffset, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StateByOffset, sizeof(u8StateByOffset));
                memcpy(u8StdvByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StdvByY, sizeof(u8StdvByY));
                memcpy(u8StdvByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StdvByMot, sizeof(u8StdvByMot));
                memcpy(u16UDWeiByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UDWeiByState, sizeof(u16UDWeiByState));
                memcpy(u16DWeiByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DWeiByState, sizeof(u16DWeiByState));
                memcpy(u16UDWeiByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UDWeiByMot, sizeof(u16UDWeiByMot));
                memcpy(u16DWeiByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DWeiByMot, sizeof(u16DWeiByMot));
                memcpy(u8UDGainByStd, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8UDGainByStd, sizeof(u8UDGainByStd));
                memcpy(u8DGainByStd, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DGainByStd, sizeof(u8DGainByStd));
                memcpy(u16UDEdgeKillLutUp, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UDEdgeKillLutUp, sizeof(u16UDEdgeKillLutUp));
                memcpy(u16UDEdgeKillLutDown, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16UDEdgeKillLutDown, sizeof(u16UDEdgeKillLutDown));
                memcpy(u16DEdgeKillLutUp, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DEdgeKillLutUp, sizeof(u16DEdgeKillLutUp));
                memcpy(u16DEdgeKillLutDown, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DEdgeKillLutDown, sizeof(u16DEdgeKillLutDown));
                memcpy(u16DRatioByState, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DRatioByState, sizeof(u16DRatioByState));
                u16EdgeGain = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16EdgeGain;
                memcpy(u8GainByStd, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8CorByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8CorByY, sizeof(u8CorByY));
                memcpy(u8SclByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8SclByY, sizeof(u8SclByY));
                memcpy(u8GainByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8GainByMot, sizeof(u8GainByMot));
                memcpy(u8DerRmNRCnt, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DerRmNRCnt, sizeof(u8DerRmNRCnt));
                memcpy(u8DerOverShootGain, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DerOverShootGain, sizeof(u8DerOverShootGain));
                memcpy(u8DerUnderShootGain, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
                memcpy(u8DerGainByMot, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8DerGainByMot, sizeof(u8DerGainByMot));
                memcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DerOverShootLimitByY, sizeof(u16DerOverShootLimitByY));
                memcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u16DerUnderShootLimitByY, sizeof(u16DerUnderShootLimitByY));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8StrengthBySat, sizeof(u8StrengthBySat));
                u8BranchStrength = handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8BranchStrength;
                memcpy(u8BranchGainByStd, handle->IQAPI20.SHP.stAuto.stParaAPI[i].u8BranchGainByStd, sizeof(u8BranchGainByStd));
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP.stAuto.stParaAPI[i].bDbgEn;
                memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
                for (j = 1; j < 9; j++)
                {
                    if (j == 1)
                    {
                        u16DerShiftByY[j] = u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_DERING_SFT_X), 15)];
                    }
                    else
                    {
                        u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq.IQ_YEE[i], IQ_YEE_DERING_SFT_X + j - 1), 15)] + u16DerShiftByY[j - 1], 0xFFFF);
                    }
                }
            }
            else
            {
                memcpy(u8SharpnessUD, handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessUD, sizeof(u8SharpnessUD));
                memcpy(u8SharpnessD, handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessD, sizeof(u8SharpnessD));
                memcpy(u8PreCorUD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorUD, sizeof(u8PreCorUD));
                memcpy(u8PreCorD, handle->IQAPI20.SHP.stManual.stParaAPI.u8PreCorD, sizeof(u8PreCorD));
                u8FilterSel = handle->IQAPI20.SHP.stManual.stParaAPI.u8FilterSel;
                memcpy(u8StateByGain, handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByGain, sizeof(u8StateByGain));
                memcpy(u8StateByOffset, handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByOffset, sizeof(u8StateByOffset));
                memcpy(u8StdvByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8StdvByY, sizeof(u8StdvByY));
                memcpy(u8StdvByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8StdvByMot, sizeof(u8StdvByMot));
                memcpy(u16UDWeiByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByState, sizeof(u16UDWeiByState));
                memcpy(u16DWeiByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByState, sizeof(u16DWeiByState));
                memcpy(u16UDWeiByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByMot, sizeof(u16UDWeiByMot));
                memcpy(u16DWeiByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByMot, sizeof(u16DWeiByMot));
                memcpy(u8UDGainByStd, handle->IQAPI20.SHP.stManual.stParaAPI.u8UDGainByStd, sizeof(u8UDGainByStd));
                memcpy(u8DGainByStd, handle->IQAPI20.SHP.stManual.stParaAPI.u8DGainByStd, sizeof(u8DGainByStd));
                memcpy(u16UDEdgeKillLutUp, handle->IQAPI20.SHP.stManual.stParaAPI.u16UDEdgeKillLutUp, sizeof(u16UDEdgeKillLutUp));
                memcpy(u16UDEdgeKillLutDown, handle->IQAPI20.SHP.stManual.stParaAPI.u16UDEdgeKillLutDown, sizeof(u16UDEdgeKillLutDown));
                memcpy(u16DEdgeKillLutUp, handle->IQAPI20.SHP.stManual.stParaAPI.u16DEdgeKillLutUp, sizeof(u16DEdgeKillLutUp));
                memcpy(u16DEdgeKillLutDown, handle->IQAPI20.SHP.stManual.stParaAPI.u16DEdgeKillLutDown, sizeof(u16DEdgeKillLutDown));
                memcpy(u16DRatioByState, handle->IQAPI20.SHP.stManual.stParaAPI.u16DRatioByState, sizeof(u16DRatioByState));
                u16EdgeGain = handle->IQAPI20.SHP.stManual.stParaAPI.u16EdgeGain;
                memcpy(u8GainByStd, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8CorByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8CorByY, sizeof(u8CorByY));
                memcpy(u8SclByY, handle->IQAPI20.SHP.stManual.stParaAPI.u8SclByY, sizeof(u8SclByY));
                memcpy(u8GainByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByMot, sizeof(u8GainByMot));
                memcpy(u8DerRmNRCnt, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerRmNRCnt, sizeof(u8DerRmNRCnt));
                memcpy(u8DerOverShootGain, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerOverShootGain, sizeof(u8DerOverShootGain));
                memcpy(u8DerUnderShootGain, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
                memcpy(u8DerGainByMot, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerGainByMot, sizeof(u8DerGainByMot));
                memcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP.stManual.stParaAPI.u16DerOverShootLimitByY, sizeof(u16DerOverShootLimitByY));
                memcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP.stManual.stParaAPI.u16DerUnderShootLimitByY, sizeof(u16DerUnderShootLimitByY));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP.stManual.stParaAPI.u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP.stManual.stParaAPI.u8StrengthBySat, sizeof(u8StrengthBySat));
                u8BranchStrength = handle->IQAPI20.SHP.stManual.stParaAPI.u8BranchStrength;
                memcpy(u8BranchGainByStd, handle->IQAPI20.SHP.stManual.stParaAPI.u8BranchGainByStd, sizeof(u8BranchGainByStd));
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP.stManual.stParaAPI.bDbgEn;
                memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
                for (j = 1; j < 9; j++)
                {
                    if (j == 1)
                    {
                        u16DerShiftByY[j] = u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq_sub.IQ_YEE, IQ_YEE_DERING_SFT_X), 15)];
                    }
                    else
                    {
                        u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq_sub.IQ_YEE, IQ_YEE_DERING_SFT_X + j - 1), 15)] + u16DerShiftByY[j - 1], 0xFFFF);
                    }
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_ALL_GAIN) = u8SharpnessUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_ALL_GAIN) = u8SharpnessUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_ALL_GAIN) = u8SharpnessUD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_DIR_GAIN) = u8SharpnessD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_DIR_GAIN) = u8SharpnessD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_DIR_GAIN) = u8SharpnessD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_COR1_ALL) = u8PreCorUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_COR1_ALL) = u8PreCorUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_COR1_ALL) = u8PreCorUD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_COR1_DIR) = u8PreCorD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_COR1_DIR) = u8PreCorD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_COR1_DIR) = u8PreCorD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_STATE_SEL) = u8FilterSel;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DA_STATE_GAIN) = u8StateByGain[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DA_STATE_COR) = u8StateByOffset[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_STATE_GAIN) = u8StateByGain[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_STATE_COR) = u8StateByOffset[1];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_Y), u8StdvByY, sizeof(u8StdvByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_MOT), u8StdvByMot, sizeof(u8StdvByMot));
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_S) = u16UDWeiByState[0];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_S + 2) = u16UDWeiByState[1];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_M) = u16UDWeiByState[2];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_M + 2) = u16UDWeiByState[3];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_S) = u16DWeiByState[0];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_S + 2) = u16DWeiByState[1];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_M) = u16DWeiByState[2];
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_M + 2) = u16DWeiByState[3];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_ALL), u16UDWeiByMot, sizeof(u16UDWeiByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_DIR), u16DWeiByMot, sizeof(u16DWeiByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_A), u8UDGainByStd, sizeof(u8UDGainByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_D), u8DGainByStd, sizeof(u8DGainByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P_A), u16UDEdgeKillLutUp, sizeof(u16UDEdgeKillLutUp));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P_D), u16DEdgeKillLutUp, sizeof(u16DEdgeKillLutUp));
            for (j = 0; j < 7; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_N_A, j) = -u16UDEdgeKillLutDown[j];
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_N_D, j) = -u16DEdgeKillLutDown[j];
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_LABELE_WEI_STR), u16DRatioByState, sizeof(u16DRatioByState));
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_EDGE_GAIN) = u16EdgeGain;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN), u8GainByStd, sizeof(u8GainByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_SFT_X), u8GainByStdSft, sizeof(u8GainByStdSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_P), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_N), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_P), u8SclByY, sizeof(u8SclByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_N), u8SclByY, sizeof(u8SclByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), u8GainByMot, sizeof(u8GainByMot));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_YMIN_IDX) = u8DerRmNRCnt[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_YMAX_IDX) = u8DerRmNRCnt[1];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_PGAIN), u8DerOverShootGain, sizeof(u8DerOverShootGain));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_NGAIN), u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_MOT), u8DerGainByMot, sizeof(u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_UB, j) = IQ_MIN(u16DerOverShootLimitByY[j] + u16DerShiftByY[j], 2047);
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_LB, j) = IQ_MINMAX(u16DerShiftByY[j] - u16DerUnderShootLimitByY[j], 0, 2047);
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_ADJBYHUE), u8StrengthByHue, sizeof(u8StrengthByHue));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_SAT_TH), u8StrengthBySat, sizeof(u8StrengthBySat));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_BRANCH_STR) = u8BranchStrength;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_BRANCH_STDV_GAIN), u8BranchGainByStd, sizeof(u8BranchGainByStd));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_DBG_EN) = bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EN) = 1;
        }

        if (IQCFG_U8(handle->iq_api20.IQ_YEE[handle->iq_info3a.iq_ind_now], IQ_YEE_EE_DBG_EN) != handle->bIsYEEDbg)
        {
            handle->bIsRetrigger = 1;
            handle->bIsYEEDbg = ~handle->bIsYEEDbg;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U16 u16ShiftByYBase[16] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
    MS_U8 u8Sharpness[2];
    MS_U8 u8PreCor[2];
    MS_U8 u8StateByGain;
    MS_U8 u8StateByOffset;
    MS_U8 u8StdvByY[9];
    MS_U8 u8StdvByMot[16];
    MS_U16 u16WeiByState[4];
    MS_U16 u16WeiByMot[16];
    MS_U16 u16EdgeGain;
    MS_U8 u8GainByStd[7];
    MS_U8 u8GainByStdSft[6];
    MS_U8 u8CorByY[9];
    MS_U8 u8SclByY[9];
    MS_U8 u8GainByMot[16];
    MS_U8 u8DerOverShootGain[7];
    MS_U8 u8DerUnderShootGain[7];
    MS_U8 u8DerGainByMot[16];
    MS_U16 u16DerOverShootLimitByY[9];
    MS_U16 u16DerUnderShootLimitByY[9];
    MS_U8 u8StrengthByHue[24];
    MS_U8 u8StrengthBySat[2];
    MS_CAM_BOOL bDbgEn;
    MS_U16 u16DerShiftByY[9];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_SHP_EX] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EN) = 0;
        }
    }
    else if (handle->IQAPI20.SHP_EX.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                memcpy(u8Sharpness, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8Sharpness, sizeof(u8Sharpness));
                memcpy(u8PreCor, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8PreCor, sizeof(u8PreCor));
                u8StateByGain = handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StateByGain;
                u8StateByOffset = handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StateByOffset;
                memcpy(u8StdvByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StdvByY, sizeof(u8StdvByY));
                memcpy(u8StdvByMot, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StdvByMot, sizeof(u8StdvByMot));
                memcpy(u16WeiByState, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16WeiByState, sizeof(u16WeiByState));
                memcpy(u16WeiByMot, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16WeiByMot, sizeof(u16WeiByMot));
                u16EdgeGain = handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16EdgeGain;
                memcpy(u8GainByStd, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8CorByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8CorByY, sizeof(u8CorByY));
                memcpy(u8SclByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8SclByY, sizeof(u8SclByY));
                memcpy(u8GainByMot, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8GainByMot, sizeof(u8GainByMot));
                memcpy(u8DerOverShootGain, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8DerOverShootGain, sizeof(u8DerOverShootGain));
                memcpy(u8DerUnderShootGain, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
                memcpy(u8DerGainByMot, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8DerGainByMot, sizeof(u8DerGainByMot));
                memcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16DerOverShootLimitByY, sizeof(u16DerOverShootLimitByY));
                memcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u16DerUnderShootLimitByY, sizeof(u16DerUnderShootLimitByY));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat, sizeof(u8StrengthBySat));
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i].bDbgEn;
                memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
                for (j = 1; j < 9; j++)
                {
                    if (j == 1)
                    {
                        u16DerShiftByY[j] = u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq.IQ_YEE1[i], IQ_YEE1_DERING_SFT_X), 15)];
                    }
                    else
                    {
                        u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq.IQ_YEE1[i], IQ_YEE1_DERING_SFT_X + j - 1), 15)] + u16DerShiftByY[j - 1], 0xFFFF);
                    }
                }
            }
            else
            {
                memcpy(u8Sharpness, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8Sharpness, sizeof(u8Sharpness));
                memcpy(u8PreCor, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8PreCor, sizeof(u8PreCor));
                u8StateByGain = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StateByGain;
                u8StateByOffset = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StateByOffset;
                memcpy(u8StdvByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StdvByY, sizeof(u8StdvByY));
                memcpy(u8StdvByMot, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StdvByMot, sizeof(u8StdvByMot));
                memcpy(u16WeiByState, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByState, sizeof(u16WeiByState));
                memcpy(u16WeiByMot, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByMot, sizeof(u16WeiByMot));
                u16EdgeGain = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16EdgeGain;
                memcpy(u8GainByStd, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByStd, sizeof(u8GainByStd));
                memcpy(u8GainByStdSft, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByStdSft, sizeof(u8GainByStdSft));
                memcpy(u8CorByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8CorByY, sizeof(u8CorByY));
                memcpy(u8SclByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SclByY, sizeof(u8SclByY));
                memcpy(u8GainByMot, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByMot, sizeof(u8GainByMot));
                memcpy(u8DerOverShootGain, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerOverShootGain, sizeof(u8DerOverShootGain));
                memcpy(u8DerUnderShootGain, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
                memcpy(u8DerGainByMot, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerGainByMot, sizeof(u8DerGainByMot));
                memcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16DerOverShootLimitByY, sizeof(u16DerOverShootLimitByY));
                memcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16DerUnderShootLimitByY, sizeof(u16DerUnderShootLimitByY));
                memcpy(u8StrengthByHue, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthByHue, sizeof(u8StrengthByHue));
                memcpy(u8StrengthBySat, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthBySat, sizeof(u8StrengthBySat));
                bDbgEn = (MS_CAM_BOOL)handle->IQAPI20.SHP_EX.stManual.stParaAPI.bDbgEn;
                memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
                for (j = 1; j < 9; j++)
                {
                    if (j == 1)
                    {
                        u16DerShiftByY[j] = u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq_sub.IQ_YEE1, IQ_YEE1_DERING_SFT_X), 15)];
                    }
                    else
                    {
                        u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQ_MIN(IQCFG_U8(handle->iq_sub.IQ_YEE1, IQ_YEE1_DERING_SFT_X + j - 1), 15)] + u16DerShiftByY[j - 1], 0xFFFF);
                    }
                }
            }

            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_H_ALL_GAIN) = u8Sharpness[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_M_ALL_GAIN) = u8Sharpness[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_H_COR1_ALL) = u8PreCor[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_M_COR1_ALL) = u8PreCor[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_GAIN) = u8StateByGain;
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_COR) = u8StateByOffset;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_Y), u8StdvByY, sizeof(u8StdvByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_GAIN_MOT), u8StdvByMot, sizeof(u8StdvByMot));
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_S) = u16WeiByState[0];
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_S + 2) = u16WeiByState[1];
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_M) = u16WeiByState[2];
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_M + 2) = u16WeiByState[3];
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_MOT_ALL), u16WeiByMot, sizeof(u16WeiByMot));
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EDGE_GAIN) = u16EdgeGain;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_GAIN), u8GainByStd, sizeof(u8GainByStd));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_GAIN_SFT_X), u8GainByStdSft, sizeof(u8GainByStdSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_COR_P), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_COR_N), u8CorByY, sizeof(u8CorByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_SCALE_P), u8SclByY, sizeof(u8SclByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_SCALE_N), u8SclByY, sizeof(u8SclByY));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_GAIN_BYMOT), u8GainByMot, sizeof(u8GainByMot));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_PGAIN), u8DerOverShootGain, sizeof(u8DerOverShootGain));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_NGAIN), u8DerUnderShootGain, sizeof(u8DerUnderShootGain));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_MOT), u8DerGainByMot, sizeof(u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_UB, j) = IQ_MIN(u16DerOverShootLimitByY[j] + u16DerShiftByY[j], 2047);
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_LB, j) = IQ_MINMAX(u16DerShiftByY[j] - u16DerUnderShootLimitByY[j], 0, 2047);
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_ADJBYHUE), u8StrengthByHue, sizeof(u8StrengthByHue));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_SAT_TH), u8StrengthBySat, sizeof(u8StrengthBySat));
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_DBG_EN) = bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EN) = 1;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_DARKSHADING(iq_handle_t *handle, MS_U8 isoind)
{
    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DARKSHADING] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_DARK_SHADING[0], IQ_DARK_SHADING_EN) = 0;
    }
    else if (handle->IQAPI20.DARK_SHADING.bEnable == E_SS_IQ_TRUE)
    {
        IQCFG_U16(handle->iq_api20.IQ_DARK_SHADING[0], IQ_DARK_SHADING_RADIUS) = handle->IQAPI20.DARK_SHADING.stManual.stParaAPI.u16Radius;
        IQCFG_U8(handle->iq_api20.IQ_DARK_SHADING[0], IQ_DARK_SHADING_BLEND_R) = handle->IQAPI20.DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary;
        IQCFG_U8(handle->iq_api20.IQ_DARK_SHADING[0], IQ_DARK_SHADING_EN) = 1;
    }

    return 0;
}

MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst, MS_BOOL IsYUVGAMMA)
{
    MS_S32 i;
    MS_S32 Lev_cst2, Lev_bri2, Lev_lig2;
    MS_U16 temp3;
    MS_S32 temp2;
    MS_S32 temp;
    MS_S32 gain;
    MS_S32 offset;
    MS_U16 BriGainBase = 1000;
    MS_U16 BriMaxGain = IsYUVGAMMA ? 1500 : 2500;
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
        gain = (Lev_bri2 - 64) * (BriMaxGain - BriGainBase) / 50;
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

MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_YUVGMA] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 0;
        }
        return 0;
    }

    if (handle->IQAPI20.YUVGMA.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.YUVGMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[8] != -1)
    {
        MS_U16 *srcG;
        MS_U16 dstG[256] = {0};
        MS_U16 tmpG[256] = {0};
        MS_U32 Lev_cst = 50;
        MS_U32 Lev_bri = 50;
        MS_U32 Lev_lig = 50;

        if (handle->IQAPI20.BRI.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.LIG.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.CST.bEnable != E_SS_IQ_FALSE)
        {
            if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.BRI.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            if (handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.LIG.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.CST.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            IQCFG_U8(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_EN) = 1;
            srcG = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_YUVGAMA[i], IQ_YUVGAMA_LUT_Y);
            if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_BRI] == 0)
            {
                Lev_bri = handle->iq_api20.IQ_LEV_BRI[i];
            }
            if (handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_LIG] == 0)
            {
                Lev_lig = handle->iq_api20.IQ_LEV_LIG[i];
            }
            if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_CST] == 0)
            {
                Lev_cst = handle->iq_api20.IQ_LEV_CST[i];
            }
            LutGen_GAMA_EFFECT(handle, dstG, srcG, tmpG, Lev_bri, Lev_lig, Lev_cst, 1);
            memcpy(srcG, dstG, sizeof(dstG));
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8HotPixCnt;
    MS_U8 u8DarkPixCnt;
    MS_U8 u8HotPix[4];
    MS_U8 u8DarkPix[4];
    MS_U8 u8DbgMode;
    MS_U16 u16EdgeThByLuma[8];
    MS_U8 u8LumaSft[7];
    MS_U8 u8EdgeThByMot[16];
    MS_U8 u8EdgeThByMot1[16];
    MS_U8 u8SF1_str;
    MS_U8 u8SF2_str;
    MS_U8 u8SF3_KerStr;
    MS_U8 u8SF3_KerWei[16];
    MS_U8 u8SF3_StrByLuma[8];
    MS_U8 u8SF3_StrByMot[16];
    MS_U8 u8SF3_StrByHue[24];
    MS_U8 u8SF3_StrByHue_SatTh[2];
    MS_U8 u8SF3_StrByRadius_Sft[5];
    MS_U8 u8SF3_StrByRadius[6];
    MS_U8 u8SF4_KerStr;
    MS_U8 u8SF4_KerWei[16];
    MS_U8 u8SF4_StrByMot[16];
    MS_U16 u16Strength[2];
    MS_U8 u8StrengthByMot[16];
    MS_U8 u8StrengthByLuma[8];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_GNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EN) = 0;
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EN) = 1;
        }
        if (handle->IQAPI20.GNR.bEnable == E_SS_IQ_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                if (handle->IQAPI20.GNR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    u8HotPixCnt = 12 - IQ_MIN(handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8HotPixCnt, 12);
                    u8DarkPixCnt = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8DarkPixCnt;
                    memcpy(u8HotPix, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8HotPix, sizeof(u8HotPix));
                    memcpy(u8DarkPix, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8DarkPix, sizeof(u8DarkPix));
                    u8DbgMode = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8DbgMode;
                    memcpy(u16EdgeThByLuma, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16EdgeThByLuma, sizeof(u16EdgeThByLuma));
                    memcpy(u8LumaSft, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8LumaSft, sizeof(u8LumaSft));
                    memcpy(u8EdgeThByMot, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8EdgeThByMot, sizeof(u8EdgeThByMot));
                    memcpy(u8EdgeThByMot1, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8EdgeThByMot1, sizeof(u8EdgeThByMot1));
                    u8SF1_str = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF1_str, 1);
                    u8SF2_str = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF2_str, 1);
                    u8SF3_KerStr = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_KerStr;
                    memcpy(u8SF3_KerWei, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_KerWei, sizeof(u8SF3_KerWei));
                    for (j = 0; j < 8; j++)
                    {
                        u8SF3_StrByLuma[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByLuma[j], 1);
                    }
                    for (j = 0; j < 16; j++)
                    {
                        u8SF3_StrByMot[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByMot[j], 1);
                    }
                    for (j = 0; j < 24; j++)
                    {
                        u8SF3_StrByHue[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByHue[j], 1);
                    }
                    memcpy(u8SF3_StrByHue_SatTh, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByHue_SatTh, sizeof(u8SF3_StrByHue_SatTh));
                    memcpy(u8SF3_StrByRadius_Sft, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByRadius_Sft, sizeof(u8SF3_StrByRadius_Sft));
                    for (j = 0; j < 6; j++)
                    {
                        u8SF3_StrByRadius[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF3_StrByRadius[j], 1);
                    }
                    u8SF4_KerStr = handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF4_KerStr;
                    memcpy(u8SF4_KerWei, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF4_KerWei, sizeof(u8SF4_KerWei));
                    for (j = 0; j < 16; j++)
                    {
                        u8SF4_StrByMot[j] = IQ_MAX(6 - handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8SF4_StrByMot[j], 0);
                    }
                    memcpy(u16Strength, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u16Strength, sizeof(u16Strength));
                    memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByMot, sizeof(u8StrengthByMot));
                    memcpy(u8StrengthByLuma, handle->IQAPI20.GNR.stAuto.stParaAPI[i].u8StrengthByLuma, sizeof(u8StrengthByLuma));
                }
                else
                {
                    u8HotPixCnt = 12 - IQ_MIN(handle->IQAPI20.GNR.stManual.stParaAPI.u8HotPixCnt, 12);
                    u8DarkPixCnt = handle->IQAPI20.GNR.stManual.stParaAPI.u8DarkPixCnt;
                    memcpy(u8HotPix, handle->IQAPI20.GNR.stManual.stParaAPI.u8HotPix, sizeof(u8HotPix));
                    memcpy(u8DarkPix, handle->IQAPI20.GNR.stManual.stParaAPI.u8DarkPix, sizeof(u8DarkPix));
                    u8DbgMode = handle->IQAPI20.GNR.stManual.stParaAPI.u8DbgMode;
                    memcpy(u16EdgeThByLuma, handle->IQAPI20.GNR.stManual.stParaAPI.u16EdgeThByLuma, sizeof(u16EdgeThByLuma));
                    memcpy(u8LumaSft, handle->IQAPI20.GNR.stManual.stParaAPI.u8LumaSft, sizeof(u8LumaSft));
                    memcpy(u8EdgeThByMot, handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByMot, sizeof(u8EdgeThByMot));
                    memcpy(u8EdgeThByMot1, handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByMot1, sizeof(u8EdgeThByMot1));
                    u8SF1_str = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF1_str, 1);
                    u8SF2_str = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF2_str, 1);
                    u8SF3_KerStr = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_KerStr;
                    memcpy(u8SF3_KerWei, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_KerWei, sizeof(u8SF3_KerWei));
                    for (j = 0; j < 8; j++)
                    {
                        u8SF3_StrByLuma[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByLuma[j], 1);
                    }
                    for (j = 0; j < 16; j++)
                    {
                        u8SF3_StrByMot[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByMot[j], 1);
                    }
                    for (j = 0; j < 24; j++)
                    {
                        u8SF3_StrByHue[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByHue[j], 1);
                    }
                    memcpy(u8SF3_StrByHue_SatTh, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByHue_SatTh, sizeof(u8SF3_StrByHue_SatTh));
                    memcpy(u8SF3_StrByRadius_Sft, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByRadius_Sft, sizeof(u8SF3_StrByRadius_Sft));
                    memcpy(u8SF3_StrByRadius, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByRadius, sizeof(u8SF3_StrByRadius));
                    for (j = 0; j < 6; j++)
                    {
                        u8SF3_StrByRadius[j] = IQ_MAX(128 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByRadius[j], 1);
                    }
                    u8SF4_KerStr = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_KerStr;
                    memcpy(u8SF4_KerWei, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_KerWei, sizeof(u8SF4_KerWei));
                    for (j = 0; j < 16; j++)
                    {
                        u8SF4_StrByMot[j] = IQ_MAX(6 - handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_StrByMot[j], 0);
                    }
                    memcpy(u16Strength, handle->IQAPI20.GNR.stManual.stParaAPI.u16Strength, sizeof(u16Strength));
                    memcpy(u8StrengthByMot, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByMot, sizeof(u8StrengthByMot));
                    memcpy(u8StrengthByLuma, handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByLuma, sizeof(u8StrengthByLuma));
                }

                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_LCNT) = u8HotPixCnt;
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_DCNT) = u8DarkPixCnt;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_LTH), u8HotPix, sizeof(u8HotPix));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_DTH), u8DarkPix, sizeof(u8DarkPix));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGE_DBG_EN) = u8DbgMode;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT), u16EdgeThByLuma, sizeof(u16EdgeThByLuma));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_LUMA_DIST), u8LumaSft, sizeof(u8LumaSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT), u8EdgeThByMot, sizeof(u8EdgeThByMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT1), u8EdgeThByMot1, sizeof(u8EdgeThByMot1));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR) = u8SF1_str;
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR + 1) = u8SF2_str;
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOX) = u8SF3_KerStr;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOW), u8SF3_KerWei, sizeof(u8SF3_KerWei));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_LUMA_LUT), u8SF3_StrByLuma, sizeof(u8SF3_StrByLuma));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_MOT_LUT), u8SF3_StrByMot, sizeof(u8SF3_StrByMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_HUE_LUT), u8SF3_StrByHue, sizeof(u8SF3_StrByHue));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH) = u8SF3_StrByHue_SatTh[0];
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH + 1) = u8SF3_StrByHue_SatTh[1];
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DIST_SFT_X), u8SF3_StrByRadius_Sft, sizeof(u8SF3_StrByRadius_Sft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DIST_LUT_Y), u8SF3_StrByRadius, sizeof(u8SF3_StrByRadius));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1X) = u8SF4_KerStr;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1W), u8SF4_KerWei, sizeof(u8SF4_KerWei));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1_STR_BY_MOT_LUT), u8SF4_StrByMot, sizeof(u8SF4_StrByMot));
                IQCFG_U16(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR) = u16Strength[0];
                IQCFG_U16(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR + 2) = u16Strength[1];
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR_BY_MOT_LUT), u8StrengthByMot, sizeof(u8StrengthByMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR_BY_LUMA_LUT), u8StrengthByLuma, sizeof(u8StrengthByLuma));
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EN) = 1;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC_CLUSTER] == 1 || handle->IQAPI20.DPC_CLUSTER.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_DPC_CLUSTER, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = 1;
            if (handle->IQAPI20.DPC.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 1;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1 || handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_DPC, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DPC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = 0;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DPC_CLUSTER.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = 1;
            if (handle->IQAPI20.DPC_CLUSTER.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S32 tempHbyH, tempHbyS, tempHbyY;
    MS_S32 tempSbyH, tempSbyS, tempSbySY, tempSbyY;
    MS_S32 tempYbyH, tempYbyS, tempYbyY;
    MS_U8 u8GpStrength;
    MS_U16 u16GpTH;
    MS_U8 u8DebugEn;
    MS_BOOL bVibranceEn;
    MS_BOOL bHSVDbg;
    MS_U16 SbyS[9] = {0, 160, 272, 352, 400, 424, 360, 192, 0};
    MS_U16 MaxS[9] = {0, 350, 487, 511, 447, 430, 380, 208, 0};
    MS_U16 MinS[9] = {0, 24, 96, 192, 264, 296, 264, 176, 0};
    MS_U8 SbyH[36] = {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x82, 0x9A, 0xB4,
                      0xCE, 0xE8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0, 0xC0, 0xA0, 0x80};
    MS_U8 SbyL[9] = {0, 0, 0, 0x52, 0x7B, 0x80, 0x55, 0x2B, 0};
    MS_U8 SbyL_sft[8] = {6, 8, 9, 8, 5, 10, 10, 10};
    MS_U8 SbyL_sft_org[8] = {9, 9, 9, 9, 9, 9, 9, 9};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HSV] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HSV.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                for (j = 0; j < 36; j++)
                {
                    tempHbyH = handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16HueByHueLut[j];
                    tempHbyH = IQ_MINMAX(tempHbyH, -127, 127);
                    tempSbyH = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16SatByHueLut[j];
                    tempSbyH = IQ_MIN(tempSbyH, 255);
                    tempYbyH = handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16YByHueLut[j];
                    tempYbyH = IQ_MINMAX(tempYbyH, -511, 511);
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_HUE_TABLE_X, j) = tempHbyH;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_HUE_TABLE_X + j) = tempSbyH;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_HUE_TABLE_X, j) = tempYbyH;
                }
                for (j = 0; j < 9; j++)
                {
                    tempHbyS = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16HueBySatLut[j];
                    tempHbyS = IQ_MIN(tempHbyS, 255);
                    tempSbyS = handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16SatBySatLut[j];
                    tempSbyS = IQ_MINMAX(tempSbyS, -511, 511);
                    tempYbyS = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16YBySatLut[j];
                    tempYbyS = IQ_MIN(tempYbyS, 255);
                    tempSbySY = handle->IQAPI20.HSV.stAuto.stParaAPI[i].s16SatBySYLut[j];
                    tempSbySY = IQ_MINMAX(tempSbySY, -511, 511);
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_SAT_TABLE_X + j) = tempHbyS;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_SAT_TABLE_X, j) = tempSbyS;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_SAT_TABLE_X + j) = tempYbyS;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_SY_TABLE_X, j) = tempSbySY;
                }
                for (j = 0; j < 9; j++)
                {
                    tempHbyY = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16HueByYLut[j];
                    tempHbyY = IQ_MIN(tempHbyY, 255);
                    tempSbyY = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16SatByYLut[j];
                    tempSbyY = IQ_MIN(tempSbyY, 255);
                    tempYbyY = handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16YByYLut[j];
                    tempYbyY = IQ_MIN(tempYbyY, 255);
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_LIG_TABLE_X + j) = tempHbyY;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_LIG_TABLE_X + j) = tempSbyY;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_LIG_TABLE_X + j) = tempYbyY;
                }
                u8GpStrength = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[i].u8GrayProtectStrength, 63);
                u16GpTH = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[i].u16GrayProtectTh, 1023);
                u8DebugEn = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[i].u8DebugMode, 4);
                bVibranceEn = handle->IQAPI20.HSV.stAuto.stParaAPI[i].bVibranceEn;
            }
            else
            {
                for (j = 0; j < 36; j++)
                {
                    tempHbyH = handle->IQAPI20.HSV.stManual.stParaAPI.s16HueByHueLut[j];
                    tempHbyH = IQ_MINMAX(tempHbyH, -127, 127);
                    tempSbyH = handle->IQAPI20.HSV.stManual.stParaAPI.u16SatByHueLut[j];
                    tempSbyH = IQ_MIN(tempSbyH, 255);
                    tempYbyH = handle->IQAPI20.HSV.stManual.stParaAPI.s16YByHueLut[j];
                    tempYbyH = IQ_MINMAX(tempYbyH, -511, 511);
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_HUE_TABLE_X, j) = tempHbyH;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_HUE_TABLE_X + j) = tempSbyH;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_HUE_TABLE_X, j) = tempYbyH;
                }
                for (j = 0; j < 9; j++)
                {
                    tempHbyS = handle->IQAPI20.HSV.stManual.stParaAPI.u16HueBySatLut[j];
                    tempHbyS = IQ_MIN(tempHbyS, 255);
                    tempSbyS = handle->IQAPI20.HSV.stManual.stParaAPI.s16SatBySatLut[j];
                    tempSbyS = IQ_MINMAX(tempSbyS, -511, 511);
                    tempYbyS = handle->IQAPI20.HSV.stManual.stParaAPI.u16YBySatLut[j];
                    tempYbyS = IQ_MIN(tempYbyS, 255);
                    tempSbySY = handle->IQAPI20.HSV.stManual.stParaAPI.s16SatBySYLut[j];
                    tempSbySY = IQ_MINMAX(tempSbySY, -511, 511);
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_SAT_TABLE_X + j) = tempHbyS;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_SAT_TABLE_X, j) = tempSbyS;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_SAT_TABLE_X + j) = tempYbyS;
                    IQCFG_U16A(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_SY_TABLE_X, j) = tempSbySY;
                }
                for (j = 0; j < 9; j++)
                {
                    tempHbyY = handle->IQAPI20.HSV.stManual.stParaAPI.u16HueByYLut[j];
                    tempHbyY = IQ_MIN(tempHbyY, 255);
                    tempSbyY = handle->IQAPI20.HSV.stManual.stParaAPI.u16SatByYLut[j];
                    tempSbyY = IQ_MIN(tempSbyY, 255);
                    tempYbyY = handle->IQAPI20.HSV.stManual.stParaAPI.u16YByYLut[j];
                    tempYbyY = IQ_MIN(tempYbyY, 255);
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_HUE_BY_LIG_TABLE_X + j) = tempHbyY;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_LIG_TABLE_X + j) = tempSbyY;
                    IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_BY_LIG_TABLE_X + j) = tempYbyY;
                }
                u8GpStrength = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u8GrayProtectStrength, 63);
                u16GpTH = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u16GrayProtectTh, 1023);
                u8DebugEn = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u8DebugMode, 4);
                bVibranceEn = handle->IQAPI20.HSV.stManual.stParaAPI.bVibranceEn;
            }

            if (bVibranceEn == 1)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_SAT_TABLE_X), SbyS, sizeof(SbyS));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_LIG_TABLE_X), SbyL, sizeof(SbyL));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_MAXSAT_BY_SAT_TABLE_X), MaxS, sizeof(MaxS));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_MINSAT_BY_SAT_TABLE_X), MinS, sizeof(MinS));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_HUE_TABLE_X), SbyH, sizeof(SbyH));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_LIG_SFT_X), SbyL_sft, sizeof(SbyL_sft));
                IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_INCREASE_MODE) = 0;
                IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_DECREASE_MODE) = 0;
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_INCREASE_MODE) = 1;
                IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_DECREASE_MODE) = 1;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_HSV[i], IQ_HSV_SAT_BY_LIG_SFT_X), SbyL_sft_org, sizeof(SbyL_sft_org));
            }
            IQCFG_U16(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_GP_TH) = u16GpTH;
            IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_LIG_GP_SLOPE) = 63 - u8GpStrength;
            IQCFG_U16(handle->iq_api20.IQ_HSV[i], IQ_HSV_DEBUG_MODE) = u8DebugEn;
            IQCFG_U8(handle->iq_api20.IQ_HSV[i], IQ_HSV_EN) = 1;
        }

        bHSVDbg = (IQCFG_U8(handle->iq_api20.IQ_HSV[isoind], IQ_HSV_DEBUG_MODE) != 0) ? 1 : 0;
        if (bHSVDbg != handle->bIsHSVDbg)
        {
            handle->bIsRetrigger = 1;
            handle->bIsHSVDbg = ~handle->bIsHSVDbg;
        }
    }

    return 0;
}

inline MS_S32 LutGen_WDR_BG_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    if (FltCoef == 0)
    {
        MS_U8 bg_ws[12] = {6, 6, 6, 5, 8, 6, 7, 7, 7, 7, 9, 11};
        MS_U16 bg_wv[13] = {4095, 4016, 3787, 3433, 3221, 1359, 993, 471, 191, 66, 19, 0, 0};

        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 1)
    {
        MS_U8 bg_ws[12] = {7, 6, 6, 8, 7, 7, 7, 8, 7, 8, 9, 11};
        MS_U16 bg_wv[13] = {4095, 3927, 3727, 3463, 2093, 1435, 904, 524, 137, 61, 9, 0, 0};

        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 2)
    {
        MS_U8 bg_ws[12] = {7, 6, 6, 8, 8, 7, 7, 7, 8, 8, 9, 11};
        MS_U16 bg_wv[13] = {4095, 4000, 3890, 3700, 2800, 1900, 1500, 1150, 845, 480, 230, 8, 1};

        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 3)
    {
        MS_U8 bg_ws[12] = {7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 9, 11};
        MS_U16 bg_wv[13] = {4095, 4025, 3870, 3600, 2900, 2180, 1500, 960, 570, 320, 140, 10, 1};

        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else
    {
        MS_U8 bg_ws[12] = {8, 7, 8, 9, 8, 8, 8, 8, 8, 9, 9, 10};
        MS_U16 bg_wv[13] = {4095, 3969, 3817, 3369, 2175, 1591, 1093, 706, 428, 244, 65, 13, 1};

        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }

    return 0;
}

MS_S32 LutGen_WDR_BG2_TRANS(MS_U8 *LutSft, MS_U16 *LutV)
{
    MS_U8 i;
    MS_U32 x = 0;

    for (i = 0; i < 13; i++)
    {
        LutV[i] = (x * (4096 - LutV[i])) >> 12;
        if (i < 12)
        {
            x += 1 << LutSft[i];
        }
    }

    if (LutV[12] > 0xFFF)
    {
        LutV[12] = LutV[12] - LutV[11];
    }

    return 0;
}

inline MS_S32 LutGen_WDR_BG2_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    if (FltCoef == 0)
    {
        MS_U8 bg_ws[12] = {6, 6, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10};
        MS_U16 bg_wv[13] = {4095, 4085, 4009, 3811, 2936, 1643, 588, 118, 11, 0, 0, 0, 0};

        LutGen_WDR_BG2_TRANS(bg_ws, bg_wv);
        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 1)
    {
        MS_U8 bg_ws[12] = {7, 7, 6, 7, 7, 7, 7, 7, 7, 8, 11, 10};
        MS_U16 bg_wv[13] = {4095, 4059, 3816, 3568, 2804, 1831, 942, 362, 98, 18, 0, 0, 0};

        LutGen_WDR_BG2_TRANS(bg_ws, bg_wv);
        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 2)
    {
        MS_U8 bg_ws[12] = {7, 7, 7, 7, 7, 8, 7, 7, 7, 8, 11, 9};
        MS_U16 bg_wv[13] = {4095, 4077, 3951, 3629, 3075, 2341, 882, 414, 156, 46, 1, 0, 0};

        LutGen_WDR_BG2_TRANS(bg_ws, bg_wv);
        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else if (FltCoef == 3)
    {
        MS_U8 bg_ws[12] = {7, 7, 7, 7, 7, 8, 8, 7, 7, 8, 11, 9};
        MS_U16 bg_wv[13] = {4095, 4085, 4012, 3821, 3474, 2969, 1695, 628, 312, 133, 14, 0, 0};

        LutGen_WDR_BG2_TRANS(bg_ws, bg_wv);
        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }
    else
    {
        MS_U8 bg_ws[12] = {7, 7, 7, 7, 7, 9, 7, 7, 7, 8, 11, 8};
        MS_U16 bg_wv[13] = {4095, 4089, 4043, 3921, 3694, 3348, 1264, 817, 479, 252, 49, 0, 0};

        LutGen_WDR_BG2_TRANS(bg_ws, bg_wv);
        memcpy(LutSft, bg_ws, sizeof(bg_ws));
        memcpy(LutV, bg_wv, sizeof(bg_wv));
    }

    return 0;
}

MS_S32 LutGen_WDR_LTM_ETC(MS_U16 EnhRange, MS_U16 EnhStr, MS_U8 *LutSft, MS_U16 *LutV)
{
    MS_U16 Pow2[12] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048};
    MS_U8 i;
    MS_U8 MaxSft = 11;

    LutV[0] = 0;
    EnhRange = 2048 - EnhRange;
    for (i = 0; i < 12; i++)
    {
        if (EnhRange == 0)
        {
            LutSft[i] = 11;
            LutV[i + 1] = EnhStr;
        }
        else
        {
            while (Pow2[MaxSft] > EnhRange)
            {
                MaxSft--;
            }
            LutSft[i] = MaxSft;
            LutV[i + 1] = LutV[i] + Pow2[MaxSft] * (EnhStr - LutV[i]) / EnhRange;
            EnhRange = EnhRange - Pow2[MaxSft];
        }
    }

    return 0;
}

MS_S32 LutGen_WDR_LTM_BY(MS_U8 BrtDecayLvl, MS_U8 DrkDecayLvl, MS_U16 *LutVP, MS_U16 *LutVN, MS_U8 *LutSft)
{
    MS_U16 Pow2[12] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048};
    MS_U8 default_s[12] = {6, 6, 7, 8, 9, 10, 10, 9, 8, 7, 6, 6};
    MS_U16 default_v[13] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
    MS_U8 temp_s[12] = {6, 6, 7, 8, 9, 10, 10, 9, 8, 7, 6, 6};
    MS_U16 temp_v[13] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
    MS_U8 TestNum;
    MS_U8 TransWidth;
    MS_U8 i;

    memcpy(LutSft, default_s, 6);
    memcpy(LutVN, default_v, sizeof(default_v));
    memcpy(LutVP, default_v, sizeof(default_v));

    if (DrkDecayLvl != 0)
    {
        TransWidth = DrkDecayLvl << 6;
        TestNum = 6;
        LutVN[0] = 0;
        for (i = 0; i < 6; i++)
        {
            if (TransWidth == 0)
            {
                if (TestNum == 0)
                {
                    break;
                }
                TestNum--;
                LutSft[i] = default_s[TestNum];
                LutVN[i + 1] = 255;
            }
            else
            {
                while (1)
                {
                    TestNum--;
                    if (Pow2[default_s[TestNum]] <= TransWidth)
                    {
                        break;
                    }
                    LutSft[i + TestNum] = default_s[TestNum];
                    LutVN[i + TestNum + 1] = 255;
                }
                LutSft[i] = default_s[TestNum];
                LutVN[i + 1] = LutVN[i] + Pow2[default_s[TestNum]] * (255 - LutVN[i]) / TransWidth;
                TransWidth = TransWidth - Pow2[default_s[TestNum]];
            }
        }
    }

    if (BrtDecayLvl != 0)
    {
        TransWidth = BrtDecayLvl << 6;
        TestNum = 6;
        temp_v[0] = 0;
        for (i = 0; i < 6; i++)
        {
            if (TransWidth == 0)
            {
                if (TestNum == 0)
                {
                    break;
                }
                TestNum--;
                temp_s[i] = default_s[TestNum];
                temp_v[i + 1] = 255;
            }
            else
            {
                while (1)
                {
                    TestNum--;
                    if (Pow2[default_s[TestNum]] <= TransWidth)
                    {
                        break;
                    }
                    temp_s[i + TestNum] = default_s[TestNum];
                    temp_v[i + TestNum + 1] = 255;
                }
                temp_s[i] = default_s[TestNum];
                temp_v[i + 1] = temp_v[i] + Pow2[default_s[TestNum]] * (255 - temp_v[i]) / TransWidth;
                TransWidth = TransWidth - Pow2[default_s[TestNum]];
            }
        }
        for (i = 0; i < 13; i++)
        {
            if (i < 6)
            {
                LutSft[11 - i] = temp_s[i];
            }
            LutVP[12 - i] = temp_v[i];
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8GlobalDarkToneEnhance;
    INTP_LUT_IQ WDRStrengthMapping = {3, {0, 128, 255}, {0, 40, 255}};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 0;
        }
        return 0;
    }

    if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                if (handle->IqInput->nMode == IQ_MODE_HDR || (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1))
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                }
                else
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8Strength);
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8BrightLimit) * 16 + 16, 0xFFF);
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DarkLimit) * 16 + 16, 0xFFF);
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8WDRStrByY[j] << 4;
                }
                if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
                {
                    u8GlobalDarkToneEnhance = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance;
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[u8GlobalDarkToneEnhance], IQ_WDRLOC_LINEAR_C), 66);
                }
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatSrcSel;
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CB, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatCbLut[j];
                    if (handle->IQAPI20.WDR.stAuto.stParaAPI[i].bDeSatCrEn == E_SS_IQ_TRUE)
                    {
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CR, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatCrLut[j];
                    }
                    else
                    {
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CR, j) = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8DeSatCbLut[j];
                    }
                }
            }
            else
            {
                if (handle->IqInput->nMode == IQ_MODE_HDR || (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1))
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = 0xFF;
                }
                else
                {
                    IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = Interp_LUT_IQ(WDRStrengthMapping, handle->IQAPI20.WDR.stManual.stParaAPI.u8Strength);
                }
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8BrightLimit) * 16 + 16, 0xFFF);
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((255 - handle->IQAPI20.WDR.stManual.stParaAPI.u8DarkLimit) * 16 + 16, 0xFFF);
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8WDRStrByY[j] << 4;
                }
                if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
                {
                    u8GlobalDarkToneEnhance = handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance;
                    memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[u8GlobalDarkToneEnhance], IQ_WDRLOC_LINEAR_C), 66);
                }
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC) = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatSrcSel;
                for (j = 0; j < 33; j++)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CB, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatCbLut[j];
                    if (handle->IQAPI20.WDR.stManual.stParaAPI.bDeSatCrEn == E_SS_IQ_TRUE)
                    {
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CR, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatCrLut[j];
                    }
                    else
                    {
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CR, j) = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatCbLut[j];
                    }
                }
            }
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
        if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_LTM, isoind);
        }
        if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_NR, isoind);
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_CURVE_FULL, isoind);
        }
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = 8;
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_LTM(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 FltCoef;
    MS_U8 *u8LutSft;
    MS_U16 *u16LutV;
    INTP_LUT_IQ WDRSlopeMapping = {3, {0, 128, 255}, {0, 40, 255}};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        return 0;
    }

    if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDR_LTM.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8LocalStr);
                if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[9] == -1)
                {
                    for (j = 0; j < 4; j++)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L + j) = Interp(0, 255, 0, handle->IQAPI20.u8LevelDefStr[i][j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8LevelStr);
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C1 + j) = Interp(0, 255, 0, handle->IQAPI20.u8CoaseTMDefStr[i][j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8CoarseToneMapStr);
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C2, j) = Interp(0, 255, 0, handle->IQAPI20.u16FineTMDefStr[i][j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8FineToneMapStr);
                    }
                }
                else
                {
                    MS_U8 sync_l[4] = {230, 154, 63, 30};
                    MS_U8 sync_c1[4] = {135, 90, 0, 0};
                    MS_U16 sync_c2[4] = {900, 600, 0, 0};

                    for (j = 0; j < 4; j++)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L + j) = Interp(0, 255, 0, sync_l[j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8LevelStr);
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C1 + j) = Interp(0, 255, 0, sync_c1[j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8CoarseToneMapStr);
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C2, j) = Interp(0, 255, 0, sync_c2[j], handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8FineToneMapStr);
                    }
                }
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_BOXNUM) = handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8CoarseBoxNum;
                FltCoef = handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8CoarseFltCoef;
                u8LutSft = IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_WS);
                u16LutV = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_WV);
                LutGen_WDR_BG_WEIGHT(FltCoef, u8LutSft, u16LutV);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_BOXNUM) = handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8FineBoxNum;
                FltCoef = handle->IQAPI20.WDR_LTM.stAuto.stParaAPI[i].u8FineFltCoef;
                u8LutSft = IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_WS);
                u16LutV = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_WV);
                LutGen_WDR_BG2_WEIGHT(FltCoef, u8LutSft, u16LutV);
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = Interp_LUT_IQ(WDRSlopeMapping, handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LocalStr);
                if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[9] == -1)
                {
                    for (j = 0; j < 4; j++)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L + j) = Interp(0, 255, 0, handle->IQAPI20.u8LevelDefStr[16][j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LevelStr);
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C1 + j) = Interp(0, 255, 0, handle->IQAPI20.u8CoaseTMDefStr[16][j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr);
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C2, j) = Interp(0, 255, 0, handle->IQAPI20.u16FineTMDefStr[16][j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineToneMapStr);
                    }
                }
                else
                {
                    MS_U8 sync_l[4] = {230, 154, 63, 30};
                    MS_U8 sync_c1[4] = {135, 90, 0, 0};
                    MS_U16 sync_c2[4] = {900, 600, 0, 0};

                    for (j = 0; j < 4; j++)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L + j) = Interp(0, 255, 0, sync_l[j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LevelStr);
                        IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C1 + j) = Interp(0, 255, 0, sync_c1[j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr);
                        IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C2, j) = Interp(0, 255, 0, sync_c2[j], handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineToneMapStr);
                    }
                }
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_BOXNUM) = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseBoxNum;
                FltCoef = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseFltCoef;
                u8LutSft = IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_WS);
                u16LutV = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_WV);
                LutGen_WDR_BG_WEIGHT(FltCoef, u8LutSft, u16LutV);
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_BOXNUM) = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineBoxNum;
                FltCoef = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineFltCoef;
                u8LutSft = IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_WS);
                u16LutV = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG2_WV);
                LutGen_WDR_BG2_WEIGHT(FltCoef, u8LutSft, u16LutV);
            }
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
        if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_LOC, isoind);
        }
        if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_NR, isoind);
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_CURVE_FULL, isoind);
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_NR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        return 0;
    }

    if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDR_NR.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_EN) = 1;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR) = handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8Strength;
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SW_K1) = handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrThdScl;
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SW_K2) = handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrGainScl;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_BYPASS) = handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].bVNDByPass;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_S), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_S), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_S), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VTH), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrRThd, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrRThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VTH), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrGThd, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrGThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VTH), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrBThd, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrBThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VGN), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrRGain, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrRGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VGN), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrGGain, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrGGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VGN), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrBGain, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16NrBGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR_MOT), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrStrMot, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrStrMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_NOS_MOT), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrNosMot, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8NrNosMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_S), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8VNDSft, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u8VNDSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_VTH), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16VNDThd, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16VNDThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_VGN), handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16VNDGain, sizeof(handle->IQAPI20.WDR_NR.stAuto.stParaAPI[i].u16VNDGain));
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_EN) = 1;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR) = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8Strength;
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SW_K1) = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrThdScl;
                IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SW_K2) = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrGainScl;
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_BYPASS) = handle->IQAPI20.WDR_NR.stManual.stParaAPI.bVNDByPass;
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_S), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_S), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_S), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VTH), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrRThd, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrRThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VTH), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrGThd, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrGThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VTH), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrBThd, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrBThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VGN), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrRGain, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrRGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VGN), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrGGain, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrGGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VGN), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrBGain, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NrBGain));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR_MOT), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrStrMot, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrStrMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NR_NOS_MOT), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrNosMot, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrNosMot));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_S), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8VNDSft, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8VNDSft));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_VTH), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDThd, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDThd));
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_VND_VGN), handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDGain, sizeof(handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDGain));
            }
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
        if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_LOC, isoind);
        }
        if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_LTM, isoind);
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_CURVE_FULL, isoind);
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
    MS_U8 u8GlobalDarkToneEnhance;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        return 0;
    }

    if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[0] == E_SS_IQ_OP_TYP_AUTO)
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
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S), 31);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S_HDR), 31);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V), 64);
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V_HDR), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V_HDR), 64);
        }
    }

    if (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[1] == E_SS_IQ_OP_TYP_AUTO)
            {
                memcpy(u16Curve1, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve1, sizeof(u16Curve1));
            }
            else
            {
                memcpy(u16Curve1, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve1, sizeof(u16Curve1));
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), u16Curve1, sizeof(u16Curve1));
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_NONLINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_NONLINEAR_C), 66);
        }
    }

    if (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDRCurveFull.enOpType[2] == E_SS_IQ_OP_TYP_AUTO)
            {
                memcpy(u16Curve2, handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i].u16Curve2, sizeof(u16Curve2));
            }
            else
            {
                memcpy(u16Curve2, handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve2, sizeof(u16Curve2));
            }
            for (j = 0; j < 33; j++)
            {
                if (j == 32)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, j) = 0xFFFF;
                }
                else
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, j) = u16Curve2[j] << 4;
                }
            }
        }
    }
    else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                u8GlobalDarkToneEnhance = handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance;
            }
            else
            {
                u8GlobalDarkToneEnhance = handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance;
            }
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[u8GlobalDarkToneEnhance], IQ_WDRLOC_LINEAR_C), 66);
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_LINEAR_C), 66);
        }
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = 8;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_GMA] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_GAMA_C2A_ISP[i], IQ_GAMA_C2A_ISP_EN) = 0;
        }
        return 0;
    }

    if (handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE)
    {
        GMBlendRatio = handle->IqInput->nGMBlendRatio - 1;
        if (GMBlendRatio > 1024)
        {
            GMBlendRatio = 512;
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.GMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                for (j = 0; j < 256; j++)
                {
                    TempR = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutR[j];
                    TempG = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutG[j];
                    TempB = handle->IQAPI20.GMA.stAuto.stParaAPI[i].u16LutB[j];
                    if (handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE)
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
                    if (handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE)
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

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[8] == -1)
    {
        if (handle->IQAPI20.BRI.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.LIG.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.CST.bEnable != E_SS_IQ_FALSE)
        {
            if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.BRI.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            if (handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.LIG.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE)
            {
                if (handle->IQAPI20.CST.enOpType == E_SS_IQ_OP_TYP_AUTO)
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
            if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_BRI] == 0)
            {
                Lev_bri = handle->iq_api20.IQ_LEV_BRI[i];
            }
            if (handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_LIG] == 0)
            {
                Lev_lig = handle->iq_api20.IQ_LEV_LIG[i];
            }
            if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.BYPASS.BypassCHK[E_API20_CST] == 0)
            {
                Lev_cst = handle->iq_api20.IQ_LEV_CST[i];
            }
            if (handle->IQAPI20.BRI.bEnable == E_SS_IQ_TRUE || handle->IQAPI20.LIG.bEnable == E_SS_IQ_TRUE || handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE)
            {
                LutGen_GAMA_EFFECT(handle, dstG, srcG, tmpG, Lev_bri, Lev_lig, Lev_cst, 0);
            }
            memcpy(srcG, dstG, 512);
            memcpy(tmpG, dstG, 512);
        }
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = 8;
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
    MS_U8 u8StrengthByContrast[8];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC_EX] == 1 || handle->IQAPI20.PFC_EX.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_PFC_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.PFC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.PFC.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                u8Strength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8Strength;
                u8UStrength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8UStrength;
                u8VStrength = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8VStrength;
                memcpy(u8StrengthByY, handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                u8FlatProtect = handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8FlatProtect;
                memcpy(u8SatByY, handle->IQAPI20.PFC.stAuto.stParaAPI[i].u8SatByY, sizeof(u8SatByY));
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
                memcpy(u8StrengthByContrast, handle->IQAPI20.PFC.stManual.stParaAPI.u8StrengthByContrast, sizeof(u8StrengthByContrast));
            }

            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_GBL_STR) = u8Strength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_U_STR) = u8UStrength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_V_STR) = u8VStrength;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_DY_SIGMA_Y_W), u8StrengthByY, sizeof(u8StrengthByY));
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_CLIP_OFFSET) = u8FlatProtect;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 1 || handle->IQAPI20.PFC.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_PFC, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.PFC_EX.bEnable == E_SS_IQ_TRUE)
    {
        MS_U8 u8SatSft_M0A0[7] = {3, 3, 4, 5, 5, 6, 7};
        MS_U8 u8SatSft_M0A1[7] = {4, 4, 5, 6, 6, 7, 8};
        MS_U8 u8SatSft_M1A0[7] = {2, 2, 3, 4, 4, 5, 7};
        MS_U8 u8SatSft_M1A1[7] = {3, 3, 4, 5, 5, 6, 8};

        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_DBG_EN) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_SKIP_X) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_SAT_AMP_EN) = handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn;
            if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 0 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == E_SS_IQ_FALSE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A0, sizeof(u8SatSft_M0A0));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 0 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == E_SS_IQ_TRUE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M0A1, sizeof(u8SatSft_M0A1));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 1 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == E_SS_IQ_FALSE)
            {
                memcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_CNT_SIGMA_X), u8SatSft_M1A0, sizeof(u8SatSft_M1A0));
            }
            else if (handle->IQAPI20.PFC_EX.stManual.stParaAPI.u8SatMaskSel == 1 && handle->IQAPI20.PFC_EX.stManual.stParaAPI.bSatAmpEn == E_SS_IQ_TRUE)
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
    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (isoind != 0xFF)
    {
        hal_IQ_API20_SET_ALL(handle, E_API20_YUVGMA, 0xFF);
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_RGBIR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_RGBIR[i], IQ_RGBIR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.RGBIR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.RGBIR.enOpType == E_SS_IQ_OP_TYP_AUTO)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_R2Y] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_R2Y[0], IQ_R2Y_EN) = 0;
    }
    else if (handle->IQAPI20.R2Y.bEnable == E_SS_IQ_TRUE)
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
    MS_S32 Limit2Full[3][3] = {{256, 0, 0}, {0, 290, 0}, {0, 0, 290}};
    MS_S32 Matrix[9] = {0};
    MS_S32 Matrix_2[9] = {0};

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_TRUE)
    {
        return 0;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_COLORTRANS] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
        return 0;
    }

    if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_FALSE)
    {
        if (handle->IQAPI20.COLORTRANS.bEnable == E_SS_IQ_TRUE)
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
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    for (k = 0; k < 3; k++)
                    {
                        Matrix_2[i * 3 + j] += roundRSl((MS_S64)(Limit2Full[k][j] * Matrix[i * 3 + j]), 8);
                    }
                }
            }
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0xC0;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x4A;
            }
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_Y_OFFSET) = Y_OFST;
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_U_OFFSET) = U_OFST;
            IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_V_OFFSET) = V_OFST;
            for (i = 0; i < 9; i++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = interto_twos_complement(IQ_MAX(IQ_MIN(Matrix_2[i], 511), -512));
            }
            IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
        }
        else
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x40;
            }
            IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_COLORTRANS_EX(iq_handle_t *handle, MS_U8 isoind)
{
    int i;
    MS_U8 type;
    MS_U16 ct_matrix[6][10] = {
        {256, 0, 0, 0, 256, 0, 0, 0, 256, 0},
        {256, 0, 0, 0, 290, 0, 0, 0, 290, 0},
        {220, 994, 970, 0, 261, 29, 0, 19, 262, 64},
        {256, 990, 962, 0, 295, 33, 0, 22, 297, 0},
        {220, 991, 994, 0, 258, 16, 0, 22, 263, 64},
        {256, 987, 990, 0, 293, 18, 0, 25, 299, 0},
    };

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_TRUE)
    {
        type = handle->IQAPI20.COLORTRANS_EX.stManual.stParaAPI.u8Type;
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
        if (type >= 1 && type <= 5)
        {
            for (i = 0; i < 10; i++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = ct_matrix[type][i];
            }
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0xC0;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x4A;
            }
        }
        else
        {
            for (i = 0; i < 10; i++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = ct_matrix[0][i];
            }
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x40;
            }
        }
    }
    else if (handle->IQAPI20.COLORTRANS.bEnable == E_SS_IQ_FALSE)
    {
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
        for (i = 0; i < 10; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = ct_matrix[0][i];
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x40;
        }
    }

    return 0;
}

inline MS_S32 IQ_API20_SET_ROI(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U16 u16YwtTh1;
    MS_U16 u16YwtTh2;
    MS_U16 u16NoiseLevel[16];
    MS_U8 u8YSrcStr[2];
    MS_U8 u8NrStr;
    MS_U8 u8NrPreStr;
    MS_U16 u16NrYTh1;
    MS_U16 u16NrYTh2;
    MS_U8 u8NrYGain[7];
    MS_U8 u8NrYSft[6];
    MS_U8 u8NrKernelStr;
    MS_U8 u8NrKernelStrWei[32];
    MS_U8 u8MotAdjSft1[6];
    MS_U8 u8MoLuBlendSft[6];
    MS_U16 u16MotAdj1[7];
    MS_U16 u16MotAdj2[7];
    MS_U16 u16MotAdj3[7];
    MS_U16 u16MoLuBlendY[7];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR_EX] == 1 || handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_HDR_EX, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.HDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                u16YwtTh1 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16YwtTh1;
                u16YwtTh2 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16YwtTh2;
                memcpy(u16NoiseLevel, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16NoiseLevel, sizeof(u16NoiseLevel));
                memcpy(u8YSrcStr, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8YSrcStr, sizeof(u8YSrcStr));
                u8NrStr = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrStr;
                u8NrPreStr = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrPreStr;
                u16NrYTh1 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16NrYTh1;
                u16NrYTh2 = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16NrYTh2;
                memcpy(u8NrYGain, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrYGain, sizeof(u8NrYGain));
                memcpy(u8NrYSft, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrYSft, sizeof(u8NrYSft));
                u8NrKernelStr = handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrKernelStr;
                memcpy(u8NrKernelStrWei, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8NrKernelStrWei, sizeof(u8NrKernelStrWei));
                memcpy(u8MotAdjSft1, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8MotAdjSft1, sizeof(u8MotAdjSft1));
                memcpy(u8MoLuBlendSft, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u8MoLuBlendSft, sizeof(u8MoLuBlendSft));
                memcpy(u16MotAdj1, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MotAdj1, sizeof(u16MotAdj1));
                memcpy(u16MotAdj2, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MotAdj2, sizeof(u16MotAdj2));
                memcpy(u16MotAdj3, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MotAdj3, sizeof(u16MotAdj3));
                memcpy(u16MoLuBlendY, handle->IQAPI20.HDR.stAuto.stParaAPI[i].u16MoLuBlendY, sizeof(u16MoLuBlendY));
            }
            else
            {
                u16YwtTh1 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh1;
                u16YwtTh2 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh2;
                memcpy(u16NoiseLevel, handle->IQAPI20.HDR.stManual.stParaAPI.u16NoiseLevel, sizeof(u16NoiseLevel));
                memcpy(u8YSrcStr, handle->IQAPI20.HDR.stManual.stParaAPI.u8YSrcStr, sizeof(u8YSrcStr));
                u8NrStr = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrStr;
                u8NrPreStr = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrPreStr;
                u16NrYTh1 = handle->IQAPI20.HDR.stManual.stParaAPI.u16NrYTh1;
                u16NrYTh2 = handle->IQAPI20.HDR.stManual.stParaAPI.u16NrYTh2;
                memcpy(u8NrYGain, handle->IQAPI20.HDR.stManual.stParaAPI.u8NrYGain, sizeof(u8NrYGain));
                memcpy(u8NrYSft, handle->IQAPI20.HDR.stManual.stParaAPI.u8NrYSft, sizeof(u8NrYSft));
                u8NrKernelStr = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrKernelStr;
                memcpy(u8NrKernelStrWei, handle->IQAPI20.HDR.stManual.stParaAPI.u8NrKernelStrWei, sizeof(u8NrKernelStrWei));
                memcpy(u8MotAdjSft1, handle->IQAPI20.HDR.stManual.stParaAPI.u8MotAdjSft1, sizeof(u8MotAdjSft1));
                memcpy(u8MoLuBlendSft, handle->IQAPI20.HDR.stManual.stParaAPI.u8MoLuBlendSft, sizeof(u8MoLuBlendSft));
                memcpy(u16MotAdj1, handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj1, sizeof(u16MotAdj1));
                memcpy(u16MotAdj2, handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj2, sizeof(u16MotAdj2));
                memcpy(u16MotAdj3, handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj3, sizeof(u16MotAdj3));
                memcpy(u16MoLuBlendY, handle->IQAPI20.HDR.stManual.stParaAPI.u16MoLuBlendY, sizeof(u16MoLuBlendY));
            }

            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_TH1) = u16YwtTh1;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_TH2) = u16YwtTh2;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_NOISE_LEVEL), u16NoiseLevel, sizeof(u16NoiseLevel));
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_L_BLEND_V) = u8YSrcStr[0];
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_S_BLEND_V) = u8YSrcStr[1];
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_FILTER_STR) = u8NrStr;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_PREFLT_STR) = u8NrPreStr;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_NR_TH1) = u16NrYTh1;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_YWT_NR_TH2) = u16NrYTh2;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_LUMA_GAIN_Y), u8NrYGain, sizeof(u8NrYGain));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_LUMA_DIST_X), u8NrYSft, sizeof(u8NrYSft));
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_WEI_X) = u8NrKernelStr;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_WEI_Y), u8NrKernelStrWei, sizeof(u8NrKernelStrWei));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONL_ADJ_X), u8MotAdjSft1, sizeof(u8MotAdjSft1));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_BLEND_RATIO_X), u8MoLuBlendSft, sizeof(u8MoLuBlendSft));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONL_ADJ_Y), u16MotAdj1, sizeof(u16MotAdj1));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_Y), u16MotAdj2, sizeof(u16MotAdj2));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONN_ADJ_Y), u16MotAdj3, sizeof(u16MotAdj3));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_BLEND_RATIO_Y), u16MoLuBlendY, sizeof(u16MoLuBlendY));
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 1;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1 || handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE)
    {
        if (isoind != 0xFF)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_HDR, 0xFF);
        }
    }
    else
    {
        memcpy(handle->iq_api20.IQ_HDR, handle->iq.IQ_HDR, sizeof(handle->iq_api20.IQ_HDR));
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_HDR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_DBG_MODE) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_DYN_RATIO_EN) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDynRatioEn;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_BNR_EN) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.bNrEn;
            IQCFG_U16(handle->iq_api20.IQ_HDR[i], IQ_HDR_SENSOR_EXP_RATIO) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u16SensorExpRatio;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_C_REF_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_Y_SRC_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8YSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_NOISE_LEVEL_LUMA_SEL) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel;
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTION_MAXVAL_MODE) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotMaxVal;
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_X), handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotAdjSft2, sizeof(handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotAdjSft2));
            memcpy(IQCFG_PTR(handle->iq_api20.IQ_HDR[i], IQ_HDR_MOTIONN_ADJ_X), handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotAdjSft2, sizeof(handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotAdjSft2));
            IQCFG_U8(handle->iq_api20.IQ_HDR[i], IQ_HDR_EN) = 1;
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_LSC] == 1)
    {
        for (i = 0; i < 3; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_LSC[i], IQ_LSC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.LSC.bEnable == E_SS_IQ_TRUE)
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

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_ALSC] == 1 || handle->IQAPI20.ALSC.bEnable == E_SS_IQ_FALSE)
    {
        for (i = 0; i < 3; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.ALSC.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.ALSC.u8GridX == 0 || handle->IQAPI20.ALSC.u8GridX > 27 || handle->IQAPI20.ALSC.u8GridY == 0 || handle->IQAPI20.ALSC.u8GridY > 17)
        {
            return -1;
        }
        handle->uALSCTblW = handle->IQAPI20.ALSC.u8GridX;
        handle->uALSCTblH = handle->IQAPI20.ALSC.u8GridY;

        if (handle->IQAPI20.ALSC.bDeltaModeAdvEn == E_SS_IQ_FALSE && handle->IQAPI20.ALSC.u8GridX == 27 && handle->IQAPI20.ALSC.u8GridY == 17)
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
    return 0;
}

MS_S32 IQ_API20_SET_DUMMY(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S16 s16Dummy0[256];
    MS_S16 s16Dummy1[256];
    MS_S16 s16Dummy2[256];

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                memcpy(s16Dummy0, handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy0, sizeof(s16Dummy0));
                memcpy(s16Dummy1, handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1, sizeof(s16Dummy1));
                memcpy(s16Dummy2, handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy2, sizeof(s16Dummy2));
            }
            else
            {
                memcpy(s16Dummy0, handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0, sizeof(s16Dummy0));
                memcpy(s16Dummy1, handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1, sizeof(s16Dummy1));
                memcpy(s16Dummy2, handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2, sizeof(s16Dummy2));
            }

            if (s16Dummy0[0] == -1)
            {
                for (j = 0; j < 7; j++)
                {
                    if (j < 6)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_SFT_X + j) = IQCFG_U8(handle->iq.IQ_YEE1[i], IQ_YEE1_ETC_SFT_X + j);
                    }
                    IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_P, j) = IQCFG_U16A(handle->iq.IQ_YEE1[i], IQ_YEE1_ETC_P, j);
                    IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_N, j) = IQCFG_U16A(handle->iq.IQ_YEE1[i], IQ_YEE1_ETC_N, j);
                }
            }
            else
            {
                for (j = 0; j < 7; j++)
                {
                    if (j < 6)
                    {
                        IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_SFT_X + j) = IQ_MINMAX(s16Dummy0[1 + j], 0, 10);
                    }
                    IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_P, j) = s16Dummy0[7 + j];
                    IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_N, j) = -s16Dummy0[14 + j];
                }
            }

            if (s16Dummy1[0] < 0)
            {
                handle->GammaIn[i] = 0x400;
                handle->GammaIn[16 + i] = 0x40;
            }
            else
            {
                s16Dummy1[0] = IQ_MIN(s16Dummy1[0], 0xBFF);
                handle->GammaIn[i] = s16Dummy1[0] + 0x400;
                handle->GammaIn[16 + i] = (s16Dummy1[0] >> 4) + 0x40;
            }

            for (j = 0; j < 3; j++)
            {
                if (s16Dummy2[1 + j] < 0)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_SIGMA, j) = 0x100;
                }
                else
                {
                    IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_SIGMA, j) = IQ_MIN(4096 / IQ_MINMAX(s16Dummy2[1 + j], 1, 256), 0xFFF);
                }
            }
        }
    }
    else
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            for (j = 0; j < 3; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_BG1_SIGMA, j) = 0x100;
            }
        }
    }

    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_WDRLOC);

    return 0;
}

MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind)
{
    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[3] != -1)
        {
            handle->bIsRetrigger = 1;
        }
    }

    IQ_API20_SET_WDR_LTM(handle, isoind);

    return 0;
}

MS_S32 IQ_API20_SET_TEMP(iq_handle_t *handle, MS_U8 isoind)
{
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_ALL, ENU_BLKMAX);

    return 0;
}

inline MS_S32 IQ_API20_SET_CSA(iq_handle_t *handle, MS_U8 isoind)
{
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

        iq_handle->IQAPI20.OBC.bEnable = E_SS_IQ_TRUE;
        iq_handle->IQAPI20.OBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
        iq_handle->IQAPI20.APITrigger.APICHK[E_API20_OBC] = 1;
    }
    else
    {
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
        MS_U8 idx_alsc_rel[3] = {0, 1, 2};
        MS_U16 idx_alsc_rel_cctthr[3] = {0, 1, 2};
        MS_U16 idx_alsc_rel_cctthr_map[3] = {0, 1, 2};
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
            ret = -1;
        }
        if (u8GridX > 27)
        {
            ret = -1;
        }
        if (u8GridY > 17)
        {
            ret = -1;
        }
        if (u32TableSize == 0)
        {
            ret = -1;
        }
        if (ret != 0)
        {
            CamOsMemRelease(data);
            return ret;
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
            iq_handle->IQAPI20.ALSC.bEnable = E_SS_IQ_TRUE;
            iq_handle->IQAPI20.ALSC.bDeltaModeAdvEn = E_SS_IQ_TRUE;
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
            if (iq_handle->IQAPI20.ALSC_REL.bEnable == E_SS_IQ_TRUE && idx_total == 1)
            {
                MS_U8 temp_idx;
                MS_U16 temp_thr;
                MS_U8 n;
                MS_U16 u16Golden_tbl_R[128];
                MS_U16 u16Golden_tbl_G[128];
                MS_U16 u16Golden_tbl_B[128];
                MS_U16 u16Unit_tbl_R[128];
                MS_U16 u16Unit_tbl_G[128];
                MS_U16 u16Unit_tbl_B[128];
                MS_S32 distance;
                MS_S32 gainLutGoldenR, gainLutGoldenG, gainLutGoldenB;
                MS_S32 gainLutUnitR, gainLutUnitG, gainLutUnitB;
                MS_S32 Dx, Dy, index;
                MS_U8 y, x;
                MS_S32 LutIdx0;
                MS_S32 LutIdx1;
                MS_S32 factor;

                for (idx = 0; idx < 3; idx++)
                {
                    idx_alsc_rel_cctthr[idx] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[idx];
                }
                for (n = 2; n > 0; n--)
                {
                    for (ind = 0; ind < n; ind++)
                    {
                        if (idx_alsc_rel_cctthr[ind + 1] < idx_alsc_rel_cctthr[ind])
                        {
                            temp_thr = idx_alsc_rel_cctthr[ind + 1];
                            idx_alsc_rel_cctthr[ind + 1] = idx_alsc_rel_cctthr[ind];
                            idx_alsc_rel_cctthr[ind] = temp_thr;
                            temp_thr = idx_alsc_rel_cctthr_map[idx_alsc_rel[ind + 1]];
                            idx_alsc_rel_cctthr_map[idx_alsc_rel[ind + 1]] = idx_alsc_rel_cctthr_map[idx_alsc_rel[ind]];
                            idx_alsc_rel_cctthr_map[idx_alsc_rel[ind]] = temp_thr;
                            temp_idx = idx_alsc_rel[ind + 1];
                            idx_alsc_rel[ind + 1] = idx_alsc_rel[ind];
                            idx_alsc_rel[ind] = temp_idx;
                        }
                    }
                }

                for (idx = 0; idx < 3; idx++)
                {
                    memcpy(u16Golden_tbl_R, &iq_handle->IQAPI20.ALSC_REL.u16RGainTable[0], sizeof(u16Golden_tbl_R));
                    memcpy(u16Golden_tbl_G, &iq_handle->IQAPI20.ALSC_REL.u16GGainTable[0], sizeof(u16Golden_tbl_G));
                    memcpy(u16Golden_tbl_B, &iq_handle->IQAPI20.ALSC_REL.u16BGainTable[0], sizeof(u16Golden_tbl_B));
                    memcpy(u16Unit_tbl_R, &iq_handle->IQAPI20.ALSC_REL.u16RGainTable[(idx + 1) * 128], sizeof(u16Unit_tbl_R));
                    memcpy(u16Unit_tbl_G, &iq_handle->IQAPI20.ALSC_REL.u16GGainTable[(idx + 1) * 128], sizeof(u16Unit_tbl_G));
                    memcpy(u16Unit_tbl_B, &iq_handle->IQAPI20.ALSC_REL.u16BGainTable[(idx + 1) * 128], sizeof(u16Unit_tbl_B));
                    iq_handle->IQAPI20.ALSC.u16CCTthr[idx_alsc_rel_cctthr_map[idx]] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[idx];
                    index = 0;
                    for (y = 0; y < u8GridY; y++)
                    {
                        for (x = 0; x < u8GridX; x++)
                        {
                            Dx = x * iq_handle->IqInput->nCropSizeW / u8GridX - (iq_handle->IqInput->nCropSizeW >> 1);
                            Dy = y * iq_handle->IqInput->nCropSizeH / u8GridY - (iq_handle->IqInput->nCropSizeH >> 1);
                            Dx = ((Dx < 0) ? -Dx : Dx) * 128 / 128;
                            Dy = ((Dy < 0) ? -Dy : Dy) * 128 / 128;
                            distance = (Dx * Dx + Dy * Dy) >> iq_handle->IQAPI20.ALSC_REL.u8Shift;
                            distance = IQ_MINMAX(distance, 0, 255);
                            LutIdx0 = distance >> 3;
                            LutIdx1 = IQ_MIN(LutIdx0 + 1, 31);
                            factor = distance & 0x7;
                            gainLutGoldenR = ((8 - factor) * u16Golden_tbl_R[LutIdx0] + factor * u16Golden_tbl_R[LutIdx1]) >> 3;
                            gainLutGoldenG = ((8 - factor) * u16Golden_tbl_G[LutIdx0] + factor * u16Golden_tbl_G[LutIdx1]) >> 3;
                            gainLutGoldenB = ((8 - factor) * u16Golden_tbl_B[LutIdx0] + factor * u16Golden_tbl_B[LutIdx1]) >> 3;
                            gainLutUnitR = ((8 - factor) * u16Unit_tbl_R[LutIdx0] + factor * u16Unit_tbl_R[LutIdx1]) >> 3;
                            gainLutUnitG = ((8 - factor) * u16Unit_tbl_G[LutIdx0] + factor * u16Unit_tbl_G[LutIdx1]) >> 3;
                            gainLutUnitB = ((8 - factor) * u16Unit_tbl_B[LutIdx0] + factor * u16Unit_tbl_B[LutIdx1]) >> 3;
                            iq_handle->IQAPI20.ALSC.u16TableR[idx_alsc_rel_cctthr_map[idx]][y * 27 + x] = data->result[0].u2Tbl[0][index] * (gainLutUnitR + 256) / (gainLutGoldenR + 256);
                            iq_handle->IQAPI20.ALSC.u16TableG[idx_alsc_rel_cctthr_map[idx]][y * 27 + x] = data->result[0].u2Tbl[1][index] * (gainLutUnitG + 256) / (gainLutGoldenG + 256);
                            iq_handle->IQAPI20.ALSC.u16TableB[idx_alsc_rel_cctthr_map[idx]][y * 27 + x] = data->result[0].u2Tbl[2][index] * (gainLutUnitB + 256) / (gainLutGoldenB + 256);
                            index++;
                        }
                    }
                }
            }
            else
            {
                CamOsPrintf("ALSC Rel Enable = %d, idx_total = %d\n", iq_handle->IQAPI20.ALSC_REL.bEnable, idx_total);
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
            }
            ret = IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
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
            ret = -1;
        }
        if (u32TableSize == 0)
        {
            ret = -1;
        }
        else if (u32TableSize > 32)
        {
            ret = -1;
        }
        if (ret != 0)
        {
            CamOsMemRelease(data);
            return ret;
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
            iq_handle->IQAPI20.LSC.bEnable = E_SS_IQ_TRUE;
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
            iq_handle->IQAPI20.APITrigger.APICHK[E_API20_LSC] = 1;
            IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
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
                    IQCFG_U32A(iq_handle->iq.IQ_SDC[0], IQ_SDC_TBL, idx) = (pPixelInfo[idx].mode << 26) + (pPixelInfo[idx].y << 13) + pPixelInfo[idx].x;
                }
                iq_handle->pIQ_IQTrigger(iq_handle, IQ_IP_TRIG_CCT, ENU_SDC);
            }
        }
        else
        {
            ret = -1;
        }
    }
    else
    {
        ret = -1;
    }

    return ret;
}

int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    MS_U8 _calibration_version;
    AWB_UNIT_CALIB_ATTR_v2_S sAwbUnitCalib;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;

    if (pData == NULL)
    {
        return 0xA0212206;
    }

    _calibration_version = pHeader->u4Version;
    if (_calibration_version == 4)
    {
        AWB_CALI_DATA_V6 *pCaliData = (AWB_CALI_DATA_V6 *)pData;

        sAwbUnitCalib.uBrightnessCaliMode = pCaliData->param.uBrightnessCaliMode;
        sAwbUnitCalib.sGolden.u2AvgR = pCaliData->sGolden.u2AvgR;
        sAwbUnitCalib.sGolden.u2AvgG = pCaliData->sGolden.u2AvgG;
        sAwbUnitCalib.sGolden.u2AvgB = pCaliData->sGolden.u2AvgB;
        sAwbUnitCalib.sModule.u2AvgR = pCaliData->sModule.u2AvgR;
        sAwbUnitCalib.sModule.u2AvgG = pCaliData->sModule.u2AvgG;
        sAwbUnitCalib.sModule.u2AvgB = pCaliData->sModule.u2AvgB;
        iq_handle->AWBCalidata.uBrightnessCaliMode = sAwbUnitCalib.uBrightnessCaliMode;
        iq_handle->AWBCalidata.bIsApplied = 1;
        iq_handle->AWBCalidata.u32RRatio = (sAwbUnitCalib.sModule.u2AvgR << 10) / sAwbUnitCalib.sGolden.u2AvgR;
        iq_handle->AWBCalidata.u32GRatio = (sAwbUnitCalib.sModule.u2AvgG << 10) / sAwbUnitCalib.sGolden.u2AvgG;
        iq_handle->AWBCalidata.u32BRatio = (sAwbUnitCalib.sModule.u2AvgB << 10) / sAwbUnitCalib.sGolden.u2AvgB;
    }
    else
    {
        ret = 0xA0212207;
    }

    return ret;
}

int pIQ_Cali_FPN_Apply(iq_handle_t *iq_handle, void *pData)
{
    return -1;
}

int pIQ_Cali_NE_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_S32 ret = 0;
    ISP_CALI_HEADER *pHeader = (ISP_CALI_HEADER *)pData;
    MS_U8 calibration_version = pHeader->u4Version;

    if (calibration_version == 4)
    {
        NE_CALI_DATA *data;
        MS_U32 offset;
        MS_U8 iso_idx;
        MS_U8 i;
        MS_U8 uNodeNumber;
        MS_U8 uSegNumber;
        MS_U32 u32ParamSize;
        NE_CALI_DATA *pDataPhyAddr = (NE_CALI_DATA *)pData;

        data = (NE_CALI_DATA *)CamOsMemCalloc(1, sizeof(NE_CALI_DATA));
        uSegNumber = pDataPhyAddr->param.uNodeNumber;
        uNodeNumber = uSegNumber + 1;
        u32ParamSize = uNodeNumber * ISO_INDMAX * sizeof(u16);
        data->result.motion_node_dist = (u8 *)CamOsMemCalloc(1, uSegNumber);
        data->result.motion_th_r = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_th_g = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_th_b = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_r = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_g = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_b = (u16 *)CamOsMemCalloc(1, u32ParamSize);

        data->strHeader = pDataPhyAddr->strHeader;
        data->param = pDataPhyAddr->param;
        offset = offsetof(NE_CALI_DATA, result);
        memcpy(&data->result.node_num, (MS_U8 *)pData + offset, sizeof(u32));
        offset += sizeof(u32);
        memcpy(data->result.motion_node_dist, (MS_U8 *)pData + offset, uSegNumber);
        offset += uSegNumber;
        memcpy(data->result.motion_th_r, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        memcpy(data->result.motion_th_g, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        memcpy(data->result.motion_th_b, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        memcpy(data->result.motion_gain_r, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        memcpy(data->result.motion_gain_g, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        memcpy(data->result.motion_gain_b, (MS_U8 *)pData + offset, u32ParamSize);

        for (iso_idx = 0; iso_idx < ISO_INDMAX; iso_idx++)
        {
            for (i = 0; i < uSegNumber; i++)
            {
                IQCFG_U8(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NPF_NODE_DIST + i) = data->result.motion_node_dist[i];
                IQCFG_U8(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NPF_NODE_DIST + i) = data->result.motion_node_dist[i];
            }
            for (i = 0; i < uNodeNumber; i++)
            {
                if (iq_handle->IqInput->nMode == IQ_MODE_HDR)
                {
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_R_HDR, i) = data->result.motion_th_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_G_HDR, i) = data->result.motion_th_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_B_HDR, i) = data->result.motion_th_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_R_HDR, i) = data->result.motion_gain_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_G_HDR, i) = data->result.motion_gain_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_B_HDR, i) = data->result.motion_gain_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_R_HDR, i) = data->result.motion_th_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_G_HDR, i) = data->result.motion_th_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_B_HDR, i) = data->result.motion_th_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_R_HDR, i) = data->result.motion_gain_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_G_HDR, i) = data->result.motion_gain_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_B_HDR, i) = data->result.motion_gain_b[iso_idx * uNodeNumber + i];
                }
                else
                {
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_R, i) = data->result.motion_th_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_G, i) = data->result.motion_th_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_B, i) = data->result.motion_th_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_R, i) = data->result.motion_gain_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_G, i) = data->result.motion_gain_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_B, i) = data->result.motion_gain_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_R, i) = data->result.motion_th_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_G, i) = data->result.motion_th_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_MEAN_B, i) = data->result.motion_th_b[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_R, i) = data->result.motion_gain_r[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_G, i) = data->result.motion_gain_g[iso_idx * uNodeNumber + i];
                    IQCFG_U16A(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NOISE_STD_B, i) = data->result.motion_gain_b[iso_idx * uNodeNumber + i];
                }
            }
        }

        CamOsMemRelease(data->result.motion_node_dist);
        CamOsMemRelease(data->result.motion_th_r);
        CamOsMemRelease(data->result.motion_th_g);
        CamOsMemRelease(data->result.motion_th_b);
        CamOsMemRelease(data->result.motion_gain_r);
        CamOsMemRelease(data->result.motion_gain_g);
        CamOsMemRelease(data->result.motion_gain_b);
        CamOsMemRelease(data);
        iq_handle->NR3D_CALI_NE_LOADED = IQ_ON;
        ret = IQ_API20_SET_NR3D(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[E_API20_NR_3D] = 1;
    }
    else
    {
        ret = -1;
    }

    return ret;
}

MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind)
{
    return 0;
}

void bit_set(MS_U32 *number, MS_U8 n)
{
    number[n >> 5] |= 1 << (n & 0x1F);
}

void hal_IQ_API20_IP2API(iq_handle_t *handle, MS_U32 blk_ind)
{
    switch (blk_ind)
    {
        case ENU_NR3D:
            bit_set(handle->IP2API[blk_ind], E_API20_SHP);
            bit_set(handle->IP2API[blk_ind], E_API20_HSV);
            bit_set(handle->IP2API[blk_ind], E_API20_NR_3D_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_NR_3D);
            break;
        case ENU_FPN:
            bit_set(handle->IP2API[blk_ind], E_API20_FPN);
            break;
        case ENU_OBC:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_OBC);
            break;
        case ENU_OBC_P1:
            bit_set(handle->IP2API[blk_ind], E_API20_OBC_P1);
            break;
        case ENU_LSC:
            bit_set(handle->IP2API[blk_ind], E_API20_LSC);
            bit_set(handle->IP2API[blk_ind], E_API20_LSC_CTRL);
            break;
        case ENU_ALSC:
            bit_set(handle->IP2API[blk_ind], E_API20_ALSC);
            bit_set(handle->IP2API[blk_ind], E_API20_ALSC_CTRL);
            break;
        case ENU_HDR:
            bit_set(handle->IP2API[blk_ind], E_API20_HDR);
            bit_set(handle->IP2API[blk_ind], E_API20_HDR_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            break;
        case ENU_GAMA_16to12:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            break;
        case ENU_DPC:
            bit_set(handle->IP2API[blk_ind], E_API20_DPC);
            bit_set(handle->IP2API[blk_ind], E_API20_DPC_CLUSTER);
            break;
        case ENU_GE:
            bit_set(handle->IP2API[blk_ind], E_API20_CR);
            break;
        case ENU_ANTICT:
            bit_set(handle->IP2API[blk_ind], E_API20_CR);
            break;
        case ENU_RGBIR:
            bit_set(handle->IP2API[blk_ind], E_API20_RGBIR);
            break;
        case ENU_WDRLOC:
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_LOC);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_LTM);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_NR);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_CURVE_FULL);
            break;
        case ENU_SpikeNR:
            bit_set(handle->IP2API[blk_ind], E_API20_NR_DESPIKE);
            break;
        case ENU_DM:
            bit_set(handle->IP2API[blk_ind], E_API20_DM);
            bit_set(handle->IP2API[blk_ind], E_API20_FCOLOR);
            break;
        case ENU_CCM:
            bit_set(handle->IP2API[blk_ind], E_API20_CCM);
            break;
        case ENU_HSV:
            bit_set(handle->IP2API[blk_ind], E_API20_HSV);
            break;
        case ENU_GAMA_C2A_ISP:
            bit_set(handle->IP2API[blk_ind], E_API20_GMA);
            bit_set(handle->IP2API[blk_ind], E_API20_BRI);
            bit_set(handle->IP2API[blk_ind], E_API20_LIG);
            bit_set(handle->IP2API[blk_ind], E_API20_CST);
            break;
        case ENU_R2Y:
            bit_set(handle->IP2API[blk_ind], E_API20_R2Y);
            break;
        case ENU_NLM:
            bit_set(handle->IP2API[blk_ind], E_API20_NR_NLM);
            bit_set(handle->IP2API[blk_ind], E_API20_NR_3D);
            break;
        case ENU_XNR:
            bit_set(handle->IP2API[blk_ind], E_API20_XNR);
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            break;
        case ENU_YEE:
            bit_set(handle->IP2API[blk_ind], E_API20_SHP);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            break;
        case ENU_SIIR:
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            break;
        case ENU_PFC:
            bit_set(handle->IP2API[blk_ind], E_API20_PFC);
            bit_set(handle->IP2API[blk_ind], E_API20_PFC_EX);
            break;
        case ENU_GNR:
            bit_set(handle->IP2API[blk_ind], E_API20_GNR);
            break;
        case ENU_UVM:
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            break;
        case ENU_ADJUV:
            bit_set(handle->IP2API[blk_ind], E_API20_SAT);
            break;
        case ENU_YUVGAMA:
            bit_set(handle->IP2API[blk_ind], E_API20_YUVGMA);
            bit_set(handle->IP2API[blk_ind], E_API20_BRI);
            bit_set(handle->IP2API[blk_ind], E_API20_LIG);
            bit_set(handle->IP2API[blk_ind], E_API20_CST);
            break;
        case ENU_YCUVM10:
            bit_set(handle->IP2API[blk_ind], E_API20_SAT);
            bit_set(handle->IP2API[blk_ind], E_API20_CTG);
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS);
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS_EX);
            break;
        case ENU_COLORTRANS:
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS);
            break;
        case ENU_EFFECT:
            bit_set(handle->IP2API[blk_ind], E_API20_EFFECT);
            break;
        case ENU_DUMMY:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            break;
        case ENU_YEE1:
            bit_set(handle->IP2API[blk_ind], E_API20_SHP_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            break;
        case ENU_DARK_SHADING:
            bit_set(handle->IP2API[blk_ind], E_API20_DARKSHADING);
            break;
        case ENU_ROI:
            bit_set(handle->IP2API[blk_ind], E_API20_ROI);
            break;
        default:
            break;
    }
}

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr)
{
    IQAPI20_t *api20 = &handle->IQAPI20;
    MS_U8 bEnable;
    MS_U8 EFTbEnable;
    MS_S32 i;

    switch (omxind)
    {
        case E_API20_FPN:
            bEnable = api20->FPN.bEnable;
            break;
        case E_API20_CCM:
            bEnable = api20->CCM.bEnable;
            break;
        case E_API20_SAT:
            bEnable = api20->SAT.bEnable;
            break;
        case E_API20_OBC:
            bEnable = api20->OBC.bEnable;
            break;
        case E_API20_OBC_P1:
            bEnable = api20->OBC_P1.bEnable;
            break;
        case E_API20_FCOLOR:
            bEnable = api20->FCOLOR.bEnable;
            break;
        case E_API20_CR:
            bEnable = api20->CR.bEnable;
            break;
        case E_API20_NR_DESPIKE:
            bEnable = api20->NRDeSpike.bEnable;
            break;
        case E_API20_SHP:
            bEnable = api20->SHP.bEnable;
            break;
        case E_API20_NR_3D:
            bEnable = api20->NR3D.bEnable;
            break;
        case E_API20_BRI:
            bEnable = api20->BRI.bEnable;
            break;
        case E_API20_LIG:
            bEnable = api20->LIG.bEnable;
            break;
        case E_API20_CST:
            bEnable = api20->CST.bEnable;
            break;
        case E_API20_GMA:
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
        case E_API20_CTG:
            bEnable = api20->CTG.bEnable;
            break;
        case E_API20_DEFOG:
            bEnable = api20->DEFOG.bEnable;
            break;
        case E_API20_DPC:
            bEnable = api20->DPC.bEnable;
            break;
        case E_API20_HSV:
            bEnable = api20->HSV.bEnable;
            break;
        case E_API20_WDR_LOC:
            bEnable = api20->WDR.bEnable;
            break;
        case E_API20_RGBIR:
            bEnable = api20->RGBIR.bEnable;
            break;
        case E_API20_YUVGMA:
            bEnable = api20->YUVGMA.bEnable;
            break;
        case E_API20_COLORTRANS:
            bEnable = api20->COLORTRANS.bEnable;
            break;
        case E_API20_HDR:
            bEnable = api20->HDR.bEnable;
            break;
        case E_API20_EFFECT:
            bEnable = api20->EFFECT.bEnable;
            break;
        case E_API20_PFC:
            bEnable = api20->PFC.bEnable;
            break;
        case E_API20_SIIR:
            bEnable = api20->SIIR.bEnable;
            break;
        case E_API20_DM:
            bEnable = api20->DM.bEnable;
            break;
        case E_API20_NR_3D_P1:
            bEnable = api20->NR3D_P1.bEnable;
            break;
        case E_API20_WDR_CURVE_ADV:
            bEnable = api20->WDRCurveAdv.bEnable;
            break;
        case E_API20_MXNR:
            bEnable = api20->MXNR.bEnable;
            break;
        case E_API20_R2Y:
            bEnable = api20->R2Y.bEnable;
            break;
        case E_API20_LSC:
            bEnable = api20->LSC.bEnable;
            break;
        case E_API20_LSC_CTRL:
            bEnable = api20->LSC_CTRL.bEnable;
            break;
        case E_API20_ALSC:
            bEnable = api20->ALSC.bEnable;
            break;
        case E_API20_ALSC_CTRL:
            bEnable = api20->ALSC_CTRL.bEnable;
            break;
        case E_API20_DPC_CLUSTER:
            bEnable = api20->DPC_CLUSTER.bEnable;
            break;
        case E_API20_PFC_EX:
            bEnable = api20->PFC_EX.bEnable;
            break;
        case E_API20_HDR_EX:
            bEnable = api20->HDR_EX.bEnable;
            break;
        case E_API20_SHP_EX:
            bEnable = api20->SHP_EX.bEnable;
            break;
        case E_API20_NR_3D_EX:
            bEnable = api20->NR3D_EX.bEnable;
            break;
        case E_API20_GNR:
            bEnable = api20->GNR.bEnable;
            break;
        case E_API20_DUMMY:
            bEnable = api20->DUMMY.bEnable;
            break;
        case E_API20_DUMMY_EX:
            bEnable = api20->DUMMY_EX.bEnable;
            break;
        case E_API20_WDR_CURVE_FULL:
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
        case E_API20_ADAPTIVE_GMA:
            bEnable = api20->ADAPT_GMA.bEnable;
            break;
        case E_API20_XNR:
            bEnable = api20->XNR.bEnable;
            break;
        case E_API20_TEMP:
            bEnable = api20->TEMP.bEnable;
            break;
        case E_API20_WDR_NR:
            bEnable = api20->WDR_NR.bEnable;
            break;
        case E_API20_DARKSHADING:
            bEnable = api20->DARK_SHADING.bEnable;
            break;
        case E_API20_WDR_LTM:
            bEnable = api20->WDR_LTM.bEnable;
            break;
        case E_API20_COLORTRANS_EX:
            bEnable = api20->COLORTRANS_EX.bEnable;
            break;
        case E_API20_ROI:
            bEnable = api20->ROI.bEnable;
            break;
        default:
            bEnable = 0;
            break;
    }

    if (handle->uIQapi_reset == omxind)
    {
        bEnable = 0;
    }
    else if (handle->uIQapi_reset == E_API20_MAX)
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

    for (i = 0; i < E_API20_MAX; i++)
    {
        handle2->APITrigger.APICHK[i] = 0;
        handle2->BYPASS.BypassCHK[i] = 0;
    }
    for (i = 0; i < ENU_BLKMAX; i++)
    {
        handle1->IP2API[i][0] = 0;
        handle1->IP2API[i][1] = 0;
        hal_IQ_API20_IP2API(handle1, i);
    }

    memcpy(handle1->iq_api20.IQ_DM, handle1->iq.IQ_DM, sizeof(handle1->iq_api20.IQ_DM));
    handle2->DM.bEnable = E_SS_IQ_FALSE;
    handle2->DM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DM.stManual.stParaAPI.u8DbgMode = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DBG_MODE);
    handle2->DM.stManual.stParaAPI.u8IsoTh = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_ISO_TH);
    handle2->DM.stManual.stParaAPI.u8GradientTh = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_GRADIENT_THRD);
    handle2->DM.stManual.stParaAPI.bSmoEn = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_EN);
    handle2->DM.stManual.stParaAPI.u8SmoRange = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_RANGE);
    handle2->DM.stManual.stParaAPI.u8SmoStrength = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_SMOOTH_STR);
    handle2->DM.stManual.stParaAPI.bDtlEn = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_HDTL_EN);
    handle2->DM.stManual.stParaAPI.bDtlBypassColorCheck = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_BYPASS_COLORCHECK);
    handle2->DM.stManual.stParaAPI.u8DtlColorRatio = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_COLOR_RATIO);
    handle2->DM.stManual.stParaAPI.u8DtlColorOft = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_COLOR_OFT);
    handle2->DM.stManual.stParaAPI.u8DtlHScale = 4;
    handle2->DM.stManual.stParaAPI.u8DtlMScale = 4;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DM.stAuto.stParaAPI[i].u8DbgMode = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DBG_MODE);
        handle2->DM.stAuto.stParaAPI[i].u8IsoTh = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_ISO_TH);
        handle2->DM.stAuto.stParaAPI[i].u8GradientTh = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_GRADIENT_THRD);
        handle2->DM.stAuto.stParaAPI[i].bSmoEn = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_EN);
        handle2->DM.stAuto.stParaAPI[i].u8SmoRange = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_RANGE);
        handle2->DM.stAuto.stParaAPI[i].u8SmoStrength = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_SMOOTH_STR);
        handle2->DM.stAuto.stParaAPI[i].bDtlEn = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_HDTL_EN);
        handle2->DM.stAuto.stParaAPI[i].bDtlBypassColorCheck = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_BYPASS_COLORCHECK);
        handle2->DM.stAuto.stParaAPI[i].u8DtlColorRatio = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_COLOR_RATIO);
        handle2->DM.stAuto.stParaAPI[i].u8DtlColorOft = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_COLOR_OFT);
        handle2->DM.stAuto.stParaAPI[i].u8DtlHScale = 4;
        handle2->DM.stAuto.stParaAPI[i].u8DtlMScale = 4;
    }

    memcpy(handle1->iq_api20.IQ_PFC, handle1->iq.IQ_PFC, sizeof(handle1->iq_api20.IQ_PFC));
    handle2->PFC.bEnable = E_SS_IQ_FALSE;
    handle2->PFC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->PFC.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_GBL_STR);
    handle2->PFC.stManual.stParaAPI.u8UStrength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_U_STR);
    handle2->PFC.stManual.stParaAPI.u8VStrength = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_V_STR);
    memcpy(handle2->PFC.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_PFC, IQ_PFC_DY_SIGMA_Y_W), sizeof(handle2->PFC.stManual.stParaAPI.u8StrengthByY));
    handle2->PFC.stManual.stParaAPI.u8FlatProtect = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_CLIP_OFFSET);
    handle2->PFC.stManual.stParaAPI.u8SatByY[0] = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_YTH_ADD + 2);
    handle2->PFC.stManual.stParaAPI.u8SatByY[1] = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_YTH_SAT + 2);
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
        memcpy(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByContrast, IQCFG_PTR(handle1->iq.IQ_PFC[i], IQ_PFC_CNT_SIGMA_Y_W), sizeof(handle2->PFC.stAuto.stParaAPI[i].u8StrengthByContrast));
    }
    handle2->PFC.bEnable = E_SS_IQ_FALSE;
    handle2->PFC_EX.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_DBG_EN);
    handle2->PFC_EX.stManual.stParaAPI.u8SatMaskSel = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_SKIP_X);
    handle2->PFC_EX.stManual.stParaAPI.bSatAmpEn = IQCFG_U8(handle1->iq_sub.IQ_PFC, IQ_PFC_SAT_AMP_EN);
    memcpy(handle2->PFC_EX.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_PFC, IQ_PFC_HUE_STR), sizeof(handle2->PFC_EX.stManual.stParaAPI.u8StrengthByHue));

    memcpy(handle1->iq_api20.IQ_NR3D, handle1->iq.IQ_NR3D, sizeof(handle1->iq_api20.IQ_NR3D));
    handle2->NR3D.bEnable = E_SS_IQ_FALSE;
    handle2->NR3D.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->NR3D.stManual.stParaAPI.u8TfStrY = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_TNR_STR_Y);
    handle2->NR3D.stManual.stParaAPI.u8TfStrC = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_TNR_STR_C);
    handle2->NR3D.stManual.stParaAPI.u8MdThd = IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K1);
    handle2->NR3D.stManual.stParaAPI.u16MdGain = IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K2);
    handle2->NR3D.stManual.stParaAPI.u16MotEdgeRefineStr = IQ_MIN(IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K2_X) - IQCFG_U16(handle1->iq_sub.IQ_NR3D, IQ_NR3D_SW_K2), 0);
    for (j = 0; j < 12; j++)
    {
        handle2->NR3D.stManual.stParaAPI.u8MdThdByY[j] = 64;
        handle2->NR3D.stManual.stParaAPI.u8MdGainByY[j] = 64;
    }
    memcpy(handle2->NR3D.stManual.stParaAPI.u8M2SLut, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_HISTW_LUT_M2S), sizeof(handle2->NR3D.stManual.stParaAPI.u8M2SLut));
    memcpy(handle2->NR3D.stManual.stParaAPI.u8M2SHistDelayByDiff, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_HIST_UPDATE_PERIOD_M2S), sizeof(handle2->NR3D.stManual.stParaAPI.u8M2SHistDelayByDiff));
    memcpy(handle2->NR3D.stManual.stParaAPI.u16TfLut, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_LUT), sizeof(handle2->NR3D.stManual.stParaAPI.u16TfLut));
    memcpy(handle2->NR3D.stManual.stParaAPI.u8MotShpBlendLut, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_TNR_EE_BLENDING_W), sizeof(handle2->NR3D.stManual.stParaAPI.u8MotShpBlendLut));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->NR3D.stAuto.stParaAPI[i].u8TfStrY = IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_TNR_STR_Y);
        handle2->NR3D.stAuto.stParaAPI[i].u8TfStrC = IQCFG_U8(handle1->iq.IQ_NR3D[i], IQ_NR3D_TNR_STR_C);
        handle2->NR3D.stAuto.stParaAPI[i].u8MdThd = IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K1);
        handle2->NR3D.stAuto.stParaAPI[i].u16MdGain = IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K2);
        handle2->NR3D.stAuto.stParaAPI[i].u16MotEdgeRefineStr = IQ_MIN(IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K2_X) - IQCFG_U16(handle1->iq.IQ_NR3D[i], IQ_NR3D_SW_K2), 0);
        for (j = 0; j < 12; j++)
        {
            handle2->NR3D.stAuto.stParaAPI[i].u8MdThdByY[j] = 64;
            handle2->NR3D.stAuto.stParaAPI[i].u8MdGainByY[j] = 64;
        }
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u8M2SLut, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_HISTW_LUT_M2S), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u8M2SLut));
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u8M2SHistDelayByDiff, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_HIST_UPDATE_PERIOD_M2S), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u8M2SHistDelayByDiff));
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u16TfLut, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_LUT), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u16TfLut));
        memcpy(handle2->NR3D.stAuto.stParaAPI[i].u8MotShpBlendLut, IQCFG_PTR(handle1->iq.IQ_NR3D[i], IQ_NR3D_TNR_EE_BLENDING_W), sizeof(handle2->NR3D.stAuto.stParaAPI[i].u8MotShpBlendLut));
    }

    handle2->NR3D_EX.bEnable = E_SS_IQ_FALSE;
    handle2->NR3D_EX.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_TNR_DBG);
    handle2->NR3D_EX.stManual.stParaAPI.bAREn = IQCFG_U8(handle1->iq_sub.IQ_NR3D, IQ_NR3D_BM_EN);
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8ARLumaTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_BM_LUMA_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8ARLumaTh));
    memcpy(handle2->NR3D_EX.stManual.stParaAPI.u8ARMotTh, IQCFG_PTR(handle1->iq_sub.IQ_NR3D, IQ_NR3D_BM_MOT_TH), sizeof(handle2->NR3D_EX.stManual.stParaAPI.u8ARMotTh));

    memcpy(handle1->iq_api20.IQ_SIIR, handle1->iq.IQ_SIIR, sizeof(handle1->iq_api20.IQ_SIIR));
    handle2->SIIR.bEnable = E_SS_IQ_FALSE;
    handle2->SIIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_WEIGHT_Y_Y), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByY));
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByYEdge, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_KER_DYLIM), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByYEdge));
    memcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByCEdge, IQCFG_PTR(handle1->iq_sub.IQ_SIIR, IQ_SIIR_WEIGHT_Y_CB), sizeof(handle2->SIIR.stManual.stParaAPI.u8StrengthByCEdge));
    handle2->SIIR.stManual.stParaAPI.u8MaxStrength = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_SIGMAX_X);
    for (j = 0; j < 16; j++)
    {
        handle2->SIIR.stManual.stParaAPI.u8StrengthByMot[j] = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_KER_MOTLIM + 15 - j);
    }
    handle2->SIIR.stManual.stParaAPI.u8MotionClip = IQCFG_U8(handle1->iq_sub.IQ_SIIR, IQ_SIIR_MOTION_CLIP);
    handle2->SIIR.stManual.stParaAPI.u8MotionColorReduce = (128 - IQCFG_U8(handle1->iq_sub.IQ_XNR, IQ_XNR_DESAT_BYMOT)) * 255 / 128;
    handle2->SIIR.stManual.stParaAPI.u8MotionColorRecover = 255;
    handle2->SIIR.stManual.stParaAPI.u8PreStrength = IQCFG_U8(handle1->iq_sub.IQ_XNR, IQ_XNR_UVM_STRENGTH);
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
        handle2->SIIR.stAuto.stParaAPI[i].u8MotionColorReduce = (128 - IQCFG_U8(handle1->iq.IQ_XNR[i], IQ_XNR_DESAT_BYMOT)) * 255 / 128;
        handle2->SIIR.stAuto.stParaAPI[i].u8MotionColorRecover = 255;
        handle2->SIIR.stAuto.stParaAPI[i].u8PreStrength = IQCFG_U8(handle1->iq.IQ_XNR[i], IQ_XNR_UVM_STRENGTH);
    }

    memcpy(handle1->iq_api20.IQ_XNR, handle1->iq.IQ_XNR, sizeof(handle1->iq_api20.IQ_XNR));
    handle2->XNR.bEnable = E_SS_IQ_FALSE;
    handle2->XNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->XNR.stManual.stParaAPI.bDbgEn = E_SS_IQ_FALSE;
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
        handle2->XNR.stAuto.stParaAPI[i].bDbgEn = E_SS_IQ_FALSE;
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

    memcpy(handle1->iq_api20.IQ_YUVGAMA, handle1->iq.IQ_YUVGAMA, sizeof(handle1->iq_api20.IQ_YUVGAMA));
    handle2->YUVGMA.bEnable = E_SS_IQ_FALSE;
    handle2->YUVGMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
    handle2->NRDeSpike.bEnable = E_SS_IQ_FALSE;
    handle2->NRDeSpike.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->NRDeSpike.stManual.stParaAPI.u8BlendRatio = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_NR_COEF);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCenterNeighbor = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_D_11_21_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthMeanStd = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_YP_22_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCornerCross = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_D_31_STEP);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainMeanStd = IQCFG_U8(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD_1);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainCenterNeighbor = IQCFG_U16(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD_2);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffThdCornerCross = IQCFG_U16(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_P_THRD);
    memcpy(handle2->NRDeSpike.stManual.stParaAPI.u16BlendLut, IQCFG_PTR(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_BLEND_OUT), sizeof(handle2->NRDeSpike.stManual.stParaAPI.u16BlendLut));
    memcpy(handle2->NRDeSpike.stManual.stParaAPI.u8StrengthByY, IQCFG_PTR(handle1->iq_sub.IQ_SpikeNR, IQ_SpikeNR_Y_LUT), sizeof(handle2->NRDeSpike.stManual.stParaAPI.u8StrengthByY));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8BlendRatio = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_NR_COEF);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthCenterNeighbor = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_D_11_21_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthMeanStd = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_YP_22_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthCornerCross = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_D_31_STEP);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffGainMeanStd = IQCFG_U8(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_1);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffGainCenterNeighbor = IQCFG_U16(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD_2);
        handle2->NRDeSpike.stAuto.stParaAPI[i].u8DiffThdCornerCross = IQCFG_U16(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_P_THRD);
        memcpy(handle2->NRDeSpike.stAuto.stParaAPI[i].u16BlendLut, IQCFG_PTR(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_BLEND_OUT), sizeof(handle2->NRDeSpike.stAuto.stParaAPI[i].u16BlendLut));
        memcpy(handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthByY, IQCFG_PTR(handle1->iq.IQ_SpikeNR[i], IQ_SpikeNR_Y_LUT), sizeof(handle2->NRDeSpike.stAuto.stParaAPI[i].u8StrengthByY));
    }

    memcpy(handle1->iq_api20.IQ_CCM, handle1->iq.IQ_CCM, sizeof(handle1->iq_api20.IQ_CCM));
    handle2->CCM.bEnable = E_SS_IQ_FALSE;
    handle2->CCM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (j = 0; j < 9; j++)
    {
        handle2->CCM.stManual.u16CCM[j + j / 3] = IQCFG_U16A(handle1->iq.IQ_CCM[2], IQ_CCM_COEFF, j);
    }
    handle2->CCM.stManual.u8CCMSat = 100;
    handle2->CCM.stAuto.bISOActEn = E_SS_IQ_FALSE;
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
    handle2->SAT.bEnable = E_SS_IQ_FALSE;
    handle2->SAT.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
    handle2->OBC.bEnable = E_SS_IQ_FALSE;
    handle2->OBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
    handle2->OBC_P1.bEnable = E_SS_IQ_FALSE;
    handle2->OBC_P1.enOpType = E_SS_IQ_OP_TYP_AUTO;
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

    handle2->FCOLOR.bEnable = E_SS_IQ_FALSE;
    handle2->FCOLOR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->FCOLOR.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DBG_MODE);
    handle2->FCOLOR.stManual.stParaAPI.u8ColorSpaceSel = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_COLOR_SPACE_SEL);
    handle2->FCOLOR.stManual.stParaAPI.u8Preserve = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_PRESERVE);
    handle2->FCOLOR.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_DM, IQ_DM_DEMOIRE_STR);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->FCOLOR.stAuto.stParaAPI[i].bDbgEn = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DBG_MODE);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8ColorSpaceSel = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_COLOR_SPACE_SEL);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8Preserve = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_PRESERVE);
        handle2->FCOLOR.stAuto.stParaAPI[i].u8Strength = IQCFG_U8(handle1->iq.IQ_DM[i], IQ_DM_DEMOIRE_STR);
    }

    memcpy(handle1->iq_api20.IQ_ANTICT, handle1->iq.IQ_ANTICT, sizeof(handle1->iq_api20.IQ_ANTICT));
    handle2->CR.bEnable = E_SS_IQ_FALSE;
    handle2->CR.enOpType = E_SS_IQ_OP_TYP_AUTO;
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

    handle2->BRI.bEnable = E_SS_IQ_FALSE;
    handle2->BRI.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->BRI.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->BRI.stAuto.stParaAPI[i].u32Lev = 50;
    }

    handle2->LIG.bEnable = E_SS_IQ_FALSE;
    handle2->LIG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->LIG.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->LIG.stAuto.stParaAPI[i].u32Lev = 50;
    }

    handle2->CST.bEnable = E_SS_IQ_FALSE;
    handle2->CST.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->CST.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->CST.stAuto.stParaAPI[i].u32Lev = 50;
    }

    memcpy(handle1->iq_api20.IQ_GAMA_C2A_ISP, handle1->iq.IQ_GAMA_C2A_ISP, sizeof(handle1->iq_api20.IQ_GAMA_C2A_ISP));
    handle2->GMA.bEnable = E_SS_IQ_FALSE;
    handle2->GMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
        handle2->ADAPT_GMA.bEnable = E_SS_IQ_FALSE;
        handle2->ADAPT_GMA.u16BTGamma[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
        handle2->ADAPT_GMA.u16DTGamma[j] = IQCFG_U16A(handle1->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
    }

    handle2->CTG.bEnable = E_SS_IQ_FALSE;
    handle2->CTG_Flag.uEnable_pre = 0;
    handle2->CTG_Flag.uGrayToColor = 0;
    handle2->CTG_Flag.uColorToGray = 0;
    handle2->CTG_Flag.uKeepColor = 1;
    handle2->CTG_Flag.uKeepGray = 0;

    memcpy(handle1->iq_api20.IQ_GNR, handle1->iq.IQ_GNR, sizeof(handle1->iq_api20.IQ_GNR));
    handle2->GNR.bEnable = E_SS_IQ_FALSE;
    handle2->GNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->GNR.stManual.stParaAPI.u8HotPixCnt = IQ_MAX(12 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_DFT_LCNT), 0);
    handle2->GNR.stManual.stParaAPI.u8DarkPixCnt = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_DFT_DCNT);
    memcpy(handle2->GNR.stManual.stParaAPI.u8HotPix, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_DFT_LTH), sizeof(handle2->GNR.stManual.stParaAPI.u8HotPix));
    memcpy(handle2->GNR.stManual.stParaAPI.u8DarkPix, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_DFT_DTH), sizeof(handle2->GNR.stManual.stParaAPI.u8DarkPix));
    handle2->GNR.stManual.stParaAPI.u8DbgMode = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGE_DBG_EN);
    memcpy(handle2->GNR.stManual.stParaAPI.u16EdgeThByLuma, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGT), sizeof(handle2->GNR.stManual.stParaAPI.u16EdgeThByLuma));
    memcpy(handle2->GNR.stManual.stParaAPI.u8LumaSft, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_LUMA_DIST), sizeof(handle2->GNR.stManual.stParaAPI.u8LumaSft));
    memcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGT_BY_MOT_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot));
    memcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot1, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_EDGT_BY_MOT_LUT1), sizeof(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot1));
    handle2->GNR.stManual.stParaAPI.u8SF1_str = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO_STR), 0);
    handle2->GNR.stManual.stParaAPI.u8SF2_str = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO_STR + 1), 0);
    handle2->GNR.stManual.stParaAPI.u8SF3_KerStr = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMOX);
    memcpy(handle2->GNR.stManual.stParaAPI.u8SF3_KerWei, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_SMOW), sizeof(handle2->GNR.stManual.stParaAPI.u8SF3_KerWei));
    for (j = 0; j < 8; j++)
    {
        handle2->GNR.stManual.stParaAPI.u8SF3_StrByLuma[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO_STR_BY_LUMA_LUT + j), 0);
    }
    for (j = 0; j < 16; j++)
    {
        handle2->GNR.stManual.stParaAPI.u8SF3_StrByMot[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO_STR_BY_MOT_LUT + j), 0);
    }
    for (j = 0; j < 24; j++)
    {
        handle2->GNR.stManual.stParaAPI.u8SF3_StrByHue[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_HUE_LUT + j), 0);
    }
    handle2->GNR.stManual.stParaAPI.u8SF3_StrByHue_SatTh[0] = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_SAT_TH);
    handle2->GNR.stManual.stParaAPI.u8SF3_StrByHue_SatTh[1] = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_STR_BY_SAT_TH + 1);
    memcpy(handle2->GNR.stManual.stParaAPI.u8SF3_StrByRadius_Sft, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_DIST_SFT_X), sizeof(handle2->GNR.stManual.stParaAPI.u8SF3_StrByRadius_Sft));
    for (j = 0; j < 6; j++)
    {
        handle2->GNR.stManual.stParaAPI.u8SF3_StrByRadius[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_DIST_LUT_Y + j), 0);
    }
    handle2->GNR.stManual.stParaAPI.u8SF4_KerStr = IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO1X);
    memcpy(handle2->GNR.stManual.stParaAPI.u8SF4_KerWei, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO1W), sizeof(handle2->GNR.stManual.stParaAPI.u8SF4_KerWei));
    for (j = 0; j < 16; j++)
    {
        handle2->GNR.stManual.stParaAPI.u8SF4_StrByMot[j] = IQ_MAX(6 - IQCFG_U8(handle1->iq_sub.IQ_GNR, IQ_GNR_SMO1_STR_BY_MOT_LUT + j), 0);
    }
    handle2->GNR.stManual.stParaAPI.u16Strength[0] = IQCFG_U16(handle1->iq_sub.IQ_GNR, IQ_GNR_NRSTR);
    handle2->GNR.stManual.stParaAPI.u16Strength[1] = IQCFG_U16(handle1->iq_sub.IQ_GNR, IQ_GNR_NRSTR + 2);
    memcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByMot, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_NRSTR_BY_MOT_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8StrengthByMot));
    memcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByLuma, IQCFG_PTR(handle1->iq_sub.IQ_GNR, IQ_GNR_NRSTR_BY_LUMA_LUT), sizeof(handle2->GNR.stManual.stParaAPI.u8StrengthByLuma));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->GNR.stAuto.stParaAPI[i].u8HotPixCnt = IQ_MAX(12 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_DFT_LCNT), 0);
        handle2->GNR.stAuto.stParaAPI[i].u8DarkPixCnt = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_DFT_DCNT);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8HotPix, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_DFT_LTH), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8HotPix));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8DarkPix, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_DFT_DTH), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8DarkPix));
        handle2->GNR.stAuto.stParaAPI[i].u8DbgMode = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_EDGE_DBG_EN);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u16EdgeThByLuma, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_EDGT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u16EdgeThByLuma));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8LumaSft, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_LUMA_DIST), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8LumaSft));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8EdgeThByMot, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8EdgeThByMot));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8EdgeThByMot1, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT1), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8EdgeThByMot1));
        handle2->GNR.stAuto.stParaAPI[i].u8SF1_str = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO_STR), 0);
        handle2->GNR.stAuto.stParaAPI[i].u8SF2_str = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO_STR + 1), 0);
        handle2->GNR.stAuto.stParaAPI[i].u8SF3_KerStr = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMOX);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8SF3_KerWei, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_SMOW), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8SF3_KerWei));
        for (j = 0; j < 8; j++)
        {
            handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByLuma[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO_STR_BY_LUMA_LUT + j), 0);
        }
        for (j = 0; j < 16; j++)
        {
            handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByMot[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO_STR_BY_MOT_LUT + j), 0);
        }
        for (j = 0; j < 24; j++)
        {
            handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByHue[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_HUE_LUT + j), 0);
        }
        handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByHue_SatTh[0] = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH);
        handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByHue_SatTh[1] = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH + 1);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByRadius_Sft, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_DIST_SFT_X), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByRadius_Sft));
        for (j = 0; j < 6; j++)
        {
            handle2->GNR.stAuto.stParaAPI[i].u8SF3_StrByRadius[j] = IQ_MAX(128 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_DIST_LUT_Y + j), 0);
        }
        handle2->GNR.stAuto.stParaAPI[i].u8SF4_KerStr = IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO1X);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8SF4_KerWei, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_SMO1W), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8SF4_KerWei));
        for (j = 0; j < 16; j++)
        {
            handle2->GNR.stAuto.stParaAPI[i].u8SF4_StrByMot[j] = IQ_MAX(6 - IQCFG_U8(handle1->iq.IQ_GNR[i], IQ_GNR_SMO1_STR_BY_MOT_LUT + j), 0);
        }
        handle2->GNR.stAuto.stParaAPI[i].u16Strength[0] = IQCFG_U16(handle1->iq.IQ_GNR[i], IQ_GNR_NRSTR);
        handle2->GNR.stAuto.stParaAPI[i].u16Strength[1] = IQCFG_U16(handle1->iq.IQ_GNR[i], IQ_GNR_NRSTR + 2);
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByMot, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_NRSTR_BY_MOT_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByMot));
        memcpy(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByLuma, IQCFG_PTR(handle1->iq.IQ_GNR[i], IQ_GNR_NRSTR_BY_LUMA_LUT), sizeof(handle2->GNR.stAuto.stParaAPI[i].u8StrengthByLuma));
    }

    memcpy(handle1->iq_api20.IQ_HSV, handle1->iq.IQ_HSV, sizeof(handle1->iq_api20.IQ_HSV));
    handle2->HSV.bEnable = E_SS_IQ_FALSE;
    handle2->HSV.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (j = 0; j < 36; j++)
    {
        handle2->HSV.stManual.stParaAPI.s16HueByHueLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_HUE_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.u16SatByHueLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_HUE_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.s16YByHueLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_HUE_TABLE_X, j);
    }
    for (j = 0; j < 9; j++)
    {
        handle2->HSV.stManual.stParaAPI.u16HueBySatLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_SAT_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.s16SatBySatLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SAT_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.s16SatBySYLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SY_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.u16YBySatLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_SAT_TABLE_X + j);
    }
    for (j = 0; j < 9; j++)
    {
        handle2->HSV.stManual.stParaAPI.u16HueByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_LIG_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.u16SatByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_LIG_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.u16YByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_LIG_TABLE_X + j);
    }
    for (j = 0; j < 36; j++)
    {
        handle2->HSV.stManual.stParaAPI.s16HueByHueLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_HUE_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.u16SatByHueLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_HUE_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.s16YByHueLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_HUE_TABLE_X, j);
    }
    for (j = 0; j < 9; j++)
    {
        handle2->HSV.stManual.stParaAPI.u16HueBySatLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_SAT_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.s16SatBySatLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SAT_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.s16SatBySYLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SY_TABLE_X, j);
        handle2->HSV.stManual.stParaAPI.u16YBySatLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_SAT_TABLE_X + j);
    }
    for (j = 0; j < 9; j++)
    {
        handle2->HSV.stManual.stParaAPI.u16HueByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_LIG_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.u16SatByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_LIG_TABLE_X + j);
        handle2->HSV.stManual.stParaAPI.u16YByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_LIG_TABLE_X + j);
    }
    handle2->HSV.stManual.stParaAPI.bVibranceEn = E_SS_IQ_FALSE;
    handle2->HSV.stManual.stParaAPI.u16GrayProtectTh = IQCFG_U16(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_GP_TH);
    handle2->HSV.stManual.stParaAPI.u8GrayProtectStrength = 63 - IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_GP_SLOPE);
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 36; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].s16HueByHueLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_HUE_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].u16SatByHueLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_HUE_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].s16YByHueLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_HUE_TABLE_X, j);
        }
        for (j = 0; j < 9; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].u16HueBySatLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_SAT_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].s16SatBySatLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SAT_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].s16SatBySYLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SY_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].u16YBySatLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_SAT_TABLE_X + j);
        }
        for (j = 0; j < 9; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].u16HueByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_LIG_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].u16SatByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_LIG_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].u16YByYLut[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_LIG_TABLE_X + j);
        }
        for (j = 0; j < 36; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].s16HueByHueLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_HUE_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].u16SatByHueLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_HUE_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].s16YByHueLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_HUE_TABLE_X, j);
        }
        for (j = 0; j < 9; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].u16HueBySatLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_SAT_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].s16SatBySatLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SAT_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].s16SatBySYLut_ByIso[j] = IQCFG_U16A(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_SY_TABLE_X, j);
            handle2->HSV.stAuto.stParaAPI[i].u16YBySatLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_SAT_TABLE_X + j);
        }
        for (j = 0; j < 9; j++)
        {
            handle2->HSV.stAuto.stParaAPI[i].u16HueByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_HUE_BY_LIG_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].u16SatByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_SAT_BY_LIG_TABLE_X + j);
            handle2->HSV.stAuto.stParaAPI[i].u16YByYLut_ByIso[j] = IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_BY_LIG_TABLE_X + j);
        }
        handle2->HSV.stAuto.stParaAPI[i].bVibranceEn = E_SS_IQ_FALSE;
        handle2->HSV.stAuto.stParaAPI[i].u16GrayProtectTh = IQCFG_U16(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_GP_TH);
        handle2->HSV.stAuto.stParaAPI[i].u8GrayProtectStrength = 63 - IQCFG_U8(handle1->iq_sub.IQ_HSV, IQ_HSV_LIG_GP_SLOPE);
    }

    memcpy(handle1->iq_api20.IQ_YEE, handle1->iq.IQ_YEE, sizeof(handle1->iq_api20.IQ_YEE));
    handle2->SHP.bEnable = E_SS_IQ_FALSE;
    handle2->SHP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    {
        MS_U16 u16ShiftByYBase[16] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
        MS_U16 u16DerShiftByY[9];

        memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
        for (j = 1; j < 9; j++)
        {
            if (j == 1)
            {
                u16DerShiftByY[j] = u16ShiftByYBase[IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_SFT_X)];
            }
            else
            {
                u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_SFT_X + j - 1)] + u16DerShiftByY[j - 1], 0xFFFF);
            }
        }
        handle2->SHP.stManual.stParaAPI.u8SharpnessUD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_H_ALL_GAIN);
        handle2->SHP.stManual.stParaAPI.u8SharpnessUD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_M_ALL_GAIN);
        handle2->SHP.stManual.stParaAPI.u8SharpnessUD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ML_ALL_GAIN);
        handle2->SHP.stManual.stParaAPI.u8SharpnessD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_H_DIR_GAIN);
        handle2->SHP.stManual.stParaAPI.u8SharpnessD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_M_DIR_GAIN);
        handle2->SHP.stManual.stParaAPI.u8SharpnessD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ML_DIR_GAIN);
        handle2->SHP.stManual.stParaAPI.u8PreCorUD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_H_COR1_ALL);
        handle2->SHP.stManual.stParaAPI.u8PreCorUD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_M_COR1_ALL);
        handle2->SHP.stManual.stParaAPI.u8PreCorUD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ML_COR1_ALL);
        handle2->SHP.stManual.stParaAPI.u8PreCorD[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_H_COR1_DIR);
        handle2->SHP.stManual.stParaAPI.u8PreCorD[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_M_COR1_DIR);
        handle2->SHP.stManual.stParaAPI.u8PreCorD[2] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_ML_COR1_DIR);
        handle2->SHP.stManual.stParaAPI.u8FilterSel = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_STATE_SEL);
        handle2->SHP.stManual.stParaAPI.u8StateByGain[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DA_STATE_GAIN);
        handle2->SHP.stManual.stParaAPI.u8StateByOffset[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DA_STATE_COR);
        handle2->SHP.stManual.stParaAPI.u8StateByGain[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_STATE_GAIN);
        handle2->SHP.stManual.stParaAPI.u8StateByOffset[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_STATE_COR);
        memcpy(handle2->SHP.stManual.stParaAPI.u8StdvByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_Y), sizeof(handle2->SHP.stManual.stParaAPI.u8StdvByY));
        memcpy(handle2->SHP.stManual.stParaAPI.u8StdvByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u8StdvByMot));
        handle2->SHP.stManual.stParaAPI.u16UDWeiByState[0] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_ALL_S);
        handle2->SHP.stManual.stParaAPI.u16UDWeiByState[1] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_ALL_S + 2);
        handle2->SHP.stManual.stParaAPI.u16UDWeiByState[2] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_ALL_M);
        handle2->SHP.stManual.stParaAPI.u16UDWeiByState[3] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_ALL_M + 2);
        handle2->SHP.stManual.stParaAPI.u16DWeiByState[0] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_DIR_S);
        handle2->SHP.stManual.stParaAPI.u16DWeiByState[1] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_DIR_S + 2);
        handle2->SHP.stManual.stParaAPI.u16DWeiByState[2] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_DIR_M);
        handle2->SHP.stManual.stParaAPI.u16DWeiByState[3] = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_DIR_M + 2);
        memcpy(handle2->SHP.stManual.stParaAPI.u16UDWeiByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_MOT_ALL), sizeof(handle2->SHP.stManual.stParaAPI.u16UDWeiByMot));
        memcpy(handle2->SHP.stManual.stParaAPI.u16DWeiByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_FREQ_WEI_MOT_DIR), sizeof(handle2->SHP.stManual.stParaAPI.u16DWeiByMot));
        memcpy(handle2->SHP.stManual.stParaAPI.u8UDGainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN_A), sizeof(handle2->SHP.stManual.stParaAPI.u8UDGainByStd));
        memcpy(handle2->SHP.stManual.stParaAPI.u8DGainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN_D), sizeof(handle2->SHP.stManual.stParaAPI.u8DGainByStd));
        memcpy(handle2->SHP.stManual.stParaAPI.u16UDEdgeKillLutUp, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_P_A), sizeof(handle2->SHP.stManual.stParaAPI.u16UDEdgeKillLutUp));
        memcpy(handle2->SHP.stManual.stParaAPI.u16DEdgeKillLutUp, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_P_D), sizeof(handle2->SHP.stManual.stParaAPI.u16DEdgeKillLutUp));
        for (j = 0; j < 7; j++)
        {
            handle2->SHP.stManual.stParaAPI.u16UDEdgeKillLutDown[j] = -IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_N_A, j);
            handle2->SHP.stManual.stParaAPI.u16DEdgeKillLutDown[j] = -IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_ETC_N_D, j);
        }
        memcpy(handle2->SHP.stManual.stParaAPI.u16DRatioByState, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_LABELE_WEI_STR), sizeof(handle2->SHP.stManual.stParaAPI.u16DRatioByState));
        handle2->SHP.stManual.stParaAPI.u16EdgeGain = IQCFG_U16(handle1->iq_sub.IQ_YEE, IQ_YEE_EDGE_GAIN);
        memcpy(handle2->SHP.stManual.stParaAPI.u8GainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8GainByStd));
        memcpy(handle2->SHP.stManual.stParaAPI.u8GainByStdSft, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_STDV_GAIN_SFT_X), sizeof(handle2->SHP.stManual.stParaAPI.u8GainByStdSft));
        memcpy(handle2->SHP.stManual.stParaAPI.u8CorByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_COR_P), sizeof(handle2->SHP.stManual.stParaAPI.u8CorByY));
        memcpy(handle2->SHP.stManual.stParaAPI.u8SclByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_SCALE_P), sizeof(handle2->SHP.stManual.stParaAPI.u8SclByY));
        memcpy(handle2->SHP.stManual.stParaAPI.u8GainByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_GAIN_BYMOT), sizeof(handle2->SHP.stManual.stParaAPI.u8GainByMot));
        handle2->SHP.stManual.stParaAPI.u8DerRmNRCnt[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_YMIN_IDX);
        handle2->SHP.stManual.stParaAPI.u8DerRmNRCnt[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_YMAX_IDX);
        memcpy(handle2->SHP.stManual.stParaAPI.u8DerOverShootGain, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_PGAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8DerOverShootGain));
        memcpy(handle2->SHP.stManual.stParaAPI.u8DerUnderShootGain, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_NGAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8DerUnderShootGain));
        memcpy(handle2->SHP.stManual.stParaAPI.u8DerGainByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_MOT), sizeof(handle2->SHP.stManual.stParaAPI.u8DerGainByMot));
        for (j = 0; j < 9; j++)
        {
            handle2->SHP.stManual.stParaAPI.u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_UB, j) - u16DerShiftByY[j], 0, 2047);
            handle2->SHP.stManual.stParaAPI.u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16DerShiftByY[j] - IQCFG_U16A(handle1->iq_sub.IQ_YEE, IQ_YEE_DERING_LB, j), 0, 2047);
        }
        memcpy(handle2->SHP.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_ADJBYHUE), sizeof(handle2->SHP.stManual.stParaAPI.u8StrengthByHue));
        memcpy(handle2->SHP.stManual.stParaAPI.u8StrengthBySat, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_SAT_TH), sizeof(handle2->SHP.stManual.stParaAPI.u8StrengthBySat));
        handle2->SHP.stManual.stParaAPI.u8BranchStrength = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_BRANCH_STR);
        memcpy(handle2->SHP.stManual.stParaAPI.u8BranchGainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_BRANCH_STDV_GAIN), sizeof(handle2->SHP.stManual.stParaAPI.u8BranchGainByStd));
        handle2->SHP.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_YEE, IQ_YEE_EE_DBG_EN);
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
            for (j = 1; j < 9; j++)
            {
                if (j == 1)
                {
                    u16DerShiftByY[j] = u16ShiftByYBase[IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_SFT_X)];
                }
                else
                {
                    u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_SFT_X + j - 1)] + u16DerShiftByY[j - 1], 0xFFFF);
                }
            }
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_H_ALL_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_M_ALL_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessUD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ML_ALL_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_H_DIR_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_M_DIR_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8SharpnessD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ML_DIR_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_H_COR1_ALL);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_M_COR1_ALL);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorUD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ML_COR1_ALL);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_H_COR1_DIR);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_M_COR1_DIR);
            handle2->SHP.stAuto.stParaAPI[i].u8PreCorD[2] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_ML_COR1_DIR);
            handle2->SHP.stAuto.stParaAPI[i].u8FilterSel = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_STATE_SEL);
            handle2->SHP.stAuto.stParaAPI[i].u8StateByGain[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DA_STATE_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8StateByOffset[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DA_STATE_COR);
            handle2->SHP.stAuto.stParaAPI[i].u8StateByGain[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_STATE_GAIN);
            handle2->SHP.stAuto.stParaAPI[i].u8StateByOffset[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_STATE_COR);
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StdvByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_Y), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StdvByY));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StdvByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StdvByMot));
            handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByState[0] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_S);
            handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByState[1] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_S + 2);
            handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByState[2] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_M);
            handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByState[3] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_M + 2);
            handle2->SHP.stAuto.stParaAPI[i].u16DWeiByState[0] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_S);
            handle2->SHP.stAuto.stParaAPI[i].u16DWeiByState[1] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_S + 2);
            handle2->SHP.stAuto.stParaAPI[i].u16DWeiByState[2] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_M);
            handle2->SHP.stAuto.stParaAPI[i].u16DWeiByState[3] = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_M + 2);
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_ALL), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16UDWeiByMot));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u16DWeiByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_DIR), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16DWeiByMot));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8UDGainByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN_A), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8UDGainByStd));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8DGainByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN_D), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8DGainByStd));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u16UDEdgeKillLutUp, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_P_A), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16UDEdgeKillLutUp));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u16DEdgeKillLutUp, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_P_D), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16DEdgeKillLutUp));
            for (j = 0; j < 7; j++)
            {
                handle2->SHP.stAuto.stParaAPI[i].u16UDEdgeKillLutDown[j] = -IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_N_A, j);
                handle2->SHP.stAuto.stParaAPI[i].u16DEdgeKillLutDown[j] = -IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_ETC_N_D, j);
            }
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u16DRatioByState, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_LABELE_WEI_STR), sizeof(handle2->SHP.stAuto.stParaAPI[i].u16DRatioByState));
            handle2->SHP.stAuto.stParaAPI[i].u16EdgeGain = IQCFG_U16(handle1->iq.IQ_YEE[i], IQ_YEE_EDGE_GAIN);
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8GainByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8GainByStd));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8GainByStdSft, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_STDV_GAIN_SFT_X), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8GainByStdSft));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8CorByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_COR_P), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8CorByY));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8SclByY, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_SCALE_P), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8SclByY));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8GainByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8GainByMot));
            handle2->SHP.stAuto.stParaAPI[i].u8DerRmNRCnt[0] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_YMIN_IDX);
            handle2->SHP.stAuto.stParaAPI[i].u8DerRmNRCnt[1] = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_YMAX_IDX);
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8DerOverShootGain, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_PGAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8DerOverShootGain));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8DerUnderShootGain, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_NGAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8DerUnderShootGain));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8DerGainByMot, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_MOT), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                handle2->SHP.stAuto.stParaAPI[i].u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_UB, j) - u16DerShiftByY[j], 0, 2047);
                handle2->SHP.stAuto.stParaAPI[i].u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16DerShiftByY[j] - IQCFG_U16A(handle1->iq.IQ_YEE[i], IQ_YEE_DERING_LB, j), 0, 2047);
            }
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StrengthByHue, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_EE_ADJBYHUE), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StrengthByHue));
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8StrengthBySat, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_EE_SAT_TH), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8StrengthBySat));
            handle2->SHP.stAuto.stParaAPI[i].u8BranchStrength = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_EE_BRANCH_STR);
            memcpy(handle2->SHP.stAuto.stParaAPI[i].u8BranchGainByStd, IQCFG_PTR(handle1->iq.IQ_YEE[i], IQ_YEE_EE_BRANCH_STDV_GAIN), sizeof(handle2->SHP.stAuto.stParaAPI[i].u8BranchGainByStd));
            handle2->SHP.stAuto.stParaAPI[i].bDbgEn = IQCFG_U8(handle1->iq.IQ_YEE[i], IQ_YEE_EE_DBG_EN);
        }
    }

    memcpy(handle1->iq_api20.IQ_YEE1, handle1->iq.IQ_YEE1, sizeof(handle1->iq_api20.IQ_YEE1));
    handle2->SHP_EX.bEnable = E_SS_IQ_FALSE;
    handle2->SHP_EX.enOpType = E_SS_IQ_OP_TYP_AUTO;
    {
        MS_U16 u16ShiftByYBase[16] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
        MS_U16 u16DerShiftByY[9];

        memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
        for (j = 1; j < 9; j++)
        {
            if (j == 1)
            {
                u16DerShiftByY[j] = u16ShiftByYBase[IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_SFT_X)];
            }
            else
            {
                u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_SFT_X + j - 1)] + u16DerShiftByY[j - 1], 0xFFFF);
            }
        }
        handle2->SHP_EX.stManual.stParaAPI.u8Sharpness[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_H_ALL_GAIN);
        handle2->SHP_EX.stManual.stParaAPI.u8Sharpness[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_M_ALL_GAIN);
        handle2->SHP_EX.stManual.stParaAPI.u8PreCor[0] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_H_COR1_ALL);
        handle2->SHP_EX.stManual.stParaAPI.u8PreCor[1] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_M_COR1_ALL);
        handle2->SHP_EX.stManual.stParaAPI.u8StateByGain = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_STATE_GAIN);
        handle2->SHP_EX.stManual.stParaAPI.u8StateByOffset = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_STATE_COR);
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StdvByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_STDV_Y), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StdvByY));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StdvByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_STDV_GAIN_MOT), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StdvByMot));
        handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[0] = IQCFG_U16(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_WEI_ALL_S);
        handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[1] = IQCFG_U16(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_WEI_ALL_S + 2);
        handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[2] = IQCFG_U16(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_WEI_ALL_M);
        handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[3] = IQCFG_U16(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_WEI_ALL_M + 2);
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u16WeiByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_FREQ_WEI_MOT_ALL), sizeof(handle2->SHP_EX.stManual.stParaAPI.u16WeiByMot));
        handle2->SHP_EX.stManual.stParaAPI.u16EdgeGain = IQCFG_U16(handle1->iq_sub.IQ_YEE1, IQ_YEE1_EDGE_GAIN);
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByStd, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_STDV_GAIN), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8GainByStd));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByStdSft, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_STDV_GAIN_SFT_X), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8GainByStdSft));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8CorByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_COR_P), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8CorByY));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8SclByY, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_SCALE_P), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8SclByY));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_GAIN_BYMOT), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8GainByMot));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerOverShootGain, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_PGAIN), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8DerOverShootGain));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerUnderShootGain, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_NGAIN), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8DerUnderShootGain));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerGainByMot, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_MOT), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8DerGainByMot));
        for (j = 0; j < 9; j++)
        {
            handle2->SHP_EX.stManual.stParaAPI.u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_UB, j) - u16DerShiftByY[j], 0, 2047);
            handle2->SHP_EX.stManual.stParaAPI.u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16DerShiftByY[j] - IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_DERING_LB, j), 0, 2047);
        }
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthByHue, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_EE_ADJBYHUE), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StrengthByHue));
        memcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthBySat, IQCFG_PTR(handle1->iq_sub.IQ_YEE1, IQ_YEE1_EE_SAT_TH), sizeof(handle2->SHP_EX.stManual.stParaAPI.u8StrengthBySat));
        handle2->SHP_EX.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_EE_DBG_EN);
        for (i = 0; i < ISO_INDMAX; i++)
        {
            memset(u16DerShiftByY, 0, sizeof(u16DerShiftByY));
            for (j = 1; j < 9; j++)
            {
                if (j == 1)
                {
                    u16DerShiftByY[j] = u16ShiftByYBase[IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_SFT_X)];
                }
                else
                {
                    u16DerShiftByY[j] = IQ_MIN(u16ShiftByYBase[IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_SFT_X + j - 1)] + u16DerShiftByY[j - 1], 0xFFFF);
                }
            }
            handle2->SHP_EX.stAuto.stParaAPI[i].u8Sharpness[0] = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_H_ALL_GAIN);
            handle2->SHP_EX.stAuto.stParaAPI[i].u8Sharpness[1] = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_M_ALL_GAIN);
            handle2->SHP_EX.stAuto.stParaAPI[i].u8PreCor[0] = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_H_COR1_ALL);
            handle2->SHP_EX.stAuto.stParaAPI[i].u8PreCor[1] = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_M_COR1_ALL);
            handle2->SHP_EX.stAuto.stParaAPI[i].u8StateByGain = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_GAIN);
            handle2->SHP_EX.stAuto.stParaAPI[i].u8StateByOffset = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_COR);
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StdvByY, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_STDV_Y), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StdvByY));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StdvByMot, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_STDV_GAIN_MOT), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StdvByMot));
            handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByState[0] = IQCFG_U16(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_S);
            handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByState[1] = IQCFG_U16(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_S + 2);
            handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByState[2] = IQCFG_U16(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_M);
            handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByState[3] = IQCFG_U16(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_M + 2);
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByMot, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_MOT_ALL), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u16WeiByMot));
            handle2->SHP_EX.stAuto.stParaAPI[i].u16EdgeGain = IQCFG_U16(handle1->iq.IQ_YEE1[i], IQ_YEE1_EDGE_GAIN);
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStd, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_STDV_GAIN), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStd));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_STDV_GAIN_SFT_X), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByStdSft));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8CorByY, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_COR_P), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8CorByY));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8SclByY, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_SCALE_P), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8SclByY));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByMot, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_GAIN_BYMOT), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8GainByMot));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerOverShootGain, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_PGAIN), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerOverShootGain));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerUnderShootGain, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_NGAIN), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerUnderShootGain));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerGainByMot, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_MOT), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8DerGainByMot));
            for (j = 0; j < 9; j++)
            {
                handle2->SHP_EX.stAuto.stParaAPI[i].u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_UB, j) - u16DerShiftByY[j], 0, 2047);
                handle2->SHP_EX.stAuto.stParaAPI[i].u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16DerShiftByY[j] - IQCFG_U16A(handle1->iq.IQ_YEE1[i], IQ_YEE1_DERING_LB, j), 0, 2047);
            }
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_EE_ADJBYHUE), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthByHue));
            memcpy(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat, IQCFG_PTR(handle1->iq.IQ_YEE1[i], IQ_YEE1_EE_SAT_TH), sizeof(handle2->SHP_EX.stAuto.stParaAPI[i].u8StrengthBySat));
            handle2->SHP_EX.stAuto.stParaAPI[i].bDbgEn = IQCFG_U8(handle1->iq.IQ_YEE1[i], IQ_YEE1_EE_DBG_EN);
        }
    }

    memcpy(handle1->iq_api20.IQ_DARK_SHADING, handle1->iq.IQ_DARK_SHADING, sizeof(handle1->iq_api20.IQ_DARK_SHADING));
    handle2->DARK_SHADING.bEnable = E_SS_IQ_FALSE;
    handle2->DARK_SHADING.stManual.stParaAPI.u16Radius = IQCFG_U16(handle1->iq_sub.IQ_DARK_SHADING, IQ_DARK_SHADING_RADIUS);
    handle2->DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary = IQCFG_U8(handle1->iq_sub.IQ_DARK_SHADING, IQ_DARK_SHADING_BLEND_R);

    memcpy(handle1->iq_api20.IQ_DPC, handle1->iq.IQ_DPC, sizeof(handle1->iq_api20.IQ_DPC));
    handle2->DPC.bEnable = E_SS_IQ_FALSE;
    handle2->DPC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DPC.stManual.stParaAPI.bHotPixEn = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_LIGHT_EN);
    handle2->DPC.stManual.stParaAPI.bDarkPixEn = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_DARK_EN);
    handle2->DPC.stManual.stParaAPI.u16HotPixCompSlpoe = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_COLOR_RATIO_LR) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DarkPixCompSlpoe = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_COLOR_RATIO_DR) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DPCTH = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_TH_R) >> 4;
    handle2->DPC.stManual.stParaAPI.bBlendEn = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_BLEND_EN);
    for (j = 0; j < 5; j++)
    {
        handle2->DPC.stManual.stParaAPI.u16DiffLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_THR_LUT_OUT, j);
        handle2->DPC.stManual.stParaAPI.u16YLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_Y_LUT_OUT, j);
    }
    handle2->DPC.stManual.stParaAPI.u16DiffLut[5] = 1024;
    handle2->DPC.stManual.stParaAPI.u16YLut[5] = 200;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DPC.stAuto.stParaAPI[i].bHotPixEn = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_LIGHT_EN);
        handle2->DPC.stAuto.stParaAPI[i].bDarkPixEn = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_DARK_EN);
        handle2->DPC.stAuto.stParaAPI[i].u16HotPixCompSlpoe = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LR) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].u16DarkPixCompSlpoe = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DR) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].u16DPCTH = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_TH_R) >> 4;
        handle2->DPC.stAuto.stParaAPI[i].bBlendEn = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_BLEND_EN);
        for (j = 0; j < 5; j++)
        {
            handle2->DPC.stAuto.stParaAPI[i].u16DiffLut[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_THR_LUT_OUT, j);
            handle2->DPC.stAuto.stParaAPI[i].u16YLut[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_Y_LUT_OUT, j);
        }
        handle2->DPC.stAuto.stParaAPI[i].u16DiffLut[5] = 1024;
        handle2->DPC.stAuto.stParaAPI[i].u16YLut[5] = 200;
    }

    handle2->DPC_CLUSTER.bEnable = E_SS_IQ_FALSE;
    handle2->DPC_CLUSTER.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DPC_CLUSTER.stManual.stParaAPI.bEdgeMode = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_EDGE_MODE);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16NeiDeltaTh = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_NEI_DELTA_TH);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u8NeiSmooth = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_NEI_SMOOTH);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortEn = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0] = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_R_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1] = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_GR_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2] = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_GB_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3] = IQCFG_U16(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_B_EN);
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSort1x3ModeEn = IQCFG_U8(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_1x3_MODE_EN);
    for (j = 0; j < 6; j++)
    {
        handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_L, j);
        handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblD[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_D, j);
        handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblS[j] = IQCFG_U16A(handle1->iq_sub.IQ_DPC, IQ_DPC_SORT_LUMTBL_S, j);
    }
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bEdgeMode = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_EDGE_MODE);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16NeiDeltaTh = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_NEI_DELTA_TH);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u8NeiSmooth = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_NEI_SMOOTH);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortEn = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[0] = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_R_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[1] = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_GR_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[2] = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_GB_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSortRGGBEn[3] = IQCFG_U16(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_B_EN);
        handle2->DPC_CLUSTER.stAuto.stParaAPI[i].bSort1x3ModeEn = IQCFG_U8(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_1x3_MODE_EN);
        for (j = 0; j < 6; j++)
        {
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblL[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_L, j);
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblD[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_D, j);
            handle2->DPC_CLUSTER.stAuto.stParaAPI[i].u16SortLumTblS[j] = IQCFG_U16A(handle1->iq.IQ_DPC[i], IQ_DPC_SORT_LUMTBL_S, j);
        }
    }

    memcpy(handle1->iq_api20.IQ_RGBIR, handle1->iq.IQ_RGBIR, sizeof(handle1->iq_api20.IQ_RGBIR));
    handle2->RGBIR.bEnable = E_SS_IQ_FALSE;
    handle2->RGBIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->RGBIR.stManual.stParaAPI.u8IrPosType = IQCFG_U8(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_MODE4x4);
    handle2->RGBIR.stManual.stParaAPI.bRemovelEn = IQCFG_U8(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFFSET_EN);
    for (j = 0; j < 6; j++)
    {
        handle2->RGBIR.stManual.stParaAPI.u16Ratio_R[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_R_RATIO_BY_Y, j);
        handle2->RGBIR.stManual.stParaAPI.u16Ratio_G[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_G_RATIO_BY_Y, j);
        handle2->RGBIR.stManual.stParaAPI.u16Ratio_B[j] = IQCFG_U16A(handle1->iq_sub.IQ_RGBIR, IQ_RGBIR_OFT_B_RATIO_BY_Y, j);
    }
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->RGBIR.stAuto.stParaAPI[i].u8IrPosType = IQCFG_U8(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_MODE4x4);
        handle2->RGBIR.stAuto.stParaAPI[i].bRemovelEn = IQCFG_U8(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFFSET_EN);
        for (j = 0; j < 6; j++)
        {
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_R[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_R_RATIO_BY_Y, j);
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_G[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_G_RATIO_BY_Y, j);
            handle2->RGBIR.stAuto.stParaAPI[i].u16Ratio_B[j] = IQCFG_U16A(handle1->iq.IQ_RGBIR[i], IQ_RGBIR_OFT_B_RATIO_BY_Y, j);
        }
    }

    memcpy(handle1->iq_api20.IQ_WDRLOC, handle1->iq.IQ_WDRLOC, sizeof(handle1->iq_api20.IQ_WDRLOC));
    handle2->WDR.bEnable = E_SS_IQ_FALSE;
    handle2->WDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance = 0;
    handle2->WDR.stManual.stParaAPI.u8BrightLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8DarkLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8Strength = 0x80;
    handle2->WDR.stManual.stParaAPI.u8DeSatSrcSel = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SAT_SRC);
    handle2->WDR.stManual.stParaAPI.bDeSatCrEn = E_SS_IQ_FALSE;
    for (j = 0; j < 33; j++)
    {
        handle2->WDR.stManual.stParaAPI.u8WDRStrByY[j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_ALPHA_C, j) >> 4;
        handle2->WDR.stManual.stParaAPI.u8DeSatCbLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SAT_CB, j);
        handle2->WDR.stManual.stParaAPI.u8DeSatCrLut[j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SAT_CR, j);
    }
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8BrightLimit = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8DarkLimit = 0;
        handle2->WDR.stAuto.stParaAPI[i].u8Strength = 0x80;
        handle2->WDR.stAuto.stParaAPI[i].u8DeSatSrcSel = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SAT_SRC);
        handle2->WDR.stAuto.stParaAPI[i].bDeSatCrEn = E_SS_IQ_FALSE;
        for (j = 0; j < 33; j++)
        {
            handle2->WDR.stAuto.stParaAPI[i].u8WDRStrByY[j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_C, j) >> 4;
            handle2->WDR.stAuto.stParaAPI[i].u8DeSatCbLut[j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CB, j);
            handle2->WDR.stAuto.stParaAPI[i].u8DeSatCrLut[j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SAT_CR, j);
        }
    }

    handle2->WDR_LTM.bEnable = E_SS_IQ_FALSE;
    handle2->WDR_LTM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDR_LTM.stManual.stParaAPI.u8LocalStr = 0x80;
    handle2->WDR_LTM.stManual.stParaAPI.u8LevelStr = 0xFF;
    handle2->WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr = 0xFF;
    handle2->WDR_LTM.stManual.stParaAPI.u8FineToneMapStr = 0xFF;
    for (j = 0; j < 4; j++)
    {
        handle2->u8LevelDefStr[16][j] = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SYN_L + j);
        handle2->u8CoaseTMDefStr[16][j] = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SYN_C1 + j);
        handle2->u16FineTMDefStr[16][j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SYN_C2, j);
    }
    handle2->WDR_LTM.stManual.stParaAPI.u8CoarseBoxNum = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_BG1_BOXNUM);
    handle2->WDR_LTM.stManual.stParaAPI.u8CoarseFltCoef = 0;
    handle2->WDR_LTM.stManual.stParaAPI.u8FineBoxNum = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_BG2_BOXNUM);
    handle2->WDR_LTM.stManual.stParaAPI.u8FineFltCoef = 0;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8LocalStr = 0x80;
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8LevelStr = 0xFF;
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8CoarseToneMapStr = 0xFF;
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8FineToneMapStr = 0xFF;
        for (j = 0; j < 4; j++)
        {
            handle2->u8LevelDefStr[i][j] = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L + j);
            handle2->u8CoaseTMDefStr[i][j] = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C1 + j);
            handle2->u16FineTMDefStr[i][j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SYN_C2, j);
        }
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8CoarseBoxNum = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_BG1_BOXNUM);
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8CoarseFltCoef = 0;
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8FineBoxNum = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_BG2_BOXNUM);
        handle2->WDR_LTM.stAuto.stParaAPI[i].u8FineFltCoef = 0;
    }

    handle2->WDR_NR.bEnable = E_SS_IQ_FALSE;
    handle2->WDR_NR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDR_NR.stManual.stParaAPI.u8Strength = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NR_STR);
    handle2->WDR_NR.stManual.stParaAPI.u16NrThdScl = IQCFG_U16(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SW_K1);
    handle2->WDR_NR.stManual.stParaAPI.u16NrGainScl = IQCFG_U16(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SW_K2);
    handle2->WDR_NR.stManual.stParaAPI.bVNDByPass = IQCFG_U8(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_VND_BYPASS);
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u8NrSft, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSG_S), sizeof(handle2->WDR_NR.stManual.stParaAPI.u8NrSft));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrRThd, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSR_VTH), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrRThd));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrGThd, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSG_VTH), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrGThd));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrBThd, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSB_VTH), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrBThd));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrRGain, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSR_VGN), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrRGain));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrGGain, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSG_VGN), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrGGain));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16NrBGain, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NOSB_VGN), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16NrBGain));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u8NrStrMot, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NR_STR_MOT), sizeof(handle2->WDR_NR.stManual.stParaAPI.u8NrStrMot));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u8NrNosMot, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_NR_NOS_MOT), sizeof(handle2->WDR_NR.stManual.stParaAPI.u8NrNosMot));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u8VNDSft, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_VND_S), sizeof(handle2->WDR_NR.stManual.stParaAPI.u8VNDSft));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16VNDThd, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_VND_VTH), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16VNDThd));
    memcpy(handle2->WDR_NR.stManual.stParaAPI.u16VNDGain, IQCFG_PTR(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_VND_VGN), sizeof(handle2->WDR_NR.stManual.stParaAPI.u16VNDGain));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->WDR_NR.stAuto.stParaAPI[i].u8Strength = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR);
        handle2->WDR_NR.stAuto.stParaAPI[i].u16NrThdScl = IQCFG_U16(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SW_K1);
        handle2->WDR_NR.stAuto.stParaAPI[i].u16NrGainScl = IQCFG_U16(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_SW_K2);
        handle2->WDR_NR.stAuto.stParaAPI[i].bVNDByPass = IQCFG_U8(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_VND_BYPASS);
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_S), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrSft));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrRThd, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VTH), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrRThd));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrGThd, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VTH), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrGThd));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrBThd, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VTH), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrBThd));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrRGain, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSR_VGN), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrRGain));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrGGain, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSG_VGN), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrGGain));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrBGain, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NOSB_VGN), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16NrBGain));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrStrMot, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NR_STR_MOT), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrStrMot));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrNosMot, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_NR_NOS_MOT), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u8NrNosMot));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u8VNDSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_VND_S), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u8VNDSft));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16VNDThd, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_VND_VTH), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16VNDThd));
        memcpy(handle2->WDR_NR.stAuto.stParaAPI[i].u16VNDGain, IQCFG_PTR(handle1->iq.IQ_WDRLOC[i], IQ_WDRLOC_VND_VGN), sizeof(handle2->WDR_NR.stAuto.stParaAPI[i].u16VNDGain));
    }
    for (j = 0; j < 3; j++)
    {
        handle2->WDRCurveFull.bEnable[j] = E_SS_IQ_FALSE;
        handle2->WDRCurveFull.enOpType[j] = E_SS_IQ_OP_TYP_AUTO;
    }
    if (handle1->IqInput->nMode == IQ_MODE_HDR)
    {
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S_HDR), sizeof(handle2->WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft));
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V_HDR), sizeof(handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut));
    }
    else
    {
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S), sizeof(handle2->WDRCurveFull.stManual.stParaAPI.u8GlobalToneSft));
        memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V), sizeof(handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut));
    }
    memcpy(handle2->WDRCurveFull.stManual.stParaAPI.u16Curve1, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_NONLINEAR_C), sizeof(handle2->WDRCurveFull.stManual.stParaAPI.u16Curve1));
    for (j = 0; j < 33; j++)
    {
        handle2->WDRCurveFull.stManual.stParaAPI.u16Curve2[j] = IQCFG_U16A(handle1->iq_sub.IQ_WDRLOC, IQ_WDRLOC_LINEAR_C, j) >> 4;
    }
    for (i = 0; i < ISO_INDMAX; i++)
    {
        if (handle1->IqInput->nMode == IQ_MODE_HDR)
        {
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S_HDR), sizeof(handle2->WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft));
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V_HDR), sizeof(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut));
        }
        else
        {
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S), sizeof(handle2->WDRCurveFull.stAuto.stParaAPI[i].u8GlobalToneSft));
            memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V), sizeof(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16GlobalToneLut));
        }
        memcpy(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16Curve1, IQCFG_PTR(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_NONLINEAR_C), sizeof(handle2->WDRCurveFull.stAuto.stParaAPI[i].u16Curve1));
        for (j = 0; j < 33; j++)
        {
            handle2->WDRCurveFull.stAuto.stParaAPI[i].u16Curve2[j] = IQCFG_U16A(handle1->iq.IQ_WDRLOC[0], IQ_WDRLOC_LINEAR_C, j) >> 4;
        }
    }

    memcpy(handle1->iq_api20.IQ_R2Y, handle1->iq.IQ_R2Y, sizeof(handle1->iq_api20.IQ_R2Y));
    handle2->R2Y.bEnable = E_SS_IQ_FALSE;
    handle2->R2Y.stManual.stParaAPI.u8AddY16 = IQCFG_U8(handle1->iq.IQ_R2Y[0], IQ_R2Y_Y_ADD_16_POST_EN);
    for (j = 0; j < 9; j++)
    {
        handle2->R2Y.stManual.stParaAPI.u16Matrix[j] = IQCFG_U16A(handle1->iq.IQ_R2Y[0], IQ_R2Y_COEFF, j);
    }

    {
        MS_U16 R2Y[9] = {66, 129, 25, 986, 950, 112, 112, 930, 1006};

        memcpy(handle1->iq_api20.IQ_COLORTRANS, handle1->iq.IQ_COLORTRANS, sizeof(handle1->iq_api20.IQ_COLORTRANS));
        handle2->COLORTRANS.bEnable = E_SS_IQ_FALSE;
        handle2->COLORTRANS.stManual.stParaAPI.u16Y_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_Y_OFFSET);
        handle2->COLORTRANS.stManual.stParaAPI.u16U_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_U_OFFSET);
        handle2->COLORTRANS.stManual.stParaAPI.u16V_OFST = IQCFG_U8(handle1->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_V_OFFSET);
        for (j = 0; j < 9; j++)
        {
            handle2->COLORTRANS.stManual.stParaAPI.u16Matrix[j] = R2Y[j];
        }
    }

    handle2->COLORTRANS_EX.bEnable = E_SS_IQ_FALSE;
    handle2->COLORTRANS_EX.stManual.stParaAPI.u8Type = 0;

    handle2->DEFOG.bEnable = E_SS_IQ_FALSE;
    handle2->DEFOG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DEFOG.stManual.stParaAPI.u8Strength = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->DEFOG.stAuto.stParaAPI[i].u8Strength = 50;
    }

    memcpy(handle1->iq_api20.IQ_HDR, handle1->iq.IQ_HDR, sizeof(handle1->iq_api20.IQ_HDR));
    handle2->HDR.bEnable = E_SS_IQ_FALSE;
    handle2->HDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->HDR.stManual.stParaAPI.u16YwtTh1 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_TH1);
    handle2->HDR.stManual.stParaAPI.u16YwtTh2 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_TH2);
    memcpy(handle2->HDR.stManual.stParaAPI.u16NoiseLevel, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_NOISE_LEVEL), sizeof(handle2->HDR.stManual.stParaAPI.u16NoiseLevel));
    handle2->HDR.stManual.stParaAPI.u8YSrcStr[0] = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_L_BLEND_V);
    handle2->HDR.stManual.stParaAPI.u8YSrcStr[1] = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_S_BLEND_V);
    handle2->HDR.stManual.stParaAPI.u8NrStr = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_FILTER_STR);
    handle2->HDR.stManual.stParaAPI.u8NrPreStr = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_PREFLT_STR);
    handle2->HDR.stManual.stParaAPI.u16NrYTh1 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_NR_TH1);
    handle2->HDR.stManual.stParaAPI.u16NrYTh2 = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_YWT_NR_TH2);
    memcpy(handle2->HDR.stManual.stParaAPI.u8NrYGain, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_LUMA_GAIN_Y), sizeof(handle2->HDR.stManual.stParaAPI.u8NrYGain));
    memcpy(handle2->HDR.stManual.stParaAPI.u8NrYSft, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_LUMA_DIST_X), sizeof(handle2->HDR.stManual.stParaAPI.u8NrYSft));
    handle2->HDR.stManual.stParaAPI.u8NrKernelStr = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_WEI_X);
    memcpy(handle2->HDR.stManual.stParaAPI.u8NrKernelStrWei, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_WEI_Y), sizeof(handle2->HDR.stManual.stParaAPI.u8NrKernelStrWei));
    memcpy(handle2->HDR.stManual.stParaAPI.u8MotAdjSft1, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONL_ADJ_X), sizeof(handle2->HDR.stManual.stParaAPI.u8MotAdjSft1));
    memcpy(handle2->HDR.stManual.stParaAPI.u8MoLuBlendSft, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_BLEND_RATIO_X), sizeof(handle2->HDR.stManual.stParaAPI.u8MoLuBlendSft));
    memcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj1, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONL_ADJ_Y), sizeof(handle2->HDR.stManual.stParaAPI.u16MotAdj1));
    memcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj2, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONP_ADJ_Y), sizeof(handle2->HDR.stManual.stParaAPI.u16MotAdj2));
    memcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj3, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONN_ADJ_Y), sizeof(handle2->HDR.stManual.stParaAPI.u16MotAdj3));
    memcpy(handle2->HDR.stManual.stParaAPI.u16MoLuBlendY, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_BLEND_RATIO_Y), sizeof(handle2->HDR.stManual.stParaAPI.u16MoLuBlendY));
    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle2->HDR.stAuto.stParaAPI[i].u16YwtTh1 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_TH1);
        handle2->HDR.stAuto.stParaAPI[i].u16YwtTh2 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_TH2);
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16NoiseLevel, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_NOISE_LEVEL), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16NoiseLevel));
        handle2->HDR.stAuto.stParaAPI[i].u8YSrcStr[0] = IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_L_BLEND_V);
        handle2->HDR.stAuto.stParaAPI[i].u8YSrcStr[1] = IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_S_BLEND_V);
        handle2->HDR.stAuto.stParaAPI[i].u8NrStr = IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_FILTER_STR);
        handle2->HDR.stAuto.stParaAPI[i].u8NrPreStr = IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_PREFLT_STR);
        handle2->HDR.stAuto.stParaAPI[i].u16NrYTh1 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_NR_TH1);
        handle2->HDR.stAuto.stParaAPI[i].u16NrYTh2 = IQCFG_U16(handle1->iq.IQ_HDR[i], IQ_HDR_YWT_NR_TH2);
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u8NrYGain, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_LUMA_GAIN_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u8NrYGain));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u8NrYSft, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_LUMA_DIST_X), sizeof(handle2->HDR.stAuto.stParaAPI[i].u8NrYSft));
        handle2->HDR.stAuto.stParaAPI[i].u8NrKernelStr = IQCFG_U8(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_WEI_X);
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u8NrKernelStrWei, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_BNR_WEI_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u8NrKernelStrWei));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u8MotAdjSft1, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_MOTIONL_ADJ_X), sizeof(handle2->HDR.stAuto.stParaAPI[i].u8MotAdjSft1));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u8MoLuBlendSft, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_BLEND_RATIO_X), sizeof(handle2->HDR.stAuto.stParaAPI[i].u8MoLuBlendSft));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj1, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_MOTIONL_ADJ_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj1));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj2, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_MOTIONP_ADJ_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj2));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj3, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_MOTIONN_ADJ_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16MotAdj3));
        memcpy(handle2->HDR.stAuto.stParaAPI[i].u16MoLuBlendY, IQCFG_PTR(handle1->iq.IQ_HDR[i], IQ_HDR_BLEND_RATIO_Y), sizeof(handle2->HDR.stAuto.stParaAPI[i].u16MoLuBlendY));
    }

    handle2->HDR_EX.bEnable = E_SS_IQ_FALSE;
    handle2->HDR_EX.stManual.stParaAPI.bDbgEn = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_DBG_MODE);
    handle2->HDR_EX.stManual.stParaAPI.bDynRatioEn = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_DYN_RATIO_EN);
    handle2->HDR_EX.stManual.stParaAPI.bNrEn = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_BNR_EN);
    handle2->HDR_EX.stManual.stParaAPI.u16SensorExpRatio = IQCFG_U16(handle1->iq_sub.IQ_HDR, IQ_HDR_SENSOR_EXP_RATIO);
    handle2->HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_C_REF_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8YSrcSel = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_Y_SRC_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_NOISE_LEVEL_LUMA_SEL);
    handle2->HDR_EX.stManual.stParaAPI.u8MotMaxVal = IQCFG_U8(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTION_MAXVAL_MODE);
    memcpy(handle2->HDR_EX.stManual.stParaAPI.u8MotAdjSft2, IQCFG_PTR(handle1->iq_sub.IQ_HDR, IQ_HDR_MOTIONP_ADJ_X), sizeof(handle2->HDR_EX.stManual.stParaAPI.u8MotAdjSft2));

    memcpy(handle1->iq_api20.IQ_LSC, handle1->iq.IQ_LSC, sizeof(handle1->iq_api20.IQ_LSC));
    handle2->LSC.bEnable = E_SS_IQ_FALSE;
    if (IQCFG_U8(handle1->iq.IQ_LSC[0], IQ_LSC_SHIFT) == 0)
    {
        int ImgWidth = handle1->IqInput->nCropSizeW;
        int ImgHeight = handle1->IqInput->nCropSizeH;
        int Dx, Dy, distance, log2_distance;

        Dx = ImgWidth / 2;
        Dy = ImgHeight / 2;
        distance = Dx * Dx + Dy * Dy;
        log2_distance = 0;
        while (distance > 1)
        {
            log2_distance++;
            distance >>= 1;
        }
        handle2->LSC.u16CenterX = Dx;
        handle2->LSC.u16CenterY = Dy;
        handle2->LSC.u8Shift = IQ_MINMAX(log2_distance - 8, 0, 31);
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

    handle2->LSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        handle2->LSC_CTRL.u8RRatioByCct[i] = 0x80;
        handle2->LSC_CTRL.u8GRatioByCct[i] = 0x80;
        handle2->LSC_CTRL.u8BRatioByCct[i] = 0x80;
    }
    handle2->LSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->LSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->LSC_CTRL.RatioByBv.s32X[1] = -130000;
    handle2->LSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->LSC_CTRL.RatioByBv.s32Y[1] = 128;

    memcpy(handle1->iq_api20.IQ_ALSC, handle1->iq.IQ_ALSC, sizeof(handle1->iq_api20.IQ_ALSC));
    handle2->ALSC.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC.u8GridX = IQCFG_U8(handle1->iq.IQ_ALSC[0], IQ_ALSC_GTBL_WIDTH_M1) + 1;
    handle2->ALSC.u8GridY = IQCFG_U8(handle1->iq.IQ_ALSC[0], IQ_ALSC_GTBL_HEIGHT_M1) + 1;
    handle2->ALSC.u8DeltaMode = 0;
    handle2->ALSC.bDeltaModeAdvEn = E_SS_IQ_FALSE;
    memcpy(handle2->ALSC.u8DeltaLutX, IQCFG_PTR(handle1->iq.IQ_ALSC[0], IQ_ALSC_DEL_X_LUT), sizeof(handle2->ALSC.u8DeltaLutX));
    memcpy(handle2->ALSC.u8DeltaLutY, IQCFG_PTR(handle1->iq.IQ_ALSC[0], IQ_ALSC_DEL_Y_LUT), sizeof(handle2->ALSC.u8DeltaLutY));
    for (i = 0; i < 3; i++)
    {
        handle2->ALSC.u16CCTthr[i] = IQCFG_U16(handle1->iq.IQ_ALSC[i], IQ_ALSC_CCT_THR);
        memcpy(handle2->ALSC.u16TableR[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_R_GAIN_TABLE), sizeof(handle2->ALSC.u16TableR[i]));
        memcpy(handle2->ALSC.u16TableG[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_G_GAIN_TABLE), sizeof(handle2->ALSC.u16TableG[i]));
        memcpy(handle2->ALSC.u16TableB[i], IQCFG_PTR(handle1->iq.IQ_ALSC[i], IQ_ALSC_B_GAIN_TABLE), sizeof(handle2->ALSC.u16TableB[i]));
    }

    handle2->ALSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        handle2->ALSC_CTRL.u8RRatioByCct[i] = 0x80;
        handle2->ALSC_CTRL.u8GRatioByCct[i] = 0x80;
        handle2->ALSC_CTRL.u8BRatioByCct[i] = 0x80;
    }
    handle2->ALSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->ALSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->ALSC_CTRL.RatioByBv.s32X[1] = -130000;
    handle2->ALSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->ALSC_CTRL.RatioByBv.s32Y[1] = 128;

    handle2->ALSC_REL.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC_REL.u8Shift = 12;
    handle2->ALSC_REL.u16CCTthr[0] = 5000;
    handle2->ALSC_REL.u16CCTthr[1] = 3000;
    handle2->ALSC_REL.u16CCTthr[2] = 4000;
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 128; j++)
        {
            handle2->ALSC_REL.u16RGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            handle2->ALSC_REL.u16GGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            handle2->ALSC_REL.u16BGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
        }
    }

    handle2->DUMMY.bEnable = E_SS_IQ_FALSE;
    handle2->DUMMY.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DUMMY.bLogEn = E_SS_IQ_FALSE;
    for (j = 0; j < 256; j++)
    {
        handle2->DUMMY.stManual.stParaAPI.s16Dummy0[j] = -1;
        handle2->DUMMY.stManual.stParaAPI.s16Dummy1[j] = -1;
        handle2->DUMMY.stManual.stParaAPI.s16Dummy2[j] = -1;
    }
    handle2->DUMMY.stManual.stParaAPI.s16Dummy3 = -1;
    handle2->DUMMY.stManual.stParaAPI.s16Dummy4 = -1;
    for (j = 0; j < 7; j++)
    {
        if (j < 6)
        {
            handle2->DUMMY.stManual.stParaAPI.s16Dummy0[1 + j] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_SFT_X + j);
        }
        handle2->DUMMY.stManual.stParaAPI.s16Dummy0[7 + j] = IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_P, j);
        handle2->DUMMY.stManual.stParaAPI.s16Dummy0[14 + j] = -IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_N, j);
    }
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
        for (j = 0; j < 7; j++)
        {
            if (j < 6)
            {
                handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy0[1 + j] = IQCFG_U8(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_SFT_X + j);
            }
            handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy0[7 + j] = IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_P, j);
            handle2->DUMMY.stAuto.stParaAPI[i].s16Dummy0[14 + j] = -IQCFG_U16A(handle1->iq_sub.IQ_YEE1, IQ_YEE1_ETC_N, j);
        }
    }
    handle2->DUMMY_EX.bEnable = E_SS_IQ_FALSE;
    handle2->DUMMY_EX.bLogEn = E_SS_IQ_FALSE;
    for (j = 0; j < 256; j++)
    {
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx0[j] = -1;
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx1[j] = -1;
        handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[j] = -1;
    }
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx3 = -1;
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx4 = -1;

    handle2->ALSC_ADJ.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC_ADJ.u16ComplexTH = 0;
    handle2->ALSC_ADJ.u16MaxAdjustR = 0x100;
    handle2->ALSC_ADJ.u16MinAdjustR = 0x100;
    handle2->ALSC_ADJ.u16MaxAdjustB = 0x100;
    handle2->ALSC_ADJ.u16MinAdjustB = 0x100;
    handle2->ALSC_ADJ.u8CheckRange = 8;
    handle2->ALSC_ADJ.u8UniformLineTH = 8;
    handle2->ALSC_ADJ.u8DebugLevel = 0;
    handle2->ALSC_ADJ.GlobalStrengthByBv.u16NumOfPoints = 1;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32Y[0] = 100;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32X[0] = 0;

    {
        MS_U8 u8TemperatureLut[16] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150};

        memcpy(handle2->TEMP.u8TemperatureLut, u8TemperatureLut, sizeof(u8TemperatureLut));
    }

    handle2->TEMP.bEnable = E_SS_IQ_FALSE;
    handle2->TEMP.enOpType = E_SS_IQ_OP_TYP_AUTO;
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
    handle2->SYS_MCNR.bEnable = E_SS_IQ_TRUE;

    return 0;
}

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind)
{
    MS_S32 ret = 1;

    switch (omx_ind)
    {
        case E_API20_CCM:
            IQ_API20_SET_CCM(handle, isoind);
            break;
        case E_API20_SAT:
            IQ_API20_SET_YCUVM10(handle, isoind);
            IQ_API20_SET_ADJUV(handle, isoind);
            break;
        case E_API20_OBC:
            IQ_API20_SET_OBC(handle, isoind);
            break;
        case E_API20_OBC_P1:
            IQ_API20_SET_OBC_P1(handle, isoind);
            break;
        case E_API20_FCOLOR:
            IQ_API20_SET_FCOLOR(handle, isoind);
            break;
        case E_API20_CR:
            IQ_API20_SET_GE(handle, isoind);
            break;
        case E_API20_NR_DESPIKE:
            IQ_API20_SET_SpikeNR(handle, isoind);
            break;
        case E_API20_SHP:
            IQ_API20_SET_YEE(handle, isoind);
            break;
        case E_API20_NR_3D:
            IQ_API20_SET_NR3D(handle, isoind);
            break;
        case E_API20_BRI:
        case E_API20_LIG:
        case E_API20_CST:
            IQ_API20_SET_GAMA_C2A_ISP(handle, isoind);
            IQ_API20_SET_YUVGAMA(handle, isoind);
            break;
        case E_API20_YUVGMA:
            IQ_API20_SET_YUVGAMA(handle, isoind);
            break;
        case E_API20_GMA:
        case E_API20_ADAPTIVE_GMA:
            IQ_API20_SET_GAMA_C2A_ISP(handle, isoind);
            break;
        case E_API20_CTG:
            IQ_API20_SET_CTG(handle, isoind);
            break;
        case E_API20_NR_NLM:
            IQ_API20_SET_NLM(handle, isoind);
            break;
        case E_API20_DEFOG:
            IQ_API20_SET_DEFOG(handle, isoind);
            break;
        case E_API20_DPC:
            IQ_API20_SET_DPC(handle, isoind);
            break;
        case E_API20_HSV:
            IQ_API20_SET_HSV(handle, isoind);
            break;
        case E_API20_WDR_LOC:
            IQ_API20_SET_WDR_LOC(handle, isoind);
            break;
        case E_API20_RGBIR:
            IQ_API20_SET_RGBIR(handle, isoind);
            break;
        case E_API20_COLORTRANS:
            IQ_API20_SET_COLORTRANS(handle, isoind);
            break;
        case E_API20_HDR:
            IQ_API20_SET_HDR(handle, isoind);
            break;
        case E_API20_EFFECT:
            IQ_API20_SET_EFFECT(handle, isoind);
            break;
        case E_API20_PFC:
            IQ_API20_SET_PFC(handle, isoind);
            break;
        case E_API20_SIIR:
            IQ_API20_SET_SIIR(handle, isoind);
            break;
        case E_API20_DM:
            IQ_API20_SET_DEMOSAIC(handle, isoind);
            break;
        case E_API20_NR_3D_P1:
            IQ_API20_SET_NR3D_P1(handle, isoind);
            break;
        case E_API20_WDR_CURVE_ADV:
            IQ_API20_SET_WDRCurveAdv(handle, isoind);
            break;
        case E_API20_MXNR:
            IQ_API20_SET_MXNR(handle, isoind);
            break;
        case E_API20_R2Y:
            IQ_API20_SET_R2Y(handle, isoind);
            break;
        case E_API20_LSC:
            IQ_API20_SET_LSC(handle, isoind);
            break;
        case E_API20_LSC_CTRL:
            IQ_API20_SET_LSC_CTRL(handle, isoind);
            break;
        case E_API20_ALSC:
            IQ_API20_SET_ALSC(handle, isoind);
            break;
        case E_API20_ALSC_CTRL:
            IQ_API20_SET_ALSC_CTRL(handle, isoind);
            break;
        case E_API20_DPC_CLUSTER:
            IQ_API20_SET_DPC_CLUSTER(handle, isoind);
            break;
        case E_API20_PFC_EX:
            IQ_API20_SET_PFC_EX(handle, isoind);
            break;
        case E_API20_HDR_EX:
            IQ_API20_SET_HDR_EX(handle, isoind);
            break;
        case E_API20_SHP_EX:
            IQ_API20_SET_YEE_EX(handle, isoind);
            break;
        case E_API20_NR_3D_EX:
            IQ_API20_SET_NR3D_EX(handle, isoind);
            break;
        case E_API20_GNR:
            IQ_API20_SET_GNR(handle, isoind);
            break;
        case E_API20_DUMMY:
            IQ_API20_SET_DUMMY(handle, isoind);
            break;
        case E_API20_DUMMY_EX:
            IQ_API20_SET_DUMMY_EX(handle, isoind);
            break;
        case E_API20_WDR_CURVE_FULL:
            IQ_API20_SET_WDRCurveFull(handle, isoind);
            break;
        case E_API20_XNR:
            IQ_API20_SET_XNR(handle, isoind);
            break;
        case E_API20_TEMP:
            IQ_API20_SET_TEMP(handle, isoind);
            break;
        case E_API20_WDR_NR:
            IQ_API20_SET_WDR_NR(handle, isoind);
            break;
        case E_API20_DARKSHADING:
            IQ_API20_SET_DARKSHADING(handle, isoind);
            break;
        case E_API20_WDR_LTM:
            IQ_API20_SET_WDR_LTM(handle, isoind);
            break;
        case E_API20_COLORTRANS_EX:
            IQ_API20_SET_COLORTRANS_EX(handle, isoind);
            break;
        case E_API20_ROI:
            IQ_API20_SET_ROI(handle, isoind);
            break;
        default:
            break;
    }

    return ret;
}
