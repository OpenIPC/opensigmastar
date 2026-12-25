#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "../../../../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dnr00.h"
#include "../ifado_reg_isp_dnr01.h"
#include "../ifado_reg_isp_dnr02.h"
#include "../ifado_reg_isp_dnr03.h"
#include "../ifado_reg_isp_dnr04.h"
#include "../ifado_reg_isp_dnr05.h"
#include "../ifado_reg_isp_dnr06.h"
#include "../ifado_reg_isp_dnr07.h"
#include "../ifado_reg_isp_dobc.h"
#include "../ifado_reg_isp_dpc.h"
#include "../ifado_reg_isp_ee.h"
#include "../ifado_reg_isp_fbcd.h"
#include "../ifado_reg_isp_gain1.h"
#include "../ifado_reg_isp_hdr1.h"
#include "../ifado_reg_isp_hdr.h"
#include "../ifado_reg_isp_tnr.h"
#include "../ifado_reg_isp_log.h"
#include "../ifado_reg_isp_lsc.h"
#include "../ifado_reg_isp_mlnr0.h"
#include "../ifado_reg_isp_mlnr1.h"
#include "../ifado_reg_isp_mload.h"
#include "../ifado_reg_isp_patgen.h"
#include "../ifado_reg_isp_pxl0.h"
#include "../ifado_reg_isp_pxl1.h"
#include "../ifado_reg_isp_rgbir.h"
#include "../ifado_reg_isp_rot.h"
#include "../ifado_reg_isp_shp0.h"
#include "../ifado_reg_isp_sta.h"
#include "../ifado_reg_isp_tnr_log.h"
#include "../ifado_reg_isp_wdr0.h"
#include "../ifado_reg_isp_wdr1.h"
#include "../ifado_reg_isp_wdr2.h"
#include "../ifado_reg_isp_wdr3.h"
#include "../ifado_reg_isp_wdr4.h"
#include "../ifado_reg_isp_wdr5.h"
#include "../ifado_reg_isp_wdr6.h"
#include "../ifado_reg_isp_xnr.h"
#include "../ifado_reg_isp_xvr2.h"
#include "../ifado_reg_isp_xvr.h"
#include "../ifado_reg_isp_yee0.h"
#include "../ifado_reg_isp_yee10.h"
#include "../ifado_reg_isp_yee11.h"
#include "../ifado_reg_isp_yee12.h"
#include "../ifado_reg_isp_yee1.h"
#include "../ifado_reg_isp_yee2.h"
#include "../ifado_reg_isp_yuv0.h"
#include "../hal_isp.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_ae_datatype.h"
#include "../../isp_3a_if.h"
#include "../calibration_api.h"
#include "../iq_regset.h"
#include "../iq_api.h"

#define IQCFG_PTR(cfg, ofs)         (&(cfg).data[ofs])
#define IQCFG_U8(cfg, ofs)          ((cfg).data[ofs])
#define IQCFG_U16(cfg, ofs)         (*(MS_U16 *)&(cfg).data[ofs])
#define IQCFG_U16A(cfg, ofs, n)     (((MS_U16 *)&(cfg).data[ofs])[n])
#define IQCFG_U32A(cfg, ofs, n)     (((MS_U32 *)&(cfg).data[ofs])[n])

#define IQ_MIN(a, b)                (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b)                (((a) > (b)) ? (a) : (b))
#define IQ_MINMAX(v, lo, hi)        (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))
#define IQ_SUBCLIP(a, b)            (((a) > (b)) ? ((a) - (b)) : 0)

static const MS_U16 s_u16EeSftTbl[16] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};

#define IQ_DECOMP_EN                             0x000
#define IQ_DECOMP_R0_F0                          0x001
#define IQ_DECOMP_R0_F1                          0x003
#define IQ_DECOMP_R0_F2                          0x005
#define IQ_DECOMP_RANGE0                         0x05B
#define IQ_NR3D_EN                               0x000
#define IQ_NR3D_28_21_700                        0x00B
#define IQ_NR3D_HISTW_LUT_M2S                    0x011
#define IQ_NR3D_HIST_UPDATE_PERIOD_M2S           0x032
#define IQ_NR3D_MOT_LUT                          0x042
#define IQ_NR3D_28_4E_1FE                        0x052
#define IQ_NR3D_28_4E_E00                        0x054
#define IQ_NR3D_28_4E_F000                       0x055
#define IQ_NR3D_28_50_3FFF                       0x057
#define IQ_NR3D_28_51_F                          0x059
#define IQ_NR3D_28_51_F0                         0x05A
#define IQ_NR3D_MOTION_TH_BY_PREHIST             0x105
#define IQ_NR3D_MOTION_TH_X_BY_PREHIST           0x115
#define IQ_NR3D_MOTION_GAIN_BY_PREHIST           0x125
#define IQ_NR3D_MOTION_GAIN_X_BY_PREHIST         0x135
#define IQ_NR3D_NPF_NODE_DIST                    0x1D5
#define IQ_NR3D_TNR_STR_Y                        0x1E2
#define IQ_NR3D_TNR_STR_C                        0x1E3
#define IQ_NR3D_TNR_DBG                          0x1E4
#define IQ_NR3D_TNR_EE_BLENDING_W                0x1E5
#define IQ_NR3D_NOISE_MEAN_R                     0x1F5
#define IQ_NR3D_NOISE_MEAN_G                     0x20D
#define IQ_NR3D_NOISE_MEAN_B                     0x225
#define IQ_NR3D_NOISE_STD_R                      0x23D
#define IQ_NR3D_NOISE_STD_G                      0x255
#define IQ_NR3D_NOISE_STD_B                      0x26D
#define IQ_NR3D_SW_K1                            0x285
#define IQ_NR3D_SW_K2                            0x286
#define IQ_NR3D_SW_K1_X                          0x288
#define IQ_NR3D_SW_K2_X                          0x289
#define IQ_NR3D_FF_0_FF                          0x28B
#define IQ_DOBC_EN                               0x000
#define IQ_DOBC_BY_LUMA_EN                       0x001
#define IQ_DOBC_R_OFST                           0x003
#define IQ_DOBC_GR_OFST                          0x005
#define IQ_DOBC_GB_OFST                          0x007
#define IQ_DOBC_B_OFST                           0x009
#define IQ_DOBC_R_GAIN                           0x00B
#define IQ_DOBC_GR_GAIN                          0x00D
#define IQ_DOBC_GB_GAIN                          0x00F
#define IQ_DOBC_B_GAIN                           0x011
#define IQ_DOBC_LUMA_OFST_R                      0x013
#define IQ_DOBC_LUMA_OFST_G                      0x023
#define IQ_DOBC_LUMA_OFST_B                      0x033
#define IQ_DOBC_LUMA_STEP_R                      0x043
#define IQ_DOBC_LUMA_STEP_G                      0x04A
#define IQ_DOBC_LUMA_STEP_B                      0x051
#define IQ_LSC_CENTER_X                          0x002
#define IQ_LSC_CENTER_Y                          0x004
#define IQ_LSC_SHIFT                             0x006
#define IQ_LSC_RATE_X                            0x008
#define IQ_LSC_RATE_Y                            0x00A
#define IQ_LSC_R_GAIN_TABLE                      0x00C
#define IQ_LSC_G_GAIN_TABLE                      0x04C
#define IQ_LSC_B_GAIN_TABLE                      0x08C
#define IQ_ALSC_GTBL_WIDTH_M1                    0x007
#define IQ_ALSC_GTBL_HEIGHT_M1                   0x008
#define IQ_ALSC_DEL_X_LUT                        0x00E
#define IQ_ALSC_DEL_Y_LUT                        0x028
#define IQ_ALSC_CCT_THR                          0x042
#define IQ_ALSC_R_GAIN_TABLE                     0x044
#define IQ_ALSC_G_GAIN_TABLE                     0x3DA
#define IQ_ALSC_B_GAIN_TABLE                     0x770
#define IQ_DPC_EN                                0x000
#define IQ_DPC_LIGHT_EN                          0x001
#define IQ_DPC_DARK_EN                           0x002
#define IQ_DPC_BLEND_EN                          0x003
#define IQ_DPC_COLOR_RATIO_LR                    0x005
#define IQ_DPC_COLOR_RATIO_DR                    0x00F
#define IQ_DPC_THR_LUT_IN                        0x019
#define IQ_DPC_THR_LUT_OUT                       0x023
#define IQ_DPC_THR_LUT_SLOPE                     0x02D
#define IQ_DPC_Y_LUT_IN                          0x039
#define IQ_DPC_Y_LUT_OUT                         0x043
#define IQ_DPC_Y_LUT_SLOPE                       0x04D
#define IQ_DPC_16_3A_F                           0x059
#define IQ_DPC_16_3C_FFF                         0x060
#define IQ_DPC_SORT_EN                           0x070
#define IQ_DPC_SORT_R_EN                         0x071
#define IQ_DPC_SORT_GR_EN                        0x072
#define IQ_DPC_SORT_GB_EN                        0x073
#define IQ_DPC_SORT_B_EN                         0x074
#define IQ_DPC_SORT_LUMTBL_L                     0x07A
#define IQ_DPC_SORT_LUMTBL_D                     0x086
#define IQ_ANTICT_EN                             0x000
#define IQ_ANTICT_TH                             0x004
#define IQ_ANTICT_SFT                            0x005
#define IQ_ANTICT_TH_OFFSET                      0x006
#define IQ_ANTICT_Y_LUT                          0x009
#define IQ_WDRLOC_EN                             0x001
#define IQ_WDRLOC_21_26_700                      0x002
#define IQ_WDRLOC_RSV3                           0x003
#define IQ_WDRLOC_21_10_FF                       0x00D
#define IQ_WDRLOC_21_18_FF                       0x01D
#define IQ_WDRLOC_ACDC_EN                        0x02D
#define IQ_WDRLOC_STRENGTH                       0x03B
#define IQ_WDRLOC_22_F_FF                        0x04D
#define IQ_WDRLOC_SYN_L1                         0x050
#define IQ_WDRLOC_SYN_SLP                        0x054
#define IQ_WDRLOC_AMPLIMIT_BRIGHT                0x055
#define IQ_WDRLOC_AMPLIMIT_DARK                  0x057
#define IQ_WDRLOC_FB_S                           0x074
#define IQ_WDRLOC_FB_V                           0x093
#define IQ_WDRLOC_ALPHA_I                        0x0D3
#define IQ_WDRLOC_ALPHA_S                        0x0D5
#define IQ_WDRLOC_ALPHA_V                        0x0E4
#define IQ_WDRLOC_LINEAR_C                       0x104
#define IQ_WDRLOC_SAT_C                          0x146
#define IQ_WDRLOC_NR_SLP                         0x24E
#define IQ_WDRLOC_NR_KNOT                        0x24F
#define IQ_WDRLOC_NR_SIGMA                       0x259
#define IQ_SpikeNR_EN                            0x000
#define IQ_SpikeNR_17_20_30                      0x002
#define IQ_SpikeNR_NR_COEF                       0x003
#define IQ_SpikeNR_YP_22_STEP                    0x00F
#define IQ_SpikeNR_BLEND_IN                      0x027
#define IQ_SpikeNR_Y_LUT                         0x040
#define IQ_SpikeNR_17_49_FF                      0x04F
#define IQ_SpikeNR_17_61_F00                     0x060
#define IQ_SpikeNR_17_62_7F                      0x061
#define IQ_SpikeNR_17_64_3FF                     0x062
#define IQ_DM_EN                                 0x000
#define IQ_DM_25_0_40                            0x002
#define IQ_DM_DETAIL_INTP_EN                     0x003
#define IQ_DM_SMOOTH_EN                          0x004
#define IQ_DM_DBG_MODE                           0x005
#define IQ_DM_GRADIENT_THRD                      0x00B
#define IQ_DM_BRATIO                             0x00C
#define IQ_DM_25_6_F                             0x00D
#define IQ_DM_VAR_TH_REMAP_X4                    0x015
#define IQ_DM_SMOOTH_RANGE                       0x035
#define IQ_DM_SMOOTH_STR                         0x036
#define IQ_DM_DEMOIRE_COLOR_SPACE_SEL            0x037
#define IQ_DM_DEMOIRE_PRESERVE                   0x03A
#define IQ_DM_DEMOIRE_STR                        0x03C
#define IQ_CCM_EN                                0x000
#define IQ_CCM_COEFF                             0x001
#define IQ_CCM_SAT_GAIN                          0x019
#define IQ_CCM_CCT_THR                           0x01B
#define IQ_HSV_HUE_LUT                           0x001
#define IQ_HSV_SAT_LUT                           0x019
#define IQ_GAMA_C2A_ISP_LUT_R                    0x001
#define IQ_GAMA_C2A_ISP_LUT_G                    0x201
#define IQ_GAMA_C2A_ISP_LUT_B                    0x401
#define IQ_R2Y_COEFF                             0x001
#define IQ_R2Y_Y_ADD_16_POST_EN                  0x013
#define IQ_YEE_EN                                0x000
#define IQ_YEE_H_DIR_GAIN                        0x005
#define IQ_YEE_H_ALL_GAIN                        0x006
#define IQ_YEE_M_DIR_GAIN                        0x007
#define IQ_YEE_M_ALL_GAIN                        0x008
#define IQ_YEE_ML_DIR_GAIN                       0x009
#define IQ_YEE_ML_ALL_GAIN                       0x00A
#define IQ_YEE_FREQ_WEI_MOT_DIR                  0x00B
#define IQ_YEE_FREQ_WEI_MOT_ALL                  0x02B
#define IQ_YEE_FREQ_STATE_COR                    0x04B
#define IQ_YEE_FREQ_STATE_GAIN                   0x04C
#define IQ_YEE_DA_STATE_COR                      0x04E
#define IQ_YEE_DA_STATE_GAIN                     0x04F
#define IQ_YEE_FREQ_WEI_DIR_S                    0x051
#define IQ_YEE_FREQ_WEI_ALL_S                    0x059
#define IQ_YEE_LABELE_WEI_STR                    0x062
#define IQ_YEE_STDV_GAIN_MOT                     0x074
#define IQ_YEE_STDV_Y                            0x084
#define IQ_YEE_STDV_GAIN_D                       0x093
#define IQ_YEE_STDV_GAIN_A                       0x0A0
#define IQ_YEE_ETC_P_D                           0x0AD
#define IQ_YEE_ETC_N_D                           0x0BB
#define IQ_YEE_ETC_P_A                           0x0CF
#define IQ_YEE_ETC_N_A                           0x0DD
#define IQ_YEE_COR_P                             0x0EB
#define IQ_YEE_COR_N                             0x0F4
#define IQ_YEE_EDGE_GAIN                         0x0FD
#define IQ_YEE_SCALE_P                           0x0FF
#define IQ_YEE_SCALE_N                           0x108
#define IQ_YEE_DERING_UB                         0x111
#define IQ_YEE_DERING_LB                         0x123
#define IQ_YEE_DERING_SFT_X                      0x135
#define IQ_YEE_DERING_PGAIN                      0x143
#define IQ_YEE_DERING_NGAIN                      0x14A
#define IQ_YEE_DERING_MOT                        0x151
#define IQ_YEE_DERING_YMAX_IDX                   0x161
#define IQ_YEE_DERING_YMIN_IDX                   0x162
#define IQ_YEE_GAIN_BYMOT                        0x163
#define IQ_YEE_35_70_FF                          0x183
#define IQ_YEE_EE_DBG_EN                         0x18D
#define IQ_YEE_EE_STDV_GAIN                      0x190
#define IQ_YEE_EE_STDV_GAIN_SFT_X                0x197
#define IQ_YEE_EE_ADJBYHUE                       0x19D
#define IQ_YEE_EE_SAT_TH                         0x1B5
#define IQ_YEE_EE_BRANCH_STR                     0x1BD
#define IQ_YEE_EE_BRANCH_STDV_GAIN               0x1C4
#define IQ_XNR_EN                                0x000
#define IQ_XNR_DW_TH_U                           0x001
#define IQ_XNR_MEAN_YTH                          0x009
#define IQ_XNR_MEAN_UTH                          0x00B
#define IQ_XNR_MEAN_VTH                          0x00D
#define IQ_XNR_MED_YTH                           0x00F
#define IQ_XNR_MED_UTH                           0x011
#define IQ_XNR_MED_VTH                           0x013
#define IQ_XNR_MODE                              0x015
#define IQ_XNR_DUV_LW                            0x016
#define IQ_XNR_DUV_GAP                           0x018
#define IQ_XNR_MOT_Y_TH_INC                      0x019
#define IQ_XNR_MOT_U_TH_INC                      0x01A
#define IQ_XNR_MOT_V_TH_INC                      0x01B
#define IQ_XNR_UVM_STRENGTH                      0x01C
#define IQ_XNR_BLEND                             0x01D
#define IQ_XNR_SAT_MOT_EN                        0x01F
#define IQ_XNR_DESAT_BYMOT                       0x020
#define IQ_SIIR_EN                               0x000
#define IQ_SIIR_SIGMAX_X                         0x004
#define IQ_SIIR_SIGMAX_Y                         0x007
#define IQ_SIIR_MOTION_CLIP_GAIN                 0x009
#define IQ_SIIR_MOTION_CLIP                      0x00B
#define IQ_SIIR_KER_DYLIM                        0x00C
#define IQ_SIIR_WEIGHT_Y_Y                       0x014
#define IQ_SIIR_WEIGHT_Y_CB                      0x01C
#define IQ_SIIR_WEIGHT_Y_CR                      0x024
#define IQ_SIIR_WEIGHT_Y_DY                      0x02C
#define IQ_SIIR_MOTION_CGAIN                     0x034
#define IQ_SIIR_KER_MOTLIM                       0x044
#define IQ_PFC_22_1_4000                         0x000
#define IQ_PFC_DBG_MODE                          0x002
#define IQ_PFC_KERNEL                            0x00B
#define IQ_PFC_USTR                              0x00C
#define IQ_PFC_USTR_HCLIP                        0x00D
#define IQ_PFC_VSTR                              0x00E
#define IQ_PFC_VSTR_HCLIP                        0x00F
#define IQ_PFC_VARL_S                            0x016
#define IQ_PFC_VARL_V                            0x023
#define IQ_PFC_VARL_V2                           0x03F
#define IQ_PFC_DR_S                              0x05C
#define IQ_PFC_DR_V                              0x065
#define IQ_PFC_DR_V2                             0x079
#define IQ_PFC_HUE_STR                           0x08D
#define IQ_PFC_HUE_STR2                          0x0AD
#define IQ_GNR_EN                                0x000
#define IQ_GNR_EDGE_DBG_EN                       0x004
#define IQ_GNR_NRSTR_BY_MOT_LUT                  0x010
#define IQ_GNR_SMO_STR_BY_LUMA_LUT               0x020
#define IQ_GNR_NRSTR                             0x030
#define IQ_GNR_SMOX                              0x034
#define IQ_GNR_SMO_WEI_E2                        0x035
#define IQ_GNR_SMOW                              0x036
#define IQ_GNR_EDGT_BY_MOT_LUT                   0x046
#define IQ_GNR_EDGT_BY_MOT_LUT1                  0x056
#define IQ_GNR_DFT_LTH                           0x066
#define IQ_GNR_DFT_DTH                           0x06A
#define IQ_GNR_SMO1W                             0x06E
#define IQ_GNR_STR_BY_HUE_LUT                    0x07E
#define IQ_GNR_STR_BY_SAT_TH                     0x096
#define IQ_GNR_DFT_LCNT                          0x09E
#define IQ_GNR_DFT_DCNT                          0x09F
#define IQ_GNR_DIST_SFT_X                        0x0A1
#define IQ_GNR_SMO_STR_BY_MOT_LUT                0x0B6
#define IQ_GNR_SMO_STR                           0x0C6
#define IQ_GNR_SMO1X                             0x0C8
#define IQ_GNR_DIST_LUT_Y                        0x0C9
#define IQ_GNR_30_6F_2                           0x0D0
#define IQ_GNR_EDGT                              0x0D1
#define IQ_GNR_LUMA_DIST                         0x0E1
#define IQ_GNR_NRSTR_BY_LUMA_LUT                 0x0E8
#define IQ_GNR_SMO_STR_BY_DIR_LUT                0x0F0
#define IQ_GNR_SMO_STR_BY_DIR_SFT                0x0F8
#define IQ_GNR_SMO1_STR_BY_LUMA_LUT              0x0FF
#define IQ_GNR_SMO1_STR_BY_MOT_LUT               0x107
#define IQ_YEE1_EN                               0x000
#define IQ_YEE1_H_ALL_GAIN                       0x005
#define IQ_YEE1_M_ALL_GAIN                       0x006
#define IQ_YEE1_FREQ_WEI_MOT_ALL                 0x007
#define IQ_YEE1_FREQ_STATE_COR                   0x027
#define IQ_YEE1_FREQ_STATE_GAIN                  0x028
#define IQ_YEE1_FREQ_WEI_ALL_S                   0x02A
#define IQ_YEE1_STDV_GAIN_MOT                    0x032
#define IQ_YEE1_STDV_Y                           0x042
#define IQ_YEE1_COR_P                            0x057
#define IQ_YEE1_COR_N                            0x060
#define IQ_YEE1_EDGE_GAIN                        0x069
#define IQ_YEE1_SCALE_P                          0x06B
#define IQ_YEE1_SCALE_N                          0x074
#define IQ_YEE1_ETC_SFT_X                        0x090
#define IQ_YEE1_ETC_P                            0x096
#define IQ_YEE1_ETC_N                            0x0A4
#define IQ_YEE1_DERING_UB                        0x0B2
#define IQ_YEE1_DERING_LB                        0x0C4
#define IQ_YEE1_DERING_SFT_X                     0x0D6
#define IQ_YEE1_DERING_PGAIN                     0x0E4
#define IQ_YEE1_DERING_NGAIN                     0x0EB
#define IQ_YEE1_DERING_MOT                       0x0F2
#define IQ_YEE1_GAIN_BYMOT                       0x102
#define IQ_YEE1_EE_DBG_EN                        0x113
#define IQ_YEE1_EE_STDV_GAIN                     0x115
#define IQ_YEE1_EE_STDV_GAIN_SFT_X               0x11C
#define IQ_YEE1_EE_ADJBYHUE                      0x122
#define IQ_YEE1_EE_SAT_TH                        0x13A
#define IQ_DARK_SHADING_RADIUS                   0x009
#define IQ_DARK_SHADING_BLEND_R                  0x011
#define IQ_ADJUV_UV_BY_Y_EN                      0x000
#define IQ_ADJUV_UV_BY_S_OPT                     0x001
#define IQ_ADJUV_UV_BY_Y_SFT_X                   0x003
#define IQ_ADJUV_UV_BY_UV_SFT_X                  0x008
#define IQ_ADJUV_U_BY_Y_TBL_Y                    0x00D
#define IQ_ADJUV_V_BY_Y_TBL_Y                    0x013
#define IQ_ADJUV_U_BY_UV_TBL_Y                   0x019
#define IQ_ADJUV_V_BY_UV_TBL_Y                   0x01F
#define IQ_ADJUV_CORING_UV_BY_UV                 0x025
#define IQ_YUVGAMA_LUT_Y                         0x002
#define IQ_YUVGAMA_LUT_U                         0x202
#define IQ_YUVGAMA_LUT_V                         0x302
#define IQ_YC10_EN                               0x000
#define IQ_YC10_OFFSET                           0x002
#define IQ_YC10_GAIN                             0x003
#define IQ_UVM10_M                               0x004
#define IQ_COLORTRANS_MIX_EN                     0x000
#define IQ_COLORTRANS_M                          0x003
#define IQ_COLORTRANS_Y_OFFSET                   0x015
#define IQ_COLORTRANS_U_OFFSET                   0x017
#define IQ_COLORTRANS_V_OFFSET                   0x019

