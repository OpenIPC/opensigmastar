#include <linux/string.h>
#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dnr04.h"
#include "../iford_reg_isp_dnr05.h"
#include "../iford_reg_isp_dnr06.h"
#include "../iford_reg_isp_dnr07.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain1.h"
#include "../iford_reg_isp_hdr1.h"
#include "../iford_reg_isp_hdr.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rgbir.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_tnr_log.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_wdr2.h"
#include "../iford_reg_isp_wdr3.h"
#include "../iford_reg_isp_wdr4.h"
#include "../iford_reg_isp_wdr5.h"
#include "../iford_reg_isp_wdr6.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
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

MS_S32 IQ_API20_SET_DEFOG(iq_handle_t *handle, MS_U8 isoind);

#define IQCFG_PTR(cfg, ofs)         (&(cfg).data[ofs])
#define IQCFG_U8(cfg, ofs)          ((cfg).data[ofs])
#define IQCFG_U16(cfg, ofs)         (*(MS_U16 *)&(cfg).data[ofs])
#define IQCFG_U16A(cfg, ofs, n)     (((MS_U16 *)&(cfg).data[ofs])[n])
#define IQCFG_U32A(cfg, ofs, n)     (((MS_U32 *)&(cfg).data[ofs])[n])

#define IQ_MIN(a, b)                (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b)                (((a) > (b)) ? (a) : (b))
#define IQ_MINMAX(v, lo, hi)        (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))
#define IQ_SUBCLIP(a, b)            (((a) > (b)) ? ((a) - (b)) : 0)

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
MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind);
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
int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData);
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

MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t strHDRWdrCurve = {
    .u16HDRRatio = 0x4000,
    .u8CompleteFlag = 1,
    .u16WDRCurve2 = {
        0, 127, 255, 383, 511, 639, 767, 895, 1023, 1151, 1279, 1407, 1535, 1663, 1791, 1919, 2047, 2175, 2303,
        2431, 2559, 2687, 2815, 2943, 3071, 3199, 3327, 3455, 3583, 3711, 3839, 3967, 4095
    },
    .u8WDRCurveSft = {
        6, 6, 7, 7, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13,
        13
    },
    .strWDRCompStrLut = {
        .u16NumOfPoints = 7,
        .s32Y = {128, 128, 128, 128, 128, 128, 128},
        .s32X = {1024, 2048, 4096, 8192, 16384, 32768, 65536},
    },
    .strWDRImproveDRStrLut = {
        .u16NumOfPoints = 7,
        .s32Y = {100, 100, 100, 100, 100, 100, 100},
        .s32X = {1024, 2048, 4096, 8192, 16384, 32768, 65536},
    },
};

MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t strLDRWdrCurve = {
    .u16HDRRatio = 0x4000,
    .u8ImproveStr = 1,
    .u8CompleteFlag = 1,
    .u16WDRCurve2 = {
        0, 127, 255, 383, 511, 639, 767, 895, 1023, 1151, 1279, 1407, 1535, 1663, 1791, 1919, 2047, 2175, 2303,
        2431, 2559, 2687, 2815, 2943, 3071, 3199, 3327, 3455, 3583, 3711, 3839, 3967, 4095
    },
    .u16HDRAvgYx10 = 400,
    .u16LDRAvgYx10 = 100,
    .u8WDRCurveSft = {
        6, 6, 7, 7, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13,
        13
    },
    .u16HDRWDRCurve = {
        0, 4, 8, 16, 24, 40, 56, 72, 88, 120, 152, 184, 216, 248, 280, 344, 408, 472, 536, 600, 664, 792, 920,
        1048, 1304, 1560, 1816, 2072, 2584, 3096, 3608, 4095
    },
};

static void bit_set(MS_U32 *number, MS_U8 n)
{
    number[n >> 5] |= 1 << (n & 0x1F);
}

int IQ_API20_LogPrint(IQAPI20_t *phandle, MS_U8 u8ApiId, MS_U8 u8TblScl, MS_U8 u8IsoInd)
{
    return 0;
}

MS_S32 IQ_API20_SET_DEMOSAIC(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 MVar1;
    MS_S32 MVar2;
    MI_U8 *p1;
    int iVar3;
    MS_U8 *p0;
    MS_U8 *pMVar4;
    MS_U8 MVar5;
    MS_U8 MVar6;
    MS_U8 MVar7;
    MI_U8 *p1_00;
    MS_U8 MVar8;
    MS_U8 local_50;
    MS_U8 local_4c;
    MS_U8 u8VarThX[8];
    MS_U8 u8VarThY[8];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if ((handle->IQAPI20.BYPASS.BypassCHK[6] == 1) || (handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
                hal_IQ_API20_SET_ALL(handle,6,0xff);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_DM,handle->iq.IQ_DM,0x2e0);
        if (handle->IQAPI20.BYPASS.BypassCHK[0x1e] == 1)
        {
            for (iVar3 = 0; iVar3 < 16; iVar3++)
                handle->iq_api20.IQ_DM[iVar3].data[0] = 0;
        }
        else if (handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE)
        {
            MVar1 = handle->IQAPI20.DM.u8DbgMode;
            p1_00 = handle->IQAPI20.DM.stAuto.stParaAPI[0].u8VarThX;
            p0 = handle->iq_api20.IQ_DM[0].data + 0xb;
            do
            {
                if (handle->IQAPI20.DM.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    local_50 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(p1_00 + -0xe);
                    MVar8 = ((MI_ISP_IQ_DemosaicParam_t *)(p1_00 + -0x12))->u8GradientTh;
                    local_4c = (MS_U8)*(MI_ISP_IQ_Bool_e *)(p1_00 + -6);
                    MVar7 = p1_00[-10];
                    MVar6 = p1_00[-2];
                    MVar5 = p1_00[-1];
                    CamOsMemcpy(u8VarThX,p1_00,8);
                    p1 = p1_00 + 8;
                }
                else
                {
                    local_50 = (MS_U8)handle->IQAPI20.DM.stManual.stParaAPI.bDetailIntpEn;
                    MVar8 = handle->IQAPI20.DM.stManual.stParaAPI.u8GradientTh;
                    local_4c = (MS_U8)handle->IQAPI20.DM.stManual.stParaAPI.bSmoEn;
                    MVar7 = handle->IQAPI20.DM.stManual.stParaAPI.u8BRatio;
                    MVar6 = handle->IQAPI20.DM.stManual.stParaAPI.u8SmoRange;
                    MVar5 = handle->IQAPI20.DM.stManual.stParaAPI.u8SmoStrength;
                    CamOsMemcpy(u8VarThX,handle->IQAPI20.DM.stManual.stParaAPI.u8VarThX,8);
                    p1 = handle->IQAPI20.DM.stManual.stParaAPI.u8VarThY;
                }
                p1_00 = p1_00 + 0x24;
                CamOsMemcpy(u8VarThY,p1,8);
                p0[-2] = MVar8;
                p0[-1] = MVar7;
                p0[-7] = MVar1;
                p0[0x10] = MVar6;
                p0[0x11] = MVar5;
                p0[-9] = local_50;
                p0[-8] = local_4c;
                CamOsMemcpy(p0,u8VarThX,8);
                CamOsMemcpy(p0 + 8,u8VarThY,8);
                pMVar4 = p0 + 0x2e;
                ((IQ_DM_CFG *)(p0 + -0xb))->data[0] = 1;
                p0 = pMVar4;
            } while (pMVar4 != handle->iq_api20.IQ_CCM[0].data + 0xb);
        }
        MVar2 = 0;
    }
    return MVar2;
}

inline MS_S32 IQ_API20_SET_FPN(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}

MS_S32 IQ_API20_SET_SIIR(iq_handle_t *handle, MS_U8 isoind)
{
    static const u32 s_au32Init[] = {0x2010000, 0x9060503, 0x1b15100c, 0x805f402a, 0x400, 0, 0x400, 0, 0x200400};
    MS_U8 *pMVar1;
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    MS_U8 MVar5;
    MS_S32 MVar6;
    u32 uVar7;
    MS_U8 MVar8;
    int iVar9;
    u32 uVar10;
    u32 *puVar11;
    u32 *puVar12;
    u8 *pbVar13;
    MS_U8 *p0;
    MI_ISP_IQ_NrChromaAdvAutoAttr_t *p1;
    MS_U8 *p0_00;
    int iVar14;
    MS_U8 MVar15;
    MI_BOOL bVar16;
    MS_U8 *pMVar17;
    u32 local_8c;
    u32 local_88;
    MS_U8 u8StrengthByY[8];
    MS_U8 u8StrengthByYEdge[8];
    MS_U8 u8StrengthByCEdge[8];
    MS_U8 u8StrengthByMot[16];
    MS_U8 u8MotionColorReduceLutMax[16];
    MS_U8 u8MotionColorReduceLut[16];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x1d] == 1)
        {
            iVar14 = 0;
            do
            {
                handle->iq_api20.IQ_SIIR[iVar14].data[0] = 0;
                iVar9 = iVar14 + 1;
                handle->iq_api20.IQ_XNR[iVar14].data[0x1f] = 0;
                iVar14 = iVar9;
            } while (iVar9 != 0x10);
        }
        else if (handle->IQAPI20.SIIR.bEnable == E_SS_IQ_TRUE)
        {
            p1 = &handle->IQAPI20.SIIR.stAuto;
            p0 = handle->iq_api20.IQ_SIIR[0].data + 0x34;
            p0_00 = handle->iq_api20.IQ_XNR[0].data + 0x20;
            do
            {
                if (handle->IQAPI20.SIIR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    CamOsMemcpy(u8StrengthByY,p1,8);
                    CamOsMemcpy(u8StrengthByYEdge,p1->stParaAPI[0].u8StrengthByYEdge,8);
                    CamOsMemcpy(u8StrengthByCEdge,p1->stParaAPI[0].u8StrengthByCEdge,8);
                    MVar15 = p1->stParaAPI[0].u8MaxStrength;
                    CamOsMemcpy(u8StrengthByMot,p1->stParaAPI[0].u8StrengthByMot,0x10);
                    bVar2 = p1->stParaAPI[0].u8MotionColorReduce;
                    bVar3 = p1->stParaAPI[0].u8MotionClip;
                    bVar4 = p1->stParaAPI[0].u8MotionColorRecover;
                    MVar5 = p1->stParaAPI[0].u8PreStrength;
                }
                else
                {
                    CamOsMemcpy(u8StrengthByY,&handle->IQAPI20.SIIR.stManual,8);
                    CamOsMemcpy(u8StrengthByYEdge,handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByYEdge, 8);
                    CamOsMemcpy(u8StrengthByCEdge,handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByCEdge, 8);
                    MVar15 = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MaxStrength;
                    CamOsMemcpy(u8StrengthByMot,handle->IQAPI20.SIIR.stManual.stParaAPI.u8StrengthByMot,0x10 );
                    bVar2 = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorReduce;
                    bVar3 = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionClip;
                    bVar4 = handle->IQAPI20.SIIR.stManual.stParaAPI.u8MotionColorRecover;
                    MVar5 = handle->IQAPI20.SIIR.stManual.stParaAPI.u8PreStrength;
                }
                local_88 = (u32)bVar4;
                local_8c = (u32)bVar2;
                CamOsMemcpy(p0 + -0x20,u8StrengthByY,8);
                iVar14 = 1;
                CamOsMemcpy(p0 + -0x28,u8StrengthByYEdge,8);
                uVar10 = (u32)u8StrengthByYEdge[0] * 4;
                if (0xfe < uVar10)
                    uVar10 = 0xff;
                p0[-8] = (MS_U8)uVar10;
                pMVar17 = p0 + -7;
                do
                {
                    pbVar13 = u8StrengthByYEdge + iVar14;
                    iVar14 = iVar14 + 1;
                    uVar10 = (u32)*pbVar13 * 0x20;
                    if (uVar10 < 0xa00)
                    {
                        MVar8 = (MS_U8)(((u32)((u64)uVar10 * 0xcccccccd >> 0x20) & 0x7ff) >> 3);
                    }
                    else
                        MVar8 = 0xff;
                    *pMVar17 = MVar8;
                    pMVar17 = pMVar17 + 1;
                } while (iVar14 != 8);
                CamOsMemcpy(p0 + -0x18,u8StrengthByCEdge,8);
                CamOsMemcpy(p0 + -0x10,u8StrengthByCEdge,8);
                iVar14 = 0xf;
                p0[-0x30] = MVar15;
                p0[-0x2d] = MVar15;
                pMVar17 = p0 + 0x10;
                do
                {
                    pMVar1 = u8StrengthByMot + iVar14;
                    bVar16 = iVar14 != 0;
                    iVar14 = iVar14 + -1;
                    *pMVar17 = *pMVar1;
                    pMVar17 = pMVar17 + 1;
                } while (bVar16);
                p0[-0x29] = bVar3;
                *(short *)(p0 + -0x2b) = (short)((int)((u32)bVar3 * 3) >> 1);
                pMVar17 = u8MotionColorReduceLutMax;
                puVar11 = (void *)s_au32Init;
                do
                {
                    puVar12 = puVar11 + 2;
                    uVar7 = puVar11[1];
                    *(u32 *)pMVar17 = *puVar11;
                    *(u32 *)(pMVar17 + 4) = uVar7;
                    pMVar17 = pMVar17 + 8;
                    puVar11 = puVar12;
                } while (puVar12 != (void *)((u8 *)s_au32Init + 16));
                iVar14 = 0;
                pbVar13 = u8MotionColorReduceLutMax;
                pMVar17 = u8MotionColorReduceLut;
                do
                {
                    iVar14 = iVar14 + 1;
                    iVar9 = ((int)(local_8c * (0x80 - (u32)*pbVar13)) / (int)(-0xff));
                    *pMVar17 = (s8)iVar9 + 0x80;
                    pbVar13 = pbVar13 + 1;
                    pMVar17 = pMVar17 + 1;
                } while (iVar14 != 0x10);
                CamOsMemcpy(p0_00,u8MotionColorReduceLut,0x10);
                CamOsMemcpy(u8MotionColorReduceLutMax,p0_00,0x10);
                iVar14 = 0xf;
                pMVar17 = u8MotionColorReduceLut;
                do
                {
                    uVar10 = (u32)u8MotionColorReduceLutMax[iVar14];
                    if (uVar10 == 0)
                        uVar10 = 1;
                    iVar9 = ((int)(0x4000) / (int)(uVar10));
                    iVar9 = ((int)(local_88 * (iVar9 + -0x80)) / (int)(0xff));
                    iVar9 = iVar9 + 0x80;
                    if (0xfe < iVar9)
                        iVar9 = 0xff;
                    bVar16 = iVar14 != 0;
                    iVar14 = iVar14 + -1;
                    *pMVar17 = (MS_U8)iVar9;
                    pMVar17 = pMVar17 + 1;
                } while (bVar16);
                pMVar17 = p0 + 0x56;
                CamOsMemcpy(p0,u8MotionColorReduceLut,0x10);
                p1 = (MI_ISP_IQ_NrChromaAdvAutoAttr_t *)(p1->stParaAPI + 1);
                p0_00[-4] = MVar5;
                ((IQ_SIIR_CFG *)(p0 + -0x34))->data[0] = 1;
                p0_00[-1] = 1;
                p0 = pMVar17;
                p0_00 = p0_00 + 0x32;
            } while (handle->iq_api20.IQ_PFC[0].data + 0x34 != pMVar17);
        }
        MVar6 = 0;
    }
    return MVar6;
}

MS_S32 IQ_API20_SET_XNR(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U16 MVar1;
    MS_S32 MVar2;
    MI_U16 MVar3;
    MS_U8 MVar4;
    int iVar5;
    IQ_XNR_CFG *pIVar6;
    IQ_XNR_CFG *pIVar7;
    MI_U8 *p1;
    MI_U16 MVar8;
    MS_U8 MVar9;
    MS_U16 u16MeanFilterTh[2];
    MS_U16 u16MedianFilterTh[2];
    MS_U8 u8MotionEnhance[2];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x31] == 1)
        {
            for (iVar5 = 0; iVar5 < 16; iVar5++)
                handle->iq_api20.IQ_XNR[iVar5].data[0] = 0;
        }
        else if (handle->IQAPI20.XNR.bEnable == E_SS_IQ_TRUE)
        {
            pIVar6 = handle->iq_api20.IQ_XNR;
            p1 = handle->IQAPI20.XNR.stAuto.stParaAPI[0].u8MotionEnhance;
            if (handle->IQAPI20.XNR.bDbgEn == E_SS_IQ_FALSE)
            {
                MVar9 = 2;
            }
            else
                MVar9 = 3;
            do
            {
                if (handle->IQAPI20.XNR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar1 = ((MI_ISP_IQ_NrChromaPreParam_t *)(p1 + -2))->u16Strength;
                    CamOsMemcpy(u8MotionEnhance,p1,2);
                    MVar8 = *(MI_U16 *)(p1 + 2);
                    CamOsMemcpy(u16MeanFilterTh,p1 + 4,4);
                    CamOsMemcpy(u16MedianFilterTh,p1 + 8,4);
                    MVar3 = *(MI_U16 *)(p1 + 0xc);
                    MVar4 = p1[0xe];
                }
                else
                {
                    MVar1 = handle->IQAPI20.XNR.stManual.stParaAPI.u16Strength;
                    CamOsMemcpy(u8MotionEnhance,handle->IQAPI20.XNR.stManual.stParaAPI.u8MotionEnhance,2);
                    MVar8 = handle->IQAPI20.XNR.stManual.stParaAPI.u16MaskGenTh;
                    CamOsMemcpy(u16MeanFilterTh,handle->IQAPI20.XNR.stManual.stParaAPI.u16MeanFilterTh,4);
                    CamOsMemcpy(u16MedianFilterTh,handle->IQAPI20.XNR.stManual.stParaAPI.u16MedianFilterTh,4 );
                    MVar3 = handle->IQAPI20.XNR.stManual.stParaAPI.u16BlendTh;
                    MVar4 = handle->IQAPI20.XNR.stManual.stParaAPI.u8BlendGap;
                }
                pIVar6->data[0x18] = MVar4;
                pIVar6->data[0x15] = MVar9;
                p1 = p1 + 0x12;
                pIVar6->data[0x19] = u8MotionEnhance[0];
                *(MI_U16 *)(pIVar6->data + 0x1d) = 0x100 - MVar1;
                *(MI_U16 *)(pIVar6->data + 1) = MVar8;
                pIVar6->data[0x1a] = u8MotionEnhance[1];
                pIVar6->data[0x1b] = u8MotionEnhance[1];
                *(MI_U16 *)(pIVar6->data + 3) = MVar8;
                *(MI_U16 *)(pIVar6->data + 5) = MVar8;
                *(MS_U16 *)(pIVar6->data + 9) = u16MeanFilterTh[0];
                *(MI_U16 *)(pIVar6->data + 7) = MVar8;
                *(MI_U16 *)(pIVar6->data + 0x16) = MVar3;
                *(MS_U16 *)(pIVar6->data + 0xb) = u16MeanFilterTh[1];
                *(MS_U16 *)(pIVar6->data + 0xd) = u16MeanFilterTh[1];
                *(MS_U16 *)(pIVar6->data + 0xf) = u16MedianFilterTh[0];
                *(MS_U16 *)(pIVar6->data + 0x11) = u16MedianFilterTh[1];
                *(MS_U16 *)(pIVar6->data + 0x13) = u16MedianFilterTh[1];
                pIVar7 = pIVar6 + 1;
                pIVar6->data[0] = 1;
                pIVar6 = pIVar7;
            } while (handle->iq_api20.IQ_YEE != (IQ_YEE_CFG *)pIVar7);
        }
        MVar2 = 0;
    }
    return MVar2;
}

MS_S32 IQ_API20_SET_MXNR(iq_handle_t *handle, MS_U8 isoind)
{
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

#define SGN8(x) ((x) < 0 ? 0x80 - (x) : (x)) /* sign and magnitude */

MS_S32 IQ_API20_SET_YCUVM10(iq_handle_t *handle, MS_U8 isoind)
{
    /* cosine of 0 to 90 degrees, 32 is 1.0 */
    const MS_S16 gCOSTbl[91] = {
        32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 31, 31,
        31, 31, 31, 31, 31, 30, 30, 30, 30, 30, 29, 29, 29,
        29, 29, 28, 28, 28, 27, 27, 27, 27, 26, 26, 26, 25,
        25, 25, 24, 24, 23, 23, 23, 22, 22, 21, 21, 21, 20,
        20, 19, 19, 18, 18, 17, 17, 16, 16, 16, 15, 15, 14,
        14, 13, 13, 12, 11, 11, 10, 10, 9, 9, 8, 8, 7,
        7, 6, 6, 5, 4, 4, 3, 3, 2, 2, 1, 1, 0};
    MI_ISP_IQ_Bool_e bHueEn;
    MI_ISP_IQ_OpType_e eSatOp;
    MI_U32 u32Lev = 50;
    MS_S16 s2Sat;
    int nDeg;
    MS_S16 s2Deg;
    MS_S16 s2Cos;
    MS_S16 s2Sin;
    MS_S16 s2Uu;
    MS_S16 s2Uv;
    MS_S16 s2Vu;
    int i;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[3] == 1)
    {
        for (i = 0; i < 16; i++)
        {
            handle->iq_api20.IQ_YCUVM10[i].data[4] = 0x20;
            handle->iq_api20.IQ_YCUVM10[i].data[5] = 0;
            handle->iq_api20.IQ_YCUVM10[i].data[6] = 0;
            handle->iq_api20.IQ_YCUVM10[i].data[7] = 0x20;
        }
        return 0;
    }
    bHueEn = handle->IQAPI20.HUE.bEnable;
    if (handle->IQAPI20.SAT.bEnable != E_SS_IQ_TRUE && bHueEn != E_SS_IQ_TRUE)
        return 0;
    eSatOp = handle->IQAPI20.SAT.enOpType;
    for (i = 0; i < 16; i++)
    {
        if (eSatOp == E_SS_IQ_OP_TYP_AUTO)
            s2Sat = handle->IQAPI20.SAT.stAuto.stParaAPI[i].u8SatAllStr;
        else
            s2Sat = handle->IQAPI20.SAT.stManual.stParaAPI.u8SatAllStr;
        if (bHueEn == E_SS_IQ_TRUE)
        {
            if (handle->IQAPI20.HUE.enOpType == E_SS_IQ_OP_TYP_AUTO)
                u32Lev = handle->IQAPI20.HUE.stAuto.stParaAPI[i].u32Lev;
            else
                u32Lev = handle->IQAPI20.HUE.stManual.stParaAPI.u32Lev;
        }
        nDeg = ((MS_S16)u32Lev - 50) * 2;
        s2Deg = nDeg < -100 ? -100 : nDeg > 100 ? 100 : nDeg;
        if (s2Deg >= 0 && s2Deg <= 90)
        {
            s2Cos = gCOSTbl[s2Deg];
            s2Sin = gCOSTbl[90 - s2Deg];
        }
        else if (s2Deg > 90)
        {
            s2Cos = -gCOSTbl[180 - s2Deg];
            s2Sin = gCOSTbl[s2Deg - 90];
        }
        else if (s2Deg >= -90)
        {
            s2Cos = gCOSTbl[-s2Deg];
            s2Sin = -gCOSTbl[90 + s2Deg];
        }
        else
        {
            s2Cos = -gCOSTbl[180 + s2Deg];
            s2Sin = -gCOSTbl[-90 - s2Deg];
        }
        s2Uu = s2Sat * s2Cos / 32;
        s2Uv = -(s2Sat * s2Sin) / 32;
        s2Vu = s2Sat * s2Sin / 32;
        handle->iq_api20.IQ_YCUVM10[i].data[4] = SGN8(s2Uu);
        handle->iq_api20.IQ_YCUVM10[i].data[5] = SGN8(s2Uv);
        handle->iq_api20.IQ_YCUVM10[i].data[6] = SGN8(s2Vu);
        handle->iq_api20.IQ_YCUVM10[i].data[7] = SGN8(s2Uu);
        handle->iq_api20.IQ_YCUVM10[i].data[0] = 1;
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
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u32 uVar5;
    MS_S32 MVar6;
    MI_U16 *pMVar7;
    MI_U8 *p1;
    MI_U16 *pMVar8;
    MI_U16 *pMVar9;
    int iVar10;
    MI_U16 *pMVar11;
    MS_U8 *p0;
    MS_U8 *pMVar13;
    MI_U8 *p1_00;
    int b;
    int b_00;
    int b_01;
    MI_BOOL bVar14;
    MI_ISP_IQ_Bool_e local_80;
    MS_U16 u16ValByYR[8];
    MS_U16 u16ValByYG[8];
    MS_U16 u16ValByYB[8];
    MS_U8 u8ValByYRSft[7];
    MS_U8 u8ValByYGSft[7];
    MS_U8 u8ValByYBSft[7];
    MI_U16 *pMVar12;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x40] == 1)
        {
            for (iVar10 = 0; iVar10 < 16; iVar10++)
                handle->iq_api20.IQ_DOBC[iVar10].data[0] = 0;
        }
        else if (handle->IQAPI20.DOBC.bEnable == E_SS_IQ_TRUE)
        {
            p1_00 = handle->IQAPI20.DOBC.stAuto.stParaAPI[0].u8ValByYRSft;
            p0 = handle->iq_api20.IQ_DOBC[0].data + 0x13;
            do
            {
                if (handle->IQAPI20.DOBC.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    local_80 = *(MI_ISP_IQ_Bool_e *)(p1_00 + -0x34);
                    uVar1 = ((MI_ISP_IQ_DobcParam_t *)(p1_00 + -0x3c))->u16ValR;
                    uVar2 = *(u16 *)(p1_00 + -0x3a);
                    uVar3 = *(u16 *)(p1_00 + -0x38);
                    uVar4 = *(u16 *)(p1_00 + -0x36);
                    iVar10 = 0;
                    pMVar7 = u16ValByYG;
                    pMVar8 = u16ValByYB;
                    pMVar9 = (MI_U16 *)(p1_00 + -0x30);
                    pMVar11 = u16ValByYR;
                    do
                    {
                        iVar10 = iVar10 + 1;
                        *pMVar11 = *pMVar9;
                        *pMVar7 = pMVar9[8];
                        *pMVar8 = pMVar9[0x10];
                        pMVar7 = pMVar7 + 1;
                        pMVar8 = pMVar8 + 1;
                        pMVar9 = pMVar9 + 1;
                        pMVar11 = pMVar11 + 1;
                    } while (iVar10 != 8);
                    CamOsMemcpy(u8ValByYRSft,p1_00,7);
                    CamOsMemcpy(u8ValByYGSft,p1_00 + 7,7);
                    p1 = p1_00 + 0xe;
                }
                else
                {
                    local_80 = handle->IQAPI20.DOBC.stManual.stParaAPI.bValByYEn;
                    uVar1 = handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValR;
                    uVar2 = handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValGr;
                    uVar3 = handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValGb;
                    uVar4 = handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValB;
                    pMVar7 = u16ValByYR;
                    pMVar8 = u16ValByYG;
                    pMVar9 = u16ValByYB;
                    pMVar11 = handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValByYR;
                    do
                    {
                        pMVar12 = pMVar11 + 1;
                        *pMVar7 = *pMVar11;
                        *pMVar8 = pMVar11[8];
                        *pMVar9 = pMVar11[0x10];
                        pMVar7 = pMVar7 + 1;
                        pMVar8 = pMVar8 + 1;
                        pMVar9 = pMVar9 + 1;
                        pMVar11 = pMVar12;
                    } while (handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValByYG != pMVar12);
                    CamOsMemcpy(u8ValByYRSft,handle->IQAPI20.DOBC.stManual.stParaAPI.u8ValByYRSft,7);
                    CamOsMemcpy(u8ValByYGSft,handle->IQAPI20.DOBC.stManual.stParaAPI.u8ValByYGSft,7);
                    p1 = handle->IQAPI20.DOBC.stManual.stParaAPI.u8ValByYBSft;
                }
                p1_00 = p1_00 + 0x54;
                CamOsMemcpy(u8ValByYBSft,p1,7);
                *(u16 *)(p0 + -0xe) = uVar2;
                bVar14 = local_80 == E_SS_IQ_TRUE;
                *(u16 *)(p0 + -0x10) = uVar1;
                *(u16 *)(p0 + -0xc) = uVar3;
                if (bVar14)
                    uVar2 = u16ValByYG[7];
                if (bVar14)
                    uVar1 = u16ValByYR[7];
                *(u16 *)(p0 + -10) = uVar4;
                uVar5 = (u32)uVar3;
                if (bVar14)
                {
                    uVar4 = u16ValByYB[7];
                    uVar5 = (u32)uVar2;
                }
                iVar10 = 0xffff - (u32)uVar1;
                if (iVar10 == 0)
                    iVar10 = 1;
                b = 0xffff - (u32)uVar2;
                if (b == 0)
                    b = 1;
                b_01 = 0xffff - uVar5;
                if (b_01 == 0)
                    b_01 = 1;
                b_00 = 0xffff - (u32)uVar4;
                if (b_00 == 0)
                    b_00 = 1;
                iVar10 = ((int)(iVar10 + 0x3fffbff) / (int)(iVar10));
                *(short *)(p0 + -8) = (short)iVar10;
                iVar10 = ((int)(b + 0x3fffbff) / (int)(b));
                *(short *)(p0 + -6) = (short)iVar10;
                iVar10 = ((int)(b_01 + 0x3fffbff) / (int)(b_01));
                *(short *)(p0 + -4) = (short)iVar10;
                iVar10 = ((int)(b_00 + 0x3fffbff) / (int)(b_00));
                *(short *)(p0 + -2) = (short)iVar10;
                CamOsMemcpy(p0,u16ValByYR,0x10);
                CamOsMemcpy(p0 + 0x10,u16ValByYG,0x10);
                CamOsMemcpy(p0 + 0x20,u16ValByYB,0x10);
                CamOsMemcpy(p0 + 0x30,u8ValByYRSft,7);
                CamOsMemcpy(p0 + 0x37,u8ValByYGSft,7);
                CamOsMemcpy(p0 + 0x3e,u8ValByYBSft,7);
                pMVar13 = p0 + 0x5a;
                p0[-0x12] = (MS_U8)local_80;
                ((IQ_DOBC_CFG *)(p0 + -0x13))->data[0] = 1;
                p0 = pMVar13;
            } while (pMVar13 != handle->iq_api20.IQ_OBC_P1[0].data + 0x13);
        }
        MVar6 = 0;
    }
    return MVar6;
}

MS_S32 IQ_API20_SET_OBC_P1(iq_handle_t *handle, MS_U8 isoind)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    MS_S32 MVar5;
    int iVar6;
    IQ_OBC_P1_CFG *pIVar7;
    IQ_OBC_P1_CFG *pIVar8;
    MI_ISP_IQ_ObcAutoAttr_t *pMVar9;
    int b;
    int b_00;
    int b_01;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar5 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[5] == 1)
        {
            for (iVar6 = 0; iVar6 < 16; iVar6++)
                handle->iq_api20.IQ_OBC_P1[iVar6].data[0] = 0;
        }
        else if (handle->IQAPI20.OBC_P1.bEnable == E_SS_IQ_TRUE)
        {
            pMVar9 = &handle->IQAPI20.OBC_P1.stAuto;
            pIVar7 = handle->iq_api20.IQ_OBC_P1;
            do
            {
                if (handle->IQAPI20.OBC_P1.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    uVar3 = pMVar9->stParaAPI[0].u16ValR;
                    uVar4 = pMVar9->stParaAPI[0].u16ValGr;
                    uVar1 = pMVar9->stParaAPI[0].u16ValGb;
                    uVar2 = pMVar9->stParaAPI[0].u16ValB;
                }
                else
                {
                    uVar3 = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValR;
                    uVar4 = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValGr;
                    uVar1 = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValGb;
                    uVar2 = handle->IQAPI20.OBC_P1.stManual.stParaAPI.u16ValB;
                }
                iVar6 = 0xffff - (u32)uVar3;
                *(u16 *)(pIVar7->data + 6) = uVar1;
                *(u16 *)(pIVar7->data + 2) = uVar3;
                pMVar9 = (MI_ISP_IQ_ObcAutoAttr_t *)(pMVar9->stParaAPI + 1);
                if (iVar6 == 0)
                    iVar6 = 1;
                b_01 = 0xffff - (u32)uVar4;
                *(u16 *)(pIVar7->data + 4) = uVar4;
                if (b_01 == 0)
                    b_01 = 1;
                b_00 = 0xffff - (u32)uVar1;
                *(u16 *)(pIVar7->data + 8) = uVar2;
                if (b_00 == 0)
                    b_00 = 1;
                b = 0xffff - (u32)uVar2;
                if (b == 0)
                    b = 1;
                iVar6 = ((int)(iVar6 + 0x3fffbff) / (int)(iVar6));
                *(short *)(pIVar7->data + 10) = (short)iVar6;
                iVar6 = ((int)(b_01 + 0x3fffbff) / (int)(b_01));
                *(short *)(pIVar7->data + 0xc) = (short)iVar6;
                iVar6 = ((int)(b_00 + 0x3fffbff) / (int)(b_00));
                *(short *)(pIVar7->data + 0xe) = (short)iVar6;
                iVar6 = ((int)(b + 0x3fffbff) / (int)(b));
                *(short *)(pIVar7->data + 0x10) = (short)iVar6;
                pIVar8 = pIVar7 + 1;
                pIVar7->data[0] = 1;
                pIVar7 = pIVar8;
            } while (handle->iq_api20.IQ_LSC != (IQ_LSC_CFG *)pIVar8);
        }
        MVar5 = 0;
    }
    return MVar5;
}

MS_S32 IQ_API20_SET_OBC_P2(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}


MS_S32 IQ_API20_SET_GE(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 MVar1;
    MS_S32 MVar2;
    int iVar3;
    MS_U8 *p0;
    MS_U8 *pMVar4;
    MI_U8 *p1;
    MI_U16 MVar5;
    MI_U8 MVar6;
    MS_U8 u8StrengthByY[15];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[7] == 1)
        {
            for (iVar3 = 0; iVar3 < 16; iVar3++)
                handle->iq_api20.IQ_ANTICT[iVar3].data[0] = 0;
        }
        else if (handle->IQAPI20.CR.bEnable == E_SS_IQ_TRUE)
        {
            p1 = handle->IQAPI20.CR.stAuto.stParaAPI[0].u8StrengthByY;
            p0 = handle->iq_api20.IQ_ANTICT[0].data + 9;
            do
            {
                if (handle->IQAPI20.CR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar1 = ((MI_ISP_IQ_CrosstalkParam_t *)(p1 + -1))->u8Strength;
                    CamOsMemcpy(u8StrengthByY,p1,0xf);
                    MVar6 = p1[0xf];
                    MVar5 = *(MI_U16 *)(p1 + 0x11);
                }
                else
                {
                    MVar1 = handle->IQAPI20.CR.stManual.stParaAPI.u8Strength;
                    CamOsMemcpy(u8StrengthByY,handle->IQAPI20.CR.stManual.stParaAPI.u8StrengthByY,0xf);
                    MVar6 = handle->IQAPI20.CR.stManual.stParaAPI.u8Threshold;
                    MVar5 = handle->IQAPI20.CR.stManual.stParaAPI.u16Offset;
                }
                p0[-4] = 31 - MVar1;
                pMVar4 = p0 + 0x1a;
                CamOsMemcpy(p0,u8StrengthByY,0xf);
                p0[-5] = MVar6;
                p1 = p1 + 0x14;
                *(MI_U16 *)(p0 + -3) = MVar5;
                ((IQ_ANTICT_CFG *)(p0 + -9))->data[0] = 1;
                p0 = pMVar4;
            } while (pMVar4 != handle->iq_api20.IQ_RGBIR[0].data + 9);
        }
        MVar2 = 0;
    }
    return MVar2;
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
    u16 *puVar1;
    MS_U8 *pMVar2;
    int iVar3;
    MS_U16 *pMVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u16 *puVar9;
    u32 uVar10;
    int iVar11;
    u32 uVar12;

    uVar10 = Lev_cst + 0xe;
    if (uVar10 < 0xe)
    {
        uVar10 = 0xe;
    }
    else if (0x71 < uVar10)
        uVar10 = 0x72;
    uVar8 = Lev_bri + 0xe;
    if (uVar8 < 0xe)
    {
        uVar8 = 0xe;
    }
    else if (0x71 < uVar8)
        uVar8 = 0x72;
    uVar12 = Lev_lig + 0xe;
    if (uVar12 < 0xe)
    {
        uVar12 = 0xe;
    }
    else if (0x71 < uVar12)
        uVar12 = 0x72;
    if (Lev_cst < 0x32)
    {
        pMVar4 = handle->GAMA_BUFF.CstMAXI3 + 0xff;
        uVar5 = 0;
        do
        {
            pMVar4 = pMVar4 + 1;
            iVar11 = (uVar5 & 0x3fff) << 2;
            if (uVar5 == 0xff)
                iVar11 = 0x3ff;
            uVar6 = (u32)*pMVar4 * (0x40 - uVar10) + uVar10 * iVar11;
            u16GamaLut[uVar5] = (MS_U16)(uVar6 * 0x400 >> 0x10);
            if ((uVar5 != 0) && ((uVar6 & 0x3fffff) >> 6 <= (u32)u16GamaLut[uVar5 - 1]))
            {
                uVar6 = u16GamaLut[uVar5 - 1] + 1;
                if (0x3fe < uVar6)
                    uVar6 = 0x3ff;
                u16GamaLut[uVar5] = (MS_U16)uVar6;
            }
            uVar5 = uVar5 + 1;
        } while (uVar5 != 0x100);
    }
    else
    {
        pMVar2 = handle->ne0.cal_motion_th[0xf] + 10;
        uVar5 = 0;
        do
        {
            pMVar2 = pMVar2 + 2;
            iVar11 = (uVar5 & 0x3fff) << 2;
            if (uVar5 == 0xff)
                iVar11 = 0x3ff;
            uVar6 = (u32)*(u16 *)pMVar2 * (uVar10 - 0x40) + iVar11 * (0x80 - uVar10);
            uVar7 = (uVar6 & 0x3fffff) >> 6;
            u16GamaLut[uVar5] = (MS_U16)(uVar6 * 0x400 >> 0x10);
            if ((uVar5 != 0) && (uVar7 == u16GamaLut[uVar5 - 1]))
            {
                uVar7 = uVar7 + 1;
                if (0x3fe < uVar7)
                    uVar7 = 0x3ff;
                u16GamaLut[uVar5] = (MS_U16)uVar7;
            }
            uVar5 = uVar5 + 1;
        } while (uVar5 != 0x100);
    }
    if ((int)uVar8 < 0x41)
    {
        uVar10 = -((int)((0x40 - uVar8) * 500) / 0x32);
    }
    else
        uVar10 = ((uVar8 - 0x40) * 0x5dc) / 0x32;
    puVar9 = u16GamaLut + -1;
    do
    {
        puVar9 = puVar9 + 1;
        iVar11 = uVar12 * 6 + -0x180 + ((uVar10 + 1000) * (u32)*puVar9 + 500) / 1000;
        if (0x3fe < iVar11)
            iVar11 = 0x3ff;
        *puVar9 = (u16)iVar11 & ~(u16)(iVar11 >> 0x1f);
    } while (u16GamaLut + 0xff != puVar9);
    iVar11 = 0;
    puVar9 = LutO + -1;
    do
    {
        iVar3 = ((int)((u32)u16GamaLut[iVar11] * 0xff + 0x1ff) / (int)(0x3ff));
        uVar10 = (u32)LutI[iVar3];
        if (0x3fe < uVar10)
            uVar10 = 0x3ff;
        puVar1 = puVar9 + 1;
        *puVar1 = (u16)uVar10;
        if ((iVar11 != 0) && (uVar10 <= *puVar9))
        {
            uVar10 = *puVar9 + 1;
            if (0x3fe < uVar10)
                uVar10 = 0x3ff;
            *puVar1 = (u16)uVar10;
        }
        iVar11 = iVar11 + 1;
        puVar9 = puVar1;
    } while (iVar11 != 0x100);
    return 0;
}

MS_S32 IQ_API20_SET_YUVGAMA(iq_handle_t *handle, MS_U8 isoind)
{
    IQ_EN IVar1;
    MS_U16 *LutO;
    MS_U16 *u16GamaLut;
    MS_U8 *pMVar2;
    MI_ISP_IQ_BrightnessAutoAttr_t *pMVar3;
    MI_ISP_IQ_LightnessAutoAttr_t *pMVar4;
    void *p1;
    MI_ISP_IQ_ContrastAutoAttr_t *pMVar5;
    MI_S16 *pMVar6;
    MS_U32 *pMVar8;
    API20_IQ_CFG *pAVar9;
    MS_U32 *pMVar10;
    int iVar11;
    MI_ISP_IQ_Bool_e MVar12;
    MI_S16 *pMVar13;
    MI_ISP_IQ_Bool_e MVar14;
    MS_U32 *pMVar15;
    MS_U8 *pMVar16;
    MS_U8 *pMVar17;
    MS_U32 MVar18;
    MI_ISP_IQ_Bool_e MVar19;
    int local_38;
    MS_U32 local_30;
    MS_U32 local_2c;
    MI_S16 *pMVar7;

    LutO = CamOsMemCalloc(1,0x200);
    u16GamaLut = CamOsMemCalloc(1,0x200);
    if (handle->iq_op == IQ_OP_STOP)
    {
        if (LutO != NULL)
            CamOsMemRelease(LutO);
        if (u16GamaLut != NULL)
            CamOsMemRelease(u16GamaLut);
        return -1;
    }
    if (handle->IQAPI20.BYPASS.BypassCHK[0x17] == 1)
    {
        for (iVar11 = 0; iVar11 < 16; iVar11++)
            handle->iq_api20.IQ_YUVGAMA[iVar11].data[0] = 0;
        goto LAB_60041b2e;
    }
    pMVar17 = handle->iq_api20.IQ_YUVGAMA[0].data + 3;
    if (handle->IQAPI20.YUVGMA.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.YUVGMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            pMVar13 = handle->IQAPI20.YUVGMA.stAuto.stParaAPI[0].s16LutV;
            iVar11 = 0;
            do
            {
                CamOsMemcpy(pMVar17,(MI_ISP_IQ_YuvGammaParam_t *)(pMVar13 + -0x180),0x200);
                pMVar2 = pMVar17 + 0x1fe;
                pMVar6 = pMVar13 + -0x80;
                do
                {
                    pMVar7 = pMVar6 + 1;
                    *(MI_S16 *)(pMVar2 + 2) = *pMVar6 + 0x200;
                    *(MI_S16 *)(pMVar2 + 0x102) = pMVar6[0x80] + 0x200;
                    pMVar2 = pMVar2 + 2;
                    pMVar6 = pMVar7;
                } while (pMVar7 != pMVar13);
                iVar11 = iVar11 + 0x40c;
                pMVar17 = pMVar17 + 0x40c;
                pMVar13 = pMVar13 + 0x200;
            } while (iVar11 != 0x40c0);
        }
        else
        {
            iVar11 = 0;
            do
            {
                CamOsMemcpy(pMVar17,&handle->IQAPI20.YUVGMA.stManual,0x200);
                pMVar2 = pMVar17 + 0x1fe;
                pMVar13 = handle->IQAPI20.YUVGMA.stManual.stParaAPI.s16LutU;
                do
                {
                    pMVar6 = pMVar13 + 1;
                    *(MI_S16 *)(pMVar2 + 2) = *pMVar13 + 0x200;
                    *(MI_S16 *)(pMVar2 + 0x102) = pMVar13[0x80] + 0x200;
                    pMVar2 = pMVar2 + 2;
                    pMVar13 = pMVar6;
                } while (pMVar6 != handle->IQAPI20.YUVGMA.stManual.stParaAPI.s16LutV);
                iVar11 = iVar11 + 0x40c;
                pMVar17 = pMVar17 + 0x40c;
            } while (iVar11 != 0x40c0);
        }
        for (iVar11 = 0; iVar11 < 16; iVar11++)
            handle->iq_api20.IQ_YUVGAMA[iVar11].data[0] = 1;
    }
    else
    {
        do
        {
            CamOsMemcpy(pMVar17,pMVar17 + -0x23fb7,0x200);
            CamOsMemcpy(pMVar17 + 0x200,pMVar17 + -0x23db7,0x100);
            pMVar2 = pMVar17 + 0x300;
            p1 = pMVar17 + -0x23cb7;
            pMVar17 = pMVar17 + 0x40c;
            CamOsMemcpy(pMVar2,p1,0x100);
        } while (pMVar17 != handle->iq_api20.IQ_YCUVM10[0].data + 3);
    }
    MVar12 = handle->IQAPI20.BRI.bEnable;
    MVar19 = handle->IQAPI20.LIG.bEnable;
    if (MVar12 == E_SS_IQ_FALSE)
    {
        if ((MVar19 != E_SS_IQ_FALSE) || (handle->IQAPI20.CST.bEnable != E_SS_IQ_FALSE))
        {
        LAB_60041e0c:
            pAVar9 = &handle->iq_api20;
            do
            {
                pMVar10 = pAVar9->IQ_LEV_BRI;
                pAVar9->IQ_LEV_BRI[0] = 0x32;
                pAVar9 = (API20_IQ_CFG *)(pMVar10 + 1);
            } while ((API20_IQ_CFG *)(pMVar10 + 1) != (API20_IQ_CFG *)handle->iq_api20.IQ_LEV_LIG);
            goto LAB_60041cda;
        }
        if (handle->IQAPI20.YUVGMA.bEnable == E_SS_IQ_FALSE)
        {
            IVar1 = handle->bYUVGammaEnInit;
            for (iVar11 = 0; iVar11 < 16; iVar11++)
                handle->iq_api20.IQ_YUVGAMA[iVar11].data[0] = (s8)IVar1;
        }
    }
    else
    {
        if (MVar12 != E_SS_IQ_TRUE)
            goto LAB_60041e0c;
        pMVar10 = handle->iq_api20.IQ_LEV_LIG;
        if (handle->IQAPI20.BRI.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            pMVar3 = &handle->IQAPI20.BRI.stAuto;
            pAVar9 = &handle->iq_api20;
            do
            {
                pMVar15 = pAVar9->IQ_LEV_BRI;
                pAVar9->IQ_LEV_BRI[0] = pMVar3->stParaAPI[0].u32Lev;
                pMVar3 = (MI_ISP_IQ_BrightnessAutoAttr_t *)(pMVar3->stParaAPI + 1);
                pAVar9 = (API20_IQ_CFG *)(pMVar15 + 1);
            } while ((API20_IQ_CFG *)(pMVar15 + 1) != (API20_IQ_CFG *)pMVar10);
        }
        else
        {
            MVar18 = handle->IQAPI20.BRI.stManual.stParaAPI.u32Lev;
            pAVar9 = &handle->iq_api20;
            do
            {
                pMVar15 = pAVar9->IQ_LEV_BRI;
                pAVar9->IQ_LEV_BRI[0] = MVar18;
                pAVar9 = (API20_IQ_CFG *)(pMVar15 + 1);
            } while ((API20_IQ_CFG *)(pMVar15 + 1) != (API20_IQ_CFG *)pMVar10);
        }
    LAB_60041cda:
        pMVar10 = handle->iq_api20.IQ_LEV_LIG;
        pMVar15 = handle->iq_api20.IQ_LEV_CST;
        if (MVar19 == E_SS_IQ_TRUE)
        {
            if (handle->IQAPI20.LIG.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                pMVar4 = &handle->IQAPI20.LIG.stAuto;
                do
                {
                    pMVar8 = pMVar10 + 1;
                    *pMVar10 = pMVar4->stParaAPI[0].u32Lev;
                    pMVar4 = (MI_ISP_IQ_LightnessAutoAttr_t *)(pMVar4->stParaAPI + 1);
                    pMVar10 = pMVar8;
                } while (pMVar15 != pMVar8);
            }
            else
            {
                MVar18 = handle->IQAPI20.LIG.stManual.stParaAPI.u32Lev;
                do
                {
                    pMVar8 = pMVar10 + 1;
                    *pMVar10 = MVar18;
                    pMVar10 = pMVar8;
                } while (pMVar8 != pMVar15);
            }
        }
        else
        {
            do
            {
                pMVar8 = pMVar10 + 1;
                *pMVar10 = 0x32;
                pMVar10 = pMVar8;
            } while (pMVar8 != pMVar15);
        }
        pMVar17 = handle->iq_api20.IQ_CCM_CCMSat;
        if (handle->IQAPI20.CST.bEnable == E_SS_IQ_TRUE)
        {
            if (handle->IQAPI20.CST.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                pMVar5 = &handle->IQAPI20.CST.stAuto;
                do
                {
                    pMVar10 = pMVar15 + 1;
                    *pMVar15 = pMVar5->stParaAPI[0].u32Lev;
                    pMVar5 = (MI_ISP_IQ_ContrastAutoAttr_t *)(pMVar5->stParaAPI + 1);
                    pMVar15 = pMVar10;
                } while (pMVar10 != (MS_U32 *)pMVar17);
            }
            else
            {
                MVar18 = handle->IQAPI20.CST.stManual.stParaAPI.u32Lev;
                do
                {
                    pMVar10 = pMVar15 + 1;
                    *pMVar15 = MVar18;
                    pMVar15 = pMVar10;
                } while (pMVar10 != (MS_U32 *)pMVar17);
            }
        }
        else
        {
            do
            {
                pMVar10 = pMVar15 + 1;
                *pMVar15 = 0x32;
                pMVar15 = pMVar10;
            } while ((MS_U32 *)pMVar17 != pMVar10);
        }
        for (iVar11 = 0; iVar11 < 16; iVar11++)
            handle->iq_api20.IQ_YUVGAMA[iVar11].data[0] = 1;
    }
    pMVar17 = handle->iq_api20.IQ_YUVGAMA[0].data + 0x201;
    pAVar9 = &handle->iq_api20;
    MVar18 = 0x32;
    local_38 = 0;
    local_30 = 0x32;
    local_2c = 0x32;
    do
    {
        MVar12 = handle->IQAPI20.BRI.bEnable;
        if ((MVar12 == E_SS_IQ_TRUE) && (handle->IQAPI20.BYPASS.BypassCHK[0xb] == 0))
            local_2c = pAVar9->IQ_LEV_BRI[0];
        MVar19 = handle->IQAPI20.LIG.bEnable;
        if ((MVar19 == E_SS_IQ_TRUE) && (handle->IQAPI20.BYPASS.BypassCHK[0xc] == 0))
            MVar18 = pAVar9->IQ_LEV_LIG[0];
        MVar14 = handle->IQAPI20.CST.bEnable;
        if ((MVar14 == E_SS_IQ_TRUE) && (handle->IQAPI20.BYPASS.BypassCHK[0xd] == 0))
            local_30 = pAVar9->IQ_LEV_CST[0];
        if (((MVar12 == E_SS_IQ_TRUE) || (MVar19 == E_SS_IQ_TRUE)) || (MVar14 == E_SS_IQ_TRUE))
        {
            LutGen_GAMA_EFFECT(handle,LutO,(MS_U16 *)(pMVar17 + -0x1fe),u16GamaLut,local_2c,MVar18, local_30);
            CamOsMemcpy(pMVar17 + -0x1fe,LutO,0x200);
        }
        else
        {
            pMVar16 = pMVar17 + -0x200;
            pMVar2 = pMVar16;
            do
            {
                pMVar2 = pMVar2 + 2;
                pMVar16 = pMVar16 + 2;
                *(u16 *)pMVar16 = *(u16 *)pMVar2;
            } while (pMVar17 != pMVar2);
        }
        pMVar17 = pMVar17 + 0x40c;
        pAVar9 = (API20_IQ_CFG *)(pAVar9->IQ_LEV_BRI + 1);
        local_38 = local_38 + 0x40c;
    } while (local_38 != 0x40c0);
LAB_60041b2e:
    if (LutO != NULL)
        CamOsMemRelease(LutO);
    if (u16GamaLut != NULL)
        CamOsMemRelease(u16GamaLut);
    return 0;
}

MS_S32 IQ_API20_SET_NLM(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}


MS_S32 LutGen_WDR_BG_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    static const u16 s_au16Init[] = {0xfff, 0xfb0, 0xecb, 0xd69, 0xc95, 0x54f, 0x3e1, 0x1d7, 0xbf, 0x42, 0x13, 0, 0, 0xfff, 0xf57, 0xe8f, 0xd87, 0x82d, 0x59b, 0x388, 0x20c, 0x89, 0x3d, 9, 0, 0, 0xfff, 0xfa0, 0xf32, 0xe74, 0xaf0, 0x76c, 0x5dc, 0x47e, 0x34d, 0x1e0, 0xe6, 8, 1, 0xfff, 0xfb9, 0xf1e, 0xe10, 0xb54, 0x884, 0x5dc, 0x3c0, 0x23a, 0x140, 0x8c, 0xa, 1, 0xfff, 0xf81, 0xee9, 0xd29, 0x87f, 0x637, 0x445, 0x2c2, 0x1ac, 0xf4, 0x41, 0xd, 1, 0xfff};
    MS_U16 *pMVar1;
    MS_U16 *pMVar2;
    MS_U16 *pMVar3;
    MS_U16 *pMVar4;
    u32 *puVar5;
    u32 *puVar6;
    MS_U16 bg_wv[13];
    MS_U8 bg_ws[12];

    if (FltCoef == 0)
    {
        memcpy(bg_ws,"\x06\x06\x06\x05\b\x06\a\a\a\a\t\v",0xc);
        pMVar1 = bg_wv;
        pMVar4 = (MS_U16 *)(void *)s_au16Init;
        do
        {
            pMVar3 = pMVar4 + 2;
            pMVar2 = pMVar1 + 2;
            *(u32 *)pMVar1 = *(u32 *)pMVar4;
            pMVar1 = pMVar2;
            pMVar4 = pMVar3;
        } while (pMVar3 != (MS_U16 *)(void *)((u8 *)s_au16Init + 24));
    }
    else if (FltCoef == 1)
    {
        memcpy(bg_ws,"\a\x06\x06\b\a\a\a\b\a\b\t\v",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au16Init + 26);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au16Init + 50));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au16Init + 50);
    }
    else if (FltCoef == 2)
    {
        memcpy(bg_ws,"\a\x06\x06\b\b\a\a\a\b\b\t\v",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au16Init + 52);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au16Init + 76));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au16Init + 76);
    }
    else if (FltCoef == 3)
    {
        memcpy(bg_ws,"\a\a\a\b\b\b\b\b\b\b\t\v",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au16Init + 78);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au16Init + 102));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au16Init + 102);
    }
    else
    {
        memcpy(bg_ws,"\b\a\b\t\b\b\b\b\b\t\t\n",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au16Init + 104);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au16Init + 128));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au16Init + 128);
    }
    *pMVar2 = *pMVar3;
    CamOsMemcpy(LutSft,bg_ws,0xc);
    CamOsMemcpy(LutV,bg_wv,0x1a);
    return 0;
}

MS_S32 LutGen_WDR_BG2_TRANS(MS_U8 *LutSft, MS_U16 *LutV)
{
    s8 *psVar1;
    u16 *puVar2;
    int iVar3;

    puVar2 = LutV + -1;
    psVar1 = (s8 *)(LutSft + -1);
    iVar3 = 0;
    while ( 1 )
    {
        puVar2 = puVar2 + 1;
        *puVar2 = (u16)(iVar3 * (0x1000 - (u32)*puVar2) >> 0xc);
        if (puVar2 == LutV + 0xc)
            break;
        psVar1 = psVar1 + 1;
        iVar3 = iVar3 + (1 << *psVar1);
    }
    if (0xfff < LutV[0xc])
        LutV[0xc] = LutV[0xc] - LutV[0xb];
    return 0;
}

MS_S32 LutGen_WDR_BG2_WEIGHT(MS_U8 FltCoef, MS_U8 *LutSft, MS_U16 *LutV)
{
    static const u32 s_au32Init[] = {0xff50fff, 0xee80fab, 0x6850b89, 0x7d0260, 0xd, 0, 0xfff0000, 0xee80fdb, 0xaf40df0, 0x3ae0727, 0x62016a, 0x12, 0, 0xfed0fff, 0xe2d0f6f, 0x9250c03, 0x19e0372, 0x2e009c, 1, 0xfff0000, 0xfac0ff5, 0xd920eed, 0x69f0b99, 0x1380274, 0xe0085, 0, 0xff90fff, 0xf510fcb, 0xd140e6e, 0x33104f0, 0xfc01df, 0x31, 0x5050000};
    MS_U16 *pMVar1;
    MS_U16 *pMVar2;
    MS_U16 *pMVar3;
    MS_U16 *pMVar4;
    u32 *puVar5;
    u32 *puVar6;
    MS_U16 bg_wv[13];
    MS_U8 bg_ws[12];

    if (FltCoef == 0)
    {
        memcpy(bg_ws,"\x06\x06\x06\a\a\a\a\a\a\b\v\n",0xc);
        pMVar1 = bg_wv;
        pMVar4 = (MS_U16 *)(void *)s_au32Init;
        do
        {
            pMVar3 = pMVar4 + 2;
            pMVar2 = pMVar1 + 2;
            *(u32 *)pMVar1 = *(u32 *)pMVar4;
            pMVar1 = pMVar2;
            pMVar4 = pMVar3;
        } while (pMVar3 != (MS_U16 *)(void *)((u8 *)s_au32Init + 24));
    }
    else if (FltCoef == 1)
    {
        memcpy(bg_ws,"\a\x06\x06\a\a\a\a\a\a\b\v\n",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au32Init + 26);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au32Init + 50));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au32Init + 50);
    }
    else if (FltCoef == 2)
    {
        memcpy(bg_ws,"\a\a\a\a\a\b\a\a\a\b\v\t",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au32Init + 52);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au32Init + 76));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au32Init + 76);
    }
    else if (FltCoef == 3)
    {
        memcpy(bg_ws,"\a\a\a\a\a\b\b\a\a\b\v\t",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au32Init + 78);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au32Init + 102));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au32Init + 102);
    }
    else
    {
        memcpy(bg_ws,"\a\a\a\a\a\t\a\a\a\b\v\b",0xc);
        pMVar3 = bg_wv;
        puVar6 = (void *)((u8 *)s_au32Init + 104);
        do
        {
            puVar5 = puVar6 + 1;
            pMVar2 = pMVar3 + 2;
            *(u32 *)pMVar3 = *puVar6;
            pMVar3 = pMVar2;
            puVar6 = puVar5;
        } while (puVar5 != (u32 *)(void *)((u8 *)s_au32Init + 128));
        pMVar3 = (MS_U16 *)(void *)((u8 *)s_au32Init + 128);
    }
    *pMVar2 = *pMVar3;
    LutGen_WDR_BG2_TRANS(bg_ws,bg_wv);
    CamOsMemcpy(LutSft,bg_ws,0xc);
    CamOsMemcpy(LutV,bg_wv,0x1a);
    return 0;
}

MS_S32 LutGen_WDR_BG2LY1_WEIGHT(MS_U8 FltCoef, MS_U8 LocalDetailEnhance, MS_U8 *LutSft, MS_U16 *LutV)
{
    static const u16 s_au16Init[] = {0x505, 0x605, 0x607, 0x706, 0x808, 0xa0b, 0x505, 0x605, 0x607, 0x606, 0x906, 0xa0b, 0x505, 0x605, 0x707, 0x606, 0x808, 0xa0b, 0x606, 0x706, 0x607, 0x606, 0x807, 0xa0b, 0x606, 0x706, 0x707, 0x707, 0x807, 0xa0b, 0x606, 0x706, 0x707, 0x707, 0x807, 0xa0b, 0x607, 0x706, 0x707, 0x707, 0x807, 0xa0b, 0x707, 0x707, 0x807, 0x707, 0x807, 0x90b, 0x707, 0x707, 0x807, 0x708, 0x807, 0x90b, 0x707, 0x707, 0x907, 0x707, 0x807, 0x80b, 0xfff, 0xff5, 0xfab, 0xee8, 0xb89, 0x260, 0x7d, 0xd, 0, 0, 0, 0, 0, 0xfff, 0xff9, 0xfca, 0xf4d, 0xd05, 0x4cf, 0x1c8, 0x6d, 0xf, 1, 0, 0, 0, 0xfff, 0xffb, 0xfdb, 0xf87, 0xdf0, 0x727, 0x16a, 0x62, 0x12, 0, 0, 0, 0, 0xfff, 0xfed, 0xf6e, 0xe29, 0x917, 0x364, 0x194, 0x97, 0x2c, 1, 0, 0, 0, 0xfff, 0xff5, 0xfab, 0xee8, 0xb89, 0x685, 0x260, 0x7d, 0xd, 0, 0, 0, 0, 0xfff, 0xff9, 0xfca, 0xf4d, 0xd05, 0x917, 0x4d0, 0x1c8, 0x6d, 0xf, 0, 0, 0, 0xfff, 0xfdb, 0xee8, 0xdf0, 0xaf4, 0x727, 0x3ae, 0x16a, 0x62, 0x12, 0, 0, 0, 0xfff, 0xfed, 0xf6f, 0xe2d, 0xc03, 0x925, 0x372, 0x19e, 0x9c, 0x2e, 1, 0, 0, 0xfff, 0xff5, 0xfac, 0xeed, 0xd92, 0xb99, 0x69f, 0x274, 0x138, 0x85, 0xe, 0, 0, 0xfff, 0xff9, 0xfcb, 0xf51, 0xe6e, 0xd14, 0x4f0, 0x331, 0x1df, 0xfc, 0x31, 0, 0, 0, 0x100};
    u32 uVar1;

    MS_U16(*LutV_00) [13];
    int iVar2;
    MS_U8(*LutSft_00) [12];
    MS_U8 bg_ws [10] [12];
    MS_U16 bg_wv [10] [13];
    uVar1 = (u32)LocalDetailEnhance;
    memcpy(bg_ws,(void *)s_au16Init,0x78);
    memcpy(bg_wv,(void *)((u8 *)s_au16Init + 120),0x104);
    if (FltCoef == 0)
    {
        LutV_00 = bg_wv + uVar1;
        LutSft_00 = bg_ws + uVar1;
        LutGen_WDR_BG2_TRANS(*LutSft_00,*LutV_00);
    }
    else
    {
        iVar2 = uVar1 + 1 + (u32)FltCoef;
        LutSft_00 = bg_ws + iVar2;
        LutV_00 = bg_wv + iVar2;
        LutGen_WDR_BG2_TRANS(*LutSft_00,*LutV_00);
    }
    CamOsMemcpy(LutSft,LutSft_00,0xc);
    CamOsMemcpy(LutV,LutV_00,0x1a);
    return 0;
}

MS_S32 IQ_API20_SET_WDR_LTM(iq_handle_t *handle, MS_U8 isoind)
{
    u8 bVar1;
    u16 uVar2;
    MS_S32 MVar3;
    MI_U8 LocalDetailEnhance;
    MS_U8 MVar4;
    MI_S16 *pMVar5;
    u32 uVar6;
    MS_U8 *pMVar7;
    MI_ISP_IQ_WdrLtmAutoAttr_t *pMVar8;
    MS_U8 *pMVar9;
    int iVar10;
    MS_U8 *pMVar11;

    MS_U8(*paMVar12) [4];
    int local_d4;
    MS_U8(*local_cc) [4];
    MS_U16 sync_c2 [4];
    INTP_LUT_IQ WDRSlopeMapping;
    MS_U8 sync_l [4];
    MS_U8 sync_c1 [4];
    memset(&WDRSlopeMapping,0,0x84);
    WDRSlopeMapping.u2NumOfPoints = 3;
    WDRSlopeMapping.i4Y[1] = 0x80;
    WDRSlopeMapping.i4Y[2] = 0xff;
    WDRSlopeMapping.i4X[1] = 0x28;
    WDRSlopeMapping.i4X[2] = 0xff;
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar3 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
            handle->D3DCount = handle->D3DCounterThr;
        if (handle->IQAPI20.BYPASS.BypassCHK[0x15] != 1)
        {
            if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
            {
                pMVar8 = &handle->IQAPI20.WDR_LTM.stAuto;
                pMVar7 = handle->iq_api20.IQ_WDRLOC[0].data + 0x2a;
                local_cc = handle->IQAPI20.u8LevelDefStr;
                local_d4 = 0;
                do
                {
                    pMVar7[0x6f] = handle->IQAPI20.WDR_LTM.u8CoarseBoxNum;
                    pMVar7[0x70] = handle->IQAPI20.WDR_LTM.u8FineBoxNum;
                    pMVar7[0x71] = handle->IQAPI20.WDR_LTM.u8MediumBoxNum;
                    MVar4 = 1;
                    if (handle->IQAPI20.WDR_LTM.bDbgEn == E_SS_IQ_FALSE)
                    {
                        if ((handle->IQAPI20.PFC.bEnable == E_SS_IQ_FALSE) || (handle->IQAPI20.PFC.u8DbgEn == 0))
                            MVar4 = 0;
                    }
                    else
                        MVar4 = 2;
                    pMVar7[-0x28] = MVar4;
                    pMVar5 = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0 + 9;
                    if (handle->IQAPI20.WDR_LTM.enOpType == E_SS_IQ_OP_TYP_AUTO)
                    {
                        uVar6 = (u32)pMVar8->stParaAPI[0].u8LocalStr;
                        MVar3 = Interp_LUT_IQ(WDRSlopeMapping,uVar6);
                        pMVar7[8] = (MS_U8)MVar3;
                        iVar10 = 0;
                        pMVar9 = pMVar7 + 0xd;
                        pMVar11 = pMVar7;
                        paMVar12 = local_cc;
                        do
                        {
                            uVar6 = (u32)pMVar8->stParaAPI[0].u8LevelStr;
                            if (*pMVar5 == -1)
                            {
                                MVar3 = Interp(0,0xff,0,(u32)(*paMVar12)[0],uVar6);
                                *pMVar11 = (MS_U8)MVar3;
                                MVar3 = Interp(0,0xff,0,(u32)paMVar12[0x11][0], (u32)pMVar8->stParaAPI[0].u8CoarseToneMapStr);
                                pMVar11[4] = (MS_U8)MVar3;
                                bVar1 = pMVar8->stParaAPI[0].u8FineToneMapStr;
                                uVar2 = *(u16 *)((-0x67528 - (int)handle) + (int)paMVar12 * 2);
                            }
                            else
                            {
                                sync_l[0] = 0xe6;
                                sync_l[1] = 0x9a;
                                sync_l[2] = '?';
                                sync_l[3] = 30;
                                sync_c1[0] = 0x87;
                                sync_c1[1] = 'Z';
                                sync_c1[2] = 0;
                                sync_c1[3] = 0;
                                sync_c2[0] = 900;
                                sync_c2[1] = 600;
                                sync_c2[2] = 0;
                                sync_c2[3] = 0;
                                MVar3 = Interp(0,0xff,0,(u32)sync_l[iVar10],uVar6);
                                *pMVar11 = (MS_U8)MVar3;
                                MVar3 = Interp(0,0xff,0,(u32)sync_c1[iVar10], (u32)pMVar8->stParaAPI[0].u8CoarseToneMapStr);
                                pMVar11[4] = (MS_U8)MVar3;
                                bVar1 = pMVar8->stParaAPI[0].u8FineToneMapStr;
                                uVar2 = sync_c2[iVar10];
                            }
                            iVar10 = iVar10 + 1;
                            MVar3 = Interp(0,0xff,0,(u32)uVar2,((u32)bVar1));
                            pMVar11 = pMVar11 + 1;
                            paMVar12 = (MS_U8 (*) [4])(*paMVar12 + 1);
                            *(short *)pMVar9 = (short)MVar3;
                            pMVar9 = pMVar9 + 2;
                        } while (iVar10 != 4);
                        LutGen_WDR_BG_WEIGHT(pMVar8->stParaAPI[0].u8CoarseFltCoef,pMVar7 + 0x262, (MS_U16 *)(pMVar7 + 0x26e));
                        MVar4 = pMVar8->stParaAPI[0].u8FineFltCoef;
                        LutGen_WDR_BG2_WEIGHT(MVar4,pMVar7 + 0x28a,(MS_U16 *)(pMVar7 + 0x296));
                        LocalDetailEnhance = pMVar8->stParaAPI[0].u8LocalDetailEnhance;
                    }
                    else
                    {
                        uVar6 = (u32)handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LocalStr;
                        iVar10 = 0;
                        MVar3 = Interp_LUT_IQ(WDRSlopeMapping,uVar6);
                        paMVar12 = handle->IQAPI20.u8LevelDefStr + 0x10;
                        pMVar7[8] = (MS_U8)MVar3;
                        pMVar9 = pMVar7 + 0xd;
                        pMVar11 = pMVar7;
                        do
                        {
                            uVar6 = (u32)handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LevelStr;
                            if (*pMVar5 == -1)
                            {
                                MVar3 = Interp(0,0xff,0,(u32)(*paMVar12)[0],uVar6);
                                *pMVar11 = (MS_U8)MVar3;
                                MVar3 = Interp(0,0xff,0,(u32)paMVar12[0x11][0], (u32)handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr );
                                pMVar11[4] = (MS_U8)MVar3;
                                bVar1 = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineToneMapStr;
                                uVar2 = *(u16 *)(pMVar9 + (0x3a41d - local_d4));
                            }
                            else
                            {
                                sync_l[0] = 0xe6;
                                sync_l[1] = 0x9a;
                                sync_l[2] = '?';
                                sync_l[3] = 30;
                                sync_c1[0] = 0x87;
                                sync_c1[1] = 'Z';
                                sync_c1[2] = 0;
                                sync_c1[3] = 0;
                                sync_c2[0] = 900;
                                sync_c2[1] = 600;
                                sync_c2[2] = 0;
                                sync_c2[3] = 0;
                                MVar3 = Interp(0,0xff,0,(u32)sync_l[iVar10],uVar6);
                                *pMVar11 = (MS_U8)MVar3;
                                MVar3 = Interp(0,0xff,0,(u32)sync_c1[iVar10], (u32)handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr );
                                pMVar11[4] = (MS_U8)MVar3;
                                bVar1 = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineToneMapStr;
                                uVar2 = sync_c2[iVar10];
                            }
                            iVar10 = iVar10 + 1;
                            MVar3 = Interp(0,0xff,0,(u32)uVar2,((u32)bVar1));
                            pMVar11 = pMVar11 + 1;
                            paMVar12 = (MS_U8 (*) [4])(*paMVar12 + 1);
                            *(short *)pMVar9 = (short)MVar3;
                            pMVar9 = pMVar9 + 2;
                        } while (iVar10 != 4);
                        LutGen_WDR_BG_WEIGHT(handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8CoarseFltCoef,pMVar7 + 0x262, (MS_U16 *)(pMVar7 + 0x26e));
                        MVar4 = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8FineFltCoef;
                        LutGen_WDR_BG2_WEIGHT(MVar4,pMVar7 + 0x28a,(MS_U16 *)(pMVar7 + 0x296));
                        LocalDetailEnhance = handle->IQAPI20.WDR_LTM.stManual.stParaAPI.u8LocalDetailEnhance;
                    }
                    LutGen_WDR_BG2LY1_WEIGHT(MVar4,LocalDetailEnhance,pMVar7 + 0x2b2,(MS_U16 *)(pMVar7 + 0x2be));
                    pMVar8 = (MI_ISP_IQ_WdrLtmAutoAttr_t *)(pMVar8->stParaAPI + 1);
                    pMVar7[-0x29] = 1;
                    pMVar7 = pMVar7 + 0x407;
                    local_d4 = local_d4 + 0x407;
                    local_cc = local_cc + 1;
                } while (local_d4 != 0x4070);
            }
            else
            {
                CamOsMemcpy(handle->iq_api20.IQ_WDRLOC,handle->iq.IQ_WDRLOC,0x4070);
                if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
                    hal_IQ_API20_SET_ALL(handle,21,isoind);
                if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
                    hal_IQ_API20_SET_ALL(handle,'6',isoind);
                if (((handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE) || (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)) || (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE))
                    hal_IQ_API20_SET_ALL(handle,'/',isoind);
                if ((handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE) && (handle->IQAPI20.PFC.u8DbgEn != 0))
                {
                    for (iVar10 = 0; iVar10 < 16; iVar10++)
                        handle->iq_api20.IQ_WDRLOC[iVar10].data[2] = 1;
                }
            }
        }
        MVar3 = 0;
    }
    return MVar3;
}

MS_S32 IQ_API20_SET_WDRCurveAdv(iq_handle_t *handle, MS_U8 isoind)
{
    return 0;
}


MS_S32 IQ_API20_SET_STITCH_LPF(iq_handle_t *handle)
{
    MS_S32 MVar1;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        CamOsMemcpy(&handle->StitchParam,&handle->IQAPI20.STITCH,0x10);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_GAMA_C2A_ISP(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    MI_ISP_IQ_RgbGammaManualAttr_t *pMVar7;
    MI_ISP_IQ_RgbGammaManualAttr_t *pMVar8;
    u32 uVar9;
    MI_U16 *pMVar10;
    MS_U8 *pMVar11;
    MI_ISP_IQ_RgbGammaAutoAttr_t *pMVar12;
    MI_ISP_IQ_AdaptiveGammaType_t *pMVar13;
    MS_U8 *local_44;
    MI_ISP_IQ_RgbGammaAutoAttr_t *local_40;
    int local_3c;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
            handle->D3DCount = handle->D3DCounterThr;
        if (handle->IQAPI20.BYPASS.BypassCHK[0xe] == 1)
        {
            for (iVar3 = 0; iVar3 < 16; iVar3++)
                handle->iq_api20.IQ_GAMA_C2A_ISP[iVar3].data[0] = 0;
        }
        else if (handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE)
        {
            pMVar13 = &handle->IQAPI20.ADAPT_GMA;
            local_40 = &handle->IQAPI20.GMA.stAuto;
            local_44 = handle->iq_api20.IQ_HSV[0xf].data + 0x1aa;
            local_3c = 0;
            uVar4 = (handle->IqInput->nGMBlendRatio - 1) & 0xffff;
            iVar3 = 0x400 - uVar4;
            do
            {
                if (handle->IQAPI20.GMA.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    pMVar10 = handle->IQAPI20.ADAPT_GMA.u16BTGamma;
                    pMVar11 = local_44;
                    pMVar12 = local_40;
                    do
                    {
                        uVar6 = (u32)pMVar12->stParaAPI[0].u16LutR[0];
                        uVar2 = (u32)pMVar12->stParaAPI[0].u16LutG[0];
                        uVar9 = (u32)pMVar12->stParaAPI[0].u16LutB[0];
                        if (pMVar13->bEnable == E_SS_IQ_TRUE)
                        {
                            if (uVar4 < 0x200)
                            {
                                iVar5 = (0x200 - uVar4) * (u32)*pMVar10;
                                uVar6 = uVar6 * uVar4 + iVar5;
                                uVar2 = uVar2 * uVar4 + iVar5;
                                uVar9 = uVar9 * uVar4 + iVar5;
                            }
                            else
                            {
                                if (uVar4 == 0x200)
                                    goto LAB_60043038;
                                iVar5 = (uVar4 - 0x200) * (u32)pMVar10[0x100];
                                uVar6 = uVar6 * iVar3 + iVar5;
                                uVar2 = uVar2 * iVar3 + iVar5;
                                uVar9 = uVar9 * iVar3 + iVar5;
                            }
                            uVar6 = uVar6 >> 9;
                            uVar2 = uVar2 >> 9;
                            uVar9 = uVar9 >> 9;
                        }
                    LAB_60043038:
                        pMVar10 = pMVar10 + 1;
                        if (0x3fe < uVar6)
                            uVar6 = 0x3ff;
                        *(short *)(pMVar11 + 2) = (short)uVar6;
                        if (0x3fe < uVar2)
                            uVar2 = 0x3ff;
                        *(short *)(pMVar11 + 0x202) = (short)uVar2;
                        if (0x3fe < uVar9)
                            uVar9 = 0x3ff;
                        *(short *)(pMVar11 + 0x402) = (short)uVar9;
                        pMVar11 = pMVar11 + 2;
                        pMVar12 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(pMVar12->stParaAPI[0].u16LutR + 1);
                    } while (handle->IQAPI20.ADAPT_GMA.u16DTGamma != pMVar10);
                }
                else
                {
                    pMVar7 = &handle->IQAPI20.GMA.stManual;
                    pMVar11 = local_44;
                    do
                    {
                        pMVar8 = (MI_ISP_IQ_RgbGammaManualAttr_t *)(pMVar7->stParaAPI.u16LutR + 1);
                        uVar6 = (u32)pMVar7->stParaAPI.u16LutR[0];
                        uVar2 = (u32)pMVar7->stParaAPI.u16LutG[0];
                        uVar9 = (u32)pMVar7->stParaAPI.u16LutB[0];
                        if (pMVar13->bEnable == E_SS_IQ_TRUE)
                        {
                            if (uVar4 < 0x200)
                            {
                                iVar5 = (0x200 - uVar4) * (u32)*(u16 *)((int)(pMVar7 + 0xc) + 0x20c);
                                uVar6 = uVar6 * uVar4 + iVar5;
                                uVar2 = uVar2 * uVar4 + iVar5;
                                uVar9 = uVar9 * uVar4 + iVar5;
                            }
                            else
                            {
                                if (uVar4 == 0x200)
                                    goto LAB_600430f0;
                                iVar5 = (uVar4 - 0x200) * (u32)*(u16 *)((int)(pMVar7 + 0xc) + 0x40c);
                                uVar6 = uVar6 * iVar3 + iVar5;
                                uVar2 = uVar2 * iVar3 + iVar5;
                                uVar9 = uVar9 * iVar3 + iVar5;
                            }
                            uVar6 = uVar6 >> 9;
                            uVar2 = uVar2 >> 9;
                            uVar9 = uVar9 >> 9;
                        }
                    LAB_600430f0:
                        if (0x3fe < uVar6)
                            uVar6 = 0x3ff;
                        *(short *)(pMVar11 + 2) = (short)uVar6;
                        if (0x3fe < uVar2)
                            uVar2 = 0x3ff;
                        *(short *)(pMVar11 + 0x202) = (short)uVar2;
                        if (0x3fe < uVar9)
                            uVar9 = 0x3ff;
                        *(short *)(pMVar11 + 0x402) = (short)uVar9;
                        pMVar7 = pMVar8;
                        pMVar11 = pMVar11 + 2;
                    } while ((MI_ISP_IQ_RgbGammaManualAttr_t *) handle->IQAPI20.GMA.stManual.stParaAPI.u16LutG != pMVar8);
                }
                local_44[1] = 1;
                local_3c = local_3c + 0x606;
                local_44 = local_44 + 0x606;
                local_40 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(local_40->stParaAPI + 1);
            } while (local_3c != 0x6060);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_GAMA_C2A_ISP,handle->iq.IQ_GAMA_C2A_ISP,0x6060);
        MVar1 = 0;
    }
    return MVar1;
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
    MS_U8 *pMVar1;
    MS_S32 MVar2;
    MS_U8 *pMVar3;
    int iVar4;
    int iVar5;
    MS_U8 *pMVar6;
    MI_U16 *pMVar7;
    MI_U16 *pMVar9;
    MS_U16 *pMVar10;
    MI_U16 *pMVar11;
    u8 uVar12;
    MS_U16 *pMVar13;
    MI_U16 *pMVar14;
    MS_U8 MVar15;
    MS_U16 *pMVar16;
    MI_U16 *pMVar17;
    MS_U16 RatioR[6];
    MS_U16 RatioG[6];
    MS_U16 RatioB[6];
    MI_U16 *pMVar8;

    iVar4 = 0;
    RatioR[0] = 0;
    RatioR[1] = 0;
    RatioR[2] = 0;
    RatioR[3] = 0;
    RatioR[4] = 0;
    RatioR[5] = 0;
    RatioG[0] = 0;
    RatioG[1] = 0;
    RatioG[2] = 0;
    RatioG[3] = 0;
    RatioG[4] = 0;
    RatioG[5] = 0;
    RatioB[0] = 0;
    RatioB[1] = 0;
    RatioB[2] = 0;
    RatioB[3] = 0;
    RatioB[4] = 0;
    RatioB[5] = 0;
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x16] == 1)
        {
            for (iVar4 = 0; iVar4 < 16; iVar4++)
                handle->iq_api20.IQ_RGBIR[iVar4].data[0] = 0;
        }
        else if (handle->IQAPI20.RGBIR.bEnable == E_SS_IQ_TRUE)
        {
            pMVar9 = handle->IQAPI20.RGBIR.stAuto.stParaAPI[0].u16Ratio_R;
            pMVar3 = handle->iq_api20.IQ_RGBIR[0].data + 0x15;
            do
            {
                if (handle->IQAPI20.RGBIR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar15 = ((MI_ISP_IQ_RgbirParam_t *)(pMVar9 + -4))->u8IrPosType;
                    uVar12 = (u8)*(MI_ISP_IQ_Bool_e *)(pMVar9 + -2);
                    iVar5 = 0;
                    pMVar7 = pMVar9;
                    pMVar11 = RatioG;
                    pMVar14 = RatioR;
                    pMVar17 = RatioB;
                    do
                    {
                        iVar5 = iVar5 + 1;
                        *pMVar14 = *pMVar7;
                        *pMVar11 = pMVar7[6];
                        *pMVar17 = pMVar7[0xc];
                        pMVar7 = pMVar7 + 1;
                        pMVar11 = pMVar11 + 1;
                        pMVar14 = pMVar14 + 1;
                        pMVar17 = pMVar17 + 1;
                    } while (iVar5 != 6);
                }
                else
                {
                    MVar15 = handle->IQAPI20.RGBIR.stManual.stParaAPI.u8IrPosType;
                    uVar12 = (u8)handle->IQAPI20.RGBIR.stManual.stParaAPI.bRemovelEn;
                    pMVar7 = handle->IQAPI20.RGBIR.stManual.stParaAPI.u16Ratio_R;
                    pMVar11 = RatioB;
                    pMVar14 = RatioR;
                    pMVar17 = RatioG;
                    do
                    {
                        pMVar8 = pMVar7 + 1;
                        *pMVar14 = *pMVar7;
                        *pMVar17 = pMVar7[6];
                        *pMVar11 = pMVar7[0xc];
                        pMVar7 = pMVar8;
                        pMVar11 = pMVar11 + 1;
                        pMVar14 = pMVar14 + 1;
                        pMVar17 = pMVar17 + 1;
                    } while (pMVar8 != handle->IQAPI20.RGBIR.stManual.stParaAPI.u16Ratio_G);
                }
                pMVar3[-0x14] = MVar15;
                pMVar3[-0x12] = uVar12;
                pMVar6 = pMVar3 + -0xc;
                pMVar10 = RatioB;
                pMVar13 = RatioG;
                pMVar16 = RatioR;
                do
                {
                    pMVar1 = pMVar6 + 2;
                    *(MS_U16 *)pMVar1 = *pMVar16;
                    *(MS_U16 *)(pMVar6 + 0xe) = *pMVar13;
                    *(MS_U16 *)(pMVar6 + 0x1a) = *pMVar10;
                    pMVar6 = pMVar1;
                    pMVar10 = pMVar10 + 1;
                    pMVar13 = pMVar13 + 1;
                    pMVar16 = pMVar16 + 1;
                } while (pMVar1 != pMVar3);
                iVar4 = iVar4 + 0x34;
                pMVar9 = pMVar9 + 0x16;
                ((IQ_RGBIR_CFG *)(pMVar3 + -0x15))->data[0] = 1;
                pMVar3 = pMVar3 + 0x34;
            } while (iVar4 != 0x340);
        }
        MVar2 = 0;
    }
    return MVar2;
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
    MI_U16 MVar1;
    MI_U16 MVar2;
    MI_U16 MVar3;
    MS_S32 MVar4;
    int iVar5;
    int iVar6;
    int *piVar7;
    IQ_YCUVM10_CFG *pIVar8;
    IQ_YCUVM10_CFG *pIVar9;
    MI_ISP_IQ_Bool_e MVar10;
    MS_U8 *pMVar11;
    u32 uVar12;
    int *piVar13;
    MI_U16 *pMVar14;
    int iVar15;
    int iVar16;
    int iVar17;
    int *piVar18;
    u32 a;
    MS_S32 *pMVar19;
    MS_S32 *pMVar20;
    u64 uVar21;
    MS_S64 MVar22;
    int *local_fc;
    MS_S32 *local_f8;
    MS_S32 Y2R[3][3];
    MS_S32 R2Y[3][3];
    MS_S32 Limit2Full[3][3];
    MS_S32 Matrix[9];
    MS_S32 Matrix_2[9];

    Y2R[0][0] = 0x100;
    Y2R[0][1] = 0;
    Y2R[0][2] = 0x167;
    Y2R[1][0] = 0x100;
    Y2R[1][1] = -0x58;
    Y2R[1][2] = -0xb7;
    Y2R[2][0] = 0x100;
    Y2R[2][1] = 0x1c5;
    Y2R[2][2] = 0;
    R2Y[0][0] = 0x4d;
    R2Y[0][1] = 0x96;
    R2Y[0][2] = 0x1d;
    R2Y[1][0] = -0x2b;
    R2Y[1][1] = -0x55;
    R2Y[1][2] = 0x80;
    R2Y[2][0] = 0x80;
    R2Y[2][1] = -0x6b;
    R2Y[2][2] = -0x15;
    Limit2Full[0][0] = 0x100;
    Limit2Full[0][1] = 0;
    Limit2Full[0][2] = 0;
    Limit2Full[1][0] = 0;
    Limit2Full[1][1] = 0x122;
    Limit2Full[1][2] = 0;
    Limit2Full[2][0] = 0;
    Limit2Full[2][1] = 0;
    Limit2Full[2][2] = 0x122;
    memset(Matrix,0,0x24);
    memset(Matrix_2,0,0x24);
    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    MVar10 = handle->IQAPI20.COLORTRANS_EX.bEnable;
    if (MVar10 != E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x19] == 1)
        {
        LAB_6004348e:
            handle->iq_api20.IQ_COLORTRANS[0].data[0] = 0;
            return 0;
        }
        if (MVar10 == E_SS_IQ_FALSE)
        {
            if (handle->IQAPI20.COLORTRANS.bEnable != E_SS_IQ_TRUE)
            {
                pIVar8 = handle->iq_api20.IQ_YCUVM10;
                do
                {
                    pIVar8->data[0] = 1;
                    pIVar9 = pIVar8 + 1;
                    pIVar8->data[2] = 0;
                    pIVar8->data[3] = '@';
                    pIVar8 = pIVar9;
                } while ((IQ_COLORTRANS_CFG *)pIVar9 != handle->iq_api20.IQ_COLORTRANS);
                goto LAB_6004348e;
            }
            MVar1 = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16Y_OFST;
            MVar2 = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16U_OFST;
            MVar3 = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16V_OFST;
            a = 0;
            pMVar14 = handle->IQAPI20.COLORTRANS.stManual.stParaAPI.u16Matrix;
            do
            {
                MVar4 = TwoComp2Int((u32)*pMVar14,0x1ff);
                uVar12 = a / 3;
                uVar21 = (((u64)(u32)((int)(a) % (int)(3)) << 32) | (u32)((int)(a) / (int)(3)));
                a = a + 1;
                R2Y[uVar12][(int)(uVar21 >> 0x20)] = MVar4;
                pMVar14 = pMVar14 + 1;
            } while (a != 9);
            local_fc = Matrix;
            pMVar20 = R2Y[0];
            iVar5 = 0;
            piVar18 = local_fc;
            do
            {
                pMVar19 = Y2R[0];
                iVar17 = 0;
                piVar13 = piVar18;
                do
                {
                    iVar16 = 0;
                    local_f8 = pMVar20;
                    do
                    {
                        iVar6 = *piVar13;
                        iVar15 = iVar16 + 1;
                        MVar22 = roundRSl((s64)(*local_f8 * pMVar19[iVar16 * 3]),8);
                        *piVar13 = (int)MVar22 + iVar6;
                        iVar16 = iVar15;
                        local_f8 = local_f8 + 1;
                    } while (iVar15 != 3);
                    iVar17 = iVar17 + 1;
                    piVar13 = piVar13 + 1;
                    pMVar19 = pMVar19 + 1;
                } while (iVar17 != 3);
                iVar5 = iVar5 + 3;
                pMVar20 = pMVar20 + 3;
                piVar18 = piVar18 + 3;
            } while (iVar5 != 9);
            iVar5 = 0;
            piVar18 = Matrix_2;
            do
            {
                pMVar20 = Limit2Full[0];
                iVar17 = 0;
                piVar13 = piVar18;
                do
                {
                    piVar7 = local_fc;
                    iVar16 = 0;
                    do
                    {
                        iVar6 = *piVar13;
                        iVar15 = iVar16 + 1;
                        MVar22 = roundRSl((s64)(*piVar7 * pMVar20[iVar16 * 3]),8);
                        *piVar13 = (int)MVar22 + iVar6;
                        piVar7 = piVar7 + 1;
                        iVar16 = iVar15;
                    } while (iVar15 != 3);
                    iVar17 = iVar17 + 1;
                    piVar13 = piVar13 + 1;
                    pMVar20 = pMVar20 + 1;
                } while (iVar17 != 3);
                iVar5 = iVar5 + 3;
                piVar18 = piVar18 + 3;
                local_fc = local_fc + 3;
            } while (iVar5 != 9);
            pIVar8 = handle->iq_api20.IQ_YCUVM10;
            do
            {
                pIVar8->data[0] = 1;
                pIVar9 = pIVar8 + 1;
                pIVar8->data[2] = 0xc0;
                pIVar8->data[3] = 'J';
                pIVar8 = pIVar9;
            } while (handle->iq_api20.IQ_COLORTRANS != (IQ_COLORTRANS_CFG *)pIVar9);
            pMVar11 = handle->iq_api20.IQ_COLORTRANS[0].data + 1;
            *(MI_U16 *)(handle->iq_api20.IQ_COLORTRANS[0].data + 0x15) = MVar1;
            *(MI_U16 *)(handle->iq_api20.IQ_COLORTRANS[0].data + 0x17) = MVar2;
            *(MI_U16 *)(handle->iq_api20.IQ_COLORTRANS[0].data + 0x19) = MVar3;
            piVar18 = Matrix_2;
            do
            {
                MVar4 = *piVar18;
                if (0x1fe < MVar4)
                    MVar4 = 0x1ff;
                if (MVar4 < -0x200)
                    MVar4 = -0x200;
                MVar4 = interto_twos_complement(MVar4);
                pMVar11 = pMVar11 + 2;
                *(short *)pMVar11 = (short)MVar4;
                piVar18 = piVar18 + 1;
            } while (handle->iq_api20.IQ_COLORTRANS[0].data + 0x13 != pMVar11);
            handle->iq_api20.IQ_COLORTRANS[0].data[0] = 1;
        }
    }
    return 0;
}

MS_S32 IQ_API20_SET_COLORTRANS_EX(iq_handle_t *handle, MS_U8 isoind)
{
    static const u32 s_au32Init[] = {0x100, 0, 0x100, 0, 0x100, 0x100, 0, 0x122, 0, 0x122, 0x3e200dc, 0x3ca, 0x1d0105, 0x130000, 0x400106, 0x3de0100, 0x3c2, 0x210127, 0x160000, 0x129, 0x3df00dc, 0x3e2, 0x100102, 0x160000, 0x400107, 0x3db0100, 0x3de, 0x120125, 0x190000, 0x12b};
    MS_S32 MVar1;
    MS_U8 *pMVar2;
    MS_U16 *pMVar3;
    IQ_YCUVM10_CFG *pIVar4;
    u32 uVar5;
    MS_U8 *pMVar6;
    IQ_YCUVM10_CFG *pIVar7;
    MS_U16 ct_matrix[6][10];

    memcpy(ct_matrix,(void *)s_au32Init,0x78);
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if (handle->IQAPI20.COLORTRANS_EX.bEnable == E_SS_IQ_TRUE)
        {
            handle->iq_api20.IQ_COLORTRANS[0].data[0] = 1;
            pIVar7 = handle->iq_api20.IQ_YCUVM10;
            do
            {
                pIVar7->data[0] = 1;
                pIVar4 = pIVar7 + 1;
                pIVar7->data[2] = 0xc0;
                pIVar7->data[3] = 'J';
                pIVar7 = pIVar4;
            } while ((IQ_COLORTRANS_CFG *)pIVar4 != handle->iq_api20.IQ_COLORTRANS);
            uVar5 = (u32)handle->IQAPI20.COLORTRANS_EX.stManual.stParaAPI.u8Type;
            if (uVar5 - 1 < 5)
            {
                pMVar2 = handle->iq_api20.IQ_COLORTRANS[0].data + 1;
                pMVar3 = ct_matrix[uVar5];
                do
                {
                    pMVar2 = pMVar2 + 2;
                    *(MS_U16 *)pMVar2 = *pMVar3;
                    pMVar3 = pMVar3 + 1;
                } while (pMVar2 != handle->iq_api20.IQ_COLORTRANS[0].data + 0x15);
            }
            else
            {
                pMVar2 = handle->iq_api20.IQ_COLORTRANS[0].data + 1;
                pMVar3 = ct_matrix[0];
                do
                {
                    pMVar2 = pMVar2 + 2;
                    *(MS_U16 *)pMVar2 = *pMVar3;
                    pMVar3 = pMVar3 + 1;
                } while (pMVar2 != handle->iq_api20.IQ_COLORTRANS[0].data + 0x15);
                pMVar2 = handle->iq_api20.IQ_YCUVM10[0].data + 2;
                do
                {
                    *pMVar2 = 0;
                    pMVar6 = pMVar2 + 10;
                    pMVar2[1] = '@';
                    pMVar2 = pMVar6;
                } while (pMVar6 != handle->iq_api20.IQ_COLORTRANS[0].data + 2);
            }
        }
        else if (handle->IQAPI20.COLORTRANS.bEnable == E_SS_IQ_FALSE)
        {
            pMVar2 = handle->iq_api20.IQ_COLORTRANS[0].data + 1;
            handle->iq_api20.IQ_COLORTRANS[0].data[0] = 0;
            pMVar3 = ct_matrix[0];
            do
            {
                pMVar2 = pMVar2 + 2;
                *(MS_U16 *)pMVar2 = *pMVar3;
                pMVar3 = pMVar3 + 1;
            } while (pMVar2 != handle->iq_api20.IQ_COLORTRANS[0].data + 0x15);
            pIVar7 = handle->iq_api20.IQ_YCUVM10;
            do
            {
                pIVar7->data[0] = 1;
                pIVar4 = pIVar7 + 1;
                pIVar7->data[2] = 0;
                pIVar7->data[3] = '@';
                pIVar7 = pIVar4;
            } while ((IQ_COLORTRANS_CFG *)pIVar4 != handle->iq_api20.IQ_COLORTRANS);
        }
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_ROI(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    MI_U8 MVar4;
    int iVar5;
    int iVar6;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if (handle->IQAPI20.ROI.bEnable == E_SS_IQ_TRUE)
        {
            for (iVar6 = 0; iVar6 < 16; iVar6++)
            {
                handle->iq_api20.IQ_YEE[iVar6].data[6] = 1;
                handle->iq_api20.IQ_YEE1[iVar6].data[5] = 1;
                handle->iq_api20.IQ_GNR[iVar6].data[5] = 1;
                CamOsMemcpy(&handle->iq_api20.IQ_YEE[iVar6].data[0x9d],handle->IQAPI20.ROI.u8SharpStr,8);
                CamOsMemcpy(&handle->iq_api20.IQ_YEE1[iVar6].data[0x5a],handle->IQAPI20.ROI.u8SharpEXStr,8);
                for (iVar5 = 0; iVar5 < 8; iVar5++)
                {
                    MVar4 = handle->IQAPI20.ROI.u8NRStr[iVar5];
                    handle->iq_api20.IQ_GNR[iVar6].data[0x9f + iVar5] = (s8)MVar4 < 0 ? 1 : 0x80 - MVar4;
                }
                handle->iq_api20.IQ_WDRLOC[iVar6].data[0x6f] = 1;
                handle->iq_api20.IQ_WDRLOC[iVar6].data[0x71] = handle->IQAPI20.ROI.u8WDRStrType;
                handle->iq_api20.IQ_WDRLOC[iVar6].data[0x70] = handle->IQAPI20.ROI.u8WDRPriority;
                CamOsMemcpy(&handle->iq_api20.IQ_WDRLOC[iVar6].data[0x72],handle->IQAPI20.ROI.u8WDRStr,8);
            }
        }
        else
        {
            iVar6 = 0;
            do
            {
                handle->iq_api20.IQ_YEE[iVar6].data[6] = 0;
                handle->iq_api20.IQ_YEE1[iVar6].data[5] = 0;
                handle->iq_api20.IQ_GNR[iVar6].data[5] = 0;
                iVar5 = iVar6 + 1;
                handle->iq_api20.IQ_WDRLOC[iVar6].data[0x6f] = 0;
                iVar6 = iVar5;
            } while (iVar5 != 0x10);
        }
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_HDR(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    MS_U8 MVar3;
    MS_U8 MVar4;
    MS_S32 MVar5;
    MI_U16 *p1;
    int iVar6;
    MS_U8 *p0;
    MI_U16 *p1_00;
    MS_U8 MVar7;
    MI_U16 MVar8;
    MI_U16 MVar9;
    MI_U16 u16MotAdj1[7];
    MI_U16 u16MotAdj2[7];
    MI_U16 u16MotAdj3[7];
    MI_U16 u16MoLuBlendY[7];
    MI_U16 u16NoiseLevel[16];
    MI_U8 u8YSrcStr[2];
    MI_U8 u8NrYSft[6];
    MI_U8 u8MotAdjSft1[6];
    MI_U8 u8MoLuBlendSft[6];
    MI_U8 u8NrYGain[7];
    MI_U8 u8NrKernelStrWei[32];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar5 = -1;
    }
    else
    {
        if ((handle->IQAPI20.BYPASS.BypassCHK[0x29] == 1) || (handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
            {
                hal_IQ_API20_SET_ALL(handle,')',0xff);
            }
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_HDR,handle->iq.IQ_HDR,0x1540);
        }
        if (handle->IQAPI20.BYPASS.BypassCHK[0x1a] == 1)
        {
            for (iVar6 = 0; iVar6 < 16; iVar6++)
                handle->iq_api20.IQ_HDR[iVar6].data[0] = 0;
        }
        else if (handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE)
        {
            p0 = handle->iq_api20.IQ_HDR[0].data + 0x43;
            p1_00 = handle->IQAPI20.HDR.stAuto.stParaAPI[0].u16NoiseLevel;
            do
            {
                if (handle->IQAPI20.HDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar9 = ((MI_ISP_IQ_HdrParam_t *)(p1_00 + -2))->u16YwtTh1;
                    MVar8 = p1_00[-1];
                    CamOsMemcpy(u16NoiseLevel,p1_00,0x20);
                    CamOsMemcpy(u8YSrcStr,p1_00 + 0x10,2);
                    MVar3 = *(MI_U8 *)((int)p1_00 + 0x23);
                    MVar7 = *(MS_U8 *)(p1_00 + 0x11);
                    MVar1 = p1_00[0x12];
                    MVar2 = p1_00[0x13];
                    CamOsMemcpy(u8NrYGain,p1_00 + 0x14,7);
                    CamOsMemcpy(u8NrYSft,(MI_U8 *)((int)p1_00 + 0x2f),6);
                    MVar4 = *(MI_U8 *)((int)p1_00 + 0x35);
                    CamOsMemcpy(u8NrKernelStrWei,p1_00 + 0x1b,0x20);
                    CamOsMemcpy(u8MotAdjSft1,p1_00 + 0x2b,6);
                    CamOsMemcpy(u8MoLuBlendSft,p1_00 + 0x2e,6);
                    CamOsMemcpy(u16MotAdj1,p1_00 + 0x31,0xe);
                    CamOsMemcpy(u16MotAdj2,p1_00 + 0x38,0xe);
                    CamOsMemcpy(u16MotAdj3,p1_00 + 0x3f,0xe);
                    p1 = p1_00 + 0x46;
                }
                else
                {
                    MVar9 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh1;
                    MVar8 = handle->IQAPI20.HDR.stManual.stParaAPI.u16YwtTh2;
                    CamOsMemcpy(u16NoiseLevel,handle->IQAPI20.HDR.stManual.stParaAPI.u16NoiseLevel,0x20);
                    CamOsMemcpy(u8YSrcStr,handle->IQAPI20.HDR.stManual.stParaAPI.u8YSrcStr,2);
                    MVar3 = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrPreStr;
                    MVar7 = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrStr;
                    MVar1 = handle->IQAPI20.HDR.stManual.stParaAPI.u16NrYTh1;
                    MVar2 = handle->IQAPI20.HDR.stManual.stParaAPI.u16NrYTh2;
                    CamOsMemcpy(u8NrYGain,handle->IQAPI20.HDR.stManual.stParaAPI.u8NrYGain,7);
                    CamOsMemcpy(u8NrYSft,handle->IQAPI20.HDR.stManual.stParaAPI.u8NrYSft,6);
                    MVar4 = handle->IQAPI20.HDR.stManual.stParaAPI.u8NrKernelStr;
                    CamOsMemcpy(u8NrKernelStrWei,handle->IQAPI20.HDR.stManual.stParaAPI.u8NrKernelStrWei, 0x20);
                    CamOsMemcpy(u8MotAdjSft1,handle->IQAPI20.HDR.stManual.stParaAPI.u8MotAdjSft1,6);
                    CamOsMemcpy(u8MoLuBlendSft,handle->IQAPI20.HDR.stManual.stParaAPI.u8MoLuBlendSft,6);
                    CamOsMemcpy(u16MotAdj1,handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj1,0xe);
                    CamOsMemcpy(u16MotAdj2,handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj2,0xe);
                    CamOsMemcpy(u16MotAdj3,handle->IQAPI20.HDR.stManual.stParaAPI.u16MotAdj3,0xe);
                    p1 = handle->IQAPI20.HDR.stManual.stParaAPI.u16MoLuBlendY;
                }
                p1_00 = p1_00 + 0x4f;
                CamOsMemcpy(u16MoLuBlendY,p1,0xe);
                *(MI_U16 *)(p0 + -6) = MVar9;
                *(MI_U16 *)(p0 + -4) = MVar8;
                CamOsMemcpy(p0,u16NoiseLevel,0x20);
                p0[0xd2] = MVar7;
                p0[0xd3] = MVar3;
                p0[-0x37] = u8YSrcStr[0];
                *(MI_U16 *)(p0 + 0x88) = MVar1;
                p0[-0x36] = u8YSrcStr[1];
                *(MI_U16 *)(p0 + 0x8a) = MVar2;
                CamOsMemcpy(p0 + 0xda,u8NrYGain,7);
                CamOsMemcpy(p0 + 0xd4,u8NrYSft,6);
                p0[0xee] = MVar4;
                CamOsMemcpy(p0 + 0xef,u8NrKernelStrWei,0x20);
                CamOsMemcpy(p0 + 0xbd,u8MotAdjSft1,6);
                CamOsMemcpy(p0 + 0x8e,u8MoLuBlendSft,6);
                CamOsMemcpy(p0 + 0xc3,u16MotAdj1,0xe);
                CamOsMemcpy(p0 + 0x26,u16MotAdj2,0xe);
                CamOsMemcpy(p0 + 0x3a,u16MotAdj3,0xe);
                CamOsMemcpy(p0 + 0x94,u16MoLuBlendY,0xe);
                ((IQ_HDR_CFG *)(p0 + -0x43))->data[0] = 1;
                p0 = p0 + 0x154;
            } while (handle->iq_api20.IQ_DPC[0].data + 0x43 != p0);
        }
        MVar5 = 0;
    }
    return MVar5;
}

MS_S32 IQ_API20_SET_HDR_EX(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    int iVar2;
    MS_U8 *p0;
    MI_U8 *p1;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if ((handle->IQAPI20.BYPASS.BypassCHK[0x1a] == 1) || (handle->IQAPI20.HDR.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
                hal_IQ_API20_SET_ALL(handle,26,0xff);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_HDR,handle->iq.IQ_HDR,0x1540);
        if (handle->IQAPI20.BYPASS.BypassCHK[0x1a] == 1)
        {
            for (iVar2 = 0; iVar2 < 16; iVar2++)
                handle->iq_api20.IQ_HDR[iVar2].data[0] = 0;
        }
        else if (handle->IQAPI20.HDR_EX.bEnable == E_SS_IQ_TRUE)
        {
            p0 = handle->iq_api20.IQ_HDR[0].data + 99;
            p1 = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotAdjSft2;
            do
            {
                p0[-0x5c] = (MS_U8)handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDbgEn;
                p0[-0x52] = (MS_U8)handle->IQAPI20.HDR_EX.stManual.stParaAPI.bDynRatioEn;
                p0[0xb1] = (MS_U8)handle->IQAPI20.HDR_EX.stManual.stParaAPI.bNrEn;
                *(MI_U16 *)(p0 + -0x5b) = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u16SensorExpRatio;
                p0[-0x53] = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel;
                p0[-0x29] = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8YSrcSel;
                p0[-0x27] = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel;
                p0[-0x28] = handle->IQAPI20.HDR_EX.stManual.stParaAPI.u8MotMaxVal;
                CamOsMemcpy(p0,p1,6);
                CamOsMemcpy(p0 + 0x14,p1,6);
                ((IQ_HDR_CFG *)(p0 + -99))->data[0] = 1;
                p0 = p0 + 0x154;
            } while (p0 != handle->iq_api20.IQ_DPC[0].data + 99);
        }
        MVar1 = 0;
    }
    return MVar1;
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
    short sVar1;
    MI_U8 MVar2;
    MS_S32 MVar3;
    u32 uVar4;
    MI_U8 *p1;
    MI_U8 *pMVar5;
    MI_ISP_IQ_Bool_e MVar6;
    MS_U8 *p0;
    int iVar7;
    u32 uVar8;
    MI_U8 *pMVar9;
    u8 bVar10;
    u32 uVar11;
    MI_BOOL bVar12;
    MI_BOOL bVar13;
    MI_U16 *local_3c;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar3 = -1;
    }
    else if ((handle->IQAPI20.BYPASS.BypassCHK[0x25] == 1) || (MVar6 = handle->IQAPI20.ALSC.bEnable, MVar6 == E_SS_IQ_FALSE))
    {
        MVar3 = 0;
        handle->iq_api20.IQ_ALSC[0].data[0] = 0;
        handle->iq_api20.IQ_ALSC[1].data[0] = 0;
        handle->iq_api20.IQ_ALSC[2].data[0] = 0;
    }
    else
    {
        if (MVar6 == E_SS_IQ_TRUE)
        {
            MVar2 = handle->IQAPI20.ALSC.u8GridY;
            handle->uALSCTblW = handle->IQAPI20.ALSC.u8GridX;
            handle->uALSCTblH = MVar2;
            p1 = handle->IQAPI20.ALSC.u8DeltaLutX;
            if ((handle->IQAPI20.ALSC.bDeltaModeAdvEn == E_SS_IQ_FALSE) && (*(u8 *)((char *)&sVar1 + 0) = handle->IQAPI20.ALSC.u8GridX, *(u8 *)((char *)&sVar1 + 1) = handle->IQAPI20.ALSC.u8GridY , sVar1 == 0x111b))
            {
                MVar2 = handle->IQAPI20.ALSC.u8DeltaMode;
                uVar8 = 0;
                uVar11 = 0;
                pMVar5 = p1;
                do
                {
                    uVar4 = uVar11 & 0xff;
                    if (0xc < uVar11)
                    {
                        uVar8 = (uVar8 - 1) & 0xff;
                        *pMVar5 = p1[uVar8];
                        goto LAB_60043ad4;
                    }
                    switch (MVar2)
                    {
                        case 1:
                            if (1 < uVar4)
                            {
                                if (uVar4 == 0xc)
                                {
                                    handle->IQAPI20.ALSC.u8DeltaLutX[0xc] = '\b';
                                    goto LAB_60043ad0;
                                }
                                break;
                            }
                            goto LAB_60043ac4;
                        case 2:
                            if (uVar4 < 4)
                                goto LAB_60043ac4;
                        LAB_60043b26:
                            bVar13 = 9 < uVar4;
                            bVar12 = uVar4 == 10;
                            goto LAB_60043b28;
                        case 3:
                            bVar13 = 4 < uVar4;
                            bVar12 = uVar4 == 5;
                            goto LAB_60043b30;
                        case 4:
                            if (uVar4 < 8)
                                goto LAB_60043ac4;
                            if (uVar4 == 8)
                            {
                                handle->IQAPI20.ALSC.u8DeltaLutX[8] = 4;
                                goto LAB_60043ad0;
                            }
                            goto LAB_60043b3e;
                        case 5:
                            if (uVar4 < 2)
                                goto LAB_60043b4e;
                            if (uVar4 != 2)
                                goto LAB_60043b26;
                            handle->IQAPI20.ALSC.u8DeltaLutX[2] = (MI_U8)uVar11;
                            goto LAB_60043ad0;
                        case 6:
                            if (uVar4 < 2)
                                goto LAB_60043b4e;
                            bVar13 = 3 < uVar4;
                            bVar12 = uVar4 == 4;
                        LAB_60043b30:
                            if (!bVar13 || bVar12)
                            {
                            LAB_60043ac4:
                                *pMVar5 = 2;
                            }
                            else
                            {
                            LAB_60043b32:
                                bVar13 = 8 < uVar4;
                                bVar12 = uVar4 == 9;
                            LAB_60043b28:
                                if (!bVar13 || bVar12)
                                    break;
                            LAB_60043b3e:
                                *pMVar5 = '\b';
                            }
                            goto LAB_60043ad0;
                        case '\a':
                            if (1 < uVar4)
                            {
                                bVar13 = 5 < uVar4;
                                bVar12 = uVar4 == 6;
                            LAB_60043b6a:
                                if (bVar13 && !bVar12)
                                {
                                    bVar13 = 7 < uVar4;
                                    bVar12 = uVar4 == 8;
                                    goto LAB_60043b28;
                                }
                                goto LAB_60043ac4;
                            }
                            goto LAB_60043b4e;
                        case '\b':
                            if (3 < uVar4)
                            {
                                bVar13 = 4 < uVar4;
                                bVar12 = uVar4 == 5;
                                goto LAB_60043b6a;
                            }
                            goto LAB_60043b4e;
                        case '\t':
                            if (uVar4 < 4)
                                goto LAB_60043b4e;
                            goto LAB_60043b32;
                        case '\n':
                            if (5 < uVar4)
                            {
                                if (uVar4 == 6)
                                {
                                LAB_60043b86:
                                    handle->IQAPI20.ALSC.u8DeltaLutX[6] = 2;
                                }
                                else
                                {
                                    if (uVar4 != 7)
                                        goto LAB_60043b3e;
                                    handle->IQAPI20.ALSC.u8DeltaLutX[7] = 4;
                                }
                                goto LAB_60043ad0;
                            }
                        LAB_60043b4e:
                            *pMVar5 = 1;
                            goto LAB_60043ad0;
                        case '\v':
                            if (uVar4 < 6)
                                goto LAB_60043b4e;
                            if (uVar4 == 6)
                                goto LAB_60043b86;
                            if (9 < uVar4)
                                goto LAB_60043ba2;
                            break;
                        case '\f':
                            if (uVar4 < 8)
                                goto LAB_60043b4e;
                            if (uVar4 != 8)
                            {
                            LAB_60043ba2:
                                if (uVar4 != 0xc)
                                    goto LAB_60043b3e;
                                handle->IQAPI20.ALSC.u8DeltaLutX[0xc] = 16;
                                goto LAB_60043ad0;
                            }
                            break;
                        case '\r':
                            if (uVar4 < 8)
                                goto LAB_60043b4e;
                            if (uVar4 < 0xb)
                                break;
                            goto LAB_60043bbe;
                        case 14:
                            bVar13 = 6 < uVar4;
                            bVar12 = uVar4 == 7;
                            goto LAB_60043bc6;
                        case 15:
                            bVar13 = 7 < uVar4;
                            bVar12 = uVar4 == 8;
                        LAB_60043bc6:
                            if (!bVar13 || bVar12)
                                goto LAB_60043b4e;
                            if (uVar4 != 10)
                            {
                                if (10 < uVar4)
                                {
                                LAB_60043bbe:
                                    *pMVar5 = 16;
                                    goto LAB_60043ad0;
                                }
                                goto LAB_60043ac4;
                            }
                            handle->IQAPI20.ALSC.u8DeltaLutX[10] = '\b';
                            goto LAB_60043ad0;
                    }
                    *pMVar5 = 4;
                LAB_60043ad0:
                    uVar8 = (uVar8 + 1) & 0xff;
                LAB_60043ad4:
                    uVar11 = uVar11 + 1;
                    pMVar5 = pMVar5 + 1;
                } while (uVar11 != 0x1a);
                pMVar9 = handle->IQAPI20.ALSC.u8DeltaLutY;
                MVar2 = handle->IQAPI20.ALSC.u8DeltaMode;
                uVar11 = 0;
                uVar8 = 0;
                pMVar5 = pMVar9;
                do
                {
                    uVar4 = uVar8 & 0xff;
                    if (7 < uVar8)
                    {
                        uVar11 = (uVar11 - 1) & 0xff;
                        *pMVar5 = pMVar9[uVar11];
                        goto LAB_60043bfc;
                    }
                    switch (MVar2)
                    {
                        default:
                            goto LAB_60043c62;
                        case 2:
                        case 3:
                            if (uVar4 < 2)
                                goto LAB_60043bea;
                            if (uVar4 == 7)
                            {
                                handle->IQAPI20.ALSC.u8DeltaLutY[7] = '\b';
                                break;
                            }
                            goto LAB_60043c62;
                        case 4:
                        case 5:
                            if (uVar4 < 4)
                                goto LAB_60043bea;
                        LAB_60043c10:
                            if (5 < uVar4)
                            {
                            LAB_60043c14:
                                *pMVar5 = '\b';
                                break;
                            }
                            goto LAB_60043c62;
                        case 6:
                        case '\a':
                            if (uVar4 < 2)
                            {
                            LAB_60043c1c:
                                *pMVar5 = 1;
                            }
                            else
                            {
                                if (uVar4 != 2)
                                    goto LAB_60043c10;
                                handle->IQAPI20.ALSC.u8DeltaLutY[2] = (MI_U8)uVar8;
                            }
                            break;
                        case '\b':
                        case '\t':
                            if (uVar4 < 2)
                                goto LAB_60043c1c;
                            if (4 < uVar4)
                                goto LAB_60043c14;
                        LAB_60043bea:
                            *pMVar5 = 2;
                            break;
                        case '\n':
                        case '\v':
                            if (uVar4 < 4)
                                goto LAB_60043c1c;
                            if (uVar4 != 4)
                                goto LAB_60043c14;
                            handle->IQAPI20.ALSC.u8DeltaLutY[4] = (MI_U8)uVar8;
                            break;
                        case '\f':
                        case '\r':
                            if (uVar4 < 4)
                                goto LAB_60043c1c;
                            if (uVar4 == 7)
                            {
                            LAB_60043c4a:
                                handle->IQAPI20.ALSC.u8DeltaLutY[7] = 16;
                                break;
                            }
                        LAB_60043c62:
                            *pMVar5 = 4;
                            break;
                        case 14:
                        case 15:
                            if (uVar4 < 4)
                                goto LAB_60043c1c;
                            if (uVar4 < 6)
                                goto LAB_60043bea;
                            if (uVar4 == 7)
                                goto LAB_60043c4a;
                            handle->IQAPI20.ALSC.u8DeltaLutY[6] = '\b';
                    }
                    uVar11 = (uVar11 + 1) & 0xff;
                LAB_60043bfc:
                    uVar8 = uVar8 + 1;
                    pMVar5 = pMVar5 + 1;
                } while (uVar8 != 0x10);
            }
            p0 = handle->iq_api20.IQ_ALSC[0].data + 0xe;
            iVar7 = 0;
            local_3c = handle->IQAPI20.ALSC.u16CCTthr;
            do
            {
                p0[-7] = handle->IQAPI20.ALSC.u8GridX + 0xff;
                p0[-6] = handle->IQAPI20.ALSC.u8GridY + 0xff;
                *(MI_U16 *)(p0 + 0x34) = *local_3c;
                CamOsMemcpy(p0,p1,0x1a);
                CamOsMemcpy(p0 + 0x1a,handle->IQAPI20.ALSC.u8DeltaLutY,0x1a);
                for (bVar10 = 0; uVar8 = (u32)bVar10, uVar8 < handle->uALSCTblH; bVar10 = bVar10 + 1)
                {
                    CamOsMemcpy(handle->iq_api20.IQ_ALSC[iVar7].data + uVar8 * handle->uALSCTblW * 2 + 0x44, handle->IQAPI20.ALSC.u16TableR[iVar7] + uVar8 * 0x1b, (u32)handle->uALSCTblW << 1);
                    CamOsMemcpy(handle->iq_api20.IQ_ALSC[iVar7].data + uVar8 * handle->uALSCTblW * 2 + 0x3da ,handle->IQAPI20.ALSC.u16TableG[iVar7] + uVar8 * 0x1b, (u32)handle->uALSCTblW << 1);
                    CamOsMemcpy(handle->iq_api20.IQ_ALSC[iVar7].data + uVar8 * handle->uALSCTblW * 2 + 0x770 ,handle->IQAPI20.ALSC.u16TableB[iVar7] + uVar8 * 0x1b, (u32)handle->uALSCTblW << 1);
                }
                iVar7 = iVar7 + 1;
                ((IQ_ALSC_CFG *)(p0 + -0xe))->data[0] = 1;
                p0 = p0 + 0xb08;
                local_3c = local_3c + 1;
            } while (iVar7 != 3);
        }
        MVar3 = 0;
    }
    return MVar3;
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
    MS_S32 MVar1;
    MI_S16 *p1;
    int iVar2;
    MS_U8 *pMVar3;
    int iVar4;
    MS_U8 *pMVar5;
    MI_S16 *pMVar6;
    int iVar7;
    MS_S16 s16Dummy2[256];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        pMVar5 = handle->iq_api20.IQ_WDRLOC[0].data + 0x9c;
        if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE)
        {
            pMVar6 = handle->IQAPI20.DUMMY.stAuto.stParaAPI[0].s16Dummy2;
            iVar7 = 0;
            do
            {
                p1 = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2;
                if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO)
                    p1 = pMVar6;
                CamOsMemcpy(s16Dummy2,p1,0x200);
                pMVar3 = pMVar5 + iVar7;
                iVar4 = 0;
                do
                {
                    iVar4 = iVar4 + 1;
                    iVar2 = (int)s16Dummy2[iVar4];
                    if (iVar2 < 0)
                    {
                        pMVar3[0] = 0;
                        pMVar3[1] = 1;
                    }
                    else
                    {
                        if (iVar2 == 0)
                        {
                            iVar2 = 1;
                        }
                        else if (0xff < iVar2)
                            iVar2 = 0x100;
                        iVar2 = ((int)(0x1000) / (int)(iVar2));
                        if (0xffe < iVar2)
                            iVar2 = 0xfff;
                        *(short *)pMVar3 = (short)iVar2;
                    }
                    pMVar3 = pMVar3 + 2;
                } while (iVar4 != 3);
                iVar7 = iVar7 + 0x407;
                pMVar6 = pMVar6 + 0x302;
            } while (iVar7 != 0x4070);
        }
        else
        {
            do
            {
                pMVar5[0] = 0;
                pMVar5[1] = 1;
                pMVar5[2] = 0;
                pMVar5[3] = 1;
                pMVar5[4] = 0;
                pMVar5[5] = 1;
                pMVar5 = pMVar5 + 0x407;
            } while (pMVar5 != handle->iq_api20.IQ_SpikeNR[2].data + 0x1e);
        }
        (*handle->pIQ_IQTrigger)(handle,4,21);
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_DUMMY_EX(iq_handle_t *handle, MS_U8 isoind)
{
    short sVar1;
    u8 bVar2;
    u8 bVar3;
    MS_S32 *pMVar4;
    MS_S32 *pMVar5;
    MS_S32 MVar6;
    int iVar7;
    MS_U8 *pMVar8;
    MS_U8 MVar10;
    int iVar11;
    u32 uVar12;
    IQ_LOG_MODE IVar13;
    short *psVar14;
    int iVar15;
    MS_S16 s16DummyEx2[256];
    MS_U8 *pMVar9;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)
        {
            CamOsMemcpy(s16DummyEx2,handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx2,0x200);
            iVar11 = (int)handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4;
            if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[3] != -1)
                handle->bIsRetrigger = 1;
            uVar12 = (u32)s16DummyEx2[0x1f];
            bVar2 = (u8)s16DummyEx2[0x1f] & 1;
            iVar7 = 0;
            do
            {
                if (s16DummyEx2[0x1e] == -1)
                {
                    pMVar9 = handle->doIPbyBV;
                    do
                    {
                        pMVar8 = pMVar9 + 1;
                        *pMVar9 = 0;
                        pMVar9 = pMVar8;
                    } while (((u8 *)handle + 0x68986) != pMVar8);
                    iVar7 = 0x42;
                }
                else
                {
                    handle->doIPbyBV[0x1f] = bVar2;
                    handle->doIPbyBV[0x39] = bVar2;
                    handle->doIPbyBV[0x15] = (MS_U8)((uVar12 & 0xf) >> 3);
                    bVar3 = (u8)((uVar12 << 0x1e) >> 0x1f);
                    handle->doIPbyBV[0x10] = bVar3;
                    handle->doIPbyBV[0x16] = bVar3;
                    handle->doIPbyBV[0x1b] = (MS_U8)((uVar12 & 0x1f) >> 4);
                    handle->doIPbyBV[0x23] = bVar3;
                    sVar1 = s16DummyEx2[iVar7 + 0x21];
                    handle->doIPbyBV[2] = bVar3;
                    handle->doIPbyBV[0x1e] = bVar3;
                    handle->doIPbyBV[0x20] = bVar3;
                    handle->doIPbyBV[0x24] = bVar3;
                    bVar3 = (u8)((uVar12 << 0x1d) >> 0x1f);
                    handle->doIPbyBV[0x2c] = bVar3;
                    handle->doIPbyBV[0x2f] = bVar3;
                    handle->iq.BvTbl[iVar7] = sVar1 * 100;
                }
                iVar7 = iVar7 + 1;
            } while (iVar7 < 0x10);
            if ((s16DummyEx2[0] == -1) || (s16DummyEx2[0] < 0))
            {
                MVar10 = 0;
            }
            else
            {
                if (0 < s16DummyEx2[0])
                    s16DummyEx2[0] = 1;
                MVar10 = (MS_U8)s16DummyEx2[0];
            }
            handle->uNEHdrIsoIndexEn = MVar10;
            IVar13 = (IQ_LOG_MODE)s16DummyEx2[1];
            if (IVar13 == ~IQ_LOG_MODE_DISABLE)
            {
                IVar13 = IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
            }
            else if ((int)IVar13 < 0)
            {
                IVar13 = IQ_LOG_MODE_DISABLE;
            }
            else if (2 < (int)IVar13)
                IVar13 = IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
            handle->uLogOutputMode = IVar13;
            if (s16DummyEx2[2] == -1)
            {
                s16DummyEx2[2] = 0x10;
            }
            else
            {
                if (0x3f < s16DummyEx2[2])
                    s16DummyEx2[2] = 0x40;
                if (s16DummyEx2[2] < 1)
                    s16DummyEx2[2] = 1;
            }
            handle->u2LogOutputRatioBase = s16DummyEx2[2];
            if ((s16DummyEx2[3] == -1) || (s16DummyEx2[3] < 0))
            {
                MVar10 = 0;
            }
            else
            {
                if (0 < s16DummyEx2[3])
                    s16DummyEx2[3] = 1;
                MVar10 = (MS_U8)s16DummyEx2[3];
            }
            handle->uEnLogDebugMsg = MVar10;
            if ((s16DummyEx2[4] == -1) || (s16DummyEx2[4] < 0))
            {
                MVar10 = 0;
            }
            else
            {
                if (0 < s16DummyEx2[4])
                    s16DummyEx2[4] = 1;
                MVar10 = (MS_U8)s16DummyEx2[4];
            }
            handle->uEnInsideWDRCurve2 = MVar10;
            if (s16DummyEx2[5] == -1)
            {
                CamOsMemcpy(handle->D3DPercentLUT,handle->D3DPercentLUTInit,0x40);
            }
            else
            {
                pMVar4 = handle->D3DPercentLUT;
                psVar14 = s16DummyEx2 + 6;
                do
                {
                    pMVar5 = pMVar4 + 1;
                    *pMVar4 = (int)*psVar14;
                    pMVar4 = pMVar5;
                    psVar14 = psVar14 + 1;
                } while (&handle->AwbStableRGain != (MS_U16 *)pMVar5);
            }
            if ((s16DummyEx2[0x16] == -1) || (s16DummyEx2[0x16] < 0))
            {
                MVar10 = 0;
            }
            else
            {
                if (0 < s16DummyEx2[0x16])
                    s16DummyEx2[0x16] = 1;
                MVar10 = (MS_U8)s16DummyEx2[0x16];
            }
            handle->uEnWBGCheckTNRReconverge = MVar10;
            if (s16DummyEx2[0x17] == -1)
            {
                MVar10 = 3;
            }
            else if (s16DummyEx2[0x17] < 0)
            {
                MVar10 = 0;
            }
            else
            {
                if (0xfe < s16DummyEx2[0x17])
                    s16DummyEx2[0x17] = 0xff;
                MVar10 = (MS_U8)s16DummyEx2[0x17];
            }
            handle->D3DCounterThr = MVar10;
            iVar7 = 0x10;
            do
            {
                iVar15 = iVar11;
                if (iVar11 == 1)
                    iVar15 = iVar7 * -0x407;
                if (iVar11 == 1)
                    handle->iq_api20.IQ_SpikeNR[0].data[iVar15 + 0x1c] = 0xff;
                iVar7 = iVar7 + -1;
            } while (iVar7 != 0);
        }
        else
        {
            handle->uLogOutputMode = IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
            handle->uEnLogDebugMsg = 0;
            handle->uNEHdrIsoIndexEn = 0;
            handle->u2LogOutputRatioBase = 0x10;
            handle->uEnInsideWDRCurve2 = 0;
            CamOsMemcpy(handle->D3DPercentLUT,handle->D3DPercentLUTInit,0x40);
            handle->uEnWBGCheckTNRReconverge = 0;
            handle->D3DCounterThr = 3;
        }
        IQ_API20_SET_WDR_LTM(handle,isoind);
        (*handle->pIQ_IQTrigger)(handle,4,15);
        (*handle->pIQ_IQTrigger)(handle,4,21);
        MVar6 = 0;
    }
    return MVar6;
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
    MI_ISP_IQ_DobcParam_t *pMVar1;
    MS_S32 MVar2;
    ISP_CALI_HEADER *pIVar3;
    MI_ISP_IQ_DobcAutoAttr_t *pMVar4;
    ISP_CALI_HEADER *pHeader = pData;

    if ((s8)pHeader->u4Version == 3)
    {
        iq_handle->IQAPI20.DOBC.bEnable = E_SS_IQ_TRUE;
        iq_handle->IQAPI20.DOBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
        pIVar3 = pHeader;
        pMVar4 = &iq_handle->IQAPI20.DOBC.stAuto;
        do
        {
            pMVar1 = pMVar4->stParaAPI;
            pMVar4->stParaAPI[0].u16ValR = (MI_U16)pIVar3[2].u4Rsvd[0];
            pMVar4->stParaAPI[0].u16ValGr = *(MI_U16 *)((int)pIVar3[2].u4Rsvd + 2);
            pMVar4->stParaAPI[0].u16ValGb = (MI_U16)pIVar3[2].u4Rsvd[1];
            pMVar4->stParaAPI[0].u16ValB = *(MI_U16 *)((int)pIVar3[2].u4Rsvd + 6);
            pIVar3 = (ISP_CALI_HEADER *)&pIVar3->u4CheckSum;
            pMVar4 = (MI_ISP_IQ_DobcAutoAttr_t *)(pMVar1 + 1);
        } while ((MI_ISP_IQ_DobcAutoAttr_t *)(pMVar1 + 1) != (MI_ISP_IQ_DobcAutoAttr_t *)&iq_handle->IQAPI20.DOBC.stManual);
        iq_handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValR = (MI_U16)pHeader[2].u4Rsvd[0];
        iq_handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValGr = *(MI_U16 *)((int)pHeader[2].u4Rsvd + 2);
        iq_handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValGb = (MI_U16)pHeader[2].u4Rsvd[1];
        iq_handle->IQAPI20.DOBC.stManual.stParaAPI.u16ValB = *(MI_U16 *)((int)pHeader[2].u4Rsvd + 6);
        MVar2 = IQ_API20_SET_DOBC(iq_handle,(MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[0x40] = 1;
    }
    else
        MVar2 = -1;
    return MVar2;
}

int pIQ_Cali_ALSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    u16 *puVar1;
    u8 bVar2;
    u8 bVar3;
    u16 uVar4;
    u16 uVar5;
    MS_U16 MVar6;
    u16 uVar7;
    u16 uVar8;
    u16 uVar9;
    u16 uVar10;
    u16 uVar11;
    u16 uVar12;
    u16 uVar13;
    u16 uVar14;
    void *p0;
    void *pvVar15;
    ISP_CALI_HEADER *pHeader = pData;

    MI_U16(*p0_00) [459];
    void **ppvVar16;
    u32 uVar17;
    MS_S32 MVar18;
    ISP_CALI_HEADER *p1;
    MI_ISP_IQ_Bool_e v0;
    u16 *puVar19;
    void *p1_00;
    int iVar20;
    u32 uVar21;
    u8 *pbVar22;
    int iVar23;
    u32 p0_01;
    u32 b;
    MI_U16 *pMVar24;
    MI_U16 *pMVar25;
    int iVar26;
    u32 uVar27;
    MI_U16 *pMVar28;
    IqInput_t *pIVar29;
    u32 uVar30;
    u8 bVar31;
    int iVar32;
    MI_U16(*p0_02) [459];
    int iVar33;
    u8 bVar34;
    MS_U32 w;
    MI_U8 *p0_03;
    u32 uVar35;
    MI_U8 *p0_04;
    MS_U8 MVar36;
    u8 *local_8c;
    u32 local_84;
    u32 local_7c;
    MI_U16 *local_78;
    MI_U16 *local_74;
    u16 *local_68;
    MS_U16 idx_alsc_rel_cctthr [3];
    MS_U16 idx_alsc_rel_cctthr_map [3];
    MS_U8 idx_result [3];
    MS_U8 idx_alsc_rel [3];
    MS_U8 flag [3];
    if ((s8)pHeader->u4Version != 5)
        return -1;
    idx_result[2] = 0;
    idx_alsc_rel_cctthr[0] = 0;
    idx_alsc_rel_cctthr_map[0] = 0;
    idx_result[0] = 0;
    idx_result[1] = 0;
    idx_alsc_rel[0] = 0;
    idx_alsc_rel[1] = 1;
    flag[0] = 0;
    flag[1] = 0;
    idx_alsc_rel[2] = 2;
    flag[2] = 0;
    idx_alsc_rel_cctthr[2] = 2;
    idx_alsc_rel_cctthr_map[2] = 2;
    idx_alsc_rel_cctthr[1] = 1;
    idx_alsc_rel_cctthr_map[1] = 1;
    p0 = CamOsMemCalloc(1,0x1c);
    uVar27 = pHeader->u4Rsvd[0];
    p0_01 = uVar27 & 0xff;
    uVar4 = (u16)pHeader->u4Rsvd[1];
    uVar21 = pHeader->u4Rsvd[1] & 0xff;
    b = (pHeader->u4Rsvd[1] & 0xffff) >> 8;
    w = b * uVar21;
    uVar17 = b;
    if (b < uVar21)
        uVar17 = uVar21;
    if (uVar21 < 0x1c)
    {
        iVar32 = -1;
        if (p0_01 < 4)
            iVar32 = 0;
    }
    else
        iVar32 = -1;
    uVar35 = 0;
    if (0x11 < b)
        iVar32 = -1;
    if (w == 0)
        iVar32 = -1;
    pvVar15 = CamOsMemCalloc(p0_01,0x34);
    *(void **)((int)p0 + 0x14) = pvVar15;
    pvVar15 = CamOsMemCalloc(p0_01,0x10);
    *(void **)((int)p0 + 0x18) = pvVar15;
    for (; (uVar35 & 0xff) < p0_01; uVar35 = uVar35 + 1)
    {
        iVar33 = *(int *)((int)p0 + 0x18);
        ppvVar16 = Callocate2dArray(3,w,2);
        *(void ***)(iVar33 + uVar35 * 0x10 + 4) = ppvVar16;
        iVar33 = *(int *)((int)p0 + 0x18);
        pvVar15 = CamOsMemCalloc(uVar17,1);
        *(void **)(iVar33 + uVar35 * 0x10 + 8) = pvVar15;
        iVar33 = *(int *)((int)p0 + 0x18);
        pvVar15 = CamOsMemCalloc(uVar17,1);
        *(void **)(uVar35 * 0x10 + iVar33 + 0xc) = pvVar15;
    }
    CamOsMemcpy(p0,pHeader,0x14);
    p1 = pHeader + 1;
    for (uVar35 = 0; (uVar35 & 0xff) < p0_01; uVar35 = uVar35 + 1)
    {
        CamOsMemcpy((void *)(uVar35 * 0x34 + *(int *)((int)p0 + 0x14)),p1,0x34);
        p1 = (ISP_CALI_HEADER *)p1[2].u4Rsvd;
    }
    uVar35 = w * 6;
    pvVar15 = (void *)((int)pHeader + (uVar27 & 0xff) * 0x34 + 0x18);
    for (uVar27 = 0; (uVar27 & 0xff) < p0_01; uVar27 = uVar27 + 1)
    {
        iVar33 = uVar27 * 0x10;
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + uVar27 * 0x10),(void *)((int)pvVar15 + -4),1);
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar33 + 2),(void *)((int)pvVar15 + -2),2);
        CamOsMemcpy((void *)**(u32 **)(*(int *)((int)p0 + 0x18) + iVar33 + 4),pvVar15,uVar35);
        CamOsMemcpy(*(void **)(*(int *)((int)p0 + 0x18) + iVar33 + 8),(void *)(uVar35 + (int)pvVar15), uVar17);
        p1_00 = (void *)(uVar35 + uVar17 + (int)pvVar15);
        pvVar15 = (void *)((int)pvVar15 + uVar35 + uVar17 * 2 + 4);
        CamOsMemcpy(*(void **)(iVar33 + *(int *)((int)p0 + 0x18) + 0xc),p1_00,uVar17);
    }
    uVar35 = 0;
    for (uVar27 = 0; (uVar27 & 0xff) < p0_01; uVar27 = uVar27 + 1)
    {
        uVar30 = (int)(u32)*(u8 *)(*(int *)((int)p0 + 0x18) + uVar27 * 0x10) >> (uVar27 & 0xff) & 1;
        flag[uVar27] = (MS_U8)uVar30;
        uVar35 = (uVar35 + uVar30) & 0xff;
    }
    if (uVar35 - 1 < 3)
    {
        if (uVar35 == 1)
        {
            MVar36 = flag[1] == 1;
            if (flag[2] == 1)
            {
                MVar36 = 2;
            }
            else if (!(MI_BOOL)MVar36 && flag[0] != 1)
                goto LAB_6004400c;
            idx_result[1] = MVar36;
            idx_result[0] = MVar36;
            idx_result[2] = MVar36;
            goto LAB_6004400c;
        }
        if (uVar35 != 2)
            goto LAB_600442bc;
        if (flag[0] == 0)
        {
            idx_result[0] = 1;
            idx_result[1] = 0;
        }
        if (flag[1] == 0)
        {
            MVar36 = 2;
        }
        else
            MVar36 = 1;
        idx_result[1] = MVar36;
        if (flag[2] == 0)
        {
            idx_result[2] = 1;
            goto LAB_6004400c;
        }
    }
    else
    {
        iVar32 = -1;
    LAB_600442bc:
        idx_result[1] = 1;
    }
    idx_result[2] = 2;
LAB_6004400c:
    if (iVar32 == 0)
    {
        iq_handle->uALSCTblW = (s8)uVar4;
        iq_handle->uALSCTblH = (s8)((u16)uVar4 >> 8);
        p0_04 = iq_handle->IQAPI20.ALSC.u8DeltaLutX;
        p0_03 = iq_handle->IQAPI20.ALSC.u8DeltaLutY;
        iq_handle->IQAPI20.ALSC.bEnable = E_SS_IQ_TRUE;
        iq_handle->IQAPI20.ALSC.bDeltaModeAdvEn = E_SS_IQ_TRUE;
        iq_handle->IQAPI20.ALSC.u8GridX = (s8)uVar4;
        iq_handle->IQAPI20.ALSC.u8GridY = (s8)((u16)uVar4 >> 8);
        iq_handle->IQAPI20.ALSC.u8DeltaMode = 0;
        CamOsMemset(p0_04,0,0x1a);
        CamOsMemset(p0_03,0,0x1a);
        uVar27 = (u32)idx_result[0];
        CamOsMemcpy(p0_04,*(void **)(*(int *)((int)p0 + 0x18) + uVar27 * 0x10 + 8),uVar17);
        p0_02 = iq_handle->IQAPI20.ALSC.u16TableR;
        CamOsMemcpy(p0_03,*(void **)(uVar27 * 0x10 + *(int *)((int)p0 + 0x18) + 0xc),uVar17);
        do
        {
            CamOsMemset(p0_02,0,0x396);
            CamOsMemset(p0_02 + 3,0,0x396);
            p0_00 = p0_02 + 6;
            p0_02 = p0_02 + 1;
            CamOsMemset(p0_00,0,0x396);
        } while (p0_02 != iq_handle->IQAPI20.ALSC.u16TableG);
        v0 = iq_handle->IQAPI20.ALSC_REL.bEnable;
        if ((v0 == E_SS_IQ_TRUE) && (uVar35 == 1))
        {
            bVar34 = 2;
            idx_alsc_rel_cctthr[0] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[0];
            idx_alsc_rel_cctthr[1] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[1];
            idx_alsc_rel_cctthr[2] = iq_handle->IQAPI20.ALSC_REL.u16CCTthr[2];
            while ( 1 )
            {
                pbVar22 = idx_alsc_rel;
                bVar31 = 0;
                puVar19 = idx_alsc_rel_cctthr;
                do
                {
                    puVar1 = puVar19 + 1;
                    uVar5 = *puVar1;
                    if (uVar5 < *puVar19)
                    {
                        bVar2 = pbVar22[1];
                        bVar3 = *pbVar22;
                        *puVar1 = *puVar19;
                        *puVar19 = uVar5;
                        pbVar22[1] = bVar3;
                        *pbVar22 = bVar2;
                        MVar6 = idx_alsc_rel_cctthr_map[bVar3];
                        idx_alsc_rel_cctthr_map[bVar3] = idx_alsc_rel_cctthr_map[bVar2];
                        idx_alsc_rel_cctthr_map[bVar2] = MVar6;
                    }
                    bVar31 = bVar31 + 1;
                    pbVar22 = pbVar22 + 1;
                    puVar19 = puVar1;
                } while (bVar31 < bVar34);
                if (bVar34 == 1)
                    break;
                bVar34 = 1;
            }
            pMVar28 = iq_handle->IQAPI20.ALSC_REL.u16RGainTable;
            pMVar24 = iq_handle->IQAPI20.ALSC_REL.u16RGainTable;
            local_74 = iq_handle->IQAPI20.ALSC_REL.u16CCTthr;
            local_68 = idx_alsc_rel_cctthr_map;
            do
            {
                pMVar28 = pMVar28 + 0x80;
                iVar32 = 0;
                local_84 = 0;
                uVar5 = *local_68;
                pMVar25 = local_74 + 1;
                iq_handle->IQAPI20.ALSC.u16CCTthr[uVar5] = *local_74;
                for (; (local_84 & 0xff) < b; local_84 = local_84 + 1)
                {
                    iVar33 = iVar32 << 1;
                    local_78 = iq_handle->IQAPI20.ALSC.u16TableR[uVar5] + iVar32;
                    for (local_7c = 0; (local_7c & 0xff) < uVar21; local_7c = local_7c + 1)
                    {
                        pIVar29 = iq_handle->IqInput;
                        uVar35 = pIVar29->nCropSizeW;
                        uVar17 = ((u32)(local_7c * uVar35) / (u32)(uVar21));
                        uVar30 = pIVar29->nCropSizeH;
                        uVar27 = ((u32)(local_84 * uVar30) / (u32)(b));
                        uVar35 = (uVar17 - (uVar35 >> 1)) & 0x1ffffff;
                        uVar17 = (uVar27 - (uVar30 >> 1)) & 0x1ffffff;
                        iVar26 = (int)(uVar35 * uVar35 + uVar17 * uVar17) >> iq_handle->IQAPI20.ALSC_REL.u8Shift;
                        uVar17 = ((int)(iVar26) < 0 ? 0 : (int)(iVar26) > 0xff ? 0xff : (int)(iVar26));
                        iVar26 = (int)uVar17 >> 3;
                        uVar17 = uVar17 & 7;
                        iVar23 = iVar26 + 1;
                        iVar20 = 8 - uVar17;
                        uVar7 = iq_handle->IQAPI20.ALSC_REL.u16GGainTable[iVar26];
                        if (0x1e < iVar23)
                            iVar23 = 0x1f;
                        uVar8 = iq_handle->IQAPI20.ALSC_REL.u16GGainTable[iVar23];
                        uVar9 = iq_handle->IQAPI20.ALSC_REL.u16BGainTable[iVar26];
                        uVar10 = iq_handle->IQAPI20.ALSC_REL.u16BGainTable[iVar23];
                        uVar11 = pMVar28[iVar26 + 0x200];
                        uVar12 = pMVar28[iVar23 + 0x200];
                        uVar13 = pMVar28[iVar26 + 0x400];
                        uVar14 = pMVar28[iVar23 + 0x400];
                        iVar26 = ((int)((u32)*(u16 *) (**(int **)(*(int *)((int)p0 + 0x18) + 4) + iVar33) * (((int)(iVar20 * (u32)pMVar28[iVar26] + uVar17 * pMVar28[iVar23]) >> 3) + 0x100)) / (int)(((int)(iVar20 * (u32)pMVar24[iVar26] + pMVar24[iVar23] * uVar17) >> 3) + 0x100));
                        *local_78 = (MI_U16)iVar26;
                        iVar26 = ((int)((((int)(iVar20 * (u32)uVar11 + uVar17 * uVar12) >> 3) + 0x100) * (u32)*(u16 *) (*(int *)(*(int *)(*(int *)((int)p0 + 0x18) + 4) + 4) + iVar33)) / (int)(((int)(iVar20 * (u32)uVar7 + uVar17 * uVar8) >> 3) + 0x100));
                        local_78[0x561] = (short)iVar26;
                        puVar19 = (u16 *)(*(int *)(*(int *)(*(int *)((int)p0 + 0x18) + 4) + 8) + iVar33);
                        iVar33 = iVar33 + 2;
                        iVar26 = ((int)((((int)(iVar20 * (u32)uVar13 + uVar17 * uVar14) >> 3) + 0x100) * (u32)*puVar19) / (int)(((int)(iVar20 * (u32)uVar9 + uVar17 * uVar10) >> 3) + 0x100));
                        local_78[0xac2] = (short)iVar26;
                        local_78 = local_78 + 1;
                    }
                    iVar32 = iVar32 + uVar21;
                }
                local_74 = pMVar25;
                local_68 = local_68 + 1;
            } while (pMVar25 != pMVar24);
        }
        else
        {
            CamOsPrintf("ALSC Rel Enable = %d, idx_total = %d\n",v0,uVar35);
            iVar32 = 0;
            uVar21 = uVar21 * 2;
            pMVar28 = iq_handle->IQAPI20.ALSC.u16CCTthr;
            local_8c = idx_result;
            do
            {
                iVar26 = 0;
                iVar20 = (u32)*local_8c * 0x10;
                *pMVar28 = *(MI_U16 *)(*(int *)((int)p0 + 0x18) + (u32)*local_8c * 0x10 + 2);
                iVar33 = (int)(iq_handle->iq.IRISOTbl + -1) + 0xe + iVar32 * 2;
                for (bVar34 = 0; bVar34 < b; bVar34 = bVar34 + 1)
                {
                    CamOsMemcpy((void *)(iVar33 + 0x5ca80), (void *)(**(int **)(*(int *)((int)p0 + 0x18) + iVar20 + 4) + iVar26),uVar21);
                    CamOsMemcpy((void *)(iVar33 + 0x5d542), (void *)(*(int *)(*(int *)(*(int *)((int)p0 + 0x18) + iVar20 + 4) + 4) + iVar26),uVar21);
                    pvVar15 = (void *)(*(int *)(*(int *)(*(int *)((int)p0 + 0x18) + iVar20 + 4) + 8) + iVar26) ;
                    iVar26 = iVar26 + uVar21;
                    CamOsMemcpy((void *)(iVar33 + 0x5e004),pvVar15,uVar21);
                    iVar33 = iVar33 + 0x36;
                }
                iVar32 = iVar32 + 0x1cb;
                pMVar28 = pMVar28 + 1;
                local_8c = local_8c + 1;
            } while (iVar32 != 0x561);
        }
        MVar18 = IQ_API20_SET_ALSC(iq_handle,(MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[0x25] = 1;
    }
    else
        MVar18 = -1;
    for (uVar17 = 0; pvVar15 = *(void **)((int)p0 + 0x18), (uVar17 & 0xff) < p0_01; uVar17 = uVar17 + 1)
    {
        CamOsMemRelease(*(void **)((int)pvVar15 + uVar17 * 0x10 + 0xc));
        CamOsMemRelease(*(void **)(*(int *)((int)p0 + 0x18) + uVar17 * 0x10 + 8));
        Decallocate2dArray(*(void ***)(*(int *)((int)p0 + 0x18) + uVar17 * 0x10 + 4));
    }
    if (pvVar15 != NULL)
    {
        CamOsMemRelease(pvVar15);
        *(u32 *)((int)p0 + 0x18) = 0;
    }
    if (*(void **)((int)p0 + 0x14) != NULL)
    {
        CamOsMemRelease(*(void **)((int)p0 + 0x14));
        *(u32 *)((int)p0 + 0x14) = 0;
    }
    if (p0 != NULL)
        CamOsMemRelease(p0);
    return MVar18;
}

int pIQ_Cali_LSC_Apply(iq_handle_t *iq_handle, void *pData)
{
    MS_U32 MVar1;
    void *p0;
    void *pvVar2;
    MI_U16 *p0_00;
    void **ppvVar3;
    ISP_CALI_HEADER *p1;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    MI_U16 *p0_01;
    u32 p0_02;
    int iVar7;
    u32 uVar8;
    MI_U16 *pMVar9;
    int iVar10;
    MS_U8 MVar11;
    MS_U8 idx_result[3];
    MS_U8 flag[3];
    ISP_CALI_HEADER *pHeader = pData;

    if ((s8)pHeader->u4Version != 5)
        return -1;
    idx_result[2] = 0;
    flag[2] = 0;
    idx_result[0] = 0;
    idx_result[1] = 0;
    flag[0] = 0;
    flag[1] = 0;
    p0 = CamOsMemCalloc(1,0x1c);
    p0_02 = (u32)(u8)pHeader->u4Rsvd[0];
    uVar8 = pHeader->u4Rsvd[1] & 0xff;
    uVar4 = (pHeader->u4Rsvd[1] & 0xffffff) >> 0x10;
    if (uVar8 - 1 < 0x20)
    {
        iVar7 = -1;
        if (p0_02 < 4)
            iVar7 = 0;
    }
    else
        iVar7 = -1;
    pvVar2 = CamOsMemCalloc(p0_02,0x3c);
    *(void **)((int)p0 + 0x14) = pvVar2;
    pvVar2 = CamOsMemCalloc(p0_02,0x10);
    *(void **)((int)p0 + 0x18) = pvVar2;
    for (uVar5 = 0; (uVar5 & 0xff) < p0_02; uVar5 = uVar5 + 1)
    {
        iVar6 = *(int *)((int)p0 + 0x18);
        ppvVar3 = Callocate2dArray(3,uVar8,2);
        *(void ***)(iVar6 + uVar5 * 0x10 + 0xc) = ppvVar3;
    }
    CamOsMemcpy(p0,pHeader,0x14);
    p1 = pHeader + 1;
    for (uVar5 = 0; (uVar5 & 0xff) < p0_02; uVar5 = uVar5 + 1)
    {
        CamOsMemcpy((void *)(uVar5 * 0x3c + *(int *)((int)p0 + 0x14)),p1,0x3c);
        p1 = p1 + 3;
    }
    iVar6 = p0_02 * 0x3c + 0x14;
    for (uVar5 = 0; (uVar5 & 0xff) < p0_02; uVar5 = uVar5 + 1)
    {
        iVar10 = uVar5 * 0x10;
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + uVar5 * 0x10), (void *)((int)pHeader->u4Rsvd + iVar6 + -0xc),1);
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar10 + 1), (void *)((int)pHeader->u4Rsvd + iVar6 + -0xb),1);
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar10 + 2), (void *)((int)pHeader->u4Rsvd + iVar6 + -10),1);
        if (uVar4 == 1)
        {
            iVar6 = iVar6 + 4;
        }
        else
            iVar6 = iVar6 + 3;
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar10 + 4), (void *)((int)pHeader->u4Rsvd + iVar6 + -0xc),2);
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar10 + 6), (void *)((int)pHeader->u4Rsvd + iVar6 + -10),2);
        CamOsMemcpy((void *)(*(int *)((int)p0 + 0x18) + iVar10 + 8), (void *)((int)pHeader->u4Rsvd + iVar6 + -8),2);
        CamOsMemcpy((void *)**(u32 **)(*(int *)((int)p0 + 0x18) + iVar10 + 0xc), (void *)((int)pHeader->u4Rsvd + iVar6 + -6),uVar8 * 6);
        iVar6 = iVar6 + 6 + uVar8 * 6;
        if (uVar4 == 1)
        {
            iVar6 = iVar6 + 2;
        }
        else if (uVar4 == 0)
            iVar6 = iVar6 + 3;
    }
    uVar8 = 0;
    for (uVar4 = 0; (uVar4 & 0xff) < p0_02; uVar4 = uVar4 + 1)
    {
        uVar5 = (int)(u32)*(u8 *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10) >> (uVar4 & 0xff) & 1;
        flag[uVar4] = (MS_U8)uVar5;
        uVar8 = (uVar8 + uVar5) & 0xff;
    }
    if (((uVar8 - 1) & 0xff) < 3)
    {
        if (uVar8 == 1)
        {
            MVar11 = flag[1] == 1;
            if (flag[2] == 1)
            {
                MVar11 = 2;
            }
            else if (!(MI_BOOL)MVar11 && flag[0] != 1)
                goto LAB_600446a0;
            idx_result[1] = MVar11;
            idx_result[0] = MVar11;
            idx_result[2] = MVar11;
            goto LAB_600446a0;
        }
        if (uVar8 != 2)
            goto LAB_60044850;
        if (flag[0] == 0)
        {
            idx_result[0] = 1;
            idx_result[1] = 0;
        }
        MVar11 = 2;
        if (flag[1] != 0)
            MVar11 = 1;
        idx_result[1] = MVar11;
        if (flag[2] != 0)
            goto LAB_60044856;
        idx_result[2] = 1;
    }
    else
    {
        iVar7 = -1;
    LAB_60044850:
        idx_result[1] = 1;
    LAB_60044856:
        idx_result[2] = 2;
    }
LAB_600446a0:
    if (iVar7 == 0)
    {
        uVar4 = (u32)idx_result[0];
        iq_handle->IQAPI20.LSC.bEnable = E_SS_IQ_TRUE;
        p0_01 = iq_handle->IQAPI20.LSC.u16RGainTable;
        iq_handle->IQAPI20.LSC.u16CenterX = *(MI_U16 *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 4);
        iq_handle->IQAPI20.LSC.u16CenterY = *(MI_U16 *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 6);
        iq_handle->IQAPI20.LSC.u8Shift = *(MI_U8 *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 1);
        iVar6 = 0;
        pMVar9 = iq_handle->IQAPI20.ALSC.u16CCTthr;
        do
        {
            uVar4 = (u32)idx_result[iVar6];
            iVar6 = iVar6 + 1;
            *pMVar9 = *(MI_U16 *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 8);
            CamOsMemcpy(p0_01,(void *)**(u32 **)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 0xc), 0x40);
            CamOsMemcpy(p0_01 + 0x60, *(void **)(*(int *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 0xc) + 4),0x40);
            p0_00 = p0_01 + 0xc0;
            p0_01 = p0_01 + 0x20;
            CamOsMemcpy(p0_00,*(void **)(*(int *)(*(int *)((int)p0 + 0x18) + uVar4 * 0x10 + 0xc) + 8),0x40 );
            pMVar9 = pMVar9 + 1;
        } while (iVar6 != 3);
        IQ_API20_SET_LSC(iq_handle,(MS_U8)iq_handle->iq_info3a.iq_ind_now);
        MVar1 = iq_handle->iq_info3a.iq_ind_now;
        iq_handle->IQAPI20.APITrigger.APICHK[0x23] = 1;
        IQ_API20_SET_ALSC(iq_handle,(MS_U8)MVar1);
        iq_handle->IQAPI20.APITrigger.APICHK[0x25] = 1;
    }
    for (uVar4 = 0; pvVar2 = *(void **)((int)p0 + 0x18), (uVar4 & 0xff) < p0_02; uVar4 = uVar4 + 1)
        Decallocate2dArray(*(void ***)((int)pvVar2 + uVar4 * 0x10 + 0xc));
    if (pvVar2 != NULL)
    {
        CamOsMemRelease(pvVar2);
        *(u32 *)((int)p0 + 0x18) = 0;
    }
    if (*(void **)((int)p0 + 0x14) != NULL)
    {
        CamOsMemRelease(*(void **)((int)p0 + 0x14));
        *(u32 *)((int)p0 + 0x14) = 0;
    }
    if (p0 != NULL)
        CamOsMemRelease(p0);
    return iVar7;
}

inline int pIQ_Cali_SDC_Apply(iq_handle_t *iq_handle, void *pData)
{
    return -1;
}

int pIQ_Cali_AWB_Apply(iq_handle_t *iq_handle, void *pData)
{
    return pIQ_Cali_SDC_Apply(iq_handle, pData);
}


int pIQ_Cali_FPN_Apply(iq_handle_t *iq_handle, void *pData)
{
    return -1;
}


int pIQ_Cali_NE_Apply(iq_handle_t *iq_handle, void *pData)
{
    u16 uVar1;
    short sVar2;
    void *p0;
    void *pvVar3;
    MS_S32 MVar4;
    iq_handle_t *piVar5;
    MS_U8 *pMVar6;
    int iVar7;
    u32 uVar8;
    u32 p1;
    u8 bVar9;
    int iVar10;
    u32 uVar11;
    iq_handle_t *piVar12;
    int iVar13;
    ISP_CALI_HEADER *pHeader = pData;

    if ((s8)pHeader->u4Version == 4)
    {
        p0 = CamOsMemCalloc(1,0x40);
        p1 = (u32)(u8)pHeader[1].u4Version;
        uVar8 = (p1 + 1) & 0xff;
        sVar2 = (short)uVar8;
        uVar11 = sVar2 * 0x20;
        pvVar3 = CamOsMemCalloc(1,p1);
        *(void **)((int)p0 + 0x24) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x28) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x2c) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x30) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x34) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x38) = pvVar3;
        pvVar3 = CamOsMemCalloc(1,uVar11);
        *(void **)((int)p0 + 0x3c) = pvVar3;
        CamOsMemcpy(p0,pHeader,0x14);
        CamOsMemcpy((void *)((int)p0 + 0x14),pHeader + 1,10);
        CamOsMemcpy((void *)((int)p0 + 0x20),pHeader[1].u4Rsvd,4);
        CamOsMemcpy(*(void **)((int)p0 + 0x24),pHeader[1].u4Rsvd + 1,p1);
        iVar10 = sVar2 * 0x20 + p1 + 0x24;
        CamOsMemcpy(*(void **)((int)p0 + 0x28),(void *)((int)pHeader[1].u4Rsvd + p1 + 4),uVar11);
        CamOsMemcpy(*(void **)((int)p0 + 0x2c),(void *)((int)pHeader + iVar10),uVar11);
        iVar10 = sVar2 * 0x20 + iVar10;
        CamOsMemcpy(*(void **)((int)p0 + 0x30),(void *)((int)pHeader + iVar10),uVar11);
        iVar10 = sVar2 * 0x20 + iVar10;
        CamOsMemcpy(*(void **)((int)p0 + 0x34),(void *)((int)pHeader + iVar10),uVar11);
        iVar10 = sVar2 * 0x20 + iVar10;
        CamOsMemcpy(*(void **)((int)p0 + 0x38),(void *)((int)pHeader + iVar10),uVar11);
        CamOsMemcpy(*(void **)((int)p0 + 0x3c),(void *)(sVar2 * 0x20 + iVar10 + (int)pHeader),uVar11);
        iVar13 = 0;
        iVar10 = 0;
        piVar12 = iq_handle;
        do
        {
            pMVar6 = piVar12->iq.IQ_NR3D[0].data + 0x1c6;
            for (uVar11 = 0; (uVar11 & 0xff) < p1; uVar11 = uVar11 + 1)
            {
                *pMVar6 = *(MS_U8 *)(*(int *)((int)p0 + 0x24) + uVar11);
                pMVar6[0x24056] = *(u8 *)(*(int *)((int)p0 + 0x24) + uVar11);
                pMVar6 = pMVar6 + 1;
            }
            iVar7 = iVar13 << 1;
            pMVar6 = piVar12->iq_api20.IQ_NR3D[0].data + 0x2e0;
            piVar5 = piVar12;
            for (bVar9 = 0; bVar9 < uVar8; bVar9 = bVar9 + 1)
            {
                uVar1 = *(u16 *)(*(int *)((int)p0 + 0x28) + iVar7);
                if (iq_handle->IqInput->nMode == IQ_MODE_HDR)
                {
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x370) = uVar1;
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x388) = *(u16 *)(*(int *)((int)p0 + 0x2c) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x3a0) = *(u16 *)(*(int *)((int)p0 + 0x30) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x3b8) = *(u16 *)(*(int *)((int)p0 + 0x34) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x3d0) = *(u16 *)(*(int *)((int)p0 + 0x38) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 1000) = *(u16 *)(*(int *)((int)p0 + 0x3c) + iVar7);
                    *(u16 *)(pMVar6 + 0x90) = *(u16 *)(*(int *)((int)p0 + 0x28) + iVar7);
                    *(u16 *)(pMVar6 + 0xa8) = *(u16 *)(*(int *)((int)p0 + 0x2c) + iVar7);
                    *(u16 *)(pMVar6 + 0xc0) = *(u16 *)(*(int *)((int)p0 + 0x30) + iVar7);
                    *(u16 *)(pMVar6 + 0xd8) = *(u16 *)(*(int *)((int)p0 + 0x34) + iVar7);
                    *(u16 *)(pMVar6 + 0xf0) = *(u16 *)(*(int *)((int)p0 + 0x38) + iVar7);
                    *(u16 *)(pMVar6 + 0x108) = *(u16 *)(*(int *)((int)p0 + 0x3c) + iVar7);
                }
                else
                {
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x2e0) = uVar1;
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x2f8) = *(u16 *)(*(int *)((int)p0 + 0x2c) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x310) = *(u16 *)(*(int *)((int)p0 + 0x30) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x328) = *(u16 *)(*(int *)((int)p0 + 0x34) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x340) = *(u16 *)(*(int *)((int)p0 + 0x38) + iVar7);
                    *(u16 *)(piVar5->iq.IQ_NR3D[0].data + 0x358) = *(u16 *)(*(int *)((int)p0 + 0x3c) + iVar7);
                    *(u16 *)pMVar6 = *(u16 *)(*(int *)((int)p0 + 0x28) + iVar7);
                    *(u16 *)(pMVar6 + 0x18) = *(u16 *)(*(int *)((int)p0 + 0x2c) + iVar7);
                    *(u16 *)(pMVar6 + 0x30) = *(u16 *)(*(int *)((int)p0 + 0x30) + iVar7);
                    *(u16 *)(pMVar6 + 0x48) = *(u16 *)(*(int *)((int)p0 + 0x34) + iVar7);
                    *(u16 *)(pMVar6 + 0x60) = *(u16 *)(*(int *)((int)p0 + 0x38) + iVar7);
                    *(u16 *)(pMVar6 + 0x78) = *(u16 *)(*(int *)((int)p0 + 0x3c) + iVar7);
                }
                piVar5 = (iq_handle_t *)piVar5->iq.IRISOTbl;
                iVar7 = iVar7 + 2;
                pMVar6 = pMVar6 + 2;
            }
            iVar10 = iVar10 + 0x408;
            piVar12 = (iq_handle_t *)(piVar12->iq.IQ_NR3D[0].data + 0x10c);
            iVar13 = iVar13 + uVar8;
        } while (iVar10 != 0x4080);
        CamOsMemRelease(*(void **)((int)p0 + 0x24));
        CamOsMemRelease(*(void **)((int)p0 + 0x28));
        CamOsMemRelease(*(void **)((int)p0 + 0x2c));
        CamOsMemRelease(*(void **)((int)p0 + 0x30));
        CamOsMemRelease(*(void **)((int)p0 + 0x34));
        CamOsMemRelease(*(void **)((int)p0 + 0x38));
        CamOsMemRelease(*(void **)((int)p0 + 0x3c));
        CamOsMemRelease(p0);
        iq_handle->NR3D_CALI_NE_LOADED = IQ_ON;
        MVar4 = IQ_API20_SET_NR3D(iq_handle,(MS_U8)iq_handle->iq_info3a.iq_ind_now);
        iq_handle->IQAPI20.APITrigger.APICHK[10] = 1;
    }
    else
        MVar4 = -1;
    return MVar4;
}

MS_U32 hal_IQ_API20_API2IP(MS_U32 omxind)
{
    return 0;
}

void hal_IQ_API20_IP2API(iq_handle_t *handle, MS_U32 blk_ind)
{
    MS_U32(*number) [3];
    MS_U8 n;
    switch (blk_ind)
    {
        case 2:
            number = handle->IP2API + 2;
            bit_set(*number,'\t');
            bit_set(*number,20);
            bit_set(*number,'+');
            n = '\n';
            break;
        default:
            return;
        case 4:
            number = handle->IP2API + 4;
            bit_set(*number,'?');
            n = 1;
            break;
        case 7:
            n = 5;
            number = handle->IP2API + 7;
            break;
        case 10:
            number = handle->IP2API + 10;
            bit_set(*number,'$');
            n = '#';
            break;
        case 0xc:
            number = handle->IP2API + 0xc;
            bit_set(*number,'&');
            n = '%';
            break;
        case 0xe:
            number = handle->IP2API + 0xe;
            bit_set(*number,'.');
            bit_set(*number,')');
            n = 26;
            break;
            case 0xf: n = '-';
            number = handle->IP2API + 0xf;
            break;
            case 0x10: number = handle->IP2API + 0x10;
            bit_set(*number,'\'');
            n = 19;
            break;
            case 0x11: n = '\a';
            number = handle->IP2API + 0x11;
            break;
            case 0x12: n = '\a';
            number = handle->IP2API + 0x12;
            break;
            case 0x13: n = 22;
            number = handle->IP2API + 0x13;
            break;
            case 0x15: number = handle->IP2API + 0x15;
            bit_set(*number,'/');
            bit_set(*number,'6');
            bit_set(*number,'9');
            n = 21;
            break;
            case 0x16: n = '\b';
            number = handle->IP2API + 0x16;
            break;
            case 0x18: number = handle->IP2API + 0x18;
            bit_set(*number,6);
            n = 30;
            break;
            case 0x19: n = 2;
            number = handle->IP2API + 0x19;
            break;
            case 0x1a: n = 20;
            number = handle->IP2API + 0x1a;
            break;
            case 0x1b: n = 14;
            number = handle->IP2API + 0x1b;
            break;
            case 0x1c: n = '\"';
            number = handle->IP2API + 0x1c;
            break;
            case 0x1e: number = handle->IP2API + 0x1e;
            bit_set(*number,29);
            n = '1';
            break;
            case 0x1f: number = handle->IP2API + 0x1f;
            bit_set(*number,'.');
            n = '\t';
            break;
            case 0x20: n = 29;
            number = handle->IP2API + 0x20;
            break;
            case 0x22: number = handle->IP2API + 0x22;
            bit_set(*number,'(');
            n = 28;
            break;
        case 0x23:
            n = ',';
            number = handle->IP2API + 0x23;
            break;
        case 0x24:
            n = 29;
            number = handle->IP2API + 0x24;
            break;
        case 0x2c:
            n = 3;
            number = handle->IP2API + 0x2c;
            break;
        case 0x2e:
            number = handle->IP2API + 0x2e;
            bit_set(*number,'>');
            bit_set(*number,'\r');
            bit_set(*number,'\f');
            bit_set(*number,'\v');
            n = 23;
            break;
        case 0x2f:
            number = handle->IP2API + 0x2f;
            bit_set(*number,'H');
            bit_set(*number,';');
            bit_set(*number,25);
            bit_set(*number,15);
            n = 3;
            break;
        case 0x30:
            number = handle->IP2API + 0x30;
            bit_set(*number,';');
            n = 25;
            break;
        case 0x37:
            n = 27;
            number = handle->IP2API + 0x37;
            break;
        case 0x38:
            number = handle->IP2API + 0x38;
            bit_set(*number,'.');
            n = '-';
            break;
        case 0x39:
            number = handle->IP2API + 0x39;
            bit_set(*number,'.');
            bit_set(*number,'-');
            n = '*';
            break;
        case 0x3a:
            n = '8';
            number = handle->IP2API + 0x3a;
            break;
        case 0x3c:
            n = '<';
            number = handle->IP2API + 0x3c;
            break;
        case 0x3d:
            n = 17;
            number = handle->IP2API + 0x3d;
            break;
        case 0x3e:
            n = '=';
            number = handle->IP2API + 0x3e;
            break;
        case 0x40:
            number = handle->IP2API + 0x40;
            bit_set(*number,'-');
            bit_set(*number,'.');
            n = '@';
            break;
        case 0x41:
            n = 'C';
            number = handle->IP2API + 0x41;
    }
    bit_set(*number,n);
}

void hal_IQ_API20_InitFuncPtr(IQAPI20_t *handle)
{
}

MS_S32 hal_IQ_API20_InitParameters(iq_handle_t *handle1, IQAPI20_t *handle2)
{
    static const u16 s_au16Init0[] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0, 0xa0, 0x110, 0x160, 0x190, 0x1a8, 0x168, 0xc0, 0, 0};
    static const u16 s_au16Init1[] = {0x42, 0x81, 0x19, 0x3da, 0x3b6, 0x70, 0x70, 0x3a2, 0x3ee, 0xa00, 0x1e14, 0x3228, 0x463c, 0x5a50, 0x6e64, 0x8278, 0x968c, 0x400, 0, 0, 0, 0, 0, 0, 0, 0x400, 0, 0, 0, 0, 0, 0, 0, 0x400, 0, 0x13c};
    MS_U8 MVar1;
    u64 uVar2;
    MS_U32 *pMVar3;
    MI_ISP_IQ_NrChromaAdvParam_t *pMVar4;
    MI_ISP_IQ_ObcType_t *pMVar5;
    MI_ISP_IQ_LevelBaseParam_t *pMVar6;
    MI_ISP_IQ_SharpnessType_t *pMVar7;
    MI_ISP_IQ_DefogParam_t *pMVar8;
    MI_ISP_IQ_DummyAttr_t *pMVar9;
    MI_ISP_IQ_TempParam_t *pMVar10;
    MI_ISP_IQ_TempManualAttr_t *pMVar11;
    MI_U8 *pMVar12;
    MS_U16 *pMVar13;
    MS_U8 *pMVar14;
    u16 *puVar15;

    MS_U16(*paMVar16) [4];
    MS_U8(*paMVar17) [4];
    MS_U8(*paMVar18) [4];
    MI_U16 *pMVar19;
    MI_U16 *pMVar20;
    MI_U16(*p0) [459];
    MI_ISP_IQ_DummyAutoAttr_t *pMVar21;
    MI_ISP_IQ_WdrCurveFullManualAttr_t *pMVar22;
    MI_ISP_IQ_YuvGammaAutoAttr_t *pMVar23;
    MS_U16 *pMVar24;
    MI_ISP_IQ_RgbGammaAutoAttr_t *pMVar25;
    MS_U8 *pMVar26;
    MI_U16 *pMVar27;
    u32 uVar28;
    MS_U8(*paMVar29) [4];
    MS_U8 *pMVar30;
    MI_S16 *pMVar31;
    MI_ISP_IQ_WdrCurveFullParam_t *pMVar32;
    u16 uVar33;
    MI_U16 MVar34;
    MS_U8 *pMVar35;
    MI_ISP_IQ_YuvGammaManualAttr_t *pMVar36;
    MI_ISP_IQ_RgbMatrixParam_t *pMVar37;
    MI_ISP_IQ_RgbMatrixManualAttr_t *pMVar38;
    MS_U16 *pMVar39;
    MI_ISP_IQ_ObcAutoAttr_t *pMVar40;
    MI_ISP_IQ_FalseColorAutoAttr_t *pMVar41;
    MI_ISP_IQ_HueAutoAttr_t *pMVar42;
    MI_ISP_IQ_RgbGammaManualAttr_t *pMVar43;
    MI_ISP_IQ_HsvParam_t *pMVar44;
    MI_U16 *pMVar45;
    MS_U8 *pMVar46;
    MI_ISP_IQ_R2YManualAttr_t *pMVar47;
    int iVar48;
    MI_ISP_IQ_DummyAutoAttr_t *pMVar49;
    MI_ISP_IQ_DummyExManualAttr_t *pMVar50;
    MI_U8 MVar52;
    u8 bVar53;
    u16 uVar54;
    IQAPI20_Trigger *pIVar55;
    int iVar56;
    MI_ISP_IQ_NrChromaAdvManualAttr_t *p0_00;
    int iVar57;
    MI_ISP_IQ_YuvGammaAutoAttr_t *pMVar58;
    u32 uVar59;
    MI_ISP_IQ_BrightnessAutoAttr_t *pMVar60;
    MI_ISP_IQ_LightnessAutoAttr_t *pMVar61;
    MI_ISP_IQ_ContrastAutoAttr_t *pMVar62;
    MI_ISP_IQ_HsvManualAttr_t *pMVar63;
    MS_U8 *pMVar64;
    u32 *puVar65;
    MI_ISP_IQ_WdrLtmAutoAttr_t *pMVar66;
    MI_ISP_IQ_DefogManualAttr_t *p0_01;
    MI_ISP_IQ_DummyManualAttr_t *pMVar67;
    MI_ISP_IQ_DummyManualAttr_t *pMVar68;
    MS_S32 *pMVar70;
    u32 *puVar72;
    MI_ISP_IQ_TempAutoAttr_t *pMVar73;
    MI_ISP_IQ_WDRCurveParam_TYPE_t *pMVar74;
    MS_U32 blk_ind;
    MS_U32 MVar75;
    MS_U8 *pMVar76;
    MI_U8 *pMVar77;
    MI_ISP_IQ_NrChromaPreAutoAttr_t *pMVar78;
    MI_ISP_IQ_RgbGammaAutoAttr_t *pMVar79;
    MI_ISP_IQ_SharpnessAutoAttr_t *pMVar80;
    IQAPI20_t *pIVar81;
    int iVar82;
    MI_U16(*p0_02) [459];
    MI_U8 *pMVar83;
    u32 uVar84;
    MS_U8 *pMVar85;
    MS_U8 *pMVar86;
    MI_ISP_IQ_DefogAutoAttr_t *p0_03;
    MS_U8 *pMVar87;
    MI_ISP_IQ_SharpnessExAutoAttr_t *pMVar88;
    MI_ISP_IQ_NrChromaAdvAutoAttr_t *p0_04;
    iq_handle_t *piVar89;
    iq_handle_t *piVar90;
    MS_U8 *pMVar91;
    MS_U8 *pMVar92;
    MS_U8 *local_98;
    MS_U8 *local_8c;
    MS_U8 *local_88;
    MS_U8 *local_84;
    MS_U16 u16ValByYR [8];
    MS_U16 u16ValByYG [9];
    MS_U16 u16ValByYB [8];
    MS_U8 u8TemperatureLut [16];
    MI_ISP_IQ_DummyExManualAttr_t *pMVar51;
    MI_ISP_IQ_DummyManualAttr_t *pMVar69;
    MS_S32 *pMVar71;
    pIVar55 = &handle2->APITrigger;
    do
    {
        pMVar3 = pIVar55->APICHK;
        pIVar55->APICHK[0] = 0;
        ((IQAPI_Bypass *)(pIVar55 + 1))->BypassCHK[0] = 0;
        pIVar55 = (IQAPI20_Trigger *)(pMVar3 + 1);
    } while ((IQAPI20_Trigger *)(pMVar3 + 1) != (IQAPI20_Trigger *)&handle2->BYPASS);
    blk_ind = 0;
    do
    {
        MVar75 = blk_ind + 1;
        hal_IQ_API20_IP2API(handle1,blk_ind);
        blk_ind = MVar75;
    } while (MVar75 != 0x42);
    handle1->IQGroupHold = 0;
    CamOsMemcpy(handle1->iq_api20.IQ_DM,handle1->iq.IQ_DM,0x2e0);
    handle2->DM.bEnable = E_SS_IQ_FALSE;
    handle2->DM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar77 = handle2->DM.stManual.stParaAPI.u8VarThX;
    pMVar83 = handle2->DM.stAuto.stParaAPI[0].u8VarThX;
    handle2->DM.u8DbgMode = handle1->iq_sub.IQ_DM.data[4];
    handle2->DM.stManual.stParaAPI.u8GradientTh = handle1->iq_sub.IQ_DM.data[9];
    handle2->DM.stManual.stParaAPI.bDetailIntpEn = (u32)handle1->iq_sub.IQ_DM.data[2];
    handle2->DM.stManual.stParaAPI.u8BRatio = handle1->iq_sub.IQ_DM.data[10];
    handle2->DM.stManual.stParaAPI.bSmoEn = (u32)handle1->iq_sub.IQ_DM.data[3];
    handle2->DM.stManual.stParaAPI.u8SmoRange = handle1->iq_sub.IQ_DM.data[0x1b];
    handle2->DM.stManual.stParaAPI.u8SmoStrength = handle1->iq_sub.IQ_DM.data[0x1c];
    CamOsMemcpy(pMVar77,handle1->iq_sub.IQ_DM.data + 0xb,8);
    CamOsMemcpy(handle2->DM.stManual.stParaAPI.u8VarThY,handle1->iq_sub.IQ_DM.data + 0x13,8);
    pMVar76 = handle1->iq.IQ_DM[0].data + 0xb;
    do
    {
        ((MI_ISP_IQ_DemosaicParam_t *)(pMVar83 + -0x12))->u8GradientTh = pMVar76[-2];
        *(u32 *)(pMVar83 + -0xe) = (u32)pMVar76[-9];
        pMVar83[-10] = pMVar76[-1];
        *(u32 *)(pMVar83 + -6) = (u32)pMVar76[-8];
        pMVar83[-2] = pMVar76[0x10];
        pMVar83[-1] = pMVar76[0x11];
        CamOsMemcpy(pMVar83,pMVar76,8);
        pMVar12 = pMVar83 + 8;
        pMVar83 = pMVar83 + 0x24;
        CamOsMemcpy(pMVar12,pMVar76 + 8,8);
        pMVar76 = pMVar76 + 0x2e;
    } while (pMVar83 != pMVar77);
    CamOsMemcpy(handle1->iq_api20.IQ_PFC,handle1->iq.IQ_PFC,0xce0);
    handle2->PFC.bEnable = E_SS_IQ_FALSE;
    handle2->PFC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    MVar52 = 0;
    if (handle1->iq_sub.IQ_WDRLOC.data[2] != 0)
        MVar52 = handle1->iq_sub.IQ_PFC.data[1] + 1;
    handle2->PFC.u8DbgEn = MVar52;
    pMVar20 = handle2->PFC.stManual.stParaAPI.u16PFCByY;
    pMVar19 = handle2->PFC.stAuto.stParaAPI[0].u16PFCByY;
    handle2->PFC.stManual.stParaAPI.u8MaskSel = handle1->iq_sub.IQ_PFC.data[10];
    pMVar76 = handle1->iq.IQ_PFC[0].data + 0x22;
    handle2->PFC.stManual.stParaAPI.u8UStrength = handle1->iq_sub.IQ_PFC.data[0xb];
    handle2->PFC.stManual.stParaAPI.u8VStrength = handle1->iq_sub.IQ_PFC.data[0xd];
    handle2->PFC.stManual.stParaAPI.u8UStrengthLimit = handle1->iq_sub.IQ_PFC.data[0xc];
    handle2->PFC.stManual.stParaAPI.u8VStrengthLimit = handle1->iq_sub.IQ_PFC.data[0xe];
    CamOsMemcpy(pMVar20,handle1->iq_sub.IQ_PFC.data + 0x22,0x1c);
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u8PFCByHue,handle1->iq_sub.IQ_PFC.data + 0x8c,0x20 );
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u16PFCByContrast,handle1->iq_sub.IQ_PFC.data + 100 ,0x14);
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u16BLCCByY,handle1->iq_sub.IQ_PFC.data + 0x3e,0x1c );
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u8BLCCByHue,handle1->iq_sub.IQ_PFC.data + 0xac, 0x20);
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u16BLCCByContrast, handle1->iq_sub.IQ_PFC.data + 0x78,0x14);
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u8ByYSft,handle1->iq_sub.IQ_PFC.data + 0x15,0xd);
    CamOsMemcpy(handle2->PFC.stManual.stParaAPI.u8ByContrastSft,handle1->iq_sub.IQ_PFC.data + 0x5b ,9);
    do
    {
        ((MI_ISP_IQ_PfcParam_t *)(pMVar19 + -3))->u8MaskSel = pMVar76[-0x18];
        *(MS_U8 *)((int)pMVar19 + -5) = pMVar76[-0x17];
        *(MS_U8 *)(pMVar19 + -2) = pMVar76[-0x15];
        *(MS_U8 *)((int)pMVar19 + -3) = pMVar76[-0x16];
        *(MS_U8 *)(pMVar19 + -1) = pMVar76[-0x14];
        CamOsMemcpy(pMVar19,pMVar76,0x1c);
        CamOsMemcpy(pMVar19 + 0xe,pMVar76 + 0x6a,0x20);
        CamOsMemcpy(pMVar19 + 0x1e,pMVar76 + 0x42,0x14);
        CamOsMemcpy(pMVar19 + 0x28,pMVar76 + 0x1c,0x1c);
        CamOsMemcpy(pMVar19 + 0x36,pMVar76 + 0x8a,0x20);
        CamOsMemcpy(pMVar19 + 0x46,pMVar76 + 0x56,0x14);
        CamOsMemcpy(pMVar19 + 0x50,pMVar76 + -0xd,0xd);
        pMVar83 = (MI_U8 *)((int)pMVar19 + 0xad);
        pMVar19 = pMVar19 + 0x5e;
        CamOsMemcpy(pMVar83,pMVar76 + 0x39,9);
        pMVar76 = pMVar76 + 0xce;
    } while (pMVar19 != pMVar20);
    handle2->AWBALIGN.bEnable = E_SS_IQ_FALSE;
    handle2->AWBALIGN.u16Rgain = 0x400;
    handle2->AWBALIGN.u16Grgain = 0x400;
    handle2->AWBALIGN.u16Gbgain = 0x400;
    handle2->AWBALIGN.u16Bgain = 0x400;
    handle2->AWBALIGN.u32YCompensate = 0x400;
    CamOsMemcpy(handle1->iq_api20.IQ_NR3D,handle1->iq.IQ_NR3D,0x4080);
    handle2->NR3D.bEnable = E_SS_IQ_FALSE;
    handle2->NR3D.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar83 = handle2->NR3D.stManual.stParaAPI.u8MdThdByMot;
    handle2->NR3D.bDbgEn = (u32)handle1->iq_sub.IQ_NR3D.data[0x1d5];
    handle2->NR3D.stManual.stParaAPI.u8MdThd = handle1->iq_sub.IQ_NR3D.data[0x400];
    uVar54 = *(u16 *)(handle1->iq_sub.IQ_NR3D.data + 0x401);
    handle2->NR3D.stManual.stParaAPI.u16MdGain = uVar54;
    iVar56 = (u32)*(u16 *)(handle1->iq_sub.IQ_NR3D.data + 0x404) - (u32)uVar54;
    handle2->NR3D.stManual.stParaAPI.u16MotEdgeRefineStr = (u16)iVar56 & ~(u16)(iVar56 >> 0x1f);
    handle2->NR3D.stManual.stParaAPI.u8TfStrY = handle1->iq_sub.IQ_NR3D.data[0x1d3];
    handle2->NR3D.stManual.stParaAPI.u8TfStrC = handle1->iq_sub.IQ_NR3D.data[0x1d4];
    bVar53 = handle1->iq_sub.IQ_NR3D.data[5];
    if (0xe < bVar53)
        bVar53 = 0xf;
    handle2->NR3D.stManual.stParaAPI.u8ShdMotSensitivity = 15 - bVar53;
    CamOsMemcpy(pMVar83,handle1->iq_sub.IQ_NR3D.data + 0xf6,0x10);
    pMVar76 = handle1->iq_sub.IQ_NR3D.data + 0x116;
    pMVar77 = handle2->NR3D.stManual.stParaAPI.u8MdGainByMot;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar77 = '0' - *pMVar76;
        pMVar76 = pMVar35;
        pMVar77 = pMVar77 + 1;
    } while (pMVar35 != handle1->iq_sub.IQ_NR3D.data + 0x126);
    pMVar76 = handle1->iq_sub.IQ_NR3D.data + 0x3e;
    pMVar77 = handle2->NR3D.stManual.stParaAPI.u8TfLut + 0xe;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar77 = *pMVar76;
        pMVar76 = pMVar35;
        pMVar77 = pMVar77 + -1;
    } while (pMVar35 != handle1->iq_sub.IQ_NR3D.data + 0x4d);
    pMVar77 = handle2->NR3D.stManual.stParaAPI.u8MdThdByY;
    do
    {
        pMVar12 = pMVar77 + 1;
        *pMVar77 = '@';
        pMVar77[0xc] = '@';
        pMVar77 = pMVar12;
    } while (pMVar12 != handle2->NR3D.stManual.stParaAPI.u8MdGainByY);
    CamOsMemcpy(handle2->NR3D.stManual.stParaAPI.u16M2SLut,handle1->iq_sub.IQ_NR3D.data + 0xd,0x20 );
    pMVar76 = handle1->iq.IQ_NR3D[0].data + 0xf6;
    CamOsMemcpy(handle2->NR3D.stManual.stParaAPI.u8M2SHistDelayByDiff, handle1->iq_sub.IQ_NR3D.data + 0x2e,0x10);
    CamOsMemcpy(handle2->NR3D.stManual.stParaAPI.u8MotShpBlendLut, handle1->iq_sub.IQ_NR3D.data + 0x1d6,0x10);
    pMVar77 = handle2->NR3D.stAuto.stParaAPI[0].u8MdThdByMot;
    do
    {
        ((MI_ISP_IQ_Nr3dParam_t *)(pMVar77 + -0x20))->u8TfStrY = pMVar76[0xdd];
        pMVar77[-0x1f] = pMVar76[0xde];
        pMVar77[-0x1e] = pMVar76[0x30a];
        uVar54 = *(u16 *)(pMVar76 + 0x30b);
        *(u16 *)(pMVar77 + -0x1c) = uVar54;
        iVar56 = (u32)*(u16 *)(pMVar76 + 0x30e) - (u32)uVar54;
        *(u16 *)(pMVar77 + -0x1a) = (u16)iVar56 & ~(u16)(iVar56 >> 0x1f);
        bVar53 = pMVar76[-0xf1];
        if (0xe < bVar53)
            bVar53 = 0xf;
        pMVar77[0x50] = 15 - bVar53;
        CamOsMemcpy(pMVar77,pMVar76,0x10);
        iVar56 = 0;
        pMVar35 = pMVar76 + 0x20;
        pMVar12 = pMVar77 + 0x10;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar12 = '0' - *pMVar35;
            pMVar35 = pMVar35 + 1;
            pMVar12 = pMVar12 + 1;
        } while (iVar56 != 0x10);
        iVar56 = 0;
        pMVar35 = pMVar76 + -0xb8;
        pMVar12 = pMVar77 + 0x5f;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar12 = *pMVar35;
            pMVar35 = pMVar35 + 1;
            pMVar12 = pMVar12 + -1;
        } while (iVar56 != 0xf);
        iVar56 = 0;
        pMVar12 = pMVar77 + -0x18;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar12 = '@';
            pMVar12[0xc] = '@';
            pMVar12 = pMVar12 + 1;
        } while (iVar56 != 0xc);
        CamOsMemcpy(pMVar77 + 0x20,pMVar76 + -0xe9,0x20);
        CamOsMemcpy(pMVar77 + 0x40,pMVar76 + -200,0x10);
        pMVar12 = pMVar77 + 0x60;
        pMVar77 = pMVar77 + 0x90;
        CamOsMemcpy(pMVar12,pMVar76 + 0xe0,0x10);
        pMVar76 = pMVar76 + 0x408;
    } while (pMVar77 != pMVar83);
    CamOsMemcpy(handle1->iq_api20.IQ_SIIR,handle1->iq.IQ_SIIR,0x560);
    handle2->SIIR.bEnable = E_SS_IQ_FALSE;
    handle2->SIIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    p0_00 = &handle2->SIIR.stManual;
    CamOsMemcpy(p0_00,handle1->iq_sub.IQ_SIIR.data + 0x14,8);
    CamOsMemcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByYEdge, handle1->iq_sub.IQ_SIIR.data + 0xc,8);
    CamOsMemcpy(handle2->SIIR.stManual.stParaAPI.u8StrengthByCEdge, handle1->iq_sub.IQ_SIIR.data + 0x1c,8);
    handle2->SIIR.stManual.stParaAPI.u8MaxStrength = handle1->iq_sub.IQ_SIIR.data[4];
    pMVar83 = handle2->SIIR.stManual.stParaAPI.u8StrengthByMot;
    pMVar76 = handle1->iq_sub.IQ_SIIR.data + 0x53;
    do
    {
        pMVar35 = pMVar76 + -1;
        *pMVar83 = *pMVar76;
        pMVar83 = pMVar83 + 1;
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq_sub.IQ_SIIR.data + 0x43);
    pMVar76 = handle1->iq.IQ_SIIR[0].data + 0x14;
    handle2->SIIR.stManual.stParaAPI.u8MotionClip = handle1->iq_sub.IQ_SIIR.data[0xb];
    bVar53 = handle1->iq_sub.IQ_XNR.data[0x20];
    handle2->SIIR.stManual.stParaAPI.u8MotionColorRecover = 0xff;
    iVar56 = (u32)bVar53 * -0xff;
    iVar57 = iVar56 + 0x7f80;
    if (iVar57 < 0)
        iVar57 = iVar56 + 0x7fff;
    handle2->SIIR.stManual.stParaAPI.u8MotionColorReduce = (MI_U8)(iVar57 >> 7);
    handle2->SIIR.stManual.stParaAPI.u8PreStrength = handle1->iq_sub.IQ_XNR.data[0x1c];
    pMVar35 = handle1->iq.IQ_XNR[0].data + 0x1c;
    p0_04 = &handle2->SIIR.stAuto;
    do
    {
        CamOsMemcpy(p0_04,pMVar76,8);
        CamOsMemcpy(p0_04->stParaAPI[0].u8StrengthByYEdge,pMVar76 + -8,8);
        CamOsMemcpy(p0_04->stParaAPI[0].u8StrengthByCEdge,pMVar76 + 8,8);
        p0_04->stParaAPI[0].u8MaxStrength = pMVar76[-0x10];
        iVar56 = 0;
        pMVar92 = pMVar76 + 0x3f;
        pMVar83 = p0_04->stParaAPI[0].u8StrengthByMot;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = *pMVar92;
            pMVar92 = pMVar92 + -1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 0x10);
        pMVar92 = pMVar76 + -9;
        pMVar4 = p0_04->stParaAPI;
        pMVar76 = pMVar76 + 0x56;
        p0_04->stParaAPI[0].u8MotionClip = *pMVar92;
        iVar56 = (u32)pMVar35[4] * -0xff + 0x7f80;
        if (iVar56 < 0)
            iVar56 = (u32)pMVar35[4] * -0xff + 0x7fff;
        p0_04->stParaAPI[0].u8MotionColorReduce = (MI_U8)(iVar56 >> 7);
        p0_04->stParaAPI[0].u8MotionColorRecover = 0xff;
        p0_04->stParaAPI[0].u8PreStrength = *pMVar35;
        pMVar35 = pMVar35 + 0x32;
        p0_04 = (MI_ISP_IQ_NrChromaAdvAutoAttr_t *)(pMVar4 + 1);
    } while ((MI_ISP_IQ_NrChromaAdvAutoAttr_t *)(pMVar4 + 1) != (MI_ISP_IQ_NrChromaAdvAutoAttr_t *)p0_00);
    CamOsMemcpy(handle1->iq_api20.IQ_XNR,handle1->iq.IQ_XNR,800);
    handle2->XNR.bEnable = E_SS_IQ_FALSE;
    handle2->XNR.bDbgEn = E_SS_IQ_FALSE;
    handle2->XNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->XNR.stManual.stParaAPI.u16Strength = 0x100 - *(short *)(handle1->iq_sub.IQ_XNR.data + 0x1d);
    handle2->XNR.stManual.stParaAPI.u8MotionEnhance[0] = handle1->iq_sub.IQ_XNR.data[0x19];
    handle2->XNR.stManual.stParaAPI.u8MotionEnhance[1] = handle1->iq_sub.IQ_XNR.data[0x1a];
    handle2->XNR.stManual.stParaAPI.u16MaskGenTh = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 1);
    handle2->XNR.stManual.stParaAPI.u16MeanFilterTh[0] = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 9);
    handle2->XNR.stManual.stParaAPI.u16MeanFilterTh[1] = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 0xb);
    handle2->XNR.stManual.stParaAPI.u16MedianFilterTh[0] = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 0xf);
    handle2->XNR.stManual.stParaAPI.u16MedianFilterTh[1] = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 0x11);
    handle2->XNR.stManual.stParaAPI.u16BlendTh = *(MI_U16 *)(handle1->iq_sub.IQ_XNR.data + 0x16);
    handle2->XNR.stManual.stParaAPI.u8BlendGap = handle1->iq_sub.IQ_XNR.data[0x18];
    pMVar78 = &handle2->XNR.stAuto;
    pMVar76 = handle1->iq.IQ_XNR[0].data + 1;
    do
    {
        pMVar35 = pMVar76 + 0x32;
        pMVar78->stParaAPI[0].u16Strength = 0x100 - *(short *)(pMVar76 + 0x1c);
        pMVar78->stParaAPI[0].u8MotionEnhance[0] = pMVar76[0x18];
        pMVar78->stParaAPI[0].u8MotionEnhance[1] = pMVar76[0x19];
        pMVar78->stParaAPI[0].u16MaskGenTh = *(MI_U16 *)pMVar76;
        pMVar78->stParaAPI[0].u16MeanFilterTh[0] = *(MI_U16 *)(pMVar76 + 8);
        pMVar78->stParaAPI[0].u16MeanFilterTh[1] = *(MI_U16 *)(pMVar76 + 10);
        pMVar78->stParaAPI[0].u16MedianFilterTh[0] = *(MI_U16 *)(pMVar76 + 0xe);
        pMVar78->stParaAPI[0].u16MedianFilterTh[1] = *(MI_U16 *)(pMVar76 + 0x10);
        pMVar78->stParaAPI[0].u16BlendTh = *(MI_U16 *)(pMVar76 + 0x15);
        pMVar78->stParaAPI[0].u8BlendGap = pMVar76[0x17];
        pMVar78 = (MI_ISP_IQ_NrChromaPreAutoAttr_t *)(pMVar78->stParaAPI + 1);
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq.IQ_YEE[0].data + 1);
    CamOsMemcpy(handle1->iq_api20.IQ_YUVGAMA,handle1->iq.IQ_YUVGAMA,0x40c0);
    iVar56 = 0;
    handle2->YUVGMA.bEnable = E_SS_IQ_FALSE;
    handle2->YUVGMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar36 = &handle2->YUVGMA.stManual;
    pMVar76 = handle1->iq_sub.IQ_YUVGAMA.data + 1;
    do
    {
        pMVar36->stParaAPI.u16LutY[0] = *(MI_U16 *)(pMVar76 + 2);
        if (iVar56 < 0x80)
        {
            pMVar36->stParaAPI.s16LutU[0] = *(short *)(pMVar76 + 0x202) + -0x200;
            pMVar36->stParaAPI.s16LutV[0] = *(short *)(pMVar76 + 0x302) + -0x200;
        }
        iVar56 = iVar56 + 1;
        pMVar36 = (MI_ISP_IQ_YuvGammaManualAttr_t *)(pMVar36->stParaAPI.u16LutY + 1);
        pMVar76 = pMVar76 + 2;
    } while (iVar56 != 0x100);
    pMVar58 = &handle2->YUVGMA.stAuto;
    iVar56 = 0;
    do
    {
        iVar57 = 0;
        pMVar76 = handle1->iq.IQ_YUVGAMA[0].data + iVar56 + 1;
        pMVar23 = pMVar58;
        do
        {
            pMVar23->stParaAPI[0].u16LutY[0] = *(MI_U16 *)(pMVar76 + 2);
            if (iVar57 < 0x80)
            {
                pMVar23->stParaAPI[0].s16LutU[0] = *(short *)(pMVar76 + 0x202) + -0x200;
                pMVar23->stParaAPI[0].s16LutV[0] = *(short *)(pMVar76 + 0x302) + -0x200;
            }
            iVar57 = iVar57 + 1;
            pMVar76 = pMVar76 + 2;
            pMVar23 = (MI_ISP_IQ_YuvGammaAutoAttr_t *)(pMVar23->stParaAPI[0].u16LutY + 1);
        } while (iVar57 != 0x100);
        iVar56 = iVar56 + 0x40c;
        pMVar58 = (MI_ISP_IQ_YuvGammaAutoAttr_t *)(pMVar58->stParaAPI + 1);
    } while (iVar56 != 0x40c0);
    CamOsMemcpy(handle1->iq_api20.IQ_SpikeNR,handle1->iq.IQ_SpikeNR,0x3f0);
    handle2->NRDeSpike.bEnable = E_SS_IQ_FALSE;
    handle2->NRDeSpike.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar20 = handle2->NRDeSpike.stManual.stParaAPI.u16BlendLut;
    pMVar19 = handle2->NRDeSpike.stAuto.stParaAPI[0].u16BlendLut;
    handle2->NRDeSpike.stManual.stParaAPI.u8BlendRatio = handle1->iq_sub.IQ_SpikeNR.data[2];
    pMVar76 = handle1->iq.IQ_SpikeNR[0].data + 6;
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCenterNeighbor = handle1->iq_sub.IQ_SpikeNR.data[8];
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthMeanStd = handle1->iq_sub.IQ_SpikeNR.data[10];
    handle2->NRDeSpike.stManual.stParaAPI.u8StrengthCornerCross = handle1->iq_sub.IQ_SpikeNR.data[9];
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainMeanStd = handle1->iq_sub.IQ_SpikeNR.data[5];
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffGainCenterNeighbor = (MI_U8)*(u16 *)(handle1->iq_sub.IQ_SpikeNR.data + 6);
    handle2->NRDeSpike.stManual.stParaAPI.u8DiffThdCornerCross = (MI_U8)*(u16 *)(handle1->iq_sub.IQ_SpikeNR.data + 3);
    CamOsMemcpy(pMVar20,handle1->iq_sub.IQ_SpikeNR.data + 0x17,10);
    CamOsMemcpy(handle2->NRDeSpike.stManual.stParaAPI.u8StrengthByY, handle1->iq_sub.IQ_SpikeNR.data + 0x2e,0xf);
    do
    {
        ((MI_ISP_IQ_NrDespikeParam_t *)(pMVar19 + -4))->u8BlendRatio = pMVar76[-4];
        *(MS_U8 *)((int)pMVar19 + -7) = pMVar76[2];
        *(MS_U8 *)(pMVar19 + -3) = pMVar76[4];
        *(MS_U8 *)((int)pMVar19 + -5) = pMVar76[3];
        *(MS_U8 *)(pMVar19 + -2) = pMVar76[-1];
        *(MI_U8 *)((int)pMVar19 + -3) = (MI_U8)*(u16 *)pMVar76;
        *(MI_U8 *)(pMVar19 + -1) = (MI_U8)*(u16 *)(pMVar76 + -3);
        CamOsMemcpy(pMVar19,pMVar76 + 0x11,10);
        pMVar83 = (MI_U8 *)(pMVar19 + 5);
        pMVar19 = pMVar19 + 0x11;
        CamOsMemcpy(pMVar83,pMVar76 + 0x28,0xf);
        pMVar76 = pMVar76 + 0x3f;
    } while (pMVar19 != pMVar20);
    CamOsMemcpy(handle1->iq_api20.IQ_CCM,handle1->iq.IQ_CCM,0x3d0);
    pMVar76 = handle1->iq.IQ_CCM[1].data + 0x3c;
    uVar59 = 0;
    handle2->CCM.bEnable = E_SS_IQ_FALSE;
    handle2->CCM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    do
    {
        uVar2 = (u64)uVar59;
        pMVar76 = pMVar76 + 2;
        uVar59 = uVar59 + 1;
        *(u16 *) ((int)handle2->CCM.stManual.u16CCM + ((u32)(uVar2 * 0x2aaaaaaab >> 0x20) & 0xfffffffe)) = *(u16 *)pMVar76;
    } while (uVar59 != 9);
    handle2->CCM.stManual.u8CCMSat = 'd';
    iVar56 = 0;
    handle2->CCM.stAuto.bISOActEn = E_SS_IQ_FALSE;
    pMVar76 = handle1->iq.IQ_CCM[0].data + 0x19;
    pMVar35 = handle1->iq.IQ_DM[0xf].data + 0x2d;
    pMVar37 = handle2->CCM.stAuto.stParaAPI;
    do
    {
        uVar59 = 0;
        pMVar92 = pMVar35;
        do
        {
            pMVar92 = pMVar92 + 2;
            uVar84 = uVar59 + 1;
            (((MI_ISP_IQ_RgbMatrixType_t *)(&handle2->NR3D + 1))->stAuto).stParaAPI[iVar56].u16CCM [uVar59 + uVar59 / 3] = *(MI_U16 *)pMVar92;
            uVar59 = uVar84;
        } while (uVar84 != 9);
        pMVar76 = pMVar76 + 2;
        MVar34 = *(MI_U16 *)pMVar76;
        iVar56 = iVar56 + 1;
        pMVar37->u8CCMSat = 'd';
        pMVar35 = pMVar35 + 0x3d;
        pMVar37->u16CCTthr = MVar34;
        pMVar37 = pMVar37 + 1;
    } while (iVar56 != 0x10);
    pMVar19 = handle2->CCM.stAuto.stParaAPI[0].u16CCM;
    uVar54 = 0;
    do
    {
        uVar59 = 0;
        pMVar20 = pMVar19;
        do
        {
            if ((uVar59 & 3) == 3)
            {
                *pMVar20 = uVar54;
                uVar54 = 0;
            }
            else
            {
                uVar33 = *pMVar20;
                if (0xfff < *pMVar20)
                    uVar33 = uVar33 + 0xe000;
                uVar54 = uVar54 + uVar33;
            }
            uVar59 = uVar59 + 1;
            pMVar20 = pMVar20 + 1;
        } while (uVar59 != 0xc);
        pMVar19 = pMVar19 + 0xe;
    } while (pMVar19 != handle2->CCM.stManual.u16CCM + 1);
    uVar59 = 0;
    pMVar38 = &handle2->CCM.stManual;
    do
    {
        if ((uVar59 & 3) == 3)
        {
            pMVar38->u16CCM[0] = uVar54;
            uVar54 = 0;
        }
        else
        {
            MVar34 = pMVar38->u16CCM[0];
            if (0xfff < pMVar38->u16CCM[0])
                MVar34 = MVar34 + 0xe000;
            uVar54 = uVar54 + MVar34;
        }
        uVar59 = uVar59 + 1;
        pMVar38 = (MI_ISP_IQ_RgbMatrixManualAttr_t *)(pMVar38->u16CCM + 1);
    } while (uVar59 != 0xc);
    CamOsMemcpy(handle1->iq_api20.IQ_YCUVM10,handle1->iq.IQ_YCUVM10,0xa0);
    iVar56 = 0;
    CamOsMemcpy(handle1->iq_api20.IQ_ADJUV,handle1->iq.IQ_ADJUV,0x2d0);
    handle2->SAT.bEnable = E_SS_IQ_FALSE;
    handle2->SAT.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar76 = handle1->iq.IQ_ADJUV[0].data + 3;
    handle2->SAT.stManual.stParaAPI.u8SatAllStr = handle1->iq_sub.IQ_YCUVM10.data[4];
    pMVar83 = handle2->SAT.stAuto.stParaAPI[0].u8SatByYSFTAdv;
    handle2->SAT.stManual.stParaAPI.u8SatCoring = handle1->iq_sub.IQ_ADJUV.data[0x25];
    CamOsMemcpy(handle2->SAT.stManual.stParaAPI.u8SatByYSFTAdv,handle1->iq_sub.IQ_ADJUV.data + 3,5 );
    CamOsMemcpy(handle2->SAT.stManual.stParaAPI.u8SatByYLUTAdv,handle1->iq_sub.IQ_ADJUV.data + 0xd ,6);
    CamOsMemcpy(handle2->SAT.stManual.stParaAPI.u8SatBySSFTAdv,handle1->iq_sub.IQ_ADJUV.data + 8,5 );
    CamOsMemcpy(handle2->SAT.stManual.stParaAPI.u8SatBySLUTAdv, handle1->iq_sub.IQ_ADJUV.data + 0x19,6);
    do
    {
        ((MI_ISP_IQ_SaturationParam_t *)(pMVar83 + -1))->u8SatAllStr = handle1->iq.IQ_YCUVM10[iVar56 / 10].data[4];
        iVar56 = iVar56 + 10;
        pMVar83[0x16] = pMVar76[0x22];
        CamOsMemcpy(pMVar83,pMVar76,5);
        CamOsMemcpy(pMVar83 + 5,pMVar76 + 10,6);
        CamOsMemcpy(pMVar83 + 0xb,pMVar76 + 5,5);
        CamOsMemcpy(pMVar83 + 0x10,pMVar76 + 0x16,6);
        pMVar83 = pMVar83 + 0x18;
        pMVar76 = pMVar76 + 0x2d;
    } while (iVar56 != 0xa0);
    CamOsMemcpy(handle1->iq_api20.IQ_DOBC,handle1->iq.IQ_DOBC,0x5a0);
    handle2->DOBC.bEnable = E_SS_IQ_FALSE;
    handle2->DOBC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DOBC.stManual.stParaAPI.u16ValR = *(MI_U16 *)(handle1->iq_sub.IQ_DOBC.data + 3);
    handle2->DOBC.stManual.stParaAPI.u16ValGr = *(MI_U16 *)(handle1->iq_sub.IQ_DOBC.data + 5);
    handle2->DOBC.stManual.stParaAPI.u16ValGb = *(MI_U16 *)(handle1->iq_sub.IQ_DOBC.data + 7);
    handle2->DOBC.stManual.stParaAPI.u16ValB = *(MI_U16 *)(handle1->iq_sub.IQ_DOBC.data + 9);
    handle2->DOBC.stManual.stParaAPI.bValByYEn = (u32)handle1->iq_sub.IQ_DOBC.data[1];
    pMVar13 = u16ValByYR;
    pMVar24 = u16ValByYG;
    pMVar39 = u16ValByYB;
    pMVar76 = handle1->iq_sub.IQ_DOBC.data + 0x13;
    do
    {
        pMVar35 = pMVar76 + 4;
        *pMVar13 = *(MS_U16 *)pMVar76;
        *pMVar24 = *(MS_U16 *)(pMVar76 + 0x10);
        *pMVar39 = *(MS_U16 *)(pMVar76 + 0x20);
        pMVar13 = pMVar13 + 1;
        pMVar24 = pMVar24 + 1;
        pMVar39 = pMVar39 + 1;
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq_sub.IQ_DOBC.data + 0x33);
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u16ValByYR,u16ValByYR,0x10);
    iVar56 = 0;
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u16ValByYG,u16ValByYG,0x10);
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u16ValByYB,u16ValByYB,0x10);
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u8ValByYRSft,handle1->iq_sub.IQ_DOBC.data + 0x43, 7);
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u8ValByYGSft,handle1->iq_sub.IQ_DOBC.data + 0x4a, 7);
    CamOsMemcpy(handle2->DOBC.stManual.stParaAPI.u8ValByYBSft,handle1->iq_sub.IQ_DOBC.data + 0x51, 7);
    pMVar19 = handle2->DOBC.stAuto.stParaAPI[0].u16ValByYR;
    pMVar76 = handle1->iq.IQ_DOBC[0].data + 0x33;
    do
    {
        ((MI_ISP_IQ_DobcParam_t *)(pMVar19 + -6))->u16ValR = *(MI_U16 *)(pMVar76 + -0x30);
        pMVar19[-5] = *(MI_U16 *)(pMVar76 + -0x2e);
        pMVar19[-4] = *(MI_U16 *)(pMVar76 + -0x2c);
        pMVar19[-3] = *(MI_U16 *)(pMVar76 + -0x2a);
        pMVar13 = u16ValByYR;
        pMVar24 = u16ValByYG;
        pMVar39 = u16ValByYB;
        pMVar35 = pMVar76 + -0x20;
        do
        {
            pMVar92 = pMVar35;
            *pMVar13 = *(MS_U16 *)pMVar92;
            *pMVar24 = *(MS_U16 *)(pMVar92 + 0x10);
            *pMVar39 = *(MS_U16 *)(pMVar92 + 0x20);
            pMVar13 = pMVar13 + 1;
            pMVar24 = pMVar24 + 1;
            pMVar39 = pMVar39 + 1;
            pMVar35 = pMVar92 + 4;
        } while (pMVar92 + 4 != pMVar76);
        iVar56 = iVar56 + 0x5a;
        *(u32 *)(pMVar19 + -2) = (u32)pMVar92[-0x2e];
        CamOsMemcpy(pMVar19,u16ValByYR,0x10);
        CamOsMemcpy(pMVar19 + 8,u16ValByYG,0x10);
        CamOsMemcpy(pMVar19 + 0x10,u16ValByYB,0x10);
        CamOsMemcpy(pMVar19 + 0x18,pMVar92 + 0x14,7);
        CamOsMemcpy((MI_U8 *)((int)pMVar19 + 0x37),pMVar92 + 0x1b,7);
        CamOsMemcpy(pMVar19 + 0x1f,pMVar92 + 0x22,7);
        pMVar19 = pMVar19 + 0x2a;
        pMVar76 = pMVar92 + 0x5e;
    } while (iVar56 != 0x5a0);
    CamOsMemcpy(handle1->iq_api20.IQ_OBC_P1,handle1->iq.IQ_OBC_P1,0x140);
    handle2->OBC_P1.bEnable = E_SS_IQ_FALSE;
    handle2->OBC_P1.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->OBC_P1.stManual.stParaAPI.u16ValR = *(MI_U16 *)(handle1->iq_sub.IQ_OBC_P1.data + 2);
    handle2->OBC_P1.stManual.stParaAPI.u16ValGr = *(MI_U16 *)(handle1->iq_sub.IQ_OBC_P1.data + 4);
    handle2->OBC_P1.stManual.stParaAPI.u16ValGb = *(MI_U16 *)(handle1->iq_sub.IQ_OBC_P1.data + 6);
    handle2->OBC_P1.stManual.stParaAPI.u16ValB = *(MI_U16 *)(handle1->iq_sub.IQ_OBC_P1.data + 8);
    pMVar5 = &handle2->OBC_P1;
    pMVar76 = handle1->iq.IQ_OBC_P1[0].data + 2;
    do
    {
        pMVar40 = &pMVar5->stAuto;
        pMVar35 = pMVar76 + 0x14;
        pMVar5 = (MI_ISP_IQ_ObcType_t *)pMVar40->stParaAPI;
        pMVar40->stParaAPI[0].u16ValR = *(MI_U16 *)pMVar76;
        pMVar40->stParaAPI[0].u16ValGr = *(MI_U16 *)(pMVar76 + 2);
        pMVar40->stParaAPI[0].u16ValGb = *(MI_U16 *)(pMVar76 + 4);
        pMVar40->stParaAPI[0].u16ValB = *(MI_U16 *)(pMVar76 + 6);
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq.IQ_LSC[0].data + 2);
    handle2->FCOLOR.bEnable = E_SS_IQ_FALSE;
    handle2->FCOLOR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->FCOLOR.bDbgEn = (u32)(handle1->iq_sub.IQ_DM.data[4] != 0);
    handle2->FCOLOR.stManual.stParaAPI.u8ColorSpaceSel = handle1->iq_sub.IQ_DM.data[0x1d];
    handle2->FCOLOR.stManual.stParaAPI.u8Preserve = handle1->iq_sub.IQ_DM.data[0x20];
    handle2->FCOLOR.stManual.stParaAPI.u8Strength = handle1->iq_sub.IQ_DM.data[0x22];
    pMVar41 = &handle2->FCOLOR.stAuto;
    pMVar76 = handle1->iq.IQ_DM[0].data + 0x1d;
    do
    {
        pMVar35 = pMVar76 + 0x2e;
        pMVar41->stParaAPI[0].u8ColorSpaceSel = *pMVar76;
        pMVar41->stParaAPI[0].u8Preserve = pMVar76[3];
        pMVar41->stParaAPI[0].u8Strength = pMVar76[5];
        pMVar41 = (MI_ISP_IQ_FalseColorAutoAttr_t *)(pMVar41->stParaAPI + 1);
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq.IQ_CCM[0].data + 0x1d);
    CamOsMemcpy(handle1->iq_api20.IQ_ANTICT,handle1->iq.IQ_ANTICT,0x1a0);
    handle2->CR.bEnable = E_SS_IQ_FALSE;
    handle2->CR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar77 = handle2->CR.stManual.stParaAPI.u8StrengthByY;
    handle2->CR.stManual.stParaAPI.u8Strength = 31 - handle1->iq_sub.IQ_ANTICT.data[5];
    CamOsMemcpy(pMVar77,handle1->iq_sub.IQ_ANTICT.data + 9,0xf);
    handle2->CR.stManual.stParaAPI.u8Threshold = handle1->iq_sub.IQ_ANTICT.data[4];
    handle2->CR.stManual.stParaAPI.u16Offset = *(MI_U16 *)(handle1->iq_sub.IQ_ANTICT.data + 6);
    pMVar76 = handle1->iq.IQ_ANTICT[0].data + 9;
    pMVar83 = handle2->CR.stAuto.stParaAPI[0].u8StrengthByY;
    do
    {
        ((MI_ISP_IQ_CrosstalkParam_t *)(pMVar83 + -1))->u8Strength = 31 - pMVar76[-4];
        CamOsMemcpy(pMVar83,pMVar76,0xf);
        pMVar12 = pMVar83 + 0x14;
        pMVar83[0xf] = pMVar76[-5];
        *(MI_U16 *)(pMVar83 + 0x11) = *(MI_U16 *)(pMVar76 + -3);
        pMVar76 = pMVar76 + 0x1a;
        pMVar83 = pMVar12;
    } while (pMVar12 != pMVar77);
    handle2->HUE.bEnable = E_SS_IQ_FALSE;
    handle2->HUE.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->HUE.stManual.stParaAPI.u32Lev = 0x32;
    pMVar42 = &handle2->HUE.stAuto;
    do
    {
        pMVar6 = pMVar42->stParaAPI;
        pMVar42->stParaAPI[0].u32Lev = 0x32;
        pMVar42 = (MI_ISP_IQ_HueAutoAttr_t *)(pMVar6 + 1);
    } while ((MI_ISP_IQ_HueAutoAttr_t *)(pMVar6 + 1) != (MI_ISP_IQ_HueAutoAttr_t *)&handle2->HUE.stManual);
    handle2->BRI.bEnable = E_SS_IQ_FALSE;
    handle2->BRI.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->BRI.stManual.stParaAPI.u32Lev = 0x32;
    pMVar60 = &handle2->BRI.stAuto;
    do
    {
        pMVar6 = pMVar60->stParaAPI;
        pMVar60->stParaAPI[0].u32Lev = 0x32;
        pMVar60 = (MI_ISP_IQ_BrightnessAutoAttr_t *)(pMVar6 + 1);
    } while ((MI_ISP_IQ_BrightnessAutoAttr_t *)(pMVar6 + 1) != (MI_ISP_IQ_BrightnessAutoAttr_t *)&handle2->BRI.stManual);
    handle2->LIG.bEnable = E_SS_IQ_FALSE;
    handle2->LIG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->LIG.stManual.stParaAPI.u32Lev = 0x32;
    pMVar61 = &handle2->LIG.stAuto;
    do
    {
        pMVar6 = pMVar61->stParaAPI;
        pMVar61->stParaAPI[0].u32Lev = 0x32;
        pMVar61 = (MI_ISP_IQ_LightnessAutoAttr_t *)(pMVar6 + 1);
    } while ((MI_ISP_IQ_LightnessAutoAttr_t *)(pMVar6 + 1) != (MI_ISP_IQ_LightnessAutoAttr_t *)&handle2->LIG.stManual);
    handle2->CST.bEnable = E_SS_IQ_FALSE;
    handle2->CST.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->CST.stManual.stParaAPI.u32Lev = 0x32;
    pMVar62 = &handle2->CST.stAuto;
    do
    {
        pMVar6 = pMVar62->stParaAPI;
        pMVar62->stParaAPI[0].u32Lev = 0x32;
        pMVar62 = (MI_ISP_IQ_ContrastAutoAttr_t *)(pMVar6 + 1);
    } while ((MI_ISP_IQ_ContrastAutoAttr_t *)(pMVar6 + 1) != (MI_ISP_IQ_ContrastAutoAttr_t *)&handle2->CST.stManual);
    CamOsMemcpy(handle1->iq_api20.IQ_GAMA_C2A_ISP,handle1->iq.IQ_GAMA_C2A_ISP,0x6060);
    handle2->GMA.bEnable = E_SS_IQ_FALSE;
    handle2->GMA.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar43 = &handle2->GMA.stManual;
    pMVar76 = handle1->iq_sub.IQ_HSV.data + 0x1aa;
    do
    {
        pMVar35 = pMVar76 + 2;
        pMVar43->stParaAPI.u16LutR[0] = *(MI_U16 *)pMVar35;
        pMVar43->stParaAPI.u16LutG[0] = *(MI_U16 *)(pMVar76 + 0x202);
        pMVar43->stParaAPI.u16LutB[0] = *(MI_U16 *)(pMVar76 + 0x402);
        pMVar43 = (MI_ISP_IQ_RgbGammaManualAttr_t *)(pMVar43->stParaAPI.u16LutR + 1);
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq_sub.IQ_GAMA_C2A_ISP.data + 0x1ff);
    pMVar76 = handle1->iq.IQ_GAMA_C2A_ISP[0].data + 0x1ff;
    pMVar25 = &handle2->GMA.stAuto;
    iVar56 = 0;
    pMVar35 = pMVar76;
    do
    {
        pMVar19 = (MI_U16 *)(pMVar35 + -0x200);
        pMVar79 = pMVar25;
        do
        {
            pMVar20 = pMVar19;
            pMVar19 = pMVar20 + 1;
            pMVar79->stParaAPI[0].u16LutR[0] = *pMVar19;
            pMVar79->stParaAPI[0].u16LutG[0] = pMVar20[0x101];
            pMVar79->stParaAPI[0].u16LutB[0] = pMVar20[0x201];
            pMVar79 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(pMVar79->stParaAPI[0].u16LutR + 1);
        } while (pMVar19 != (MI_U16 *)pMVar35);
        iVar56 = iVar56 + 0x606;
        pMVar25 = (MI_ISP_IQ_RgbGammaAutoAttr_t *)(pMVar25->stParaAPI + 1);
        pMVar35 = (MS_U8 *)(pMVar20 + 0x304);
    } while (iVar56 != 0x6060);
    pMVar19 = handle2->ADAPT_GMA.u16BTGamma;
    do
    {
        handle2->ADAPT_GMA.bEnable = E_SS_IQ_FALSE;
        pMVar76 = pMVar76 + 2;
        MVar34 = *(MI_U16 *)pMVar76;
        pMVar20 = pMVar19 + 1;
        *pMVar19 = MVar34;
        pMVar19[0x100] = MVar34;
        pMVar19 = pMVar20;
    } while (pMVar20 != handle2->ADAPT_GMA.u16DTGamma);
    handle2->CTG.bEnable = E_SS_IQ_FALSE;
    handle2->CTG_Flag.uEnable_pre = 0;
    handle2->CTG_Flag.uGrayToColor = 0;
    handle2->CTG_Flag.uColorToGray = 0;
    handle2->CTG_Flag.uKeepColor = 1;
    handle2->CTG_Flag.uKeepGray = 0;
    CamOsMemcpy(handle1->iq_api20.IQ_GNR,handle1->iq.IQ_GNR,0x1260);
    handle2->GNR.bEnable = E_SS_IQ_FALSE;
    handle2->GNR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->GNR.u8DbgMode = handle1->iq_sub.IQ_GNR.data[4];
    iVar56 = 0xc - (u32)handle1->iq_sub.IQ_GNR.data[0xa7];
    handle2->GNR.stManual.stParaAPI.u8HotPixCnt = (u8)iVar56 & ~(u8)(iVar56 >> 0x1f);
    handle2->GNR.stManual.stParaAPI.u8DarkPixCnt = handle1->iq_sub.IQ_GNR.data[0xa8];
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8HotPix,handle1->iq_sub.IQ_GNR.data + 0x67,4);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8DarkPix,handle1->iq_sub.IQ_GNR.data + 0x6b,4);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u16EdgeThByLuma,handle1->iq_sub.IQ_GNR.data + 0xd9 ,0x10);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8LumaSft,handle1->iq_sub.IQ_GNR.data + 0xe9,7);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot,handle1->iq_sub.IQ_GNR.data + 0x47, 0x10);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByMot1,handle1->iq_sub.IQ_GNR.data + 0x57, 0x10);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByRadius_Sft, handle1->iq_sub.IQ_GNR.data + 0xaa,5);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8EdgeThByRadius, handle1->iq_sub.IQ_GNR.data + 0xd2,6);
    iVar56 = 0x80 - (u32)handle1->iq_sub.IQ_GNR.data[0xcf];
    handle2->GNR.stManual.stParaAPI.u8SF1_str = (u8)iVar56 & ~(u8)(iVar56 >> 0x1f);
    iVar56 = 0x80 - (u32)handle1->iq_sub.IQ_GNR.data[0xd0];
    handle2->GNR.stManual.stParaAPI.u8SF2_str = (u8)iVar56 & ~(u8)(iVar56 >> 0x1f);
    handle2->GNR.stManual.stParaAPI.u8SF3_KerStr = handle1->iq_sub.IQ_GNR.data[0x35];
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8SF3_KerWei,handle1->iq_sub.IQ_GNR.data + 0x37, 0x10);
    pMVar76 = handle1->iq_sub.IQ_GNR.data + 0x21;
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF3_StrByLuma;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar76) & ~(u8)((int)(0x80 - (u32)*pMVar76) >> 0x1f);
        pMVar76 = pMVar35;
        pMVar83 = pMVar83 + 1;
    } while (pMVar35 != handle1->iq_sub.IQ_GNR.data + 0x29);
    pMVar76 = handle1->iq_sub.IQ_GNR.data + 0xbf;
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF3_StrByMot;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar76) & ~(u8)((int)(0x80 - (u32)*pMVar76) >> 0x1f);
        pMVar76 = pMVar35;
        pMVar83 = pMVar83 + 1;
    } while (pMVar35 != handle1->iq_sub.IQ_GNR.data + 0xcf);
    pMVar76 = handle1->iq_sub.IQ_GNR.data + 0x7f;
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF3_StrByHue;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar76) & ~(u8)((int)(0x80 - (u32)*pMVar76) >> 0x1f);
        pMVar76 = pMVar35;
        pMVar83 = pMVar83 + 1;
    } while (pMVar35 != handle1->iq_sub.IQ_GNR.data + 0x97);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8SF3_StrByHue_SatTh,pMVar35,2);
    pMVar76 = handle1->iq_sub.IQ_GNR.data + 0xfd;
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF3_StrByDir;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar76) & ~(u8)((int)(0x80 - (u32)*pMVar76) >> 0x1f);
        pMVar76 = pMVar35;
        pMVar83 = pMVar83 + 1;
    } while (pMVar35 != handle1->iq_sub.IQ_GNR.data + 0x105);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8SF3_StrByDir_Sft,pMVar35,7);
    handle2->GNR.stManual.stParaAPI.u8SF4_KerStr = handle1->iq_sub.IQ_GNR.data[0xd1];
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8SF4_KerWei,handle1->iq_sub.IQ_GNR.data + 0x6f, 0x10);
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF4_StrByLuma;
    pMVar76 = handle1->iq_sub.IQ_GNR.data + 0x10c;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar76) & ~(u8)((int)(0x80 - (u32)*pMVar76) >> 0x1f);
        pMVar83 = pMVar83 + 1;
        pMVar76 = pMVar35;
    } while (pMVar35 != handle1->iq_sub.IQ_GNR.data + 0x114);
    pMVar83 = handle2->GNR.stManual.stParaAPI.u8SF4_StrByLuma + 7;
    do
    {
        pMVar83 = pMVar83 + 1;
        pMVar76 = pMVar35 + 1;
        *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
        pMVar35 = pMVar76;
    } while (pMVar76 != handle1->iq_sub.IQ_GNR.data + 0x124);
    pMVar76 = handle1->iq.IQ_GNR[0].data + 0x31;
    handle2->GNR.stManual.stParaAPI.u16Strength[0] = *(MI_U16 *)(handle1->iq_sub.IQ_GNR.data + 0x31);
    handle2->GNR.stManual.stParaAPI.u16Strength[1] = *(MI_U16 *)(handle1->iq_sub.IQ_GNR.data + 0x33);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByMot,handle1->iq_sub.IQ_GNR.data + 0x11 ,0x10);
    CamOsMemcpy(handle2->GNR.stManual.stParaAPI.u8StrengthByLuma, handle1->iq_sub.IQ_GNR.data + 0xf0,8);
    handle2->GNR.stManual.stParaAPI.u8CombinationRatio = handle1->iq_sub.IQ_GNR.data[0x36];
    pIVar81 = handle2;
    piVar89 = handle1;
    do
    {
        pIVar81->GNR.stAuto.stParaAPI[0].u8HotPixCnt = (u8)(0xc - (u32)pMVar76[0x76]) & ~(u8)((int)(0xc - (u32)pMVar76[0x76]) >> 0x1f);
        pIVar81->GNR.stAuto.stParaAPI[0].u8DarkPixCnt = pMVar76[0x77];
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8HotPix,piVar89->iq.IQ_GNR[0].data + 0x67,4);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8DarkPix,piVar89->iq.IQ_GNR[0].data + 0x6b,4);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u16EdgeThByLuma, piVar89->iq.IQ_GNR[0].data + 0xd9,0x10);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8LumaSft,piVar89->iq.IQ_GNR[0].data + 0xe9,7);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8EdgeThByMot,piVar89->iq.IQ_GNR[0].data + 0x47 ,0x10);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8EdgeThByMot1, piVar89->iq.IQ_GNR[0].data + 0x57,0x10);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8EdgeThByRadius_Sft, piVar89->iq.IQ_GNR[0].data + 0xaa,5);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8EdgeThByRadius, piVar89->iq.IQ_GNR[0].data + 0xd2,6);
        pIVar81->GNR.stAuto.stParaAPI[0].u8SF1_str = (u8)(0x80 - (u32)pMVar76[0x9e]) & ~(u8)((int)(0x80 - (u32)pMVar76[0x9e]) >> 0x1f);
        pIVar81->GNR.stAuto.stParaAPI[0].u8SF2_str = (u8)(0x80 - (u32)pMVar76[0x9f]) & ~(u8)((int)(0x80 - (u32)pMVar76[0x9f]) >> 0x1f);
        pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_KerStr = pMVar76[4];
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_KerWei,piVar89->iq.IQ_GNR[0].data + 0x37, 0x10);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0x21;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByLuma;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 8);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0xbf;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByMot;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 0x10);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0x7f;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByHue;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 0x18);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByHue_SatTh, piVar89->iq.IQ_GNR[0].data + 0x97,2);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0xfd;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByDir;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 8);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8SF3_StrByDir_Sft, piVar89->iq.IQ_GNR[0].data + 0x105,7);
        pIVar81->GNR.stAuto.stParaAPI[0].u8SF4_KerStr = pMVar76[0xa0];
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8SF4_KerWei,piVar89->iq.IQ_GNR[0].data + 0x6f, 0x10);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0x10c;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF4_StrByLuma;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 8);
        iVar56 = 0;
        pMVar35 = piVar89->iq.IQ_GNR[0].data + 0x114;
        pMVar83 = pIVar81->GNR.stAuto.stParaAPI[0].u8SF4_StrByMot;
        do
        {
            iVar56 = iVar56 + 1;
            *pMVar83 = (u8)(0x80 - (u32)*pMVar35) & ~(u8)((int)(0x80 - (u32)*pMVar35) >> 0x1f);
            pMVar35 = pMVar35 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar56 != 0x10);
        piVar90 = (iq_handle_t *)((int)piVar89->iq.GainTbl0 + 0x22);
        pIVar81->GNR.stAuto.stParaAPI[0].u16Strength[0] = *(MI_U16 *)pMVar76;
        pIVar81->GNR.stAuto.stParaAPI[0].u16Strength[1] = *(MI_U16 *)(pMVar76 + 2);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8StrengthByMot, piVar89->iq.IQ_GNR[0].data + 0x11,0x10);
        CamOsMemcpy(pIVar81->GNR.stAuto.stParaAPI[0].u8StrengthByLuma, piVar89->iq.IQ_GNR[0].data + 0xf0,8);
        pMVar35 = pMVar76 + 5;
        pMVar76 = pMVar76 + 0x126;
        pIVar81->GNR.stAuto.stParaAPI[0].u8CombinationRatio = *pMVar35;
        pIVar81 = (IQAPI20_t *)&pIVar81->DM.stAuto.stParaAPI[6].bDetailIntpEn;
        piVar89 = piVar90;
    } while (piVar90 != (iq_handle_t *)(handle1->iq.IQ_NR3D[3].data + 0x34c));
    CamOsMemcpy(handle1->iq_api20.IQ_HSV,handle1->iq.IQ_HSV,0x1ab0);
    handle2->HSV.bEnable = E_SS_IQ_FALSE;
    pMVar86 = handle1->iq_sub.IQ_HSV.data + 0x3f;
    handle2->HSV.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar30 = handle1->iq_sub.IQ_HSV.data + 0x116;
    handle2->HSV.u8DebugMode = 0;
    pMVar92 = handle1->iq_sub.IQ_HSV.data + 0xce;
    pMVar76 = pMVar92;
    pMVar63 = &handle2->HSV.stManual;
    pMVar35 = pMVar86;
    do
    {
        pMVar63->stParaAPI.s16HueByHueLut[0] = *(MI_S16 *)(pMVar76 + 0x93);
        pMVar63->stParaAPI.u16SatByHueLut[0] = (u16)*pMVar35;
        pMVar14 = pMVar76 + 2;
        pMVar63->stParaAPI.s16YByHueLut[0] = *(MI_S16 *)pMVar14;
        pMVar63->stParaAPI.s16HueByHueLut_ByIso[0] = *(MI_S16 *)(pMVar76 + 0x93);
        pMVar63->stParaAPI.u16SatByHueLut_ByIso[0] = (u16)*pMVar35;
        pMVar63->stParaAPI.s16YByHueLut_ByIso[0] = *(MI_S16 *)pMVar14;
        pMVar76 = pMVar14;
        pMVar63 = (MI_ISP_IQ_HsvManualAttr_t *)(pMVar63->stParaAPI.s16HueByHueLut + 1);
        pMVar35 = pMVar35 + 1;
    } while (pMVar14 != pMVar30);
    pMVar87 = handle1->iq_sub.IQ_HSV.data + 0x1a;
    pMVar91 = handle1->iq_sub.IQ_HSV.data + 0x61;
    pMVar14 = handle1->iq_sub.IQ_HSV.data + 0x23;
    pMVar19 = handle2->HSV.stManual.stParaAPI.u16HueBySatLut;
    pMVar76 = pMVar87;
    pMVar35 = pMVar91;
    do
    {
        pMVar85 = pMVar76 + 1;
        *pMVar19 = (u16)*pMVar76;
        pMVar64 = pMVar35 + 2;
        pMVar19[0x36] = *(u16 *)pMVar64;
        pMVar19[0x48] = *(u16 *)(pMVar35 + 0x38);
        pMVar19[0x75] = (u16)pMVar76[0x100];
        pMVar19[0xab] = (u16)*pMVar76;
        pMVar19[0xe1] = *(u16 *)pMVar64;
        pMVar19[0xf3] = *(u16 *)(pMVar35 + 0x38);
        pMVar19[0x120] = (u16)pMVar76[0x100];
        pMVar19 = pMVar19 + 1;
        pMVar76 = pMVar85;
        pMVar35 = pMVar64;
    } while (pMVar85 != pMVar14);
    pMVar35 = handle1->iq_sub.IQ_HSV.data + 0x2c;
    pMVar20 = handle2->HSV.stManual.stParaAPI.u16HueByYLut;
    pMVar19 = pMVar20;
    pMVar76 = pMVar14;
    do
    {
        pMVar64 = pMVar76 + 1;
        *pMVar19 = (u16)*pMVar76;
        pMVar19[0x36] = (u16)pMVar76[0x93];
        pMVar19[0x75] = (u16)pMVar76[0x100];
        pMVar19[0xab] = (u16)*pMVar76;
        pMVar19[0xe1] = (u16)pMVar76[0x93];
        pMVar19[0x120] = (u16)pMVar76[0x100];
        pMVar19 = pMVar19 + 1;
        pMVar76 = pMVar64;
    } while (pMVar64 != pMVar35);
    handle2->HSV.stManual.stParaAPI.bVibranceEn = E_SS_IQ_FALSE;
    handle2->HSV.stManual.stParaAPI.u16GrayProtectTh = *(MI_U16 *)(handle1->iq_sub.IQ_HSV.data + 0x147);
    handle2->HSV.stManual.stParaAPI.u8GrayProtectStrength = '?' - handle1->iq_sub.IQ_HSV.data[0x14a];
    pMVar19 = handle2->HSV.stAuto.stParaAPI[0].u16HueByYLut;
    do
    {
        pMVar76 = pMVar92;
        pMVar44 = (MI_ISP_IQ_HsvParam_t *)(pMVar19 + -0x2d);
        pMVar64 = pMVar86;
        do
        {
            pMVar44->s16HueByHueLut[0] = *(u16 *)(pMVar76 + 0x93);
            pMVar44->u16SatByHueLut[0] = (u16)*pMVar64;
            pMVar85 = pMVar76 + 2;
            pMVar44->s16YByHueLut[0] = *(MI_S16 *)pMVar85;
            pMVar44->s16HueByHueLut_ByIso[0] = *(MI_S16 *)(pMVar76 + 0x93);
            pMVar44->u16SatByHueLut_ByIso[0] = (u16)*pMVar64;
            pMVar44->s16YByHueLut_ByIso[0] = *(MI_S16 *)pMVar85;
            pMVar76 = pMVar85;
            pMVar44 = (MI_ISP_IQ_HsvParam_t *)(pMVar44->s16HueByHueLut + 1);
            pMVar64 = pMVar64 + 1;
        } while (pMVar85 != pMVar30);
        pMVar76 = pMVar87;
        pMVar45 = pMVar19 + -9;
        pMVar64 = pMVar91;
        do
        {
            pMVar26 = pMVar76 + 1;
            *pMVar45 = (u16)*pMVar76;
            pMVar85 = pMVar64 + 2;
            pMVar45[0x36] = *(u16 *)pMVar85;
            pMVar45[0x48] = *(u16 *)(pMVar64 + 0x38);
            pMVar45[0x75] = (u16)pMVar76[0x100];
            pMVar45[0xab] = (u16)*pMVar76;
            pMVar45[0xe1] = *(u16 *)pMVar85;
            pMVar45[0xf3] = *(u16 *)(pMVar64 + 0x38);
            pMVar45[0x120] = (u16)pMVar76[0x100];
            pMVar27 = pMVar19;
            pMVar76 = pMVar26;
            pMVar46 = pMVar14;
            pMVar45 = pMVar45 + 1;
            pMVar64 = pMVar85;
        } while (pMVar26 != pMVar14);
        do
        {
            pMVar76 = pMVar46 + 1;
            *pMVar27 = (u16)*pMVar46;
            pMVar27[0x36] = (u16)pMVar46[0x93];
            pMVar27[0x75] = (u16)pMVar46[0x100];
            pMVar27[0xab] = (u16)*pMVar46;
            pMVar27[0xe1] = (u16)pMVar46[0x93];
            pMVar27[0x120] = (u16)pMVar46[0x100];
            pMVar27 = pMVar27 + 1;
            pMVar46 = pMVar76;
        } while (pMVar76 != pMVar35);
        pMVar45 = pMVar19 + 0x15a;
        *(MI_ISP_IQ_Bool_e *)(pMVar19 + 0x129) = E_SS_IQ_FALSE;
        pMVar19[300] = *(u16 *)(handle1->iq_sub.IQ_HSV.data + 0x147);
        *(MI_U8 *)(pMVar19 + 299) = '?' - handle1->iq_sub.IQ_HSV.data[0x14a];
        pMVar19 = pMVar45;
    } while (pMVar45 != pMVar20);
    pMVar13 = u16ValByYB;
    puVar72 = (void *)s_au16Init0;
    do
    {
        puVar65 = puVar72 + 2;
        uVar28 = puVar72[1];
        *(u32 *)pMVar13 = *puVar72;
        *(u32 *)(pMVar13 + 2) = uVar28;
        pMVar13 = pMVar13 + 4;
        puVar72 = puVar65;
    } while (puVar65 != (void *)((u8 *)s_au16Init0 + 32));
    CamOsMemcpy(handle1->iq_api20.IQ_YEE,handle1->iq.IQ_YEE,0x2050);
    handle2->SHP.bEnable = E_SS_IQ_FALSE;
    handle2->SHP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->SHP.bDbgEn = (u32)handle1->iq_sub.IQ_YEE.data[0x19f];
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[0] = handle1->iq_sub.IQ_YEE.data[10];
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[1] = handle1->iq_sub.IQ_YEE.data[0xc];
    handle2->SHP.stManual.stParaAPI.u8SharpnessUD[2] = handle1->iq_sub.IQ_YEE.data[0xe];
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[0] = handle1->iq_sub.IQ_YEE.data[9];
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[1] = handle1->iq_sub.IQ_YEE.data[0xb];
    handle2->SHP.stManual.stParaAPI.u8SharpnessD[2] = handle1->iq_sub.IQ_YEE.data[0xd];
    handle2->SHP.stManual.stParaAPI.u8StateByGain[0] = handle1->iq_sub.IQ_YEE.data[0x53];
    handle2->SHP.stManual.stParaAPI.u8StateByOffset[0] = handle1->iq_sub.IQ_YEE.data[0x52];
    handle2->SHP.stManual.stParaAPI.u8StateByGain[1] = handle1->iq_sub.IQ_YEE.data[0x50];
    handle2->SHP.stManual.stParaAPI.u8StateByOffset[1] = handle1->iq_sub.IQ_YEE.data[0x4f];
    handle2->SHP.stManual.stParaAPI.u16UDWeiByState[0] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x5d);
    handle2->SHP.stManual.stParaAPI.u16UDWeiByState[1] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x5f);
    handle2->SHP.stManual.stParaAPI.u16UDWeiByState[2] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x61);
    handle2->SHP.stManual.stParaAPI.u16UDWeiByState[3] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 99);
    handle2->SHP.stManual.stParaAPI.u16DWeiByState[0] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x55);
    handle2->SHP.stManual.stParaAPI.u16DWeiByState[1] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x57);
    handle2->SHP.stManual.stParaAPI.u16DWeiByState[2] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x59);
    handle2->SHP.stManual.stParaAPI.u16DWeiByState[3] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x5b);
    handle2->SHP.stManual.stParaAPI.u16EdgeGain = *(MI_U16 *)(handle1->iq_sub.IQ_YEE.data + 0x115) ;
    handle2->SHP.stManual.stParaAPI.u8DerRmNRCnt[0] = handle1->iq_sub.IQ_YEE.data[0x18d];
    handle2->SHP.stManual.stParaAPI.u8DerRmNRCnt[1] = handle1->iq_sub.IQ_YEE.data[0x18c];
    handle2->SHP.stManual.stParaAPI.u8BranchStrength = handle1->iq_sub.IQ_YEE.data[0x1d1];
    handle2->SHP.stManual.stParaAPI.bROIEn = (u32)handle1->iq_sub.IQ_YEE.data[6];
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8StdvByY,handle1->iq_sub.IQ_YEE.data + 0x88,9);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8StdvByMot,handle1->iq_sub.IQ_YEE.data + 0x78, 0x10);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u16UDWeiByMot,handle1->iq_sub.IQ_YEE.data + 0x2f, 0x20);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u16DWeiByMot,handle1->iq_sub.IQ_YEE.data + 0xf, 0x20);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8UDGainByStd,handle1->iq_sub.IQ_YEE.data + 0xb8,7 );
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8DGainByStd,handle1->iq_sub.IQ_YEE.data + 0xab,7) ;
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u16UDEdgeKillLutUp, handle1->iq_sub.IQ_YEE.data + 0xe7,0xe);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u16DEdgeKillLutUp, handle1->iq_sub.IQ_YEE.data + 0xc5,0xe);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u16DRatioByState, handle1->iq_sub.IQ_YEE.data + 0x66,0x12);
    pMVar76 = handle1->iq_sub.IQ_YEE.data + 0xd1;
    pMVar19 = handle2->SHP.stManual.stParaAPI.u16UDEdgeKillLutDown;
    do
    {
        *pMVar19 = -*(short *)(pMVar76 + 0x24);
        pMVar76 = pMVar76 + 2;
        pMVar19[0xe] = -*(short *)pMVar76;
        pMVar19 = pMVar19 + 1;
    } while (pMVar76 != handle1->iq_sub.IQ_YEE.data + 0xdf);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8GainByStd,handle1->iq_sub.IQ_YEE.data + 0x1a4,7) ;
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8GainByStdSft,handle1->iq_sub.IQ_YEE.data + 0x1ab ,6);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8CorByY,handle1->iq_sub.IQ_YEE.data + 0x103,9);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8SclByY,handle1->iq_sub.IQ_YEE.data + 0x117,9);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8GainByMot,handle1->iq_sub.IQ_YEE.data + 0x18e, 0x10);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8DerOverShootGain, handle1->iq_sub.IQ_YEE.data + 0x16e,7);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8DerUnderShootGain, handle1->iq_sub.IQ_YEE.data + 0x175,7);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8DerGainByMot,handle1->iq_sub.IQ_YEE.data + 0x17c ,0x10);
    CamOsMemset(u16ValByYG,0,0x12);
    puVar15 = u16ValByYG;
    iVar56 = 1;
    do
    {
        if (iVar56 == 1)
        {
            u16ValByYG[1] = u16ValByYB[handle1->iq_sub.IQ_YEE.data[0x160]];
        }
        else
        {
            uVar59 = (u32)u16ValByYB[handle1->iq_sub.IQ_YEE.data[iVar56 + 0x15f]] + (u32)*puVar15;
            if (0xfffe < uVar59)
                uVar59 = 0xffff;
            puVar15[1] = (u16)uVar59;
        }
        iVar56 = iVar56 + 1;
        puVar15 = puVar15 + 1;
    } while (iVar56 != 9);
    pMVar76 = handle1->iq_sub.IQ_YEE.data + 0x13a;
    pMVar19 = handle2->SHP.stManual.stParaAPI.u16DerOverShootLimitByY;
    puVar15 = u16ValByYG;
    do
    {
        uVar54 = *puVar15;
        pMVar35 = pMVar76 + 2;
        iVar56 = (u32)*(u16 *)pMVar35 - (u32)uVar54;
        if (iVar56 < 0)
        {
            MVar34 = 0;
        }
        else
        {
            if (0x7fe < iVar56)
                iVar56 = 0x7ff;
            MVar34 = (MI_U16)iVar56;
        }
        *pMVar19 = MVar34;
        iVar56 = (u32)uVar54 - (u32)*(u16 *)(pMVar76 + 0x14);
        if (iVar56 < 0)
        {
            MVar34 = 0;
        }
        else
        {
            if (0x7fe < iVar56)
                iVar56 = 0x7ff;
            MVar34 = (MI_U16)iVar56;
        }
        pMVar19[9] = MVar34;
        pMVar76 = pMVar35;
        pMVar19 = pMVar19 + 1;
        puVar15 = puVar15 + 1;
    } while (handle1->iq_sub.IQ_YEE.data + 0x14c != pMVar35);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8StrengthByHue, handle1->iq_sub.IQ_YEE.data + 0x1b1,0x18);
    pMVar76 = handle1->iq.IQ_YEE[0].data + 6;
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8StrengthBySat, handle1->iq_sub.IQ_YEE.data + 0x1c9,2);
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8BranchGainByStd, handle1->iq_sub.IQ_YEE.data + 0x1d8,7);
    pMVar80 = &handle2->SHP.stAuto;
    CamOsMemcpy(handle2->SHP.stManual.stParaAPI.u8ROIStr,handle1->iq_sub.IQ_YEE.data + 0x9d,8);
    local_84 = handle1->iq.IQ_YEE[0].data + 0x14c;
    local_88 = handle1->iq.IQ_YEE[0].data + 0x15f;
    local_98 = handle1->iq.IQ_YEE[0].data + 0xdf;
    local_8c = NULL;
    pIVar81 = handle2;
    piVar89 = handle1;
    do
    {
        pMVar80->stParaAPI[0].u8SharpnessUD[0] = pMVar76[4];
        pMVar80->stParaAPI[0].u8SharpnessUD[1] = pMVar76[6];
        pMVar80->stParaAPI[0].u8SharpnessUD[2] = pMVar76[8];
        pMVar80->stParaAPI[0].u8SharpnessD[0] = pMVar76[3];
        pMVar80->stParaAPI[0].u8SharpnessD[1] = pMVar76[5];
        pMVar80->stParaAPI[0].u8SharpnessD[2] = pMVar76[7];
        pMVar80->stParaAPI[0].u8StateByGain[0] = pMVar76[0x4d];
        pMVar80->stParaAPI[0].u8StateByOffset[0] = pMVar76[0x4c];
        pMVar80->stParaAPI[0].u8StateByGain[1] = pMVar76[0x4a];
        pMVar80->stParaAPI[0].u8StateByOffset[1] = pMVar76[0x49];
        pMVar80->stParaAPI[0].u16UDWeiByState[0] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x5d);
        pMVar80->stParaAPI[0].u16UDWeiByState[1] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x5f);
        pMVar80->stParaAPI[0].u16UDWeiByState[2] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x61);
        pMVar80->stParaAPI[0].u16UDWeiByState[3] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 99);
        pMVar80->stParaAPI[0].u16DWeiByState[0] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x55);
        pMVar80->stParaAPI[0].u16DWeiByState[1] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x57);
        pMVar80->stParaAPI[0].u16DWeiByState[2] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x59);
        pMVar80->stParaAPI[0].u16DWeiByState[3] = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x5b);
        pMVar80->stParaAPI[0].u16EdgeGain = *(MI_U16 *)(piVar89->iq.IQ_YEE[0].data + 0x115);
        pMVar80->stParaAPI[0].u8DerRmNRCnt[0] = pMVar76[0x187];
        pMVar80->stParaAPI[0].u8DerRmNRCnt[1] = pMVar76[0x186];
        pMVar80->stParaAPI[0].u8BranchStrength = pMVar76[0x1cb];
        pMVar80->stParaAPI[0].bROIEn = (u32)*pMVar76;
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8StdvByY,piVar89->iq.IQ_YEE[0].data + 0x88,9);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8StdvByMot,piVar89->iq.IQ_YEE[0].data + 0x78, 0x10);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u16UDWeiByMot,piVar89->iq.IQ_YEE[0].data + 0x2f ,0x20);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u16DWeiByMot,piVar89->iq.IQ_YEE[0].data + 0xf, 0x20);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8UDGainByStd,piVar89->iq.IQ_YEE[0].data + 0xb8 ,7);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8DGainByStd,piVar89->iq.IQ_YEE[0].data + 0xab, 7);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u16UDEdgeKillLutUp, piVar89->iq.IQ_YEE[0].data + 0xe7,0xe);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u16DEdgeKillLutUp, piVar89->iq.IQ_YEE[0].data + 0xc5,0xe);
        pMVar35 = piVar89->iq.IQ_YEE[0].data + 0xd1;
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u16DRatioByState, piVar89->iq.IQ_YEE[0].data + 0x66,0x12);
        pMVar19 = pIVar81->SHP.stAuto.stParaAPI[0].u16UDEdgeKillLutDown;
        do
        {
            *pMVar19 = -*(short *)(pMVar35 + 0x24);
            pMVar35 = pMVar35 + 2;
            pMVar19[0xe] = -*(short *)pMVar35;
            pMVar19 = pMVar19 + 1;
        } while (pMVar35 != local_98);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8GainByStd,piVar89->iq.IQ_YEE[0].data + 0x1a4, 7);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8GainByStdSft, piVar89->iq.IQ_YEE[0].data + 0x1ab,6);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8CorByY,piVar89->iq.IQ_YEE[0].data + 0x103,9);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8SclByY,piVar89->iq.IQ_YEE[0].data + 0x117,9);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8GainByMot,piVar89->iq.IQ_YEE[0].data + 0x18e, 0x10);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8DerOverShootGain, piVar89->iq.IQ_YEE[0].data + 0x16e,7);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8DerUnderShootGain, piVar89->iq.IQ_YEE[0].data + 0x175,7);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8DerGainByMot, piVar89->iq.IQ_YEE[0].data + 0x17c,0x10);
        CamOsMemset(u16ValByYG,0,0x12);
        puVar15 = u16ValByYG;
        iVar56 = 1;
        do
        {
            if (iVar56 == 1)
            {
                u16ValByYG[1] = u16ValByYB[pMVar76[0x15a]];
            }
            else
            {
                uVar59 = (u32)u16ValByYB[local_88[iVar56]] + (u32)*puVar15;
                if (0xfffe < uVar59)
                    uVar59 = 0xffff;
                puVar15[1] = (u16)uVar59;
            }
            iVar56 = iVar56 + 1;
            puVar15 = puVar15 + 1;
        } while (iVar56 != 9);
        puVar15 = u16ValByYG;
        pMVar19 = pIVar81->SHP.stAuto.stParaAPI[0].u16DerOverShootLimitByY;
        pMVar35 = piVar89->iq.IQ_YEE[0].data + 0x13a;
        do
        {
            pMVar92 = pMVar35;
            uVar54 = *puVar15;
            pMVar35 = pMVar92 + 2;
            iVar56 = (u32)*(u16 *)pMVar35 - (u32)uVar54;
            if (iVar56 < 0)
            {
                MVar34 = 0;
            }
            else
            {
                if (0x7fe < iVar56)
                    iVar56 = 0x7ff;
                MVar34 = (MI_U16)iVar56;
            }
            *pMVar19 = MVar34;
            iVar56 = (u32)uVar54 - (u32)*(u16 *)(pMVar92 + 0x14);
            if (iVar56 < 0)
            {
                MVar34 = 0;
            }
            else
            {
                if (0x7fe < iVar56)
                    iVar56 = 0x7ff;
                MVar34 = (MI_U16)iVar56;
            }
            pMVar19[9] = MVar34;
            puVar15 = puVar15 + 1;
            pMVar19 = pMVar19 + 1;
        } while (pMVar35 != local_84);
        pMVar76 = pMVar76 + 0x205;
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8StrengthByHue, piVar89->iq.IQ_YEE[0].data + 0x1b1,0x18);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8StrengthBySat, piVar89->iq.IQ_YEE[0].data + 0x1c9,2);
        pMVar80 = (MI_ISP_IQ_SharpnessAutoAttr_t *)(pMVar80->stParaAPI + 1);
        CamOsMemcpy(pIVar81->SHP.stAuto.stParaAPI[0].u8BranchGainByStd, piVar89->iq.IQ_YEE[0].data + 0x1d8,7);
        pMVar7 = &pIVar81->SHP;
        pIVar81 = (IQAPI20_t *)(pIVar81->DM.stAuto.stParaAPI[9].u8VarThY + 6);
        CamOsMemcpy(pMVar7->stAuto.stParaAPI[0].u8ROIStr,piVar89->iq.IQ_YEE[0].data + 0x9d,8);
        local_84 = pMVar92 + 0x207;
        local_8c = (MS_U8 *)((int)local_8c + 0x205);
        local_88 = local_88 + 0x205;
        local_98 = local_98 + 0x205;
        piVar89 = (iq_handle_t *)(piVar89->iq.IQ_INIT[0].data + 0x3f);
    } while (local_8c != (MS_U8 *)0x2050);
    pMVar13 = u16ValByYB;
    puVar72 = (void *)s_au16Init0;
    do
    {
        puVar65 = puVar72 + 2;
        uVar28 = puVar72[1];
        *(u32 *)pMVar13 = *puVar72;
        *(u32 *)(pMVar13 + 2) = uVar28;
        pMVar13 = pMVar13 + 4;
        puVar72 = puVar65;
    } while (puVar65 != (void *)((u8 *)s_au16Init0 + 32));
    handle2->SHP_EX.bDbgEn = (u32)handle1->iq_sub.IQ_YEE1.data[0x11e];
    CamOsMemcpy(handle1->iq_api20.IQ_YEE1,handle1->iq.IQ_YEE1,0x1510);
    handle2->SHP_EX.bEnable = E_SS_IQ_FALSE;
    handle2->SHP_EX.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->SHP_EX.stManual.stParaAPI.u8Sharpness[0] = handle1->iq_sub.IQ_YEE1.data[8];
    handle2->SHP_EX.stManual.stParaAPI.u8Sharpness[1] = handle1->iq_sub.IQ_YEE1.data[9];
    handle2->SHP_EX.stManual.stParaAPI.u8StateByGain = handle1->iq_sub.IQ_YEE1.data[0x2b];
    handle2->SHP_EX.stManual.stParaAPI.u8StateByOffset = handle1->iq_sub.IQ_YEE1.data[0x2a];
    handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[0] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE1.data + 0x2d);
    handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[1] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE1.data + 0x2f);
    handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[2] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE1.data + 0x31);
    handle2->SHP_EX.stManual.stParaAPI.u16WeiByState[3] = *(MI_U16 *)(handle1->iq_sub.IQ_YEE1.data + 0x33);
    handle2->SHP_EX.stManual.stParaAPI.u16EdgeGain = *(MI_U16 *)(handle1->iq_sub.IQ_YEE1.data + 0x74);
    handle2->SHP_EX.stManual.stParaAPI.bROIEn = (u32)handle1->iq_sub.IQ_YEE1.data[5];
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8ROIStr,handle1->iq_sub.IQ_YEE1.data + 0x5a,8) ;
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8StdvByY,handle1->iq_sub.IQ_YEE1.data + 0x45,9 );
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8StdvByMot,handle1->iq_sub.IQ_YEE1.data + 0x35 ,0x10);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u16WeiByMot,handle1->iq_sub.IQ_YEE1.data + 10, 0x20);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByStd, handle1->iq_sub.IQ_YEE1.data + 0x122,7);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByStdSft, handle1->iq_sub.IQ_YEE1.data + 0x129,6);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8CorByY,handle1->iq_sub.IQ_YEE1.data + 0x62,9) ;
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8SclByY,handle1->iq_sub.IQ_YEE1.data + 0x76,9) ;
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8GainByMot, handle1->iq_sub.IQ_YEE1.data + 0x10d,0x10);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerOverShootGain, handle1->iq_sub.IQ_YEE1.data + 0xef,7);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerUnderShootGain, handle1->iq_sub.IQ_YEE1.data + 0xf6,7);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8DerGainByMot, handle1->iq_sub.IQ_YEE1.data + 0xfd,0x10);
    CamOsMemset(u16ValByYG,0,0x12);
    puVar15 = u16ValByYG;
    iVar56 = 1;
    do
    {
        if (iVar56 == 1)
        {
            u16ValByYG[1] = u16ValByYB[handle1->iq_sub.IQ_YEE1.data[0xe1]];
        }
        else
        {
            uVar59 = (u32)u16ValByYB[handle1->iq_sub.IQ_YEE1.data[iVar56 + 0xe0]] + (u32)*puVar15;
            if (0xfffe < uVar59)
                uVar59 = 0xffff;
            puVar15[1] = (u16)uVar59;
        }
        iVar56 = iVar56 + 1;
        puVar15 = puVar15 + 1;
    } while (iVar56 != 9);
    pMVar35 = handle1->iq_sub.IQ_YEE1.data + 0xbb;
    puVar15 = u16ValByYG;
    pMVar19 = handle2->SHP_EX.stManual.stParaAPI.u16DerOverShootLimitByY;
    pMVar76 = pMVar35;
    do
    {
        uVar54 = *puVar15;
        pMVar92 = pMVar76 + 2;
        iVar56 = (u32)*(u16 *)pMVar92 - (u32)uVar54;
        if (iVar56 < 0)
        {
            MVar34 = 0;
        }
        else
        {
            if (0x7fe < iVar56)
                iVar56 = 0x7ff;
            MVar34 = (MI_U16)iVar56;
        }
        *pMVar19 = MVar34;
        iVar56 = (u32)uVar54 - (u32)*(u16 *)(pMVar76 + 0x14);
        if (iVar56 < 0)
        {
            MVar34 = 0;
        }
        else
        {
            if (0x7fe < iVar56)
                iVar56 = 0x7ff;
            MVar34 = (MI_U16)iVar56;
        }
        pMVar19[9] = MVar34;
        puVar15 = puVar15 + 1;
        pMVar19 = pMVar19 + 1;
        pMVar76 = pMVar92;
    } while (handle1->iq_sub.IQ_YEE1.data + 0xcd != pMVar92);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthByHue, handle1->iq_sub.IQ_YEE1.data + 0x12f,0x18);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8StrengthBySat, handle1->iq_sub.IQ_YEE1.data + 0x147,2);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u8EdgeKillLutSft, handle1->iq_sub.IQ_YEE1.data + 0x9b,6);
    CamOsMemcpy(handle2->SHP_EX.stManual.stParaAPI.u16EdgeKillLutUp, handle1->iq_sub.IQ_YEE1.data + 0xa1,0xe);
    pMVar76 = handle1->iq_sub.IQ_YEE1.data + 0xad;
    pMVar19 = handle2->SHP_EX.stManual.stParaAPI.u16EdgeKillLutDown;
    do
    {
        pMVar76 = pMVar76 + 2;
        *pMVar19 = -*(u16 *)pMVar76;
        pMVar19 = pMVar19 + 1;
    } while (pMVar76 != pMVar35);
    pMVar76 = handle1->iq.IQ_YEE1[0].data + 5;
    pMVar88 = &handle2->SHP_EX.stAuto;
    pMVar35 = handle1->iq.IQ_YEE1[0].data + 0xcd;
    local_8c = handle1->iq.IQ_YEE1[0].data + 0xbb;
    local_88 = handle1->iq.IQ_YEE1[0].data + 0xe0;
    local_98 = NULL;
    pIVar81 = handle2;
    piVar89 = handle1;
    do
    {
        pMVar88->stParaAPI[0].u8Sharpness[0] = pMVar76[3];
        pMVar88->stParaAPI[0].u8Sharpness[1] = pMVar76[4];
        pMVar88->stParaAPI[0].u8StateByGain = pMVar76[0x26];
        pMVar88->stParaAPI[0].u8StateByOffset = pMVar76[0x25];
        pMVar88->stParaAPI[0].u16WeiByState[0] = *(MI_U16 *)(piVar89->iq.IQ_YEE1[0].data + 0x2d);
        pMVar88->stParaAPI[0].u16WeiByState[1] = *(MI_U16 *)(piVar89->iq.IQ_YEE1[0].data + 0x2f);
        pMVar88->stParaAPI[0].u16WeiByState[2] = *(MI_U16 *)(piVar89->iq.IQ_YEE1[0].data + 0x31);
        pMVar88->stParaAPI[0].u16WeiByState[3] = *(MI_U16 *)(piVar89->iq.IQ_YEE1[0].data + 0x33);
        pMVar88->stParaAPI[0].u16EdgeGain = *(MI_U16 *)(piVar89->iq.IQ_YEE1[0].data + 0x74);
        pMVar88->stParaAPI[0].bROIEn = (u32)*pMVar76;
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8ROIStr,piVar89->iq.IQ_YEE1[0].data + 0x5a, 8);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8StdvByY,piVar89->iq.IQ_YEE1[0].data + 0x45 ,9);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8StdvByMot, piVar89->iq.IQ_YEE1[0].data + 0x35,0x10);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u16WeiByMot,piVar89->iq.IQ_YEE1[0].data + 10 ,0x20);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8GainByStd, piVar89->iq.IQ_YEE1[0].data + 0x122,7);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8GainByStdSft, piVar89->iq.IQ_YEE1[0].data + 0x129,6);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8CorByY,piVar89->iq.IQ_YEE1[0].data + 0x62, 9);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8SclByY,piVar89->iq.IQ_YEE1[0].data + 0x76, 9);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8GainByMot, piVar89->iq.IQ_YEE1[0].data + 0x10d,0x10);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8DerOverShootGain, piVar89->iq.IQ_YEE1[0].data + 0xef,7);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8DerUnderShootGain, piVar89->iq.IQ_YEE1[0].data + 0xf6,7);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8DerGainByMot, piVar89->iq.IQ_YEE1[0].data + 0xfd,0x10);
        CamOsMemset(u16ValByYG,0,0x12);
        puVar15 = u16ValByYG;
        iVar56 = 1;
        do
        {
            if (iVar56 == 1)
            {
                u16ValByYG[1] = u16ValByYB[pMVar76[0xdc]];
            }
            else
            {
                uVar59 = (u32)u16ValByYB[local_88[iVar56]] + (u32)*puVar15;
                if (0xfffe < uVar59)
                    uVar59 = 0xffff;
                puVar15[1] = (u16)uVar59;
            }
            iVar56 = iVar56 + 1;
            puVar15 = puVar15 + 1;
        } while (iVar56 != 9);
        pMVar92 = local_8c;
        pMVar19 = pIVar81->SHP_EX.stAuto.stParaAPI[0].u16DerOverShootLimitByY;
        puVar15 = u16ValByYG;
        do
        {
            uVar54 = *puVar15;
            pMVar86 = pMVar92 + 2;
            iVar56 = (u32)*(u16 *)pMVar86 - (u32)uVar54;
            if (iVar56 < 0)
            {
                MVar34 = 0;
            }
            else
            {
                if (0x7fe < iVar56)
                    iVar56 = 0x7ff;
                MVar34 = (MI_U16)iVar56;
            }
            *pMVar19 = MVar34;
            iVar56 = (u32)uVar54 - (u32)*(u16 *)(pMVar92 + 0x14);
            if (iVar56 < 0)
            {
                MVar34 = 0;
            }
            else
            {
                if (0x7fe < iVar56)
                    iVar56 = 0x7ff;
                MVar34 = (MI_U16)iVar56;
            }
            pMVar19[9] = MVar34;
            pMVar92 = pMVar86;
            pMVar19 = pMVar19 + 1;
            puVar15 = puVar15 + 1;
        } while (pMVar86 != pMVar35);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8StrengthByHue, piVar89->iq.IQ_YEE1[0].data + 0x12f,0x18);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8StrengthBySat, piVar89->iq.IQ_YEE1[0].data + 0x147,2);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u16EdgeKillLutUp, piVar89->iq.IQ_YEE1[0].data + 0xa1,0xe);
        CamOsMemcpy(pIVar81->SHP_EX.stAuto.stParaAPI[0].u8EdgeKillLutSft, piVar89->iq.IQ_YEE1[0].data + 0x9b,6);
        pMVar19 = pIVar81->SHP_EX.stAuto.stParaAPI[0].u16EdgeKillLutDown;
        pMVar92 = piVar89->iq.IQ_YEE1[0].data + 0xad;
        do
        {
            pMVar86 = pMVar92;
            pMVar92 = pMVar86 + 2;
            *pMVar19 = -*(u16 *)pMVar92;
            pMVar19 = pMVar19 + 1;
        } while (pMVar92 != local_8c);
        pMVar76 = pMVar76 + 0x151;
        piVar89 = (iq_handle_t *)((int)piVar89->iq.GainTbl1 + 0xd);
        pMVar88 = (MI_ISP_IQ_SharpnessExAutoAttr_t *)(pMVar88->stParaAPI + 1);
        local_98 = (MS_U8 *)((int)local_98 + 0x151);
        local_8c = pMVar86 + 0x153;
        pIVar81 = (IQAPI20_t *)(pIVar81->DM.stAuto.stParaAPI[6].u8VarThY + 6);
        pMVar35 = pMVar35 + 0x151;
        local_88 = local_88 + 0x151;
    } while (local_98 != (MS_U8 *)0x1510);
    CamOsMemcpy(handle1->iq_api20.IQ_DARK_SHADING,handle1->iq.IQ_DARK_SHADING,0x14);
    handle2->DARK_SHADING.bEnable = E_SS_IQ_FALSE;
    handle2->DARK_SHADING.stManual.stParaAPI.u16Radius = *(MI_U16 *)(handle1->iq_sub.IQ_DARK_SHADING.data + 9);
    handle2->DARK_SHADING.stManual.stParaAPI.u8SmoothBoundary = handle1->iq_sub.IQ_DARK_SHADING.data[0x11];
    CamOsMemcpy(handle1->iq_api20.IQ_DPC,handle1->iq.IQ_DPC,0xa10);
    handle2->DPC.bEnable = E_SS_IQ_FALSE;
    handle2->DPC.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DPC.stManual.stParaAPI.bHotPixEn = (u32)handle1->iq_sub.IQ_DPC.data[3];
    handle2->DPC.stManual.stParaAPI.bDarkPixEn = (u32)handle1->iq_sub.IQ_DPC.data[4];
    handle2->DPC.stManual.stParaAPI.u16HotPixCompSlpoe = *(u16 *)(handle1->iq_sub.IQ_DPC.data + 0x1c) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DarkPixCompSlpoe = *(u16 *)(handle1->iq_sub.IQ_DPC.data + 0x26) >> 4;
    handle2->DPC.stManual.stParaAPI.u16DPCTH = *(u16 *)(handle1->iq_sub.IQ_DPC.data + 6) >> 4;
    handle2->DPC.stManual.stParaAPI.bBlendEn = (u32)handle1->iq_sub.IQ_DPC.data[5];
    pMVar76 = handle1->iq_sub.IQ_DPC.data + 0x38;
    pMVar19 = handle2->DPC.stManual.stParaAPI.u16DiffLut;
    do
    {
        pMVar35 = pMVar76 + 2;
        *pMVar19 = *(MI_U16 *)pMVar35;
        pMVar19[6] = *(MI_U16 *)(pMVar76 + 0x22);
        pMVar76 = pMVar35;
        pMVar19 = pMVar19 + 1;
    } while (handle1->iq_sub.IQ_DPC.data + 0x42 != pMVar35);
    pMVar19 = handle2->DPC.stAuto.stParaAPI[0].u16DiffLut;
    pMVar76 = handle1->iq.IQ_DPC[0].data + 0x42;
    iVar56 = 0;
    handle2->DPC.stManual.stParaAPI.u16DiffLut[5] = 0x400;
    handle2->DPC.stManual.stParaAPI.u16YLut[5] = 200;
    do
    {
        ((MI_ISP_IQ_DynamicDpParam_t *)(pMVar19 + -10))->bHotPixEn = (u32)pMVar76[-0x3f];
        *(u32 *)(pMVar19 + -6) = (u32)pMVar76[-0x3e];
        pMVar19[-8] = *(u16 *)(pMVar76 + -0x26) >> 4;
        pMVar19[-4] = *(u16 *)(pMVar76 + -0x1c) >> 4;
        pMVar19[-3] = *(u16 *)(pMVar76 + -0x3c) >> 4;
        *(u32 *)(pMVar19 + -2) = (u32)pMVar76[-0x3d];
        pMVar35 = pMVar76 + -10;
        pMVar20 = pMVar19;
        do
        {
            pMVar92 = pMVar35;
            pMVar35 = pMVar92 + 2;
            *pMVar20 = *(MI_U16 *)pMVar35;
            pMVar20[6] = *(MI_U16 *)(pMVar92 + 0x22);
            pMVar20 = pMVar20 + 1;
        } while (pMVar35 != pMVar76);
        iVar56 = iVar56 + 0xa1;
        pMVar19[5] = 0x400;
        pMVar19[0xb] = 200;
        pMVar76 = pMVar92 + 0xa3;
        pMVar19 = pMVar19 + 0x16;
    } while (iVar56 != 0xa10);
    handle2->DPC_CLUSTER.bEnable = E_SS_IQ_FALSE;
    handle2->DPC_CLUSTER.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DPC_CLUSTER.stManual.stParaAPI.bEdgeMode = (u32)handle1->iq_sub.IQ_DPC.data[2];
    handle2->DPC_CLUSTER.stManual.stParaAPI.u16NeiDeltaTh = *(MI_U16 *)(handle1->iq_sub.IQ_DPC.data + 0xf);
    handle2->DPC_CLUSTER.stManual.stParaAPI.u8NeiSmooth = handle1->iq_sub.IQ_DPC.data[0xe];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortEn = (u32)handle1->iq_sub.IQ_DPC.data[0x70];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0] = (u32)handle1->iq_sub.IQ_DPC.data[0x71];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1] = (u32)handle1->iq_sub.IQ_DPC.data[0x72];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2] = (u32)handle1->iq_sub.IQ_DPC.data[0x73];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3] = (u32)handle1->iq_sub.IQ_DPC.data[0x74];
    handle2->DPC_CLUSTER.stManual.stParaAPI.bSort1x3ModeEn = (u32)handle1->iq_sub.IQ_DPC.data[0x75];
    pMVar76 = handle1->iq_sub.IQ_DPC.data + 0x79;
    pMVar19 = handle2->DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL;
    do
    {
        pMVar35 = pMVar76 + 2;
        *pMVar19 = *(MI_U16 *)pMVar35;
        pMVar19[6] = *(MI_U16 *)(pMVar76 + 0xe);
        pMVar19[0xc] = *(MI_U16 *)(pMVar76 + 0x1a);
        pMVar76 = pMVar35;
        pMVar19 = pMVar19 + 1;
    } while (handle1->iq_sub.IQ_DPC.data + 0x85 != pMVar35);
    pMVar19 = handle2->DPC_CLUSTER.stAuto.stParaAPI[0].u16SortLumTblL;
    pMVar76 = handle1->iq.IQ_DPC[0].data + 0x85;
    iVar56 = 0;
    do
    {
        ((MI_ISP_IQ_DynamicDpClusterAttr_t *)(pMVar19 + -0x10))->bEdgeMode = (u32)pMVar76[-0x83];
        pMVar19[-0xe] = *(MI_U16 *)(pMVar76 + -0x76);
        *(MS_U8 *)(pMVar19 + -0xd) = pMVar76[-0x77];
        *(u32 *)(pMVar19 + -0xc) = (u32)pMVar76[-0x15];
        *(u32 *)(pMVar19 + -10) = (u32)pMVar76[-0x14];
        *(u32 *)(pMVar19 + -8) = (u32)pMVar76[-0x13];
        *(u32 *)(pMVar19 + -6) = (u32)pMVar76[-0x12];
        *(u32 *)(pMVar19 + -4) = (u32)pMVar76[-0x11];
        *(u32 *)(pMVar19 + -2) = (u32)pMVar76[-0x10];
        pMVar20 = pMVar19;
        pMVar35 = pMVar76 + -0xc;
        do
        {
            pMVar92 = pMVar35 + 2;
            *pMVar20 = *(MI_U16 *)pMVar92;
            pMVar20[6] = *(MI_U16 *)(pMVar35 + 0xe);
            pMVar20[0xc] = *(MI_U16 *)(pMVar35 + 0x1a);
            pMVar20 = pMVar20 + 1;
            pMVar35 = pMVar92;
        } while (pMVar76 != pMVar92);
        iVar56 = iVar56 + 0xa1;
        pMVar19 = pMVar19 + 0x22;
        pMVar76 = pMVar76 + 0xa1;
    } while (iVar56 != 0xa10);
    CamOsMemcpy(handle1->iq_api20.IQ_RGBIR,handle1->iq.IQ_RGBIR,0x340);
    handle2->RGBIR.bEnable = E_SS_IQ_FALSE;
    handle2->RGBIR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->RGBIR.stManual.stParaAPI.u8IrPosType = handle1->iq_sub.IQ_RGBIR.data[1];
    handle2->RGBIR.stManual.stParaAPI.bRemovelEn = (u32)handle1->iq_sub.IQ_RGBIR.data[3];
    pMVar76 = handle1->iq_sub.IQ_RGBIR.data + 9;
    pMVar19 = handle2->RGBIR.stManual.stParaAPI.u16Ratio_R;
    do
    {
        pMVar35 = pMVar76 + 2;
        *pMVar19 = *(MI_U16 *)pMVar35;
        pMVar19[6] = *(MI_U16 *)(pMVar76 + 0xe);
        pMVar19[0xc] = *(MI_U16 *)(pMVar76 + 0x1a);
        pMVar76 = pMVar35;
        pMVar19 = pMVar19 + 1;
    } while (handle1->iq_sub.IQ_RGBIR.data + 0x15 != pMVar35);
    pMVar19 = handle2->RGBIR.stAuto.stParaAPI[0].u16Ratio_R;
    pMVar76 = handle1->iq.IQ_RGBIR[0].data + 0x15;
    iVar56 = 0;
    do
    {
        ((MI_ISP_IQ_RgbirParam_t *)(pMVar19 + -4))->u8IrPosType = pMVar76[-0x14];
        *(u32 *)(pMVar19 + -2) = (u32)pMVar76[-0x12];
        pMVar20 = pMVar19;
        pMVar35 = pMVar76 + -0xc;
        do
        {
            pMVar92 = pMVar35 + 2;
            *pMVar20 = *(MI_U16 *)pMVar92;
            pMVar20[6] = *(MI_U16 *)(pMVar35 + 0xe);
            pMVar20[0xc] = *(MI_U16 *)(pMVar35 + 0x1a);
            pMVar20 = pMVar20 + 1;
            pMVar35 = pMVar92;
        } while (pMVar76 != pMVar92);
        iVar56 = iVar56 + 0x34;
        pMVar19 = pMVar19 + 0x16;
        pMVar76 = pMVar76 + 0x34;
    } while (iVar56 != 0x340);
    CamOsMemcpy(handle1->iq_api20.IQ_WDRLOC,handle1->iq.IQ_WDRLOC,0x4070);
    handle2->WDR.bEnable = E_SS_IQ_FALSE;
    handle2->WDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance = 0;
    handle2->WDR.stManual.stParaAPI.u8Strength = 0x80;
    handle2->WDR.stManual.stParaAPI.u8DarkLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8BrightLimit = 0;
    handle2->WDR.stManual.stParaAPI.u8DeSatYMode = handle1->iq_sub.IQ_WDRLOC.data[0xc];
    MVar1 = handle1->iq_sub.IQ_WDRLOC.data[0xb];
    handle2->WDR.stManual.stParaAPI.bDeSatCrEn = E_SS_IQ_FALSE;
    handle2->WDR.stManual.stParaAPI.u8DeSatSrcSel = MVar1;
    handle2->WDR.stManual.stParaAPI.u16WDRStrByYOft = *(MI_U16 *)(handle1->iq_sub.IQ_WDRLOC.data + 0x259);
    handle2->WDR.stManual.stParaAPI.u8DeSatSrcSel = handle1->iq_sub.IQ_WDRLOC.data[0xb];
    pMVar83 = handle2->WDR.stManual.stParaAPI.u8WDRStrByYSft;
    pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x25b;
    do
    {
        pMVar35 = pMVar76 + 1;
        *pMVar83 = *pMVar76;
        pMVar83[0x3e] = pMVar76[0x12d];
        pMVar83 = pMVar83 + 1;
        pMVar76 = pMVar35;
    } while (handle1->iq_sub.IQ_WDRLOC.data + 0x26a != pMVar35);
    pMVar19 = handle2->WDR.stManual.stParaAPI.u16WDRStrByY;
    pMVar83 = handle2->WDR.stManual.stParaAPI.u8DeSatCbLut;
    pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x268;
    do
    {
        pMVar35 = pMVar76 + 2;
        *pMVar19 = *(MI_U16 *)pMVar35;
        *pMVar83 = pMVar76[0x12f];
        pMVar83[0x10] = pMVar76[0x14f];
        pMVar19 = pMVar19 + 1;
        pMVar83 = pMVar83 + 1;
        pMVar76 = pMVar35;
    } while (handle1->iq_sub.IQ_WDRLOC.data + 0x288 != pMVar35);
    iVar56 = 0;
    pMVar76 = handle1->iq.IQ_WDRLOC[0].data + 0xb;
    handle2->WDR.stManual.stParaAPI.u16DeSatOft = *(MI_U16 *)(handle1->iq_sub.IQ_WDRLOC.data + 0x386);
    handle2->WDR.stManual.stParaAPI.u8DeSatBlendV = handle1->iq_sub.IQ_WDRLOC.data[0x1a];
    pMVar35 = handle1->iq.IQ_WDRLOC[0].data + 0x288;
    pMVar19 = handle2->WDR.stAuto.stParaAPI[0].u16WDRStrByY;
    do
    {
        ((MI_ISP_IQ_WdrParam_t *)(pMVar19 + -1))->u8GlobalDarkToneEnhance = 0;
        *(MI_U8 *)((int)pMVar19 + 0x33) = 0;
        *(MI_U8 *)(pMVar19 + 0x19) = 0x80;
        *(MI_U8 *)(pMVar19 + 0x1a) = 0;
        *(MS_U8 *)(pMVar19 + 0x1b) = pMVar76[1];
        MVar1 = *pMVar76;
        *(MI_ISP_IQ_Bool_e *)(pMVar19 + 0x1d) = E_SS_IQ_FALSE;
        *(MS_U8 *)((int)pMVar19 + 0x35) = MVar1;
        pMVar19[0x18] = *(MI_U16 *)(pMVar35 + -0x2f);
        *(MS_U8 *)((int)pMVar19 + 0x35) = *pMVar76;
        iVar57 = 0;
        pMVar92 = pMVar35 + -0x2d;
        pMVar83 = (MI_U8 *)(pMVar19 + 0x10);
        do
        {
            iVar57 = iVar57 + 1;
            *pMVar83 = *pMVar92;
            pMVar83[0x3e] = pMVar92[0x12d];
            pMVar92 = pMVar92 + 1;
            pMVar83 = pMVar83 + 1;
        } while (iVar57 != 0xf);
        pMVar92 = pMVar35 + -0x20;
        pMVar83 = (MI_U8 *)(pMVar19 + 0x1f);
        pMVar20 = pMVar19;
        pMVar86 = pMVar35 + 0x10f;
        do
        {
            pMVar92 = pMVar92 + 2;
            *pMVar20 = *(MI_U16 *)pMVar92;
            *pMVar83 = *pMVar86;
            pMVar83[0x10] = pMVar86[0x20];
            pMVar83 = pMVar83 + 1;
            pMVar20 = pMVar20 + 1;
            pMVar86 = pMVar86 + 2;
        } while (pMVar35 != pMVar92);
        pMVar92 = pMVar35 + 0xfe;
        iVar56 = iVar56 + 0x407;
        pMVar35 = pMVar35 + 0x407;
        pMVar19[0x37] = *(MI_U16 *)pMVar92;
        pMVar92 = pMVar76 + 0xf;
        pMVar76 = pMVar76 + 0x407;
        *(MS_U8 *)(pMVar19 + 0x38) = *pMVar92;
        pMVar19 = pMVar19 + 0x3a;
    } while (iVar56 != 0x4070);
    handle2->WDR_LTM.bEnable = E_SS_IQ_FALSE;
    handle2->WDR_LTM.bDbgEn = E_SS_IQ_FALSE;
    handle2->WDR_LTM.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x35;
    handle2->WDR_LTM.u8CoarseBoxNum = handle1->iq_sub.IQ_WDRLOC.data[0x99];
    handle2->WDR_LTM.u8MediumBoxNum = handle1->iq_sub.IQ_WDRLOC.data[0x9b];
    handle2->WDR_LTM.u8FineBoxNum = handle1->iq_sub.IQ_WDRLOC.data[0x9a];
    handle2->WDR_LTM.stManual.stParaAPI.u8LocalStr = 0x80;
    handle2->WDR_LTM.stManual.stParaAPI.u8LevelStr = 0x80;
    handle2->WDR_LTM.stManual.stParaAPI.u8LocalDetailEnhance = 4;
    paMVar16 = handle2->u16FineTMDefStr + 0x10;
    paMVar29 = handle2->u8LevelDefStr + 0x10;
    pMVar35 = handle1->iq_sub.IQ_WDRLOC.data + 0x2a;
    do
    {
        pMVar92 = pMVar35 + 1;
        (*paMVar29)[0] = *pMVar35;
        paMVar29[0x11][0] = pMVar35[4];
        pMVar76 = pMVar76 + 2;
        (*paMVar16)[0] = *(MS_U16 *)pMVar76;
        paMVar16 = (MS_U16 (*) [4])(*paMVar16 + 1);
        paMVar29 = (MS_U8 (*) [4])(*paMVar29 + 1);
        pMVar35 = pMVar92;
    } while (handle1->iq_sub.IQ_WDRLOC.data + 0x2e != pMVar92);
    handle2->WDR_LTM.stManual.stParaAPI.u8CoarseFltCoef = 4;
    handle2->WDR_LTM.stManual.stParaAPI.u8CoarseToneMapStr = '@';
    local_98 = NULL;
    pMVar76 = handle1->iq.IQ_WDRLOC[0].data + 0x2a;
    handle2->WDR_LTM.stManual.stParaAPI.u8FineFltCoef = 3;
    handle2->WDR_LTM.stManual.stParaAPI.u8FineToneMapStr = '@';
    paMVar29 = handle2->u8LevelDefStr;
    pMVar66 = &handle2->WDR_LTM.stAuto;
    do
    {
        paMVar29 = paMVar29 + 1;
        local_8c = pMVar76 + 0xb;
        pMVar66->stParaAPI[0].u8LocalStr = 0x80;
        pMVar66->stParaAPI[0].u8LevelStr = 0x80;
        pMVar66->stParaAPI[0].u8LocalDetailEnhance = 4;
        paMVar17 = paMVar29 + -1;
        pMVar35 = pMVar76;
        do
        {
            paMVar18 = (MS_U8 (*) [4])(*paMVar17 + 1);
            (*paMVar17)[0] = *pMVar35;
            paMVar17[0x11][0] = pMVar35[4];
            local_8c = local_8c + 2;
            *(u16 *)((-0x23836 - (int)handle2) + (int)paMVar18 * 2) = *(u16 *)local_8c;
            paMVar17 = paMVar18;
            pMVar35 = pMVar35 + 1;
        } while (paMVar29 != paMVar18);
        pMVar66->stParaAPI[0].u8FineFltCoef = 3;
        pMVar66->stParaAPI[0].u8CoarseFltCoef = 4;
        pMVar76 = pMVar76 + 0x407;
        local_98 = (MS_U8 *)((int)local_98 + 0x407);
        pMVar66->stParaAPI[0].u8CoarseToneMapStr = '@';
        pMVar66->stParaAPI[0].u8FineToneMapStr = '@';
        pMVar66 = (MI_ISP_IQ_WdrLtmAutoAttr_t *)(pMVar66->stParaAPI + 1);
    } while (local_98 != (MS_U8 *)0x4070);
    handle2->WDR_NR.bEnable = E_SS_IQ_FALSE;
    handle2->WDR_NR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar77 = handle2->WDR_NR.stManual.stParaAPI.u8NrStrMot;
    handle2->WDR_NR.stManual.stParaAPI.u8Strength = handle1->iq_sub.IQ_WDRLOC.data[0x13];
    pMVar83 = handle2->WDR_NR.stAuto.stParaAPI[0].u8NrStrMot;
    handle2->WDR_NR.stManual.stParaAPI.bVNDByPass = (u32)handle1->iq_sub.IQ_WDRLOC.data[0x24];
    CamOsMemcpy(pMVar77,handle1->iq_sub.IQ_WDRLOC.data + 0x4f,0x10);
    handle2->WDR_NR.stManual.stParaAPI.u8NrSlp = handle1->iq_sub.IQ_WDRLOC.data[0x7a];
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u8NoiseLevelLut_X, handle1->iq_sub.IQ_WDRLOC.data + 0x7b,10);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u16NoiseLevelLut_Y, handle1->iq_sub.IQ_WDRLOC.data + 0x85,0x14);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u8NoiseLevelMot, handle1->iq_sub.IQ_WDRLOC.data + 0x5f,0x10);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u8VNDNosMot, handle1->iq_sub.IQ_WDRLOC.data + 0x3f,0x10);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u8VNDSft,handle1->iq_sub.IQ_WDRLOC.data + 0x3d9 ,8);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u16VNDThd, handle1->iq_sub.IQ_WDRLOC.data + 0x3e1,0x12);
    CamOsMemcpy(handle2->WDR_NR.stManual.stParaAPI.u16VNDGain, handle1->iq_sub.IQ_WDRLOC.data + 0x3f3,0x12);
    pMVar76 = handle1->iq.IQ_WDRLOC[0].data + 0x4f;
    do
    {
        ((MI_ISP_IQ_WdrNrParam_t *)(pMVar83 + -1))->u8Strength = pMVar76[-0x3c];
        *(u32 *)(pMVar83 + 0x7b) = (u32)pMVar76[-0x2b];
        CamOsMemcpy(pMVar83,pMVar76,0x10);
        pMVar83[0x10] = pMVar76[0x2b];
        CamOsMemcpy(pMVar83 + 0x11,pMVar76 + 0x2c,10);
        CamOsMemcpy(pMVar83 + 0x1b,pMVar76 + 0x36,0x14);
        CamOsMemcpy(pMVar83 + 0x2f,pMVar76 + 0x10,0x10);
        CamOsMemcpy(pMVar83 + 0x3f,pMVar76 + -0x10,0x10);
        CamOsMemcpy(pMVar83 + 0x4f,pMVar76 + 0x38a,8);
        CamOsMemcpy(pMVar83 + 0x57,pMVar76 + 0x392,0x12);
        pMVar19 = (MI_U16 *)(pMVar83 + 0x69);
        pMVar83 = pMVar83 + 0x80;
        CamOsMemcpy(pMVar19,pMVar76 + 0x3a4,0x12);
        pMVar76 = pMVar76 + 0x407;
    } while (pMVar77 != pMVar83);
    handle2->WDRCurveFull.bEnable[0] = E_SS_IQ_FALSE;
    handle2->WDRCurveFull.enOpType[0] = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDRCurveFull.bEnable[1] = E_SS_IQ_FALSE;
    handle2->WDRCurveFull.enOpType[1] = E_SS_IQ_OP_TYP_AUTO;
    handle2->WDRCurveFull.bEnable[2] = E_SS_IQ_FALSE;
    handle2->WDRCurveFull.enOpType[2] = E_SS_IQ_OP_TYP_AUTO;
    pMVar22 = &handle2->WDRCurveFull.stManual;
    if (handle1->IqInput->nMode == IQ_MODE_HDR)
    {
        pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x1fa;
        do
        {
            pMVar35 = pMVar76 + 1;
            bVar53 = *pMVar76;
            if (0xe < bVar53)
                bVar53 = 0xf;
            if (bVar53 == 0)
                bVar53 = 1;
            pMVar22->stParaAPI.u8GlobalToneSft[0] = bVar53;
            pMVar22 = (MI_ISP_IQ_WdrCurveFullManualAttr_t *)(pMVar22->stParaAPI.u8GlobalToneSft + 1);
            pMVar76 = pMVar35;
        } while (handle1->iq_sub.IQ_WDRLOC.data + 0x219 != pMVar35);
        pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x217;
        pMVar19 = handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut;
        do
        {
            pMVar76 = pMVar76 + 2;
            *pMVar19 = *(MI_U16 *)pMVar76;
            pMVar19 = pMVar19 + 1;
        } while (handle1->iq_sub.IQ_WDRLOC.data + 599 != pMVar76);
    }
    else
    {
        pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x19b;
        do
        {
            pMVar35 = pMVar76 + 1;
            bVar53 = *pMVar76;
            if (0xe < bVar53)
                bVar53 = 0xf;
            if (bVar53 == 0)
                bVar53 = 1;
            pMVar22->stParaAPI.u8GlobalToneSft[0] = bVar53;
            pMVar22 = (MI_ISP_IQ_WdrCurveFullManualAttr_t *)(pMVar22->stParaAPI.u8GlobalToneSft + 1);
            pMVar76 = pMVar35;
        } while (handle1->iq_sub.IQ_WDRLOC.data + 0x1ba != pMVar35);
        pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x1b8;
        pMVar19 = handle2->WDRCurveFull.stManual.stParaAPI.u16GlobalToneLut;
        do
        {
            pMVar76 = pMVar76 + 2;
            *pMVar19 = *(MI_U16 *)pMVar76;
            pMVar19 = pMVar19 + 1;
        } while (handle1->iq_sub.IQ_WDRLOC.data + 0x1f8 != pMVar76);
    }
    pMVar35 = handle1->iq_sub.IQ_WDRLOC.data + 0x342;
    pMVar19 = handle2->WDRCurveFull.stManual.stParaAPI.u16Curve1;
    pMVar76 = pMVar35;
    do
    {
        pMVar76 = pMVar76 + 2;
        *pMVar19 = *(u16 *)pMVar76;
        pMVar19 = pMVar19 + 1;
    } while (handle1->iq_sub.IQ_WDRLOC.data + 900 != pMVar76);
    pMVar76 = handle1->iq_sub.IQ_WDRLOC.data + 0x300;
    pMVar19 = handle2->WDRCurveFull.stManual.stParaAPI.u16Curve2;
    do
    {
        pMVar76 = pMVar76 + 2;
        *pMVar19 = *(u16 *)pMVar76 >> 4;
        pMVar19 = pMVar19 + 1;
    } while (pMVar35 != pMVar76);
    pMVar19 = handle2->WDRCurveFull.stAuto.stParaAPI[0].u16Curve2;
    pMVar35 = handle1->iq.IQ_WDRLOC[0].data + 0x342;
    pMVar86 = handle1->iq.IQ_WDRLOC[0].data + 900;
    pMVar92 = handle1->iq.IQ_WDRLOC[0].data + 0x1f8;
    pMVar76 = handle1->iq.IQ_WDRLOC[0].data + 599;
    iVar56 = 0;
    do
    {
        if (handle1->IqInput->nMode == IQ_MODE_HDR)
        {
            iVar57 = 0;
            pMVar32 = (MI_ISP_IQ_WdrCurveFullParam_t *)(pMVar19 + -0x51);
            pMVar30 = pMVar35 + -0x148;
            do
            {
                bVar53 = *pMVar30;
                iVar57 = iVar57 + 1;
                if (0xe < bVar53)
                    bVar53 = 0xf;
                if (bVar53 == 0)
                    bVar53 = 1;
                pMVar32->u8GlobalToneSft[0] = bVar53;
                pMVar32 = (MI_ISP_IQ_WdrCurveFullParam_t *)(pMVar32->u8GlobalToneSft + 1);
                pMVar30 = pMVar30 + 1;
            } while (iVar57 != 0x1f);
            pMVar30 = pMVar35 + -299;
            pMVar20 = pMVar19 + -0x41;
            do
            {
                pMVar30 = pMVar30 + 2;
                *pMVar20 = *(u16 *)pMVar30;
                pMVar20 = pMVar20 + 1;
            } while (pMVar76 != pMVar30);
        }
        else
        {
            iVar57 = 0;
            pMVar32 = (MI_ISP_IQ_WdrCurveFullParam_t *)(pMVar19 + -0x51);
            pMVar30 = pMVar35 + -0x1a7;
            do
            {
                bVar53 = *pMVar30;
                iVar57 = iVar57 + 1;
                if (0xe < bVar53)
                    bVar53 = 0xf;
                if (bVar53 == 0)
                    bVar53 = 1;
                pMVar32->u8GlobalToneSft[0] = bVar53;
                pMVar32 = (MI_ISP_IQ_WdrCurveFullParam_t *)(pMVar32->u8GlobalToneSft + 1);
                pMVar30 = pMVar30 + 1;
            } while (iVar57 != 0x1f);
            pMVar30 = pMVar35 + -0x18a;
            pMVar20 = pMVar19 + -0x41;
            do
            {
                pMVar30 = pMVar30 + 2;
                *pMVar20 = *(u16 *)pMVar30;
                pMVar20 = pMVar20 + 1;
            } while (pMVar92 != pMVar30);
        }
        pMVar30 = pMVar35;
        pMVar20 = pMVar19 + -0x21;
        do
        {
            pMVar30 = pMVar30 + 2;
            *pMVar20 = *(u16 *)pMVar30;
            pMVar20 = pMVar20 + 1;
        } while (pMVar86 != pMVar30);
        pMVar30 = pMVar35 + -0x42;
        pMVar20 = pMVar19;
        do
        {
            pMVar30 = pMVar30 + 2;
            *pMVar20 = *(u16 *)pMVar30 >> 4;
            pMVar20 = pMVar20 + 1;
        } while (pMVar35 != pMVar30);
        iVar56 = iVar56 + 0x407;
        pMVar19 = pMVar19 + 0x72;
        pMVar35 = pMVar35 + 0x407;
        pMVar86 = pMVar86 + 0x407;
        pMVar92 = pMVar92 + 0x407;
        pMVar76 = pMVar76 + 0x407;
    } while (iVar56 != 0x4070);
    CamOsMemcpy(handle1->iq_api20.IQ_R2Y,handle1->iq.IQ_R2Y,0x16);
    handle2->R2Y.bEnable = E_SS_IQ_FALSE;
    handle2->R2Y.stManual.stParaAPI.u8AddY16 = handle1->iq.IQ_R2Y[0].data[0x13];
    pMVar76 = handle1->iq.IQ_GAMA_C2A_ISP[0xf].data + 0x605;
    pMVar47 = &handle2->R2Y.stManual;
    do
    {
        pMVar76 = pMVar76 + 2;
        pMVar47->stParaAPI.u16Matrix[0] = *(MI_U16 *)pMVar76;
        pMVar47 = (MI_ISP_IQ_R2YManualAttr_t *)(pMVar47->stParaAPI.u16Matrix + 1);
    } while (handle1->iq.IQ_R2Y[0].data + 0x11 != pMVar76);
    handle2->ROI.bEnable = E_SS_IQ_FALSE;
    pMVar83 = handle2->ROI.u8SharpStr;
    do
    {
        pMVar77 = pMVar83 + 1;
        *pMVar83 = '@';
        pMVar83[8] = '@';
        pMVar83[0x10] = '@';
        pMVar83[0x418] = '@';
        pMVar83 = pMVar77;
    } while (handle2->ROI.u8SharpEXStr != pMVar77);
    CamOsMemcpy(&handle2->ROI.stYUVGamma,handle1->iq_sub.IQ_YUVGAMA.data + 3,0x200);
    pMVar76 = handle1->iq_sub.IQ_YUVGAMA.data + 0x201;
    pMVar31 = handle2->ROI.stYUVGamma.s16LutU;
    do
    {
        pMVar35 = pMVar76 + 2;
        *pMVar31 = *(short *)pMVar35 + -0x200;
        pMVar31[0x80] = *(short *)(pMVar76 + 0x102) + -0x200;
        pMVar76 = pMVar35;
        pMVar31 = pMVar31 + 1;
    } while (handle1->iq_sub.IQ_YUVGAMA.data + 0x301 != pMVar35);
    handle2->ROI.u8WDRStrType = 6;
    handle2->ROI.u8WDRPriority = 1;
    CamOsMemcpy(handle1->iq_api20.IQ_COLORTRANS,handle1->iq.IQ_COLORTRANS,0x25);
    handle2->COLORTRANS.bEnable = E_SS_IQ_FALSE;
    handle2->COLORTRANS.stManual.stParaAPI.u16Y_OFST = (u16)handle1->iq_sub.IQ_COLORTRANS.data[0x15];
    handle2->COLORTRANS.stManual.stParaAPI.u16U_OFST = (u16)handle1->iq_sub.IQ_COLORTRANS.data[0x17];
    handle2->COLORTRANS.stManual.stParaAPI.u16V_OFST = (u16)handle1->iq_sub.IQ_COLORTRANS.data[0x19];
    pMVar19 = handle2->COLORTRANS.stManual.stParaAPI.u16Matrix;
    for (iVar56 = 0; iVar56 < 9; iVar56++)
        pMVar19[iVar56] = s_au16Init1[iVar56];
    handle2->COLORTRANS_EX.bEnable = E_SS_IQ_FALSE;
    handle2->COLORTRANS_EX.stManual.stParaAPI.u8Type = 0;
    handle2->DEFOG.bEnable = E_SS_IQ_FALSE;
    handle2->DEFOG.enOpType = E_SS_IQ_OP_TYP_AUTO;
    CamOsMemcpy(handle1->iq_api20.IQ_DEFOG,handle1->iq.IQ_DEFOG,0x210);
    p0_01 = &handle2->DEFOG.stManual;
    CamOsMemcpy(p0_01,handle1->iq_sub.IQ_DEFOG.data + 0x11,0xe);
    CamOsMemcpy(handle2->DEFOG.stManual.stParaAPI.u8StrengthByYSft, handle1->iq_sub.IQ_DEFOG.data + 0xb,6);
    handle2->DEFOG.stManual.stParaAPI.u16ATMColor[0] = *(MI_U16 *)(handle1->iq_sub.IQ_DEFOG.data + 1);
    handle2->DEFOG.stManual.stParaAPI.u16ATMColor[1] = *(MI_U16 *)(handle1->iq_sub.IQ_DEFOG.data + 3);
    handle2->DEFOG.stManual.stParaAPI.u16ATMColor[2] = *(MI_U16 *)(handle1->iq_sub.IQ_DEFOG.data + 5);
    p0_03 = &handle2->DEFOG.stAuto;
    pMVar76 = handle1->iq.IQ_DEFOG[0].data + 0x11;
    do
    {
        CamOsMemcpy(p0_03,pMVar76,0xe);
        CamOsMemcpy(p0_03->stParaAPI[0].u8StrengthByYSft,pMVar76 + -6,6);
        pMVar8 = p0_03->stParaAPI;
        p0_03->stParaAPI[0].u16ATMColor[0] = *(MI_U16 *)(pMVar76 + -0x10);
        p0_03->stParaAPI[0].u16ATMColor[1] = *(MI_U16 *)(pMVar76 + -0xe);
        p0_03->stParaAPI[0].u16ATMColor[2] = *(MI_U16 *)(pMVar76 + -0xc);
        p0_03 = (MI_ISP_IQ_DefogAutoAttr_t *)(pMVar8 + 1);
        pMVar76 = pMVar76 + 0x21;
    } while ((MI_ISP_IQ_DefogAutoAttr_t *)p0_01 != (MI_ISP_IQ_DefogAutoAttr_t *)(pMVar8 + 1));
    CamOsMemcpy(handle1->iq_api20.IQ_HDR,handle1->iq.IQ_HDR,0x1540);
    handle2->HDR.bEnable = E_SS_IQ_FALSE;
    handle2->HDR.enOpType = E_SS_IQ_OP_TYP_AUTO;
    pMVar20 = handle2->HDR.stAuto.stParaAPI[0].u16NoiseLevel;
    pMVar76 = handle1->iq.IQ_HDR[0].data + 0x43;
    handle2->HDR.stManual.stParaAPI.u16YwtTh1 = *(MI_U16 *)(handle1->iq_sub.IQ_HDR.data + 0x3d);
    handle2->HDR.stManual.stParaAPI.u16YwtTh2 = *(MI_U16 *)(handle1->iq_sub.IQ_HDR.data + 0x3f);
    handle2->HDR.stManual.stParaAPI.u8YSrcStr[0] = handle1->iq_sub.IQ_HDR.data[0xc];
    handle2->HDR.stManual.stParaAPI.u8YSrcStr[1] = handle1->iq_sub.IQ_HDR.data[0xd];
    handle2->HDR.stManual.stParaAPI.u8NrStr = handle1->iq_sub.IQ_HDR.data[0x115];
    handle2->HDR.stManual.stParaAPI.u8NrPreStr = handle1->iq_sub.IQ_HDR.data[0x116];
    handle2->HDR.stManual.stParaAPI.u16NrYTh1 = *(MI_U16 *)(handle1->iq_sub.IQ_HDR.data + 0xcb);
    handle2->HDR.stManual.stParaAPI.u16NrYTh2 = *(MI_U16 *)(handle1->iq_sub.IQ_HDR.data + 0xcd);
    handle2->HDR.stManual.stParaAPI.u8NrKernelStr = handle1->iq_sub.IQ_HDR.data[0x131];
    pMVar19 = handle2->HDR.stManual.stParaAPI.u16NoiseLevel;
    CamOsMemcpy(pMVar19,handle1->iq_sub.IQ_HDR.data + 0x43,0x20);
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u8NrYGain,handle1->iq_sub.IQ_HDR.data + 0x11d,7);
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u8NrYSft,handle1->iq_sub.IQ_HDR.data + 0x117,6);
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u8NrKernelStrWei, handle1->iq_sub.IQ_HDR.data + 0x132,0x20);
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u8MotAdjSft1,handle1->iq_sub.IQ_HDR.data + 0x100,6 );
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u8MoLuBlendSft,handle1->iq_sub.IQ_HDR.data + 0xd1, 6);
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj1,handle1->iq_sub.IQ_HDR.data + 0x106,0xe );
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj2,handle1->iq_sub.IQ_HDR.data + 0x69,0xe) ;
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u16MotAdj3,handle1->iq_sub.IQ_HDR.data + 0x7d,0xe) ;
    CamOsMemcpy(handle2->HDR.stManual.stParaAPI.u16MoLuBlendY,handle1->iq_sub.IQ_HDR.data + 0xd7, 0xe);
    do
    {
        ((MI_ISP_IQ_HdrParam_t *)(pMVar20 + -2))->u16YwtTh1 = *(MI_U16 *)(pMVar76 + -6);
        pMVar20[-1] = *(MI_U16 *)(pMVar76 + -4);
        *(MS_U8 *)(pMVar20 + 0x10) = pMVar76[-0x37];
        *(MS_U8 *)((int)pMVar20 + 0x21) = pMVar76[-0x36];
        *(MS_U8 *)(pMVar20 + 0x11) = pMVar76[0xd2];
        *(MS_U8 *)((int)pMVar20 + 0x23) = pMVar76[0xd3];
        pMVar20[0x12] = *(MI_U16 *)(pMVar76 + 0x88);
        pMVar20[0x13] = *(MI_U16 *)(pMVar76 + 0x8a);
        *(MS_U8 *)((int)pMVar20 + 0x35) = pMVar76[0xee];
        CamOsMemcpy(pMVar20,pMVar76,0x20);
        CamOsMemcpy(pMVar20 + 0x14,pMVar76 + 0xda,7);
        CamOsMemcpy((MI_U8 *)((int)pMVar20 + 0x2f),pMVar76 + 0xd4,6);
        CamOsMemcpy(pMVar20 + 0x1b,pMVar76 + 0xef,0x20);
        CamOsMemcpy(pMVar20 + 0x2b,pMVar76 + 0xbd,6);
        CamOsMemcpy(pMVar20 + 0x2e,pMVar76 + 0x8e,6);
        CamOsMemcpy(pMVar20 + 0x31,pMVar76 + 0xc3,0xe);
        CamOsMemcpy(pMVar20 + 0x38,pMVar76 + 0x26,0xe);
        CamOsMemcpy(pMVar20 + 0x3f,pMVar76 + 0x3a,0xe);
        CamOsMemcpy(pMVar20 + 0x46,pMVar76 + 0x94,0xe);
        pMVar20 = pMVar20 + 0x4f;
        pMVar76 = pMVar76 + 0x154;
    } while (pMVar19 != pMVar20);
    handle2->HDR_EX.bEnable = E_SS_IQ_FALSE;
    handle2->HDR_EX.stManual.stParaAPI.bDbgEn = (u32)handle1->iq_sub.IQ_HDR.data[7];
    handle2->HDR_EX.stManual.stParaAPI.bDynRatioEn = (u32)handle1->iq_sub.IQ_HDR.data[0x11];
    handle2->HDR_EX.stManual.stParaAPI.bNrEn = (u32)handle1->iq_sub.IQ_HDR.data[0x114];
    handle2->HDR_EX.stManual.stParaAPI.u16SensorExpRatio = *(MI_U16 *)(handle1->iq_sub.IQ_HDR.data + 8);
    handle2->HDR_EX.stManual.stParaAPI.u8DynRatioSrcSel = handle1->iq_sub.IQ_HDR.data[0x10];
    handle2->HDR_EX.stManual.stParaAPI.u8YSrcSel = handle1->iq_sub.IQ_HDR.data[0x3a];
    handle2->HDR_EX.stManual.stParaAPI.u8NoiseLevelSrcSel = handle1->iq_sub.IQ_HDR.data[0x3c];
    handle2->HDR_EX.stManual.stParaAPI.u8MotMaxVal = handle1->iq_sub.IQ_HDR.data[0x3b];
    CamOsMemcpy(handle2->HDR_EX.stManual.stParaAPI.u8MotAdjSft2,handle1->iq_sub.IQ_HDR.data + 99,6 );
    CamOsMemcpy(handle1->iq_api20.IQ_LSC,handle1->iq.IQ_LSC,0x26a);
    handle2->LSC.bEnable = E_SS_IQ_FALSE;
    if (handle1->iq.IQ_LSC[0].data[6] == 0)
    {
        iVar48 = (int)handle1->IqInput->nCropSizeH / 2;
        iVar57 = (int)handle1->IqInput->nCropSizeW / 2;
        iVar56 = 0;
        for (iVar82 = iVar57 * iVar57 + iVar48 * iVar48; 1 < iVar82; iVar82 = iVar82 >> 1)
            iVar56 = iVar56 + 1;
        iVar56 = iVar56 + -8;
        handle2->LSC.u16CenterX = (MI_U16)iVar57;
        handle2->LSC.u16CenterY = (MI_U16)iVar48;
        MVar52 = 0;
        if (-1 < iVar56)
        {
            if (0x1e < iVar56)
                iVar56 = 0x1f;
            MVar52 = (MI_U8)iVar56;
        }
        handle2->LSC.u8Shift = MVar52;
    }
    else
    {
        handle2->LSC.u16CenterX = *(MI_U16 *)(handle1->iq.IQ_LSC[0].data + 2);
        handle2->LSC.u16CenterY = *(MI_U16 *)(handle1->iq.IQ_LSC[0].data + 4);
        handle2->LSC.u8Shift = handle1->iq.IQ_LSC[0].data[6];
    }
    pMVar76 = handle1->iq.IQ_LSC[0].data + 0x4a;
    iVar56 = 0;
    handle2->LSC.u16RateX = *(MI_U16 *)(handle1->iq.IQ_LSC[0].data + 8);
    handle2->LSC.u16RateY = *(MI_U16 *)(handle1->iq.IQ_LSC[0].data + 10);
    pMVar19 = handle2->LSC.u16RGainTable;
    do
    {
        pMVar20 = pMVar19;
        pMVar35 = pMVar76 + -0x40;
        do
        {
            pMVar92 = pMVar35 + 2;
            *pMVar20 = *(MI_U16 *)pMVar92;
            pMVar20[0x60] = *(MI_U16 *)(pMVar35 + 0x42);
            pMVar20[0xc0] = *(MI_U16 *)(pMVar35 + 0x82);
            pMVar20 = pMVar20 + 1;
            pMVar35 = pMVar92;
        } while (pMVar76 != pMVar92);
        iVar56 = iVar56 + 1;
        pMVar19 = pMVar19 + 0x20;
        pMVar76 = pMVar76 + 0xce;
    } while (iVar56 != 3);
    handle2->LSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->LSC_CTRL.bEnable = E_SS_IQ_FALSE;
    handle2->LSC_CTRL.u8RRatioByCct[0] = 0x80;
    handle2->LSC_CTRL.u8RRatioByCct[1] = 0x80;
    handle2->LSC_CTRL.u8RRatioByCct[2] = 0x80;
    handle2->LSC_CTRL.u8GRatioByCct[0] = 0x80;
    handle2->LSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->LSC_CTRL.RatioByBv.s32X[1] = -130000;
    *(u32 *)(handle2->LSC_CTRL.u8GRatioByCct + 1) = 0x80808080;
    handle2->LSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->LSC_CTRL.RatioByBv.s32Y[1] = 0x80;
    handle2->LSC_CTRL.u8BRatioByCct[2] = 0x80;
    CamOsMemcpy(handle1->iq_api20.IQ_ALSC,handle1->iq.IQ_ALSC,0x2118);
    handle2->ALSC.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC.u8GridX = handle1->iq.IQ_ALSC[0].data[7] + 1;
    MVar1 = handle1->iq.IQ_ALSC[0].data[8];
    handle2->ALSC.u8DeltaMode = 0;
    handle2->ALSC.bDeltaModeAdvEn = E_SS_IQ_FALSE;
    handle2->ALSC.u8GridY = MVar1 + 1;
    CamOsMemcpy(handle2->ALSC.u8DeltaLutX,handle1->iq.IQ_ALSC[0].data + 0xe,0x1a);
    p0_02 = handle2->ALSC.u16TableR;
    CamOsMemcpy(handle2->ALSC.u8DeltaLutY,handle1->iq.IQ_ALSC[0].data + 0x28,0x1a);
    pMVar76 = handle1->iq.IQ_ALSC[0].data + 0x44;
    pMVar19 = handle2->ALSC.u16CCTthr;
    do
    {
        *pMVar19 = *(MI_U16 *)(pMVar76 + -2);
        CamOsMemcpy(p0_02,pMVar76,0x396);
        CamOsMemcpy(p0_02 + 3,pMVar76 + 0x396,0x396);
        p0 = p0_02 + 6;
        p0_02 = p0_02 + 1;
        CamOsMemcpy(p0,pMVar76 + 0x72c,0x396);
        pMVar76 = pMVar76 + 0xb08;
        pMVar19 = pMVar19 + 1;
    } while (handle2->ALSC.u16TableG != p0_02);
    handle2->ALSC_CTRL.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC_CTRL.u8RRatioByCct[0] = 0x80;
    handle2->ALSC_CTRL.u8RRatioByCct[1] = 0x80;
    handle2->ALSC_CTRL.u8RRatioByCct[2] = 0x80;
    handle2->ALSC_CTRL.u8GRatioByCct[0] = 0x80;
    *(u32 *)(handle2->ALSC_CTRL.u8GRatioByCct + 1) = 0x80808080;
    handle2->ALSC_CTRL.RatioByBv.u16NumOfPoints = 2;
    handle2->ALSC_CTRL.u8BRatioByCct[2] = 0x80;
    handle2->ALSC_CTRL.RatioByBv.s32X[0] = -150000;
    handle2->ALSC_CTRL.RatioByBv.s32X[1] = -130000;
    pMVar19 = handle2->ALSC_REL.u16RGainTable;
    handle2->ALSC_CTRL.RatioByBv.s32Y[0] = 0;
    handle2->ALSC_CTRL.RatioByBv.s32Y[1] = 0x80;
    handle2->ALSC_REL.u8Shift = '\f';
    handle2->ALSC_REL.u16CCTthr[0] = 5000;
    handle2->ALSC_REL.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC_REL.u16CCTthr[1] = 3000;
    handle2->ALSC_REL.u16CCTthr[2] = 4000;
    iVar56 = 0;
    do
    {
        iVar57 = 0;
        pMVar20 = pMVar19;
        do
        {
            iVar48 = iVar57 + 8;
            if (0xfe < iVar57)
                iVar57 = 0xff;
            MVar34 = (MI_U16)iVar57;
            *pMVar20 = MVar34;
            pMVar20[0x200] = MVar34;
            pMVar20[0x400] = MVar34;
            iVar57 = iVar48;
            pMVar20 = pMVar20 + 1;
        } while (iVar48 != 0x400);
        iVar56 = iVar56 + 0x80;
        pMVar19 = pMVar19 + 0x80;
    } while (iVar56 != 0x200);
    handle2->DUMMY.bEnable = E_SS_IQ_FALSE;
    handle2->DUMMY.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->DUMMY.bLogEn = E_SS_IQ_FALSE;
    pMVar67 = &handle2->DUMMY.stManual;
    pMVar68 = pMVar67;
    do
    {
        pMVar69 = (MI_ISP_IQ_DummyManualAttr_t *)(pMVar68->stParaAPI.s16Dummy0 + 1);
        pMVar68->stParaAPI.s16Dummy0[0] = -1;
        pMVar68->stParaAPI.s16Dummy1[0] = -1;
        pMVar68->stParaAPI.s16Dummy2[0] = -1;
        pMVar68 = pMVar69;
    } while ((MI_ISP_IQ_DummyManualAttr_t *)handle2->DUMMY.stManual.stParaAPI.s16Dummy1 != pMVar69);
    handle2->DUMMY.stManual.stParaAPI.s16Dummy3 = -1;
    handle2->DUMMY.stManual.stParaAPI.s16Dummy4 = -1;
    pMVar49 = &handle2->DUMMY.stAuto;
    do
    {
        iVar56 = 0;
        pMVar21 = pMVar49;
        do
        {
            iVar56 = iVar56 + 1;
            pMVar21->stParaAPI[0].s16Dummy0[0] = -1;
            pMVar21->stParaAPI[0].s16Dummy1[0] = -1;
            pMVar21->stParaAPI[0].s16Dummy2[0] = -1;
            pMVar21 = (MI_ISP_IQ_DummyAutoAttr_t *)(pMVar21->stParaAPI[0].s16Dummy0 + 1);
        } while (iVar56 != 0x100);
        pMVar49->stParaAPI[0].s16Dummy3 = -1;
        pMVar9 = pMVar49->stParaAPI;
        pMVar49->stParaAPI[0].s16Dummy4 = -1;
        pMVar49 = (MI_ISP_IQ_DummyAutoAttr_t *)(pMVar9 + 1);
    } while ((MI_ISP_IQ_DummyAutoAttr_t *)pMVar67 != (MI_ISP_IQ_DummyAutoAttr_t *)(pMVar9 + 1));
    handle2->DUMMY_EX.bEnable = E_SS_IQ_FALSE;
    handle2->DUMMY_EX.bLogEn = E_SS_IQ_FALSE;
    pMVar50 = &handle2->DUMMY_EX.stManual;
    do
    {
        pMVar51 = (MI_ISP_IQ_DummyExManualAttr_t *)(pMVar50->stParaAPI.s16DummyEx0 + 1);
        pMVar50->stParaAPI.s16DummyEx0[0] = -1;
        pMVar50->stParaAPI.s16DummyEx1[0] = -1;
        pMVar50->stParaAPI.s16DummyEx2[0] = -1;
        pMVar50 = pMVar51;
    } while ((MI_ISP_IQ_DummyExManualAttr_t *)handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx1 != pMVar51);
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx3 = -1;
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx4 = -1;
    pMVar31 = handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx2 + 6;
    pMVar70 = handle1->D3DPercentLUTInit;
    do
    {
        pMVar71 = pMVar70 + 1;
        *pMVar31 = (MI_S16)*pMVar70;
        pMVar31 = pMVar31 + 1;
        pMVar70 = pMVar71;
    } while (handle1->D3DPercentLUT != pMVar71);
    handle2->DUMMY_EX.stManual.stParaAPI.s16DummyEx2[0x17] = (u16)handle1->D3DCounterThr;
    handle2->ALSC_ADJ.bEnable = E_SS_IQ_FALSE;
    handle2->ALSC_ADJ.u16ComplexTH = 0;
    handle2->ALSC_ADJ.u16MaxAdjustR = 0x100;
    handle2->ALSC_ADJ.u8DebugLevel = 0;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32X[0] = 0;
    handle2->ALSC_ADJ.u16MinAdjustR = 0x100;
    handle2->ALSC_ADJ.u16MaxAdjustB = 0x100;
    handle2->ALSC_ADJ.u16MinAdjustB = 0x100;
    handle2->ALSC_ADJ.u8CheckRange = '\b';
    handle2->ALSC_ADJ.u8UniformLineTH = '\b';
    handle2->ALSC_ADJ.GlobalStrengthByBv.u16NumOfPoints = 1;
    handle2->ALSC_ADJ.GlobalStrengthByBv.s32Y[0] = 100;
    puVar72 = (void *)((u8 *)s_au16Init1 + 18);
    pMVar83 = u8TemperatureLut;
    do
    {
        puVar65 = puVar72 + 2;
        uVar28 = puVar72[1];
        *(u32 *)pMVar83 = *puVar72;
        *(u32 *)(pMVar83 + 4) = uVar28;
        pMVar83 = pMVar83 + 8;
        puVar72 = puVar65;
    } while (puVar65 != (void *)((u8 *)s_au16Init1 + 34));
    handle2->TEMP.bEnable = E_SS_IQ_FALSE;
    pMVar83 = handle2->TEMP.u8TemperatureLut;
    pMVar77 = u8TemperatureLut;
    do
    {
        pMVar12 = pMVar83 + 1;
        *pMVar83 = *pMVar77;
        pMVar83 = pMVar12;
        pMVar77 = pMVar77 + 1;
    } while (&handle2->TEMP.enOpType != (MI_ISP_IQ_OpType_e *)pMVar12);
    handle2->TEMP.stManual.stParaAPI.u8SharpnessRatio[0] = '2';
    handle2->TEMP.stManual.stParaAPI.u8SharpnessRatio[1] = '2';
    handle2->TEMP.stManual.stParaAPI.u8SaturationRatio = '2';
    handle2->TEMP.stManual.stParaAPI.u8ColorToneRatio[0] = '2';
    handle2->TEMP.enOpType = E_SS_IQ_OP_TYP_AUTO;
    handle2->TEMP.stManual.stParaAPI.s16ObcOffset = 0;
    handle2->TEMP.stManual.stParaAPI.u8DynamicDPRatio = '2';
    handle2->TEMP.stManual.stParaAPI.u8CrosstalkRatio = '2';
    handle2->TEMP.stManual.stParaAPI.u8NRDeSpikeRatio = '2';
    handle2->TEMP.stManual.stParaAPI.u8NR3DRatio[0] = '2';
    handle2->TEMP.stManual.stParaAPI.u8NR3DRatio[1] = '2';
    handle2->TEMP.stManual.stParaAPI.u8NRLumaRatio = '2';
    pMVar11 = &handle2->TEMP.stManual;
    pMVar11->stParaAPI.u8ColorToneRatio[1] = '2';
    pMVar11->stParaAPI.u8ColorToneRatio[2] = '2';
    pMVar73 = &handle2->TEMP.stAuto;
    do
    {
        pMVar73->stParaAPI[0].s16ObcOffset = 0;
        pMVar10 = pMVar73->stParaAPI;
        pMVar73->stParaAPI[0].u8DynamicDPRatio = '2';
        pMVar73->stParaAPI[0].u8CrosstalkRatio = '2';
        pMVar73->stParaAPI[0].u8NRDeSpikeRatio = '2';
        pMVar73->stParaAPI[0].u8NR3DRatio[0] = '2';
        pMVar73->stParaAPI[0].u8NR3DRatio[1] = '2';
        pMVar73->stParaAPI[0].u8NRLumaRatio = '2';
        pMVar73->stParaAPI[0].u8SharpnessRatio[0] = '2';
        pMVar73->stParaAPI[0].u8SharpnessRatio[1] = '2';
        pMVar73->stParaAPI[0].u8SaturationRatio = '2';
        pMVar73->stParaAPI[0].u8ColorToneRatio[0] = '2';
        pMVar73->stParaAPI[0].u8ColorToneRatio[1] = '2';
        pMVar73->stParaAPI[0].u8ColorToneRatio[2] = '2';
        pMVar73 = (MI_ISP_IQ_TempAutoAttr_t *)(pMVar10 + 1);
    } while ((MI_ISP_IQ_TempAutoAttr_t *)&handle2->TEMP.stManual != (MI_ISP_IQ_TempAutoAttr_t *)(pMVar10 + 1));
    CamOsMemcpy(&handle2->WDRCurveAlignHDRtoLDR,&strHDRWdrCurve,0x1b4);
    CamOsMemcpy(&handle2->WDRCurveAlignLDRtoHDR,&strLDRWdrCurve,0xf0);
    handle2->STITCH.bEnable = E_SS_IQ_FALSE;
    handle2->STITCH.stParam.u16Coeff[0] = 0x38;
    handle2->STITCH.stParam.u16Coeff[1] = 0x28;
    handle2->STITCH.stParam.u16Coeff[2] = 0x28;
    handle2->STITCH.stParam.u16Coeff[3] = 0x14;
    handle2->STITCH.stParam.u8EnCycleStitch = 0;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[7] = 0x9a6;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[8] = 0x800;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[0] = 5;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[1] = 0x6ca;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[2] = 5;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[3] = 0x6ca;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[0] = 0x100;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[1] = 0x20;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[4] = 0x1ea;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[5] = 0x400;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[2] = 4;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[3] = 0x400;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[7] = 0xed8;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[8] = 0x800;
    pMVar74 = &handle2->WDRCurveParam;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[4] = -6;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[5] = 0x1432;
    handle2->WDRCurveParam.stManual.stParaAPI.s32GlobalTone[6] = 0x800;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[0] = 0x1ec;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[1] = 0x1000;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[2] = 0x1ec;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[3] = 0x1000;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[4] = 0x400;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[5] = 0x400;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve1[6] = 0x400;
    handle2->WDRCurveParam.stManual.stParaAPI.s32Curve2[6] = -6;
    do
    {
        pMVar74->stAuto.stParaAPI[0].s32Curve1[7] = 0x9a6;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[8] = 0x800;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[6] = -6;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[0] = 5;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[1] = 0x6ca;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[2] = 5;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[3] = 0x6ca;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[0] = 0x100;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[1] = 0x20;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[4] = 0x1ea;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[5] = 0x400;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[2] = 4;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[3] = 0x400;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[4] = -6;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[5] = 0x1432;
        pMVar74->stAuto.stParaAPI[0].s32GlobalTone[6] = 0x800;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[0] = 0x1ec;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[1] = 0x1000;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[2] = 0x1ec;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[3] = 0x1000;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[4] = 0x400;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[5] = 0x400;
        pMVar74->stAuto.stParaAPI[0].s32Curve1[6] = 0x400;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[7] = 0xed8;
        pMVar74->stAuto.stParaAPI[0].s32Curve2[8] = 0x800;
        pMVar74 = (MI_ISP_IQ_WDRCurveParam_TYPE_t *)(pMVar74->stAuto.stParaAPI + 1);
    } while ((MI_ISP_IQ_WDRCurveParam_TYPE_t *)&handle2->WDRCurveParam.stManual != pMVar74);
    handle2->SYS_MCNR.bEnable = E_SS_IQ_TRUE;
    return 0;
}

MS_S32 hal_IQ_API20_SET_ALL(iq_handle_t *handle, MS_U8 omx_ind, MS_U8 isoind)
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
        case 23:
            IQ_API20_SET_YUVGAMA(handle,isoind);
            break;
        case 14:
        case '0':
            IQ_API20_SET_GAMA_C2A_ISP(handle,isoind);
            break;
        case 15:
            IQ_API20_SET_CTG(handle,isoind);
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
        case ')':
            IQ_API20_SET_HDR_EX(handle,isoind);
            break;
        case '*':
            IQ_API20_SET_YEE_EX(handle,isoind);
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
        case '1':
            IQ_API20_SET_XNR(handle,isoind);
            break;
        case '2':
            IQ_API20_SET_TEMP(handle,isoind);
            break;
        case '6':
            IQ_API20_SET_WDR_NR(handle,isoind);
            break;
        case '8':
            IQ_API20_SET_DARKSHADING(handle,isoind);
            break;
        case '9':
            IQ_API20_SET_WDR_LTM(handle,isoind);
            break;
        case ';':
            IQ_API20_SET_COLORTRANS_EX(handle,isoind);
            break;
        case '<':
            IQ_API20_SET_ROI(handle,isoind);
            break;
        case '@':
            IQ_API20_SET_DOBC(handle,isoind);
            break;
        case 'C':
            IQ_API20_SET_STITCH_LPF(handle);
            break;
        case 'H':
            IQ_API20_SET_YCUVM10(handle,isoind);
    }
    return 1;
}

MS_S32 IQ_API20_SET_FCOLOR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    MI_ISP_IQ_FalseColorAutoAttr_t *pMVar2;
    int iVar3;
    MS_U8 *pMVar4;
    MS_U8 *pMVar5;
    MI_U8 MVar6;
    MI_U8 MVar7;
    MI_U8 MVar8;
    MS_U8 MVar9;
    MI_ISP_IQ_OpType_e MVar10;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if ((handle->IQAPI20.BYPASS.BypassCHK[0x1e] == 1) || (handle->IQAPI20.DM.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
                hal_IQ_API20_SET_ALL(handle,30,0xff);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_DM,handle->iq.IQ_DM,0x2e0);
        if (handle->IQAPI20.BYPASS.BypassCHK[6] == 1)
        {
            for (iVar3 = 0; iVar3 < 16; iVar3++)
                handle->iq_api20.IQ_DM[iVar3].data[1] = 0;
        }
        else if (handle->IQAPI20.FCOLOR.bEnable == E_SS_IQ_TRUE)
        {
            pMVar2 = &handle->IQAPI20.FCOLOR.stAuto;
            MVar10 = handle->IQAPI20.FCOLOR.enOpType;
            pMVar4 = handle->iq_api20.IQ_DM[0].data + 1;
            if (handle->IQAPI20.FCOLOR.bDbgEn == E_SS_IQ_FALSE)
            {
                MVar9 = 0;
            }
            else
                MVar9 = 3;
            do
            {
                if (MVar10 == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar8 = pMVar2->stParaAPI[0].u8ColorSpaceSel;
                    MVar7 = pMVar2->stParaAPI[0].u8Preserve;
                    MVar6 = pMVar2->stParaAPI[0].u8Strength;
                }
                else
                {
                    MVar8 = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8ColorSpaceSel;
                    MVar7 = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Preserve;
                    MVar6 = handle->IQAPI20.FCOLOR.stManual.stParaAPI.u8Strength;
                }
                pMVar4[3] = MVar9;
                pMVar2 = (MI_ISP_IQ_FalseColorAutoAttr_t *)(pMVar2->stParaAPI + 1);
                pMVar4[0x1c] = MVar8;
                pMVar4[0x1f] = MVar7;
                pMVar4[0x21] = MVar6;
                pMVar5 = pMVar4 + 0x2e;
                *pMVar4 = 1;
                pMVar4 = pMVar5;
            } while (pMVar5 != handle->iq_api20.IQ_CCM[0].data + 1);
        }
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_NR3D(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 MVar1;
    MS_U8 MVar2;
    MS_U8 MVar3;
    MS_U8 MVar4;
    MI_U16 MVar5;
    MI_U16 MVar6;
    MS_S32 MVar7;
    MI_U8 *p1;
    MS_U8 *pMVar8;
    MS_U8 *pMVar9;
    MS_U8 *pMVar10;
    MI_U8 *p1_00;
    int iVar11;

    MS_U8(*p0) [12];
    MI_BOOL bVar12;
    MS_U16 u16M2SLut [16];
    MS_U8 u8MdThdByY [12];
    MS_U8 u8MdGainByY [12];
    MS_U8 u8TfLut [15];
    MS_U8 u8MdThdByMot [16];
    MS_U8 u8MdGainByMot [16];
    MS_U8 u8M2SHistDelayByDiff [16];
    MS_U8 u8MotShpBlendLut [16];
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar7 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[10] == 1)
        {
            pMVar10 = handle->iq_api20.IQ_NR3D[0].data + 0x1d3;
            do
            {
                *pMVar10 = 0;
                pMVar10[1] = 0;
                pMVar10 = pMVar10 + 0x408;
            } while (handle->iq_api20.IQ_DOBC[5].data + 0x11 != pMVar10);
            handle->doIP1st[2] = 0;
        }
        else if (handle->IQAPI20.NR3D.bEnable == E_SS_IQ_TRUE)
        {
            pMVar10 = handle->iq_api20.IQ_NR3D[0].data + 0x3e;
            p0 = handle->ne0.cal_motion_th;
            p1_00 = handle->IQAPI20.NR3D.stAuto.stParaAPI[0].u8MdThdByY;
            do
            {
                if (handle->IQAPI20.NR3D.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar2 = p1_00[-6];
                    MVar5 = *(MI_U16 *)(p1_00 + -4);
                    MVar3 = ((MI_ISP_IQ_Nr3dParam_t *)(p1_00 + -8))->u8TfStrY;
                    MVar4 = p1_00[-7];
                    MVar6 = *(MI_U16 *)(p1_00 + -2);
                    MVar1 = p1_00[0x68];
                    CamOsMemcpy(u8MdThdByY,p1_00,0xc);
                    CamOsMemcpy(u8MdGainByY,p1_00 + 0xc,0xc);
                    CamOsMemcpy(u16M2SLut,p1_00 + 0x38,0x20);
                    CamOsMemcpy(u8M2SHistDelayByDiff,p1_00 + 0x58,0x10);
                    CamOsMemcpy(u8MotShpBlendLut,p1_00 + 0x78,0x10);
                    CamOsMemcpy(u8MdThdByMot,p1_00 + 0x18,0x10);
                    CamOsMemcpy(u8MdGainByMot,p1_00 + 0x28,0x10);
                    p1 = p1_00 + 0x69;
                }
                else
                {
                    MVar2 = handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThd;
                    MVar5 = handle->IQAPI20.NR3D.stManual.stParaAPI.u16MdGain;
                    MVar3 = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStrY;
                    MVar4 = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfStrC;
                    MVar6 = handle->IQAPI20.NR3D.stManual.stParaAPI.u16MotEdgeRefineStr;
                    MVar1 = handle->IQAPI20.NR3D.stManual.stParaAPI.u8ShdMotSensitivity;
                    CamOsMemcpy(u8MdThdByY,handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThdByY,0xc);
                    CamOsMemcpy(u8MdGainByY,handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdGainByY,0xc);
                    CamOsMemcpy(u16M2SLut,handle->IQAPI20.NR3D.stManual.stParaAPI.u16M2SLut,0x20);
                    CamOsMemcpy(u8M2SHistDelayByDiff, handle->IQAPI20.NR3D.stManual.stParaAPI.u8M2SHistDelayByDiff,0x10);
                    CamOsMemcpy(u8MotShpBlendLut,handle->IQAPI20.NR3D.stManual.stParaAPI.u8MotShpBlendLut, 0x10);
                    CamOsMemcpy(u8MdThdByMot,handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdThdByMot,0x10);
                    CamOsMemcpy(u8MdGainByMot,handle->IQAPI20.NR3D.stManual.stParaAPI.u8MdGainByMot,0x10);
                    p1 = handle->IQAPI20.NR3D.stManual.stParaAPI.u8TfLut;
                }
                iVar11 = 0;
                CamOsMemcpy(u8TfLut,p1,0xf);
                *(MI_U16 *)(pMVar10 + 0x3c3) = MVar5;
                pMVar10[0x3c2] = MVar2;
                pMVar10[0x3c5] = MVar2;
                *(MI_U16 *)(pMVar10 + 0x3c6) = MVar5 + MVar6;
                pMVar10[0x195] = MVar3;
                pMVar10[0x196] = MVar4;
                pMVar10[-0x39] = 15 - MVar1;
                CamOsMemcpy(p0,u8MdThdByY,0xc);
                CamOsMemcpy((ISPNoiseEst_t *)(p0 + -0x10),u8MdGainByY,0xc);
                CamOsMemcpy(pMVar10 + 0xb8,u8MdThdByMot,0x10);
                CamOsMemcpy(pMVar10 + 200,u8MdThdByMot,0x10);
                pMVar8 = u8MdGainByMot;
                pMVar9 = pMVar10 + 0xd8;
                do
                {
                    MVar2 = *pMVar8;
                    iVar11 = iVar11 + 1;
                    *pMVar9 = '0' - MVar2;
                    pMVar9[0x10] = '0' - MVar2;
                    pMVar8 = pMVar8 + 1;
                    pMVar9 = pMVar9 + 1;
                } while (iVar11 != 0x10);
                CamOsMemcpy(pMVar10 + -0x31,u16M2SLut,0x20);
                CamOsMemcpy(pMVar10 + -0x10,u8M2SHistDelayByDiff,0x10);
                CamOsMemcpy(pMVar10 + 0x198,u8MotShpBlendLut,0x10);
                iVar11 = 0xe;
                pMVar8 = pMVar10;
                do
                {
                    pMVar9 = u8TfLut + iVar11;
                    bVar12 = iVar11 != 0;
                    iVar11 = iVar11 + -1;
                    *pMVar8 = *pMVar9;
                    pMVar8 = pMVar8 + 1;
                } while (bVar12);
                p0 = p0 + 1;
                p1_00 = p1_00 + 0x90;
                pMVar10[0x197] = (MS_U8)handle->IQAPI20.NR3D.bDbgEn;
                ((IQ_NR3D_CFG *)(pMVar10 + -0x3e))->data[0] = 1;
                pMVar10 = pMVar10 + 0x408;
            } while (pMVar10 != handle->iq_api20.IQ_DOBC[0].data + 0x3e);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_NR3D,handle->iq.IQ_NR3D,0x4080);
        MVar7 = 0;
    }
    return MVar7;
}

MS_S32 IQ_API20_SET_SpikeNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 MVar1;
    MS_U8 MVar2;
    u8 bVar3;
    MS_U8 MVar4;
    u8 bVar5;
    MS_S32 MVar6;
    MI_U8 *p1;
    int iVar7;
    MS_U8 *pMVar8;
    MS_U8 *pMVar9;
    MI_U16 *p1_00;
    MS_U8 MVar10;
    MS_U8 MVar11;
    MS_U16 u16BlendLut[5];
    MS_U8 u8StrengthByY[15];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[8] == 1)
        {
            for (iVar7 = 0; iVar7 < 16; iVar7++)
                handle->iq_api20.IQ_SpikeNR[iVar7].data[0] = 0;
        }
        else if (handle->IQAPI20.NRDeSpike.bEnable == E_SS_IQ_TRUE)
        {
            p1_00 = handle->IQAPI20.NRDeSpike.stAuto.stParaAPI[0].u16BlendLut;
            pMVar8 = handle->iq_api20.IQ_SpikeNR[0].data + 6;
            do
            {
                if (handle->IQAPI20.NRDeSpike.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar1 = *(MS_U8 *)(p1_00 + -3);
                    MVar11 = ((MI_ISP_IQ_NrDespikeParam_t *)(p1_00 + -4))->u8BlendRatio;
                    MVar2 = *(MI_U8 *)((int)p1_00 + -5);
                    MVar10 = *(MI_U8 *)((int)p1_00 + -7);
                    bVar3 = *(MI_U8 *)((int)p1_00 + -3);
                    MVar4 = *(MS_U8 *)(p1_00 + -2);
                    bVar5 = *(u8 *)(p1_00 + -1);
                    CamOsMemcpy(u16BlendLut,p1_00,10);
                    p1 = (MI_U8 *)(p1_00 + 5);
                }
                else
                {
                    MVar1 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthMeanStd;
                    MVar11 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8BlendRatio;
                    MVar2 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthCornerCross;
                    MVar10 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthCenterNeighbor;
                    bVar3 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffGainCenterNeighbor;
                    MVar4 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffGainMeanStd;
                    bVar5 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8DiffThdCornerCross;
                    CamOsMemcpy(u16BlendLut,handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u16BlendLut,10);
                    p1 = handle->IQAPI20.NRDeSpike.stManual.stParaAPI.u8StrengthByY;
                }
                CamOsMemcpy(u8StrengthByY,p1,0xf);
                pMVar8[-4] = MVar11;
                pMVar8[2] = MVar10;
                pMVar8[4] = MVar1;
                p1_00 = p1_00 + 0x11;
                *(u16 *)pMVar8 = (u16)bVar3;
                *(u16 *)(pMVar8 + 5) = (u16)bVar3;
                pMVar8[3] = MVar2;
                pMVar8[-1] = MVar4;
                *(u16 *)(pMVar8 + -3) = (u16)bVar5;
                CamOsMemcpy(pMVar8 + 0x11,u16BlendLut,10);
                CamOsMemcpy(pMVar8 + 0x28,u8StrengthByY,0xf);
                pMVar9 = pMVar8 + 0x3f;
                ((IQ_SpikeNR_CFG *)(pMVar8 + -6))->data[0] = 1;
                pMVar8 = pMVar9;
            } while (pMVar9 != handle->iq_api20.IQ_DM[0].data + 6);
        }
        MVar6 = 0;
    }
    return MVar6;
}

MS_S32 IQ_API20_SET_YEE(iq_handle_t *handle, MS_U8 isoind)
{
    static const u16 s_au16Init[] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0, 0xa0, 0x110, 0x160, 0x190, 0x1a8, 0x168, 0xc0, 0, 0};
    u16 uVar1;
    MI_ISP_IQ_SharpnessAutoAttr_t *pMVar2;
    MS_S32 MVar3;
    MS_U8 *pMVar4;
    u16 *puVar5;
    u32 uVar6;
    MS_U8 *p0;
    MI_U16 *pMVar7;
    u32 uVar8;
    MS_U8 *p0_00;
    MS_U8 *p0_01;
    MS_U8 *p0_02;
    MS_U8 *p0_03;
    MS_U8 *p0_04;
    MS_U8 *pMVar9;
    u16 uVar10;
    u32 *puVar11;
    u32 *puVar12;
    int iVar13;
    MS_U8 *p0_05;
    MI_U16 *pMVar14;
    MS_U16 *pMVar15;
    u16 *puVar16;
    MI_U16 *p1;
    IQ_YEE_CFG *pIVar17;
    MI_ISP_IQ_SharpnessAutoAttr_t *pMVar18;
    iq_handle_t *piVar19;
    MI_U8 *pMVar20;
    MI_U8 *pMVar21;
    u16 *puVar22;
    MS_U8 *local_b4;
    iq_handle_t *local_b0;
    int local_ac;
    MS_U16 u16DerShiftByY[9];
    MS_U16 u16DerOverShootLimitByY[9];
    MS_U16 u16DerUnderShootLimitByY[9];
    MS_U16 u16ShiftByYBase[16];

    pMVar15 = u16ShiftByYBase;
    puVar11 = (void *)s_au16Init;
    do
    {
        puVar12 = puVar11 + 2;
        uVar6 = puVar11[1];
        *(u32 *)pMVar15 = *puVar11;
        *(u32 *)(pMVar15 + 2) = uVar6;
        pMVar15 = pMVar15 + 4;
        puVar11 = puVar12;
    } while (puVar12 != (void *)((u8 *)s_au16Init + 32));
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar3 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
            handle->D3DCount = handle->D3DCounterThr;
        if (handle->IQAPI20.BYPASS.BypassCHK[9] == 1)
        {
            for (iVar13 = 0; iVar13 < 16; iVar13++)
                handle->iq_api20.IQ_YEE[iVar13].data[0] = 0;
        }
        else if (handle->IQAPI20.SHP.bEnable == E_SS_IQ_TRUE)
        {
            pMVar18 = &handle->IQAPI20.SHP.stAuto;
            pIVar17 = handle->iq_api20.IQ_YEE;
            local_b4 = handle->iq_api20.IQ_YEE[0].data + 0x14c;
            local_ac = 0;
            piVar19 = handle;
            local_b0 = handle;
            do
            {
                p0 = piVar19->iq_api20.IQ_YEE[0].data + 0x2f;
                p0_00 = piVar19->iq_api20.IQ_YEE[0].data + 0xf;
                p0_01 = piVar19->iq_api20.IQ_YEE[0].data + 0xb8;
                p0_02 = piVar19->iq_api20.IQ_YEE[0].data + 0xab;
                p0_03 = piVar19->iq_api20.IQ_YEE[0].data + 0xe7;
                p0_04 = piVar19->iq_api20.IQ_YEE[0].data + 0xc5;
                p0_05 = piVar19->iq_api20.IQ_YEE[0].data + 0x78;
                pMVar4 = piVar19->iq_api20.IQ_YEE[0].data + 0x88;
                pMVar9 = piVar19->iq_api20.IQ_YEE[0].data + 0xd1;
                if (handle->IQAPI20.SHP.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    pIVar17->data[0x1d1] = pMVar18->stParaAPI[0].u8BranchStrength;
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x115) = pMVar18->stParaAPI[0].u16EdgeGain;
                    pIVar17->data[6] = (MS_U8)pMVar18->stParaAPI[0].bROIEn;
                    pIVar17->data[10] = pMVar18->stParaAPI[0].u8SharpnessUD[0];
                    pIVar17->data[0xc] = pMVar18->stParaAPI[0].u8SharpnessUD[1];
                    pIVar17->data[0xe] = pMVar18->stParaAPI[0].u8SharpnessUD[2];
                    pIVar17->data[9] = pMVar18->stParaAPI[0].u8SharpnessD[0];
                    pIVar17->data[0xb] = pMVar18->stParaAPI[0].u8SharpnessD[1];
                    pIVar17->data[0xd] = pMVar18->stParaAPI[0].u8SharpnessD[2];
                    pIVar17->data[0x53] = pMVar18->stParaAPI[0].u8StateByGain[0];
                    pIVar17->data[0x52] = pMVar18->stParaAPI[0].u8StateByOffset[0];
                    pIVar17->data[0x50] = pMVar18->stParaAPI[0].u8StateByGain[1];
                    pIVar17->data[0x4f] = pMVar18->stParaAPI[0].u8StateByOffset[1];
                    CamOsMemcpy(pMVar4,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8StdvByY,9);
                    CamOsMemcpy(p0_05,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8StdvByMot,0x10);
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5d) = pMVar18->stParaAPI[0].u16UDWeiByState[0];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5f) = pMVar18->stParaAPI[0].u16UDWeiByState[1];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x61) = pMVar18->stParaAPI[0].u16UDWeiByState[2];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 99) = pMVar18->stParaAPI[0].u16UDWeiByState[3];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x55) = pMVar18->stParaAPI[0].u16DWeiByState[0];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x57) = pMVar18->stParaAPI[0].u16DWeiByState[1];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x59) = pMVar18->stParaAPI[0].u16DWeiByState[2];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5b) = pMVar18->stParaAPI[0].u16DWeiByState[3];
                    CamOsMemcpy(p0,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16UDWeiByMot,0x20);
                    CamOsMemcpy(p0_00,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16DWeiByMot,0x20);
                    CamOsMemcpy(p0_01,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8UDGainByStd,7);
                    CamOsMemcpy(p0_02,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8DGainByStd,7);
                    CamOsMemcpy(p0_03,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16UDEdgeKillLutUp,0xe);
                    CamOsMemcpy(p0_04,local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16DEdgeKillLutUp,0xe);
                    pMVar7 = local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16UDEdgeKillLutDown;
                    do
                    {
                        *(MI_U16 *)(pMVar9 + 0x24) = -*pMVar7;
                        pMVar9 = pMVar9 + 2;
                        *(MI_U16 *)pMVar9 = -pMVar7[0xe];
                        pMVar7 = pMVar7 + 1;
                    } while (piVar19->iq_api20.IQ_YEE[0].data + 0xdf != pMVar9);
                    pMVar20 = local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8CorByY;
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x66, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16DRatioByState,0x12);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1a4, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8GainByStd,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1ab, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8GainByStdSft,6);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x103,pMVar20,9);
                    pMVar21 = local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8SclByY;
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x10c,pMVar20,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x117,pMVar21,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x120,pMVar21,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x18e, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8GainByMot,0x10);
                    pIVar17->data[0x18d] = pMVar18->stParaAPI[0].u8DerRmNRCnt[0];
                    pIVar17->data[0x18c] = pMVar18->stParaAPI[0].u8DerRmNRCnt[1];
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x16e, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8DerOverShootGain,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x175, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8DerUnderShootGain,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x17c, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8DerGainByMot,0x10);
                    CamOsMemcpy(u16DerOverShootLimitByY, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16DerOverShootLimitByY,0x12);
                    CamOsMemcpy(u16DerUnderShootLimitByY, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u16DerUnderShootLimitByY,0x12);
                    CamOsMemset(u16DerShiftByY,0,0x12);
                    puVar5 = u16DerShiftByY;
                    iVar13 = 1;
                    do
                    {
                        if (iVar13 == 1)
                        {
                            u16DerShiftByY[1] = u16ShiftByYBase[piVar19->iq.IQ_YEE[0].data[0x160]];
                        }
                        else
                        {
                            uVar8 = (u32)u16ShiftByYBase[piVar19->iq.IQ_YEE[0].data[iVar13 + 0x15f]] + (u32)*puVar5;
                            if (0xfffe < uVar8)
                                uVar8 = 0xffff;
                            puVar5[1] = (u16)uVar8;
                        }
                        iVar13 = iVar13 + 1;
                        puVar5 = puVar5 + 1;
                    } while (iVar13 != 9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1b1, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8StrengthByHue,0x18);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1c9, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8StrengthBySat,2);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1d8, local_b0->IQAPI20.SHP.stAuto.stParaAPI[0].u8BranchGainByStd,7);
                    pMVar2 = &local_b0->IQAPI20.SHP.stAuto;
                }
                else
                {
                    pIVar17->data[0x1d1] = handle->IQAPI20.SHP.stManual.stParaAPI.u8BranchStrength;
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x115) = handle->IQAPI20.SHP.stManual.stParaAPI.u16EdgeGain;
                    pIVar17->data[6] = (MS_U8)handle->IQAPI20.SHP.stManual.stParaAPI.bROIEn;
                    pIVar17->data[10] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessUD[0];
                    pIVar17->data[0xc] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessUD[1];
                    pIVar17->data[0xe] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessUD[2];
                    pIVar17->data[9] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessD[0];
                    pIVar17->data[0xb] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessD[1];
                    pIVar17->data[0xd] = handle->IQAPI20.SHP.stManual.stParaAPI.u8SharpnessD[2];
                    pIVar17->data[0x53] = handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByGain[0];
                    pIVar17->data[0x52] = handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByOffset[0];
                    pIVar17->data[0x50] = handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByGain[1];
                    pIVar17->data[0x4f] = handle->IQAPI20.SHP.stManual.stParaAPI.u8StateByOffset[1];
                    CamOsMemcpy(pMVar4,handle->IQAPI20.SHP.stManual.stParaAPI.u8StdvByY,9);
                    CamOsMemcpy(p0_05,handle->IQAPI20.SHP.stManual.stParaAPI.u8StdvByMot,0x10);
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5d) = handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByState[0];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5f) = handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByState[1];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x61) = handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByState[2];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 99) = handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByState[3];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x55) = handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByState[0];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x57) = handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByState[1];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x59) = handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByState[2];
                    *(MI_U16 *)(piVar19->iq_api20.IQ_YEE[0].data + 0x5b) = handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByState[3];
                    p1 = handle->IQAPI20.SHP.stManual.stParaAPI.u16DEdgeKillLutUp;
                    CamOsMemcpy(p0,handle->IQAPI20.SHP.stManual.stParaAPI.u16UDWeiByMot,0x20);
                    CamOsMemcpy(p0_00,handle->IQAPI20.SHP.stManual.stParaAPI.u16DWeiByMot,0x20);
                    CamOsMemcpy(p0_01,handle->IQAPI20.SHP.stManual.stParaAPI.u8UDGainByStd,7);
                    CamOsMemcpy(p0_02,handle->IQAPI20.SHP.stManual.stParaAPI.u8DGainByStd,7);
                    CamOsMemcpy(p0_03,handle->IQAPI20.SHP.stManual.stParaAPI.u16UDEdgeKillLutUp,0xe);
                    CamOsMemcpy(p0_04,p1,0xe);
                    pMVar7 = handle->IQAPI20.SHP.stManual.stParaAPI.u16UDEdgeKillLutDown;
                    do
                    {
                        pMVar14 = pMVar7 + 1;
                        *(MI_U16 *)(pMVar9 + 0x24) = -*pMVar7;
                        pMVar9 = pMVar9 + 2;
                        *(MI_U16 *)pMVar9 = -pMVar7[0xe];
                        pMVar7 = pMVar14;
                    } while (p1 != pMVar14);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x66, handle->IQAPI20.SHP.stManual.stParaAPI.u16DRatioByState,0x12);
                    pMVar20 = handle->IQAPI20.SHP.stManual.stParaAPI.u8CorByY;
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1a4, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByStd,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1ab, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByStdSft,6);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x103,pMVar20,9);
                    pMVar21 = handle->IQAPI20.SHP.stManual.stParaAPI.u8SclByY;
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x10c,pMVar20,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x117,pMVar21,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x120,pMVar21,9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x18e, handle->IQAPI20.SHP.stManual.stParaAPI.u8GainByMot,0x10);
                    pIVar17->data[0x18d] = handle->IQAPI20.SHP.stManual.stParaAPI.u8DerRmNRCnt[0];
                    pIVar17->data[0x18c] = handle->IQAPI20.SHP.stManual.stParaAPI.u8DerRmNRCnt[1];
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x16e, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerOverShootGain,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x175, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerUnderShootGain,7);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x17c, handle->IQAPI20.SHP.stManual.stParaAPI.u8DerGainByMot,0x10);
                    CamOsMemcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP.stManual.stParaAPI.u16DerOverShootLimitByY,0x12);
                    CamOsMemcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP.stManual.stParaAPI.u16DerUnderShootLimitByY,0x12);
                    CamOsMemset(u16DerShiftByY,0,0x12);
                    puVar5 = u16DerShiftByY;
                    iVar13 = 1;
                    do
                    {
                        if (iVar13 == 1)
                        {
                            u16DerShiftByY[1] = u16ShiftByYBase[handle->iq_sub.IQ_YEE.data[0x160]];
                        }
                        else
                        {
                            uVar8 = (u32)u16ShiftByYBase[handle->iq_sub.IQ_YEE.data[iVar13 + 0x15f]] + (u32)*puVar5;
                            if (0xfffe < uVar8)
                                uVar8 = 0xffff;
                            puVar5[1] = (u16)uVar8;
                        }
                        iVar13 = iVar13 + 1;
                        puVar5 = puVar5 + 1;
                    } while (iVar13 != 9);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1b1, handle->IQAPI20.SHP.stManual.stParaAPI.u8StrengthByHue,0x18);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1c9, handle->IQAPI20.SHP.stManual.stParaAPI.u8StrengthBySat,2);
                    CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x1d8, handle->IQAPI20.SHP.stManual.stParaAPI.u8BranchGainByStd,7);
                    pMVar2 = (MI_ISP_IQ_SharpnessAutoAttr_t *)&handle->IQAPI20.SHP.stManual;
                }
                CamOsMemcpy(piVar19->iq_api20.IQ_YEE[0].data + 0x9d,pMVar2->stParaAPI[0].u8ROIStr,8);
                pIVar17->data[0x19f] = (MS_U8)handle->IQAPI20.SHP.bDbgEn;
                puVar5 = u16DerUnderShootLimitByY;
                pMVar9 = piVar19->iq_api20.IQ_YEE[0].data + 0x13a;
                puVar16 = u16DerOverShootLimitByY;
                puVar22 = u16DerShiftByY;
                do
                {
                    uVar1 = *puVar22;
                    uVar8 = (u32)*puVar16 + (u32)uVar1;
                    if (0x7fe < uVar8)
                        uVar8 = 0x7ff;
                    pMVar4 = pMVar9 + 2;
                    *(short *)pMVar4 = (short)uVar8;
                    iVar13 = (u32)uVar1 - (u32)*puVar5;
                    if (iVar13 < 0)
                    {
                        uVar10 = 0;
                    }
                    else
                    {
                        if (0x7fe < iVar13)
                            iVar13 = 0x7ff;
                        uVar10 = (u16)iVar13;
                    }
                    *(u16 *)(pMVar9 + 0x14) = uVar10;
                    puVar5 = puVar5 + 1;
                    pMVar9 = pMVar4;
                    puVar16 = puVar16 + 1;
                    puVar22 = puVar22 + 1;
                } while (local_b4 != pMVar4);
                piVar19 = (iq_handle_t *)(piVar19->iq.IQ_INIT[0].data + 0x3f);
                pIVar17->data[0] = 1;
                local_ac = local_ac + 0x205;
                pMVar18 = (MI_ISP_IQ_SharpnessAutoAttr_t *)(pMVar18->stParaAPI + 1);
                pIVar17 = pIVar17 + 1;
                local_b4 = local_b4 + 0x205;
                local_b0 = (iq_handle_t *)(local_b0->iq.GainTbl1 + 0xb);
            } while (local_ac != 0x2050);
            if (handle->iq_api20.IQ_YEE[handle->iq_info3a.iq_ind_now].data[0x19f] != handle->bIsYEEDbg )
            {
                handle->bIsRetrigger = 1;
                handle->bIsYEEDbg = ~handle->bIsYEEDbg;
            }
        }
        MVar3 = 0;
    }
    return MVar3;
}

MS_S32 IQ_API20_SET_YEE_EX(iq_handle_t *handle, MS_U8 isoind)
{
    static const u16 s_au16Init[] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0, 0xa0, 0x110, 0x160, 0x190, 0x1a8, 0x168, 0xc0, 0, 0};
    u16 uVar1;
    MI_ISP_IQ_SharpnessExAutoAttr_t *pMVar2;
    MS_S32 MVar3;
    u16 *puVar4;
    MI_U16 *pMVar5;
    u32 uVar6;
    u32 uVar7;
    MS_U8 *pMVar8;
    MS_U8 *p0;
    MS_U8 *p0_00;
    MS_U8 *p0_01;
    MS_U8 *p0_02;
    MS_U8 *p0_03;
    MS_U8 *p0_04;
    MS_U8 *p0_05;
    MS_U8 *p0_06;
    MS_U8 *p0_07;
    MS_U8 *p0_08;
    int iVar9;
    MI_U8 *pMVar10;
    MS_U8 *pMVar11;
    u16 uVar12;
    u32 *puVar13;
    u32 *puVar14;
    int iVar15;
    MS_U8 *p0_09;
    MS_U16 *pMVar16;
    u8 bVar17;
    MI_U8 *pMVar18;
    u16 *puVar19;
    u16 *puVar20;
    IQ_YEE1_CFG *pIVar21;
    MI_ISP_IQ_SharpnessExAutoAttr_t *pMVar22;
    iq_handle_t *piVar23;
    int local_cc;
    MS_U8 *local_c8;
    iq_handle_t *local_c4;
    MS_U16 u16DerShiftByY[9];
    MS_U16 u16DerOverShootLimitByY[9];
    MS_U16 u16DerUnderShootLimitByY[9];
    MS_U16 u16ShiftByYBase[16];

    pMVar16 = u16ShiftByYBase;
    puVar13 = (void *)s_au16Init;
    do
    {
        puVar14 = puVar13 + 2;
        uVar6 = puVar13[1];
        *(u32 *)pMVar16 = *puVar13;
        *(u32 *)(pMVar16 + 2) = uVar6;
        pMVar16 = pMVar16 + 4;
        puVar13 = puVar14;
    } while (puVar14 != (void *)((u8 *)s_au16Init + 32));
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar3 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x2a] == 1)
        {
            for (iVar15 = 0; iVar15 < 16; iVar15++)
                handle->iq_api20.IQ_YEE1[iVar15].data[0] = 0;
        }
        else if (handle->IQAPI20.SHP_EX.bEnable == E_SS_IQ_TRUE)
        {
            local_c8 = handle->iq_api20.IQ_YEE1[0].data + 0xcd;
            pMVar22 = &handle->IQAPI20.SHP_EX.stAuto;
            pIVar21 = handle->iq_api20.IQ_YEE1;
            iVar15 = 0;
            local_cc = -0xc435;
            piVar23 = handle;
            local_c4 = handle;
            do
            {
                pMVar8 = piVar23->iq_api20.IQ_YEE1[0].data + 10;
                p0 = piVar23->iq_api20.IQ_YEE1[0].data + 0x122;
                p0_00 = piVar23->iq_api20.IQ_YEE1[0].data + 0x129;
                p0_01 = piVar23->iq_api20.IQ_YEE1[0].data + 0x62;
                p0_02 = piVar23->iq_api20.IQ_YEE1[0].data + 0x6b;
                p0_03 = piVar23->iq_api20.IQ_YEE1[0].data + 0x76;
                p0_04 = piVar23->iq_api20.IQ_YEE1[0].data + 0x7f;
                p0_05 = piVar23->iq_api20.IQ_YEE1[0].data + 0x10d;
                p0_06 = piVar23->iq_api20.IQ_YEE1[0].data + 0xef;
                p0_07 = piVar23->iq_api20.IQ_YEE1[0].data + 0xf6;
                p0_08 = piVar23->iq_api20.IQ_YEE1[0].data + 0xfd;
                pMVar11 = piVar23->iq_api20.IQ_YEE1[0].data + 0x45;
                p0_09 = piVar23->iq_api20.IQ_YEE1[0].data + 0x35;
                if (handle->IQAPI20.SHP_EX.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    pIVar21->data[0x2b] = pMVar22->stParaAPI[0].u8StateByGain;
                    pIVar21->data[0x2a] = pMVar22->stParaAPI[0].u8StateByOffset;
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x74) = pMVar22->stParaAPI[0].u16EdgeGain;
                    pIVar21->data[5] = (MS_U8)pMVar22->stParaAPI[0].bROIEn;
                    pIVar21->data[8] = pMVar22->stParaAPI[0].u8Sharpness[0];
                    pIVar21->data[9] = pMVar22->stParaAPI[0].u8Sharpness[1];
                    CamOsMemcpy(pMVar11,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8StdvByY,9);
                    CamOsMemcpy(p0_09,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8StdvByMot,0x10);
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x2d) = pMVar22->stParaAPI[0].u16WeiByState[0];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x2f) = pMVar22->stParaAPI[0].u16WeiByState[1];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x31) = pMVar22->stParaAPI[0].u16WeiByState[2];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x33) = pMVar22->stParaAPI[0].u16WeiByState[3];
                    pMVar10 = local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8CorByY;
                    CamOsMemcpy(pMVar8,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u16WeiByMot,0x20);
                    CamOsMemcpy(p0,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8GainByStd,7);
                    CamOsMemcpy(p0_00,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8GainByStdSft,6);
                    CamOsMemcpy(p0_01,pMVar10,9);
                    pMVar18 = local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8SclByY;
                    CamOsMemcpy(p0_02,pMVar10,9);
                    CamOsMemcpy(p0_03,pMVar18,9);
                    CamOsMemcpy(p0_04,pMVar18,9);
                    CamOsMemcpy(p0_05,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8GainByMot,0x10);
                    CamOsMemcpy(p0_06,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8DerOverShootGain,7);
                    CamOsMemcpy(p0_07,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8DerUnderShootGain,7);
                    CamOsMemcpy(p0_08,local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8DerGainByMot,0x10);
                    CamOsMemcpy(u16DerOverShootLimitByY, local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u16DerOverShootLimitByY,0x12);
                    CamOsMemcpy(u16DerUnderShootLimitByY, local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u16DerUnderShootLimitByY,0x12);
                    CamOsMemset(u16DerShiftByY,0,0x12);
                    puVar4 = u16DerShiftByY;
                    iVar9 = 1;
                    do
                    {
                        if (iVar9 == 1)
                        {
                            u16DerShiftByY[1] = u16ShiftByYBase[piVar23->iq.IQ_YEE1[0].data[0xe1]];
                        }
                        else
                        {
                            uVar7 = (u32)u16ShiftByYBase[piVar23->iq.IQ_YEE1[0].data[iVar9 + 0xe0]] + (u32)*puVar4;
                            if (0xfffe < uVar7)
                                uVar7 = 0xffff;
                            puVar4[1] = (u16)uVar7;
                        }
                        iVar9 = iVar9 + 1;
                        puVar4 = puVar4 + 1;
                    } while (iVar9 != 9);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0xa1, local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u16EdgeKillLutUp,0xe);
                    pMVar11 = piVar23->iq_api20.IQ_YEE1[0].data + 0xad;
                    pMVar10 = local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8EdgeKillLutSft;
                    iVar9 = 0;
                    pMVar5 = local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u16EdgeKillLutDown;
                    do
                    {
                        if (iVar9 != 6)
                        {
                            bVar17 = *pMVar10;
                            if (0xe < bVar17)
                                bVar17 = 0xf;
                            pMVar10[local_cc] = bVar17;
                        }
                        iVar9 = iVar9 + 1;
                        pMVar10 = pMVar10 + 1;
                        pMVar11 = pMVar11 + 2;
                        *(MI_U16 *)pMVar11 = -*pMVar5;
                        pMVar5 = pMVar5 + 1;
                    } while (iVar9 != 7);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0x12f, local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8StrengthByHue,0x18);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0x147, local_c4->IQAPI20.SHP_EX.stAuto.stParaAPI[0].u8StrengthBySat,2);
                    pMVar2 = &local_c4->IQAPI20.SHP_EX.stAuto;
                }
                else
                {
                    pIVar21->data[0x2b] = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StateByGain;
                    pIVar21->data[0x2a] = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StateByOffset;
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x74) = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16EdgeGain;
                    pIVar21->data[5] = (MS_U8)handle->IQAPI20.SHP_EX.stManual.stParaAPI.bROIEn;
                    pIVar21->data[8] = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8Sharpness[0];
                    pIVar21->data[9] = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8Sharpness[1];
                    CamOsMemcpy(pMVar11,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StdvByY,9);
                    CamOsMemcpy(p0_09,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StdvByMot,0x10);
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x2d) = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByState[0];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x2f) = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByState[1];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x31) = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByState[2];
                    *(MI_U16 *)(piVar23->iq_api20.IQ_YEE1[0].data + 0x33) = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByState[3];
                    pMVar10 = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8CorByY;
                    CamOsMemcpy(pMVar8,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16WeiByMot,0x20);
                    CamOsMemcpy(p0,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByStd,7);
                    CamOsMemcpy(p0_00,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByStdSft,6);
                    CamOsMemcpy(p0_01,pMVar10,9);
                    pMVar18 = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8SclByY;
                    CamOsMemcpy(p0_02,pMVar10,9);
                    CamOsMemcpy(p0_03,pMVar18,9);
                    CamOsMemcpy(p0_04,pMVar18,9);
                    CamOsMemcpy(p0_05,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8GainByMot,0x10);
                    CamOsMemcpy(p0_06,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerOverShootGain,7);
                    CamOsMemcpy(p0_07,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerUnderShootGain,7);
                    CamOsMemcpy(p0_08,handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8DerGainByMot,0x10);
                    CamOsMemcpy(u16DerOverShootLimitByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16DerOverShootLimitByY,0x12);
                    CamOsMemcpy(u16DerUnderShootLimitByY, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16DerUnderShootLimitByY,0x12);
                    CamOsMemset(u16DerShiftByY,0,0x12);
                    puVar4 = u16DerShiftByY;
                    iVar9 = 1;
                    do
                    {
                        if (iVar9 == 1)
                        {
                            u16DerShiftByY[1] = u16ShiftByYBase[handle->iq_sub.IQ_YEE1.data[0xe1]];
                        }
                        else
                        {
                            uVar7 = (u32)u16ShiftByYBase[handle->iq_sub.IQ_YEE1.data[iVar9 + 0xe0]] + (u32)*puVar4;
                            if (0xfffe < uVar7)
                                uVar7 = 0xffff;
                            puVar4[1] = (u16)uVar7;
                        }
                        iVar9 = iVar9 + 1;
                        puVar4 = puVar4 + 1;
                    } while (iVar9 != 9);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0xa1, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16EdgeKillLutUp,0xe);
                    pMVar10 = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8EdgeKillLutSft;
                    iVar9 = 0;
                    pMVar5 = handle->IQAPI20.SHP_EX.stManual.stParaAPI.u16EdgeKillLutDown;
                    do
                    {
                        if (iVar9 != 6)
                        {
                            bVar17 = *pMVar10;
                            if (0xe < bVar17)
                                bVar17 = 0xf;
                            pMVar10[iVar15 + -0xd475] = bVar17;
                        }
                        iVar9 = iVar9 + 1;
                        pMVar10 = pMVar10 + 1;
                        *(MI_U16 *)((int)(pMVar5 + 1) + iVar15 + -0xd455) = -*pMVar5;
                        pMVar5 = pMVar5 + 1;
                    } while (iVar9 != 7);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0x12f, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthByHue,0x18);
                    CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0x147, handle->IQAPI20.SHP_EX.stManual.stParaAPI.u8StrengthBySat,2);
                    pMVar2 = (MI_ISP_IQ_SharpnessExAutoAttr_t *)&handle->IQAPI20.SHP_EX.stManual;
                }
                CamOsMemcpy(piVar23->iq_api20.IQ_YEE1[0].data + 0x5a,pMVar2->stParaAPI[0].u8ROIStr,8);
                pIVar21->data[0x11e] = (MS_U8)handle->IQAPI20.SHP_EX.bDbgEn;
                puVar4 = u16DerUnderShootLimitByY;
                pMVar11 = piVar23->iq_api20.IQ_YEE1[0].data + 0xbb;
                puVar19 = u16DerOverShootLimitByY;
                puVar20 = u16DerShiftByY;
                do
                {
                    uVar1 = *puVar20;
                    uVar7 = (u32)*puVar19 + (u32)uVar1;
                    if (0x7fe < uVar7)
                        uVar7 = 0x7ff;
                    pMVar8 = pMVar11 + 2;
                    *(short *)pMVar8 = (short)uVar7;
                    iVar9 = (u32)uVar1 - (u32)*puVar4;
                    if (iVar9 < 0)
                    {
                        uVar12 = 0;
                    }
                    else
                    {
                        if (0x7fe < iVar9)
                            iVar9 = 0x7ff;
                        uVar12 = (u16)iVar9;
                    }
                    *(u16 *)(pMVar11 + 0x14) = uVar12;
                    puVar4 = puVar4 + 1;
                    pMVar11 = pMVar8;
                    puVar19 = puVar19 + 1;
                    puVar20 = puVar20 + 1;
                } while (local_c8 != pMVar8);
                pIVar21->data[0] = 1;
                iVar15 = iVar15 + 0x151;
                piVar23 = (iq_handle_t *)((int)piVar23->iq.GainTbl1 + 0xd);
                pMVar22 = (MI_ISP_IQ_SharpnessExAutoAttr_t *)(pMVar22->stParaAPI + 1);
                local_c8 = local_c8 + 0x151;
                pIVar21 = pIVar21 + 1;
                local_c4 = (iq_handle_t *)local_c4->iq.GainTbl0;
                local_cc = local_cc + 0x4d;
            } while (iVar15 != 0x1510);
        }
        MVar3 = 0;
    }
    return MVar3;
}

MS_S32 IQ_API20_SET_GNR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 MVar1;
    MS_U8 MVar2;
    MS_U8 MVar3;
    MS_U8 MVar4;
    MS_S32 MVar5;
    u8 *pbVar6;
    MI_U8 *pMVar7;
    MI_U8 *pMVar8;
    u8 bVar9;
    u8 bVar10;
    int iVar11;
    MI_U8 *pMVar12;
    IQ_GNR_CFG *pIVar13;
    u8 bVar14;
    MI_ISP_IQ_NrLumaAdvAutoAttr_t *pMVar15;
    iq_handle_t *piVar16;
    iq_handle_t *piVar17;
    iq_handle_t *piVar18;
    u8 bVar19;
    MS_U16 u16Strength[2];
    MS_U16 u16EdgeThByLuma[8];
    MS_U8 u8SF3_StrByHue_SatTh[2];
    MS_U8 u8HotPix[4];
    MS_U8 u8DarkPix[4];
    MS_U8 u8EdgeThByRadius_Sft[5];
    MS_U8 u8EdgeThByRadius[6];
    MS_U8 u8LumaSft[7];
    MS_U8 u8SF3_StrByDir_Sft[7];
    MS_U8 u8SF3_StrByLuma[8];
    MS_U8 u8SF3_StrByDir[8];
    MS_U8 u8SF4_StrByLuma[8];
    MS_U8 u8StrengthByLuma[8];
    MS_U8 u8EdgeThByMot[16];
    MS_U8 u8EdgeThByMot1[16];
    MS_U8 u8SF3_KerWei[16];
    MS_U8 u8SF3_StrByMot[16];
    MS_U8 u8SF4_KerWei[16];
    MS_U8 u8SF4_StrByMot[16];
    MS_U8 u8StrengthByMot[16];
    MS_U8 u8SF3_StrByHue[24];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar5 = -1;
    }
    else
    {
        pIVar13 = handle->iq_api20.IQ_GNR;
        iVar11 = 0;
        if (handle->IQAPI20.BYPASS.BypassCHK[0x2c] == 1)
        {
            do
            {
                pIVar13->data[iVar11] = 0;
                iVar11 = iVar11 + 0x126;
            } while (iVar11 != 0x1260);
        }
        else
        {
            do
            {
                pIVar13->data[iVar11] = 1;
                iVar11 = iVar11 + 0x126;
            } while (iVar11 != 0x1260);
            if (handle->IQAPI20.GNR.bEnable == E_SS_IQ_TRUE)
            {
                MVar2 = handle->IQAPI20.GNR.u8DbgMode;
                pMVar15 = &handle->IQAPI20.GNR.stAuto;
                piVar16 = handle;
                piVar17 = handle;
                do
                {
                    if (handle->IQAPI20.GNR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                    {
                        MVar1 = pMVar15->stParaAPI[0].u8DarkPixCnt;
                        bVar9 = pMVar15->stParaAPI[0].u8HotPixCnt;
                        CamOsMemcpy(u8HotPix,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8HotPix,4);
                        iVar11 = 0xc - (u32)bVar9;
                        CamOsMemcpy(u8DarkPix,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8DarkPix,4);
                        CamOsMemcpy(u16EdgeThByLuma,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u16EdgeThByLuma, 0x10);
                        CamOsMemcpy(u8LumaSft,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8LumaSft,7);
                        CamOsMemcpy(u8EdgeThByMot,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8EdgeThByMot,0x10) ;
                        CamOsMemcpy(u8EdgeThByMot1,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8EdgeThByMot1, 0x10);
                        CamOsMemcpy(u8EdgeThByRadius_Sft, piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8EdgeThByRadius_Sft,5);
                        CamOsMemcpy(u8EdgeThByRadius,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8EdgeThByRadius ,6);
                        bVar14 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        iVar11 = 0x80 - (u32)pMVar15->stParaAPI[0].u8SF1_str;
                        bVar9 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        iVar11 = 0x80 - (u32)pMVar15->stParaAPI[0].u8SF2_str;
                        bVar10 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        MVar3 = pMVar15->stParaAPI[0].u8SF3_KerStr;
                        CamOsMemcpy(u8SF3_KerWei,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_KerWei,0x10);
                        iVar11 = 0;
                        pbVar6 = u8SF3_StrByLuma;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByLuma;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 8);
                        iVar11 = 0;
                        pbVar6 = u8SF3_StrByMot;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByMot;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 0x10);
                        iVar11 = 0;
                        pbVar6 = u8SF3_StrByHue;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByHue;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 0x18);
                        CamOsMemcpy(u8SF3_StrByHue_SatTh, piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByHue_SatTh,2);
                        iVar11 = 0;
                        pbVar6 = u8SF3_StrByDir;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByDir;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 8);
                        CamOsMemcpy(u8SF3_StrByDir_Sft, piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF3_StrByDir_Sft,7);
                        bVar19 = pMVar15->stParaAPI[0].u8SF4_KerStr;
                        CamOsMemcpy(u8SF4_KerWei,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF4_KerWei,0x10);
                        iVar11 = 0;
                        pbVar6 = u8SF4_StrByMot;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF4_StrByMot;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 0x10);
                        iVar11 = 0;
                        pbVar6 = u8SF4_StrByLuma;
                        pMVar7 = piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8SF4_StrByLuma;
                        do
                        {
                            iVar11 = iVar11 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar7 + 1;
                        } while (iVar11 != 8);
                        CamOsMemcpy(u16Strength,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u16Strength,4);
                        CamOsMemcpy(u8StrengthByMot,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8StrengthByMot, 0x10);
                        CamOsMemcpy(u8StrengthByLuma,piVar16->IQAPI20.GNR.stAuto.stParaAPI[0].u8StrengthByLuma ,8);
                        MVar4 = pMVar15->stParaAPI[0].u8CombinationRatio;
                    }
                    else
                    {
                        MVar1 = handle->IQAPI20.GNR.stManual.stParaAPI.u8DarkPixCnt;
                        bVar9 = handle->IQAPI20.GNR.stManual.stParaAPI.u8HotPixCnt;
                        CamOsMemcpy(u8HotPix,handle->IQAPI20.GNR.stManual.stParaAPI.u8HotPix,4);
                        iVar11 = 0xc - (u32)bVar9;
                        CamOsMemcpy(u8DarkPix,handle->IQAPI20.GNR.stManual.stParaAPI.u8DarkPix,4);
                        CamOsMemcpy(u16EdgeThByLuma,handle->IQAPI20.GNR.stManual.stParaAPI.u16EdgeThByLuma, 0x10);
                        CamOsMemcpy(u8LumaSft,handle->IQAPI20.GNR.stManual.stParaAPI.u8LumaSft,7);
                        CamOsMemcpy(u8EdgeThByMot,handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByMot,0x10);
                        CamOsMemcpy(u8EdgeThByMot1,handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByMot1,0x10) ;
                        CamOsMemcpy(u8EdgeThByRadius_Sft, handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByRadius_Sft,5);
                        CamOsMemcpy(u8EdgeThByRadius,handle->IQAPI20.GNR.stManual.stParaAPI.u8EdgeThByRadius,6 );
                        bVar14 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        iVar11 = 0x80 - (u32)handle->IQAPI20.GNR.stManual.stParaAPI.u8SF1_str;
                        bVar9 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        iVar11 = 0x80 - (u32)handle->IQAPI20.GNR.stManual.stParaAPI.u8SF2_str;
                        bVar10 = (u8)iVar11 & ~(u8)(iVar11 >> 0x1f);
                        MVar3 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_KerStr;
                        CamOsMemcpy(u8SF3_KerWei,handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_KerWei,0x10);
                        pbVar6 = u8SF3_StrByLuma;
                        pMVar7 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByLuma;
                        do
                        {
                            pMVar12 = pMVar7 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar12;
                        } while (pMVar12 != handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByMot);
                        pMVar7 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByHue;
                        pbVar6 = u8SF3_StrByMot;
                        do
                        {
                            pMVar8 = pMVar12 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar12) & ~(u8)((int)(0x80 - (u32)*pMVar12) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar12 = pMVar8;
                        } while (pMVar7 != pMVar8);
                        pMVar12 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByHue_SatTh;
                        pbVar6 = u8SF3_StrByHue;
                        do
                        {
                            pMVar8 = pMVar7 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar8;
                        } while (pMVar12 != pMVar8);
                        CamOsMemcpy(u8SF3_StrByHue_SatTh,pMVar12,2);
                        pbVar6 = u8SF3_StrByDir;
                        pMVar7 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByDir;
                        do
                        {
                            pMVar12 = pMVar7 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar12;
                        } while (pMVar12 != &handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_KerStr);
                        CamOsMemcpy(u8SF3_StrByDir_Sft, handle->IQAPI20.GNR.stManual.stParaAPI.u8SF3_StrByDir_Sft,7);
                        bVar19 = *pMVar12;
                        CamOsMemcpy(u8SF4_KerWei,handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_KerWei,0x10);
                        pMVar12 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_StrByMot;
                        pbVar6 = u8SF4_StrByMot;
                        pMVar7 = pMVar12;
                        do
                        {
                            pMVar8 = pMVar7 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar8;
                        } while (((u8 *)&handle->IQAPI20.GNR.stManual.stParaAPI + 0xc9) != pMVar8);
                        pbVar6 = u8SF4_StrByLuma;
                        pMVar7 = handle->IQAPI20.GNR.stManual.stParaAPI.u8SF4_StrByLuma;
                        do
                        {
                            pMVar8 = pMVar7 + 1;
                            *pbVar6 = (u8)(0x80 - (u32)*pMVar7) & ~(u8)((int)(0x80 - (u32)*pMVar7) >> 0x1f);
                            pbVar6 = pbVar6 + 1;
                            pMVar7 = pMVar8;
                        } while (pMVar12 != pMVar8);
                        CamOsMemcpy(u16Strength,handle->IQAPI20.GNR.stManual.stParaAPI.u16Strength,4);
                        CamOsMemcpy(u8StrengthByMot,handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByMot, 0x10);
                        CamOsMemcpy(u8StrengthByLuma,handle->IQAPI20.GNR.stManual.stParaAPI.u8StrengthByLuma,8 );
                        MVar4 = handle->IQAPI20.GNR.stManual.stParaAPI.u8CombinationRatio;
                    }
                    pIVar13->data[0xa7] = bVar14;
                    pIVar13->data[0xa8] = MVar1;
                    piVar18 = (iq_handle_t *)((int)piVar17->iq.GainTbl0 + 0x22);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x67,u8HotPix,4);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x6b,u8DarkPix,4);
                    piVar16 = (iq_handle_t *)(piVar16->iq.IRISOTbl[0xe] + 6);
                    pIVar13->data[4] = MVar2;
                    pMVar15 = (MI_ISP_IQ_NrLumaAdvAutoAttr_t *)(pMVar15->stParaAPI + 1);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xd9,u16EdgeThByLuma,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xe9,u8LumaSft,7);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x47,u8EdgeThByMot,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x57,u8EdgeThByMot1,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xaa,u8EdgeThByRadius_Sft,5);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xd2,u8EdgeThByRadius,6);
                    pIVar13->data[0xcf] = bVar9;
                    pIVar13->data[0xd0] = bVar10;
                    pIVar13->data[0x35] = MVar3;
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x37,u8SF3_KerWei,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x21,u8SF3_StrByLuma,8);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xbf,u8SF3_StrByMot,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x7f,u8SF3_StrByHue,0x18);
                    pIVar13->data[0x97] = u8SF3_StrByHue_SatTh[0];
                    pIVar13->data[0x98] = u8SF3_StrByHue_SatTh[1];
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xfd,u8SF3_StrByDir,8);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x105,u8SF3_StrByDir_Sft,7);
                    pIVar13->data[0xd1] = bVar19;
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x6f,u8SF4_KerWei,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x114,u8SF4_StrByMot,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x10c,u8SF4_StrByLuma,8);
                    *(MS_U16 *)(pIVar13->data + 0x31) = u16Strength[0];
                    *(MS_U16 *)(pIVar13->data + 0x33) = u16Strength[1];
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0x11,u8StrengthByMot,0x10);
                    CamOsMemcpy(piVar17->iq_api20.IQ_GNR[0].data + 0xf0,u8StrengthByLuma,8);
                    pIVar13->data[0x36] = MVar4;
                    pIVar13->data[0] = 1;
                    pIVar13 = pIVar13 + 1;
                    piVar17 = piVar18;
                } while (piVar18 != (iq_handle_t *)(handle->iq.IQ_NR3D[3].data + 0x34c));
            }
        }
        MVar5 = 0;
    }
    return MVar5;
}

MS_S32 IQ_API20_SET_DPC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 *pMVar1;
    u16 uVar2;
    u16 uVar3;
    u8 uVar4;
    u16 uVar5;
    MS_S32 MVar6;
    int iVar7;
    int iVar8;
    MI_U16 *pMVar9;
    u32 uVar11;
    u16 *puVar12;
    u32 uVar13;
    u16 *puVar14;
    MS_U8 *pMVar15;
    MS_U8 *pMVar16;
    u32 uVar17;
    u32 uVar18;
    u32 uVar19;
    MS_U8 *pMVar20;
    MI_U16 *pMVar21;
    u16 *puVar22;
    u8 uVar23;
    u32 uVar24;
    MI_U16 *pMVar25;
    u16 *puVar26;
    MI_U16 *pMVar27;
    u8 uVar28;
    int local_80;
    u32 local_7c;
    MS_U16 u16DiffLut[6];
    MS_U16 u16YLut[6];
    MI_U16 *pMVar10;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if ((handle->IQAPI20.BYPASS.BypassCHK[0x27] == 1) || (handle->IQAPI20.DPC_CLUSTER.bEnable == E_SS_IQ_TRUE))
        {
            if (isoind != 0xff)
                hal_IQ_API20_SET_ALL(handle,'\'',0xff);
        }
        else
            CamOsMemcpy(handle->iq_api20.IQ_DPC,handle->iq.IQ_DPC,0xa10);
        if (handle->IQAPI20.BYPASS.BypassCHK[0x13] == 1)
        {
            pMVar15 = handle->iq_api20.IQ_DPC[0].data + 3;
            do
            {
                *pMVar15 = 0;
                pMVar16 = pMVar15 + 0xa1;
                pMVar15[1] = 0;
                pMVar15 = pMVar16;
            } while (handle->iq_api20.IQ_ANTICT[0].data + 3 != pMVar16);
        }
        else if (handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
        {
            pMVar21 = handle->IQAPI20.DPC.stAuto.stParaAPI[0].u16DiffLut;
            local_80 = 0;
            pMVar15 = handle->iq_api20.IQ_DPC[0].data + 0x42;
            do
            {
                if (handle->IQAPI20.DPC.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    uVar5 = pMVar21[-4];
                    uVar2 = pMVar21[-3];
                    uVar23 = (u8)((MI_ISP_IQ_DynamicDpParam_t *)(pMVar21 + -10))->bHotPixEn;
                    uVar3 = pMVar21[-8];
                    uVar28 = (u8)*(MI_ISP_IQ_Bool_e *)(pMVar21 + -6);
                    uVar4 = (u8)*(MI_ISP_IQ_Bool_e *)(pMVar21 + -2);
                    iVar7 = 0;
                    pMVar9 = u16YLut;
                    pMVar25 = u16DiffLut;
                    pMVar27 = pMVar21;
                    do
                    {
                        iVar7 = iVar7 + 1;
                        *pMVar25 = *pMVar27;
                        *pMVar9 = pMVar27[6];
                        pMVar9 = pMVar9 + 1;
                        pMVar25 = pMVar25 + 1;
                        pMVar27 = pMVar27 + 1;
                    } while (iVar7 != 6);
                }
                else
                {
                    uVar5 = handle->IQAPI20.DPC.stManual.stParaAPI.u16DarkPixCompSlpoe;
                    uVar2 = handle->IQAPI20.DPC.stManual.stParaAPI.u16DPCTH;
                    uVar23 = (u8)handle->IQAPI20.DPC.stManual.stParaAPI.bHotPixEn;
                    uVar3 = handle->IQAPI20.DPC.stManual.stParaAPI.u16HotPixCompSlpoe;
                    uVar28 = (u8)handle->IQAPI20.DPC.stManual.stParaAPI.bDarkPixEn;
                    uVar4 = (u8)handle->IQAPI20.DPC.stManual.stParaAPI.bBlendEn;
                    pMVar9 = handle->IQAPI20.DPC.stManual.stParaAPI.u16DiffLut;
                    pMVar25 = u16DiffLut;
                    pMVar27 = u16YLut;
                    do
                    {
                        pMVar10 = pMVar9 + 1;
                        *pMVar25 = *pMVar9;
                        *pMVar27 = pMVar9[6];
                        pMVar9 = pMVar10;
                        pMVar25 = pMVar25 + 1;
                        pMVar27 = pMVar27 + 1;
                    } while (handle->IQAPI20.DPC.stManual.stParaAPI.u16YLut != pMVar10);
                }
                local_7c = (u32)uVar5;
                pMVar15[-0x3f] = uVar23;
                uVar13 = (u32)uVar3 << 4;
                pMVar15[-0x3e] = uVar28;
                uVar11 = (u32)uVar2 << 4;
                puVar26 = u16DiffLut;
                if (0xffe < uVar13)
                    uVar13 = 0xfff;
                pMVar16 = pMVar15 + -0x14;
                local_7c = local_7c << 4;
                uVar5 = (u16)uVar13;
                *(u16 *)(pMVar15 + -0x26) = uVar5;
                *(u16 *)(pMVar15 + -0x24) = uVar5;
                if (0xffe < local_7c)
                    local_7c = 0xfff;
                *(u16 *)(pMVar15 + -0x22) = uVar5;
                uVar2 = (u16)local_7c;
                if (0xffe < uVar11)
                    uVar11 = 0xfff;
                uVar3 = (u16)uVar11;
                *(u16 *)(pMVar15 + -0x20) = uVar5;
                pMVar15[-0x3d] = uVar4 != E_SS_IQ_FALSE;
                puVar22 = u16YLut;
                *(u16 *)(pMVar15 + -0x1e) = uVar5;
                *(u16 *)(pMVar15 + -0x3c) = uVar3;
                *(u16 *)(pMVar15 + -0x3a) = uVar3;
                *(u16 *)(pMVar15 + -0x38) = uVar3;
                *(u16 *)(pMVar15 + -0x36) = uVar3;
                *(u16 *)(pMVar15 + -0x1c) = uVar2;
                *(u16 *)(pMVar15 + -0x1a) = uVar2;
                *(u16 *)(pMVar15 + -0x18) = uVar2;
                *(u16 *)(pMVar15 + -0x16) = uVar2;
                *(u16 *)(pMVar15 + -0x14) = uVar2;
                puVar12 = puVar26;
                puVar14 = puVar22;
                pMVar20 = pMVar15 + -10;
                do
                {
                    pMVar1 = pMVar20 + 2;
                    *(u16 *)pMVar1 = *puVar12;
                    *(u16 *)(pMVar20 + 0x22) = *puVar14;
                    puVar12 = puVar12 + 1;
                    puVar14 = puVar14 + 1;
                    pMVar20 = pMVar1;
                } while (pMVar15 != pMVar1);
                uVar11 = (u32)u16DiffLut[4];
                iVar7 = 0;
                uVar17 = (u32)u16DiffLut[5];
                uVar24 = (u32)u16YLut[0];
                uVar13 = (u32)u16YLut[4];
                uVar18 = (u32)u16YLut[5];
                uVar19 = (u32)u16DiffLut[0];
                do
                {
                    if (iVar7 == 0)
                    {
                        iVar8 = ((int)(uVar19 << 10) / (int)((u32)*(u16 *)(pMVar15 + -0x12)));
                        *(u16 *)(pMVar15 + 2) = (u16)iVar8;
                        iVar8 = ((int)((uVar24 - 0x400) * 0x400) / (int)((u32)*(u16 *)(pMVar15 + 0xe)));
                        uVar5 = (u16)iVar8;
                        pMVar20 = pMVar15 + 0x22;
                    LAB_6004897c:
                        *(u16 *)pMVar20 = uVar5;
                    }
                    else
                    {
                        if (iVar7 == 5)
                        {
                            iVar8 = ((int)((uVar17 - uVar11) * 0x400) / (int)(0xfff - (u32)*(u16 *)(pMVar15 + -10)));
                            *(u16 *)(pMVar15 + 0xc) = (u16)iVar8;
                            iVar8 = ((int)((uVar18 - uVar13) * 0x400) / (int)(0xfff - (u32)*(u16 *)(pMVar15 + 0x16)));
                            uVar5 = (u16)iVar8;
                            pMVar20 = pMVar15 + 0x2c;
                            goto LAB_6004897c;
                        }
                        iVar8 = ((int)(((u32)*puVar26 - (u32)puVar26[-1]) * 0x400) / (int)((u32)*(u16 *)(pMVar16 + 2) - (u32)*(u16 *)pMVar16));
                        uVar5 = puVar22[-1];
                        *(u16 *)(pMVar16 + 0x16) = (u16)iVar8;
                        iVar8 = ((int)(((u32)*puVar22 - (u32)uVar5) * 0x400) / (int)((u32)*(u16 *)(pMVar16 + 0x22) - (u32)*(u16 *)(pMVar16 + 0x20)));
                        *(u16 *)(pMVar16 + 0x36) = (u16)iVar8;
                    }
                    iVar7 = iVar7 + 1;
                    puVar26 = puVar26 + 1;
                    pMVar16 = pMVar16 + 2;
                    puVar22 = puVar22 + 1;
                } while (iVar7 != 6);
                pMVar21 = pMVar21 + 0x16;
                ((IQ_DPC_CFG *)(pMVar15 + -0x42))->data[0] = 1;
                local_80 = local_80 + 0xa1;
                pMVar15 = pMVar15 + 0xa1;
            } while (local_80 != 0xa10);
        }
        MVar6 = 0;
    }
    return MVar6;
}

MS_S32 IQ_API20_SET_DPC_CLUSTER(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    MI_U16 *pMVar3;
    MS_U8 *pMVar4;
    MI_U16 *pMVar5;
    int iVar7;
    MI_U16 *pMVar8;
    MS_U16 *pMVar9;
    int iVar10;
    MS_U8 MVar11;
    MS_U16 *pMVar12;
    MI_U16 *pMVar13;
    MI_U16 *pMVar14;
    MS_U8 MVar15;
    MI_U16 MVar16;
    MS_U16 *pMVar17;
    MI_U8 MVar18;
    MS_U8 local_68;
    MS_U8 local_64;
    MS_U8 local_60;
    MS_U8 local_5c;
    MS_U8 local_58;
    MS_U16 u16SortLumTblL[6];
    MS_U16 u16SortLumTblD[6];
    MS_U16 u16SortLumTblS[6];
    MI_U16 *pMVar6;

    if (handle->iq_op == IQ_OP_STOP)
        return -1;
    if (handle->IQAPI20.BYPASS.BypassCHK[0x13] == 1)
    {
        if (isoind != 0xff)
        {
        LAB_60048b50:
            hal_IQ_API20_SET_ALL(handle,19,0xff);
            goto LAB_60048ab2;
        }
    LAB_60048aba:
        pMVar2 = handle->iq_api20.IQ_DPC[0].data + 3;
        do
        {
            *pMVar2 = 0;
            pMVar4 = pMVar2 + 0xa1;
            pMVar2[1] = 0;
            pMVar2 = pMVar4;
        } while (handle->iq_api20.IQ_ANTICT[0].data + 3 != pMVar4);
    }
    else
    {
        if (handle->IQAPI20.DPC.bEnable == E_SS_IQ_TRUE)
        {
            if (isoind != 0xff)
                goto LAB_60048b50;
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_DPC,handle->iq.IQ_DPC,0xa10);
        LAB_60048ab2:
            if (handle->IQAPI20.BYPASS.BypassCHK[0x13] == 1)
                goto LAB_60048aba;
        }
        if (handle->IQAPI20.DPC_CLUSTER.bEnable == E_SS_IQ_TRUE)
        {
            pMVar3 = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[0].u16SortLumTblL;
            pMVar2 = handle->iq_api20.IQ_DPC[0].data + 0x85;
            iVar10 = 0;
            do
            {
                pMVar2[-0x82] = 1;
                pMVar2[-0x81] = 1;
                if (handle->IQAPI20.DPC_CLUSTER.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    local_68 = (MS_U8)((MI_ISP_IQ_DynamicDpClusterAttr_t *)(pMVar3 + -0x10))->bEdgeMode;
                    MVar16 = pMVar3[-0xe];
                    MVar18 = *(MI_U8 *)(pMVar3 + -0xd);
                    local_64 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -0xc);
                    MVar15 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -4);
                    MVar11 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -2);
                    local_60 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -10);
                    local_5c = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -8);
                    local_58 = (MS_U8)*(MI_ISP_IQ_Bool_e *)(pMVar3 + -6);
                    iVar7 = 0;
                    pMVar5 = pMVar3;
                    pMVar8 = u16SortLumTblS;
                    pMVar13 = u16SortLumTblD;
                    pMVar14 = u16SortLumTblL;
                    do
                    {
                        iVar7 = iVar7 + 1;
                        *pMVar14 = *pMVar5;
                        *pMVar13 = pMVar5[6];
                        *pMVar8 = pMVar5[0xc];
                        pMVar5 = pMVar5 + 1;
                        pMVar8 = pMVar8 + 1;
                        pMVar13 = pMVar13 + 1;
                        pMVar14 = pMVar14 + 1;
                    } while (iVar7 != 6);
                }
                else
                {
                    local_68 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bEdgeMode;
                    MVar16 = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16NeiDeltaTh;
                    MVar18 = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u8NeiSmooth;
                    local_64 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortEn;
                    MVar15 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[3];
                    MVar11 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSort1x3ModeEn;
                    local_60 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[0];
                    local_5c = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[1];
                    local_58 = (MS_U8)handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.bSortRGGBEn[2];
                    pMVar5 = handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblL;
                    pMVar8 = u16SortLumTblS;
                    pMVar13 = u16SortLumTblD;
                    pMVar14 = u16SortLumTblL;
                    do
                    {
                        pMVar6 = pMVar5 + 1;
                        *pMVar14 = *pMVar5;
                        *pMVar13 = pMVar5[6];
                        *pMVar8 = pMVar5[0xc];
                        pMVar5 = pMVar6;
                        pMVar8 = pMVar8 + 1;
                        pMVar13 = pMVar13 + 1;
                        pMVar14 = pMVar14 + 1;
                    } while (pMVar6 != handle->IQAPI20.DPC_CLUSTER.stManual.stParaAPI.u16SortLumTblD);
                }
                pMVar2[-0x77] = MVar18;
                *(MI_U16 *)(pMVar2 + -0x76) = MVar16;
                pMVar2[-0x83] = local_68;
                pMVar2[-0x15] = local_64;
                pMVar2[-0x14] = local_60;
                pMVar2[-0x13] = local_5c;
                pMVar2[-0x10] = MVar11;
                pMVar2[-0x11] = MVar15;
                pMVar2[-0x12] = local_58;
                pMVar4 = pMVar2 + -0xc;
                pMVar9 = u16SortLumTblS;
                pMVar12 = u16SortLumTblD;
                pMVar17 = u16SortLumTblL;
                do
                {
                    pMVar1 = pMVar4 + 2;
                    *(MS_U16 *)pMVar1 = *pMVar17;
                    *(MS_U16 *)(pMVar4 + 0xe) = *pMVar12;
                    *(MS_U16 *)(pMVar4 + 0x1a) = *pMVar9;
                    pMVar4 = pMVar1;
                    pMVar9 = pMVar9 + 1;
                    pMVar12 = pMVar12 + 1;
                    pMVar17 = pMVar17 + 1;
                } while (pMVar1 != pMVar2);
                iVar10 = iVar10 + 0xa1;
                pMVar3 = pMVar3 + 0x22;
                ((IQ_DPC_CFG *)(pMVar2 + -0x85))->data[0] = 1;
                pMVar2 = pMVar2 + 0xa1;
            } while (iVar10 != 0xa10);
        }
    }
    return 0;
}

MS_S32 IQ_API20_SET_HSV(iq_handle_t *handle, MS_U8 isoind)
{
    MS_U8 *pMVar1;
    MS_S32 MVar2;
    MI_ISP_IQ_HsvParam_t *pMVar3;
    u16 uVar4;
    short sVar5;
    MS_U8 *p0;
    MI_U16 *pMVar7;
    short sVar8;
    u16 uVar9;
    MI_ISP_IQ_HsvManualAttr_t *pMVar12;
    u8 bVar14;
    u16 uVar15;
    int iVar20;
    MI_U16 *pMVar21;
    MS_U8 *pMVar22;
    MI_U16 *pMVar23;
    MS_U8 *pMVar24;
    MI_U16 *pMVar25;
    u8 bVar26;
    MS_U8 *pMVar27;
    u16 uVar28;
    MS_U8 *pMVar29;
    int local_b4;
    MS_U16 SbyS[9] = {0x0, 0xa0, 0x110, 0x160, 0x190, 0x1a8, 0x168, 0xc0, 0x0};
    MS_U16 MaxS[9] = {0x0, 0x15e, 0x1e7, 0x1ff, 0x1bf, 0x1ae, 0x17c, 0xd0, 0x0};
    MS_U16 MinS[9] = {0x0, 0x18, 0x60, 0xc0, 0x108, 0x128, 0x108, 0xb0, 0x0};
    MS_U8 SbyL_sft[8];
    MS_U8 SbyL_sft_org[8];
    MS_U8 SbyL[9];
    MS_U8 SbyH[36] = {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x82, 0x9a, 0xb4, 0xce, 0xe8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xe0, 0xc0, 0xa0, 0x80};
    MI_ISP_IQ_HsvManualAttr_t *pMVar13;

    SbyL[0] = 0;
    SbyL[1] = 0;
    SbyL[2] = 0;
    SbyL[3] = 'R';
    SbyL[4] = '{';
    SbyL[5] = 0x80;
    SbyL[6] = 'U';
    SbyL[7] = '+';
    SbyL[8] = 0;
    memcpy(SbyL_sft,"\x06\b\t\b\x05\n\n\n",8);
    memcpy(SbyL_sft_org,"\t\t\t\t\t\t\t\t",8);
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x14] == 1)
        {
            for (iVar20 = 0; iVar20 < 16; iVar20++)
                handle->iq_api20.IQ_HSV[iVar20].data[0] = 0;
        }
        else if (handle->IQAPI20.HSV.bEnable == E_SS_IQ_TRUE)
        {
            bVar14 = handle->IQAPI20.HSV.u8DebugMode;
            pMVar24 = handle->iq_api20.IQ_HSV[0].data + 0x73;
            pMVar25 = handle->IQAPI20.HSV.stAuto.stParaAPI[0].u16HueByYLut;
            pMVar29 = handle->iq_api20.IQ_HSV[0].data + 0x116;
            if (3 < bVar14)
                bVar14 = 4;
            local_b4 = 0;
            pMVar21 = handle->IQAPI20.HSV.stManual.stParaAPI.u16HueBySatLut;
            do
            {
                p0 = pMVar29 + -0xd7;
                pMVar22 = pMVar29 + -0x48;
                if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    pMVar3 = (MI_ISP_IQ_HsvParam_t *)(pMVar25 + -0x2d);
                    pMVar27 = p0;
                    do
                    {
                        uVar4 = pMVar3->s16HueByHueLut[0];
                        if ((short)uVar4 < -0x7f)
                        {
                            uVar4 = 0xff81;
                        }
                        else if (0x7e < (short)uVar4)
                            uVar4 = 0x7f;
                        uVar9 = pMVar3->u16SatByHueLut[0];
                        sVar8 = pMVar3->s16YByHueLut[0];
                        if (0xfe < uVar9)
                            uVar9 = 0xff;
                        if (sVar8 < -0x1ff)
                        {
                            sVar8 = -0x1ff;
                        }
                        else if (0x1fe < sVar8)
                            sVar8 = 0x1ff;
                        *(u16 *)(pMVar22 + 0x93) = uVar4;
                        *pMVar27 = (MS_U8)uVar9;
                        pMVar22 = pMVar22 + 2;
                        *(short *)pMVar22 = sVar8;
                        pMVar3 = (MI_ISP_IQ_HsvParam_t *)(pMVar3->s16HueByHueLut + 1);
                        pMVar27 = pMVar27 + 1;
                    } while (pMVar22 != pMVar29);
                    pMVar22 = pMVar29 + -0xb5;
                    pMVar7 = pMVar25 + -9;
                    pMVar27 = pMVar29 + -0xfc;
                    do
                    {
                        uVar4 = *pMVar7;
                        uVar9 = pMVar7[0x36];
                        if (0xfe < uVar4)
                            uVar4 = 0xff;
                        if ((short)uVar9 < -0x1ff)
                        {
                            uVar9 = 0xfe01;
                        }
                        else if (0x1fe < (short)uVar9)
                            uVar9 = 0x1ff;
                        uVar28 = pMVar7[0x75];
                        uVar15 = pMVar7[0x48];
                        if (0xfe < uVar28)
                            uVar28 = 0xff;
                        if ((short)uVar15 < -0x1ff)
                        {
                            uVar15 = 0xfe01;
                        }
                        else if (0x1fe < (short)uVar15)
                            uVar15 = 0x1ff;
                        *pMVar27 = (MS_U8)uVar4;
                        pMVar1 = pMVar22 + 2;
                        *(u16 *)pMVar1 = uVar9;
                        pMVar27[0x100] = (MS_U8)uVar28;
                        *(u16 *)(pMVar22 + 0x38) = uVar15;
                        pMVar22 = pMVar1;
                        pMVar7 = pMVar7 + 1;
                        pMVar27 = pMVar27 + 1;
                    } while (pMVar1 != pMVar24);
                    iVar20 = 0;
                    pMVar7 = pMVar25;
                    pMVar22 = pMVar29 + -0xf3;
                    do
                    {
                        uVar28 = *pMVar7;
                        iVar20 = iVar20 + 1;
                        uVar4 = pMVar7[0x36];
                        uVar9 = pMVar7[0x75];
                        if (0xfe < uVar4)
                            uVar4 = 0xff;
                        if (0xfe < uVar9)
                            uVar9 = 0xff;
                        if (0xfe < uVar28)
                            uVar28 = 0xff;
                        *pMVar22 = (MS_U8)uVar28;
                        pMVar22[0x93] = (MS_U8)uVar4;
                        pMVar22[0x100] = (MS_U8)uVar9;
                        pMVar7 = pMVar7 + 1;
                        pMVar22 = pMVar22 + 1;
                    } while (iVar20 != 9);
                    bVar26 = *(u8 *)(pMVar25 + 299);
                    uVar4 = pMVar25[300];
                    if (0x3e < bVar26)
                        bVar26 = 0x3f;
                    if (0x3fe < uVar4)
                        uVar4 = 0x3ff;
                    if ((s8)*(MI_ISP_IQ_Bool_e *)(pMVar25 + 0x129) == E_SS_IQ_TRUE)
                    {
                        CamOsMemcpy(pMVar29 + -0xb3,SbyS,0x12);
                        CamOsMemcpy(pMVar29 + -0x60,SbyL,9);
                        CamOsMemcpy(pMVar29 + -0xa1,MaxS,0x12);
                        CamOsMemcpy(pMVar29 + -0x8f,MinS,0x12);
                        CamOsMemcpy(p0,SbyH,0x24);
                        goto LAB_600426bc;
                    }
                    pMVar24[-100] = 1;
                    pMVar24[-99] = 1;
                LAB_6004275e:
                    CamOsMemcpy(pMVar29 + -0x4e,SbyL_sft_org,8);
                }
                else
                {
                    pMVar12 = &handle->IQAPI20.HSV.stManual;
                    pMVar27 = p0;
                    do
                    {
                        pMVar13 = (MI_ISP_IQ_HsvManualAttr_t *)(pMVar12->stParaAPI.s16HueByHueLut + 1);
                        sVar8 = pMVar12->stParaAPI.s16HueByHueLut[0];
                        if (sVar8 < -0x7f)
                        {
                            sVar8 = -0x7f;
                        }
                        else if (0x7e < sVar8)
                            sVar8 = 0x7f;
                        uVar4 = pMVar12->stParaAPI.u16SatByHueLut[0];
                        sVar5 = pMVar12->stParaAPI.s16YByHueLut[0];
                        if (0xfe < uVar4)
                            uVar4 = 0xff;
                        if (sVar5 < -0x1ff)
                        {
                            sVar5 = -0x1ff;
                        }
                        else if (0x1fe < sVar5)
                            sVar5 = 0x1ff;
                        *(short *)(pMVar22 + 0x93) = sVar8;
                        *pMVar27 = (MS_U8)uVar4;
                        pMVar22 = pMVar22 + 2;
                        *(short *)pMVar22 = sVar5;
                        pMVar12 = pMVar13;
                        pMVar27 = pMVar27 + 1;
                    } while (pMVar13 != (MI_ISP_IQ_HsvManualAttr_t *)pMVar21);
                    pMVar22 = pMVar29 + -0xb5;
                    pMVar7 = pMVar21;
                    pMVar27 = pMVar29 + -0xfc;
                    do
                    {
                        pMVar23 = pMVar7 + 1;
                        uVar4 = *pMVar7;
                        uVar9 = pMVar7[0x36];
                        if (0xfe < uVar4)
                            uVar4 = 0xff;
                        if ((short)uVar9 < -0x1ff)
                        {
                            uVar9 = 0xfe01;
                        }
                        else if (0x1fe < (short)uVar9)
                            uVar9 = 0x1ff;
                        uVar28 = pMVar7[0x75];
                        uVar15 = pMVar7[0x48];
                        if (0xfe < uVar28)
                            uVar28 = 0xff;
                        if ((short)uVar15 < -0x1ff)
                        {
                            uVar15 = 0xfe01;
                        }
                        else if (0x1fe < (short)uVar15)
                            uVar15 = 0x1ff;
                        *pMVar27 = (MS_U8)uVar4;
                        *(u16 *)(pMVar22 + 2) = uVar9;
                        pMVar27[0x100] = (MS_U8)uVar28;
                        *(u16 *)(pMVar22 + 0x38) = uVar15;
                        pMVar22 = pMVar22 + 2;
                        pMVar7 = pMVar23;
                        pMVar27 = pMVar27 + 1;
                    } while (pMVar23 != handle->IQAPI20.HSV.stManual.stParaAPI.u16HueByYLut);
                    pMVar22 = pMVar29 + -0xf3;
                    do
                    {
                        pMVar7 = pMVar23 + 1;
                        uVar28 = *pMVar23;
                        uVar4 = pMVar23[0x36];
                        uVar9 = pMVar23[0x75];
                        if (0xfe < uVar4)
                            uVar4 = 0xff;
                        if (0xfe < uVar9)
                            uVar9 = 0xff;
                        if (0xfe < uVar28)
                            uVar28 = 0xff;
                        *pMVar22 = (MS_U8)uVar28;
                        pMVar22[0x93] = (MS_U8)uVar4;
                        pMVar22[0x100] = (MS_U8)uVar9;
                        pMVar22 = pMVar22 + 1;
                        pMVar23 = pMVar7;
                    } while (handle->IQAPI20.HSV.stManual.stParaAPI.u16SatByHueLut != pMVar7);
                    bVar26 = handle->IQAPI20.HSV.stManual.stParaAPI.u8GrayProtectStrength;
                    uVar4 = handle->IQAPI20.HSV.stManual.stParaAPI.u16GrayProtectTh;
                    if (0x3e < bVar26)
                        bVar26 = 0x3f;
                    if (0x3fe < uVar4)
                        uVar4 = 0x3ff;
                    if ((s8)handle->IQAPI20.HSV.stManual.stParaAPI.bVibranceEn != E_SS_IQ_TRUE)
                    {
                        pMVar24[-100] = 1;
                        pMVar24[-99] = 1;
                        goto LAB_6004275e;
                    }
                    CamOsMemcpy(pMVar29 + -0xb3,SbyS,0x12);
                    CamOsMemcpy(pMVar29 + -0x60,SbyL,9);
                    CamOsMemcpy(pMVar29 + -0xa1,MaxS,0x12);
                    CamOsMemcpy(pMVar29 + -0x8f,MinS,0x12);
                    CamOsMemcpy(p0,SbyH,0x24);
                LAB_600426bc:
                    CamOsMemcpy(pMVar29 + -0x4e,SbyL_sft,8);
                    pMVar24[-100] = 0;
                    pMVar24[-99] = 0;
                }
                *(u16 *)(pMVar29 + 0x31) = uVar4;
                pMVar24[0xd7] = '?' - bVar26;
                ((IQ_HSV_CFG *)(pMVar24 + -0x73))->data[0] = 1;
                pMVar25 = pMVar25 + 0x15a;
                pMVar29 = pMVar29 + 0x1ab;
                pMVar24[-0x35] = bVar14;
                pMVar24 = pMVar24 + 0x1ab;
                local_b4 = local_b4 + 0x1ab;
            } while (local_b4 != 0x1ab0);
            if ((handle->iq_api20.IQ_HSV[isoind].data[0x3e] != 0) != (MI_BOOL)handle->bIsHSVDbg)
            {
                handle->bIsRetrigger = 1;
                handle->bIsHSVDbg = ~handle->bIsHSVDbg;
            }
        }
        MVar2 = 0;
    }
    return MVar2;
}

MS_S32 IQ_API20_SET_WDR_LOC(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    MI_U16 *pMVar2;
    MI_U8 *pMVar3;
    MS_U8 MVar4;
    int iVar5;
    MI_U8 *pMVar6;
    IQMode_e IVar7;
    int iVar8;
    MS_U8 *pMVar9;
    u32 uVar10;
    MI_U16 *pMVar11;
    MI_U8 *pMVar12;
    MI_U8 *pMVar13;
    MS_U8 *pMVar14;
    MI_U8 *pMVar15;
    MS_U8 *pMVar16;
    int iVar17;
    int local_c0;
    int local_bc;
    int local_b8;
    INTP_LUT_IQ WDRStrengthMapping;

    memset(&WDRStrengthMapping,0,0x84);
    WDRStrengthMapping.u2NumOfPoints = 3;
    WDRStrengthMapping.i4Y[1] = 0x80;
    WDRStrengthMapping.i4Y[2] = 0xff;
    WDRStrengthMapping.i4X[1] = 0x28;
    WDRStrengthMapping.i4X[2] = 0xff;
    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
            handle->D3DCount = handle->D3DCounterThr;
        if (handle->IQAPI20.BYPASS.BypassCHK[0x15] == 1)
        {
            for (iVar5 = 0; iVar5 < 16; iVar5++)
                handle->iq_api20.IQ_WDRLOC[iVar5].data[1] = 0;
        }
        else if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
        {
            iVar17 = -0x2a878;
            pMVar14 = handle->iq_api20.IQ_WDRLOC[0].data + 0x33;
            iVar5 = -0x2a789;
            pMVar15 = handle->IQAPI20.WDR.stAuto.stParaAPI[0].u8DeSatSft;
            pMVar16 = handle->iq_api20.IQ_WDRLOC[0].data + 0x288;
            local_b8 = -0x2a138;
            local_bc = -0x2a049;
            local_c0 = -0x2a84a;
            pMVar6 = handle->IQAPI20.WDR.stManual.stParaAPI.u8WDRStrByYSft;
            do
            {
                IVar7 = handle->IqInput->nMode;
                if (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    if ((IVar7 == IQ_MODE_HDR) || ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1))))
                    {
                        pMVar14[-0x17] = 0xff;
                    }
                    else
                    {
                        uVar10 = (u32)pMVar15[-0x2c];
                        MVar1 = Interp_LUT_IQ(WDRStrengthMapping,uVar10);
                        pMVar14[-0x17] = (MS_U8)MVar1;
                    }
                    iVar8 = (0x100 - (u32)pMVar15[-0x2a]) * 0x10;
                    if (0xffe < iVar8)
                        iVar8 = 0xfff;
                    *(short *)pMVar14 = (short)iVar8;
                    iVar8 = (0x100 - (u32)pMVar15[-0x2b]) * 0x10;
                    if (0xffe < iVar8)
                        iVar8 = 0xfff;
                    *(short *)(pMVar14 + 2) = (short)iVar8;
                    pMVar9 = pMVar14 + 0x235;
                    pMVar2 = (MI_U16 *)(pMVar15 + -0x5e);
                    do
                    {
                        pMVar9 = pMVar9 + 2;
                        *(MI_U16 *)pMVar9 = *pMVar2;
                        pMVar2 = pMVar2 + 1;
                    } while (pMVar9 != pMVar16);
                    iVar8 = 0;
                    pMVar3 = pMVar15 + -0x3e;
                    do
                    {
                        iVar8 = iVar8 + 1;
                        (pMVar3 + 1)[local_b8] = *pMVar3;
                        pMVar3 = pMVar3 + 1;
                    } while (iVar8 != 0xf);
                    if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
                        CamOsMemcpy(pMVar14 + 0x2cf, handle->iq.IQ_WDRLOC [((MI_ISP_IQ_WdrParam_t *)(pMVar15 + -0x60))->u8GlobalDarkToneEnhance].data + 0x302,0x42);
                    iVar8 = 0;
                    *(MI_U16 *)(pMVar14 + 0x226) = *(MI_U16 *)(pMVar15 + -0x2e);
                    pMVar14[-0x28] = pMVar15[-0x29];
                    pMVar14[-0x27] = pMVar15[-0x28];
                    pMVar3 = pMVar15 + -0x20;
                    pMVar9 = pMVar14 + 0x364;
                    if (*(MI_ISP_IQ_Bool_e *)(pMVar15 + -0x24) == E_SS_IQ_TRUE)
                    {
                        do
                        {
                            iVar8 = iVar8 + 1;
                            *pMVar9 = *pMVar3;
                            pMVar9[0x20] = pMVar3[0x10];
                            pMVar3 = pMVar3 + 1;
                            pMVar9 = pMVar9 + 2;
                        } while (iVar8 != 0x10);
                    }
                    else
                    {
                        do
                        {
                            MVar4 = *pMVar3;
                            iVar8 = iVar8 + 1;
                            *pMVar9 = MVar4;
                            pMVar9[0x20] = MVar4;
                            pMVar3 = pMVar3 + 1;
                            pMVar9 = pMVar9 + 2;
                        } while (iVar8 != 0x10);
                    }
                    iVar8 = 0;
                    pMVar3 = pMVar15;
                    do
                    {
                        iVar8 = iVar8 + 1;
                        (pMVar3 + 1)[local_bc] = *pMVar3;
                        pMVar3 = pMVar3 + 1;
                    } while (iVar8 != 0xf);
                    *(MI_U16 *)(pMVar14 + 0x353) = *(MI_U16 *)(pMVar15 + 0x10);
                    MVar4 = pMVar15[0x12];
                }
                else
                {
                    if ((IVar7 == IQ_MODE_HDR) || ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1))))
                    {
                        pMVar14[-0x17] = 0xff;
                    }
                    else
                    {
                        uVar10 = (u32)handle->IQAPI20.WDR.stManual.stParaAPI.u8Strength;
                        MVar1 = Interp_LUT_IQ(WDRStrengthMapping,uVar10);
                        pMVar14[-0x17] = (MS_U8)MVar1;
                    }
                    iVar8 = (0x100 - (u32)handle->IQAPI20.WDR.stManual.stParaAPI.u8BrightLimit) * 0x10;
                    if (0xffe < iVar8)
                        iVar8 = 0xfff;
                    *(short *)pMVar14 = (short)iVar8;
                    iVar8 = (0x100 - (u32)handle->IQAPI20.WDR.stManual.stParaAPI.u8DarkLimit) * 0x10;
                    if (0xffe < iVar8)
                        iVar8 = 0xfff;
                    *(short *)(pMVar14 + 2) = (short)iVar8;
                    pMVar2 = handle->IQAPI20.WDR.stManual.stParaAPI.u16WDRStrByY;
                    do
                    {
                        pMVar11 = pMVar2 + 1;
                        *(MI_U16 *)((int)pMVar11 + local_c0) = *pMVar2;
                        pMVar2 = pMVar11;
                    } while (pMVar11 != (MI_U16 *)pMVar6);
                    pMVar3 = pMVar6;
                    do
                    {
                        pMVar12 = pMVar3 + 1;
                        pMVar12[iVar17] = *pMVar3;
                        pMVar3 = pMVar12;
                    } while (pMVar12 != ((u8 *)&handle->IQAPI20.WDR.stManual.stParaAPI + 0x31));
                    if (handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_TRUE)
                        CamOsMemcpy(pMVar14 + 0x2cf, handle->iq.IQ_WDRLOC [handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance].data + 0x302,0x42);
                    pMVar12 = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatCrLut;
                    *(MI_U16 *)(pMVar14 + 0x226) = handle->IQAPI20.WDR.stManual.stParaAPI.u16WDRStrByYOft;
                    pMVar14[-0x28] = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatSrcSel;
                    pMVar14[-0x27] = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatYMode;
                    pMVar3 = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatCbLut;
                    pMVar9 = pMVar14 + 0x364;
                    if (handle->IQAPI20.WDR.stManual.stParaAPI.bDeSatCrEn == E_SS_IQ_TRUE)
                    {
                        do
                        {
                            pMVar13 = pMVar3 + 1;
                            *pMVar9 = *pMVar3;
                            pMVar9[0x20] = pMVar3[0x10];
                            pMVar9 = pMVar9 + 2;
                            pMVar3 = pMVar13;
                        } while (pMVar13 != pMVar12);
                    }
                    else
                    {
                        do
                        {
                            pMVar13 = pMVar3 + 1;
                            MVar4 = *pMVar3;
                            *pMVar9 = MVar4;
                            pMVar9[0x20] = MVar4;
                            pMVar9 = pMVar9 + 2;
                            pMVar3 = pMVar13;
                        } while (pMVar13 != pMVar12);
                    }
                    pMVar3 = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatSft;
                    do
                    {
                        pMVar12 = pMVar3 + 1;
                        pMVar12[iVar5] = *pMVar3;
                        pMVar3 = pMVar12;
                    } while (pMVar12 != ((u8 *)&handle->IQAPI20.WDR.stManual.stParaAPI + 0x6f));
                    *(MI_U16 *)(pMVar14 + 0x353) = handle->IQAPI20.WDR.stManual.stParaAPI.u16DeSatOft;
                    MVar4 = handle->IQAPI20.WDR.stManual.stParaAPI.u8DeSatBlendV;
                }
                pMVar14[-0x19] = MVar4;
                pMVar14[-0x32] = 1;
                iVar5 = iVar5 + 0x407;
                iVar17 = iVar17 + 0x407;
                pMVar14 = pMVar14 + 0x407;
                pMVar15 = pMVar15 + 0x74;
                local_c0 = local_c0 + 0x407;
                pMVar16 = pMVar16 + 0x407;
                local_bc = local_bc + 0x393;
                local_b8 = local_b8 + 0x393;
            } while (iVar5 != -0x26719);
        }
        else
        {
            CamOsMemcpy(handle->iq_api20.IQ_WDRLOC,handle->iq.IQ_WDRLOC,0x4070);
            if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
                hal_IQ_API20_SET_ALL(handle,'9',isoind);
            if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
                hal_IQ_API20_SET_ALL(handle,'6',isoind);
            if (((handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE) || (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)) || (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE))
                hal_IQ_API20_SET_ALL(handle,'/',isoind);
            if ((handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE) && (handle->IQAPI20.PFC.u8DbgEn != 0))
            {
                for (iVar5 = 0; iVar5 < 16; iVar5++)
                    handle->iq_api20.IQ_WDRLOC[iVar5].data[2] = 1;
            }
        }
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_WDR_NR(iq_handle_t *handle, MS_U8 isoind)
{
    MS_S32 MVar1;
    MI_U16 *p1;
    int iVar2;
    MS_U8 *p0;
    MI_U8 *p1_00;

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar1 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x15] != 1)
        {
            if (handle->IQAPI20.WDR_NR.bEnable == E_SS_IQ_TRUE)
            {
                p0 = handle->iq_api20.IQ_WDRLOC[0].data + 0x4f;
                p1_00 = handle->IQAPI20.WDR_NR.stAuto.stParaAPI[0].u8NrStrMot;
                do
                {
                    p0[-0x42] = 1;
                    if (handle->IQAPI20.WDR_NR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                    {
                        p0[-0x3c] = ((MI_ISP_IQ_WdrNrParam_t *)(p1_00 + -1))->u8Strength;
                        p0[-0x2b] = (MS_U8)*(MI_ISP_IQ_Bool_e *)(p1_00 + 0x7b);
                        CamOsMemcpy(p0,p1_00,0x10);
                        p0[0x2b] = p1_00[0x10];
                        CamOsMemcpy(p0 + 0x2c,p1_00 + 0x11,10);
                        CamOsMemcpy(p0 + 0x36,p1_00 + 0x1b,0x14);
                        CamOsMemcpy(p0 + 0x10,p1_00 + 0x2f,0x10);
                        CamOsMemcpy(p0 + -0x10,p1_00 + 0x3f,0x10);
                        CamOsMemcpy(p0 + 0x38a,p1_00 + 0x4f,8);
                        CamOsMemcpy(p0 + 0x392,p1_00 + 0x57,0x12);
                        p1 = (MI_U16 *)(p1_00 + 0x69);
                    }
                    else
                    {
                        p0[-0x3c] = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8Strength;
                        p0[-0x2b] = (MS_U8)handle->IQAPI20.WDR_NR.stManual.stParaAPI.bVNDByPass;
                        CamOsMemcpy(p0,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrStrMot,0x10);
                        p0[0x2b] = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NrSlp;
                        CamOsMemcpy(p0 + 0x2c,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NoiseLevelLut_X,10);
                        CamOsMemcpy(p0 + 0x36,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16NoiseLevelLut_Y, 0x14);
                        CamOsMemcpy(p0 + 0x10,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8NoiseLevelMot,0x10);
                        CamOsMemcpy(p0 + -0x10,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8VNDNosMot,0x10);
                        CamOsMemcpy(p0 + 0x38a,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u8VNDSft,8);
                        CamOsMemcpy(p0 + 0x392,handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDThd,0x12);
                        p1 = handle->IQAPI20.WDR_NR.stManual.stParaAPI.u16VNDGain;
                    }
                    p1_00 = p1_00 + 0x80;
                    CamOsMemcpy(p0 + 0x3a4,p1,0x12);
                    p0[-0x4e] = 1;
                    p0 = p0 + 0x407;
                } while (handle->iq_api20.IQ_SpikeNR[1].data + 0x10 != p0);
            }
            else
            {
                CamOsMemcpy(handle->iq_api20.IQ_WDRLOC,handle->iq.IQ_WDRLOC,0x4070);
                if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
                    hal_IQ_API20_SET_ALL(handle,21,isoind);
                if (handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_TRUE)
                    hal_IQ_API20_SET_ALL(handle,'9',isoind);
                if (((handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE) || (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)) || (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE))
                    hal_IQ_API20_SET_ALL(handle,'/',isoind);
                if ((handle->IQAPI20.PFC.bEnable != E_SS_IQ_FALSE) && (handle->IQAPI20.PFC.u8DbgEn != 0))
                {
                    for (iVar2 = 0; iVar2 < 16; iVar2++)
                        handle->iq_api20.IQ_WDRLOC[iVar2].data[2] = 1;
                }
            }
        }
        MVar1 = 0;
    }
    return MVar1;
}

MS_S32 IQ_API20_SET_WDRCurveFull(iq_handle_t *handle, MS_U8 isoind)
{
    u8 bVar1;
    MI_ISP_IQ_WdrCurveFullAutoAttr_t *pMVar2;
    MS_S32 MVar3;
    MS_U8 *pMVar4;
    u16 *puVar5;
    MI_U16 *pMVar6;
    MS_U8 *pMVar7;
    u32 uVar8;
    MS_U8 *pMVar9;
    int iVar10;
    MI_ISP_IQ_WdrAutoAttr_t *pMVar11;
    MI_ISP_IQ_WdrCurveFullAutoAttr_t *p1;
    MI_U16 *pMVar12;
    MS_U16 u16Curve1[33];
    MS_U16 u16Curve2[33];
    MS_U16 u16GlobalToneLut[64];
    MS_U8 u8GlobalToneSft[63];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar3 = -1;
    }
    else
    {
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[7] != -1)
            handle->D3DCount = handle->D3DCounterThr;
        if (handle->IQAPI20.BYPASS.BypassCHK[0x15] != 1)
        {
            pMVar9 = handle->iq_api20.IQ_WDRLOC[0].data + 0x19b;
            pMVar7 = handle->iq_api20.IQ_SpikeNR[6].data + 0x21;
            if (handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_TRUE)
            {
                p1 = &handle->IQAPI20.WDRCurveFull.stAuto;
                do
                {
                    if (handle->IQAPI20.WDRCurveFull.enOpType[0] == E_SS_IQ_OP_TYP_AUTO)
                    {
                        CamOsMemcpy(u8GlobalToneSft,p1,0x1f);
                        pMVar2 = p1;
                    }
                    else
                    {
                        CamOsMemcpy(u8GlobalToneSft,&handle->IQAPI20.WDRCurveFull.stManual,0x1f);
                        pMVar2 = (MI_ISP_IQ_WdrCurveFullAutoAttr_t *)&handle->IQAPI20.WDRCurveFull.stManual;
                    }
                    p1 = (MI_ISP_IQ_WdrCurveFullAutoAttr_t *)(p1->stParaAPI + 1);
                    CamOsMemcpy(u16GlobalToneLut,(MI_U16 *)((int)pMVar2->stParaAPI + 0x20),0x40);
                    CamOsMemcpy(pMVar9,u8GlobalToneSft,0x1f);
                    CamOsMemcpy(pMVar9 + 0x5f,u8GlobalToneSft,0x1f);
                    CamOsMemcpy(pMVar9 + 0x1f,u16GlobalToneLut,0x40);
                    pMVar4 = pMVar9 + 0x7e;
                    pMVar9 = pMVar9 + 0x407;
                    CamOsMemcpy(pMVar4,u16GlobalToneLut,0x40);
                } while (pMVar9 != pMVar7);
            }
            else
            {
                do
                {
                    CamOsMemcpy(pMVar9,handle->iq.IQ_WDRLOC[0].data + 0x19b,0x1f);
                    CamOsMemcpy(pMVar9 + 0x5f,handle->iq.IQ_WDRLOC[0].data + 0x1fa,0x1f);
                    CamOsMemcpy(pMVar9 + 0x1f,handle->iq.IQ_WDRLOC[0].data + 0x1ba,0x40);
                    pMVar4 = pMVar9 + 0x7e;
                    pMVar9 = pMVar9 + 0x407;
                    CamOsMemcpy(pMVar4,handle->iq.IQ_WDRLOC[0].data + 0x219,0x40);
                } while (pMVar9 != pMVar7);
            }
            pMVar9 = handle->iq_api20.IQ_WDRLOC[0].data + 0x344;
            pMVar7 = handle->iq_api20.IQ_SpikeNR[0xd].data + 0x11;
            if (handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_TRUE)
            {
                pMVar12 = handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[0].u16Curve1;
                do
                {
                    pMVar6 = handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve1;
                    if (handle->IQAPI20.WDRCurveFull.enOpType[1] == E_SS_IQ_OP_TYP_AUTO)
                        pMVar6 = pMVar12;
                    pMVar12 = pMVar12 + 0x72;
                    CamOsMemcpy(u16Curve1,pMVar6,0x42);
                    pMVar4 = pMVar9 + 0x407;
                    CamOsMemcpy(pMVar9,u16Curve1,0x42);
                    pMVar9 = pMVar4;
                } while (pMVar7 != pMVar4);
            }
            else
            {
                do
                {
                    pMVar4 = pMVar9 + 0x407;
                    CamOsMemcpy(pMVar9,handle->iq.IQ_WDRLOC[0].data + 0x344,0x42);
                    pMVar9 = pMVar4;
                } while (pMVar7 != pMVar4);
            }
            if (handle->IQAPI20.WDRCurveFull.bEnable[2] == E_SS_IQ_TRUE)
            {
                pMVar12 = handle->IQAPI20.WDRCurveFull.stAuto.stParaAPI[0].u16Curve2;
                pMVar9 = handle->iq_api20.IQ_WDRLOC[0].data + 0x340;
                iVar10 = 0;
                do
                {
                    pMVar6 = handle->IQAPI20.WDRCurveFull.stManual.stParaAPI.u16Curve2;
                    if (handle->IQAPI20.WDRCurveFull.enOpType[2] == E_SS_IQ_OP_TYP_AUTO)
                        pMVar6 = pMVar12;
                    CamOsMemcpy(u16Curve2,pMVar6,0x42);
                    pMVar7 = pMVar9 + -0x40;
                    puVar5 = u16Curve2;
                    do
                    {
                        uVar8 = (u32)*puVar5 << 4;
                        if (0xfffe < uVar8)
                            uVar8 = 0xffff;
                        pMVar7 = pMVar7 + 2;
                        *(short *)pMVar7 = (short)uVar8;
                        puVar5 = puVar5 + 1;
                    } while (pMVar9 != pMVar7);
                    iVar10 = iVar10 + 0x407;
                    pMVar9[2] = 0xff;
                    pMVar9[3] = 0xff;
                    pMVar12 = pMVar12 + 0x72;
                    pMVar9 = pMVar9 + 0x407;
                } while (iVar10 != 0x4070);
            }
            else
            {
                pMVar9 = handle->iq_api20.IQ_WDRLOC[0].data + 0x302;
                pMVar7 = handle->iq_api20.IQ_SpikeNR[0xc].data + 0xe;
                if (handle->IQAPI20.WDR.bEnable == E_SS_IQ_TRUE)
                {
                    pMVar11 = &handle->IQAPI20.WDR.stAuto;
                    do
                    {
                        if (handle->IQAPI20.WDR.enOpType == E_SS_IQ_OP_TYP_AUTO)
                        {
                            bVar1 = pMVar11->stParaAPI[0].u8GlobalDarkToneEnhance;
                        }
                        else
                            bVar1 = handle->IQAPI20.WDR.stManual.stParaAPI.u8GlobalDarkToneEnhance;
                        pMVar4 = pMVar9 + 0x407;
                        pMVar11 = (MI_ISP_IQ_WdrAutoAttr_t *)(pMVar11->stParaAPI + 1);
                        CamOsMemcpy(pMVar9,handle->iq.IQ_WDRLOC[bVar1].data + 0x302,0x42);
                        pMVar9 = pMVar4;
                    } while (pMVar7 != pMVar4);
                }
                else
                {
                    do
                    {
                        pMVar4 = pMVar9 + 0x407;
                        CamOsMemcpy(pMVar9,handle->iq.IQ_WDRLOC[0].data + 0x302,0x42);
                        pMVar9 = pMVar4;
                    } while (pMVar7 != pMVar4);
                }
            }
        }
        MVar3 = 0;
    }
    return MVar3;
}

MS_S32 IQ_API20_SET_PFC(iq_handle_t *handle, MS_U8 isoind)
{
    MI_U8 MVar1;
    MS_U8 MVar2;
    MS_U8 MVar3;
    MS_U8 MVar4;
    MS_U8 MVar5;
    MS_S32 MVar6;
    MI_U8 *p1;
    MS_U8 MVar7;
    int iVar8;
    MS_U8 *p0;
    MS_U8 *pMVar9;
    MI_U16 *p1_00;
    MS_U8 *pMVar10;
    MS_U8 MVar11;
    MS_U16 u16PFCByContrast[10];
    MS_U16 u16BLCCByContrast[10];
    MS_U16 u16PFCByY[14];
    MS_U16 u16BLCCByY[14];
    MS_U8 u8ByContrastSft[9];
    MS_U8 u8ByYSft[13];
    MS_U8 u8PFCByHue[32];
    MS_U8 u8BLCCByHue[32];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar6 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x1c] == 1)
        {
            for (iVar8 = 0; iVar8 < 16; iVar8++)
                handle->iq_api20.IQ_PFC[iVar8].data[0] = 0;
        }
        else if (handle->IQAPI20.PFC.bEnable == E_SS_IQ_TRUE)
        {
            MVar1 = handle->IQAPI20.PFC.u8DbgEn;
            pMVar10 = handle->iq_api20.IQ_WDRLOC[0].data + 2;
            p1_00 = handle->IQAPI20.PFC.stAuto.stParaAPI[0].u16PFCByY;
            p0 = handle->iq_api20.IQ_PFC[0].data + 0x22;
            do
            {
                if (handle->IQAPI20.PFC.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    MVar2 = *(MI_U8 *)((int)p1_00 + -5);
                    MVar11 = ((MI_ISP_IQ_PfcParam_t *)(p1_00 + -3))->u8MaskSel;
                    MVar3 = *(MS_U8 *)(p1_00 + -2);
                    MVar4 = *(MI_U8 *)((int)p1_00 + -3);
                    MVar5 = *(MS_U8 *)(p1_00 + -1);
                    CamOsMemcpy(u16PFCByY,p1_00,0x1c);
                    CamOsMemcpy(u8PFCByHue,p1_00 + 0xe,0x20);
                    CamOsMemcpy(u16PFCByContrast,p1_00 + 0x1e,0x14);
                    CamOsMemcpy(u16BLCCByY,p1_00 + 0x28,0x1c);
                    CamOsMemcpy(u8BLCCByHue,p1_00 + 0x36,0x20);
                    CamOsMemcpy(u16BLCCByContrast,p1_00 + 0x46,0x14);
                    CamOsMemcpy(u8ByYSft,p1_00 + 0x50,0xd);
                    p1 = (MI_U8 *)((int)p1_00 + 0xad);
                }
                else
                {
                    MVar2 = handle->IQAPI20.PFC.stManual.stParaAPI.u8UStrength;
                    MVar11 = handle->IQAPI20.PFC.stManual.stParaAPI.u8MaskSel;
                    MVar3 = handle->IQAPI20.PFC.stManual.stParaAPI.u8VStrength;
                    MVar4 = handle->IQAPI20.PFC.stManual.stParaAPI.u8UStrengthLimit;
                    MVar5 = handle->IQAPI20.PFC.stManual.stParaAPI.u8VStrengthLimit;
                    CamOsMemcpy(u16PFCByY,handle->IQAPI20.PFC.stManual.stParaAPI.u16PFCByY,0x1c);
                    CamOsMemcpy(u8PFCByHue,handle->IQAPI20.PFC.stManual.stParaAPI.u8PFCByHue,0x20);
                    CamOsMemcpy(u16PFCByContrast,handle->IQAPI20.PFC.stManual.stParaAPI.u16PFCByContrast, 0x14);
                    CamOsMemcpy(u16BLCCByY,handle->IQAPI20.PFC.stManual.stParaAPI.u16BLCCByY,0x1c);
                    CamOsMemcpy(u8BLCCByHue,handle->IQAPI20.PFC.stManual.stParaAPI.u8BLCCByHue,0x20);
                    CamOsMemcpy(u16BLCCByContrast,handle->IQAPI20.PFC.stManual.stParaAPI.u16BLCCByContrast, 0x14);
                    CamOsMemcpy(u8ByYSft,handle->IQAPI20.PFC.stManual.stParaAPI.u8ByYSft,0xd);
                    p1 = handle->IQAPI20.PFC.stManual.stParaAPI.u8ByContrastSft;
                }
                CamOsMemcpy(u8ByContrastSft,p1,9);
                if (MVar1 == 0)
                {
                    if ((handle->IQAPI20.WDR_LTM.bEnable == E_SS_IQ_FALSE) || (handle->IQAPI20.WDR_LTM.bDbgEn == E_SS_IQ_FALSE))
                    {
                        MVar7 = 0;
                        *pMVar10 = 0;
                        goto LAB_60049a8c;
                    }
                    *pMVar10 = 2;
                    p0[-0x21] = 0;
                }
                else
                {
                    *pMVar10 = 1;
                    MVar7 = MVar1 + 0xff;
                LAB_60049a8c:
                    p0[-0x21] = MVar7;
                }
                p0[-0x18] = MVar11;
                pMVar10 = pMVar10 + 0x407;
                p0[-0x17] = MVar2;
                p1_00 = p1_00 + 0x5e;
                p0[-0x15] = MVar3;
                p0[-0x16] = MVar4;
                p0[-0x14] = MVar5;
                CamOsMemcpy(p0,u16PFCByY,0x1c);
                CamOsMemcpy(p0 + 0x6a,u8PFCByHue,0x20);
                CamOsMemcpy(p0 + 0x42,u16PFCByContrast,0x14);
                CamOsMemcpy(p0 + 0x1c,u16BLCCByY,0x1c);
                CamOsMemcpy(p0 + 0x8a,u8BLCCByHue,0x20);
                CamOsMemcpy(p0 + 0x56,u16BLCCByContrast,0x14);
                CamOsMemcpy(p0 + -0xd,u8ByYSft,0xd);
                CamOsMemcpy(p0 + 0x39,u8ByContrastSft,9);
                pMVar9 = p0 + 0xce;
                ((IQ_PFC_CFG *)(p0 + -0x22))->data[0] = 1;
                p0 = pMVar9;
            } while (pMVar9 != handle->iq_api20.IQ_GNR[0].data + 0x22);
        }
        else
            hal_IQ_API20_SET_ALL(handle,'9',isoind);
        MVar6 = 0;
    }
    return MVar6;
}

MS_S32 IQ_API20_SET_DEFOG(iq_handle_t *handle, MS_U8 isoind)
{
    MI_ISP_IQ_DefogAutoAttr_t *pMVar1;
    MS_S32 MVar2;
    int iVar3;
    MS_U8 *p0;
    MS_U8 *pMVar4;
    MI_ISP_IQ_DefogAutoAttr_t *p1;
    MS_U16 u16ATMColor[3];
    MS_U16 u16StrengthByY[7];
    MS_U8 u8StrengthByYSft[6];

    if (handle->iq_op == IQ_OP_STOP)
    {
        MVar2 = -1;
    }
    else
    {
        if (handle->IQAPI20.BYPASS.BypassCHK[0x11] == 1)
        {
            for (iVar3 = 0; iVar3 < 16; iVar3++)
                handle->iq_api20.IQ_DEFOG[iVar3].data[0] = 0;
        }
        else if (handle->IQAPI20.DEFOG.bEnable == E_SS_IQ_TRUE)
        {
            p1 = &handle->IQAPI20.DEFOG.stAuto;
            p0 = handle->iq_api20.IQ_DEFOG[0].data + 0x11;
            do
            {
                if (handle->IQAPI20.DEFOG.enOpType == E_SS_IQ_OP_TYP_AUTO)
                {
                    CamOsMemcpy(u16StrengthByY,p1,0xe);
                    CamOsMemcpy(u8StrengthByYSft,p1->stParaAPI[0].u8StrengthByYSft,6);
                    pMVar1 = p1;
                }
                else
                {
                    CamOsMemcpy(u16StrengthByY,&handle->IQAPI20.DEFOG.stManual,0xe);
                    CamOsMemcpy(u8StrengthByYSft,handle->IQAPI20.DEFOG.stManual.stParaAPI.u8StrengthByYSft,6 );
                    pMVar1 = (MI_ISP_IQ_DefogAutoAttr_t *)&handle->IQAPI20.DEFOG.stManual;
                }
                p1 = (MI_ISP_IQ_DefogAutoAttr_t *)(p1->stParaAPI + 1);
                CamOsMemcpy(u16ATMColor,(MI_U16 *)((int)pMVar1->stParaAPI + 0x14),6);
                CamOsMemcpy(p0,u16StrengthByY,0xe);
                CamOsMemcpy(p0 + -6,u8StrengthByYSft,6);
                pMVar4 = p0 + 0x21;
                *(MS_U16 *)(p0 + -0x10) = u16ATMColor[0];
                *(MS_U16 *)(p0 + -0xe) = u16ATMColor[1];
                *(MS_U16 *)(p0 + -0xc) = u16ATMColor[2];
                ((IQ_DEFOG_CFG *)(p0 + -0x11))->data[0] = 1;
                p0 = pMVar4;
            } while (pMVar4 != handle->iq_api20.IQ_GAMA_16to12[0].data + 0x11);
        }
        MVar2 = 0;
    }
    return MVar2;
}

MS_U16 hal_IQ_API20_EnGet(iq_handle_t *handle, MS_U8 omxind, MS_U16 *LevArr)
{
    MI_ISP_IQ_PfcManualAttr_t *pMVar1;
    u8 bVar2;
    MI_ISP_IQ_RgbMatrixType_t *pMVar3;
    MI_U16 *pMVar4;

    switch (omxind)
    {
        case 2:
            pMVar3 = &handle->IQAPI20.CCM;
            break;
        case 3:
            return (MS_U16)(u8)(s8)handle->IQAPI20.SAT.bEnable;
        case 4:
            return (MS_U16)(u8)(s8)handle->IQAPI20.OBC.bEnable;
        case 5:
            pMVar3 = (MI_ISP_IQ_RgbMatrixType_t *)&handle->IQAPI20.OBC_P1;
            break;
        case 6:
            return (MS_U16)(u8)(s8)handle->IQAPI20.FCOLOR.bEnable;
        case '\a':
            return (MS_U16)(u8)(s8)handle->IQAPI20.CR.bEnable;
        case '\b':
            return (MS_U16)(u8)(s8)handle->IQAPI20.NRDeSpike.bEnable;
        case '\t':
            return (MS_U16)(u8)(s8)handle->IQAPI20.SHP.bEnable;
        case '\n':
            return (MS_U16)(u8)(s8)handle->IQAPI20.NR3D.bEnable;
        case '\v':
            return (MS_U16)(u8)(s8)handle->IQAPI20.BRI.bEnable;
        case '\f':
            return (MS_U16)(u8)(s8)handle->IQAPI20.LIG.bEnable;
        case '\r':
            return (MS_U16)(u8)(s8)handle->IQAPI20.CST.bEnable;
        case 14:
            if (((handle->IQAPI20.BRI.bEnable == E_SS_IQ_FALSE) && (handle->IQAPI20.LIG.bEnable == E_SS_IQ_FALSE)) && (handle->IQAPI20.CST.bEnable == E_SS_IQ_FALSE))
                return (u16)handle->IQAPI20.GMA.bEnable & 0xff;
            return 1;
        case 15:
            return (MS_U16)(u8)(s8)handle->IQAPI20.CTG.bEnable;
        default:
            return 0;
        case 17:
            return (MS_U16)(u8)(s8)handle->IQAPI20.DEFOG.bEnable;
        case 19:
            return (MS_U16)(u8)(s8)handle->IQAPI20.DPC.bEnable;
        case 20:
            pMVar4 = handle->IQAPI20.DPC_CLUSTER.stAuto.stParaAPI[0xd].u16SortLumTblS;
            goto LAB_60045018;
        case 21:
            pMVar4 = handle->IQAPI20.HSV.stManual.stParaAPI.u16SatByHueLut_ByIso + 0xd;
        LAB_60045018:
            return (MS_U16)*(u8 *)(pMVar4 + 0x6c);
        case 22:
            return (MS_U16)(u8)(s8)handle->IQAPI20.RGBIR.bEnable;
        case 23:
            return (MS_U16)(u8)(s8)handle->IQAPI20.YUVGMA.bEnable;
        case 25:
            return (MS_U16)(u8)(s8)handle->IQAPI20.COLORTRANS.bEnable;
        case 26:
            return (MS_U16)(u8)(s8)handle->IQAPI20.HDR.bEnable;
        case 27:
            return (MS_U16)(u8)(s8)handle->IQAPI20.EFFECT.bEnable;
        case 28:
            return (MS_U16)(u8)(s8)handle->IQAPI20.PFC.bEnable;
        case 29:
            return (MS_U16)(u8)(s8)handle->IQAPI20.SIIR.bEnable;
        case 30:
            return (MS_U16)(u8)(s8)handle->IQAPI20.DM.bEnable;
        case ' ':
            return (MS_U16)(u8)(s8)handle->IQAPI20.WDRCurveAdv.bEnable;
        case '!':
            return (MS_U16)(u8)(s8)handle->IQAPI20.MXNR.bEnable;
        case '\"':
            return (MS_U16)(u8)(s8)handle->IQAPI20.R2Y.bEnable;
        case '#':
            pMVar1 = (MI_ISP_IQ_PfcManualAttr_t *)&handle->IQAPI20.HDR.stManual;
            goto LAB_600450de;
        case '$':
            return (MS_U16)(u8)(s8)handle->IQAPI20.LSC_CTRL.bEnable;
        case '%':
            return (MS_U16)(u8)(s8)handle->IQAPI20.ALSC.bEnable;
        case '&':
            return (MS_U16)(u8)(s8)handle->IQAPI20.ALSC_CTRL.bEnable;
        case '\'':
            return (MS_U16)(u8)(s8)handle->IQAPI20.DPC_CLUSTER.bEnable;
        case '(':
            pMVar1 = &handle->IQAPI20.PFC.stManual;
        LAB_600450de:
            return (MS_U16)*(u8 *)(pMVar1->stParaAPI.u16BLCCByY + 3 + 0x30);
        case ')':
            return (MS_U16)(u8)(s8)handle->IQAPI20.HDR_EX.bEnable;
        case '*':
            return (MS_U16)(u8)(s8)handle->IQAPI20.SHP_EX.bEnable;
        case ',':
            return (MS_U16)(u8)(s8)handle->IQAPI20.GNR.bEnable;
        case '-':
            return (MS_U16)(u8)(s8)handle->IQAPI20.DUMMY.bEnable;
        case '.':
            return (MS_U16)(u8)(s8)handle->IQAPI20.DUMMY_EX.bEnable;
        case '/':
            if (((s8)handle->IQAPI20.WDRCurveFull.bEnable[0] == E_SS_IQ_FALSE) && ((s8)handle->IQAPI20.WDRCurveFull.bEnable[1] == E_SS_IQ_FALSE))
            {
                bVar2 = 0;
                if ((s8)handle->IQAPI20.WDRCurveFull.bEnable[2] != E_SS_IQ_FALSE)
                    bVar2 = 1;
            }
            else
                bVar2 = 1;
            return (MS_U16)bVar2;
        case '0':
            return (MS_U16)(u8)(s8)handle->IQAPI20.ADAPT_GMA.bEnable;
        case '1':
            return (MS_U16)(u8)(s8)handle->IQAPI20.XNR.bEnable;
        case '2':
            return (MS_U16)(u8)(s8)handle->IQAPI20.TEMP.bEnable;
        case '6':
            return (MS_U16)(u8)(s8)handle->IQAPI20.WDR_NR.bEnable;
        case '8':
            return (MS_U16)(u8)(s8)handle->IQAPI20.DARK_SHADING.bEnable;
        case '9':
            return (MS_U16)(u8)(s8)handle->IQAPI20.WDR_LTM.bEnable;
        case ';':
            return (MS_U16)(u8)(s8)handle->IQAPI20.COLORTRANS_EX.bEnable;
        case '<':
            return (MS_U16)(u8)(s8)handle->IQAPI20.ROI.bEnable;
        case '@':
            return (MS_U16)(u8)(s8)handle->IQAPI20.DOBC.bEnable;
        case 'A':
            return (MS_U16)(u8)(s8)handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable;
        case 'B':
            return (MS_U16)(u8)(s8)handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable;
        case 'C':
            return (MS_U16)(u8)(s8)handle->IQAPI20.STITCH.bEnable;
        case 'H':
            return (MS_U16)(u8)(s8)handle->IQAPI20.HUE.bEnable;
    }
    return (MS_U16)(u8)(s8)pMVar3->bEnable;
}