static void bit_set(MS_U32 *number, MS_U8 n);
int IQ_API20_LogPrint(IQAPI20_t *phandle, MS_U8 u8ApiId, MS_U8 u8TblScl, MS_U8 u8IsoInd);
inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_NR3D_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_NR3D_P1(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_CCM(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_CTG(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_YCUVM10(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ADJUV(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DOBC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_OBC_P1(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_OBC_P2(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_GE(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_SpikeNR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DARKSHADING(iq_handle_t *handle, MS_U8 isoind);
MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst);
MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind);
MS_S32 LutGen_WDR_BG_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_BG2_TRANS(MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_BG2_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 LutGen_WDR_BG2LY1_WEIGHT(MS_U8 FltCoef, MS_U8 LocalDetailEnhance, MS_U8 *LutSft, MS_U16 *LutV);
MS_S32 IQ_API20_SET_WDR_LTM(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_STITCH_LPF(iq_handle_t *handle);
MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_GBL(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_PFC_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_RGBIR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ThermalIR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_R2Y(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_COLORTRANS(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_COLORTRANS_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ROI(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_HDR_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DECOMPRESS(iq_handle_t *handle);
MS_S32 IQ_API20_SET_LSC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ALSC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_EFFECT(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DUMMY(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_TEMP(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DARKFRAME(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_CSA(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveAlignHDRtoLDR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDRCurveAlignLDRtoHDR(iq_handle_t *handle, MS_U8 isoind);
int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData);
inline int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_FPN_Apply(iq_handle_t *iq_handle, void *pData);
int pIQ_Cali_NE_Apply(iq_handle_t *iq_handle, void *pData);
MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind);
void hal_IQ_API20_IP2API(iq_handle_t *handle, MS_U32 blk_ind);
MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr);
void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle);
MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2);
MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind);
MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_WDR_NR(iq_handle_t *handle, MS_U8 isoind);
MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind);

static void bit_set(MS_U32 *number, MS_U8 n)
{
    number[n >> 5] |= 1 << (n & 0x1F);
}

int IQ_API20_LogPrint(IQAPI20_t *phandle, MS_U8 u8ApiId, MS_U8 u8TblScl, MS_U8 u8IsoInd)
{
    return 0;
}

inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind)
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
                CamOsMemcpy(u8StrengthByY, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByY, sizeof(u8StrengthByY));
                CamOsMemcpy(u8StrengthByYEdge, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
                CamOsMemcpy(u8StrengthByCEdge, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
                u8MaxStrength = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MaxStrength;
                CamOsMemcpy(u8StrengthByMot, handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8StrengthByMot, sizeof(u8StrengthByMot));
                u8MotionClip = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionClip;
                u8MotionColorReduce = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionColorReduce;
                u8MotionColorRecover = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8MotionColorRecover;
                u8PreStrength = handle->IQAPI20.SIIR.stAuto.stParaAPI[i].u8PreStrength;
            }
            else
            {
                CamOsMemcpy(u8StrengthByY, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByY, sizeof(u8StrengthByY));
                CamOsMemcpy(u8StrengthByYEdge, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
                CamOsMemcpy(u8StrengthByCEdge, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
                u8MaxStrength = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MaxStrength;
                CamOsMemcpy(u8StrengthByMot, handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByMot, sizeof(u8StrengthByMot));
                u8MotionClip = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionClip;
                u8MotionColorReduce = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorReduce;
                u8MotionColorRecover = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorRecover;
                u8PreStrength = handle->IQAPI20.SIIR.stManual.stParaAPI.u8PreStrength;
            }

            IQCFG_U8(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_EN) = 1;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_Y), u8StrengthByY, sizeof(u8StrengthByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_KER_DYLIM), u8StrengthByYEdge, sizeof(u8StrengthByYEdge));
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
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CB), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_WEIGHT_Y_CR), u8StrengthByCEdge, sizeof(u8StrengthByCEdge));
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
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_XNR[i], IQ_XNR_DESAT_BYMOT), u8MotionColorReduceLut, sizeof(u8MotionColorReduceLut));
            }

            {
                MS_U8 u8MotionColorRecoverLutMax[16];
                MS_U8 u8MotionColorRecoverLut[16];

                CamOsMemcpy(u8MotionColorRecoverLutMax, IQCFG_PTR(handle->iq_api20.IQ_XNR[i], IQ_XNR_DESAT_BYMOT), sizeof(u8MotionColorRecoverLutMax));
                for (j = 0; j < 16; j++)
                {
                    if (u8MotionColorRecoverLutMax[15 - j] == 0)
                    {
                        u8MotionColorRecoverLutMax[15 - j] = 1;
                    }
                    u8MotionColorRecoverLut[j] = IQ_MIN(u8MotionColorRecover * (16384 / u8MotionColorRecoverLutMax[15 - j] - 128) / 255 + 128, 255);
                }
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SIIR[i], IQ_SIIR_MOTION_CGAIN), u8MotionColorRecoverLut, sizeof(u8MotionColorRecoverLut));
            }

            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_UVM_STRENGTH) = u8PreStrength;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_SAT_MOT_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MI_ISP_IQ_NrChromaPreParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_XNR] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_EN) = 0;
        }
    }
    else if (handle->IQAPI20.XNR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.XNR.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.XNR.stAuto.stParaAPI[i] : &handle->IQAPI20.XNR.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_DUV_GAP) = pPara->u8BlendGap;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MODE) = (handle->IQAPI20.XNR.bDbgEn == E_SS_IQ_FALSE) ? 2 : 3;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_Y_TH_INC) = pPara->u8MotionEnhance[0];
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_U_TH_INC) = pPara->u8MotionEnhance[1];
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_MOT_V_TH_INC) = pPara->u8MotionEnhance[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_BLEND) = 0x100 - pPara->u16Strength;
            for (j = 0; j < 4; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_XNR[i], IQ_XNR_DW_TH_U, j) = pPara->u16MaskGenTh;
            }
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_YTH) = pPara->u16MeanFilterTh[0];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_UTH) = pPara->u16MeanFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MEAN_VTH) = pPara->u16MeanFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_YTH) = pPara->u16MedianFilterTh[0];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_UTH) = pPara->u16MedianFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_MED_VTH) = pPara->u16MedianFilterTh[1];
            IQCFG_U16(handle->iq_api20.IQ_XNR[i], IQ_XNR_DUV_LW) = pPara->u16BlendTh;
            IQCFG_U8(handle->iq_api20.IQ_XNR[i], IQ_XNR_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MI_ISP_IQ_Nr3dParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_NR_3D] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1) = 0;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1_X) = 0;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2_X) = 0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_FF_0_FF) = 0;
        }
        handle->doIP1st[2] = 0;
    }
    else if (handle->IQAPI20.NR3D.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.NR3D.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.NR3D.stAuto.stParaAPI[i] : &handle->IQAPI20.NR3D.stManual.stParaAPI;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2) = pPara->u16MdGain;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1) = pPara->u8MdThd;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K1_X) = pPara->u8MdThd;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_SW_K2_X) = pPara->u16MdGain + pPara->u16MotEdgeRefineStr;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_FF_0_FF) = pPara->u8StillAreaEnhance;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_21_700) = pPara->u8MdSft;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_Y) = pPara->u8TfStrY;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_STR_C) = pPara->u8TfStrC;
            CamOsMemcpy(handle->ne0.cal_motion_th[i], pPara->u8MdThdByY, sizeof(pPara->u8MdThdByY));
            CamOsMemcpy(handle->ne0.cal_motion_gain[i], pPara->u8MdGainByY, sizeof(pPara->u8MdGainByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_MOTION_TH_BY_PREHIST), pPara->u8MdThdByMot, sizeof(pPara->u8MdThdByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_MOTION_TH_X_BY_PREHIST), pPara->u8MdThdByMot, sizeof(pPara->u8MdThdByMot));
            for (j = 0; j < 16; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_MOTION_GAIN_BY_PREHIST + j) = 48 - pPara->u8MdGainByMot[j];
                IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_MOTION_GAIN_X_BY_PREHIST + j) = 48 - pPara->u8MdGainByMot[j];
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HISTW_LUT_M2S), pPara->u16M2SLut, sizeof(pPara->u16M2SLut));
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_4E_1FE) = pPara->u8S2MLumaTh;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_4E_E00) = pPara->u8S2MLumaStep;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_4E_F000) = pPara->u8S2MLumaStr0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_4E_F000 + 1) = pPara->u8S2MLumaStr1;
            IQCFG_U16(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_50_3FFF) = pPara->u16S2MMotTh;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_51_F) = pPara->u8S2MMotStep;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_51_F0) = pPara->u8S2MMotStr0;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_28_51_F0 + 1) = pPara->u8S2MMotStr1;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_HIST_UPDATE_PERIOD_M2S), pPara->u8M2SHistDelayByDiff, sizeof(pPara->u8M2SHistDelayByDiff));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_EE_BLENDING_W), pPara->u8MotShpBlendLut, sizeof(pPara->u8MotShpBlendLut));
            for (j = 0; j < 15; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_MOT_LUT + j) = pPara->u8TfLut[14 - j];
            }
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_TNR_DBG) = handle->IQAPI20.NR3D.bDbgEn;
            IQCFG_U8(handle->iq_api20.IQ_NR3D[i], IQ_NR3D_EN) = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    }

    return 0;
}

MS_S32 IQ_API20_SET_NR3D_EX(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_NR3D_P1(iq_handle_t *handle, MS_U8 isoind)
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

MS_S32 IQ_API20_SET_YCUVM10(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    MI_ISP_IQ_SaturationAutoAttr_t *pVal;
    MS_U8 *pVal2;
    MS_U8 *pVal3;
    IQ_YCUVM10_CFG *pVal4;
    IQ_YCUVM10_CFG *pVal5;
    MS_U8 stMSU8;
    MI_ISP_IQ_OpType_e stISPIQOpTypee;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[3] == 1)
        {
            pVal2 = (handle->iq_api20).IQ_YCUVM10[0].data + 4;
            do
            {
                *pVal2 = ' ';
                pVal3 = pVal2 + 10;
                pVal2[1] = 0;
                pVal2[2] = 0;
                pVal2[3] = ' ';
                pVal2 = pVal3;
            } while (pVal3 != (handle->iq_api20).IQ_COLORTRANS[0].data + 4);
        }
        else if ((handle->IQAPI20).SAT.bEnable == E_SS_IQ_TRUE)
        {
            stISPIQOpTypee = (handle->IQAPI20).SAT.enOpType;
            pVal = &(handle->IQAPI20).SAT.stAuto;
            pVal4 = (handle->iq_api20).IQ_YCUVM10;
            do
            {
                if (stISPIQOpTypee == E_SS_IQ_OP_TYP_AUTO)
                {
                    stMSU8 = pVal->stParaAPI[0].u8SatAllStr;
                }
                else
                {
                    stMSU8 = (handle->IQAPI20).SAT.stManual.stParaAPI.u8SatAllStr;
                }
                pVal4->data[4] = stMSU8;
                pVal = (MI_ISP_IQ_SaturationAutoAttr_t *)(pVal->stParaAPI + 1);
                pVal4->data[5] = 0;
                pVal4->data[6] = 0;
                pVal4->data[7] = stMSU8;
                pVal5 = pVal4 + 1;
                pVal4->data[0] = 0x01;
                pVal4 = pVal5;
            } while ((IQ_COLORTRANS_CFG *)pVal5 != (handle->iq_api20).IQ_COLORTRANS);
        }
        stMSS32 = 0;
    }
    return stMSS32;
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
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_SFT_X), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYSFTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_Y_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_Y_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatByYLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_UV_SFT_X), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySSFTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_UV_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_UV_TBL_Y), handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatBySLUTAdv));
            }
            else
            {
                for (j = 0; j < 6; j++)
                {
                    SatCoring_LUT[j] = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatCoring;
                }
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_SFT_X), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYSFTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_Y_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_Y_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatByYLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_UV_SFT_X), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySSFTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_U_BY_UV_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv));
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_V_BY_UV_TBL_Y), handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv, sizeof(handle->IQAPI20.SAT.stManual.stParaAPI.u8SatBySLUTAdv));
            }
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_Y_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_UV_BY_S_OPT) = 1;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ADJUV[i], IQ_ADJUV_CORING_UV_BY_UV), SatCoring_LUT, sizeof(SatCoring_LUT));
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_DOBC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_S32 s32R, s32Gr, s32Gb, s32B;
    MI_ISP_IQ_DobcParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DOBC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.DOBC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.DOBC.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.DOBC.stAuto.stParaAPI[i] : &handle->IQAPI20.DOBC.stManual.stParaAPI;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_R_OFST) = pPara->u16ValR;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_GR_OFST) = pPara->u16ValGr;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_GB_OFST) = pPara->u16ValGb;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_B_OFST) = pPara->u16ValB;
            if (pPara->bValByYEn == E_SS_IQ_TRUE)
            {
                s32R = 65535 - pPara->u16ValByYR[7];
                s32Gr = 65535 - pPara->u16ValByYG[7];
                s32Gb = 65535 - pPara->u16ValByYG[7];
                s32B = 65535 - pPara->u16ValByYB[7];
            }
            else
            {
                s32R = 65535 - pPara->u16ValR;
                s32Gr = 65535 - pPara->u16ValGr;
                s32Gb = 65535 - pPara->u16ValGb;
                s32B = 65535 - pPara->u16ValB;
            }
            s32R = IQ_MAX(s32R, 1);
            s32Gr = IQ_MAX(s32Gr, 1);
            s32Gb = IQ_MAX(s32Gb, 1);
            s32B = IQ_MAX(s32B, 1);
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_R_GAIN) = (65535 * 1024 + s32R - 1) / s32R;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_GR_GAIN) = (65535 * 1024 + s32Gr - 1) / s32Gr;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_GB_GAIN) = (65535 * 1024 + s32Gb - 1) / s32Gb;
            IQCFG_U16(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_B_GAIN) = (65535 * 1024 + s32B - 1) / s32B;
            for (j = 0; j < 8; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_OFST_R, j) = pPara->u16ValByYR[j];
                IQCFG_U16A(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_OFST_G, j) = pPara->u16ValByYG[j];
                IQCFG_U16A(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_OFST_B, j) = pPara->u16ValByYB[j];
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_STEP_R), pPara->u8ValByYRSft, sizeof(pPara->u8ValByYRSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_STEP_G), pPara->u8ValByYGSft, sizeof(pPara->u8ValByYGSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_LUMA_STEP_B), pPara->u8ValByYBSft, sizeof(pPara->u8ValByYBSft));
            IQCFG_U8(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_BY_LUMA_EN) = pPara->bValByYEn;
            IQCFG_U8(handle->iq_api20.IQ_DOBC[i], IQ_DOBC_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_OBC_P1(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_OBC_P2(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_GE(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MI_ISP_IQ_CrosstalkParam_t *pPara;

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
            pPara = (handle->IQAPI20.CR.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.CR.stAuto.stParaAPI[i] : &handle->IQAPI20.CR.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_SFT) = 31 - pPara->u8Strength;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_Y_LUT), pPara->u8StrengthByY, sizeof(pPara->u8StrengthByY));
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_TH) = pPara->u8Threshold;
            IQCFG_U16(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_TH_OFFSET) = pPara->u16Offset;
            IQCFG_U8(handle->iq_api20.IQ_ANTICT[i], IQ_ANTICT_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_SpikeNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MI_ISP_IQ_NrDespikeParam_t *pPara;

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
            pPara = (handle->IQAPI20.NRDeSpike.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[i] : &handle->IQAPI20.NRDeSpike.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_NR_COEF) = pPara->u8BlendRatio;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_YP_22_STEP), pPara->u16EdgeThByY, sizeof(pPara->u16EdgeThByY));
            for (j = 0; j < 12; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_BLEND_IN, j) = pPara->u16EdgeGain;
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_17_49_FF), pPara->u8StrengthByEdge, sizeof(pPara->u8StrengthByEdge));
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_17_61_F00) = pPara->u8NrSlope;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_17_62_7F) = pPara->u8NrLowerBound;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_17_64_3FF), pPara->u16NrThByY, sizeof(pPara->u16NrThByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_Y_LUT), pPara->u8StrengthByY, sizeof(pPara->u8StrengthByY));
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_17_20_30) = handle->IQAPI20.NRDeSpike.u8DbgMode;
            IQCFG_U8(handle->iq_api20.IQ_SpikeNR[i], IQ_SpikeNR_EN) = 1;
        }
    }

    return 0;
}

static void IQ_EeDeringSum(MS_U16 *pu16Sum, MS_U8 *pu8Sft)
{
    MS_S32 i;

    pu16Sum[0] = 0;
    pu16Sum[1] = s_u16EeSftTbl[IQ_MIN(pu8Sft[0], 15)];
    for (i = 2; i < 9; i++)
    {
        pu16Sum[i] = IQ_MIN(s_u16EeSftTbl[IQ_MIN(pu8Sft[i - 1], 15)] + pu16Sum[i - 1], 65535);
    }
}

MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U16 u16Sum[9];
    MI_ISP_IQ_SharpnessParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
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
            pPara = (handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.SHP.stAuto.stParaAPI[i] : &handle->IQAPI20.SHP.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_BRANCH_STR) = pPara->u8BranchStrength;
            IQCFG_U16(handle->iq_api20.IQ_YEE[i], IQ_YEE_EDGE_GAIN) = pPara->u16EdgeGain;
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_ALL_GAIN) = pPara->u8SharpnessUD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_ALL_GAIN) = pPara->u8SharpnessUD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_ALL_GAIN) = pPara->u8SharpnessUD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_H_DIR_GAIN) = pPara->u8SharpnessD[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_M_DIR_GAIN) = pPara->u8SharpnessD[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_ML_DIR_GAIN) = pPara->u8SharpnessD[2];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DA_STATE_GAIN) = pPara->u8StateByGain[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DA_STATE_COR) = pPara->u8StateByOffset[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_STATE_GAIN) = pPara->u8StateByGain[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_STATE_COR) = pPara->u8StateByOffset[1];
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_Y), pPara->u8StdvByY, sizeof(pPara->u8StdvByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_MOT), pPara->u8StdvByMot, sizeof(pPara->u8StdvByMot));
            for (j = 0; j < 4; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_ALL_S, j) = pPara->u16UDWeiByState[j];
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_DIR_S, j) = pPara->u16DWeiByState[j];
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_ALL), pPara->u16UDWeiByMot, sizeof(pPara->u16UDWeiByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_FREQ_WEI_MOT_DIR), pPara->u16DWeiByMot, sizeof(pPara->u16DWeiByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_A), pPara->u8UDGainByStd, sizeof(pPara->u8UDGainByStd));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_STDV_GAIN_D), pPara->u8DGainByStd, sizeof(pPara->u8DGainByStd));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P_A), pPara->u16UDEdgeKillLutUp, sizeof(pPara->u16UDEdgeKillLutUp));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_P_D), pPara->u16DEdgeKillLutUp, sizeof(pPara->u16DEdgeKillLutUp));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_LABELE_WEI_STR), pPara->u16DRatioByState, sizeof(pPara->u16DRatioByState));
            for (j = 0; j < 7; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_N_A, j) = -pPara->u16UDEdgeKillLutDown[j];
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_ETC_N_D, j) = -pPara->u16DEdgeKillLutDown[j];
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_STDV_GAIN), pPara->u8GainByStd, sizeof(pPara->u8GainByStd));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_STDV_GAIN_SFT_X), pPara->u8GainByStdSft, sizeof(pPara->u8GainByStdSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_P), pPara->u8CorByY, sizeof(pPara->u8CorByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_COR_N), pPara->u8CorByY, sizeof(pPara->u8CorByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_P), pPara->u8SclByY, sizeof(pPara->u8SclByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_SCALE_N), pPara->u8SclByY, sizeof(pPara->u8SclByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_GAIN_BYMOT), pPara->u8GainByMot, sizeof(pPara->u8GainByMot));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_35_70_FF + j) = ~pPara->u8MotGainByY[j];
            }
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_YMIN_IDX) = pPara->u8DerRmNRCnt[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_YMAX_IDX) = pPara->u8DerRmNRCnt[1];
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_PGAIN), pPara->u8DerOverShootGain, sizeof(pPara->u8DerOverShootGain));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_NGAIN), pPara->u8DerUnderShootGain, sizeof(pPara->u8DerUnderShootGain));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_MOT), pPara->u8DerGainByMot, sizeof(pPara->u8DerGainByMot));
            IQ_EeDeringSum(u16Sum, (handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO) ? IQCFG_PTR(handle->iq.IQ_YEE[i], IQ_YEE_DERING_SFT_X) : IQCFG_PTR(handle->iq_sub.IQ_YEE, IQ_YEE_DERING_SFT_X));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_UB, j) = IQ_MIN(u16Sum[j] + pPara->u16DerOverShootLimitByY[j], 2047);
                IQCFG_U16A(handle->iq_api20.IQ_YEE[i], IQ_YEE_DERING_LB, j) = IQ_MINMAX(u16Sum[j] - pPara->u16DerUnderShootLimitByY[j], 0, 2047);
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_ADJBYHUE), pPara->u8StrengthByHue, sizeof(pPara->u8StrengthByHue));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_SAT_TH), pPara->u8StrengthBySat, sizeof(pPara->u8StrengthBySat));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_BRANCH_STDV_GAIN), pPara->u8BranchGainByStd, sizeof(pPara->u8BranchGainByStd));
            IQCFG_U8(handle->iq_api20.IQ_YEE[i], IQ_YEE_EE_DBG_EN) = handle->IQAPI20.SHP.u8DbgMode;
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
    MS_U16 u16Sum[9];
    MI_ISP_IQ_SharpnessExParam_t *pPara;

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
            pPara = (handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.SHP_EX.stAuto.stParaAPI[i] : &handle->IQAPI20.SHP_EX.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_DBG_EN) = handle->IQAPI20.SHP_EX.u8DbgMode;
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_H_ALL_GAIN) = pPara->u8Sharpness[0];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_M_ALL_GAIN) = pPara->u8Sharpness[1];
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_GAIN) = pPara->u8StateByGain;
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_STATE_COR) = pPara->u8StateByOffset;
            for (j = 0; j < 4; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_ALL_S, j) = pPara->u16WeiByState[j];
            }
            IQCFG_U16(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EDGE_GAIN) = pPara->u16EdgeGain;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_Y), pPara->u8StdvByY, sizeof(pPara->u8StdvByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_STDV_GAIN_MOT), pPara->u8StdvByMot, sizeof(pPara->u8StdvByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_FREQ_WEI_MOT_ALL), pPara->u16WeiByMot, sizeof(pPara->u16WeiByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_STDV_GAIN), pPara->u8GainByStd, sizeof(pPara->u8GainByStd));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_STDV_GAIN_SFT_X), pPara->u8GainByStdSft, sizeof(pPara->u8GainByStdSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_COR_P), pPara->u8CorByY, sizeof(pPara->u8CorByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_COR_N), pPara->u8CorByY, sizeof(pPara->u8CorByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_SCALE_P), pPara->u8SclByY, sizeof(pPara->u8SclByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_SCALE_N), pPara->u8SclByY, sizeof(pPara->u8SclByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_GAIN_BYMOT), pPara->u8GainByMot, sizeof(pPara->u8GainByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_PGAIN), pPara->u8DerOverShootGain, sizeof(pPara->u8DerOverShootGain));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_NGAIN), pPara->u8DerUnderShootGain, sizeof(pPara->u8DerUnderShootGain));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_MOT), pPara->u8DerGainByMot, sizeof(pPara->u8DerGainByMot));
            IQ_EeDeringSum(u16Sum, (handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO) ? IQCFG_PTR(handle->iq.IQ_YEE1[i], IQ_YEE1_DERING_SFT_X) : IQCFG_PTR(handle->iq_sub.IQ_YEE1, IQ_YEE1_DERING_SFT_X));
            for (j = 0; j < 9; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_UB, j) = IQ_MIN(u16Sum[j] + pPara->u16DerOverShootLimitByY[j], 2047);
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_DERING_LB, j) = IQ_MINMAX(u16Sum[j] - pPara->u16DerUnderShootLimitByY[j], 0, 2047);
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_ADJBYHUE), pPara->u8StrengthByHue, sizeof(pPara->u8StrengthByHue));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EE_SAT_TH), pPara->u8StrengthBySat, sizeof(pPara->u8StrengthBySat));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_P), pPara->u16EdgeKillLutUp, sizeof(pPara->u16EdgeKillLutUp));
            for (j = 0; j < 7; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_N, j) = -pPara->u16EdgeKillLutDown[j];
            }
            for (j = 0; j < 6; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_ETC_SFT_X + j) = IQ_MIN(pPara->u8EdgeKillLutSft[j], 15);
            }
            IQCFG_U8(handle->iq_api20.IQ_YEE1[i], IQ_YEE1_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_DARKSHADING(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 stU8;

    if (handle->iq_op != IQ_OP_STOP)
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x38] == 1)
        {
            (handle->iq_api20).IQ_DARK_SHADING[0].data[0] = 0;
        }
        else if ((handle->IQAPI20).DARK_SHADING.bEnable == E_SS_IQ_TRUE)
        {
            *(MI_U16 *)((handle->iq_api20).IQ_DARK_SHADING[0].data + 9) =
                (handle->IQAPI20).DARK_SHADING.stManual.stParaAPI.u16Radius;
            stU8 = (handle->IQAPI20).DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary;
            (handle->iq_api20).IQ_DARK_SHADING[0].data[0] = 0x01;
            (handle->iq_api20).IQ_DARK_SHADING[0].data[0x11] = stU8;
        }
        return 0;
    }
    return -1;
}

MS_S32 LutGen_GAMA_EFFECT(iq_handle_t *handle, MS_U16 *LutO, MS_U16 *LutI, MS_U16 *u16GamaLut, MS_U32 Lev_bri, MS_U32 Lev_lig, MS_U32 Lev_cst)
{
    u16 *pu16Val;
    MS_U8 *pVal;
    int s32Val;
    MS_U16 *pVal2;
    u32 u32Val;
    u32 u32Val2;
    u16 *pu16Val2;
    u32 u32Val3;
    u32 u32Val4;
    u32 u32Val5;
    int s32Val2;
    u32 u32Val6;

    u32Val5 = Lev_cst + 14;
    if (u32Val5 < 14)
    {
        u32Val5 = 14;
    }
    else if (u32Val5 > 0x71)
    {
        u32Val5 = 0x72;
    }
    u32Val4 = Lev_bri + 14;
    if (u32Val4 < 14)
    {
        u32Val4 = 14;
    }
    else if (u32Val4 > 0x71)
    {
        u32Val4 = 0x72;
    }
    u32Val3 = Lev_lig + 14;
    if (u32Val3 < 14)
    {
        u32Val3 = 14;
    }
    else if (u32Val3 > 0x71)
    {
        u32Val3 = 0x72;
    }
    if (Lev_cst < 0x32)
    {
        pVal2 = (handle->GAMA_BUFF).CstMAXI3 + 0xff;
        u32Val6 = 0;
        do
        {
            pVal2++;
            s32Val2 = (u32Val6 & 0x3fff) << 2;
            if (u32Val6 == 0xff)
            {
                s32Val2 = 0x3ff;
            }
            u32Val = (u32)*pVal2 * (0x40 - u32Val5) + u32Val5 * s32Val2;
            u16GamaLut[u32Val6] = (MS_U16)(u32Val * 0x400 >> 0x10);
            if ((u32Val6 != 0) && ((u32Val & 0x3fffff) >> 6 <= (u32)u16GamaLut[u32Val6 - 1]))
            {
                u32Val = u16GamaLut[u32Val6 - 1] + 1;
                if (u32Val > 0x3fe)
                {
                    u32Val = 0x3ff;
                }
                u16GamaLut[u32Val6] = (MS_U16)u32Val;
            }
            u32Val6++;
        } while (u32Val6 != 0x100);
    }
    else
    {
        pVal = (handle->ne0).cal_motion_th[15] + 10;
        u32Val6 = 0;
        do
        {
            pVal += 2;
            s32Val2 = (u32Val6 & 0x3fff) << 2;
            if (u32Val6 == 0xff)
            {
                s32Val2 = 0x3ff;
            }
            u32Val = (u32) * (u16 *)pVal * (u32Val5 - 0x40) + s32Val2 * (0x80 - u32Val5);
            u32Val2 = (u32Val & 0x3fffff) >> 6;
            u16GamaLut[u32Val6] = (MS_U16)(u32Val * 0x400 >> 0x10);
            if ((u32Val6 != 0) && (u32Val2 == u16GamaLut[u32Val6 - 1]))
            {
                u32Val2++;
                if (u32Val2 > 0x3fe)
                {
                    u32Val2 = 0x3ff;
                }
                u16GamaLut[u32Val6] = (MS_U16)u32Val2;
            }
            u32Val6++;
        } while (u32Val6 != 0x100);
    }
    if ((int)u32Val4 < 0x41)
    {
        u32Val5 = -((int)((0x40 - u32Val4) * 500) / 0x32);
    }
    else
    {
        u32Val5 = ((u32Val4 - 0x40) * 500) / 0x32;
    }
    pu16Val2 = u16GamaLut + -1;
    do
    {
        pu16Val2++;
        s32Val2 = u32Val3 * 6 + -0x180 + ((u32Val5 + 1000) * (u32)*pu16Val2 + 500) / 1000;
        if (s32Val2 > 0x3fe)
        {
            s32Val2 = 0x3ff;
        }
        *pu16Val2 = (u16)s32Val2 & ~(u16)(s32Val2 >> 0x1f);
    } while (u16GamaLut + 0xff != pu16Val2);
    s32Val2 = 0;
    pu16Val2 = LutO + -1;
    do
    {
        s32Val = (u16GamaLut[s32Val2] * 0xff + 0x1ff) / 0x3ff;
        u32Val5 = (u32)LutI[s32Val];
        if (u32Val5 > 0x3fe)
        {
            u32Val5 = 0x3ff;
        }
        pu16Val = pu16Val2 + 1;
        *pu16Val = (u16)u32Val5;
        if ((s32Val2 != 0) && (u32Val5 <= *pu16Val2))
        {
            u32Val5 = *pu16Val2 + 1;
            if (u32Val5 > 0x3fe)
            {
                u32Val5 = 0x3ff;
            }
            *pu16Val = (u16)u32Val5;
        }
        s32Val2++;
        pu16Val2 = pu16Val;
    } while (s32Val2 != 0x100);
    return 0;
}

MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind)
{
    IQ_EN stIQEN;
    MS_U16 *LutO;
    MS_U16 *u16GamaLut;
    MS_U8 *pVal;
    MI_ISP_IQ_BrightnessAutoAttr_t *pVal2;
    MI_ISP_IQ_LightnessAutoAttr_t *pVal3;
    void *src;
    MI_ISP_IQ_ContrastAutoAttr_t *pVal4;
    MI_S16 *pVal5;
    MS_U32 *pVal6;
    API20_IQ_CFG *pVal7;
    MS_U32 *pVal8;
    int s32Val;
    MI_ISP_IQ_Bool_e stISPIQBoole;
    MI_S16 *pVal9;
    MI_ISP_IQ_Bool_e stISPIQBoole2;
    MS_U32 *pVal10;
    MS_U8 *pVal11;
    MS_U8 *pVal12;
    MI_ISP_IQ_Bool_e stISPIQBoole3;
    MS_U32 stMSU32;
    int s32Val2;
    MS_U32 stMSU322;
    MS_U32 stMSU323;
    MI_S16 *pVal13;

    LutO = CamOsMemCalloc(1, 0x200);
    u16GamaLut = CamOsMemCalloc(1, 0x200);
    if (handle->iq_op == IQ_OP_STOP)
    {
        if (LutO != (MS_U16 *)0)
        {
            CamOsMemRelease(LutO);
        }
        if (u16GamaLut != (MS_U16 *)0)
        {
            CamOsMemRelease(u16GamaLut);
        }
        return -1;
    }
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x17] == 1)
    {
        for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
        {
            (handle->iq_api20).IQ_YUVGAMA[s32Val].data[0] = 0;
        }
        goto next3;
    }
    pVal12 = (handle->iq_api20).IQ_YUVGAMA[0].data + 2;
    if ((handle->IQAPI20).YUVGMA.bEnable == E_SS_IQ_TRUE)
    {
        if ((handle->IQAPI20).YUVGMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            pVal9 = (handle->IQAPI20).YUVGMA.stAuto.stParaAPI[0].s16LutV;
            s32Val = 0;
            do
            {
                CamOsMemcpy(pVal12, (MI_ISP_IQ_YuvGammaParam_t *)(pVal9 + -0x180), 0x200);
                pVal = pVal12 + 0x1fe;
                pVal5 = pVal9 + -0x80;
                do
                {
                    pVal13 = pVal5 + 1;
                    *(MI_S16 *)(pVal + 2) = *pVal5 + 0x200;
                    *(MI_S16 *)(pVal + 0x102) = pVal5[0x80] + 0x200;
                    pVal += 2;
                    pVal5 = pVal13;
                } while (pVal13 != pVal9);
                s32Val += 0x40b;
                pVal12 += 0x40b;
                pVal9 += 0x200;
            } while (s32Val != 0x40b0);
        }
        else
        {
            s32Val = 0;
            do
            {
                CamOsMemcpy(pVal12, &(handle->IQAPI20).YUVGMA.stManual, 0x200);
                pVal = pVal12 + 0x1fe;
                pVal9 = (handle->IQAPI20).YUVGMA.stManual.stParaAPI.s16LutU;
                do
                {
                    pVal5 = pVal9 + 1;
                    *(MI_S16 *)(pVal + 2) = *pVal9 + 0x200;
                    *(MI_S16 *)(pVal + 0x102) = pVal9[0x80] + 0x200;
                    pVal += 2;
                    pVal9 = pVal5;
                } while (pVal5 != (handle->IQAPI20).YUVGMA.stManual.stParaAPI.s16LutV);
                s32Val += 0x40b;
                pVal12 += 0x40b;
            } while (s32Val != 0x40b0);
        }
        for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
        {
            (handle->iq_api20).IQ_YUVGAMA[s32Val].data[0] = 0x01;
        }
    }
    else
    {
        do
        {
            CamOsMemcpy(pVal12, pVal12 + -0x1bf6f, 0x200);
            CamOsMemcpy(pVal12 + 0x200, pVal12 + -0x1bd6f, 0x100);
            pVal = pVal12 + 0x300;
            src = pVal12 + -0x1bc6f;
            pVal12 += 0x40b;
            CamOsMemcpy(pVal, src, 0x100);
        } while (pVal12 != (handle->iq_api20).IQ_YCUVM10[0].data + 2);
    }
    stISPIQBoole = (handle->IQAPI20).BRI.bEnable;
    stISPIQBoole3 = (handle->IQAPI20).LIG.bEnable;
    if (stISPIQBoole == E_SS_IQ_FALSE)
    {
        if ((stISPIQBoole3 != E_SS_IQ_FALSE) || ((handle->IQAPI20).CST.bEnable != E_SS_IQ_FALSE))
        {
        next:
            pVal7 = &handle->iq_api20;
            do
            {
                pVal8 = pVal7->IQ_LEV_BRI;
                pVal7->IQ_LEV_BRI[0] = 0x32;
                pVal7 = (API20_IQ_CFG *)(pVal8 + 1);
            } while ((API20_IQ_CFG *)(pVal8 + 1) != (API20_IQ_CFG *)(handle->iq_api20).IQ_LEV_LIG);
            goto next2;
        }
        if ((handle->IQAPI20).YUVGMA.bEnable == E_SS_IQ_FALSE)
        {
            stIQEN = handle->bYUVGammaEnInit;
            for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
            {
                (handle->iq_api20).IQ_YUVGAMA[s32Val].data[0] = (char)stIQEN;
            }
        }
    }
    else
    {
        if (stISPIQBoole != E_SS_IQ_TRUE)
            goto next;
        pVal8 = (handle->iq_api20).IQ_LEV_LIG;
        if ((handle->IQAPI20).BRI.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            pVal2 = &(handle->IQAPI20).BRI.stAuto;
            pVal7 = &handle->iq_api20;
            do
            {
                pVal10 = pVal7->IQ_LEV_BRI;
                pVal7->IQ_LEV_BRI[0] = pVal2->stParaAPI[0].u32Lev;
                pVal2 = (MI_ISP_IQ_BrightnessAutoAttr_t *)(pVal2->stParaAPI + 1);
                pVal7 = (API20_IQ_CFG *)(pVal10 + 1);
            } while ((API20_IQ_CFG *)(pVal10 + 1) != (API20_IQ_CFG *)pVal8);
        }
        else
        {
            stMSU32 = (handle->IQAPI20).BRI.stManual.stParaAPI.u32Lev;
            pVal7 = &handle->iq_api20;
            do
            {
                pVal10 = pVal7->IQ_LEV_BRI;
                pVal7->IQ_LEV_BRI[0] = stMSU32;
                pVal7 = (API20_IQ_CFG *)(pVal10 + 1);
            } while ((API20_IQ_CFG *)(pVal10 + 1) != (API20_IQ_CFG *)pVal8);
        }
    next2:
        pVal8 = (handle->iq_api20).IQ_LEV_LIG;
        pVal10 = (handle->iq_api20).IQ_LEV_CST;
        if (stISPIQBoole3 == E_SS_IQ_TRUE)
        {
            if ((handle->IQAPI20).LIG.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                pVal3 = &(handle->IQAPI20).LIG.stAuto;
                do
                {
                    pVal6 = pVal8 + 1;
                    *pVal8 = pVal3->stParaAPI[0].u32Lev;
                    pVal3 = (MI_ISP_IQ_LightnessAutoAttr_t *)(pVal3->stParaAPI + 1);
                    pVal8 = pVal6;
                } while (pVal10 != pVal6);
            }
            else
            {
                stMSU32 = (handle->IQAPI20).LIG.stManual.stParaAPI.u32Lev;
                do
                {
                    pVal6 = pVal8 + 1;
                    *pVal8 = stMSU32;
                    pVal8 = pVal6;
                } while (pVal6 != pVal10);
            }
        }
        else
        {
            do
            {
                pVal6 = pVal8 + 1;
                *pVal8 = 0x32;
                pVal8 = pVal6;
            } while (pVal6 != pVal10);
        }
        pVal12 = (handle->iq_api20).IQ_CCM_CCMSat;
        if ((handle->IQAPI20).CST.bEnable == E_SS_IQ_TRUE)
        {
            if ((handle->IQAPI20).CST.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                pVal4 = &(handle->IQAPI20).CST.stAuto;
                do
                {
                    pVal8 = pVal10 + 1;
                    *pVal10 = pVal4->stParaAPI[0].u32Lev;
                    pVal4 = (MI_ISP_IQ_ContrastAutoAttr_t *)(pVal4->stParaAPI + 1);
                    pVal10 = pVal8;
                } while (pVal8 != (MS_U32 *)pVal12);
            }
            else
            {
                stMSU32 = (handle->IQAPI20).CST.stManual.stParaAPI.u32Lev;
                do
                {
                    pVal8 = pVal10 + 1;
                    *pVal10 = stMSU32;
                    pVal10 = pVal8;
                } while (pVal8 != (MS_U32 *)pVal12);
            }
        }
        else
        {
            do
            {
                pVal8 = pVal10 + 1;
                *pVal10 = 0x32;
                pVal10 = pVal8;
            } while ((MS_U32 *)pVal12 != pVal8);
        }
        for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
        {
            (handle->iq_api20).IQ_YUVGAMA[s32Val].data[0] = 0x01;
        }
    }
    pVal12 = (handle->iq_api20).IQ_YUVGAMA[0].data + 0x200;
    pVal7 = &handle->iq_api20;
    stMSU32 = 0x32;
    s32Val2 = 0;
    stMSU322 = 0x32;
    stMSU323 = 0x32;
    do
    {
        stISPIQBoole = (handle->IQAPI20).BRI.bEnable;
        if ((stISPIQBoole == E_SS_IQ_TRUE) && ((handle->IQAPI20).BYPASS.BypassCHK[11] == 0))
        {
            stMSU323 = pVal7->IQ_LEV_BRI[0];
        }
        stISPIQBoole3 = (handle->IQAPI20).LIG.bEnable;
        if ((stISPIQBoole3 == E_SS_IQ_TRUE) && ((handle->IQAPI20).BYPASS.BypassCHK[12] == 0))
        {
            stMSU32 = pVal7->IQ_LEV_LIG[0];
        }
        stISPIQBoole2 = (handle->IQAPI20).CST.bEnable;
        if ((stISPIQBoole2 == E_SS_IQ_TRUE) && ((handle->IQAPI20).BYPASS.BypassCHK[13] == 0))
        {
            stMSU322 = pVal7->IQ_LEV_CST[0];
        }
        if (((stISPIQBoole == E_SS_IQ_TRUE) || (stISPIQBoole3 == E_SS_IQ_TRUE)) || (stISPIQBoole2 == E_SS_IQ_TRUE))
        {
            LutGen_GAMA_EFFECT(handle, LutO, (MS_U16 *)(pVal12 + -0x1fe), u16GamaLut, stMSU323, stMSU32,
                               stMSU322);
            CamOsMemcpy(pVal12 + -0x1fe, LutO, 0x200);
        }
        else
        {
            pVal11 = pVal12 + -0x200;
            pVal = pVal11;
            do
            {
                pVal += 2;
                pVal11 += 2;
                *(u16 *)pVal11 = *(u16 *)pVal;
            } while (pVal12 != pVal);
        }
        pVal12 += 0x40b;
        pVal7 = (API20_IQ_CFG *)(pVal7->IQ_LEV_BRI + 1);
        s32Val2 += 0x40b;
    } while (s32Val2 != 0x40b0);
next3:
    if (LutO != (MS_U16 *)0)
    {
        CamOsMemRelease(LutO);
    }
    if (u16GamaLut != (MS_U16 *)0)
    {
        CamOsMemRelease(u16GamaLut);
    }
    return 0;
}

MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MI_ISP_IQ_NrLumaAdvParam_t *pPara;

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
        return 0;
    }

    for (i = 0; i < ISO_INDMAX; i++)
    {
        IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EN) = 1;
    }

    if (handle->IQAPI20.GNR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.GNR.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.GNR.stAuto.stParaAPI[i] : &handle->IQAPI20.GNR.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_LCNT) = IQ_SUBCLIP(12, pPara->u8HotPixCnt);
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_30_6F_2) = (handle->IQAPI20.GNR.bLowPowerModeEn == E_SS_IQ_FALSE) ? 1 : 0;
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_DCNT) = pPara->u8DarkPixCnt;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_LTH), pPara->u8HotPix, sizeof(pPara->u8HotPix));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DFT_DTH), pPara->u8DarkPix, sizeof(pPara->u8DarkPix));
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGE_DBG_EN) = handle->IQAPI20.GNR.u8DbgMode;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT), pPara->u16EdgeThByLuma, sizeof(pPara->u16EdgeThByLuma));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_LUMA_DIST), pPara->u8LumaSft, sizeof(pPara->u8LumaSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT), pPara->u8EdgeThByMot, sizeof(pPara->u8EdgeThByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_EDGT_BY_MOT_LUT1), pPara->u8EdgeThByMot1, sizeof(pPara->u8EdgeThByMot1));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DIST_SFT_X), pPara->u8EdgeThByRadius_Sft, sizeof(pPara->u8EdgeThByRadius_Sft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_DIST_LUT_Y), pPara->u8EdgeThByRadius, sizeof(pPara->u8EdgeThByRadius));
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR) = IQ_SUBCLIP(128, pPara->u8SF1_str);
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR + 1) = IQ_SUBCLIP(128, pPara->u8SF2_str);
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOX) = pPara->u8SF3_KerStr;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMOW), pPara->u8SF3_KerWei, sizeof(pPara->u8SF3_KerWei));
            for (j = 0; j < 8; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_LUMA_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF3_StrByLuma[j]);
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_DIR_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF3_StrByDir[j]);
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1_STR_BY_LUMA_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF4_StrByLuma[j]);
            }
            for (j = 0; j < 16; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_MOT_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF3_StrByMot[j]);
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1_STR_BY_MOT_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF4_StrByMot[j]);
            }
            for (j = 0; j < 24; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_HUE_LUT + j) = IQ_SUBCLIP(128, pPara->u8SF3_StrByHue[j]);
            }
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH) = pPara->u8SF3_StrByHue_SatTh[0];
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_STR_BY_SAT_TH + 1) = pPara->u8SF3_StrByHue_SatTh[1];
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_STR_BY_DIR_SFT), pPara->u8SF3_StrByDir_Sft, sizeof(pPara->u8SF3_StrByDir_Sft));
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1X) = pPara->u8SF4_KerStr;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO1W), pPara->u8SF4_KerWei, sizeof(pPara->u8SF4_KerWei));
            IQCFG_U16A(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR, 0) = pPara->u16Strength[0];
            IQCFG_U16A(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR, 1) = pPara->u16Strength[1];
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR_BY_MOT_LUT), pPara->u8StrengthByMot, sizeof(pPara->u8StrengthByMot));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_GNR[i], IQ_GNR_NRSTR_BY_LUMA_LUT), pPara->u8StrengthByLuma, sizeof(pPara->u8StrengthByLuma));
            IQCFG_U8(handle->iq_api20.IQ_GNR[i], IQ_GNR_SMO_WEI_E2) = pPara->u8CombinationRatio;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind)
{
    s16 s16Val;
    MS_S32 stMSS32;
    MI_ISP_IQ_HsvAutoAttr_t *pVal;
    MI_ISP_IQ_OpType_e stISPIQOpTypee;
    MS_U8 *pVal2;
    int s32Val;
    u8 *pu8Val;
    u8 u8Val;
    MI_ISP_IQ_HsvManualAttr_t *pVal3;
    u8 u8Val2;
    s16 s16Val2;
    MI_ISP_IQ_HsvAutoAttr_t *pVal4;
    MS_U8 *pVal5;
    u16 u16Val;
    u16 u16Val2;
    MI_ISP_IQ_HsvManualAttr_t *pVal6;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x14] == 1)
        {
            for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
            {
                (handle->iq_api20).IQ_HSV[s32Val].data[0] = 0;
            }
        }
        else if ((handle->IQAPI20).HSV.bEnable == E_SS_IQ_TRUE)
        {
            stISPIQOpTypee = (handle->IQAPI20).HSV.enOpType;
            pVal = &(handle->IQAPI20).HSV.stAuto;
            pVal2 = (handle->iq_api20).IQ_HSV[0].data + 1;
            do
            {
                if (stISPIQOpTypee == E_SS_IQ_OP_TYP_AUTO)
                {
                    s32Val = 0x18;
                    pu8Val = pVal2 + -0x978c;
                    pVal4 = pVal;
                    pVal5 = pVal2;
                    do
                    {
                        s16Val = pVal4->stParaAPI[0].s16HueLut[0];
                        if (s16Val < -0x40)
                        {
                            u8Val2 = 0xc0;
                        next:
                            u8Val2 = -u8Val2 | 0x80;
                        }
                        else
                        {
                            s16Val2 = s16Val;
                            if (s16Val > 0x3f)
                            {
                                s16Val2 = 0x40;
                            }
                            u8Val2 = (u8)s16Val2;
                            if (s16Val < 0)
                                goto next;
                        }
                        s16Val = pVal4->stParaAPI[0].s16HueLut_ForUnitCCM[0];
                        if (s16Val < -0x40)
                        {
                            u8Val = 0xc0;
                        next2:
                            u8Val = -u8Val | 0x80;
                        }
                        else
                        {
                            s16Val2 = s16Val;
                            if (s16Val > 0x3f)
                            {
                                s16Val2 = 0x40;
                            }
                            u8Val = (u8)s16Val2;
                            if (s16Val < 0)
                                goto next2;
                        }
                        u16Val = pVal4->stParaAPI[0].u16SatLut[0];
                        u16Val2 = pVal4->stParaAPI[0].u16SatLut_ForUnitCCM[0];
                        *pVal5 = u8Val2;
                        if (u16Val > 0xfe)
                        {
                            u16Val = 0xff;
                        }
                        pVal5[0x18] = (MS_U8)u16Val;
                        if (u16Val2 > 0xfe)
                        {
                            u16Val2 = 0xff;
                        }
                        s32Val = s32Val + -1;
                        *pu8Val = u8Val;
                        pu8Val[0x18] = (u8)u16Val2;
                        pu8Val++;
                        pVal4 = (MI_ISP_IQ_HsvAutoAttr_t *)(pVal4->stParaAPI[0].s16HueLut + 1);
                        pVal5++;
                    } while (s32Val != 0);
                }
                else
                {
                    pu8Val = pVal2 + -0x978c;
                    pVal3 = &(handle->IQAPI20).HSV.stManual;
                    pVal5 = pVal2;
                    do
                    {
                        pVal6 = (MI_ISP_IQ_HsvManualAttr_t *)((pVal3->stParaAPI).s16HueLut + 1);
                        s16Val = (pVal3->stParaAPI).s16HueLut[0];
                        if (s16Val < -0x40)
                        {
                            u8Val2 = 0xc0;
                        next3:
                            u8Val2 = -u8Val2 | 0x80;
                        }
                        else
                        {
                            s16Val2 = s16Val;
                            if (s16Val > 0x3f)
                            {
                                s16Val2 = 0x40;
                            }
                            u8Val2 = (u8)s16Val2;
                            if (s16Val < 0)
                                goto next3;
                        }
                        s16Val = (pVal3->stParaAPI).s16HueLut_ForUnitCCM[0];
                        if (s16Val < -0x40)
                        {
                            u8Val = 0xc0;
                        next4:
                            u8Val = -u8Val | 0x80;
                        }
                        else
                        {
                            s16Val2 = s16Val;
                            if (s16Val > 0x3f)
                            {
                                s16Val2 = 0x40;
                            }
                            u8Val = (u8)s16Val2;
                            if (s16Val < 0)
                                goto next4;
                        }
                        u16Val = (pVal3->stParaAPI).u16SatLut[0];
                        u16Val2 = (pVal3->stParaAPI).u16SatLut_ForUnitCCM[0];
                        *pVal5 = u8Val2;
                        if (u16Val > 0xfe)
                        {
                            u16Val = 0xff;
                        }
                        pVal5[0x18] = (MS_U8)u16Val;
                        if (u16Val2 > 0xfe)
                        {
                            u16Val2 = 0xff;
                        }
                        *pu8Val = u8Val;
                        pu8Val[0x18] = (u8)u16Val2;
                        pu8Val++;
                        pVal3 = pVal6;
                        pVal5++;
                    } while (pVal6 !=
                             (MI_ISP_IQ_HsvManualAttr_t *)(handle->IQAPI20).HSV.stManual.stParaAPI.u16SatLut);
                }
                ((IQ_HSV_CFG *)(pVal2 + -1))->data[0] = 0x01;
                pVal2 += 0x33;
                pVal = (MI_ISP_IQ_HsvAutoAttr_t *)(pVal->stParaAPI + 1);
            } while (pVal2 != (handle->iq_api20).IQ_GAMA_C2A_ISP[0].data + 1);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 LutGen_WDR_BG_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    return 0;
}

MS_S32 LutGen_WDR_BG2_TRANS(MS_U8 *LutSft, MS_U16 *LutV)
{
    return 0;
}

MS_S32 LutGen_WDR_BG2_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    return 0;
}

MS_S32 LutGen_WDR_BG2LY1_WEIGHT(MS_U8 FltCoef, MS_U8 LocalDetailEnhance, MS_U8 *LutSft, MS_U16 *LutV)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDR_LTM(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 u8Tone;
    MI_ISP_IQ_WdrCurveFullParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        return 0;
    }

    for (i = 0; i < ISO_INDMAX; i++)
    {
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE)
        {
            pPara = (handle->IQAPI20.WDRCurveFull.enOpType[0] == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i] : &handle->IQAPI20.WDRCurveFull.stManual.stParaAPI;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), pPara->u8GlobalToneSft, sizeof(pPara->u8GlobalToneSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), pPara->u16GlobalToneLut, sizeof(pPara->u16GlobalToneLut));
        }
        else
        {
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_S), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_S), 31);
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_FB_V), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_FB_V), 64);
        }

        if (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)
        {
            pPara = (handle->IQAPI20.WDRCurveFull.enOpType[1] == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i] : &handle->IQAPI20.WDRCurveFull.stManual.stParaAPI;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_C), pPara->u16Curve1, sizeof(pPara->u16Curve1));
        }
        else
        {
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SAT_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[0], IQ_WDRLOC_SAT_C), 66);
        }

        if (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            pPara = (handle->IQAPI20.WDRCurveFull.enOpType[2] == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[i] : &handle->IQAPI20.WDRCurveFull.stManual.stParaAPI;
            for (j = 0; j < 32; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, j) = IQ_MIN(pPara->u16Curve2[j] * 16, 65535);
            }
            IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C, 32) = 65535;
        }
        else
        {
            u8Tone = 0;
            if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
            {
                u8Tone = (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO) ? handle->IQAPI20.WDR.stAuto.stParaAPI[i].u8GlobalDarkToneEnhance : handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance;
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[IQ_MIN(u8Tone, 15)], IQ_WDRLOC_LINEAR_C), 66);
        }
    }

    handle->DefogCurve.bFixedInit = 0;
    handle->DefogCurve.bTargetInit = 0;

    return 0;
}

MS_S32 IQ_API20_SET_STITCH_LPF(iq_handle_t *handle)
{
    return 0;
}

MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    u32 u32Val;
    int s32Val;
    u32 u32Val2;
    int s32Val2;
    u32 u32Val3;
    MI_ISP_IQ_RgbGammaManualAttr_t *pVal;
    MI_ISP_IQ_RgbGammaManualAttr_t *pVal2;
    u32 u32Val4;
    MI_U16 *pVal3;
    MS_U8 *pVal4;
    MI_ISP_IQ_RgbGammaAutoAttr_t *pVal5;
    MI_ISP_IQ_AdaptiveGammaType_t *pVal6;
    MS_U8 *pVal7;
    MI_ISP_IQ_RgbGammaAutoAttr_t *pVal8;
    int s32Val3;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
        {
            handle->D3DCount = handle->D3DCounterThr;
        }
        if ((handle->IQAPI20).BYPASS.BypassCHK[14] == 1)
        {
            for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
            {
                (handle->iq_api20).IQ_GAMA_C2A_ISP[s32Val].data[0] = 0;
            }
        }
        else if ((handle->IQAPI20).GMA.bEnable == E_SS_IQ_TRUE)
        {
            pVal6 = &(handle->IQAPI20).ADAPT_GMA;
            pVal8 = &(handle->IQAPI20).GMA.stAuto;
            pVal7 = (handle->iq_api20).IQ_HSV[15].data + 0x32;
            s32Val3 = 0;
            u32Val2 = (handle->IqInput->nGMBlendRatio - 1) & 0xffff;
            if (u32Val2 > 1024)
            {
                u32Val2 = 512;
            }
            s32Val = 0x400 - u32Val2;
            do
            {
                if ((handle->IQAPI20).GMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    pVal3 = (handle->IQAPI20).ADAPT_GMA.u16BTGamma;
                    pVal4 = pVal7;
                    pVal5 = pVal8;
                    do
                    {
                        u32Val3 = (u32)pVal5->stParaAPI[0].u16LutR[0];
                        u32Val = (u32)pVal5->stParaAPI[0].u16LutG[0];
                        u32Val4 = (u32)pVal5->stParaAPI[0].u16LutB[0];
                        if (pVal6->bEnable == E_SS_IQ_TRUE)
                        {
                            if (u32Val2 < 0x200)
                            {
                                s32Val2 = (0x200 - u32Val2) * (u32)*pVal3;
                                u32Val3 = u32Val3 * u32Val2 + s32Val2;
                                u32Val = u32Val * u32Val2 + s32Val2;
                                u32Val4 = u32Val4 * u32Val2 + s32Val2;
                            }
                            else
                            {
                                if (u32Val2 == 0x200)
                                    goto next;
                                s32Val2 = (u32Val2 - 0x200) * (u32)pVal3[0x100];
                                u32Val3 = u32Val3 * s32Val + s32Val2;
                                u32Val = u32Val * s32Val + s32Val2;
                                u32Val4 = u32Val4 * s32Val + s32Val2;
                            }
                            u32Val3 >>= 9;
                            u32Val >>= 9;
                            u32Val4 >>= 9;
                        }
                    next:
                        pVal3++;
                        if (u32Val3 > 0x3fe)
                        {
                            u32Val3 = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 2) = (s16)u32Val3;
                        if (u32Val > 0x3fe)
                        {
                            u32Val = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 0x202) = (s16)u32Val;
                        if (u32Val4 > 0x3fe)
                        {
                            u32Val4 = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 0x402) = (s16)u32Val4;
                        pVal4 += 2;
                        pVal5 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(pVal5->stParaAPI[0].u16LutR + 1);
                    } while ((handle->IQAPI20).ADAPT_GMA.u16DTGamma != pVal3);
                }
                else
                {
                    pVal = &(handle->IQAPI20).GMA.stManual;
                    pVal4 = pVal7;
                    do
                    {
                        pVal2 = (MI_ISP_IQ_RgbGammaManualAttr_t *)((pVal->stParaAPI).u16LutR + 1);
                        u32Val3 = (u32)(pVal->stParaAPI).u16LutR[0];
                        u32Val = (u32)(pVal->stParaAPI).u16LutG[0];
                        u32Val4 = (u32)(pVal->stParaAPI).u16LutB[0];
                        if (pVal6->bEnable == E_SS_IQ_TRUE)
                        {
                            if (u32Val2 < 0x200)
                            {
                                s32Val2 = (0x200 - u32Val2) * (u32) * (u16 *)((int)(pVal + 12) + 0x20c);
                                u32Val3 = u32Val3 * u32Val2 + s32Val2;
                                u32Val = u32Val * u32Val2 + s32Val2;
                                u32Val4 = u32Val4 * u32Val2 + s32Val2;
                            }
                            else
                            {
                                if (u32Val2 == 0x200)
                                    goto next2;
                                s32Val2 = (u32Val2 - 0x200) * (u32) * (u16 *)((int)(pVal + 12) + 0x40c);
                                u32Val3 = u32Val3 * s32Val + s32Val2;
                                u32Val = u32Val * s32Val + s32Val2;
                                u32Val4 = u32Val4 * s32Val + s32Val2;
                            }
                            u32Val3 >>= 9;
                            u32Val >>= 9;
                            u32Val4 >>= 9;
                        }
                    next2:
                        if (u32Val3 > 0x3fe)
                        {
                            u32Val3 = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 2) = (s16)u32Val3;
                        if (u32Val > 0x3fe)
                        {
                            u32Val = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 0x202) = (s16)u32Val;
                        if (u32Val4 > 0x3fe)
                        {
                            u32Val4 = 0x3ff;
                        }
                        *(s16 *)(pVal4 + 0x402) = (s16)u32Val4;
                        pVal = pVal2;
                        pVal4 += 2;
                    } while ((MI_ISP_IQ_RgbGammaManualAttr_t *)(handle->IQAPI20).GMA.stManual.stParaAPI.u16LutG != pVal2);
                }
                pVal7[1] = 1;
                s32Val3 += 0x606;
                pVal7 += 0x606;
                pVal8 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(pVal8->stParaAPI + 1);
            } while (s32Val3 != 0x6060);
        }
        else
        {
            CamOsMemcpy((handle->iq_api20).IQ_GAMA_C2A_ISP, (handle->iq).IQ_GAMA_C2A_ISP, 0x6060);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_WDR_GBL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_PFC_EX(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_RGBIR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_ThermalIR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_R2Y(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    MI_ISP_IQ_R2YManualAttr_t *pVal;
    MS_U8 *pVal2;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x22] == 1)
        {
            (handle->iq_api20).IQ_R2Y[0].data[0] = 0;
        }
        else if ((handle->IQAPI20).R2Y.bEnable == E_SS_IQ_TRUE)
        {
            (handle->iq_api20).IQ_R2Y[0].data[0x13] = (handle->IQAPI20).R2Y.stManual.stParaAPI.u8AddY16;
            pVal2 = (handle->iq_api20).IQ_GAMA_C2A_ISP[15].data + 0x605;
            pVal = &(handle->IQAPI20).R2Y.stManual;
            do
            {
                pVal2 += 2;
                *(MI_U16 *)pVal2 = (pVal->stParaAPI).u16Matrix[0];
                pVal = (MI_ISP_IQ_R2YManualAttr_t *)((pVal->stParaAPI).u16Matrix + 1);
            } while (pVal2 != (handle->iq_api20).IQ_R2Y[0].data + 0x11);
            (handle->iq_api20).IQ_R2Y[0].data[0] = 0x01;
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_COLORTRANS(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, r, c, k;
    MS_S32 s32Yuv2Rgb[3][3] = {{256, 0, 359}, {256, -88, -183}, {256, 453, 0}};
    MS_S32 s32Scale[3][3] = {{256, 0, 0}, {0, 290, 0}, {0, 0, 290}};
    MS_S32 s32User[3][3];
    MS_S32 s32Rgb[3][3] = {{0}};
    MS_S32 s32Out[3][3] = {{0}};
    MI_ISP_IQ_ColorTransParam_t *pPara = &handle->IQAPI20.COLORTRANS.stManual.stParaAPI;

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
    }
    else if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_FALSE)
    {
        if (handle->IQAPI20.COLORTRANS.bEnable != E_SS_IQ_TRUE)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 1;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0;
                IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x40;
            }
            IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
            return 0;
        }

        for (i = 0; i < 9; i++)
        {
            s32User[i / 3][i % 3] = TwoComp2Int(pPara->u16Matrix[i], 0x1FF);
        }
        for (r = 0; r < 3; r++)
        {
            for (c = 0; c < 3; c++)
            {
                for (k = 0; k < 3; k++)
                {
                    s32Rgb[r][c] += roundRSl(s32User[r][k] * s32Yuv2Rgb[k][c], 8);
                }
            }
        }
        for (r = 0; r < 3; r++)
        {
            for (c = 0; c < 3; c++)
            {
                for (k = 0; k < 3; k++)
                {
                    s32Out[r][c] += roundRSl(s32Rgb[r][k] * s32Scale[k][c], 8);
                }
            }
        }

        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0xC0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x4A;
        }
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_Y_OFFSET) = pPara->u16Y_OFST;
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_U_OFFSET) = pPara->u16U_OFST;
        IQCFG_U16(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_V_OFFSET) = pPara->u16V_OFST;
        for (i = 0; i < 9; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = interto_twos_complement(IQ_MINMAX(s32Out[i / 3][i % 3], -512, 511));
        }
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
    }

    return 0;
}

MS_S32 IQ_API20_SET_COLORTRANS_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MS_U8 u8Type;
    MS_U16 u16Matrix[6][10] = {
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
        u8Type = handle->IQAPI20.COLORTRANS_EX.stManual.stParaAPI.u8Type;
        if (u8Type < 1 || u8Type > 5)
        {
            u8Type = 0;
        }
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 1;
        for (i = 0; i < 10; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = u16Matrix[u8Type][i];
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = (u8Type != 0) ? 0xC0 : 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = (u8Type != 0) ? 0x4A : 0x40;
        }
    }
    else if (handle->IQAPI20.COLORTRANS.bEnable == E_SS_IQ_FALSE)
    {
        IQCFG_U8(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_MIX_EN) = 0;
        for (i = 0; i < 10; i++)
        {
            IQCFG_U16A(handle->iq_api20.IQ_COLORTRANS[0], IQ_COLORTRANS_M, i) = u16Matrix[0][i];
        }
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_EN) = 1;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_OFFSET) = 0;
            IQCFG_U8(handle->iq_api20.IQ_YCUVM10[i], IQ_YC10_GAIN) = 0x40;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_ROI(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_HDR_EX(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_DECOMPRESS(iq_handle_t *handle)
{
    MS_S32 i;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_DECOMPRESS] == 1)
    {
        IQCFG_U8(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_EN) = 0;
    }
    else
    {
        IQCFG_U8(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_EN) = handle->IQAPI20.DECOMPRESS.bEnable;
        for (i = 0; i < 15; i++)
        {
            IQCFG_U16(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_R0_F0 + i * 6) = handle->IQAPI20.DECOMPRESS.stKnee[i].u16Offset;
            IQCFG_U8(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_R0_F1 + i * 6) = IQ_MINMAX(handle->IQAPI20.DECOMPRESS.stKnee[i].s16Shift, -15, 15);
            IQCFG_U16(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_R0_F2 + i * 6) = handle->IQAPI20.DECOMPRESS.stKnee[i].u16Ratio;
            if (i != 14)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DECOMP[0], IQ_DECOMP_RANGE0, i) = handle->IQAPI20.DECOMPRESS.stKnee[i].u16NextTh;
            }
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_LSC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    MS_U8 *pVal;
    MI_U16 *pVal2;
    MI_U16 *pVal3;
    MS_U8 *pVal4;
    int s32Val;
    MI_U16 *pVal5;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x23] == 1)
        {
            (handle->iq_api20).IQ_LSC[0].data[0] = 0;
            (handle->iq_api20).IQ_LSC[1].data[0] = 0;
            (handle->iq_api20).IQ_LSC[2].data[0] = 0;
        }
        else if ((handle->IQAPI20).LSC.bEnable == E_SS_IQ_TRUE)
        {
            pVal2 = (handle->IQAPI20).LSC.u16RGainTable;
            pVal = (handle->iq_api20).IQ_LSC[0].data + 10;
            s32Val = 0;
            do
            {
                pVal2 += 0x20;
                *(MI_U16 *)(pVal + -8) = (handle->IQAPI20).LSC.u16CenterX;
                *(MI_U16 *)(pVal + -6) = (handle->IQAPI20).LSC.u16CenterY;
                *(MI_U16 *)(pVal + -2) = (handle->IQAPI20).LSC.u16RateX;
                *(MI_U16 *)pVal = (handle->IQAPI20).LSC.u16RateY;
                pVal[-4] = (handle->IQAPI20).LSC.u8Shift;
                pVal3 = pVal2 + -0x20;
                pVal4 = pVal;
                do
                {
                    pVal5 = pVal3 + 1;
                    *(MI_U16 *)(pVal4 + 2) = *pVal3;
                    *(MI_U16 *)(pVal4 + 0x42) = pVal3[0x60];
                    *(MI_U16 *)(pVal4 + 0x82) = pVal3[0xc0];
                    pVal3 = pVal5;
                    pVal4 += 2;
                } while (pVal2 != pVal5);
                s32Val++;
                ((IQ_LSC_CFG *)(pVal + -10))->data[0] = 0x01;
                pVal += 0xce;
            } while (s32Val != 3);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_LSC_CTRL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_ALSC(iq_handle_t *handle, MS_U8 isoind)
{
    s16 s16Val;
    MI_U8 stU8;
    MS_S32 stMSS32;
    u32 u32Val;
    MI_U8 *src;
    MI_U8 *pVal;
    MI_ISP_IQ_Bool_e stISPIQBoole;
    MS_U8 *dest;
    int s32Val;
    u32 u32Val2;
    MI_U8 *pVal2;
    u8 u8Val;
    u32 u32Val3;
    MS_BOOL bVal;
    MS_BOOL bVal2;
    MI_U16 *pVal3;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else if (((handle->IQAPI20).BYPASS.BypassCHK[0x25] == 1) ||
             (stISPIQBoole = (handle->IQAPI20).ALSC.bEnable, stISPIQBoole == E_SS_IQ_FALSE))
    {
        stMSS32 = 0;
        (handle->iq_api20).IQ_ALSC[0].data[0] = 0;
        (handle->iq_api20).IQ_ALSC[1].data[0] = 0;
        (handle->iq_api20).IQ_ALSC[2].data[0] = 0;
    }
    else
    {
        if (stISPIQBoole == E_SS_IQ_TRUE)
        {
            if (handle->IQAPI20.ALSC.u8GridX == 0 || handle->IQAPI20.ALSC.u8GridX > 27 || handle->IQAPI20.ALSC.u8GridY == 0 || handle->IQAPI20.ALSC.u8GridY > 17)
            {
                return -1;
            }
            stU8 = (handle->IQAPI20).ALSC.u8GridY;
            handle->uALSCTblW = (handle->IQAPI20).ALSC.u8GridX;
            handle->uALSCTblH = stU8;
            src = (handle->IQAPI20).ALSC.u8DeltaLutX;
            if (((handle->IQAPI20).ALSC.bDeltaModeAdvEn == E_SS_IQ_FALSE) &&
                (ISP_PART(s16Val, u8, 0) = (handle->IQAPI20).ALSC.u8GridX, ISP_PART(s16Val, u8, 1) = (handle->IQAPI20).ALSC.u8GridY, s16Val == 0x111b))
            {
                stU8 = (handle->IQAPI20).ALSC.u8DeltaMode;
                u32Val2 = 0;
                u32Val3 = 0;
                pVal = src;
                do
                {
                    u32Val = u32Val3 & 0xff;
                    if (u32Val3 > 12)
                    {
                        u32Val2 = (u32Val2 - 1) & 0xff;
                        *pVal = src[u32Val2];
                        goto next14;
                    }
                    switch (stU8)
                    {
                    case 0x01:
                        if (u32Val > 1)
                        {
                            if (u32Val == 12)
                            {
                                (handle->IQAPI20).ALSC.u8DeltaLutX[12] = '\b';
                                goto next13;
                            }
                            break;
                        }
                        goto next3;
                    case 0x02:
                        if (u32Val < 4)
                            goto next3;
                    next:
                        bVal2 = 9 < u32Val;
                        bVal = u32Val == 10;
                        goto next5;
                    case 0x03:
                        bVal2 = 4 < u32Val;
                        bVal = u32Val == 5;
                        goto next2;
                    case 0x04:
                        if (u32Val < 8)
                            goto next3;
                        if (u32Val == 8)
                        {
                            (handle->IQAPI20).ALSC.u8DeltaLutX[8] = 0x04;
                            goto next13;
                        }
                        goto next6;
                    case 0x05:
                        if (u32Val < 2)
                            goto next9;
                        if (u32Val != 2)
                            goto next;
                        (handle->IQAPI20).ALSC.u8DeltaLutX[2] = (MI_U8)u32Val3;
                        goto next13;
                    case 0x06:
                        if (u32Val < 2)
                            goto next9;
                        bVal2 = 3 < u32Val;
                        bVal = u32Val == 4;
                    next2:
                        if (!bVal2 || bVal)
                        {
                        next3:
                            *pVal = 0x02;
                        }
                        else
                        {
                        next4:
                            bVal2 = 8 < u32Val;
                            bVal = u32Val == 9;
                        next5:
                            if (!bVal2 || bVal)
                                break;
                        next6:
                            *pVal = '\b';
                        }
                        goto next13;
                    case '\a':
                        if (u32Val > 1)
                        {
                            bVal2 = 5 < u32Val;
                            bVal = u32Val == 6;
                        next7:
                            if (bVal2 && !bVal)
                            {
                                bVal2 = 7 < u32Val;
                                bVal = u32Val == 8;
                                goto next5;
                            }
                            goto next3;
                        }
                        goto next9;
                    case '\b':
                        if (u32Val > 3)
                        {
                            bVal2 = 4 < u32Val;
                            bVal = u32Val == 5;
                            goto next7;
                        }
                        goto next9;
                    case '\t':
                        if (u32Val < 4)
                            goto next9;
                        goto next4;
                    case '\n':
                        if (u32Val > 5)
                        {
                            if (u32Val == 6)
                            {
                            next8:
                                (handle->IQAPI20).ALSC.u8DeltaLutX[6] = 0x02;
                            }
                            else
                            {
                                if (u32Val != 7)
                                    goto next6;
                                (handle->IQAPI20).ALSC.u8DeltaLutX[7] = 0x04;
                            }
                            goto next13;
                        }
                    next9:
                        *pVal = 0x01;
                        goto next13;
                    case '\v':
                        if (u32Val < 6)
                            goto next9;
                        if (u32Val == 6)
                            goto next8;
                        if (u32Val > 9)
                            goto next10;
                        break;
                    case '\f':
                        if (u32Val < 8)
                            goto next9;
                        if (u32Val != 8)
                        {
                        next10:
                            if (u32Val != 12)
                                goto next6;
                            (handle->IQAPI20).ALSC.u8DeltaLutX[12] = 0x10;
                            goto next13;
                        }
                        break;
                    case '\r':
                        if (u32Val < 8)
                            goto next9;
                        if (u32Val < 11)
                            break;
                        goto next12;
                    case 0x0e:
                        bVal2 = 6 < u32Val;
                        bVal = u32Val == 7;
                        goto next11;
                    case 0x0f:
                        bVal2 = 7 < u32Val;
                        bVal = u32Val == 8;
                    next11:
                        if (!bVal2 || bVal)
                            goto next9;
                        if (u32Val != 10)
                        {
                            if (u32Val > 10)
                            {
                            next12:
                                *pVal = 0x10;
                                goto next13;
                            }
                            goto next3;
                        }
                        (handle->IQAPI20).ALSC.u8DeltaLutX[10] = '\b';
                        goto next13;
                    }
                    *pVal = 0x04;
                next13:
                    u32Val2 = (u32Val2 + 1) & 0xff;
                next14:
                    u32Val3++;
                    pVal++;
                } while (u32Val3 != 0x1a);
                pVal2 = (handle->IQAPI20).ALSC.u8DeltaLutY;
                stU8 = (handle->IQAPI20).ALSC.u8DeltaMode;
                u32Val3 = 0;
                u32Val2 = 0;
                pVal = pVal2;
                do
                {
                    u32Val = u32Val2 & 0xff;
                    if (u32Val2 > 7)
                    {
                        u32Val3 = (u32Val3 - 1) & 0xff;
                        *pVal = pVal2[u32Val3];
                        goto next21;
                    }
                    switch (stU8)
                    {
                    default:
                        goto next20;
                    case 0x02:
                    case 0x03:
                        if (u32Val < 2)
                            goto next18;
                        if (u32Val == 7)
                        {
                            (handle->IQAPI20).ALSC.u8DeltaLutY[7] = '\b';
                            break;
                        }
                        goto next20;
                    case 0x04:
                    case 0x05:
                        if (u32Val < 4)
                            goto next18;
                    next15:
                        if (u32Val > 5)
                        {
                        next16:
                            *pVal = '\b';
                            break;
                        }
                        goto next20;
                    case 0x06:
                    case '\a':
                        if (u32Val < 2)
                        {
                        next17:
                            *pVal = 0x01;
                        }
                        else
                        {
                            if (u32Val != 2)
                                goto next15;
                            (handle->IQAPI20).ALSC.u8DeltaLutY[2] = (MI_U8)u32Val2;
                        }
                        break;
                    case '\b':
                    case '\t':
                        if (u32Val < 2)
                            goto next17;
                        if (u32Val > 4)
                            goto next16;
                    next18:
                        *pVal = 0x02;
                        break;
                    case '\n':
                    case '\v':
                        if (u32Val < 4)
                            goto next17;
                        if (u32Val != 4)
                            goto next16;
                        (handle->IQAPI20).ALSC.u8DeltaLutY[4] = (MI_U8)u32Val2;
                        break;
                    case '\f':
                    case '\r':
                        if (u32Val < 4)
                            goto next17;
                        if (u32Val == 7)
                        {
                        next19:
                            (handle->IQAPI20).ALSC.u8DeltaLutY[7] = 0x10;
                            break;
                        }
                    next20:
                        *pVal = 0x04;
                        break;
                    case 0x0e:
                    case 0x0f:
                        if (u32Val < 4)
                            goto next17;
                        if (u32Val < 6)
                            goto next18;
                        if (u32Val == 7)
                            goto next19;
                        (handle->IQAPI20).ALSC.u8DeltaLutY[6] = '\b';
                    }
                    u32Val3 = (u32Val3 + 1) & 0xff;
                next21:
                    u32Val2++;
                    pVal++;
                } while (u32Val2 != 0x10);
            }
            dest = (handle->iq_api20).IQ_ALSC[0].data + 14;
            s32Val = 0;
            pVal3 = (handle->IQAPI20).ALSC.u16CCTthr;
            do
            {
                dest[-7] = (handle->IQAPI20).ALSC.u8GridX + 0xff;
                dest[-6] = (handle->IQAPI20).ALSC.u8GridY + 0xff;
                *(MI_U16 *)(dest + 0x34) = *pVal3;
                CamOsMemcpy(dest, src, 0x1a);
                CamOsMemcpy(dest + 0x1a, (handle->IQAPI20).ALSC.u8DeltaLutY, 0x1a);
                for (u8Val = 0; u32Val2 = (u32)u8Val, u32Val2 < handle->uALSCTblH; u8Val++)
                {
                    CamOsMemcpy((handle->iq_api20).IQ_ALSC[s32Val].data +
                                    u32Val2 * handle->uALSCTblW * 2 + 0x44,
                                (handle->IQAPI20).ALSC.u16TableR[s32Val] + u32Val2 * 0x1b,
                                (u32)handle->uALSCTblW << 1);
                    CamOsMemcpy((handle->iq_api20).IQ_ALSC[s32Val].data +
                                    u32Val2 * handle->uALSCTblW * 2 + 0x3da,
                                (handle->IQAPI20).ALSC.u16TableG[s32Val] + u32Val2 * 0x1b,
                                (u32)handle->uALSCTblW << 1);
                    CamOsMemcpy((handle->iq_api20).IQ_ALSC[s32Val].data +
                                    u32Val2 * handle->uALSCTblW * 2 + 0x770,
                                (handle->IQAPI20).ALSC.u16TableB[s32Val] + u32Val2 * 0x1b,
                                (u32)handle->uALSCTblW << 1);
                }
                s32Val++;
                ((IQ_ALSC_CFG *)(dest + -14))->data[0] = 0x01;
                dest += 0xb08;
                pVal3++;
            } while (s32Val != 3);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_ALSC_CTRL(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_EFFECT(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_DUMMY(iq_handle_t *handle, MS_U8 isoind)
{
    s16 *dest;
    MI_ISP_IQ_DummyAutoAttr_t *src;
    s16 *ps16Val;
    u8 u8Val;
    int s32Val;
    u8 *pu8Val;
    MS_S32 stMSS32;
    int s32Val2;
    MI_ISP_IQ_DummyAutoAttr_t *pVal;
    s16 s16Val;

    dest = CamOsMemCalloc(1, 0x200);
    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).DUMMY.bEnable == E_SS_IQ_TRUE)
        {
            s32Val2 = 0x303fc;
            pVal = &(handle->IQAPI20).DUMMY.stAuto;
            do
            {
                src = (MI_ISP_IQ_DummyAutoAttr_t *)&(handle->IQAPI20).DUMMY.stManual;
                if ((handle->IQAPI20).DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    src = pVal;
                }
                CamOsMemcpy(dest, src, 0x200);
                pu8Val = (u8 *)((int)((handle->iq).IRISOTbl + -1) + 14 + s32Val2);
                if (*dest == -1)
                {
                    s32Val = 0;
                    do
                    {
                        s32Val++;
                        *pu8Val = 0;
                        pu8Val++;
                    } while (s32Val != 0x10);
                }
                else
                {
                    ps16Val = dest;
                    do
                    {
                        ps16Val++;
                        s16Val = *ps16Val;
                        if (s16Val < 0)
                        {
                            u8Val = 0;
                        }
                        else
                        {
                            if (s16Val > 0x3f)
                            {
                                s16Val = 0x40;
                            }
                            u8Val = (u8)s16Val;
                        }
                        *pu8Val = u8Val;
                        pu8Val++;
                    } while (ps16Val != dest + 0x10);
                }
                s32Val2 += 0x119;
                pVal = (MI_ISP_IQ_DummyAutoAttr_t *)(pVal->stParaAPI + 1);
            } while (s32Val2 != 0x3158c);
        }
        (*handle->pIQ_IQTrigger)(handle, 0x04, 0x15);
        stMSS32 = 0;
    }
    CamOsMemRelease(dest);
    return stMSS32;
}

MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 *pVal;
    MS_S32 stMSS32;
    s16 s16Val;
    MS_U8 stMSU8;
    MI_S16 *pVal2;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else if ((handle->IQAPI20).DUMMY_EX.bEnable == E_SS_IQ_TRUE)
    {
        pVal2 = (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx2 + 5;
        if ((handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx2[5] == -1)
        {
            CamOsMemcpy(handle->D3DPercentLUT, handle->D3DPercentLUTInit, 0x40);
        }
        else
        {
            pVal = handle->D3DPercentLUT;
            do
            {
                pVal2++;
                *pVal = (int)*pVal2;
                pVal++;
            } while (pVal2 != (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx2 + 0x15);
        }
        s16Val = (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx2[0x16];
        stMSU8 = 0;
        if ((s16Val != -1) && (s16Val > -1))
        {
            if (s16Val > 0)
            {
                s16Val = 1;
            }
            stMSU8 = (MS_U8)s16Val;
        }
        handle->uEnWBGCheckTNRReconverge = stMSU8;
        s16Val = (handle->IQAPI20).DUMMY_EX.stManual.stParaAPI.s16DummyEx2[0x17];
        if (s16Val == -1)
        {
            stMSU8 = 0x03;
        }
        else if (s16Val < 0)
        {
            stMSU8 = 0;
        }
        else
        {
            if (s16Val > 0xfe)
            {
                s16Val = 0xff;
            }
            stMSU8 = (MS_U8)s16Val;
        }
        stMSS32 = 0;
        handle->D3DCounterThr = stMSU8;
    }
    else
    {
        CamOsMemcpy(handle->D3DPercentLUT, handle->D3DPercentLUTInit, 0x40);
        stMSS32 = 0;
        handle->uEnWBGCheckTNRReconverge = 0;
        handle->D3DCounterThr = 0x03;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_TEMP(iq_handle_t *handle, MS_U8 isoind)
{
    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_ALL, ENU_BLKMAX);

    return 0;
}

MS_S32 IQ_API20_SET_DARKFRAME(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_CSA(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDRCurveAlignHDRtoLDR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_WDRCurveAlignLDRtoHDR(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

int pIQ_Cali_OBC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MI_ISP_IQ_DobcParam_t *pVal;
    MS_S32 stMSS32;
    void *pVal2;
    MI_ISP_IQ_DobcAutoAttr_t *pVal3;

    if (*(char *)pData == 0x03)
    {
        (iq_handle->IQAPI20).DOBC.bEnable = E_SS_IQ_TRUE;
        (iq_handle->IQAPI20).DOBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
        pVal2 = pData;
        pVal3 = &(iq_handle->IQAPI20).DOBC.stAuto;
        do
        {
            pVal = pVal3->stParaAPI;
            pVal3->stParaAPI[0].u16ValR = *(MI_U16 *)((int)pVal2 + 0x34);
            pVal3->stParaAPI[0].u16ValGr = *(MI_U16 *)((int)pVal2 + 0x36);
            pVal3->stParaAPI[0].u16ValGb = *(MI_U16 *)((int)pVal2 + 0x38);
            pVal3->stParaAPI[0].u16ValB = *(MI_U16 *)((int)pVal2 + 0x3a);
            pVal2 = (void *)((int)pVal2 + 8);
            pVal3 = (MI_ISP_IQ_DobcAutoAttr_t *)(pVal + 1);
        } while ((MI_ISP_IQ_DobcAutoAttr_t *)(pVal + 1) !=
                 (MI_ISP_IQ_DobcAutoAttr_t *)&(iq_handle->IQAPI20).DOBC.stManual);
        (iq_handle->IQAPI20).DOBC.stManual.stParaAPI.u16ValR = *(MI_U16 *)((int)pData + 0x34);
        (iq_handle->IQAPI20).DOBC.stManual.stParaAPI.u16ValGr = *(MI_U16 *)((int)pData + 0x36);
        (iq_handle->IQAPI20).DOBC.stManual.stParaAPI.u16ValGb = *(MI_U16 *)((int)pData + 0x38);
        (iq_handle->IQAPI20).DOBC.stManual.stParaAPI.u16ValB = *(MI_U16 *)((int)pData + 0x3a);
        stMSS32 = IQ_API20_SET_DOBC(iq_handle, (MS_U8)(iq_handle->iq_info3a).iq_ind_now);
        (iq_handle->IQAPI20).APITrigger.APICHK[0x40] = 1;
    }
    else
    {
        stMSS32 = -1;
    }
    return stMSS32;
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
        if (data == NULL)
        {
            return -1;
        }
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
        if (data->param == NULL || data->result == NULL)
        {
            u8CctNum = 0;
            ret = -1;
            goto RELEASE;
        }
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].u2Tbl = (u16 **)Callocate2dArray(3, u32TableSize, sizeof(u16));
            data->result[idx].uDelLUT[0] = (u8 *)CamOsMemCalloc(u8DelLutSize, sizeof(u8));
            data->result[idx].uDelLUT[1] = (u8 *)CamOsMemCalloc(u8DelLutSize, sizeof(u8));
            if (data->result[idx].u2Tbl == NULL || data->result[idx].uDelLUT[0] == NULL || data->result[idx].uDelLUT[1] == NULL)
            {
                ret = -1;
            }
        }
        if (ret != 0)
        {
            goto RELEASE;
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
            CamOsMemcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(u16));
            offset += u32TableSize * 3 * sizeof(u16);
            CamOsMemcpy(data->result[idx].uDelLUT[0], (MS_U8 *)pData + offset, u8DelLutSize);
            offset += u8DelLutSize;
            CamOsMemcpy(data->result[idx].uDelLUT[1], (MS_U8 *)pData + offset, u8DelLutSize);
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
            CamOsMemset(iq_handle->IQAPI20.ALSC.u8DeltaLutX, 0, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutX));
            CamOsMemset(iq_handle->IQAPI20.ALSC.u8DeltaLutY, 0, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutY));
            CamOsMemcpy(iq_handle->IQAPI20.ALSC.u8DeltaLutX, data->result[idx_result[0]].uDelLUT[0], IQ_MIN(u8DelLutSize, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutX)));
            CamOsMemcpy(iq_handle->IQAPI20.ALSC.u8DeltaLutY, data->result[idx_result[0]].uDelLUT[1], IQ_MIN(u8DelLutSize, sizeof(iq_handle->IQAPI20.ALSC.u8DeltaLutY)));
            for (idx = 0; idx < 3; idx++)
            {
                CamOsMemset(iq_handle->IQAPI20.ALSC.u16TableR[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableR[idx]));
                CamOsMemset(iq_handle->IQAPI20.ALSC.u16TableG[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableG[idx]));
                CamOsMemset(iq_handle->IQAPI20.ALSC.u16TableB[idx], 0, sizeof(iq_handle->IQAPI20.ALSC.u16TableB[idx]));
            }
            if (iq_handle->IQAPI20.ALSC_REL.bEnable == E_SS_IQ_TRUE && idx_total == 1)
            {
                MS_U8 temp_idx;
                MS_U16 temp_thr;
                MS_U8 n;
                MS_U16 *u16Golden_tbl_R;
                MS_U16 *u16Golden_tbl_G;
                MS_U16 *u16Golden_tbl_B;
                MS_U16 *u16Unit_tbl_R;
                MS_U16 *u16Unit_tbl_G;
                MS_U16 *u16Unit_tbl_B;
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
                    u16Golden_tbl_R = &iq_handle->IQAPI20.ALSC_REL.u16RGainTable[0];
                    u16Golden_tbl_G = &iq_handle->IQAPI20.ALSC_REL.u16GGainTable[0];
                    u16Golden_tbl_B = &iq_handle->IQAPI20.ALSC_REL.u16BGainTable[0];
                    u16Unit_tbl_R = &iq_handle->IQAPI20.ALSC_REL.u16RGainTable[(idx + 1) * 128];
                    u16Unit_tbl_G = &iq_handle->IQAPI20.ALSC_REL.u16GGainTable[(idx + 1) * 128];
                    u16Unit_tbl_B = &iq_handle->IQAPI20.ALSC_REL.u16BGainTable[(idx + 1) * 128];
                    iq_handle->IQAPI20.ALSC.u16CCTthr[idx_alsc_rel_cctthr_map[idx]] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[idx];
                    index = 0;
                    for (y = 0; y < u8GridY; y++)
                    {
                        for (x = 0; x < u8GridX; x++)
                        {
                            Dx = (x * iq_handle->IqInput->nCropSizeW / u8GridX - (iq_handle->IqInput->nCropSizeW >> 1)) * 128 / 128;
                            Dy = (y * iq_handle->IqInput->nCropSizeH / u8GridY - (iq_handle->IqInput->nCropSizeH >> 1)) * 128 / 128;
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
                CamOsPrintf("ALSC Rel Enable = %d, idx_total = %d\n", iq_handle->IQAPI20.ALSC_REL.bEnable, idx_total);
            }
            else
            {
                CamOsPrintf("ALSC Rel Enable = %d, idx_total = %d\n", iq_handle->IQAPI20.ALSC_REL.bEnable, idx_total);
                for (idx = 0; idx < 3; idx++)
                {
                    iq_handle->IQAPI20.ALSC.u16CCTthr[idx] = data->result[idx_result[idx]].u2CCT;
                    for (ind = 0; ind < u8GridY; ind++)
                    {
                        CamOsMemcpy(&iq_handle->IQAPI20.ALSC.u16TableR[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[0][ind * u8GridX], u8GridX * sizeof(u16));
                        CamOsMemcpy(&iq_handle->IQAPI20.ALSC.u16TableG[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[1][ind * u8GridX], u8GridX * sizeof(u16));
                        CamOsMemcpy(&iq_handle->IQAPI20.ALSC.u16TableB[idx][ind * 27], &data->result[idx_result[idx]].u2Tbl[2][ind * u8GridX], u8GridX * sizeof(u16));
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

    RELEASE:
        for (idx = 0; idx < u8CctNum; idx++)
        {
            if (data->result[idx].uDelLUT[1])
            {
                CamOsMemRelease(data->result[idx].uDelLUT[1]);
            }
            if (data->result[idx].uDelLUT[0])
            {
                CamOsMemRelease(data->result[idx].uDelLUT[0]);
            }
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
        if (data == NULL)
        {
            return -1;
        }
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
        if (data->param == NULL || data->result == NULL)
        {
            u8CctNum = 0;
            ret = -1;
            goto RELEASE;
        }
        for (idx = 0; idx < u8CctNum; idx++)
        {
            data->result[idx].u2Tbl = (u16 **)Callocate2dArray(3, u32TableSize, sizeof(u16));
            if (data->result[idx].u2Tbl == NULL)
            {
                ret = -1;
            }
        }
        if (ret != 0)
        {
            goto RELEASE;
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
            CamOsMemcpy(data->result[idx].u2Tbl[0], (MS_U8 *)pData + offset, u32TableSize * 3 * sizeof(u16));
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
            CamOsMemset(iq_handle->IQAPI20.LSC.u16RGainTable, 0, sizeof(iq_handle->IQAPI20.LSC.u16RGainTable));
            CamOsMemset(iq_handle->IQAPI20.LSC.u16GGainTable, 0, sizeof(iq_handle->IQAPI20.LSC.u16GGainTable));
            CamOsMemset(iq_handle->IQAPI20.LSC.u16BGainTable, 0, sizeof(iq_handle->IQAPI20.LSC.u16BGainTable));
            for (idx = 0; idx < 3; idx++)
            {
                iq_handle->IQAPI20.ALSC.u16CCTthr[idx] = data->result[idx_result[idx]].u2CCT;
                CamOsMemcpy(&iq_handle->IQAPI20.LSC.u16RGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[0], u32TableSize * sizeof(u16));
                CamOsMemcpy(&iq_handle->IQAPI20.LSC.u16GGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[1], u32TableSize * sizeof(u16));
                CamOsMemcpy(&iq_handle->IQAPI20.LSC.u16BGainTable[idx * 32], data->result[idx_result[idx]].u2Tbl[2], u32TableSize * sizeof(u16));
            }
            IQ_API20_SET_LSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[E_API20_LSC] = 1;
            IQ_API20_SET_ALSC(iq_handle, (MS_U8)iq_handle->iq_info3a.iq_ind_now);
            iq_handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
        }

    RELEASE:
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

inline int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData)
{
    return -1;
}

int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData)
{
    u16 u16Val;
    u16 u16Val2;
    u16 u16Val3;
    u16 u16Val4;
    u16 u16Val5;
    u16 u16Val6;
    MS_U32 stMSU32;
    int s32Val;

    if (pData == (void *)0)
    {
        s32Val = -0x5fdeddfa;
    }
    else if (*(char *)pData == 0x04)
    {
        u16Val = *(u16 *)((int)pData + 0x2c);
        u16Val2 = *(u16 *)((int)pData + 0x2e);
        u16Val3 = *(u16 *)((int)pData + 0x30);
        u16Val4 = *(u16 *)((int)pData + 0x32);
        u16Val6 = *(u16 *)((int)pData + 0x34);
        u16Val5 = *(u16 *)((int)pData + 0x36);
        if (u16Val4 == 0 || u16Val5 == 0 || u16Val6 == 0)
        {
            return -1;
        }
        (iq_handle->AWBCalidata).uBrightnessCaliMode = *(MS_U8 *)((int)pData + 0x1c);
        (iq_handle->AWBCalidata).bIsApplied = 0x01;
        stMSU32 = (u16Val << 10) / u16Val4;
        (iq_handle->AWBCalidata).u32RRatio = stMSU32;
        stMSU32 = (u16Val2 << 10) / u16Val6;
        (iq_handle->AWBCalidata).u32GRatio = stMSU32;
        stMSU32 = (u16Val3 << 10) / u16Val5;
        (iq_handle->AWBCalidata).u32BRatio = stMSU32;
        s32Val = 0;
    }
    else
    {
        s32Val = -0x5fdeddf9;
    }
    return s32Val;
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

        uSegNumber = pDataPhyAddr->param.uNodeNumber;
        if (uSegNumber > 11)
        {
            return -1;
        }
        data = (NE_CALI_DATA *)CamOsMemCalloc(1, sizeof(NE_CALI_DATA));
        if (data == NULL)
        {
            return -1;
        }
        uNodeNumber = uSegNumber + 1;
        u32ParamSize = uNodeNumber * ISO_INDMAX * sizeof(u16);
        data->result.motion_node_dist = (u8 *)CamOsMemCalloc(1, uSegNumber);
        data->result.motion_th_r = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_th_g = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_th_b = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_r = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_g = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        data->result.motion_gain_b = (u16 *)CamOsMemCalloc(1, u32ParamSize);
        if (data->result.motion_node_dist == NULL || data->result.motion_th_r == NULL || data->result.motion_th_g == NULL || data->result.motion_th_b == NULL ||
            data->result.motion_gain_r == NULL || data->result.motion_gain_g == NULL || data->result.motion_gain_b == NULL)
        {
            ret = -1;
            goto RELEASE;
        }

        data->strHeader = pDataPhyAddr->strHeader;
        data->param = pDataPhyAddr->param;
        offset = offsetof(NE_CALI_DATA, result);
        CamOsMemcpy(&data->result.node_num, (MS_U8 *)pData + offset, sizeof(u32));
        offset += sizeof(u32);
        CamOsMemcpy(data->result.motion_node_dist, (MS_U8 *)pData + offset, uSegNumber);
        offset += uSegNumber;
        CamOsMemcpy(data->result.motion_th_r, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        CamOsMemcpy(data->result.motion_th_g, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        CamOsMemcpy(data->result.motion_th_b, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        CamOsMemcpy(data->result.motion_gain_r, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        CamOsMemcpy(data->result.motion_gain_g, (MS_U8 *)pData + offset, u32ParamSize);
        offset += u32ParamSize;
        CamOsMemcpy(data->result.motion_gain_b, (MS_U8 *)pData + offset, u32ParamSize);

        for (iso_idx = 0; iso_idx < ISO_INDMAX; iso_idx++)
        {
            for (i = 0; i < uSegNumber; i++)
            {
                IQCFG_U8(iq_handle->iq.IQ_NR3D[iso_idx], IQ_NR3D_NPF_NODE_DIST + i) = data->result.motion_node_dist[i];
                IQCFG_U8(iq_handle->iq_api20.IQ_NR3D[iso_idx], IQ_NR3D_NPF_NODE_DIST + i) = data->result.motion_node_dist[i];
            }
            for (i = 0; i < uNodeNumber; i++)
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

    RELEASE:
        CamOsMemRelease(data->result.motion_node_dist);
        CamOsMemRelease(data->result.motion_th_r);
        CamOsMemRelease(data->result.motion_th_g);
        CamOsMemRelease(data->result.motion_th_b);
        CamOsMemRelease(data->result.motion_gain_r);
        CamOsMemRelease(data->result.motion_gain_g);
        CamOsMemRelease(data->result.motion_gain_b);
        CamOsMemRelease(data);
        if (ret != 0)
        {
            return ret;
        }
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

void hal_IQ_API20_IP2API(iq_handle_t *handle, MS_U32 blk_ind)
{
    switch (blk_ind)
    {
        case ENU_DECOMP:
            bit_set(handle->IP2API[blk_ind], E_API20_DECOMPRESS);
            break;
        case ENU_NR3D:
            bit_set(handle->IP2API[blk_ind], E_API20_SHP);
            bit_set(handle->IP2API[blk_ind], E_API20_HSV);
            bit_set(handle->IP2API[blk_ind], E_API20_NR_3D_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_NR_3D);
            break;
        case ENU_FPN:
            bit_set(handle->IP2API[blk_ind], E_API20_DARKFRAME);
            bit_set(handle->IP2API[blk_ind], E_API20_FPN);
            break;
        case ENU_OBC_P1:
            bit_set(handle->IP2API[blk_ind], E_API20_OBC_P1);
            break;
        case ENU_LSC:
            bit_set(handle->IP2API[blk_ind], E_API20_LSC_CTRL);
            bit_set(handle->IP2API[blk_ind], E_API20_LSC);
            break;
        case ENU_ALSC:
            bit_set(handle->IP2API[blk_ind], E_API20_ALSC_CTRL);
            bit_set(handle->IP2API[blk_ind], E_API20_ALSC);
            break;
        case ENU_HDR:
            bit_set(handle->IP2API[blk_ind], E_API20_HDR_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_HDR);
            break;
        case ENU_DPC:
            bit_set(handle->IP2API[blk_ind], E_API20_DPC_CLUSTER);
            bit_set(handle->IP2API[blk_ind], E_API20_DPC);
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
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_CURVE_FULL);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_NR);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_LTM);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_LOC);
            bit_set(handle->IP2API[blk_ind], E_API20_PFC);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DEFOG);
            break;
        case ENU_SpikeNR:
            bit_set(handle->IP2API[blk_ind], E_API20_NR_DESPIKE);
            break;
        case ENU_DM:
            bit_set(handle->IP2API[blk_ind], E_API20_FCOLOR);
            bit_set(handle->IP2API[blk_ind], E_API20_DM);
            break;
        case ENU_CCM:
            bit_set(handle->IP2API[blk_ind], E_API20_CCM);
            break;
        case ENU_HSV:
            bit_set(handle->IP2API[blk_ind], E_API20_HSV);
            bit_set(handle->IP2API[blk_ind], E_API20_HSV_BY_ISO);
            bit_set(handle->IP2API[blk_ind], E_API20_CCM);
            break;
        case ENU_GAMA_C2A_ISP:
            bit_set(handle->IP2API[blk_ind], E_API20_GMA);
            break;
        case ENU_R2Y:
            bit_set(handle->IP2API[blk_ind], E_API20_R2Y);
            break;
        case ENU_XNR:
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            bit_set(handle->IP2API[blk_ind], E_API20_XNR);
            break;
        case ENU_YEE:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_SHP);
            break;
        case ENU_SIIR:
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            break;
        case ENU_PFC:
            bit_set(handle->IP2API[blk_ind], E_API20_PFC_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_PFC);
            break;
        case ENU_GNR:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            bit_set(handle->IP2API[blk_ind], E_API20_GNR);
            break;
        case ENU_UVM:
            bit_set(handle->IP2API[blk_ind], E_API20_SIIR);
            break;
        case ENU_ADJUV:
            bit_set(handle->IP2API[blk_ind], E_API20_SAT);
            break;
        case ENU_YUVGAMA:
            bit_set(handle->IP2API[blk_ind], E_API20_THERMAL_IR);
            bit_set(handle->IP2API[blk_ind], E_API20_CST);
            bit_set(handle->IP2API[blk_ind], E_API20_LIG);
            bit_set(handle->IP2API[blk_ind], E_API20_BRI);
            bit_set(handle->IP2API[blk_ind], E_API20_YUVGMA);
            break;
        case ENU_YCUVM10:
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS);
            bit_set(handle->IP2API[blk_ind], E_API20_CTG);
            bit_set(handle->IP2API[blk_ind], E_API20_SAT);
            break;
        case ENU_COLORTRANS:
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_COLORTRANS);
            break;
        case ENU_EFFECT:
            bit_set(handle->IP2API[blk_ind], E_API20_EFFECT);
            break;
        case ENU_DUMMY:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            break;
        case ENU_YEE1:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            bit_set(handle->IP2API[blk_ind], E_API20_SHP_EX);
            break;
        case ENU_DARK_SHADING:
            bit_set(handle->IP2API[blk_ind], E_API20_DARKSHADING);
            break;
        case ENU_ROI:
            bit_set(handle->IP2API[blk_ind], E_API20_ROI);
            break;
        case ENU_DEFOG:
            bit_set(handle->IP2API[blk_ind], E_API20_DEFOG);
            bit_set(handle->IP2API[blk_ind], E_API20_WDR_LOC);
            break;
        case ENU_OBC_P2:
            bit_set(handle->IP2API[blk_ind], E_API20_OBC_P2);
            break;
        case ENU_LOG:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            break;
        case ENU_DOBC:
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY);
            bit_set(handle->IP2API[blk_ind], E_API20_DUMMY_EX);
            bit_set(handle->IP2API[blk_ind], E_API20_DOBC);
            break;
        default:
            break;
    }
}

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr)
{
    MS_U8 u8En = 0;

    switch (omxind)
    {
        case E_API20_CCM:
            u8En = handle->IQAPI20.CCM.bEnable;
            break;
        case E_API20_SAT:
            u8En = handle->IQAPI20.SAT.bEnable;
            break;
        case E_API20_FCOLOR:
            u8En = handle->IQAPI20.FCOLOR.bEnable;
            break;
        case E_API20_CR:
            u8En = handle->IQAPI20.CR.bEnable;
            break;
        case E_API20_NR_DESPIKE:
            u8En = handle->IQAPI20.NRDeSpike.bEnable;
            break;
        case E_API20_SHP:
            u8En = handle->IQAPI20.SHP.bEnable;
            break;
        case E_API20_NR_3D:
            u8En = handle->IQAPI20.NR3D.bEnable;
            break;
        case E_API20_BRI:
            u8En = handle->IQAPI20.BRI.bEnable;
            break;
        case E_API20_LIG:
            u8En = handle->IQAPI20.LIG.bEnable;
            break;
        case E_API20_CST:
            u8En = handle->IQAPI20.CST.bEnable;
            break;
        case E_API20_GMA:
            if (handle->IQAPI20.BRI.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.LIG.bEnable != E_SS_IQ_FALSE || handle->IQAPI20.CST.bEnable != E_SS_IQ_FALSE)
            {
                u8En = 1;
            }
            else
            {
                u8En = handle->IQAPI20.GMA.bEnable;
            }
            break;
        case E_API20_CTG:
            u8En = handle->IQAPI20.CTG.bEnable;
            break;
        case E_API20_DEFOG:
            u8En = handle->IQAPI20.DEFOG.bEnable;
            break;
        case E_API20_DPC:
            u8En = handle->IQAPI20.DPC.bEnable;
            break;
        case E_API20_HSV:
            u8En = handle->IQAPI20.HSV.bEnable;
            break;
        case E_API20_WDR_LOC:
            u8En = ((MS_U8)handle->IQAPI20.WDR.bEnable != 0 || (MS_U8)handle->IQAPI20.PFC.bEnable != 0) ? 1 : 0;
            break;
        case E_API20_YUVGMA:
            u8En = handle->IQAPI20.YUVGMA.bEnable;
            break;
        case E_API20_COLORTRANS:
            u8En = handle->IQAPI20.COLORTRANS.bEnable;
            break;
        case E_API20_EFFECT:
            u8En = handle->IQAPI20.EFFECT.bEnable;
            break;
        case E_API20_PFC:
            u8En = handle->IQAPI20.PFC.bEnable;
            break;
        case E_API20_SIIR:
            u8En = handle->IQAPI20.SIIR.bEnable;
            break;
        case E_API20_DM:
            u8En = handle->IQAPI20.DM.bEnable;
            break;
        case E_API20_R2Y:
            u8En = handle->IQAPI20.R2Y.bEnable;
            break;
        case E_API20_LSC:
            u8En = handle->IQAPI20.LSC.bEnable;
            break;
        case E_API20_LSC_CTRL:
            u8En = handle->IQAPI20.LSC_CTRL.bEnable;
            break;
        case E_API20_ALSC:
            u8En = handle->IQAPI20.ALSC.bEnable;
            break;
        case E_API20_ALSC_CTRL:
            u8En = handle->IQAPI20.ALSC_CTRL.bEnable;
            break;
        case E_API20_DPC_CLUSTER:
            u8En = handle->IQAPI20.DPC_CLUSTER.bEnable;
            break;
        case E_API20_SHP_EX:
            u8En = handle->IQAPI20.SHP_EX.bEnable;
            break;
        case E_API20_GNR:
            u8En = handle->IQAPI20.GNR.bEnable;
            break;
        case E_API20_DUMMY:
            u8En = handle->IQAPI20.DUMMY.bEnable;
            break;
        case E_API20_DUMMY_EX:
            u8En = handle->IQAPI20.DUMMY_EX.bEnable;
            break;
        case E_API20_WDR_CURVE_FULL:
            u8En = ((MS_U8)handle->IQAPI20.WDRCurveFull.bEnable[0] != 0 || (MS_U8)handle->IQAPI20.WDRCurveFull.bEnable[1] != 0 || (MS_U8)handle->IQAPI20.WDRCurveFull.bEnable[2] != 0) ? 1 : 0;
            break;
        case E_API20_ADAPTIVE_GMA:
            u8En = handle->IQAPI20.ADAPT_GMA.bEnable;
            break;
        case E_API20_XNR:
            u8En = handle->IQAPI20.XNR.bEnable;
            break;
        case E_API20_TEMP:
            u8En = handle->IQAPI20.TEMP.bEnable;
            break;
        case E_API20_WDR_NR:
            u8En = handle->IQAPI20.WDR_NR.bEnable;
            break;
        case E_API20_DARKSHADING:
            u8En = handle->IQAPI20.DARK_SHADING.bEnable;
            break;
        case E_API20_COLORTRANS_EX:
            u8En = handle->IQAPI20.COLORTRANS_EX.bEnable;
            break;
        case E_API20_DOBC:
            u8En = handle->IQAPI20.DOBC.bEnable;
            break;
        case E_API20_DECOMPRESS:
            u8En = handle->IQAPI20.DECOMPRESS.bEnable;
            break;
        default:
            break;
    }

    return u8En;
}

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle)
{
}

static void IQ_API20_Init_Demosaic(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_DM_CFG *pCfg;
    MI_ISP_IQ_DemosaicParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
    api->DM.bEnable = E_SS_IQ_FALSE;
    api->DM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->DM.u8DbgMode = IQCFG_U8(handle->iq_sub.IQ_DM, IQ_DM_DBG_MODE);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->DM.stAuto.stParaAPI[i] : &api->DM.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_DM[i] : &handle->iq_sub.IQ_DM;
        pPara->u8GradientTh = IQCFG_U8(*pCfg, IQ_DM_GRADIENT_THRD);
        pPara->bDetailIntpEn = IQCFG_U8(*pCfg, IQ_DM_DETAIL_INTP_EN);
        pPara->u8BRatio = IQCFG_U8(*pCfg, IQ_DM_BRATIO);
        pPara->bSmoEn2 = IQCFG_U8(*pCfg, IQ_DM_SMOOTH_EN);
        pPara->u8SmoRange = IQCFG_U8(*pCfg, IQ_DM_SMOOTH_RANGE);
        pPara->u8SmoStrength = IQCFG_U8(*pCfg, IQ_DM_SMOOTH_STR);
        CamOsMemcpy(pPara->u8VarThX, IQCFG_PTR(*pCfg, IQ_DM_25_6_F), sizeof(pPara->u8VarThX));
        CamOsMemcpy(pPara->u16VarThY, IQCFG_PTR(*pCfg, IQ_DM_VAR_TH_REMAP_X4), sizeof(pPara->u16VarThY));
        pPara->bSmoEn1 = IQCFG_U8(*pCfg, IQ_DM_25_0_40);
    }
}

static void IQ_API20_Init_Pfc(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_PFC_CFG *pCfg;
    MI_ISP_IQ_PfcParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_PFC, handle->iq.IQ_PFC, sizeof(handle->iq_api20.IQ_PFC));
    api->PFC.bEnable = E_SS_IQ_FALSE;
    api->PFC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->PFC.u8DbgEn = (IQCFG_U8(handle->iq_sub.IQ_WDRLOC, IQ_WDRLOC_21_26_700) != 0) ? (IQCFG_U8(handle->iq_sub.IQ_PFC, IQ_PFC_DBG_MODE) + 1) : 0;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->PFC.stAuto.stParaAPI[i] : &api->PFC.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_PFC[i] : &handle->iq_sub.IQ_PFC;
        pPara->u8MaskSel = IQCFG_U8(*pCfg, IQ_PFC_KERNEL);
        pPara->u8UStrength = IQCFG_U8(*pCfg, IQ_PFC_USTR);
        pPara->u8VStrength = IQCFG_U8(*pCfg, IQ_PFC_VSTR);
        pPara->u8UStrengthLimit = IQCFG_U8(*pCfg, IQ_PFC_USTR_HCLIP);
        pPara->u8VStrengthLimit = IQCFG_U8(*pCfg, IQ_PFC_VSTR_HCLIP);
        CamOsMemcpy(pPara->u16PFCByY, IQCFG_PTR(*pCfg, IQ_PFC_VARL_V), sizeof(pPara->u16PFCByY));
        CamOsMemcpy(pPara->u8PFCByHue, IQCFG_PTR(*pCfg, IQ_PFC_HUE_STR), sizeof(pPara->u8PFCByHue));
        CamOsMemcpy(pPara->u16PFCByContrast, IQCFG_PTR(*pCfg, IQ_PFC_DR_V), sizeof(pPara->u16PFCByContrast));
        CamOsMemcpy(pPara->u16BLCCByY, IQCFG_PTR(*pCfg, IQ_PFC_VARL_V2), sizeof(pPara->u16BLCCByY));
        CamOsMemcpy(pPara->u8BLCCByHue, IQCFG_PTR(*pCfg, IQ_PFC_HUE_STR2), sizeof(pPara->u8BLCCByHue));
        CamOsMemcpy(pPara->u16BLCCByContrast, IQCFG_PTR(*pCfg, IQ_PFC_DR_V2), sizeof(pPara->u16BLCCByContrast));
        CamOsMemcpy(pPara->u8ByYSft, IQCFG_PTR(*pCfg, IQ_PFC_VARL_S), sizeof(pPara->u8ByYSft));
        CamOsMemcpy(pPara->u8ByContrastSft, IQCFG_PTR(*pCfg, IQ_PFC_DR_S), sizeof(pPara->u8ByContrastSft));
    }
}

static void IQ_API20_Init_AwbAlign(iq_handle_t *handle, IQAPI20_t *api)
{
    api->AWBALIGN.bEnable = E_SS_IQ_FALSE;
    api->AWBALIGN.u16Rgain = 1024;
    api->AWBALIGN.u16Grgain = 1024;
    api->AWBALIGN.u16Gbgain = 1024;
    api->AWBALIGN.u16Bgain = 1024;
    api->AWBALIGN.u32YCompensate = 1024;
}

static void IQ_API20_Init_Nr3d(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_NR3D_CFG *pCfg;
    MI_ISP_IQ_Nr3dParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_NR3D, handle->iq.IQ_NR3D, sizeof(handle->iq_api20.IQ_NR3D));
    api->NR3D.bEnable = E_SS_IQ_FALSE;
    api->NR3D.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->NR3D.bDbgEn = IQCFG_U8(handle->iq_sub.IQ_NR3D, IQ_NR3D_TNR_DBG);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->NR3D.stAuto.stParaAPI[i] : &api->NR3D.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_NR3D[i] : &handle->iq_sub.IQ_NR3D;
        pPara->u8TfStrY = IQCFG_U8(*pCfg, IQ_NR3D_TNR_STR_Y);
        pPara->u8TfStrC = IQCFG_U8(*pCfg, IQ_NR3D_TNR_STR_C);
        pPara->u8MdThd = IQCFG_U8(*pCfg, IQ_NR3D_SW_K1);
        pPara->u8MdSft = IQCFG_U8(*pCfg, IQ_NR3D_28_21_700);
        pPara->u16MdGain = IQCFG_U16(*pCfg, IQ_NR3D_SW_K2);
        pPara->u16MotEdgeRefineStr = IQ_SUBCLIP(IQCFG_U16(*pCfg, IQ_NR3D_SW_K2_X), IQCFG_U16(*pCfg, IQ_NR3D_SW_K2));
        CamOsMemcpy(pPara->u8MdThdByMot, IQCFG_PTR(*pCfg, IQ_NR3D_MOTION_TH_BY_PREHIST), sizeof(pPara->u8MdThdByMot));
        for (j = 0; j < 16; j++)
        {
            pPara->u8MdGainByMot[j] = 48 - IQCFG_U8(*pCfg, IQ_NR3D_MOTION_GAIN_BY_PREHIST + j);
        }
        for (j = 0; j < 15; j++)
        {
            pPara->u8TfLut[14 - j] = IQCFG_U8(*pCfg, IQ_NR3D_MOT_LUT + j);
        }
        for (j = 0; j < 12; j++)
        {
            pPara->u8MdThdByY[j] = 64;
            pPara->u8MdGainByY[j] = 64;
        }
        pPara->u8S2MLumaTh = IQCFG_U8(*pCfg, IQ_NR3D_28_4E_1FE);
        pPara->u8S2MLumaStep = IQCFG_U8(*pCfg, IQ_NR3D_28_4E_E00);
        pPara->u8S2MLumaStr0 = IQCFG_U8(*pCfg, IQ_NR3D_28_4E_F000);
        pPara->u8S2MLumaStr1 = IQCFG_U8(*pCfg, IQ_NR3D_28_4E_F000 + 1);
        pPara->u16S2MMotTh = IQCFG_U16(*pCfg, IQ_NR3D_28_50_3FFF);
        pPara->u8S2MMotStep = IQCFG_U8(*pCfg, IQ_NR3D_28_51_F);
        pPara->u8S2MMotStr0 = IQCFG_U8(*pCfg, IQ_NR3D_28_51_F0);
        pPara->u8S2MMotStr1 = IQCFG_U8(*pCfg, IQ_NR3D_28_51_F0 + 1);
        pPara->u8StillAreaEnhance = IQCFG_U8(*pCfg, IQ_NR3D_FF_0_FF);
        CamOsMemcpy(pPara->u16M2SLut, IQCFG_PTR(*pCfg, IQ_NR3D_HISTW_LUT_M2S), sizeof(pPara->u16M2SLut));
        CamOsMemcpy(pPara->u8M2SHistDelayByDiff, IQCFG_PTR(*pCfg, IQ_NR3D_HIST_UPDATE_PERIOD_M2S), sizeof(pPara->u8M2SHistDelayByDiff));
        CamOsMemcpy(pPara->u8MotShpBlendLut, IQCFG_PTR(*pCfg, IQ_NR3D_TNR_EE_BLENDING_W), sizeof(pPara->u8MotShpBlendLut));
    }
}

static void IQ_API20_Init_Siir(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_SIIR_CFG *pCfg;
    IQ_XNR_CFG *pXnr;
    MI_ISP_IQ_NrChromaAdvParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_SIIR, handle->iq.IQ_SIIR, sizeof(handle->iq_api20.IQ_SIIR));
    api->SIIR.bEnable = E_SS_IQ_FALSE;
    api->SIIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->SIIR.stAuto.stParaAPI[i] : &api->SIIR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_SIIR[i] : &handle->iq_sub.IQ_SIIR;
        pXnr = (i < ISO_INDMAX) ? &handle->iq.IQ_XNR[i] : &handle->iq_sub.IQ_XNR;
        CamOsMemcpy(pPara->u8StrengthByY, IQCFG_PTR(*pCfg, IQ_SIIR_WEIGHT_Y_Y), sizeof(pPara->u8StrengthByY));
        CamOsMemcpy(pPara->u8StrengthByYEdge, IQCFG_PTR(*pCfg, IQ_SIIR_KER_DYLIM), sizeof(pPara->u8StrengthByYEdge));
        CamOsMemcpy(pPara->u8StrengthByCEdge, IQCFG_PTR(*pCfg, IQ_SIIR_WEIGHT_Y_CB), sizeof(pPara->u8StrengthByCEdge));
        pPara->u8MaxStrength = IQCFG_U8(*pCfg, IQ_SIIR_SIGMAX_X);
        for (j = 0; j < 16; j++)
        {
            pPara->u8StrengthByMot[j] = IQCFG_U8(*pCfg, IQ_SIIR_KER_MOTLIM + 15 - j);
        }
        pPara->u8MotionClip = IQCFG_U8(*pCfg, IQ_SIIR_MOTION_CLIP);
        pPara->u8MotionColorReduce = (128 - IQCFG_U8(*pXnr, IQ_XNR_DESAT_BYMOT)) * 255 / 128;
        pPara->u8MotionColorRecover = 255;
        pPara->u8PreStrength = IQCFG_U8(*pXnr, IQ_XNR_UVM_STRENGTH);
    }
}

static void IQ_API20_Init_Xnr(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_XNR_CFG *pCfg;
    MI_ISP_IQ_NrChromaPreParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_XNR, handle->iq.IQ_XNR, sizeof(handle->iq_api20.IQ_XNR));
    api->XNR.bEnable = E_SS_IQ_FALSE;
    api->XNR.bDbgEn = E_SS_IQ_FALSE;
    api->XNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->XNR.stAuto.stParaAPI[i] : &api->XNR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_XNR[i] : &handle->iq_sub.IQ_XNR;
        pPara->u16Strength = 0x100 - IQCFG_U16(*pCfg, IQ_XNR_BLEND);
        pPara->u8MotionEnhance[0] = IQCFG_U8(*pCfg, IQ_XNR_MOT_Y_TH_INC);
        pPara->u8MotionEnhance[1] = IQCFG_U8(*pCfg, IQ_XNR_MOT_U_TH_INC);
        pPara->u16MaskGenTh = IQCFG_U16(*pCfg, IQ_XNR_DW_TH_U);
        pPara->u16MeanFilterTh[0] = IQCFG_U16(*pCfg, IQ_XNR_MEAN_YTH);
        pPara->u16MeanFilterTh[1] = IQCFG_U16(*pCfg, IQ_XNR_MEAN_UTH);
        pPara->u16MedianFilterTh[0] = IQCFG_U16(*pCfg, IQ_XNR_MED_YTH);
        pPara->u16MedianFilterTh[1] = IQCFG_U16(*pCfg, IQ_XNR_MED_UTH);
        pPara->u16BlendTh = IQCFG_U16(*pCfg, IQ_XNR_DUV_LW);
        pPara->u8BlendGap = IQCFG_U8(*pCfg, IQ_XNR_DUV_GAP);
    }
}

static void IQ_API20_Init_YuvGamma(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_YUVGAMA_CFG *pCfg;
    MI_ISP_IQ_YuvGammaParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_YUVGAMA, handle->iq.IQ_YUVGAMA, sizeof(handle->iq_api20.IQ_YUVGAMA));
    api->YUVGMA.bEnable = E_SS_IQ_FALSE;
    api->YUVGMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->YUVGMA.stAuto.stParaAPI[i] : &api->YUVGMA.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_YUVGAMA[i] : &handle->iq_sub.IQ_YUVGAMA;
        for (j = 0; j < 256; j++)
        {
            pPara->u16LutY[j] = IQCFG_U16A(*pCfg, IQ_YUVGAMA_LUT_Y, j);
            if (j < 128)
            {
                pPara->s16LutU[j] = IQCFG_U16A(*pCfg, IQ_YUVGAMA_LUT_U, j) - 512;
                pPara->s16LutV[j] = IQCFG_U16A(*pCfg, IQ_YUVGAMA_LUT_V, j) - 512;
            }
        }
    }
}

static void IQ_API20_Init_NrDespike(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_SpikeNR_CFG *pCfg;
    MI_ISP_IQ_NrDespikeParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_SpikeNR, handle->iq.IQ_SpikeNR, sizeof(handle->iq_api20.IQ_SpikeNR));
    api->NRDeSpike.bEnable = E_SS_IQ_FALSE;
    api->NRDeSpike.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->NRDeSpike.u8DbgMode = IQCFG_U8(handle->iq_sub.IQ_SpikeNR, IQ_SpikeNR_17_20_30);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->NRDeSpike.stAuto.stParaAPI[i] : &api->NRDeSpike.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_SpikeNR[i] : &handle->iq_sub.IQ_SpikeNR;
        pPara->u8BlendRatio = IQCFG_U8(*pCfg, IQ_SpikeNR_NR_COEF);
        CamOsMemcpy(pPara->u16EdgeThByY, IQCFG_PTR(*pCfg, IQ_SpikeNR_YP_22_STEP), sizeof(pPara->u16EdgeThByY));
        pPara->u16EdgeGain = IQCFG_U16(*pCfg, IQ_SpikeNR_BLEND_IN);
        CamOsMemcpy(pPara->u8StrengthByEdge, IQCFG_PTR(*pCfg, IQ_SpikeNR_17_49_FF), sizeof(pPara->u8StrengthByEdge));
        pPara->u8NrSlope = IQCFG_U8(*pCfg, IQ_SpikeNR_17_61_F00);
        pPara->u8NrLowerBound = IQCFG_U8(*pCfg, IQ_SpikeNR_17_62_7F);
        CamOsMemcpy(pPara->u16NrThByY, IQCFG_PTR(*pCfg, IQ_SpikeNR_17_64_3FF), sizeof(pPara->u16NrThByY));
        CamOsMemcpy(pPara->u8StrengthByY, IQCFG_PTR(*pCfg, IQ_SpikeNR_Y_LUT), sizeof(pPara->u8StrengthByY));
    }
}

static void IQ_CCM_RowSum(MI_U16 *pu16CCM)
{
    MS_S32 j;
    MS_U16 u16Sum = 0;

    for (j = 0; j < 12; j++)
    {
        if (j % 4 == 3)
        {
            pu16CCM[j] = u16Sum;
            u16Sum = 0;
        }
        else
        {
            u16Sum += (pu16CCM[j] > 0xFFF) ? (pu16CCM[j] - 0x2000) : pu16CCM[j];
        }
    }
}

static void IQ_API20_Init_Ccm(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;

    CamOsMemcpy(handle->iq_api20.IQ_CCM, handle->iq.IQ_CCM, sizeof(handle->iq_api20.IQ_CCM));
    api->CCM.bEnable = E_SS_IQ_FALSE;
    api->CCM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (j = 0; j < 9; j++)
    {
        api->CCM.stManual.u16CCM[j + j / 3] = IQCFG_U16A(handle->iq.IQ_CCM[2], IQ_CCM_COEFF, j);
    }
    api->CCM.stManual.u8CCMSat = 100;
    api->CCM.stAuto.bISOActEn = E_SS_IQ_FALSE;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        for (j = 0; j < 9; j++)
        {
            api->CCM.stAuto.stParaAPI[i].u16CCM[j + j / 3] = IQCFG_U16A(handle->iq.IQ_CCM[i], IQ_CCM_COEFF, j);
        }
        api->CCM.stAuto.stParaAPI[i].u16CCTthr = IQCFG_U16A(handle->iq.IQ_CCM[0], IQ_CCM_CCT_THR, i);
        api->CCM.stAuto.stParaAPI[i].u8CCMSat = 100;
    }

    for (i = 0; i < ISO_INDMAX; i++)
    {
        IQ_CCM_RowSum(api->CCM.stAuto.stParaAPI[i].u16CCM);
    }
    IQ_CCM_RowSum(api->CCM.stManual.u16CCM);
}

static void IQ_API20_Init_Saturation(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_ADJUV_CFG *pCfg;
    MI_ISP_IQ_SaturationParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_YCUVM10, handle->iq.IQ_YCUVM10, sizeof(handle->iq_api20.IQ_YCUVM10));
    CamOsMemcpy(handle->iq_api20.IQ_ADJUV, handle->iq.IQ_ADJUV, sizeof(handle->iq_api20.IQ_ADJUV));
    api->SAT.bEnable = E_SS_IQ_FALSE;
    api->SAT.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->SAT.stAuto.stParaAPI[i] : &api->SAT.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_ADJUV[i] : &handle->iq_sub.IQ_ADJUV;
        pPara->u8SatAllStr = (i < ISO_INDMAX) ? IQCFG_U8(handle->iq.IQ_YCUVM10[i], IQ_UVM10_M) : IQCFG_U8(handle->iq_sub.IQ_YCUVM10, IQ_UVM10_M);
        pPara->u8SatCoring = IQCFG_U8(*pCfg, IQ_ADJUV_CORING_UV_BY_UV);
        CamOsMemcpy(pPara->u8SatByYSFTAdv, IQCFG_PTR(*pCfg, IQ_ADJUV_UV_BY_Y_SFT_X), sizeof(pPara->u8SatByYSFTAdv));
        CamOsMemcpy(pPara->u8SatByYLUTAdv, IQCFG_PTR(*pCfg, IQ_ADJUV_U_BY_Y_TBL_Y), sizeof(pPara->u8SatByYLUTAdv));
        CamOsMemcpy(pPara->u8SatBySSFTAdv, IQCFG_PTR(*pCfg, IQ_ADJUV_UV_BY_UV_SFT_X), sizeof(pPara->u8SatBySSFTAdv));
        CamOsMemcpy(pPara->u8SatBySLUTAdv, IQCFG_PTR(*pCfg, IQ_ADJUV_U_BY_UV_TBL_Y), sizeof(pPara->u8SatBySLUTAdv));
    }
}

static void IQ_API20_Init_Dobc(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_DOBC_CFG *pCfg;
    MI_ISP_IQ_DobcParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_DOBC, handle->iq.IQ_DOBC, sizeof(handle->iq_api20.IQ_DOBC));
    api->DOBC.bEnable = E_SS_IQ_FALSE;
    api->DOBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->DOBC.stAuto.stParaAPI[i] : &api->DOBC.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_DOBC[i] : &handle->iq_sub.IQ_DOBC;
        pPara->u16ValR = IQCFG_U16(*pCfg, IQ_DOBC_R_OFST);
        pPara->u16ValGr = IQCFG_U16(*pCfg, IQ_DOBC_GR_OFST);
        pPara->u16ValGb = IQCFG_U16(*pCfg, IQ_DOBC_GB_OFST);
        pPara->u16ValB = IQCFG_U16(*pCfg, IQ_DOBC_B_OFST);
        pPara->bValByYEn = IQCFG_U8(*pCfg, IQ_DOBC_BY_LUMA_EN);
        for (j = 0; j < 8; j++)
        {
            pPara->u16ValByYR[j] = IQCFG_U16A(*pCfg, IQ_DOBC_LUMA_OFST_R, j * 2);
            pPara->u16ValByYG[j] = IQCFG_U16A(*pCfg, IQ_DOBC_LUMA_OFST_G, j * 2);
            pPara->u16ValByYB[j] = IQCFG_U16A(*pCfg, IQ_DOBC_LUMA_OFST_B, j * 2);
        }
        CamOsMemcpy(pPara->u8ValByYRSft, IQCFG_PTR(*pCfg, IQ_DOBC_LUMA_STEP_R), sizeof(pPara->u8ValByYRSft));
        CamOsMemcpy(pPara->u8ValByYGSft, IQCFG_PTR(*pCfg, IQ_DOBC_LUMA_STEP_G), sizeof(pPara->u8ValByYGSft));
        CamOsMemcpy(pPara->u8ValByYBSft, IQCFG_PTR(*pCfg, IQ_DOBC_LUMA_STEP_B), sizeof(pPara->u8ValByYBSft));
    }
}

static void IQ_API20_Init_FalseColor(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_DM_CFG *pCfg;
    MI_ISP_IQ_FalseColorParam_t *pPara;

    api->FCOLOR.bEnable = E_SS_IQ_FALSE;
    api->FCOLOR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->FCOLOR.bDbgEn = (IQCFG_U8(handle->iq_sub.IQ_DM, IQ_DM_DBG_MODE) != 0) ? E_SS_IQ_TRUE : E_SS_IQ_FALSE;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->FCOLOR.stAuto.stParaAPI[i] : &api->FCOLOR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_DM[i] : &handle->iq_sub.IQ_DM;
        pPara->u8ColorSpaceSel = IQCFG_U8(*pCfg, IQ_DM_DEMOIRE_COLOR_SPACE_SEL);
        pPara->u8Preserve = IQCFG_U8(*pCfg, IQ_DM_DEMOIRE_PRESERVE);
        pPara->u8Strength = IQCFG_U8(*pCfg, IQ_DM_DEMOIRE_STR);
    }
}

static void IQ_API20_Init_Crosstalk(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_ANTICT_CFG *pCfg;
    MI_ISP_IQ_CrosstalkParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_ANTICT, handle->iq.IQ_ANTICT, sizeof(handle->iq_api20.IQ_ANTICT));
    api->CR.bEnable = E_SS_IQ_FALSE;
    api->CR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->CR.stAuto.stParaAPI[i] : &api->CR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_ANTICT[i] : &handle->iq_sub.IQ_ANTICT;
        pPara->u8Strength = 31 - IQCFG_U8(*pCfg, IQ_ANTICT_SFT);
        CamOsMemcpy(pPara->u8StrengthByY, IQCFG_PTR(*pCfg, IQ_ANTICT_Y_LUT), sizeof(pPara->u8StrengthByY));
        pPara->u8Threshold = IQCFG_U8(*pCfg, IQ_ANTICT_TH);
        pPara->u16Offset = IQCFG_U16(*pCfg, IQ_ANTICT_TH_OFFSET);
    }
}

static void IQ_API20_Init_Levels(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;

    api->BRI.bEnable = E_SS_IQ_FALSE;
    api->BRI.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->BRI.stManual.stParaAPI.u32Lev = 50;
    api->LIG.bEnable = E_SS_IQ_FALSE;
    api->LIG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->LIG.stManual.stParaAPI.u32Lev = 50;
    api->CST.bEnable = E_SS_IQ_FALSE;
    api->CST.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->CST.stManual.stParaAPI.u32Lev = 50;
    for (i = 0; i < ISO_INDMAX; i++)
    {
        api->BRI.stAuto.stParaAPI[i].u32Lev = 50;
        api->LIG.stAuto.stParaAPI[i].u32Lev = 50;
        api->CST.stAuto.stParaAPI[i].u32Lev = 50;
    }
}

static void IQ_API20_Init_Gamma(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_GAMA_C2A_ISP_CFG *pCfg;
    MI_ISP_IQ_RgbGammaParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_GAMA_C2A_ISP, handle->iq.IQ_GAMA_C2A_ISP, sizeof(handle->iq_api20.IQ_GAMA_C2A_ISP));
    api->GMA.bEnable = E_SS_IQ_FALSE;
    api->GMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->GMA.stAuto.stParaAPI[i] : &api->GMA.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_GAMA_C2A_ISP[i] : &handle->iq_sub.IQ_GAMA_C2A_ISP;
        for (j = 0; j < 256; j++)
        {
            pPara->u16LutR[j] = IQCFG_U16A(*pCfg, IQ_GAMA_C2A_ISP_LUT_R, j);
            pPara->u16LutG[j] = IQCFG_U16A(*pCfg, IQ_GAMA_C2A_ISP_LUT_G, j);
            pPara->u16LutB[j] = IQCFG_U16A(*pCfg, IQ_GAMA_C2A_ISP_LUT_B, j);
        }
    }

    for (j = 0; j < 256; j++)
    {
        api->ADAPT_GMA.bEnable = E_SS_IQ_FALSE;
        api->ADAPT_GMA.u16BTGamma[j] = IQCFG_U16A(handle->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
        api->ADAPT_GMA.u16DTGamma[j] = IQCFG_U16A(handle->iq.IQ_GAMA_C2A_ISP[0], IQ_GAMA_C2A_ISP_LUT_G, j);
    }
}

static void IQ_API20_Init_ColorToGray(iq_handle_t *handle, IQAPI20_t *api)
{
    api->CTG.bEnable = E_SS_IQ_FALSE;
    api->CTG_Flag.uEnable_pre = 0;
    api->CTG_Flag.uGrayToColor = 0;
    api->CTG_Flag.uColorToGray = 0;
    api->CTG_Flag.uKeepColor = 1;
    api->CTG_Flag.uKeepGray = 0;
}

static void IQ_API20_Init_Gnr(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_GNR_CFG *pCfg;
    MI_ISP_IQ_NrLumaAdvParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_GNR, handle->iq.IQ_GNR, sizeof(handle->iq_api20.IQ_GNR));
    api->GNR.bEnable = E_SS_IQ_FALSE;
    api->GNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->GNR.u8DbgMode = IQCFG_U8(handle->iq_sub.IQ_GNR, IQ_GNR_EDGE_DBG_EN);
    api->GNR.bLowPowerModeEn = (IQCFG_U8(handle->iq_sub.IQ_GNR, IQ_GNR_30_6F_2) == 0) ? E_SS_IQ_TRUE : E_SS_IQ_FALSE;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->GNR.stAuto.stParaAPI[i] : &api->GNR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_GNR[i] : &handle->iq_sub.IQ_GNR;
        pPara->u8HotPixCnt = IQ_SUBCLIP(12, IQCFG_U8(*pCfg, IQ_GNR_DFT_LCNT));
        pPara->u8DarkPixCnt = IQCFG_U8(*pCfg, IQ_GNR_DFT_DCNT);
        CamOsMemcpy(pPara->u8HotPix, IQCFG_PTR(*pCfg, IQ_GNR_DFT_LTH), sizeof(pPara->u8HotPix));
        CamOsMemcpy(pPara->u8DarkPix, IQCFG_PTR(*pCfg, IQ_GNR_DFT_DTH), sizeof(pPara->u8DarkPix));
        CamOsMemcpy(pPara->u16EdgeThByLuma, IQCFG_PTR(*pCfg, IQ_GNR_EDGT), sizeof(pPara->u16EdgeThByLuma));
        CamOsMemcpy(pPara->u8LumaSft, IQCFG_PTR(*pCfg, IQ_GNR_LUMA_DIST), sizeof(pPara->u8LumaSft));
        CamOsMemcpy(pPara->u8EdgeThByMot, IQCFG_PTR(*pCfg, IQ_GNR_EDGT_BY_MOT_LUT), sizeof(pPara->u8EdgeThByMot));
        CamOsMemcpy(pPara->u8EdgeThByMot1, IQCFG_PTR(*pCfg, IQ_GNR_EDGT_BY_MOT_LUT1), sizeof(pPara->u8EdgeThByMot1));
        CamOsMemcpy(pPara->u8EdgeThByRadius_Sft, IQCFG_PTR(*pCfg, IQ_GNR_DIST_SFT_X), sizeof(pPara->u8EdgeThByRadius_Sft));
        CamOsMemcpy(pPara->u8EdgeThByRadius, IQCFG_PTR(*pCfg, IQ_GNR_DIST_LUT_Y), sizeof(pPara->u8EdgeThByRadius));
        pPara->u8SF1_str = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO_STR + 0));
        pPara->u8SF2_str = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO_STR + 1));
        pPara->u8SF3_KerStr = IQCFG_U8(*pCfg, IQ_GNR_SMOX);
        CamOsMemcpy(pPara->u8SF3_KerWei, IQCFG_PTR(*pCfg, IQ_GNR_SMOW), sizeof(pPara->u8SF3_KerWei));
        for (j = 0; j < 8; j++)
        {
            pPara->u8SF3_StrByLuma[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO_STR_BY_LUMA_LUT + j));
            pPara->u8SF3_StrByDir[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO_STR_BY_DIR_LUT + j));
            pPara->u8SF4_StrByLuma[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO1_STR_BY_LUMA_LUT + j));
        }
        for (j = 0; j < 16; j++)
        {
            pPara->u8SF3_StrByMot[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO_STR_BY_MOT_LUT + j));
            pPara->u8SF4_StrByMot[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_SMO1_STR_BY_MOT_LUT + j));
        }
        for (j = 0; j < 24; j++)
        {
            pPara->u8SF3_StrByHue[j] = IQ_SUBCLIP(128, IQCFG_U8(*pCfg, IQ_GNR_STR_BY_HUE_LUT + j));
        }
        CamOsMemcpy(pPara->u8SF3_StrByHue_SatTh, IQCFG_PTR(*pCfg, IQ_GNR_STR_BY_SAT_TH), sizeof(pPara->u8SF3_StrByHue_SatTh));
        CamOsMemcpy(pPara->u8SF3_StrByDir_Sft, IQCFG_PTR(*pCfg, IQ_GNR_SMO_STR_BY_DIR_SFT), sizeof(pPara->u8SF3_StrByDir_Sft));
        pPara->u8SF4_KerStr = IQCFG_U8(*pCfg, IQ_GNR_SMO1X);
        CamOsMemcpy(pPara->u8SF4_KerWei, IQCFG_PTR(*pCfg, IQ_GNR_SMO1W), sizeof(pPara->u8SF4_KerWei));
        pPara->u16Strength[0] = IQCFG_U16A(*pCfg, IQ_GNR_NRSTR, 0);
        pPara->u16Strength[1] = IQCFG_U16A(*pCfg, IQ_GNR_NRSTR, 1);
        CamOsMemcpy(pPara->u8StrengthByMot, IQCFG_PTR(*pCfg, IQ_GNR_NRSTR_BY_MOT_LUT), sizeof(pPara->u8StrengthByMot));
        CamOsMemcpy(pPara->u8StrengthByLuma, IQCFG_PTR(*pCfg, IQ_GNR_NRSTR_BY_LUMA_LUT), sizeof(pPara->u8StrengthByLuma));
        pPara->u8CombinationRatio = IQCFG_U8(*pCfg, IQ_GNR_SMO_WEI_E2);
    }
}

static void IQ_API20_Init_Hsv(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    MS_U8 u8Hue;
    IQ_HSV_CFG *pCfg;
    MI_ISP_IQ_HsvParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_HSV, handle->iq.IQ_HSV, sizeof(handle->iq_api20.IQ_HSV));
    api->HSV.bEnable = E_SS_IQ_FALSE;
    api->HSV.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->HSV.stAuto.stParaAPI[i] : &api->HSV.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_HSV[i] : &handle->iq_sub.IQ_HSV;
        for (j = 0; j < 24; j++)
        {
            u8Hue = IQCFG_U8(*pCfg, IQ_HSV_HUE_LUT + j);
            pPara->s16HueLut[j] = (u8Hue > 128) ? (128 - u8Hue) : u8Hue;
            pPara->u16SatLut[j] = IQCFG_U8(*pCfg, IQ_HSV_SAT_LUT + j);
            pPara->s16HueLut_ForUnitCCM[j] = 0;
            pPara->u16SatLut_ForUnitCCM[j] = 64;
        }
        pPara->u8GlobalSat = 64;
    }

    for (i = 0; i < ISO_INDMAX; i++)
    {
        handle->iq_api20.IQ_CCM_CCMSat[i] = 100;
        for (j = 0; j < 24; j++)
        {
            IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_HUE_LUT + j) = 0;
            IQCFG_U8(handle->iq_api20.IQ_HSV_UnitCCM[i], IQ_HSV_SAT_LUT + j) = 64;
            api->HSV_BY_ISO.stParaAPI[i].s16HueLut[j] = 0;
            api->HSV_BY_ISO.stParaAPI[i].u16SatLut[j] = 64;
        }
    }
}

static void IQ_API20_Init_Sharpness(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    MS_U16 u16Sum[9];
    IQ_YEE_CFG *pCfg;
    MI_ISP_IQ_SharpnessParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_YEE, handle->iq.IQ_YEE, sizeof(handle->iq_api20.IQ_YEE));
    api->SHP.bEnable = E_SS_IQ_FALSE;
    api->SHP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->SHP.u8DbgMode = IQCFG_U8(handle->iq_sub.IQ_YEE, IQ_YEE_EE_DBG_EN);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->SHP.stAuto.stParaAPI[i] : &api->SHP.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_YEE[i] : &handle->iq_sub.IQ_YEE;
        pPara->u8SharpnessUD[0] = IQCFG_U8(*pCfg, IQ_YEE_H_ALL_GAIN);
        pPara->u8SharpnessUD[1] = IQCFG_U8(*pCfg, IQ_YEE_M_ALL_GAIN);
        pPara->u8SharpnessUD[2] = IQCFG_U8(*pCfg, IQ_YEE_ML_ALL_GAIN);
        pPara->u8SharpnessD[0] = IQCFG_U8(*pCfg, IQ_YEE_H_DIR_GAIN);
        pPara->u8SharpnessD[1] = IQCFG_U8(*pCfg, IQ_YEE_M_DIR_GAIN);
        pPara->u8SharpnessD[2] = IQCFG_U8(*pCfg, IQ_YEE_ML_DIR_GAIN);
        pPara->u8StateByGain[0] = IQCFG_U8(*pCfg, IQ_YEE_DA_STATE_GAIN);
        pPara->u8StateByOffset[0] = IQCFG_U8(*pCfg, IQ_YEE_DA_STATE_COR);
        pPara->u8StateByGain[1] = IQCFG_U8(*pCfg, IQ_YEE_FREQ_STATE_GAIN);
        pPara->u8StateByOffset[1] = IQCFG_U8(*pCfg, IQ_YEE_FREQ_STATE_COR);
        for (j = 0; j < 4; j++)
        {
            pPara->u16UDWeiByState[j] = IQCFG_U16A(*pCfg, IQ_YEE_FREQ_WEI_ALL_S, j);
            pPara->u16DWeiByState[j] = IQCFG_U16A(*pCfg, IQ_YEE_FREQ_WEI_DIR_S, j);
        }
        pPara->u16EdgeGain = IQCFG_U16(*pCfg, IQ_YEE_EDGE_GAIN);
        pPara->u8DerRmNRCnt[0] = IQCFG_U8(*pCfg, IQ_YEE_DERING_YMIN_IDX);
        pPara->u8DerRmNRCnt[1] = IQCFG_U8(*pCfg, IQ_YEE_DERING_YMAX_IDX);
        pPara->u8BranchStrength = IQCFG_U8(*pCfg, IQ_YEE_EE_BRANCH_STR);
        CamOsMemcpy(pPara->u8StdvByY, IQCFG_PTR(*pCfg, IQ_YEE_STDV_Y), sizeof(pPara->u8StdvByY));
        CamOsMemcpy(pPara->u8StdvByMot, IQCFG_PTR(*pCfg, IQ_YEE_STDV_GAIN_MOT), sizeof(pPara->u8StdvByMot));
        CamOsMemcpy(pPara->u16UDWeiByMot, IQCFG_PTR(*pCfg, IQ_YEE_FREQ_WEI_MOT_ALL), sizeof(pPara->u16UDWeiByMot));
        CamOsMemcpy(pPara->u16DWeiByMot, IQCFG_PTR(*pCfg, IQ_YEE_FREQ_WEI_MOT_DIR), sizeof(pPara->u16DWeiByMot));
        CamOsMemcpy(pPara->u8UDGainByStd, IQCFG_PTR(*pCfg, IQ_YEE_STDV_GAIN_A), sizeof(pPara->u8UDGainByStd));
        CamOsMemcpy(pPara->u8DGainByStd, IQCFG_PTR(*pCfg, IQ_YEE_STDV_GAIN_D), sizeof(pPara->u8DGainByStd));
        CamOsMemcpy(pPara->u16UDEdgeKillLutUp, IQCFG_PTR(*pCfg, IQ_YEE_ETC_P_A), sizeof(pPara->u16UDEdgeKillLutUp));
        CamOsMemcpy(pPara->u16DEdgeKillLutUp, IQCFG_PTR(*pCfg, IQ_YEE_ETC_P_D), sizeof(pPara->u16DEdgeKillLutUp));
        CamOsMemcpy(pPara->u16DRatioByState, IQCFG_PTR(*pCfg, IQ_YEE_LABELE_WEI_STR), sizeof(pPara->u16DRatioByState));
        for (j = 0; j < 7; j++)
        {
            pPara->u16UDEdgeKillLutDown[j] = -IQCFG_U16A(*pCfg, IQ_YEE_ETC_N_A, j);
            pPara->u16DEdgeKillLutDown[j] = -IQCFG_U16A(*pCfg, IQ_YEE_ETC_N_D, j);
        }
        CamOsMemcpy(pPara->u8GainByStd, IQCFG_PTR(*pCfg, IQ_YEE_EE_STDV_GAIN), sizeof(pPara->u8GainByStd));
        CamOsMemcpy(pPara->u8GainByStdSft, IQCFG_PTR(*pCfg, IQ_YEE_EE_STDV_GAIN_SFT_X), sizeof(pPara->u8GainByStdSft));
        CamOsMemcpy(pPara->u8CorByY, IQCFG_PTR(*pCfg, IQ_YEE_COR_P), sizeof(pPara->u8CorByY));
        CamOsMemcpy(pPara->u8SclByY, IQCFG_PTR(*pCfg, IQ_YEE_SCALE_P), sizeof(pPara->u8SclByY));
        CamOsMemcpy(pPara->u8GainByMot, IQCFG_PTR(*pCfg, IQ_YEE_GAIN_BYMOT), sizeof(pPara->u8GainByMot));
        for (j = 0; j < 9; j++)
        {
            pPara->u8MotGainByY[j] = ~IQCFG_U8(*pCfg, IQ_YEE_35_70_FF + j);
        }
        CamOsMemcpy(pPara->u8DerOverShootGain, IQCFG_PTR(*pCfg, IQ_YEE_DERING_PGAIN), sizeof(pPara->u8DerOverShootGain));
        CamOsMemcpy(pPara->u8DerUnderShootGain, IQCFG_PTR(*pCfg, IQ_YEE_DERING_NGAIN), sizeof(pPara->u8DerUnderShootGain));
        CamOsMemcpy(pPara->u8DerGainByMot, IQCFG_PTR(*pCfg, IQ_YEE_DERING_MOT), sizeof(pPara->u8DerGainByMot));
        IQ_EeDeringSum(u16Sum, IQCFG_PTR(*pCfg, IQ_YEE_DERING_SFT_X));
        for (j = 0; j < 9; j++)
        {
            pPara->u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(*pCfg, IQ_YEE_DERING_UB, j) - u16Sum[j], 0, 2047);
            pPara->u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16Sum[j] - IQCFG_U16A(*pCfg, IQ_YEE_DERING_LB, j), 0, 2047);
        }
        CamOsMemcpy(pPara->u8StrengthByHue, IQCFG_PTR(*pCfg, IQ_YEE_EE_ADJBYHUE), sizeof(pPara->u8StrengthByHue));
        CamOsMemcpy(pPara->u8StrengthBySat, IQCFG_PTR(*pCfg, IQ_YEE_EE_SAT_TH), sizeof(pPara->u8StrengthBySat));
        CamOsMemcpy(pPara->u8BranchGainByStd, IQCFG_PTR(*pCfg, IQ_YEE_EE_BRANCH_STDV_GAIN), sizeof(pPara->u8BranchGainByStd));
    }
}

static void IQ_API20_Init_SharpnessEx(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    MS_U16 u16Sum[9];
    IQ_YEE1_CFG *pCfg;
    MI_ISP_IQ_SharpnessExParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_YEE1, handle->iq.IQ_YEE1, sizeof(handle->iq_api20.IQ_YEE1));
    api->SHP_EX.bEnable = E_SS_IQ_FALSE;
    api->SHP_EX.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->SHP_EX.u8DbgMode = IQCFG_U8(handle->iq_sub.IQ_YEE1, IQ_YEE1_EE_DBG_EN);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->SHP_EX.stAuto.stParaAPI[i] : &api->SHP_EX.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_YEE1[i] : &handle->iq_sub.IQ_YEE1;
        pPara->u8Sharpness[0] = IQCFG_U8(*pCfg, IQ_YEE1_H_ALL_GAIN);
        pPara->u8Sharpness[1] = IQCFG_U8(*pCfg, IQ_YEE1_M_ALL_GAIN);
        pPara->u8StateByGain = IQCFG_U8(*pCfg, IQ_YEE1_FREQ_STATE_GAIN);
        pPara->u8StateByOffset = IQCFG_U8(*pCfg, IQ_YEE1_FREQ_STATE_COR);
        for (j = 0; j < 4; j++)
        {
            pPara->u16WeiByState[j] = IQCFG_U16A(*pCfg, IQ_YEE1_FREQ_WEI_ALL_S, j);
        }
        pPara->u16EdgeGain = IQCFG_U16(*pCfg, IQ_YEE1_EDGE_GAIN);
        CamOsMemcpy(pPara->u8StdvByY, IQCFG_PTR(*pCfg, IQ_YEE1_STDV_Y), sizeof(pPara->u8StdvByY));
        CamOsMemcpy(pPara->u8StdvByMot, IQCFG_PTR(*pCfg, IQ_YEE1_STDV_GAIN_MOT), sizeof(pPara->u8StdvByMot));
        CamOsMemcpy(pPara->u16WeiByMot, IQCFG_PTR(*pCfg, IQ_YEE1_FREQ_WEI_MOT_ALL), sizeof(pPara->u16WeiByMot));
        CamOsMemcpy(pPara->u8GainByStd, IQCFG_PTR(*pCfg, IQ_YEE1_EE_STDV_GAIN), sizeof(pPara->u8GainByStd));
        CamOsMemcpy(pPara->u8GainByStdSft, IQCFG_PTR(*pCfg, IQ_YEE1_EE_STDV_GAIN_SFT_X), sizeof(pPara->u8GainByStdSft));
        CamOsMemcpy(pPara->u8CorByY, IQCFG_PTR(*pCfg, IQ_YEE1_COR_P), sizeof(pPara->u8CorByY));
        CamOsMemcpy(pPara->u8SclByY, IQCFG_PTR(*pCfg, IQ_YEE1_SCALE_P), sizeof(pPara->u8SclByY));
        CamOsMemcpy(pPara->u8GainByMot, IQCFG_PTR(*pCfg, IQ_YEE1_GAIN_BYMOT), sizeof(pPara->u8GainByMot));
        CamOsMemcpy(pPara->u8DerOverShootGain, IQCFG_PTR(*pCfg, IQ_YEE1_DERING_PGAIN), sizeof(pPara->u8DerOverShootGain));
        CamOsMemcpy(pPara->u8DerUnderShootGain, IQCFG_PTR(*pCfg, IQ_YEE1_DERING_NGAIN), sizeof(pPara->u8DerUnderShootGain));
        CamOsMemcpy(pPara->u8DerGainByMot, IQCFG_PTR(*pCfg, IQ_YEE1_DERING_MOT), sizeof(pPara->u8DerGainByMot));
        IQ_EeDeringSum(u16Sum, IQCFG_PTR(*pCfg, IQ_YEE1_DERING_SFT_X));
        for (j = 0; j < 9; j++)
        {
            pPara->u16DerOverShootLimitByY[j] = IQ_MINMAX(IQCFG_U16A(*pCfg, IQ_YEE1_DERING_UB, j) - u16Sum[j], 0, 2047);
            pPara->u16DerUnderShootLimitByY[j] = IQ_MINMAX(u16Sum[j] - IQCFG_U16A(*pCfg, IQ_YEE1_DERING_LB, j), 0, 2047);
        }
        CamOsMemcpy(pPara->u8StrengthByHue, IQCFG_PTR(*pCfg, IQ_YEE1_EE_ADJBYHUE), sizeof(pPara->u8StrengthByHue));
        CamOsMemcpy(pPara->u8StrengthBySat, IQCFG_PTR(*pCfg, IQ_YEE1_EE_SAT_TH), sizeof(pPara->u8StrengthBySat));
        CamOsMemcpy(pPara->u8EdgeKillLutSft, IQCFG_PTR(*pCfg, IQ_YEE1_ETC_SFT_X), sizeof(pPara->u8EdgeKillLutSft));
        CamOsMemcpy(pPara->u16EdgeKillLutUp, IQCFG_PTR(*pCfg, IQ_YEE1_ETC_P), sizeof(pPara->u16EdgeKillLutUp));
        for (j = 0; j < 7; j++)
        {
            pPara->u16EdgeKillLutDown[j] = -IQCFG_U16A(*pCfg, IQ_YEE1_ETC_N, j);
        }
    }
}

static void IQ_API20_Init_DarkShading(iq_handle_t *handle, IQAPI20_t *api)
{
    CamOsMemcpy(handle->iq_api20.IQ_DARK_SHADING, handle->iq.IQ_DARK_SHADING, sizeof(handle->iq_api20.IQ_DARK_SHADING));
    api->DARK_SHADING.bEnable = E_SS_IQ_FALSE;
    api->DARK_SHADING.stManual.stParaAPI.u16Radius = IQCFG_U16(handle->iq_sub.IQ_DARK_SHADING, IQ_DARK_SHADING_RADIUS);
    api->DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary = IQCFG_U8(handle->iq_sub.IQ_DARK_SHADING, IQ_DARK_SHADING_BLEND_R);
}

static void IQ_API20_Init_Dpc(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_DPC_CFG *pCfg;
    MI_ISP_IQ_DynamicDpParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
    api->DPC.bEnable = E_SS_IQ_FALSE;
    api->DPC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->DPC.stAuto.stParaAPI[i] : &api->DPC.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_DPC[i] : &handle->iq_sub.IQ_DPC;
        pPara->bHotPixEn = IQCFG_U8(*pCfg, IQ_DPC_LIGHT_EN);
        pPara->bDarkPixEn = IQCFG_U8(*pCfg, IQ_DPC_DARK_EN);
        pPara->u16HotPixCompSlpoe = IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_LR) >> 4;
        pPara->u16DarkPixCompSlpoe = IQCFG_U16(*pCfg, IQ_DPC_COLOR_RATIO_DR) >> 4;
        CamOsMemcpy(pPara->u8DpcThSft, IQCFG_PTR(*pCfg, IQ_DPC_16_3A_F), sizeof(pPara->u8DpcThSft));
        CamOsMemcpy(pPara->u16DpcThLut, IQCFG_PTR(*pCfg, IQ_DPC_16_3C_FFF), sizeof(pPara->u16DpcThLut));
        pPara->bBlendEn = IQCFG_U8(*pCfg, IQ_DPC_BLEND_EN);
        for (j = 0; j < 5; j++)
        {
            pPara->u16DiffLut[j] = IQCFG_U16A(*pCfg, IQ_DPC_THR_LUT_OUT, j);
            pPara->u16YLut[j] = IQCFG_U16A(*pCfg, IQ_DPC_Y_LUT_OUT, j);
        }
        pPara->u16DiffLut[5] = 1024;
        pPara->u16YLut[5] = 200;
    }
}

static void IQ_API20_Init_DpcCluster(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_DPC_CFG *pCfg;
    MI_ISP_IQ_DynamicDpClusterAttr_t *pPara;

    api->DPC_CLUSTER.bEnable = E_SS_IQ_FALSE;
    api->DPC_CLUSTER.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->DPC_CLUSTER.stAuto.stParaAPI[i] : &api->DPC_CLUSTER.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_DPC[i] : &handle->iq_sub.IQ_DPC;
        pPara->bSortEn = IQCFG_U8(*pCfg, IQ_DPC_SORT_EN);
        pPara->bSortRGGBEn[0] = IQCFG_U8(*pCfg, IQ_DPC_SORT_R_EN);
        pPara->bSortRGGBEn[1] = IQCFG_U8(*pCfg, IQ_DPC_SORT_GR_EN);
        pPara->bSortRGGBEn[2] = IQCFG_U8(*pCfg, IQ_DPC_SORT_GB_EN);
        pPara->bSortRGGBEn[3] = IQCFG_U8(*pCfg, IQ_DPC_SORT_B_EN);
        for (j = 0; j < 6; j++)
        {
            pPara->u16SortLumTblL[j] = IQCFG_U16A(*pCfg, IQ_DPC_SORT_LUMTBL_L, j);
            pPara->u16SortLumTblD[j] = IQCFG_U16A(*pCfg, IQ_DPC_SORT_LUMTBL_D, j);
        }
    }
}

static void IQ_API20_Init_Wdr(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_WDRLOC_CFG *pCfg;
    MI_ISP_IQ_WdrParam_t *pPara;

    CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
    api->WDR.bEnable = E_SS_IQ_FALSE;
    api->WDR.bDbgEn = E_SS_IQ_FALSE;
    api->WDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->WDR.u8BoxNum = IQCFG_U8(handle->iq_sub.IQ_WDRLOC, IQ_WDRLOC_RSV3);
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->WDR.stAuto.stParaAPI[i] : &api->WDR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_WDRLOC[i] : &handle->iq_sub.IQ_WDRLOC;
        if (i < ISO_INDMAX)
        {
            ((MS_U8 *)api->u8LevelDefStr)[i * 2] = IQCFG_U8(*pCfg, IQ_WDRLOC_SYN_L1 + 0);
            ((MS_U8 *)api->u8LevelDefStr)[i * 2 + 1] = IQCFG_U8(*pCfg, IQ_WDRLOC_SYN_L1 + 1);
        }
        pPara->u8GlobalDarkToneEnhance = 0;
        pPara->bDetailEnhance = IQCFG_U8(*pCfg, IQ_WDRLOC_ACDC_EN);
        pPara->u8Strength = IQCFG_U8(*pCfg, IQ_WDRLOC_STRENGTH);
        pPara->u8LocalStrength = IQCFG_U8(handle->iq_sub.IQ_WDRLOC, IQ_WDRLOC_SYN_SLP);
        pPara->u8LevelStrength = 0;
        pPara->u8DarkLimit = 0;
        pPara->u8BrightLimit = 0;
        pPara->u16WDRStrByYOft = IQCFG_U16(*pCfg, IQ_WDRLOC_ALPHA_I);
        for (j = 0; j < 15; j++)
        {
            pPara->u8WDRStrByYSft[j] = IQCFG_U8(*pCfg, IQ_WDRLOC_ALPHA_S + j);
        }
        for (j = 0; j < 16; j++)
        {
            pPara->u16WDRStrByY[j] = IQCFG_U16A(*pCfg, IQ_WDRLOC_ALPHA_V, j);
        }
    }
}

static void IQ_API20_Init_WdrNr(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    IQ_WDRLOC_CFG *pCfg;
    MI_ISP_IQ_WdrNrParam_t *pPara;

    api->WDR_NR.bEnable = E_SS_IQ_FALSE;
    api->WDR_NR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->WDR_NR.stAuto.stParaAPI[i] : &api->WDR_NR.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_WDRLOC[i] : &handle->iq_sub.IQ_WDRLOC;
        pPara->u8Strength = IQCFG_U8(*pCfg, IQ_WDRLOC_22_F_FF);
        CamOsMemcpy(pPara->u8NrStrMot, IQCFG_PTR(*pCfg, IQ_WDRLOC_21_10_FF), sizeof(pPara->u8NrStrMot));
        pPara->u8NrSlp = IQCFG_U8(*pCfg, IQ_WDRLOC_NR_SLP);
        CamOsMemcpy(pPara->u8NoiseLevelLut_X, IQCFG_PTR(*pCfg, IQ_WDRLOC_NR_KNOT), sizeof(pPara->u8NoiseLevelLut_X));
        CamOsMemcpy(pPara->u16NoiseLevelLut_Y, IQCFG_PTR(*pCfg, IQ_WDRLOC_NR_SIGMA), sizeof(pPara->u16NoiseLevelLut_Y));
        CamOsMemcpy(pPara->u8NoiseLevelMot, IQCFG_PTR(*pCfg, IQ_WDRLOC_21_18_FF), sizeof(pPara->u8NoiseLevelMot));
    }
}

static void IQ_API20_Init_WdrCurveFull(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    IQ_WDRLOC_CFG *pCfg;
    MI_ISP_IQ_WdrCurveFullParam_t *pPara;

    for (i = 0; i < 3; i++)
    {
        api->WDRCurveFull.bEnable[i] = E_SS_IQ_FALSE;
        api->WDRCurveFull.enOpType[i] = E_SS_IQ_OP_TYP_AUTO;
    }
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->WDRCurveFull.stAuto.stParaAPI[i] : &api->WDRCurveFull.stManual.stParaAPI;
        pCfg = (i < ISO_INDMAX) ? &handle->iq.IQ_WDRLOC[i] : &handle->iq_sub.IQ_WDRLOC;
        for (j = 0; j < 31; j++)
        {
            pPara->u8GlobalToneSft[j] = IQ_MINMAX(IQCFG_U8(*pCfg, IQ_WDRLOC_FB_S + j), 1, 15);
        }
        for (j = 0; j < 32; j++)
        {
            pPara->u16GlobalToneLut[j] = IQCFG_U16A(*pCfg, IQ_WDRLOC_FB_V, j);
        }
        for (j = 0; j < 33; j++)
        {
            pPara->u16Curve1[j] = IQCFG_U16A(*pCfg, IQ_WDRLOC_SAT_C, j);
            pPara->u16Curve2[j] = IQCFG_U16A(*pCfg, IQ_WDRLOC_LINEAR_C, j) >> 4;
        }
    }
}

static void IQ_API20_Init_ColorSpace(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    MS_U16 u16Matrix[9] = {66, 129, 25, 986, 950, 112, 112, 930, 1006};

    CamOsMemcpy(handle->iq_api20.IQ_R2Y, handle->iq.IQ_R2Y, sizeof(handle->iq_api20.IQ_R2Y));
    api->R2Y.bEnable = E_SS_IQ_FALSE;
    api->R2Y.stManual.stParaAPI.u8AddY16 = IQCFG_U8(handle->iq.IQ_R2Y[0], IQ_R2Y_Y_ADD_16_POST_EN);
    for (i = 0; i < 9; i++)
    {
        api->R2Y.stManual.stParaAPI.u16Matrix[i] = IQCFG_U16A(handle->iq.IQ_R2Y[0], IQ_R2Y_COEFF, i);
    }

    CamOsMemcpy(handle->iq_api20.IQ_COLORTRANS, handle->iq.IQ_COLORTRANS, sizeof(handle->iq_api20.IQ_COLORTRANS));
    api->COLORTRANS.bEnable = E_SS_IQ_FALSE;
    api->COLORTRANS.stManual.stParaAPI.u16Y_OFST = IQCFG_U8(handle->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_Y_OFFSET);
    api->COLORTRANS.stManual.stParaAPI.u16U_OFST = IQCFG_U8(handle->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_U_OFFSET);
    api->COLORTRANS.stManual.stParaAPI.u16V_OFST = IQCFG_U8(handle->iq_sub.IQ_COLORTRANS, IQ_COLORTRANS_V_OFFSET);
    for (i = 0; i < 9; i++)
    {
        api->COLORTRANS.stManual.stParaAPI.u16Matrix[i] = u16Matrix[i];
    }

    api->COLORTRANS_EX.bEnable = E_SS_IQ_FALSE;
    api->COLORTRANS_EX.stManual.stParaAPI.u8Type = 0;
}

static void IQ_API20_Init_Decompress(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;

    CamOsMemcpy(handle->iq_api20.IQ_DECOMP, handle->iq.IQ_DECOMP, sizeof(handle->iq_api20.IQ_DECOMP));
    api->DECOMPRESS.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 15; i++)
    {
        api->DECOMPRESS.stKnee[i].u16Offset = IQCFG_U16(handle->iq.IQ_DECOMP[0], IQ_DECOMP_R0_F0 + i * 6);
        api->DECOMPRESS.stKnee[i].s16Shift = IQCFG_U8(handle->iq.IQ_DECOMP[0], IQ_DECOMP_R0_F1 + i * 6);
        api->DECOMPRESS.stKnee[i].u16Ratio = IQCFG_U16(handle->iq.IQ_DECOMP[0], IQ_DECOMP_R0_F2 + i * 6);
        if (i != 14)
        {
            api->DECOMPRESS.stKnee[i].u16NextTh = IQCFG_U16A(handle->iq.IQ_DECOMP[0], IQ_DECOMP_RANGE0, i);
        }
    }
}

static void IQ_API20_Init_Lsc(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;
    MS_S32 s32X, s32Y, s32Radius, s32Shift;

    CamOsMemcpy(handle->iq_api20.IQ_LSC, handle->iq.IQ_LSC, sizeof(handle->iq_api20.IQ_LSC));
    api->LSC.bEnable = E_SS_IQ_FALSE;
    if (IQCFG_U8(handle->iq.IQ_LSC[0], IQ_LSC_SHIFT) == 0)
    {
        s32X = (MS_S32)handle->IqInput->nCropSizeW / 2;
        s32Y = (MS_S32)handle->IqInput->nCropSizeH / 2;
        s32Shift = 0;
        for (s32Radius = s32X * s32X + s32Y * s32Y; s32Radius > 1; s32Radius >>= 1)
        {
            s32Shift++;
        }
        s32Shift -= 8;
        api->LSC.u16CenterX = s32X;
        api->LSC.u16CenterY = s32Y;
        api->LSC.u8Shift = IQ_MINMAX(s32Shift, 0, 31);
    }
    else
    {
        api->LSC.u16CenterX = IQCFG_U16(handle->iq.IQ_LSC[0], IQ_LSC_CENTER_X);
        api->LSC.u16CenterY = IQCFG_U16(handle->iq.IQ_LSC[0], IQ_LSC_CENTER_Y);
        api->LSC.u8Shift = IQCFG_U8(handle->iq.IQ_LSC[0], IQ_LSC_SHIFT);
    }
    api->LSC.u16RateX = IQCFG_U16(handle->iq.IQ_LSC[0], IQ_LSC_RATE_X);
    api->LSC.u16RateY = IQCFG_U16(handle->iq.IQ_LSC[0], IQ_LSC_RATE_Y);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 32; j++)
        {
            api->LSC.u16RGainTable[i * 32 + j] = IQCFG_U16A(handle->iq.IQ_LSC[i], IQ_LSC_R_GAIN_TABLE, j);
            api->LSC.u16GGainTable[i * 32 + j] = IQCFG_U16A(handle->iq.IQ_LSC[i], IQ_LSC_G_GAIN_TABLE, j);
            api->LSC.u16BGainTable[i * 32 + j] = IQCFG_U16A(handle->iq.IQ_LSC[i], IQ_LSC_B_GAIN_TABLE, j);
        }
    }

    api->LSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        api->LSC_CTRL.u8RRatioByCct[i] = 128;
        api->LSC_CTRL.u8GRatioByCct[i] = 128;
        api->LSC_CTRL.u8BRatioByCct[i] = 128;
    }
    api->LSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    api->LSC_CTRL.RatioByBv.s32X[0] = -150000;
    api->LSC_CTRL.RatioByBv.s32X[1] = -130000;
    api->LSC_CTRL.RatioByBv.s32Y[0] = 0;
    api->LSC_CTRL.RatioByBv.s32Y[1] = 128;
}

static void IQ_API20_Init_Alsc(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i, j;

    CamOsMemcpy(handle->iq_api20.IQ_ALSC, handle->iq.IQ_ALSC, sizeof(handle->iq_api20.IQ_ALSC));
    api->ALSC.bEnable = E_SS_IQ_FALSE;
    api->ALSC.u8GridX = IQCFG_U8(handle->iq.IQ_ALSC[0], IQ_ALSC_GTBL_WIDTH_M1) + 1;
    api->ALSC.u8GridY = IQCFG_U8(handle->iq.IQ_ALSC[0], IQ_ALSC_GTBL_HEIGHT_M1) + 1;
    api->ALSC.u8DeltaMode = 0;
    api->ALSC.bDeltaModeAdvEn = E_SS_IQ_FALSE;
    CamOsMemcpy(api->ALSC.u8DeltaLutX, IQCFG_PTR(handle->iq.IQ_ALSC[0], IQ_ALSC_DEL_X_LUT), sizeof(api->ALSC.u8DeltaLutX));
    CamOsMemcpy(api->ALSC.u8DeltaLutY, IQCFG_PTR(handle->iq.IQ_ALSC[0], IQ_ALSC_DEL_Y_LUT), sizeof(api->ALSC.u8DeltaLutY));
    for (i = 0; i < 3; i++)
    {
        api->ALSC.u16CCTthr[i] = IQCFG_U16(handle->iq.IQ_ALSC[i], IQ_ALSC_CCT_THR);
        CamOsMemcpy(api->ALSC.u16TableR[i], IQCFG_PTR(handle->iq.IQ_ALSC[i], IQ_ALSC_R_GAIN_TABLE), sizeof(api->ALSC.u16TableR[i]));
        CamOsMemcpy(api->ALSC.u16TableG[i], IQCFG_PTR(handle->iq.IQ_ALSC[i], IQ_ALSC_G_GAIN_TABLE), sizeof(api->ALSC.u16TableG[i]));
        CamOsMemcpy(api->ALSC.u16TableB[i], IQCFG_PTR(handle->iq.IQ_ALSC[i], IQ_ALSC_B_GAIN_TABLE), sizeof(api->ALSC.u16TableB[i]));
    }

    api->ALSC_CTRL.bEnable = E_SS_IQ_FALSE;
    for (i = 0; i < 3; i++)
    {
        api->ALSC_CTRL.u8RRatioByCct[i] = 128;
        api->ALSC_CTRL.u8GRatioByCct[i] = 128;
        api->ALSC_CTRL.u8BRatioByCct[i] = 128;
    }
    api->ALSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    api->ALSC_CTRL.RatioByBv.s32X[0] = -150000;
    api->ALSC_CTRL.RatioByBv.s32X[1] = -130000;
    api->ALSC_CTRL.RatioByBv.s32Y[0] = 0;
    api->ALSC_CTRL.RatioByBv.s32Y[1] = 128;

    api->ALSC_REL.bEnable = E_SS_IQ_FALSE;
    api->ALSC_REL.u8Shift = 12;
    api->ALSC_REL.u16CCTthr[0] = 5000;
    api->ALSC_REL.u16CCTthr[1] = 3000;
    api->ALSC_REL.u16CCTthr[2] = 4000;
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 128; j++)
        {
            api->ALSC_REL.u16RGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            api->ALSC_REL.u16GGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
            api->ALSC_REL.u16BGainTable[i * 128 + j] = IQ_MIN(j * 8, 255);
        }
    }

    api->ALSC_ADJ.bEnable = E_SS_IQ_FALSE;
    api->ALSC_ADJ.u8DebugLevel = 0;
    api->ALSC_ADJ.u16ComplexTH = 0;
    api->ALSC_ADJ.u16MaxAdjustR = 256;
    api->ALSC_ADJ.u16MinAdjustR = 256;
    api->ALSC_ADJ.u16MaxAdjustB = 256;
    api->ALSC_ADJ.u16MinAdjustB = 256;
    api->ALSC_ADJ.u8CheckRange = 8;
    api->ALSC_ADJ.u8UniformLineTH = 8;
    api->ALSC_ADJ.GlobalStrengthByBv.u16NumOfPoints = 1;
    api->ALSC_ADJ.GlobalStrengthByBv.s32X[0] = 0;
    api->ALSC_ADJ.GlobalStrengthByBv.s32Y[0] = 100;
}

static void IQ_API20_Init_Dummy(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;

    api->DUMMY.bEnable = E_SS_IQ_FALSE;
    api->DUMMY.enOpType = E_SS_IQ_OP_TYP_AUTO;
    api->DUMMY.bLogEn = E_SS_IQ_FALSE;
    CamOsMemset(&api->DUMMY.stAuto, 0xFF, sizeof(api->DUMMY.stAuto));
    CamOsMemset(&api->DUMMY.stManual, 0xFF, sizeof(api->DUMMY.stManual));

    api->DUMMY_EX.bEnable = E_SS_IQ_FALSE;
    api->DUMMY_EX.bLogEn = E_SS_IQ_FALSE;
    CamOsMemset(&api->DUMMY_EX.stManual, 0xFF, sizeof(api->DUMMY_EX.stManual));
    for (i = 0; i < 16; i++)
    {
        api->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[6 + i] = handle->D3DPercentLUTInit[i];
    }
    api->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[23] = handle->D3DCounterThr;
}

static void IQ_API20_Init_Temperature(iq_handle_t *handle, IQAPI20_t *api)
{
    MS_S32 i;
    MI_ISP_IQ_TempParam_t *pPara;

    api->TEMP.bEnable = E_SS_IQ_FALSE;
    api->TEMP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    for (i = 0; i < 16; i++)
    {
        api->TEMP.u8TemperatureLut[i] = i * 10;
    }
    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->TEMP.stAuto.stParaAPI[i] : &api->TEMP.stManual.stParaAPI;
        pPara->s16ObcOffset = 0;
        pPara->u8DynamicDPRatio = 50;
        pPara->u8CrosstalkRatio = 50;
        pPara->u8NRDeSpikeRatio = 50;
        pPara->u8NR3DRatio[0] = 50;
        pPara->u8NR3DRatio[1] = 50;
        pPara->u8NRLumaRatio = 50;
        pPara->u8SharpnessRatio[0] = 50;
        pPara->u8SharpnessRatio[1] = 50;
        pPara->u8SaturationRatio = 50;
        pPara->u8ColorToneRatio[0] = 50;
        pPara->u8ColorToneRatio[1] = 50;
        pPara->u8ColorToneRatio[2] = 50;
    }
}

static void IQ_API20_Init_WdrCurveParam(iq_handle_t *handle, IQAPI20_t *api)
{
    static const MI_S32 s32GlobalTone[7] = {256, 32, 4, 1024, -6, 5170, 2048};
    static const MI_S32 s32Curve1[9] = {492, 4096, 492, 4096, 1024, 1024, 1024, 2470, 2048};
    static const MI_S32 s32Curve2[9] = {5, 1738, 5, 1738, 490, 1024, -6, 3800, 2048};
    MS_S32 i, j;
    MI_ISP_IQ_WdrCurveParam_t *pPara;

    for (i = 0; i <= ISO_INDMAX; i++)
    {
        pPara = (i < ISO_INDMAX) ? &api->WDRCurveParam.stAuto.stParaAPI[i] : &api->WDRCurveParam.stManual.stParaAPI;
        for (j = 0; j < 7; j++)
        {
            pPara->s32GlobalTone[j] = s32GlobalTone[j];
        }
        for (j = 0; j < 9; j++)
        {
            pPara->s32Curve1[j] = s32Curve1[j];
            pPara->s32Curve2[j] = s32Curve2[j];
        }
    }
}

MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2)
{
    MS_U32 i;

    for (i = 0; i < sizeof(handle2->APITrigger.APICHK) / sizeof(handle2->APITrigger.APICHK[0]); i++)
    {
        handle2->APITrigger.APICHK[i] = 0;
        handle2->BYPASS.BypassCHK[i] = 0;
    }

    for (i = 0; i < sizeof(handle1->IP2API) / sizeof(handle1->IP2API[0]); i++)
    {
        CamOsMemset(handle1->IP2API[i], 0, sizeof(handle1->IP2API[i]));
        hal_IQ_API20_IP2API(handle1, i);
    }

    handle1->IQGroupHold = 0;

    IQ_API20_Init_Demosaic(handle1, handle2);
    IQ_API20_Init_Pfc(handle1, handle2);
    IQ_API20_Init_AwbAlign(handle1, handle2);
    IQ_API20_Init_Nr3d(handle1, handle2);
    IQ_API20_Init_Siir(handle1, handle2);
    IQ_API20_Init_Xnr(handle1, handle2);
    IQ_API20_Init_YuvGamma(handle1, handle2);
    IQ_API20_Init_NrDespike(handle1, handle2);
    IQ_API20_Init_Ccm(handle1, handle2);
    IQ_API20_Init_Saturation(handle1, handle2);
    IQ_API20_Init_Dobc(handle1, handle2);
    IQ_API20_Init_FalseColor(handle1, handle2);
    IQ_API20_Init_Crosstalk(handle1, handle2);
    IQ_API20_Init_Levels(handle1, handle2);
    IQ_API20_Init_Gamma(handle1, handle2);
    IQ_API20_Init_ColorToGray(handle1, handle2);
    IQ_API20_Init_Gnr(handle1, handle2);
    IQ_API20_Init_Hsv(handle1, handle2);
    IQ_API20_Init_Sharpness(handle1, handle2);
    IQ_API20_Init_SharpnessEx(handle1, handle2);
    IQ_API20_Init_DarkShading(handle1, handle2);
    IQ_API20_Init_Dpc(handle1, handle2);
    IQ_API20_Init_DpcCluster(handle1, handle2);
    IQ_API20_Init_Wdr(handle1, handle2);
    IQ_API20_Init_WdrNr(handle1, handle2);
    IQ_API20_Init_WdrCurveFull(handle1, handle2);
    IQ_API20_Init_ColorSpace(handle1, handle2);
    handle2->DEFOG.bEnable = E_SS_IQ_FALSE;
    handle2->DEFOG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    IQ_API20_Init_Decompress(handle1, handle2);
    IQ_API20_Init_Lsc(handle1, handle2);
    IQ_API20_Init_Alsc(handle1, handle2);
    IQ_API20_Init_Dummy(handle1, handle2);
    IQ_API20_Init_Temperature(handle1, handle2);
    IQ_API20_Init_WdrCurveParam(handle1, handle2);
    handle2->SYS_MCNR.bEnable = E_SS_IQ_TRUE;

    return 0;
}

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind)
{
    switch (omx_ind)
    {
    case 0x02:
        IQ_API20_SET_CCM(handle, isoind);
        break;
    case 0x03:
        IQ_API20_SET_YCUVM10(handle, isoind);
        IQ_API20_SET_ADJUV(handle, isoind);
        break;
    case 0x06:
        IQ_API20_SET_FCOLOR(handle, isoind);
        break;
    case '\a':
        IQ_API20_SET_GE(handle, isoind);
        break;
    case '\b':
        IQ_API20_SET_SpikeNR(handle, isoind);
        break;
    case '\t':
        IQ_API20_SET_YEE(handle, isoind);
        break;
    case '\n':
        IQ_API20_SET_NR3D(handle, isoind);
        break;
    case '\v':
    case '\f':
    case '\r':
    case 0x17:
        IQ_API20_SET_YUVGAMA(handle, isoind);
        break;
    case 0x0e:
    case '0':
        IQ_API20_SET_GAMA_C2A_ISP(handle, isoind);
        break;
    case 0x0f:
        IQ_API20_SET_CTG(handle, isoind);
        break;
    case 0x13:
        IQ_API20_SET_DPC(handle, isoind);
        break;
    case 0x14:
        IQ_API20_SET_HSV(handle, isoind);
        break;
    case 0x15:
        IQ_API20_SET_WDR_LOC(handle, isoind);
        break;
    case 0x19:
        IQ_API20_SET_COLORTRANS(handle, isoind);
        break;
    case 0x1c:
        IQ_API20_SET_PFC(handle, isoind);
        break;
    case 0x1d:
        IQ_API20_SET_SIIR(handle, isoind);
        break;
    case 0x1e:
        IQ_API20_SET_DEMOSAIC(handle, isoind);
        break;
    case '\"':
        IQ_API20_SET_R2Y(handle, isoind);
        break;
    case '#':
        IQ_API20_SET_LSC(handle, isoind);
        break;
    case '%':
        IQ_API20_SET_ALSC(handle, isoind);
        break;
    case '\'':
        IQ_API20_SET_DPC_CLUSTER(handle, isoind);
        break;
    case '*':
        IQ_API20_SET_YEE_EX(handle, isoind);
        break;
    case ',':
        IQ_API20_SET_GNR(handle, isoind);
        break;
    case '-':
        IQ_API20_SET_DUMMY(handle, isoind);
        break;
    case '.':
        IQ_API20_SET_DUMMY_EX(handle, isoind);
        break;
    case '/':
        IQ_API20_SET_WDRCurveFull(handle, isoind);
        break;
    case '1':
        IQ_API20_SET_XNR(handle, isoind);
        break;
    case '2':
        IQ_API20_SET_TEMP(handle, isoind);
        break;
    case '6':
        IQ_API20_SET_WDR_NR(handle, isoind);
        break;
    case '8':
        IQ_API20_SET_DARKSHADING(handle, isoind);
        break;
    case ';':
        IQ_API20_SET_COLORTRANS_EX(handle, isoind);
        break;
    case '@':
        IQ_API20_SET_DOBC(handle, isoind);
        break;
    case 'I':
        IQ_API20_SET_DECOMPRESS(handle);
    }
    return 1;
}

MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MI_ISP_IQ_DemosaicParam_t *pPara;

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
        CamOsMemcpy(handle->iq_api20.IQ_DM, handle->iq.IQ_DM, sizeof(handle->iq_api20.IQ_DM));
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
            pPara = (handle->IQAPI20.DM.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.DM.stAuto.stParaAPI[i] : &handle->IQAPI20.DM.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_GRADIENT_THRD) = pPara->u8GradientTh;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_BRATIO) = pPara->u8BRatio;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DBG_MODE) = handle->IQAPI20.DM.u8DbgMode;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_RANGE) = pPara->u8SmoRange;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_DETAIL_INTP_EN) = pPara->bDetailIntpEn;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_EN) = pPara->bSmoEn2;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_SMOOTH_STR) = pPara->u8SmoStrength;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DM[i], IQ_DM_25_6_F), pPara->u8VarThX, sizeof(pPara->u8VarThX));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DM[i], IQ_DM_VAR_TH_REMAP_X4), pPara->u16VarThY, sizeof(pPara->u16VarThY));
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_25_0_40) = pPara->bSmoEn1;
            IQCFG_U8(handle->iq_api20.IQ_DM[i], IQ_DM_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    MS_U8 *pVal;
    MS_U8 *pVal2;
    int s32Val;
    MI_ISP_IQ_FalseColorAutoAttr_t *pVal3;
    MI_U8 stU8;
    MI_U8 stU82;
    MI_U8 stU83;
    MS_U8 stMSU8;
    MI_ISP_IQ_OpType_e stISPIQOpTypee;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if (((handle->IQAPI20).BYPASS.BypassCHK[0x1e] == 1) ||
            ((handle->IQAPI20).DM.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
            {
                hal_IQ_API20_SET_ALL(handle, 0x1e, 0xff);
            }
        }
        else
        {
            CamOsMemcpy((handle->iq_api20).IQ_DM, (handle->iq).IQ_DM, 0x480);
        }
        if ((handle->IQAPI20).BYPASS.BypassCHK[6] == 1)
        {
            for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
            {
                (handle->iq_api20).IQ_DM[s32Val].data[1] = 0;
            }
        }
        else if ((handle->IQAPI20).FCOLOR.bEnable == E_SS_IQ_TRUE)
        {
            stISPIQOpTypee = (handle->IQAPI20).FCOLOR.enOpType;
            pVal3 = &(handle->IQAPI20).FCOLOR.stAuto;
            pVal = (handle->iq_api20).IQ_DM[0].data + 1;
            if ((handle->IQAPI20).FCOLOR.bDbgEn == E_SS_IQ_FALSE)
            {
                stMSU8 = 0;
            }
            else
            {
                stMSU8 = 0x03;
            }
            do
            {
                if (stISPIQOpTypee == E_SS_IQ_OP_TYP_AUTO)
                {
                    stU83 = pVal3->stParaAPI[0].u8ColorSpaceSel;
                    stU82 = pVal3->stParaAPI[0].u8Preserve;
                    stU8 = pVal3->stParaAPI[0].u8Strength;
                }
                else
                {
                    stU83 = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8ColorSpaceSel;
                    stU82 = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8Preserve;
                    stU8 = (handle->IQAPI20).FCOLOR.stManual.stParaAPI.u8Strength;
                }
                pVal[4] = stMSU8;
                pVal3 = (MI_ISP_IQ_FalseColorAutoAttr_t *)(pVal3->stParaAPI + 1);
                pVal[0x36] = stU83;
                pVal[0x39] = stU82;
                pVal[0x3b] = stU8;
                pVal2 = pVal + 0x48;
                *pVal = 0x01;
                pVal = pVal2;
            } while (pVal2 != (handle->iq_api20).IQ_CCM[0].data + 1);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U16 *pu16DiffIn;
    MS_U16 *pu16YIn;
    MI_ISP_IQ_DynamicDpParam_t *pPara;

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
        CamOsMemcpy(handle->iq_api20.IQ_DPC, handle->iq.IQ_DPC, sizeof(handle->iq_api20.IQ_DPC));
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
            pPara = (handle->IQAPI20.DPC.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.DPC.stAuto.stParaAPI[i] : &handle->IQAPI20.DPC.stManual.stParaAPI;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_LIGHT_EN) = pPara->bHotPixEn;
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_DARK_EN) = pPara->bDarkPixEn;
            for (j = 0; j < 5; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_LR, j) = IQ_MIN(pPara->u16HotPixCompSlpoe * 16, 4095);
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_COLOR_RATIO_DR, j) = IQ_MIN(pPara->u16DarkPixCompSlpoe * 16, 4095);
            }
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DPC[i], IQ_DPC_16_3A_F), pPara->u8DpcThSft, sizeof(pPara->u8DpcThSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_DPC[i], IQ_DPC_16_3C_FFF), pPara->u16DpcThLut, sizeof(pPara->u16DpcThLut));
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_BLEND_EN) = ((MS_U8)pPara->bBlendEn != E_SS_IQ_FALSE) ? 1 : 0;
            for (j = 0; j < 5; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_OUT, j) = pPara->u16DiffLut[j];
                IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_OUT, j) = pPara->u16YLut[j];
            }
            pu16DiffIn = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_IN);
            pu16YIn = (MS_U16 *)IQCFG_PTR(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_IN);
            for (j = 0; j < 6; j++)
            {
                if (j == 0)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = (pPara->u16DiffLut[0] * 1024) / pu16DiffIn[0];
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((pPara->u16YLut[0] - 1024) * 1024) / pu16YIn[0];
                }
                else if (j == 5)
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = ((pPara->u16DiffLut[5] - pPara->u16DiffLut[4]) * 1024) / (4095 - pu16DiffIn[4]);
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((pPara->u16YLut[5] - pPara->u16YLut[4]) * 1024) / (4095 - pu16YIn[4]);
                }
                else
                {
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_THR_LUT_SLOPE, j) = ((pPara->u16DiffLut[j] - pPara->u16DiffLut[j - 1]) * 1024) / (pu16DiffIn[j] - pu16DiffIn[j - 1]);
                    IQCFG_U16A(handle->iq_api20.IQ_DPC[i], IQ_DPC_Y_LUT_SLOPE, j) = ((pPara->u16YLut[j] - pPara->u16YLut[j - 1]) * 1024) / (pu16YIn[j] - pu16YIn[j - 1]);
                }
            }
            IQCFG_U8(handle->iq_api20.IQ_DPC[i], IQ_DPC_EN) = 1;
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 *pVal;
    MI_U16 *pVal2;
    MS_U8 *pVal3;
    MS_U8 *pVal4;
    MI_U16 *pVal5;
    int s32Val;
    int s32Val2;
    MI_U16 *pVal6;
    MS_U8 stMSU8;
    MS_U8 stMSU82;
    MI_U16 *pVal7;
    MS_U8 stMSU83;
    MS_U8 stMSU84;
    MS_U8 stMSU85;
    MI_U16 stU16s[6];
    MI_U16 stU16s2[8];
    MI_U16 *pVal8;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }
    if ((handle->IQAPI20).BYPASS.BypassCHK[0x13] == 1)
    {
        if (isoind != 0xff)
        {
        next:
            hal_IQ_API20_SET_ALL(handle, 0x13, 0xff);
            goto next3;
        }
    next2:
        pVal4 = (handle->iq_api20).IQ_DPC[0].data + 1;
        do
        {
            pVal4[1] = 0;
            pVal3 = pVal4 + 0x94;
            *pVal4 = 0;
            pVal4 = pVal3;
        } while ((handle->iq_api20).IQ_ANTICT[0].data + 1 != pVal3);
    }
    else
    {
        if ((handle->IQAPI20).DPC.bEnable == E_SS_IQ_TRUE)
        {
            if (isoind != 0xff)
                goto next;
        }
        else
        {
            CamOsMemcpy((handle->iq_api20).IQ_DPC, (handle->iq).IQ_DPC, 0x940);
        next3:
            if ((handle->IQAPI20).BYPASS.BypassCHK[0x13] == 1)
                goto next2;
        }
        if ((handle->IQAPI20).DPC_CLUSTER.bEnable == E_SS_IQ_TRUE)
        {
            pVal2 = (handle->IQAPI20).DPC_CLUSTER.stAuto.stParaAPI[0].u16SortLumTblL;
            pVal4 = (handle->iq_api20).IQ_DPC[0].data + 0x84;
            s32Val2 = 0;
            do
            {
                pVal4[-0x83] = 0x01;
                pVal4[-0x82] = 0x01;
                if ((handle->IQAPI20).DPC_CLUSTER.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    stMSU82 = (MS_U8)((MI_ISP_IQ_DynamicDpClusterAttr_t *)(pVal2 + -10))->bSortEn;
                    stMSU85 = (MS_U8) * (MI_ISP_IQ_Bool_e *)(pVal2 + -8);
                    stMSU84 = (MS_U8) * (MI_ISP_IQ_Bool_e *)(pVal2 + -6);
                    stMSU8 = (MS_U8) * (MI_ISP_IQ_Bool_e *)(pVal2 + -4);
                    stMSU83 = (MS_U8) * (MI_ISP_IQ_Bool_e *)(pVal2 + -2);
                    s32Val = 0;
                    pVal5 = pVal2;
                    pVal6 = stU16s2;
                    pVal7 = stU16s;
                    do
                    {
                        s32Val++;
                        *pVal7 = *pVal5;
                        *pVal6 = pVal5[6];
                        pVal5++;
                        pVal6++;
                        pVal7++;
                    } while (s32Val != 6);
                }
                else
                {
                    stMSU82 = (MS_U8)(handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.bSortEn;
                    stMSU85 = (MS_U8)(handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0];
                    stMSU84 = (MS_U8)(handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1];
                    stMSU8 = (MS_U8)(handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2];
                    stMSU83 = (MS_U8)(handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3];
                    pVal5 = (handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL;
                    pVal6 = stU16s2;
                    pVal7 = stU16s;
                    do
                    {
                        pVal8 = pVal5 + 1;
                        *pVal7 = *pVal5;
                        *pVal6 = pVal5[6];
                        pVal5 = pVal8;
                        pVal6++;
                        pVal7++;
                    } while (pVal8 != (handle->IQAPI20).DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblD);
                }
                pVal4[-0x11] = stMSU8;
                pVal4[-0x14] = stMSU82;
                pVal4[-0x13] = stMSU85;
                pVal4[-0x12] = stMSU84;
                pVal4[-0x10] = stMSU83;
                pVal3 = pVal4 + -12;
                pVal5 = stU16s2;
                pVal6 = stU16s;
                do
                {
                    pVal = pVal3 + 2;
                    *(MI_U16 *)pVal = *pVal6;
                    *(MI_U16 *)(pVal3 + 14) = *pVal5;
                    pVal3 = pVal;
                    pVal5++;
                    pVal6++;
                } while (pVal != pVal4);
                s32Val2 += 0x94;
                pVal2 += 0x16;
                ((IQ_DPC_CFG *)(pVal4 + -0x84))->data[0] = 0x01;
                pVal4 += 0x94;
            } while (s32Val2 != 0x940);
        }
    }
    return 0;
}

MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i, j;
    MS_U8 *pu8DefStr;
    MI_ISP_IQ_WdrParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
    {
        handle->D3DCount = handle->D3DCounterThr;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 0;
        }
    }
    else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.WDR.stAuto.stParaAPI[i] : &handle->IQAPI20.WDR.stManual.stParaAPI;
            pu8DefStr = (MS_U8 *)handle->IQAPI20.u8LevelDefStr + i * 2;
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ACDC_EN) = pPara->bDetailEnhance;
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_STRENGTH) = pPara->u8Strength;
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_SLP) = pPara->u8LocalStrength;
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L1 + 0) = Interp(0, 255, 0, pu8DefStr[0], pPara->u8LevelStrength);
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_SYN_L1 + 1) = Interp(0, 255, 0, pu8DefStr[1], pPara->u8LevelStrength);
            IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_BRIGHT) = IQ_MIN((256 - pPara->u8BrightLimit) * 16, 4095);
            IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_AMPLIMIT_DARK) = IQ_MIN((256 - pPara->u8DarkLimit) * 16, 4095);
            for (j = 0; j < 16; j++)
            {
                IQCFG_U16A(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_V, j) = pPara->u16WDRStrByY[j];
            }
            for (j = 0; j < 15; j++)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_S + j) = pPara->u8WDRStrByYSft[j];
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
            {
                CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_LINEAR_C), IQCFG_PTR(handle->iq.IQ_WDRLOC[IQ_MIN(pPara->u8GlobalDarkToneEnhance, 15)], IQ_WDRLOC_LINEAR_C), 66);
            }
            IQCFG_U16(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_ALPHA_I) = pPara->u16WDRStrByYOft;
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_RSV3) = handle->IQAPI20.WDR.u8BoxNum;
            if (handle->IQAPI20.WDR.bDbgEn != E_SS_IQ_FALSE)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = 2;
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0) ? 1 : 0;
            }
            IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_EN) = 1;
        }
    }
    else
    {
        CamOsMemcpy(handle->iq_api20.IQ_WDRLOC, handle->iq.IQ_WDRLOC, sizeof(handle->iq_api20.IQ_WDRLOC));
        if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_NR, isoind);
        }
        if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE || handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
        {
            hal_IQ_API20_SET_ALL(handle, E_API20_WDR_CURVE_FULL, isoind);
        }
        if (handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE && handle->IQAPI20.PFC.u8DbgEn != 0)
        {
            for (i = 0; i < ISO_INDMAX; i++)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = 1;
            }
        }
    }

    return 0;
}

MS_S32 IQ_API20_SET_WDR_NR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 stMSS32;
    MI_U8 *src;
    int s32Val;
    MS_U8 *dest;
    MI_U8 *src_00;

    if (handle->iq_op == IQ_OP_STOP)
    {
        stMSS32 = -1;
    }
    else
    {
        if ((handle->IQAPI20).BYPASS.BypassCHK[0x15] != 1)
        {
            if ((handle->IQAPI20).WDR_NR.bEnable == E_SS_IQ_TRUE)
            {
                dest = (handle->iq_api20).IQ_WDRLOC[0].data + 13;
                src_00 = (handle->IQAPI20).WDR_NR.stAuto.stParaAPI[0].u8NrStrMot;
                do
                {
                    dest[0x3b] = 0x01;
                    if ((handle->IQAPI20).WDR_NR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                    {
                        dest[0x40] = ((MI_ISP_IQ_WdrNrParam_t *)(src_00 + -1))->u8Strength;
                        CamOsMemcpy(dest, src_00, 0x10);
                        dest[0x241] = src_00[0x10];
                        CamOsMemcpy(dest + 0x242, src_00 + 0x11, 10);
                        CamOsMemcpy(dest + 0x24c, src_00 + 0x1b, 0x14);
                        src = src_00 + 0x2f;
                    }
                    else
                    {
                        dest[0x40] = (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u8Strength;
                        CamOsMemcpy(dest, (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u8NrStrMot, 0x10);
                        dest[0x241] = (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u8NrSlp;
                        CamOsMemcpy(dest + 0x242,
                                    (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u8NoiseLevelLut_X, 10);
                        CamOsMemcpy(dest + 0x24c,
                                    (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u16NoiseLevelLut_Y, 0x14);
                        src = (handle->IQAPI20).WDR_NR.stManual.stParaAPI.u8NoiseLevelMot;
                    }
                    src_00 += 0x40;
                    CamOsMemcpy(dest + 0x10, src, 0x10);
                    dest[-12] = 0x01;
                    dest += 0x26f;
                } while ((handle->iq_api20).IQ_SpikeNR[0].data + 13 != dest);
            }
            else
            {
                CamOsMemcpy((handle->iq_api20).IQ_WDRLOC, (handle->iq).IQ_WDRLOC, 0x26f0);
                if ((handle->IQAPI20).WDR.bEnable == E_SS_IQ_TRUE)
                {
                    hal_IQ_API20_SET_ALL(handle, 0x15, isoind);
                }
                if ((((handle->IQAPI20).WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE) ||
                     ((handle->IQAPI20).WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)) ||
                    ((handle->IQAPI20).WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE))
                {
                    hal_IQ_API20_SET_ALL(handle, '/', isoind);
                }
                if (((handle->IQAPI20).PFC.bEnable != E_SS_IQ_FALSE) &&
                    ((handle->IQAPI20).PFC.u8DbgEn != 0))
                {
                    for (s32Val = 0; s32Val < ISO_INDMAX; s32Val++)
                    {
                        (handle->iq_api20).IQ_WDRLOC[s32Val].data[2] = 0x01;
                    }
                }
            }
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 i;
    MI_ISP_IQ_PfcParam_t *pPara;

    if (handle->iq_op == IQ_OP_STOP)
    {
        return -1;
    }

    if (handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 1)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_22_1_4000) = 0;
        }
    }
    else if (handle->IQAPI20.PFC.bEnable == E_SS_IQ_TRUE)
    {
        for (i = 0; i < ISO_INDMAX; i++)
        {
            pPara = (handle->IQAPI20.PFC.enOpType == E_SS_IQ_OP_TYP_AUTO) ? &handle->IQAPI20.PFC.stAuto.stParaAPI[i] : &handle->IQAPI20.PFC.stManual.stParaAPI;
            if (handle->IQAPI20.PFC.u8DbgEn != 0)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = 1;
                IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_DBG_MODE) = handle->IQAPI20.PFC.u8DbgEn - 1;
            }
            else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_FALSE || handle->IQAPI20.WDR.bDbgEn == E_SS_IQ_FALSE)
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = 0;
                IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_DBG_MODE) = 0;
            }
            else
            {
                IQCFG_U8(handle->iq_api20.IQ_WDRLOC[i], IQ_WDRLOC_21_26_700) = 2;
                IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_DBG_MODE) = 0;
            }
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_KERNEL) = pPara->u8MaskSel;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_USTR) = pPara->u8UStrength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_VSTR) = pPara->u8VStrength;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_USTR_HCLIP) = pPara->u8UStrengthLimit;
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_VSTR_HCLIP) = pPara->u8VStrengthLimit;
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_VARL_V), pPara->u16PFCByY, sizeof(pPara->u16PFCByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_HUE_STR), pPara->u8PFCByHue, sizeof(pPara->u8PFCByHue));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_DR_V), pPara->u16PFCByContrast, sizeof(pPara->u16PFCByContrast));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_VARL_V2), pPara->u16BLCCByY, sizeof(pPara->u16BLCCByY));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_HUE_STR2), pPara->u8BLCCByHue, sizeof(pPara->u8BLCCByHue));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_DR_V2), pPara->u16BLCCByContrast, sizeof(pPara->u16BLCCByContrast));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_VARL_S), pPara->u8ByYSft, sizeof(pPara->u8ByYSft));
            CamOsMemcpy(IQCFG_PTR(handle->iq_api20.IQ_PFC[i], IQ_PFC_DR_S), pPara->u8ByContrastSft, sizeof(pPara->u8ByContrastSft));
            IQCFG_U8(handle->iq_api20.IQ_PFC[i], IQ_PFC_22_1_4000) = 1;
        }
    }
    else
    {
        hal_IQ_API20_SET_ALL(handle, E_API20_WDR_LOC, isoind);
    }

    return 0;
}
