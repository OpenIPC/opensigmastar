#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../../include/common/mhal_cmdq.h"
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
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/iq_shadow.h"
#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_api.h"

int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);

int IQ_Get_cfgcnt(int tag);
void IQ_Get_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, unsigned char *src, void *dst, int offset);
void IQ_Set_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, void *src, unsigned char *dst, int offset);
inline int IQ_CFG_Print(iq_handle_t *handle, unsigned char blkid, unsigned char isoind, unsigned char paralev, unsigned char mode);
inline int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id);
unsigned int IQ_DOINTER_TEMP(iq_handle_t *handle, unsigned int AutoValL, unsigned int AutoValR, unsigned int ManualVal);
unsigned int IQ_CCM_inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR);
unsigned char IQ_CCM_multiplier(short unsigned int *CcmL, short unsigned int *CcmR, short unsigned int *CcmOut);
int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, short unsigned int *sat, unsigned char doCT);
int IQ_PARSE_CCM(iq_handle_t *handle, unsigned char mode);
int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, unsigned char isoind, unsigned char cctind, unsigned char mode);
int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, unsigned char *doInter, IQ_CCM_CFG *para, ISP_DBGBUF_HANDLE iq_dbg);
int IQ_SET_CCM(iq_handle_t *handle, unsigned char isoind, unsigned char cctind, unsigned char mode);
unsigned int IQ_HSV_hue_inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR);
int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, unsigned char isoind, unsigned char cctind, unsigned char mode);
int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, unsigned char *doInter, IQ_HSV_CFG *para, ISP_DBGBUF_HANDLE iq_dbg);
int IQ_SET_HSV(iq_handle_t *handle, unsigned char isoind, unsigned char cctind, unsigned char mode);
int IQ_SET_INIT(iq_handle_t *handle, unsigned char mode);
int IQ_PARSE_ITP(iq_handle_t *handle, unsigned char mode);
int IQ_SET_ITP(iq_handle_t *handle, unsigned char mode);
inline int IQ_Patch_DECOMP(iq_handle_t *handle);
int IQ_Patch_BNR(iq_handle_t *handle);
void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind);
int IQ_Patch_NR3D_bAEAccControlMdThGain(iq_handle_t *handle);
int IQ_Patch_NR3D_AEAccControlMdThGain(iq_handle_t *handle);
int IQ_Patch_NR3D(iq_handle_t *handle);
int IQ_Patch_NR3D_P1(iq_handle_t *handle);
int IQ_Patch_FPN(iq_handle_t *handle);
int IQ_Patch_FPN_P1(iq_handle_t *handle);
int IQ_Patch_OBC(iq_handle_t *handle);
int IQ_Patch_OBC_P1(iq_handle_t *handle);
int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle);
int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle);
int IQ_Patch_LSC(iq_handle_t *handle);
int IQ_Patch_LSC_P1(iq_handle_t *handle);
int IQ_Patch_ALSC(iq_handle_t *handle);
int IQ_Patch_ALSC_P1(iq_handle_t *handle);
inline int IQ_Patch_HDR(iq_handle_t *handle);
inline int IQ_Patch_GAMA_16to12(iq_handle_t *handle);
int IQ_Patch_DPC(iq_handle_t *handle);
int IQ_Patch_GE(iq_handle_t *handle);
int IQ_Patch_ANTICT(iq_handle_t *handle);
int IQ_Patch_RGBIR(iq_handle_t *handle);
int IQ_Patch_WDRLOC_SyncGamma(iq_handle_t *handle);
int IQ_Patch_WDRLOC(iq_handle_t *handle);
int IQ_Patch_SpikeNR(iq_handle_t *handle);
inline int IQ_Patch_SDC(iq_handle_t *handle);
inline int IQ_Patch_DM(iq_handle_t *handle);
inline int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle);
inline int IQ_Patch_R2Y(iq_handle_t *handle);
int IQ_Patch_NLM(iq_handle_t *handle);
int IQ_Patch_XNR(iq_handle_t *handle);
int IQ_Patch_YEE(iq_handle_t *handle);
inline int IQ_Patch_SIIR(iq_handle_t *handle);
int IQ_Patch_ACLUT(iq_handle_t *handle);
inline int IQ_Patch_PFC(iq_handle_t *handle);
inline int IQ_Patch_GNR(iq_handle_t *handle);
inline int IQ_Patch_UVM(iq_handle_t *handle);
int IQ_Patch_WDRGBL(iq_handle_t *handle);
inline int IQ_Patch_ADJUV(iq_handle_t *handle);
inline int IQ_Patch_MXNR(iq_handle_t *handle);
inline int IQ_Patch_YUVGAMA(iq_handle_t *handle);
int IQ_Patch_YCUVM10(iq_handle_t *handle);
inline int IQ_Patch_COLORTRANS(iq_handle_t *handle);
int IQ_IP_ITP_EnGet_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID);
int IQ_IP_Bypass_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID);
int IQ_IP_Reset_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID);
int IQ_IP_Special_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID);
int IQ_Debug_Log(iq_handle_t *handle);
int hal_IQ_InitTriggerMode(iq_handle_t *handle);
int hal_IQ_InitIPstatus(iq_handle_t *handle);
int hal_IQ_InitParameters(iq_handle_t *handle);
int hal_IQ_Set_INIT(iq_handle_t *handle);
int hal_IQ_Set_ALL(iq_handle_t *handle, unsigned char ip_ind, unsigned char isoind, unsigned char mod);
int hal_DoIQ(iq_handle_t *handle);
int hal_DoIQPerFrame(iq_handle_t *handle);

static const short unsigned int iq_OBC_P1_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20};

static const short unsigned int iq_OBC_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20};

static const short unsigned int iq_CCM_offset[7] = {0, 2, 4, 6, 24, 26, 58};

static const short unsigned int iq_HSV_offset[4] = {0, 2, 26, 50};

static const short unsigned int iq_INIT_offset[72] = {
    0, 2, 4, 6, 8, 10, 12, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 54, 58, 60, 62, 64, 72, 80, 88, 96, 104,
    120, 122, 124, 126, 128, 130, 132, 134, 136, 138, 140, 142, 144, 146, 148, 150, 152, 154, 156, 158, 160, 162, 172,
    180, 190, 200, 208, 218, 220, 222, 224, 226, 228, 230, 232, 234, 236, 238, 240, 242, 244, 246, 248,
};

static const short unsigned int iq_ITP_offset[31] = {
    0, 18, 30, 86, 98, 110, 120, 138, 206, 212, 254, 264, 278, 312, 328, 336, 352, 360, 364, 372, 376, 442, 458, 490,
    510, 514, 532, 540, 550, 556, 564,
};

static const short unsigned int iq_DECOMP_offset[18] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34};

static const short unsigned int iq_BNR_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 18, 22, 54};

static const short unsigned int iq_NR3D_offset[55] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 42, 58, 74, 98, 122, 146, 170, 194, 218, 242, 266, 290, 314,
    338, 362, 364, 366, 390, 414, 438, 462, 486, 510, 542, 544, 546, 548, 550, 552, 554, 558, 570, 572, 574, 576, 578,
    580, 582, 584, 586, 588,
};

static const short unsigned int iq_LSC_offset[10] = {0, 2, 4, 6, 8, 10, 12, 76, 140, 204};

static const short unsigned int iq_ALSC_offset[17] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 46, 72, 74, 992, 1910, 2828};

static const short unsigned int iq_HDR_offset[68] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 76, 78, 80, 82, 84, 86, 88,
    90, 92, 94, 126, 128, 130, 136, 150, 156, 170, 172, 174, 176, 178, 180, 182, 186, 190, 194, 198, 200, 202, 204,
    206, 208, 210, 212, 214, 216, 218, 220, 222, 224, 226, 228, 230, 232, 234,
};

static const short unsigned int iq_GAMA_16to12_offset[6] = {0, 2, 32, 62, 94, 158};

static const short unsigned int iq_DPC_offset[41] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 30, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 66, 76, 88, 98,
    108, 120, 122, 124, 126, 128, 130, 132, 138, 150, 162, 174,
};

static const short unsigned int iq_ANTICT_offset[9] = {0, 2, 4, 6, 8, 10, 12, 14, 30};

static const short unsigned int iq_RGBIR_offset[13] = {0, 2, 4, 6, 8, 10, 12, 18, 30, 42, 54, 56, 58};

static const short unsigned int iq_WDRLOC_offset[33] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 564, 1076,
    1078, 1144, 1210, 1276,
};

static const short unsigned int iq_SpikeNR_offset[16] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 30, 40, 52, 54, 70};

static const short unsigned int iq_SDC_offset[8] = {0, 2, 4, 6, 8, 10, 12, 1036};

static const short unsigned int iq_DM_offset[15] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28};

static const short unsigned int iq_GAMA_C2A_ISP_offset[7] = {0, 2, 514, 1026, 1538, 1540, 1542};

static const short unsigned int iq_R2Y_offset[4] = {0, 2, 20, 22};

static const short unsigned int iq_YEE_offset[66] = {
    0, 2, 26, 44, 62, 64, 66, 68, 70, 72, 78, 84, 90, 96, 102, 108, 114, 126, 138, 140, 142, 144, 146, 148, 150, 152,
    154, 156, 158, 160, 162, 168, 174, 176, 182, 188, 190, 196, 202, 204, 206, 208, 210, 212, 214, 216, 218, 220, 222,
    224, 226, 228, 230, 232, 234, 236, 238, 240, 256, 262, 268, 270, 272, 288, 304, 306,
};

static const short unsigned int iq_SIIR_offset[16] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 26, 34, 42, 50, 58, 74};

static const short unsigned int iq_PFC_offset[32] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 38, 42, 54, 62, 70, 72, 80, 88, 90, 92, 94, 96, 98, 100};

static const short unsigned int iq_GNR_offset[19] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 34, 50, 82, 98, 114, 124, 134, 150, 166};

static const short unsigned int iq_UVM_offset[4] = {0, 2, 4, 20};

static const short unsigned int iq_ADJUV_offset[18] = {0, 2, 4, 6, 8, 10, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 72, 78};

static const short unsigned int iq_MXNR_offset[8] = {0, 2, 4, 6, 8, 10, 12, 24};

static const short unsigned int iq_YUVGAMA_offset[10] = {0, 2, 4, 516, 772, 1028, 1030, 1032, 1034, 1036};

static const short unsigned int iq_YCUVM10_offset[6] = {0, 2, 4, 6, 8, 12};

static const short unsigned int iq_COLORTRANS_offset[8] = {0, 2, 4, 6, 24, 26, 28, 30};

static char nameDECOMP[17][48] = {
    "IQ_DECOMP_EN", "IQ_DECOMP_R0_F0", "IQ_DECOMP_R0_F1", "IQ_DECOMP_R0_F2", "IQ_DECOMP_R1_F0", "IQ_DECOMP_R1_F1",
    "IQ_DECOMP_R1_F2", "IQ_DECOMP_R2_F0", "IQ_DECOMP_R2_F1", "IQ_DECOMP_R2_F2", "IQ_DECOMP_R3_F0", "IQ_DECOMP_R3_F1",
    "IQ_DECOMP_R3_F2", "IQ_DECOMP_RANGE0", "IQ_DECOMP_RANGE1", "IQ_DECOMP_RANGE2", "IQ_DECOMP_FORMAT",
};

static char nameBNR[10][48] = {
    "IQ_BNR_EN", "IQ_BNR_SPF_DPC_EN", "IQ_BNR_G_MIX_EN", "IQ_BNR_G_KSIZE_SEL", "IQ_BNR_FILTER_STR", "IQ_BNR_WEI_X",
    "IQ_BNR_WEICNT_TH", "IQ_BNR_WEICNT_Y", "IQ_BNR_WEICNT_SLOPE", "IQ_BNR_WEI_Y",
};

static char nameNR3D[54][48] = {
    "IQ_NR3D_EN", "IQ_NR3D_ALPHA_REFINE_ENABLE", "IQ_NR3D_DS_PREHIST_SEL", "IQ_NR3D_HIST_MOT_MAP_SW",
    "IQ_NR3D_AR_MOT_TH", "IQ_NR3D_AR_LUMA_TH", "IQ_NR3D_AR_MOT_SLOPE", "IQ_NR3D_AR_LUMA_SLOPE", "IQ_NR3D_STR",
    "IQ_NR3D_STR_FIR", "IQ_NR3D_STICKY_SOLVER_EN", "IQ_NR3D_STICKY_SOLVER_TH", "IQ_NR3D_STICKY_SOLVER_EN_TH",
    "IQ_NR3D_HISTW_LUT_M2S", "IQ_NR3D_IIR_BLENDING_W", "IQ_NR3D_IIR_BLENDING_WB_W", "IQ_NR3D_NOISE_MEAN_R",
    "IQ_NR3D_NOISE_MEAN_G", "IQ_NR3D_NOISE_MEAN_B", "IQ_NR3D_NOISE_STD_R", "IQ_NR3D_NOISE_STD_G",
    "IQ_NR3D_NOISE_STD_B", "IQ_NR3D_NOISE_MEAN_R_HDR", "IQ_NR3D_NOISE_MEAN_G_HDR", "IQ_NR3D_NOISE_MEAN_B_HDR",
    "IQ_NR3D_NOISE_STD_R_HDR", "IQ_NR3D_NOISE_STD_G_HDR", "IQ_NR3D_NOISE_STD_B_HDR", "IQ_NR3D_SW_K1", "IQ_NR3D_SW_K2",
    "IQ_NR3D_MOTION_TH_R", "IQ_NR3D_MOTION_TH_G", "IQ_NR3D_MOTION_TH_B", "IQ_NR3D_MOTION_GAIN_R",
    "IQ_NR3D_MOTION_GAIN_G", "IQ_NR3D_MOTION_GAIN_B", "IQ_NR3D_LUT", "IQ_NR3D_PR_EN", "IQ_NR3D_PR_PFC_DIFF_TH",
    "IQ_NR3D_PR_MOT_TH", "IQ_NR3D_PR_MOT_SLOPE", "IQ_NR3D_PR_CONTRAST_TH", "IQ_NR3D_PR_CONTRAST_SLOPE",
    "IQ_NR3D_PR_RATIO_CONF", "IQ_NR3D_NPF_NODE_DIST", "IQ_NR3D_COMPRESS6B_ENABLE", "IQ_NR3D_COMP_ENC_TRUN_RND",
    "IQ_NR3D_COMP_DE_TR_ROUND_MD", "IQ_NR3D_COMP_DE_TR_ROUND_ZERO", "IQ_NR3D_COMPRESS6B_EDGEFIRST_ENABLE",
    "IQ_NR3D_COMPRESS6B_EDGEFIRST_FINALTH", "IQ_NR3D_COMPRESS6B_EDGEFIRST_TH", "IQ_NR3D_COMPRESS6B_EDGEFIRST_RATIO",
    "IQ_NR3D_EDGE_DIFFMIN_TH",
};

static char nameOBC[10][48] = {
    "IQ_OBC_EN", "IQ_OBC_DITHER_EN", "IQ_OBC_R_OFST", "IQ_OBC_GR_OFST", "IQ_OBC_GB_OFST", "IQ_OBC_B_OFST",
    "IQ_OBC_R_GAIN", "IQ_OBC_GR_GAIN", "IQ_OBC_GB_GAIN", "IQ_OBC_B_GAIN",
};

static char nameOBC_P1[10][48] = {
    "IQ_OBC_P1_EN", "IQ_OBC_P1_DITHER_EN", "IQ_OBC_P1_R_OFST", "IQ_OBC_P1_GR_OFST", "IQ_OBC_P1_GB_OFST",
    "IQ_OBC_P1_B_OFST", "IQ_OBC_P1_R_GAIN", "IQ_OBC_P1_GR_GAIN", "IQ_OBC_P1_GB_GAIN", "IQ_OBC_P1_B_GAIN",
};

static char nameLSC[9][48] = {
    "IQ_LSC_EN", "IQ_LSC_DITH_EN", "IQ_LSC_CENTER_X", "IQ_LSC_CENTER_Y", "IQ_LSC_SHIFT", "IQ_LSC_GLB_GAIN",
    "IQ_LSC_R_GAIN_TABLE", "IQ_LSC_G_GAIN_TABLE", "IQ_LSC_B_GAIN_TABLE",
};

static char nameALSC[16][48] = {
    "IQ_ALSC_EN", "IQ_ALSC_DITHER_EN", "IQ_ALSC_PORTRAIT_EN", "IQ_ALSC_OFFSETX", "IQ_ALSC_OFFSETY",
    "IQ_ALSC_GTBL_WIDTH_M1", "IQ_ALSC_GTBL_HEIGHT_M1", "IQ_ALSC_GTBL_PITCH", "IQ_ALSC_SCALE_X", "IQ_ALSC_SCALE_Y",
    "IQ_ALSC_DEL_X_LUT", "IQ_ALSC_DEL_Y_LUT", "IQ_ALSC_CCT_THR", "IQ_ALSC_R_GAIN_TABLE", "IQ_ALSC_G_GAIN_TABLE",
    "IQ_ALSC_B_GAIN_TABLE",
};

static char nameHDR[67][48] = {
    "IQ_HDR_EN", "IQ_HDR_MOTION_BLEND_LUMA_EN", "IQ_HDR_LONG_OBC_EN", "IQ_HDR_SHORT_WBG_EN", "IQ_HDR_SHORT_OBC_EN",
    "IQ_HDR_LONG_WBG_EN", "IQ_HDR_SENSOR_EXP_RATIO", "IQ_HDR_VAL_SCALING", "IQ_HDR_NR_EN", "IQ_HDR_VAR_CNT",
    "IQ_HDR_VAR_TH", "IQ_HDR_EDGE_TH1", "IQ_HDR_EDGE_TH2", "IQ_HDR_NR_BLEND_NORM", "IQ_HDR_RATIO", "IQ_HDR_C_REF_SEL",
    "IQ_HDR_DYN_RATIO_EN", "IQ_HDR_BIN_WIDTH_NORM", "IQ_HDR_BIN_X_TH1", "IQ_HDR_BIN_X_TH2", "IQ_HDR_UPPER_BND",
    "IQ_HDR_LOWER_BND", "IQ_HDR_DYN_RATIO", "IQ_HDR_Y_SRC_SEL", "IQ_HDR_MOTION_LUMA_SEL", "IQ_HDR_MOTION_MAXVAL_MODE",
    "IQ_HDR_NOISE_LEVEL_LUMA_SEL", "IQ_HDR_MOTION_TABLE_SEL", "IQ_HDR_YWT_TH1", "IQ_HDR_YWT_TH2", "IQ_HDR_YWT_NORM",
    "IQ_HDR_MOTION_TH", "IQ_HDR_NOISE_LEVEL", "IQ_HDR_MOTION_NORM_FACTOR", "IQ_HDR_MOTION_BLEND_LUMA_TH",
    "IQ_HDR_MOTIONP_ADJ_X", "IQ_HDR_MOTIONP_ADJ_Y", "IQ_HDR_MOTIONN_ADJ_X", "IQ_HDR_MOTIONN_ADJ_Y",
    "IQ_HDR_EXP_RATIO", "IQ_HDR_OB_ADD_OFT_R", "IQ_HDR_OB_ADD_OFT_GR", "IQ_HDR_OB_ADD_OFT_GB", "IQ_HDR_OB_ADD_OFT_B",
    "IQ_HDR_SHORT_YC_UP", "IQ_HDR_LUMA_OB_MINUS_OFT_R", "IQ_HDR_LUMA_OB_MINUS_OFT_GR", "IQ_HDR_LUMA_OB_MINUS_OFT_GB",
    "IQ_HDR_LUMA_OB_MINUS_OFT_B", "IQ_HDR_LONG_OBC_OFT_R", "IQ_HDR_LONG_OBC_OFT_GR", "IQ_HDR_LONG_OBC_OFT_GB",
    "IQ_HDR_LONG_OBC_OFT_B", "IQ_HDR_LONG_WBG_GAIN_R", "IQ_HDR_LONG_WBG_GAIN_GR", "IQ_HDR_LONG_WBG_GAIN_GB",
    "IQ_HDR_LONG_WBG_GAIN_B", "IQ_HDR_LONG_CLIP_UB", "IQ_HDR_SHORT_OBC_OFT_R", "IQ_HDR_SHORT_OBC_OFT_GR",
    "IQ_HDR_SHORT_OBC_OFT_GB", "IQ_HDR_SHORT_OBC_OFT_B", "IQ_HDR_SHORT_WBG_GAIN_R", "IQ_HDR_SHORT_WBG_GAIN_GR",
    "IQ_HDR_SHORT_WBG_GAIN_GB", "IQ_HDR_SHORT_WBG_GAIN_B", "IQ_HDR_SHORT_CLIP_UB",
};

static char nameGAMA_16to12[5][48] = {"IQ_GAMA_16to12_EN", "IQ_GAMA_16to12_IN", "IQ_GAMA_16to12_OUT", "IQ_GAMA_16to12_SLOPE", "IQ_GAMA_16to12_DEGAMA_SLOPE"};

static char nameDPC[40][48] = {
    "IQ_DPC_EN", "IQ_DPC_MODE", "IQ_DPC_EDGE_MODE", "IQ_DPC_LIGHT_EN", "IQ_DPC_DARK_EN", "IQ_DPC_BLEND_EN",
    "IQ_DPC_TH_R", "IQ_DPC_TH_GR", "IQ_DPC_TH_GB", "IQ_DPC_TH_B", "IQ_DPC_NEI_SMOOTH", "IQ_DPC_NEI_DELTA_TH",
    "IQ_DPC_NEI_DELTA_SFT_X", "IQ_DPC_NEI_DELTA_GAIN", "IQ_DPC_COLOR_RATIO_LR", "IQ_DPC_COLOR_RATIO_LGR",
    "IQ_DPC_COLOR_RATIO_LGB", "IQ_DPC_COLOR_RATIO_LB", "IQ_DPC_COLOR_RATIO_LOFF", "IQ_DPC_COLOR_RATIO_DR",
    "IQ_DPC_COLOR_RATIO_DGR", "IQ_DPC_COLOR_RATIO_DGB", "IQ_DPC_COLOR_RATIO_DB", "IQ_DPC_COLOR_RATIO_DOFF",
    "IQ_DPC_THR_LUT_IN", "IQ_DPC_THR_LUT_OUT", "IQ_DPC_THR_LUT_SLOPE", "IQ_DPC_Y_LUT_IN", "IQ_DPC_Y_LUT_OUT",
    "IQ_DPC_Y_LUT_SLOPE", "IQ_DPC_SORT_EN", "IQ_DPC_SORT_R_EN", "IQ_DPC_SORT_GR_EN", "IQ_DPC_SORT_GB_EN",
    "IQ_DPC_SORT_B_EN", "IQ_DPC_SORT_1x3_MODE_EN", "IQ_DPC_SORT_LUMTBL_X", "IQ_DPC_SORT_LUMTBL_L",
    "IQ_DPC_SORT_LUMTBL_D", "IQ_DPC_SORT_LUMTBL_S",
};

static char nameANTICT[8][48] = {
    "IQ_ANTICT_EN", "IQ_ANTICT_LPF_EN", "IQ_ANTICT_Y_EN", "IQ_ANTICT_TH", "IQ_ANTICT_SFT", "IQ_ANTICT_TH_OFFSET",
    "IQ_ANTICT_Y_SHIFT", "IQ_ANTICT_Y_LUT",
};

static char nameRGBIR[12][48] = {
    "IQ_RGBIR_EN", "IQ_RGBIR_MODE4x4", "IQ_RGBIR_MODE", "IQ_RGBIR_OFFSET_EN", "IQ_RGBIR_HIST_IR_EN",
    "IQ_RGBIR_IMONITOR_EN", "IQ_RGBIR_OFT_RATIO_BY_Y", "IQ_RGBIR_OFT_R_RATIO_BY_Y", "IQ_RGBIR_OFT_G_RATIO_BY_Y",
    "IQ_RGBIR_OFT_B_RATIO_BY_Y", "IQ_RGBIR_OFT_CMP_RATIO", "IQ_RGBIR_DIR_SCALER",
};

static char nameWDRLOC[32][48] = {
    "IQ_WDRLOC_EN", "IQ_WDRLOC_BOXNUM", "IQ_WDRLOC_WINW", "IQ_WDRLOC_WINH", "IQ_WDRLOC_RECI_WW", "IQ_WDRLOC_RECI_WH",
    "IQ_WDRLOC_ACDC_EN", "IQ_WDRLOC_BNDL_DC", "IQ_WDRLOC_FRAME_1ST_EN", "IQ_WDRLOC_BLEND_V", "IQ_WDRLOC_STRENGTH",
    "IQ_WDRLOC_BOXW", "IQ_WDRLOC_BOXH", "IQ_WDRLOC_BOX_XNUM_M1", "IQ_WDRLOC_BOX_YNUM_M1", "IQ_WDRLOC_RECI_MW",
    "IQ_WDRLOC_RECI_MH", "IQ_WDRLOC_FRAMEW_M1_LOCAL", "IQ_WDRLOC_FRAMEH_M1_LOCAL", "IQ_WDRLOC_OPSMINCNT",
    "IQ_WDRLOC_SYN_L", "IQ_WDRLOC_SYN_C", "IQ_WDRLOC_SYN_SLP", "IQ_WDRLOC_AMPLIMIT_BRIGHT", "IQ_WDRLOC_AMPLIMIT_DARK",
    "IQ_WDRLOC_ACGAIN", "IQ_WDRLOC_F_C", "IQ_WDRLOC_F_C_HDR", "IQ_WDRLOC_F_C256", "IQ_WDRLOC_ALPHA_C",
    "IQ_WDRLOC_LINEAR_C", "IQ_WDRLOC_NONLINEAR_C",
};

static char nameSpikeNR[15][48] = {
    "IQ_SpikeNR_EN", "IQ_SpikeNR_Y_EN", "IQ_SpikeNR_NR_COEF", "IQ_SpikeNR_P_THRD", "IQ_SpikeNR_P_THRD_1",
    "IQ_SpikeNR_P_THRD_2", "IQ_SpikeNR_D_11_21_STEP", "IQ_SpikeNR_D_31_STEP", "IQ_SpikeNR_YP_22_STEP",
    "IQ_SpikeNR_P_THRD_3", "IQ_SpikeNR_BLEND_IN", "IQ_SpikeNR_BLEND_OUT", "IQ_SpikeNR_BLEND_SLOPE",
    "IQ_SpikeNR_SRC_BASE", "IQ_SpikeNR_Y_LUT",
};

static char nameSDC[7][48] = {"IQ_SDC_EN", "IQ_SDC_NO", "IQ_SDC_CROP_X", "IQ_SDC_CROP_Y", "IQ_SDC_CROP_X_END", "IQ_SDC_CROP_Y_END", "IQ_SDC_TBL"};

static char nameDM[14][48] = {
    "IQ_DM_EN", "IQ_DM_DEMOIRE_EN", "IQ_DM_ALPHA", "IQ_DM_BETA", "IQ_DM_GRADIENT_THRD", "IQ_DM_UVT", "IQ_DM_YT",
    "IQ_DM_DEMOIRE_EG_THRD", "IQ_DM_DEMOIRE_FREQ_THRD", "IQ_DM_DEMOIRE_UVT1", "IQ_DM_DEMOIRE_UVT2",
    "IQ_DM_DEMOIRE_UVT3", "IQ_DM_DEMOIRE_STR_BY_UVT2", "IQ_DM_DEMOIRE_STR_BY_UVT3",
};

static char nameCCM[6][48] = {"IQ_CCM_EN", "IQ_CCM_KEEP_HUE_EN", "IQ_CCM_HUE_TH", "IQ_CCM_COEFF", "IQ_CCM_SAT_GAIN", "IQ_CCM_CCT_THR"};

static char nameHSV[3][48] = {"IQ_HSV_EN", "IQ_HSV_HUE", "IQ_HSV_SAT"};

static char nameGAMA_C2A_ISP[6][48] = {
    "IQ_GAMA_C2A_ISP_EN", "IQ_GAMA_C2A_ISP_LUT_R", "IQ_GAMA_C2A_ISP_LUT_G", "IQ_GAMA_C2A_ISP_LUT_B",
    "IQ_GAMA_C2A_ISP_MAX_EN", "IQ_GAMA_C2A_ISP_MAX_DATA",
};

static char nameR2Y[3][48] = {"IQ_R2Y_EN", "IQ_R2Y_COEFF", "IQ_R2Y_Y_ADD_16_POST_EN"};

static char nameYEE[65][48] = {
    "IQ_YEE_YNR_EE_EN", "IQ_YEE_EE_ADJBYHUE", "IQ_YEE_YUV2RGB_M", "IQ_YEE_RGB2YUV_M", "IQ_YEE_EE_MERGE_EN",
    "IQ_YEE_EE_CBCR_EN", "IQ_YEE_EE_DBG_EN", "IQ_YEE_OVERSHOOT_TH", "IQ_YEE_UNDERSHOOT_TH", "IQ_YEE_COR_SFT_X",
    "IQ_YEE_COR_P", "IQ_YEE_COR_M", "IQ_YEE_SCALE_SFT_X", "IQ_YEE_SCALE_P", "IQ_YEE_SCALE_M", "IQ_YEE_ETC_SFT_X",
    "IQ_YEE_ETC_P", "IQ_YEE_ETC_M", "IQ_YEE_DIR_THL", "IQ_YEE_DIR_THW", "IQ_YEE_COR_PGAIN", "IQ_YEE_COR_MGAIN",
    "IQ_YEE_SCL_PGAIN", "IQ_YEE_SCL_MGAIN", "IQ_YEE_COF_ALL", "IQ_YEE_COF_DIR", "IQ_YEE_DTL_EN", "IQ_YEE_DTL_THL",
    "IQ_YEE_DTL_THW", "IQ_YEE_YNR_DG_EN", "IQ_YEE_YNR_DIST_SFT_X", "IQ_YEE_YNR_DIST_LUT_Y", "IQ_YEE_SBL_SFT",
    "IQ_YEE_SBL_SFT_X", "IQ_YEE_SBL_LUT_Y", "IQ_YEE_SBL2_SFT", "IQ_YEE_SBL2_SFT_X", "IQ_YEE_SBL2_LUT_Y",
    "IQ_YEE_DIR_SEL", "IQ_YEE_LPF_Y", "IQ_YEE_DIR_EDGE_CTL_EN", "IQ_YEE_DERING_EN", "IQ_YEE_MOT_EN",
    "IQ_YEE_LPF_DEDGE_GAIN", "IQ_YEE_LPF_AEDGE_GAIN", "IQ_YEE_COF_ALL_LPF", "IQ_YEE_COF_DIR_LPF", "IQ_YEE_COR1_ALL",
    "IQ_YEE_COR1_ALL_LPF", "IQ_YEE_COR1_DIR", "IQ_YEE_COR1_DIR_LPF", "IQ_YEE_FIL_SFT", "IQ_YEE_FIL_CLP_MIN",
    "IQ_YEE_FIL_CLP_MAX", "IQ_YEE_FIL_RATIO", "IQ_YEE_FIL_CENTER", "IQ_YEE_EDGE_ETC_LV_BASE", "IQ_YEE_COR1_MOT_GAIN",
    "IQ_YEE_DTL_X", "IQ_YEE_DTL_Y", "IQ_YEE_DIR_OFFA", "IQ_YEE_DIR_OFFDIR", "IQ_YEE_GAIN_BYMOT", "IQ_YEE_DTL_OFFSET",
    "IQ_YEE_MAX_RATIO",
};

static char nameSIIR[15][48] = {
    "IQ_SIIR_EN", "IQ_SIIR_BYMOT_EN", "IQ_SIIR_WEIDIFF_SFT", "IQ_SIIR_SIGSLOPE", "IQ_SIIR_SIGMAX", "IQ_SIIR_SIGCOR",
    "IQ_SIIR_SIG_DEC", "IQ_SIIR_MOTION_CLIP_GAIN", "IQ_SIIR_MOTION_CLIP", "IQ_SIIR_KER_DYLIM", "IQ_SIIR_WEIGHT_Y_Y",
    "IQ_SIIR_WEIGHT_Y_CB", "IQ_SIIR_WEIGHT_Y_CR", "IQ_SIIR_WEIGHT_Y_DY", "IQ_SIIR_MOTION_CGAIN",
};

static char namePFC[31][48] = {
    "IQ_PFC_EN", "IQ_PFC_INSRC_MODE", "IQ_PFC_SAT_AMP_EN", "IQ_PFC_DBG_EN", "IQ_PFC_OBC_R", "IQ_PFC_OBC_GR",
    "IQ_PFC_OBC_GB", "IQ_PFC_OBC_B", "IQ_PFC_WBG_R", "IQ_PFC_WBG_GR", "IQ_PFC_WBG_GB", "IQ_PFC_WBG_B",
    "IQ_PFC_DIV_VAL_R", "IQ_PFC_DIV_VAL_GR", "IQ_PFC_DIV_VAL_GB", "IQ_PFC_DIV_VAL_B", "IQ_PFC_SKIP_X",
    "IQ_PFC_YTH_SAT", "IQ_PFC_YTH_ADD", "IQ_PFC_HUE_STR", "IQ_PFC_DY_SIGMA_X", "IQ_PFC_DY_SIGMA_Y_W",
    "IQ_PFC_GSAT_SWITCH", "IQ_PFC_CNT_SIGMA_X", "IQ_PFC_CNT_SIGMA_Y_W", "IQ_PFC_CLIP_SHIFT", "IQ_PFC_CLIP_OFFSET",
    "IQ_PFC_GBL_STR", "IQ_PFC_U_STR", "IQ_PFC_V_STR", "IQ_PFC_G_SKIP",
};

static char nameGNR[18][48] = {
    "IQ_GNR_EN", "IQ_GNR_MOT_EN", "IQ_GNR_BLF_MASKSIZE", "IQ_GNR_LUMA_EN", "IQ_GNR_EDGE_EN", "IQ_GNR_EDGE_DBG_EN",
    "IQ_GNR_STR", "IQ_GNR_NONEDGE_X", "IQ_GNR_EDGE_X", "IQ_GNR_LUMA_SEG", "IQ_GNR_EDGE_TH", "IQ_GNR_EDGE_GAIN",
    "IQ_GNR_EDGE_SCORE_LUT", "IQ_GNR_MOT_LUT", "IQ_GNR_LUMA_X", "IQ_GNR_LUMA_W", "IQ_GNR_NONEDGE_W", "IQ_GNR_EDGE_W",
};

static char nameUVM[3][48] = {"IQ_UVM_SAT_EN", "IQ_UVM_MED_STRENGTH", "IQ_UVM_SAT_MOT_LUT"};

static char nameADJUV[17][48] = {
    "IQ_ADJUV_UV_BY_Y_EN", "IQ_ADJUV_YUV_EN", "IQ_ADJUV_UV_BY_S_OPT", "IQ_ADJUV_Y_OPT", "IQ_ADJUV_YUV_OPT",
    "IQ_ADJUV_YUV_IN_SIGH", "IQ_ADJUV_UV_BY_Y_SFT_X", "IQ_ADJUV_UV_BY_UV_SHT_X", "IQ_ADJUV_YUV_Y_SFT_X",
    "IQ_ADJUV_YUV_UV_SFT_X", "IQ_ADJUV_U_BY_Y_TBL_Y", "IQ_ADJUV_V_BY_Y_TBL_Y", "IQ_ADJUV_U_BY_UV_TBL_Y",
    "IQ_ADJUV_V_BY_UV_TBL_Y", "IQ_ADJUV_YUV_Y_TBL_Y", "IQ_ADJUV_YUV_UV_TBL_Y", "IQ_ADJUV_CORING_UV_BY_UV",
};

static char nameMXNR[7][48] = {"IQ_MXNR_EN", "IQ_MXNR_IN_SIGH", "IQ_MXNR_MATCH_CNT", "IQ_MXNR_CNT_TH", "IQ_MXNR_UTH", "IQ_MXNR_VTH", "IQ_MXNR_WEI_Y"};

static char nameYUVGAMA[9][48] = {
    "IQ_YUVGAMA_EN", "IQ_YUVGAMA_CBCR", "IQ_YUVGAMA_LUT_Y", "IQ_YUVGAMA_LUT_U", "IQ_YUVGAMA_LUT_V",
    "IQ_YUVGAMA_MAX_EN", "IQ_YUVGAMA_MAX_Y", "IQ_YUVGAMA_MAX_U", "IQ_YUVGAMA_MAX_V",
};

static char nameYCUVM10[5][48] = {"IQ_YC10_EN", "IQ_YC10_CBCR_MODE", "IQ_YC10_OFFSET", "IQ_YC10_GAIN", "IQ_UVM10_M"};

static char nameCOLORTRANS[7][48] = {
    "IQ_COLORTRANS_MIX_EN", "IQ_COLORTRANS_PREOFFSET", "IQ_COLORTRANS_DITHERING_MODE", "IQ_COLORTRANS_M",
    "IQ_COLORTRANS_Y_OFFSET", "IQ_COLORTRANS_U_OFFSET", "IQ_COLORTRANS_V_OFFSET",
};

static char name_IP[50][15] = {
    "DECOMP", "BNR", "NR3D", "NR3D_P1", "FPN", "FPN_P1", "OBC", "OBC_P1", "GAMA_16to16_ISP", "GAMA_C2C_P1_ISP", "LSC",
    "LSC_P1", "ALSC", "ALSC_P1", "HDR", "GAMA_16to12", "DPC", "GE", "ANTICT", "RGBIR", "WDRLOC", "SpikeNR", "SDC",
    "DM", "CCM", "HSV", "GAMA_C2A_ISP", "R2Y", "NLM", "XNR", "YEE", "SIIR", "ACLUT", "PFC", "GNR", "UVM", "WDRGBL",
    "ADJUV", "MXNR", "YUVGAMA", "YCUVM10", "COLORTRANS", "ITP", "IQINFO", "SHOWLUT", "INDTBL", "TEMPTURE",
    "PARAINTER", "EFFECT", "BLKMAX",
};

#define IQ_IDX(BLK, TAG) ((TAG) - DBG_IQ_##BLK##_START - 1)
#define IQ_NUM(BLK) (DBG_IQ_##BLK##_END - DBG_IQ_##BLK##_START - 1)
#define IQ_PTR(cfg, BLK, TAG) ((cfg).data + iq_##BLK##_offset[IQ_IDX(BLK, TAG)])
#define IQ_U8(cfg, BLK, TAG) ((MS_U8 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_U16(cfg, BLK, TAG) ((MS_U16 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_ITP(handle, BLK) IQ_U8((handle)->iq_interp.interEn, ITP, DBG_IQ_ITP_##BLK)

#define IQ_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define IQ_CLIP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

#define IQ_PARSE_PARA(BLK) \
    { \
        int i; \
        for (i = 0; i < IQ_NUM(BLK); i++) \
            IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_##BLK##_START + 1 + i, handle->pCfgdata, handle->iq.IQ_##BLK[0].data + iq_##BLK##_offset[i], sizeof(IQ_##BLK##_CFG)); \
    }

#define IQ_CHECK_ITP(BLK) \
    { \
        int i; \
        MS_U8 ITP_size; \
        MS_U8 IP_size; \
        iq_cfg_info info; \
        MS_U8 *doInter; \
        cfg_getcfg_info_byenum(handle->IqDbgBuf, DBG_IQ_ITP_##BLK, NULL, &info); \
        ITP_size = info.col - 1; \
        IP_size = IQ_NUM(BLK); \
        if (ITP_size != IP_size) \
            CamOsPrintf("[%s] ITP size mismatch!! ENU ID = %d, ITP size = %d, IP size = %d \n", __FUNCTION__, ENU_##BLK, ITP_size, IP_size); \
        for (i = DBG_IQ_##BLK##_START; i <= DBG_IQ_##BLK##_END; i++) \
            handle->doIPInterp[i] = IQ_OFF; \
        doInter = IQ_ITP(handle, BLK); \
        if (doInter[0] == 1) \
            for (i = 0; i < IP_size; i++) \
                handle->doIPInterp[DBG_IQ_##BLK##_START + 1 + i] = doInter[i + 1]; \
    }

#define IQ_INTER_PARA(pData, BLK, g, gL, gR, pDataL, pDataR) \
    for (k = 0; k < ItemNo; k++) \
    { \
        cfg_getcfg_info_byenum(handle->IqDbgBuf, ItemS + k, NULL, &info); \
        for (j = 0; j < info.col; j++) \
        { \
            type = IQ_PARAMETER_TYPE(info.type); \
            offset = type * j + iq_##BLK##_offset[k]; \
            if (type == 4) \
                *(MS_U32 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U32 *)(pDataL + offset), *(MS_U32 *)(pDataR + offset)); \
            else if (type == 2) \
                *(MS_U16 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U16 *)(pDataL + offset), *(MS_U16 *)(pDataR + offset)); \
            else \
                *(MS_U8 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U8 *)(pDataL + offset), *(MS_U8 *)(pDataR + offset)); \
        } \
    }

#define IQ_SET_PARA_ONE(BLK, mod) \
    { \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        if (mod == IQ_OP_API20) \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[0]; \
        else \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[0]; \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
    }

#define IQ_SET_PARA_ISO(BLK, isoind, mod) \
    { \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        { \
            iq_cfg_info info; \
            int ItemS = DBG_IQ_##BLK##_START + 1; \
            int ItemNo = IQ_NUM(BLK); \
            int type; \
            int j; \
            int k; \
            MS_U32 offset; \
            int indL = (isoind == 0) ? 0 : isoind - 1; \
            MS_U32 gL = handle->iq_info3a.GainTbl[indL]; \
            MS_U32 g = handle->iq_info3a.iq_step_now; \
            MS_U32 gR = handle->iq_info3a.GainTbl[isoind]; \
            MS_U8 *pDataL; \
            MS_U8 *pDataR; \
            if (mod == IQ_OP_API20) \
            { \
                pDataL = handle->iq_api20.IQ_##BLK[indL].data; \
                pDataR = handle->iq_api20.IQ_##BLK[isoind].data; \
            } \
            else \
            { \
                pDataL = handle->iq.IQ_##BLK[indL].data; \
                pDataR = handle->iq.IQ_##BLK[isoind].data; \
            } \
            IQ_INTER_PARA(handle->iq_sub.IQ_##BLK.data, BLK, g, gL, gR, pDataL, pDataR) \
        } \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
    }

#define IQ_SET_PARA_CCT(BLK, mod) \
    { \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        if (IQ_ITP(handle, BLK)[0] == 1) \
        { \
            iq_cfg_info info; \
            int ItemS = DBG_IQ_##BLK##_START + 1; \
            int ItemNo = IQ_NUM(BLK); \
            int type; \
            int j; \
            int k; \
            MS_U32 offset; \
            MS_U32 cct_alsc = handle->iq_info3a.cct_now; \
            MS_U8 cctind; \
            int indL; \
            MS_U32 gL; \
            MS_U32 g; \
            MS_U32 gR; \
            MS_U8 *pDataL; \
            MS_U8 *pDataR; \
            if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[0]) \
                cctind = 0; \
            else if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[1]) \
                cctind = 1; \
            else \
                cctind = 2; \
            indL = (cctind == 0) ? 0 : cctind - 1; \
            gL = handle->iq_info3a.cct_thr_alsc[indL]; \
            g = cct_alsc; \
            gR = handle->iq_info3a.cct_thr_alsc[cctind]; \
            if (mod == IQ_OP_API20) \
            { \
                pDataL = handle->iq_api20.IQ_##BLK[indL].data; \
                pDataR = handle->iq_api20.IQ_##BLK[cctind].data; \
            } \
            else \
            { \
                pDataL = handle->iq.IQ_##BLK[indL].data; \
                pDataR = handle->iq.IQ_##BLK[cctind].data; \
            } \
            IQ_INTER_PARA(handle->iq_sub.IQ_##BLK.data, BLK, g, gL, gR, pDataL, pDataR) \
        } \
        else if (mod == IQ_OP_API20) \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        else \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
    }

int IQ_Get_cfgcnt(int tag)
{
    int iVar1;

    if (((((0x46 < tag - 0x10bU) && (0x10 < tag - 0x154U)) && (4 < tag - 0x225U)) && ((6 < tag - 0x2a1U && (2 < tag - 0x2cfU)))) && ((6 < tag - 0x390U && ((0x1d < tag - 0x399U && (2 < tag - 1U))))))
    {
        if (tag - 0x1c3U < 9)
        {
            return 3;
        }
        if (tag - 0x1ceU < 0x10)
        {
            iVar1 = 3;
        }
        else
        {
            iVar1 = 0x10;
        }
        return iVar1;
    }
    return 1;
}

void IQ_Get_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, unsigned char *src, void *dst, int offset)
{
    int iVar1;
    int iVar2;
    int iVar3;
    u8 *local_2c;
    iq_cfg_info info;

    local_2c = src;
    cfg_getcfg_info_byenum(iq_dbg,tag,src,&info);
    cfg_getcfgbyenum_ptr(iq_dbg,tag,(void **)&local_2c);
    iVar1 = IQ_Get_cfgcnt(tag);
    switch(info.type)
    {
        case 0:
        case 1:
        iVar2 = 0;
        for (iVar3 = 0; iVar2 = iVar2 + offset, iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            *(u8 *)((int)dst + (iVar2 - offset)) = *local_2c;
        }
        break;
        case 2:
        case 3:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            *(u16 *)dst = *(u16 *)local_2c;
            dst = (void *)((int)dst + offset);
        }
        break;
        case 4:
        case 5:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            *(u32 *)dst = *(u32 *)local_2c;
            dst = (void *)((int)dst + offset);
        }
        break;
        case 8:
        case 9:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c,info.col);
            dst = (void *)((int)dst + offset);
        }
        break;
        case 10:
        case 0xb:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c,info.col << 1);
            dst = (void *)((int)dst + offset);
        }
        break;
        case 0xc:
        case 0xd:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c,info.col << 2);
            dst = (void *)((int)dst + offset);
        }
        break;
        case 0xf:
        case 0x10:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c + info.col * iVar3,info.col);
            dst = (void *)((int)dst + offset);
        }
        break;
        case 0x11:
        case 0x12:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c + info.col * 2 * iVar3,info.col * 2);
            dst = (void *)((int)dst + offset);
        }
        break;
        case 0x13:
        case 0x14:
        for (iVar3 = 0; iVar3 < iVar1; iVar3 = iVar3 + 1)
        {
            memcpy(dst,local_2c + info.col * 4 * iVar3,info.col * 4);
            dst = (void *)((int)dst + offset);
        }
    }
}

void IQ_Set_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, void *src, unsigned char *dst, int offset)
{
    int i;
    iq_cfg_info info;

    cfg_getcfg_info_byenum(iq_dbg, tag, src, &info);

    switch (info.type)
    {
        case 0:
        case 1:
            *dst = *(MS_U8 *)src;
            break;
        case 2:
        case 3:
            *(MS_U16 *)dst = *(MS_U16 *)src;
            break;
        case 4:
        case 5:
            *(MS_U32 *)dst = *(MS_U32 *)src;
            break;
        case 8:
        case 9:
            memcpy(dst, src, info.col);
            break;
        case 10:
        case 11:
            memcpy(dst, src, info.col * 2);
            break;
        case 12:
        case 13:
            memcpy(dst, src, info.col * 4);
            break;
        case 15:
        case 16:
            for (i = 0; i < 16; i++)
            {
                memcpy(dst + info.col * i, src, info.col);
                src = (MS_U8 *)src + offset;
            }
            break;
        case 17:
        case 18:
            for (i = 0; i < 16; i++)
            {
                memcpy((MS_U16 *)dst + info.col * 2 * i, src, info.col * 2);
                src = (MS_U8 *)src + offset;
            }
            break;
        case 19:
        case 20:
            for (i = 0; i < 16; i++)
            {
                memcpy((MS_U32 *)dst + info.col * 4 * i, src, info.col * 4);
                src = (MS_U8 *)src + offset;
            }
            break;
        default:
            break;
    }

    cfg_setcfgbyenum(iq_dbg, tag, dst);
}

inline int IQ_CFG_Print(iq_handle_t *handle, unsigned char blkid, unsigned char isoind, unsigned char paralev, unsigned char mode)
{
    return 0;
}

inline int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id)
{
    return 0;
}

unsigned int IQ_DOINTER_TEMP(iq_handle_t *handle, unsigned int AutoValL, unsigned int AutoValR, unsigned int ManualVal)
{
    MS_U32 ret;

    if (handle->IQAPI20.TEMP.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.TEMP.enOpType == SS_OP_TYP_AUTO)
        {
            ret = IQ_para_inter(0, 1, handle->IqInput->nChipTemp << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_L] << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_now] << 24,
                                AutoValL, AutoValR);
        }
        else
        {
            ret = ManualVal;
        }
    }
    else
    {
        ret = 50;
    }

    return ret;
}

unsigned int IQ_CCM_inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR)
{
    MS_S32 out;
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x1000) ? (MS_S32)(yinR - 0x2000) : (MS_S32)yinR;
    yinL2 = (yinL > 0x1000) ? (MS_S32)(yinL - 0x2000) : (MS_S32)yinL;

    if (showMSG == 1)
    {
        CamOsPrintf("\n//******[%s do: %u](S)******//\n", __FUNCTION__, doInter);
        CamOsPrintf("//** x = %u->%u->%u\n", xinL, xin, xinR);
        CamOsPrintf("//** y = %u->X->%u\n", yinL2, yinR2);
    }

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        out2 = yinR;
    }
    else if (xin < xinL)
    {
        out2 = yinL;
    }
    else
    {
        out = (MS_S32)((xin - xinL) * (yinR2 - yinL2)) / (MS_S32)(xinR - xinL) + yinL2;
        if (out < 0)
            out = out + 0x2000;
        out2 = out;
    }

    if (showMSG == 1)
    {
        CamOsPrintf("//** y = %u->%u->%u\n", yinL, out2, yinR);
        CamOsPrintf("//******[%s](E)******//\n\n", __FUNCTION__);
    }

    return out2;
}

unsigned char IQ_CCM_multiplier(short unsigned int *CcmL, short unsigned int *CcmR, short unsigned int *CcmOut)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    int CcmL2[9];
    int CcmR2[9];
    int CcmOut2[9];

    CcmL2[0] = 0x400;
    CcmL2[1] = 0;
    CcmL2[2] = 0;
    CcmL2[3] = 0;
    CcmL2[4] = 0x400;
    CcmL2[5] = 0;
    CcmL2[6] = 0;
    CcmL2[7] = 0;
    CcmL2[8] = 0x400;
    CcmR2[0] = 0x400;
    CcmR2[1] = 0;
    CcmR2[2] = 0;
    CcmR2[3] = 0;
    CcmR2[4] = 0x400;
    CcmR2[5] = 0;
    CcmR2[6] = 0;
    CcmR2[7] = 0;
    CcmR2[8] = 0x400;
    iVar3 = 0;
    do
    {
        uVar1 = (u32)CcmL[iVar3];
        if (0x1000 < uVar1)
        {
            uVar1 = uVar1 - 0x2000;
        }
        CcmL2[iVar3] = uVar1;
        uVar1 = (u32)CcmR[iVar3];
        if (0x1000 < uVar1)
        {
            uVar1 = uVar1 - 0x2000;
        }
        CcmR2[iVar3] = uVar1;
        iVar3 = iVar3 + 1;
    } while (iVar3 != 9);
    iVar3 = CcmR2[6] * CcmL2[2] + CcmR2[0] * CcmL2[0] + CcmR2[3] * CcmL2[1];
    iVar2 = CcmR2[7] * CcmL2[2] + CcmR2[1] * CcmL2[0] + CcmR2[4] * CcmL2[1];
    if (iVar3 < 0)
    {
        iVar3 = iVar3 + 0x3ff;
    }
    if (iVar2 < 0)
    {
        iVar2 = iVar2 + 0x3ff;
    }
    CcmOut2[0] = iVar3 >> 10;
    CcmOut2[1] = iVar2 >> 10;
    CcmOut2[2] = (0x400 - (iVar3 >> 10)) - (iVar2 >> 10);
    iVar2 = CcmR2[6] * CcmL2[5] + CcmR2[0] * CcmL2[3] + CcmR2[3] * CcmL2[4];
    iVar3 = CcmR2[7] * CcmL2[5] + CcmR2[1] * CcmL2[3] + CcmR2[4] * CcmL2[4];
    if (iVar2 < 0)
    {
        iVar2 = iVar2 + 0x3ff;
    }
    if (iVar3 < 0)
    {
        iVar3 = iVar3 + 0x3ff;
    }
    CcmOut2[3] = iVar2 >> 10;
    CcmOut2[4] = iVar3 >> 10;
    CcmOut2[5] = (0x400 - (iVar2 >> 10)) - (iVar3 >> 10);
    iVar2 = CcmR2[8] * CcmL2[8] + CcmR2[2] * CcmL2[6] + CcmR2[5] * CcmL2[7];
    iVar3 = CcmR2[7] * CcmL2[8] + CcmR2[1] * CcmL2[6] + CcmR2[4] * CcmL2[7];
    if (iVar2 < 0)
    {
        iVar2 = iVar2 + 0x3ff;
    }
    if (iVar3 < 0)
    {
        iVar3 = iVar3 + 0x3ff;
    }
    CcmOut2[8] = iVar2 >> 10;
    CcmOut2[7] = iVar3 >> 10;
    CcmOut2[6] = (0x400 - (iVar2 >> 10)) - (iVar3 >> 10);
    iVar3 = 0;
    do
    {
        iVar2 = CcmOut2[iVar3];
        if (iVar2 < 0)
        {
            iVar2 = iVar2 + 0x2000;
        }
        CcmOut[iVar3] = (u16)iVar2;
        iVar3 = iVar3 + 1;
    } while (iVar3 != 9);
    return 0;
}

int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, short unsigned int *sat, unsigned char doCT)
{
    MS_S32 w[9] = {316, 624, 84, 316, 624, 84, 316, 624, 84};
    MS_S32 w2[9] = {316, 316, 316, 624, 624, 624, 84, 84, 84};
    MS_S32 SatW[9] = {0};
    MS_U16 sat2[3];
    MS_U16 CMNew1[9] = {0};
    MS_S16 CMNew2[9] = {0};
    MS_S16 CMNew3[9] = {0};
    MS_S32 CMinF;
    MS_U16 CheckSum;
    MS_U16 *pD;
    MS_U32 coeftemp;
    MS_U16 satin;
    MS_U32 newsat;
    MS_U16 colsum;
    MS_U32 newsat_base;
    MS_U8 i;

    pD = IQ_U16(*ccm, CCM, DBG_IQ_CCM_COEFF);
    sat2[0] = sat[0];
    sat2[1] = sat[1];
    sat2[2] = sat[2];

    coeftemp = IQ_MAX(IQ_MAX(pD[0], pD[4]), pD[8]);
    satin = IQ_MAX(IQ_MAX(sat[0], sat[1]), sat[2]);

    newsat_base = (0x800000 / coeftemp) * 256 / 2048;

    if (satin > newsat_base)
    {
        sat2[0] = sat2[1] = sat2[2] = newsat_base;
        CamOsPrintf("[IQ WARNING] CCM primary coef overflow (4095), and it will be normalized to max!!!!\n");
    }

    for (i = 0; i < 9; i++)
        CMNew1[i] = pD[i];

    if (doCT == 1)
        for (i = 0; i < 9; i++)
            w[i] = w2[i];

    for (i = 0; i < 9; i++)
    {
        if (i > 5)
        {
            newsat = (sat2[2] * 100) >> 8;
            if (i == 8)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }
        else if (i > 2)
        {
            newsat = (sat2[1] * 100) >> 8;
            if (i == 4)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }
        else
        {
            newsat = (sat2[0] * 100) >> 8;
            if (i == 0)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }

        CMNew2[i] = (CMNew1[i] > 4096) ? (CMNew1[i] - 8192) : CMNew1[i];
    }

    if (doCT == 0)
    {
        for (i = 0; i < 3; i++)
        {
            colsum = SatW[i * 3] + SatW[i * 3 + 1] + SatW[i * 3 + 2];
            if (colsum < 100)
                SatW[i * 4] = SatW[i * 4] + (100 - colsum);
            else if (colsum > 100)
                SatW[i * 4] = SatW[i * 4] - (colsum - 100);
        }
    }

    for (i = 0; i < 9; i++)
    {
        if (doCT == 0)
        {
            if (i > 5)
                CMinF = SatW[6] * CMNew2[i - 6] + SatW[7] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[3] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[5] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[1] * CMNew2[i + 3] + SatW[2] * CMNew2[i + 6];
        }
        else
        {
            if (i > 5)
                CMinF = SatW[2] * CMNew2[i - 6] + SatW[5] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[1] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[7] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[3] * CMNew2[i + 3] + SatW[6] * CMNew2[i + 6];
        }

        CMinF = CMinF / 100;
        CMNew2[i] = CMinF;
    }

    for (i = 0; i < 9; i++)
        CMNew3[i] = CMNew2[i];

    if (doCT == 0)
    {
        for (i = 0; i < 3; i++)
        {
            CheckSum = CMNew3[i * 3] + CMNew3[i * 3 + 1] + CMNew3[i * 3 + 2];
            if (CheckSum < 1024)
                CMNew3[i * 4] = CMNew3[i * 4] + (1024 - CheckSum);
            else if (CheckSum > 1024)
                CMNew3[i * 4] = CMNew3[i * 4] - (CheckSum - 1024);
        }
    }

    if (CMNew3[0] > 4095)
    {
        CMNew3[0] = 4095;
    }

    if (CMNew3[4] > 4095)
    {
        CMNew3[4] = 4095;
    }

    if (CMNew3[8] > 4095)
    {
        CMNew3[8] = 4095;
    }

    for (i = 0; i < 9; i++)
    {
        if (CMNew3[i] < 0)
            CMNew3[i] = CMNew3[i] + 8192;
        pD[i] = CMNew3[i];
    }

    return 0;
}

int IQ_PARSE_CCM(iq_handle_t *handle, unsigned char mode)
{
    int i;
    int j;
    int offset;
    MS_U16 *pD;
    MS_U8 *src = handle->pCfgdata;
    MS_U16 sumThr = 0;
    MS_U16 default_cct_thr[16] = {2500, 3000, 5000};

    for (i = DBG_IQ_CCM_START + 1; i < DBG_IQ_CCM_END; i++)
    {
        offset = iq_CCM_offset[i - DBG_IQ_CCM_START - 1];
        IQ_Get_cfgdata(handle->IqDbgBuf, i, src, handle->iq.IQ_CCM[0].data + offset, sizeof(IQ_CCM_CFG));
    }

    pD = IQ_U16(handle->iq.IQ_CCM[0], CCM, DBG_IQ_CCM_CCT_THR);
    for (j = 0; j < 16; j++)
        sumThr += pD[j];

    if (sumThr == 0)
    {
        memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
        CamOsPrintf("[%s] Parse u16CCTthr Error!!! (def: %d, %d, %d)\n", __FUNCTION__, pD[0], pD[1], pD[2]);
    }
    else
    {
        for (i = 0; i < 15; i++)
        {
            if (pD[i + 1] != 0)
            {
                if (pD[i] >= pD[i + 1])
                {
                    memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
                    CamOsPrintf("[%s] Check CCT thr to be L<M<H!!! (def: %d, %d, %d)\n", __FUNCTION__, pD[0], pD[1], pD[2]);
                    break;
                }
            }
            else
            {
                for (j = i + 1; j < 16; j++)
                    pD[j] = 0;
                break;
            }
        }
    }

    return 0;
}

int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, unsigned char isoind, unsigned char cctind, unsigned char mode)
{
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 cctR2 = iq3a->cct_indm[cctind];
    MS_U32 cctL2 = iq3a->cct_indm[cctL];
    MS_U8 sat_R = iq_api->IQ_CCM_CCMSat[isoind];
    MS_U8 sat_L = iq_api->IQ_CCM_CCMSat[indL];
    MS_U8 sat_inter = sat_R;
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;
    int i;
    MS_U16 UCM[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    IQ_CCM_CFG CCML;
    IQ_CCM_CFG CCMR;

    if (mode == IQ_OP_API20)
    {
        if (isoind != indL)
        {
            sat_inter = sat_R - (gain_R - gain) * (sat_R - sat_L) / (gain_R - gain_L);
            if (sat_inter > 100)
                sat_inter = 100;
        }

        CCML = iq_api->IQ_CCM[cctL];
        CCMR = iq_api->IQ_CCM[cctind];

        if (sat_inter != 100)
        {
            if (sat_inter == 0)
            {
                for (i = 0; i < 9; i++)
                {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                }
            }
            else
            {
                for (i = 0; i < 9; i++)
                {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] = IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i], IQ_U16(iq_api->IQ_CCM[cctL], CCM, DBG_IQ_CCM_COEFF)[i]);
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] = IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i], IQ_U16(iq_api->IQ_CCM[cctind], CCM, DBG_IQ_CCM_COEFF)[i]);
                }
            }
        }

        pInter->ccmL = CCML;
        pInter->ccmR = CCMR;
    }
    else
    {
        pInter->ccmL = iq->IQ_CCM[cctL2];
        pInter->ccmR = iq->IQ_CCM[cctR2];
        IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[indL], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
        IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[isoind], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
    }

    pInter->CctArr[0] = iq3a->cct_thr[cctL];
    pInter->CctArr[1] = iq3a->cct_smo;
    pInter->CctArr[2] = iq3a->cct_thr[cctind];
    pInter->GainArr[0] = gain_L;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gain_R;
    pInter->isoind = isoind;
    pInter->cctind = cctind;
    pInter->cctindNew = cctR2;

    return 0;
}

int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, unsigned char *doInter, IQ_CCM_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
{
    int ItemS = DBG_IQ_CCM_START + 1;
    int ItemNo = IQ_NUM(CCM);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U32 hL;
    MS_U32 h;
    MS_U32 hR;
    iq_cfg_info info;
    MS_U16 AwbCaliCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U16 InterCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U16 FinalCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};

    hL = pInter->CctArr[0];
    h = pInter->CctArr[1];
    hR = pInter->CctArr[2];

    for (j = 0; j < 9; j++)
        AwbCaliCcm[j] = handle->IqInput->nMultiLS_CaliCCM[j];

    for (k = 0; k < ItemNo; k++)
    {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);

        if (k == IQ_IDX(CCM, DBG_IQ_CCM_COEFF))
        {
            for (j = 0; j < info.col; j++)
                InterCcm[j] = IQ_CCM_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_COEFF)[j], IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_COEFF)[j]);

            IQ_CCM_multiplier(AwbCaliCcm, InterCcm, FinalCcm);

            for (j = 0; j < info.col; j++)
                IQ_U16(*para, CCM, DBG_IQ_CCM_COEFF)[j] = FinalCcm[j];
        }
        else
        {
            for (j = 0; j < info.col; j++)
            {
                type = IQ_PARAMETER_TYPE(info.type);
                offset = type * j + iq_CCM_offset[k];
                if (type == 2)
                    *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
                else
                    para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
            }
        }
    }

    hL = pInter->GainArr[0];
    h = pInter->GainArr[1];
    hR = pInter->GainArr[2];

    cfg_getcfg_info_byenum(iq_dbg, DBG_IQ_CCM_SAT_GAIN, NULL, &info);
    for (j = 0; j < info.col; j++)
    {
        type = IQ_PARAMETER_TYPE(info.type);
        offset = type * j + iq_CCM_offset[IQ_IDX(CCM, DBG_IQ_CCM_SAT_GAIN)];
        if (type == 2)
            *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[DBG_IQ_CCM_SAT_GAIN], h, hL, hR, *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
        else
            para->data[offset] = IQ_para_inter(0, handle->doIPInterp[DBG_IQ_CCM_SAT_GAIN], h, hL, hR, pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
    }

    return 0;
}

int IQ_SET_CCM(iq_handle_t *handle, unsigned char isoind, unsigned char cctind, unsigned char mode)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    INTERPA_CCM_t Inter;
    MS_U16 sat_tmp[3] = {256, 256, 256};
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_CCM);
    int retParse;
    MS_U8 i;
    MS_U8 u8ColorToneRatio[3];

    (void)parashow;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        retParse = IQ_PARSE_CCM(handle, mode);
        IQ_CHECK_ITP(CCM)
        (void)retParse;
    }

    IQ_INTERPA_CCM(handle, &Inter, isoind, cctind, mode);
    IQ_DOINTER_CCM(handle, &Inter, IQ_ITP(handle, CCM), &iq_sub->IQ_CCM, handle->IqDbgBuf);
    IQ_DoEffect(handle, ENU_CCM);

    sat_tmp[0] = (sat_tmp[0] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[1] = (sat_tmp[1] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[2] = (sat_tmp[2] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;

    for (i = 0; i < 3; i++)
    {
        u8ColorToneRatio[i] = IQ_DOINTER_TEMP(handle,
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8ColorToneRatio[i],
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8ColorToneRatio[i],
                                              handle->IQAPI20.TEMP.stManual.stParaAPI.u8ColorToneRatio[i]);

        sat_tmp[i] = sat_tmp[i] * u8ColorToneRatio[i] / 50;
    }

    IQ_CCM_SaturctionCalc(&iq_sub->IQ_CCM, sat_tmp, 0);

    IspRegSetCCM(handle, &iq_sub->IQ_CCM);

    return 0;
}

unsigned int IQ_HSV_hue_inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR)
{
    MS_S32 temp;
    MS_S32 out;
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x80) ? (MS_S32)(0x80 - yinR) : (MS_S32)yinR;
    yinL2 = (yinL > 0x80) ? (MS_S32)(0x80 - yinL) : (MS_S32)yinL;

    if (showMSG == 1)
    {
        CamOsPrintf("\n//******[%s do: %u](S)******//\n", __FUNCTION__, doInter);
        CamOsPrintf("//** x = %u->%u->%u\n", xinL, xin, xinR);
        CamOsPrintf("//** y = %u->X->%u\n", yinL2, yinR2);
    }

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        out2 = yinR;
    }
    else if (xin < xinL)
    {
        out2 = yinL;
    }
    else
    {
        temp = (MS_S32)((xin - xinL) * (yinR2 - yinL2)) / (MS_S32)(xinR - xinL);
        out = temp + yinL2;
        if (out < 0)
            out = (-out) | 0x80;
        out2 = out;
    }

    if (showMSG == 1)
    {
        CamOsPrintf("//** y = %u->%u->%u\n", yinL, out2, yinR);
        CamOsPrintf("//******[%s](E)******//\n\n", __FUNCTION__);
    }

    return out2;
}

int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, unsigned char isoind, unsigned char cctind, unsigned char mode)
{
    u16 uVar1;
    u16 uVar2;
    MS_U8 MVar3;
    u8 bVar4;
    u32 uVar5;
    MS_U32 MVar6;
    MS_U8 MVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 *puVar11;
    u32 uVar12;
    u32 uVar13;
    u32 uVar14;
    u32 uVar15;
    u32 uVar16;
    u32 uVar17;
    MI_ISP_OP_TYPE_e MVar18;
    u32 uVar19;
    IQ_HSV_CFG *pIVar20;
    int iVar21;
    int iVar22;
    MS_U8 *pMVar23;
    MS_U8 *pMVar24;
    MS_U8 *pMVar25;
    iq_handle_t *piVar26;
    MS_U8 *pMVar27;
    u32 xin;
    MS_U8 *pMVar28;
    u32 uVar29;
    MS_U8 *pMVar30;
    u32 uVar31;
    u32 local_70;
    u16 local_6c;
    iq_handle_t *local_68;
    MS_U8 *local_64;
    MI_U8 *local_60;
    MI_U16 *local_5c;
    MI_U16 *local_58;
    MI_U16 *local_50;

    uVar14 = (u32)cctind;
    uVar5 = (u32)isoind;
    if (uVar5 == 0)
    {
        uVar29 = 0;
    }
    else
    {
        uVar29 = uVar5 - 1;
    }
    local_70 = (handle->iq_info3a).cct_newLow;
    if (local_70 < uVar14)
    {
        local_70 = uVar14 - 1;
    }
    uVar15 = (handle->iq_info3a).cct_indm[uVar14];
    uVar16 = (handle->iq_info3a).cct_indm[local_70];
    xin = (u32)(handle->iq_api20).IQ_CCM_CCMSat[uVar5];
    bVar4 = (handle->iq_api20).IQ_CCM_CCMSat[uVar29];
    puVar11 = (handle->iq_info3a).GainTbl;
    uVar17 = (handle->iq_info3a).iq_step_now;
    uVar8 = puVar11[uVar5];
    uVar12 = puVar11[uVar29];
    if ((handle->IQAPI20).HSV.bEnable == SS_TRUE)
    {
        MVar18 = (handle->IQAPI20).HSV.enOpType;
        piVar26 = handle;
        local_68 = handle;
        do
        {
            if (MVar18 == SS_OP_TYP_AUTO)
            {
                uVar31 = (u32)(handle->IQAPI20).HSV.stAuto.stParaAPI[uVar5].u8GlobalSat;
                iVar21 = 0;
                do
                {
                    uVar13 = (u32)(((MI_ISP_IQ_HSV_TYPE_t *)(&(local_68->IQAPI20).DPC_CLUSTER + 1))->stAuto). stParaAPI[0].s16HueLut[iVar21];
                    if ((int)uVar13 < -0x40)
                    {
                        uVar13 = 0xffffffc0;
LAB_0009605a:
                        uVar13 = -uVar13 | 0x80;
                    }
                    else
                    {
                        if (0x3f < (int)uVar13)
                        {
                            uVar13 = 0x40;
                        }
                        if ((int)uVar13 < 0) goto LAB_0009605a;
                    }
                    uVar19 = (u32)(((MI_ISP_IQ_HSV_TYPE_t *)(&(local_68->IQAPI20).DPC_CLUSTER + 1))->stAuto). stParaAPI[0].s16HueLut_ForUnitCCM[iVar21];
                    if ((int)uVar19 < -0x40)
                    {
                        uVar19 = 0xffffffc0;
LAB_0009607e:
                        uVar19 = -uVar19 | 0x80;
                    }
                    else
                    {
                        if (0x3f < (int)uVar19)
                        {
                            uVar19 = 0x40;
                        }
                        if ((int)uVar19 < 0) goto LAB_0009607e;
                    }
                    iVar22 = iVar21 + 1;
                    uVar1 = (((MI_ISP_IQ_HSV_TYPE_t *)(&(local_68->IQAPI20).DPC_CLUSTER + 1))->stAuto). stParaAPI[0].u16SatLut[iVar21];
                    uVar2 = (local_68->IQAPI20).HSV.stAuto.stParaAPI[0].u16SatLut_ForUnitCCM[iVar21];
                    (piVar26->iq_api20).IQ_HSV[0].data[iVar21 + 2] = (MS_U8)uVar13;
                    uVar13 = uVar31 * uVar1;
                    uVar9 = uVar31 * uVar2;
                    if ((int)uVar13 < 0x4000)
                    {
                        MVar3 = (MS_U8)((int)uVar13 >> 6);
                    }
                    else
                    {
                        MVar3 = 0xff;
                    }
                    uVar13 = uVar9;
                    if (0x3fff < (int)uVar9)
                    {
                        uVar13 = 0xff;
                    }
                    (piVar26->iq_api20).IQ_HSV[0].data[iVar21 + 0x1a] = MVar3;
                    if ((int)uVar9 < 0x4000)
                    {
                        uVar13 = (int)uVar13 >> 6;
                    }
                    (piVar26->iq_api20).IQ_HSV_UnitCCM[0].data[iVar21 + 2] = (MS_U8)uVar19;
                    (piVar26->iq_api20).IQ_HSV_UnitCCM[0].data[iVar21 + 0x1a] = (MS_U8)uVar13;
                    iVar21 = iVar22;
                } while (iVar22 != 0x18);
            }
            else
            {
                uVar31 = (u32)(handle->IQAPI20).HSV.stManual.stParaAPI.u8GlobalSat;
                local_60 = &(handle->IQAPI20).HSV.stAuto.stParaAPI[0xf].u8GlobalSat;
                local_5c = (MI_U16 *)((handle->IQAPI20).HSV.stManual.stParaAPI.s16HueLut_ForUnitCCM + 0x17);
                local_58 = (MI_U16 *)((handle->IQAPI20).HSV.stManual.stParaAPI.s16HueLut + 0x17);
                local_50 = (handle->IQAPI20).HSV.stManual.stParaAPI.u16SatLut + 0x17;
                iVar21 = 0;
                do
                {
                    local_60 = local_60 + 2;
                    uVar13 = (u32)*(short *)local_60;
                    if ((int)uVar13 < -0x40)
                    {
                        uVar13 = 0xffffffc0;
LAB_0009611e:
                        uVar13 = -uVar13 | 0x80;
                    }
                    else
                    {
                        if (0x3f < (int)uVar13)
                        {
                            uVar13 = 0x40;
                        }
                        if ((int)uVar13 < 0) goto LAB_0009611e;
                    }
                    local_50 = local_50 + 1;
                    uVar19 = (u32)(short)*local_50;
                    if ((int)uVar19 < -0x40)
                    {
                        uVar19 = 0xffffffc0;
LAB_00096142:
                        uVar19 = -uVar19 | 0x80;
                    }
                    else
                    {
                        if (0x3f < (int)uVar19)
                        {
                            uVar19 = 0x40;
                        }
                        if ((int)uVar19 < 0) goto LAB_00096142;
                    }
                    local_58 = local_58 + 1;
                    local_5c = local_5c + 1;
                    uVar9 = uVar31 * *local_58;
                    uVar10 = uVar31 * *local_5c;
                    if ((int)uVar9 < 0x4000)
                    {
                        MVar3 = (MS_U8)((int)uVar9 >> 6);
                    }
                    else
                    {
                        MVar3 = 0xff;
                    }
                    iVar22 = iVar21 + 1;
                    if ((int)uVar10 < 0x4000)
                    {
                        MVar7 = (MS_U8)((int)uVar10 >> 6);
                    }
                    else
                    {
                        MVar7 = 0xff;
                    }
                    (piVar26->iq_api20).IQ_HSV[0].data[iVar21 + 2] = (MS_U8)uVar13;
                    (piVar26->iq_api20).IQ_HSV[0].data[iVar21 + 0x1a] = MVar3;
                    (piVar26->iq_api20).IQ_HSV_UnitCCM[0].data[iVar21 + 2] = (MS_U8)uVar19;
                    (piVar26->iq_api20).IQ_HSV_UnitCCM[0].data[iVar21 + 0x1a] = MVar7;
                    iVar21 = iVar22;
                } while (iVar22 != 0x18);
            }
            piVar26 = (iq_handle_t *)((piVar26->iq).IRISOTbl[3] + 2);
            local_68 = (iq_handle_t *)((local_68->iq).IRISOTbl + 0xc);
        } while (piVar26 != (iq_handle_t *)((handle->iq).IQ_BNR[2].data + 0x2c));
    }
    if (mode == 3)
    {
        if (uVar5 != uVar29)
        {
            uVar5 = ((u32)((uVar8 - uVar17) * (xin - bVar4)) / (u32)(uVar8 - uVar12));
            xin = xin - uVar5 & 0xff;
            if (99 < xin)
            {
                xin = 100;
            }
        }
        local_6c = (u16)cctind;
        iVar21 = (int)(short)local_6c;
        pMVar27 = (handle->iq_api20).IQ_HSV_UnitCCM[iVar21].data + 2;
        pMVar24 = (handle->iq_api20).IQ_HSV_UnitCCM[iVar21].data + 0x1a;
        pMVar25 = (handle->iq_api20).IQ_HSV_UnitCCM[local_70].data + 2;
        pMVar23 = (handle->iq_api20).IQ_HSV_UnitCCM[local_70].data + 0x1a;
        local_50 = NULL;
        pMVar28 = (handle->iq_api20).IQ_HSV[local_70].data + 0x1a;
        pMVar30 = (handle->iq_api20).IQ_HSV[iVar21].data + 2;
        local_68 = (iq_handle_t *)((handle->iq_api20).IQ_HSV[iVar21].data + 0x1a);
        local_64 = (handle->iq_api20).IQ_HSV[local_70].data + 2;
        do
        {
            if (xin == 100)
            {
                *(u8 *)((char *)&local_5c + 0) = *pMVar30;
                bVar4 = *pMVar28;
                *(u8 *)((char *)&local_60 + 0) = *local_64;
                *(u8 *)((char *)&local_58 + 0) = *(u8 *)local_68;
            }
            else if (xin == 0)
            {
                *(u8 *)((char *)&local_5c + 0) = *pMVar27;
                bVar4 = *pMVar23;
                *(u8 *)((char *)&local_60 + 0) = *pMVar25;
                *(u8 *)((char *)&local_58 + 0) = *pMVar24;
            }
            else
            {
                uVar5 = IQ_HSV_hue_inter(0,1,xin,0,100,(u32)*pMVar27,(u32)*pMVar30);
                *(u8 *)((char *)&local_5c + 0) = (u8)uVar5;
                uVar5 = IQ_HSV_hue_inter(0,1,xin,0,100,(u32)*pMVar25,(u32)*local_64);
                *(u8 *)((char *)&local_60 + 0) = (u8)uVar5;
                MVar6 = IQ_para_inter(0,1,xin,0,100,(u32)*pMVar24,(u32)*(u8 *)local_68);
                *(u8 *)((char *)&local_58 + 0) = (u8)MVar6;
                MVar6 = IQ_para_inter(0,1,xin,0,100,(u32)*pMVar23,(u32)*pMVar28);
                bVar4 = (u8)MVar6;
            }
            pMVar27 = pMVar27 + 1;
            pMVar25 = pMVar25 + 1;
            pMVar24 = pMVar24 + 1;
            pMVar23 = pMVar23 + 1;
            *pMVar30 = (u8)local_5c;
            *local_64 = (u8)local_60;
            *(u8 *)local_68 = (u8)local_58;
            *pMVar28 = bVar4;
            local_50 = (MI_U16 *)((int)local_50 + 1);
            pMVar28 = pMVar28 + 1;
            pMVar30 = pMVar30 + 1;
            local_68 = (iq_handle_t *)((int)local_68 + 1);
            local_64 = local_64 + 1;
        } while (local_50 != (MI_U16 *)0x18);
        pInter->paraL = (handle->iq_api20).IQ_HSV + local_70;
        pIVar20 = (handle->iq_api20).IQ_HSV + uVar14;
    }
    else
    {
        pInter->paraL = (handle->iq).IQ_HSV + uVar16;
        pIVar20 = (handle->iq).IQ_HSV + uVar15;
    }
    pInter->paraR = pIVar20;
    pInter->CctArr[0] = (handle->iq_info3a).cct_thr[local_70];
    pInter->CctArr[1] = (handle->iq_info3a).cct_smo;
    pInter->CctArr[2] = (handle->iq_info3a).cct_thr[uVar14];
    pInter->GainArr[0] = uVar12;
    pInter->GainArr[1] = uVar17;
    pInter->GainArr[2] = uVar8;
    pInter->isoind = isoind;
    return 0;
}

int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, unsigned char *doInter, IQ_HSV_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
{
    int ItemS = DBG_IQ_HSV_START + 1;
    int ItemNo = IQ_NUM(HSV);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U32 gL;
    MS_U32 g;
    MS_U32 gR;
    iq_cfg_info info;

    gL = pInter->CctArr[0];
    g = pInter->CctArr[1];
    gR = pInter->CctArr[2];

    for (k = 0; k < ItemNo; k++)
    {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
        for (j = 0; j < info.col; j++)
        {
            type = IQ_PARAMETER_TYPE(info.type);
            offset = type * j + iq_HSV_offset[k];
            if (type == 2)
                *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U16 *)(pInter->paraL->data + offset), *(MS_U16 *)(pInter->paraR->data + offset));
            else if (k == IQ_IDX(HSV, DBG_IQ_HSV_HUE))
                para->data[offset] = IQ_HSV_hue_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, pInter->paraL->data[offset], pInter->paraR->data[offset]);
            else
                para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, pInter->paraL->data[offset], pInter->paraR->data[offset]);
        }
    }

    return 0;
}

int IQ_SET_HSV(iq_handle_t *handle, unsigned char isoind, unsigned char cctind, unsigned char mode)
{
    int iVar1;
    u32 uVar2;
    IQ_HSV_CFG *para;
    u16 *puVar3;
    INTERPA_HSV_t Inter;

    if (mode == 4)
    {
        iVar1 = -1;
    }
    else
    {
        if (mode == 1)
        {
            iVar1 = 0x2c2;
            puVar3 = iq_HSV_offset;
            do
            {
                IQ_Get_cfgdata(handle->IqDbgBuf,iVar1,handle->pCfgdata,(handle->iq).IQ_HSV[0].data + *puVar3 ,0x34);
                iVar1 = iVar1 + 1;
                puVar3 = puVar3 + 1;
            } while (iVar1 != 0x2c5);
            cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_HSV,NULL,(iq_cfg_info *)&Inter);
            uVar2 = (u32)(Inter.paraL[-1].data + 0x33) & 0xff;
            if (uVar2 != 3)
            {
                CamOsPrintf("[%s] ITP size mismatch!! ENU ID = %d, ITP size = %d, IP size = %d \n", __FUNCTION__,0x19,uVar2,3);
            }
            handle->doIPInterp[0x2c1] = IQ_OFF;
            handle->doIPInterp[0x2c2] = IQ_OFF;
            handle->doIPInterp[0x2c3] = IQ_OFF;
            handle->doIPInterp[0x2c4] = IQ_OFF;
            handle->doIPInterp[0x2c5] = IQ_OFF;
            if ((handle->iq_interp).interEn.data[0x168] == 1)
            {
                handle->doIPInterp[0x2c2] = (u32)(handle->iq_interp).interEn.data[0x169];
                handle->doIPInterp[0x2c3] = (u32)(handle->iq_interp).interEn.data[0x16a];
                handle->doIPInterp[0x2c4] = (u32)(handle->iq_interp).interEn.data[0x16b];
            }
        }
        IQ_INTERPA_HSV(handle,&Inter,isoind,cctind,mode);
        para = &(handle->iq_sub).IQ_HSV;
        IQ_DOINTER_HSV(handle,&Inter,(handle->iq_interp).interEn.data + 0x168,para,handle->IqDbgBuf);
        IspRegSetHSV(handle,para);
        iVar1 = 0;
    }
    return iVar1;
}

int IQ_SET_INIT(iq_handle_t *handle, unsigned char mode)
{
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_IQINFO);

    (void)parashow;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        IQ_PARSE_PARA(INIT)
    }

    IspRegSetINIT(handle);

    return 0;
}

int IQ_PARSE_ITP(iq_handle_t *handle, unsigned char mode)
{
    int i;

    for (i = 0; i < IQ_NUM(ITP); i++)
        IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_ITP_START + 1 + i, handle->pCfgdata, handle->iq_interp.interEn.data + iq_ITP_offset[i], sizeof(IQ_ITP_CFG));

    return 0;
}

int IQ_SET_ITP(iq_handle_t *handle, unsigned char mode)
{
    unsigned int i;
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_ITP);
    int retParse;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        retParse = IQ_PARSE_ITP(handle, mode);
        (void)retParse;
    }

    handle->iq_interp.inter3a = 0;
    handle->iq_interp.inter3a_step = 194;
    for (i = 0; i < IQ_NUM(ITP); i++)
        handle->iq_interp.inter3a += handle->iq_interp.interEn.data[iq_ITP_offset[i]];

    IQ_ITP(handle, CCM)[0] = 1;
    IQ_ITP(handle, CCM)[DBG_IQ_CCM_COEFF - DBG_IQ_CCM_START] = 1;

    if (parashow)
    {
        CamOsPrintf("[%s] CCM COEF is forced to do interpolation!!!\n", __FUNCTION__);
    }

    return 0;
}

inline int IQ_Patch_DECOMP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_BNR(iq_handle_t *handle)
{
    MS_U8 u8NRLumaRatio;

    u8NRLumaRatio = IQ_DOINTER_TEMP(handle,
                                    handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRLumaRatio,
                                    handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRLumaRatio,
                                    handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRLumaRatio);

    IQ_U8(handle->iq_sub.IQ_BNR, BNR, DBG_IQ_BNR_FILTER_STR)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_BNR, BNR, DBG_IQ_BNR_FILTER_STR)[0] * u8NRLumaRatio / 50, 63);

    return 0;
}

void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind)
{
    MS_U16 MVar1;
    u16 uVar2;
    u16 uVar3;
    MS_U32 MVar4;
    MS_U32 MVar5;
    IQNoiseEst_t *pIVar6;
    MS_U8 *pMVar7;
    u32 uVar8;
    MS_U32 *pMVar9;
    int iVar10;

    MS_U8 (*paMVar11) [16];
    int iVar12;
    MS_U8 (*paMVar13) [16];
    int iVar14;
    MS_U8 *pMVar15;
    u32 uVar16;
    u32 local_4c;
    MS_U8 *local_44;
    MS_U8 *local_40;
    MS_U8 *local_3c;
    MS_U8 *local_38;
    MS_U8 *local_34;
    if (isoind == 0)
    {
        iVar12 = 0;
    }
    else
    {
        iVar12 = isoind + -1;
    }
    if (id == 0)
    {
        pIVar6 = handle->IqInput->pNE0;
        if (handle->IqInput->nMode == IQ_MODE_HDR)
        {
            local_44 = (handle->iq_sub).IQ_NR3D.data + 0xda;
            local_40 = (handle->iq_sub).IQ_NR3D.data + 0xf2;
            local_3c = (handle->iq_sub).IQ_NR3D.data + 0x10a;
            local_38 = (handle->iq_sub).IQ_NR3D.data + 0x122;
            local_34 = (handle->iq_sub).IQ_NR3D.data + 0x13a;
            pMVar7 = (handle->iq_sub).IQ_NR3D.data + 0x152;
        }
        else
        {
            local_44 = (handle->iq_sub).IQ_NR3D.data + 0x4a;
            local_40 = (handle->iq_sub).IQ_NR3D.data + 0x62;
            local_3c = (handle->iq_sub).IQ_NR3D.data + 0x7a;
            local_38 = (handle->iq_sub).IQ_NR3D.data + 0x92;
            local_34 = (handle->iq_sub).IQ_NR3D.data + 0xaa;
            pMVar7 = (handle->iq_sub).IQ_NR3D.data + 0xc2;
        }
        MVar1 = pIVar6->dummy0;
        if (MVar1 == 0xdb01)
        {
            uVar2 = pIVar6->dummy1;
            uVar16 = (u32)(uVar2 >> 8);
            local_4c = (u32)(u8)uVar2;
        }
        else
        {
            uVar16 = (u32)*(u16 *)((handle->iq_sub).IQ_NR3D.data + 0x16a);
            local_4c = (u32)*(u16 *)((handle->iq_sub).IQ_NR3D.data + 0x16c);
            if (MVar1 == 0xdb02)
            {
                CamOsPrintf("[%s] k1:%d, k2:%d\n",__FUNCTION__,uVar16,local_4c);
            }
        }
        iVar14 = 0;
        paMVar11 = (handle->ne0).cal_motion_gain + isoind;
        paMVar13 = (handle->ne0).cal_motion_gain + iVar12;
        pMVar15 = (handle->iq_sub).IQ_NR3D.data + 0x16c;
        do
        {
            pMVar9 = (handle->iq_info3a).GainTbl;
            MVar4 = IQ_para_inter(0,1,(handle->iq_info3a).iq_step_now,pMVar9[iVar12],pMVar9[isoind], (u32)paMVar13[0x10][0],(u32)paMVar11[0x10][0]);
            pMVar9 = (handle->iq_info3a).GainTbl;
            MVar5 = IQ_para_inter(0,1,(handle->iq_info3a).iq_step_now,pMVar9[iVar12],pMVar9[isoind], (u32)(*paMVar13)[0],(u32)(*paMVar11)[0]);
            iVar10 = uVar16 * (MVar4 & 0xff);
            uVar8 = iVar10 * (u32)*(u16 *)(local_44 + iVar14 * 2) >> 0xb;
            if (0x3ffe < uVar8)
            {
                uVar8 = 0x3fff;
            }
            *(short *)(pMVar15 + 2) = (short)uVar8;
            uVar8 = iVar10 * (u32)*(u16 *)(local_40 + iVar14 * 2) >> 0xb;
            if (0x3ffe < uVar8)
            {
                uVar8 = 0x3fff;
            }
            *(short *)(pMVar15 + 0x1a) = (short)uVar8;
            uVar8 = (u32)*(u16 *)(local_3c + iVar14 * 2) * iVar10 >> 0xb;
            if (0x3ffe < uVar8)
            {
                uVar8 = 0x3fff;
            }
            *(short *)(pMVar15 + 0x32) = (short)uVar8;
            iVar10 = local_4c * (MVar5 & 0xff);
            uVar8 = iVar10 * (u32)*(u16 *)(local_38 + iVar14 * 2) >> 0xb;
            if (uVar8 < 0x1001)
            {
                if (uVar8 == 0)
                {
                    uVar8 = 1;
                }
                uVar3 = ((0x1000) / (uVar8));
            }
            else
            {
                uVar3 = 1;
            }
            *(u16 *)(pMVar15 + 0x4a) = uVar3;
            uVar8 = iVar10 * (u32)*(u16 *)(local_34 + iVar14 * 2) >> 0xb;
            if (uVar8 < 0x1001)
            {
                if (uVar8 == 0)
                {
                    uVar8 = 1;
                }
                uVar3 = ((0x1000) / (uVar8));
            }
            else
            {
                uVar3 = 1;
            }
            *(u16 *)(pMVar15 + 0x62) = uVar3;
            uVar8 = iVar10 * (u32)*(u16 *)(pMVar7 + iVar14 * 2) >> 0xb;
            if (uVar8 < 0x1001)
            {
                if (uVar8 == 0)
                {
                    uVar8 = 1;
                }
                uVar3 = ((0x1000) / (uVar8));
            }
            else
            {
                uVar3 = 1;
            }
            iVar14 = iVar14 + 1;
            *(u16 *)(pMVar15 + 0x7a) = uVar3;
            paMVar11 = (MS_U8 (*) [16])(*paMVar11 + 1);
            paMVar13 = (MS_U8 (*) [16])(*paMVar13 + 1);
            pMVar15 = pMVar15 + 2;
        } while (iVar14 != 0xc);
    }
}

int IQ_Patch_NR3D_bAEAccControlMdThGain(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IQAPI20.DUMMY.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
        {
            MS_U8 indL = (isoind == 0) ? 0 : isoind - 1;

            if (handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3] == -1)
            {
                return 0;
            }

            hal_IQ_Set_ALL(handle, ENU_NR3D, isoind, handle->doIPMode[ENU_NR3D]);
        }
        else
        {
            if (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3] == -1)
            {
                return 0;
            }

            hal_IQ_Set_ALL(handle, ENU_NR3D, isoind, handle->doIPMode[ENU_NR3D]);
        }
    }

    return 0;
}

int IQ_Patch_NR3D_AEAccControlMdThGain(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    static MS_U8 AE_Acc_Pre[1024];
    MS_U8 AEDiff_Max;
    MS_U8 AEDiff_Th;
    MS_U8 MdTh_Ratio;
    MS_U8 MdGain_Ratio;
    MS_U8 LogEn;
    MS_U16 i;

    AEDiff_Max = 0;

    if (handle->IqInput->tAvgs != NULL)
    {
        for (i = 0; i < 1024; i++)
        {
            if (AE_Acc_Pre[i] >= handle->IqInput->tAvgs[i].y)
                AEDiff_Max = IQ_MAX(AE_Acc_Pre[i] - handle->IqInput->tAvgs[i].y, AEDiff_Max);
            else
                AEDiff_Max = IQ_MAX(handle->IqInput->tAvgs[i].y - AE_Acc_Pre[i], AEDiff_Max);

            AE_Acc_Pre[i] = handle->IqInput->tAvgs[i].y;
        }
    }

    if (handle->IQAPI20.DUMMY.bEnable != SS_TRUE)
        return 0;

    if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
    {
        MS_U8 indL = (isoind == 0) ? 0 : isoind - 1;
        MS_U32 gL, g, gR;

        if (handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3] == -1)
        {
            return 0;
        }

        gL = handle->iq_info3a.GainTbl[indL];
        g = handle->iq_info3a.iq_step_now;
        gR = handle->iq_info3a.GainTbl[isoind];

        AEDiff_Th = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0]);
        MdTh_Ratio = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1]);
        MdGain_Ratio = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2]);
        LogEn = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3]);
    }
    else
    {
        if (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3] == -1)
        {
            return 0;
        }

        AEDiff_Th = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0];
        MdTh_Ratio = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1];
        MdGain_Ratio = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2];
        LogEn = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3];
    }

    if (AEDiff_Max < AEDiff_Th)
    {
        IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] = IQ_MIN((IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] * MdTh_Ratio) >> 6, 255);
        IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] = IQ_MIN((IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] * MdGain_Ratio) >> 6, 10230);
    }

    if (LogEn)
    {
        CamOsPrintf("[AE Acc] AEDiff_Max = %d \n", AEDiff_Max);
        CamOsPrintf("[API] AEDiff_Th = %d, MdTh_Ratio = %d, MdGain_Ratio = %d, LogEn = %d \n", AEDiff_Th, MdTh_Ratio, MdGain_Ratio, LogEn > 0);
        CamOsPrintf("[Final] MdTh = %d, MdGain = %d \n", IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0], IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0]);
    }

    return 0;
}

int IQ_Patch_NR3D(iq_handle_t *handle)
{
    MS_U32 MVar1;
    MS_U32 MVar2;
    u32 uVar3;
    u32 uVar5;
    u32 uVar7;

    uVar7 = (handle->iq_info3a).iq_ind_now;
    IQ_Patch_NR3D_AEAccControlMdThGain(handle);
    MVar1 = IQ_DOINTER_TEMP(handle,(u32)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NR3DRatio[0], (u32)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NR3DRatio[0], (u32)(handle->IQAPI20).TEMP.stManual.stParaAPI.u8NR3DRatio[0]);
    MVar2 = IQ_DOINTER_TEMP(handle,(u32)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NR3DRatio[1], (u32)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NR3DRatio[1], (u32)(handle->IQAPI20).TEMP.stManual.stParaAPI.u8NR3DRatio[1]);
    uVar3 = (u32)(handle->iq_sub).IQ_NR3D.data[0x16a] * (MVar1 & 0xff);
    (handle->iq_sub).IQ_NR3D.data[0x16a] = ((int)uVar3 < 0x3200) ? (int)uVar3 / 50 : 0xff;
    uVar5 = (MVar2 & 0xff) * (u32)*(u16 *)((handle->iq_sub).IQ_NR3D.data + 0x16c);
    *(u16 *)((handle->iq_sub).IQ_NR3D.data + 0x16c) = (uVar5 < 0x7ce3e) ? uVar5 / 50 : 0x27f6;
    IQ_Patch_NR3D_calc_motion_th_gain(handle,0,uVar7 & 0xff);
    return 0;
}

int IQ_Patch_NR3D_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_OBC(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;

    s16ObcOffset = IQ_DOINTER_TEMP(handle,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset);

    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_R_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_R_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GR_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GR_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GB_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GB_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_B_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_B_OFST)[0] + s16ObcOffset, 0, 0xffff);

    return 0;
}

int IQ_Patch_OBC_P1(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;

    s16ObcOffset = IQ_DOINTER_TEMP(handle,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset);

    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] + s16ObcOffset, 0, 0xffff);

    return 0;
}

int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_LSC(iq_handle_t *handle)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct;
    MS_U8 GRatioByCct;
    MS_U8 BRatioByCct;
    MS_U16 RRatioTotal;
    MS_U16 GRatioTotal;
    MS_U16 BRatioTotal;
    INTP_LUT_IQ tbl;

    if (handle->IQAPI20.LSC_CTRL.bEnable == SS_TRUE)
    {
        memcpy(&tbl, &handle->IQAPI20.LSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);

        RRatioByCct = handle->IQAPI20.LSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.LSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.LSC_CTRL.u8BRatioByCct[cct_alsc];

        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;

        for (i = 0; i < 32; i++)
        {
            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] = (RRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] + 64) >> 7;

            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] = (GRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] + 64) >> 7;

            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] = (BRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] + 64) >> 7;
        }
    }

    return 0;
}

int IQ_Patch_LSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ALSC(iq_handle_t *handle)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct;
    MS_U8 GRatioByCct;
    MS_U8 BRatioByCct;
    MS_U16 RRatioTotal;
    MS_U16 GRatioTotal;
    MS_U16 BRatioTotal;
    MS_U16 RGainOri;
    MS_U16 GGainOri;
    MS_U16 BGainOri;
    MS_U16 MinRGBGain;
    MS_U16 RMin;
    MS_U16 GMin;
    MS_U16 BMin;
    INTP_LUT_IQ tbl;

    handle->uALSCTblW = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_WIDTH_M1)[0] + 1;
    handle->uALSCTblH = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_HEIGHT_M1)[0] + 1;

    if (handle->IQAPI20.ALSC_CTRL.bEnable == SS_TRUE)
    {
        memcpy(&tbl, &handle->IQAPI20.ALSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);

        RRatioByCct = handle->IQAPI20.ALSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.ALSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.ALSC_CTRL.u8BRatioByCct[cct_alsc];

        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;

        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
        {
            RGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i];
            GGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i];
            BGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i];

            MinRGBGain = IQ_MIN(IQ_MIN(RGainOri, GGainOri), BGainOri);

            RMin = (MinRGBGain - 1024) * RGainOri / MinRGBGain + 1024;
            GMin = (MinRGBGain - 1024) * GGainOri / MinRGBGain + 1024;
            BMin = (MinRGBGain - 1024) * BGainOri / MinRGBGain + 1024;

            IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = RMin + ((RRatioTotal * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] - RMin) + 64) >> 7);
            IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = GMin + ((GRatioTotal * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] - GMin) + 64) >> 7);
            IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = BMin + ((BRatioTotal * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] - BMin) + 64) >> 7);
        }
    }

    return 0;
}

int IQ_Patch_ALSC_P1(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_HDR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GAMA_16to12(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DPC(iq_handle_t *handle)
{
    MS_U8 u8DynamicDPRatio;

    u8DynamicDPRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8DynamicDPRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8DynamicDPRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8DynamicDPRatio);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_R)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_R)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GR)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GR)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GB)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GB)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_B)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_B)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    return 0;
}

int IQ_Patch_GE(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ANTICT(iq_handle_t *handle)
{
    MS_U8 u8CrosstalkRatio;

    u8CrosstalkRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8CrosstalkRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8CrosstalkRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8CrosstalkRatio);

    IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0] = IQ_CLIP(31 - (31 - IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0]) * u8CrosstalkRatio / 50, 0, 31);

    return 0;
}

int IQ_Patch_RGBIR(iq_handle_t *handle)
{
    if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG && IQ_U8(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_EN)[0] != 0)
    {
        memset(IQ_PTR(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_OFT_R_RATIO_BY_Y), 0, 36);
    }

    return 0;
}

int IQ_Patch_WDRLOC_SyncGamma(iq_handle_t *handle)
{
    u8 uVar1;
    INTP_LUT_IQ_P strLUT;
    INTP_LUT_IQ_P strLUT_00;
    MS_S32 MVar2;
    MS_U8 *pMVar3;
    int iVar4;
    MS_U8 *pMVar5;
    MS_U8 *pMVar6;
    INTP_LUT_IQ_P WDRLOC_LINEAR_C_Curve;

    if ((handle->IQAPI20).WDR.bEnable == SS_TRUE)
    {
        if ((handle->IQAPI20).WDR.enOpType == SS_OP_TYP_AUTO)
        {
            uVar1 = (u8) (((MI_ISP_IQ_WDR_TYPE_t *)(&(handle->IQAPI20).HSV + 1))->stAuto).stParaAPI [(handle->iq_info3a).iq_ind_now].bGammaSyncEn;
        }
        else
        {
            uVar1 = (u8)(handle->IQAPI20).WDR.stManual.stParaAPI.bGammaSyncEn;
        }
        if (uVar1 == SS_TRUE)
        {
            pMVar5 = (handle->iq_sub).IQ_GAMA_C2A_ISP.data + 0x202;
            iVar4 = 0;
            pMVar3 = (handle->iq).IQ_WDRLOC[0].data + 0x34;
            pMVar6 = (handle->iq_sub).IQ_WDRLOC.data + 0x4b8;
            do
            {
                strLUT.u2NumOfPoints = 0x100;
                strLUT.u16Y = (MS_U16 *)pMVar3;
                strLUT.u16X = (MS_U16 *)pMVar5;
                *(short *)(pMVar6 + 2) = *(short *)(pMVar5 + iVar4 * 8) << 2;
                MVar2 = Interp_LUT_IQ_P(strLUT,iVar4 << 4);
                iVar4 = iVar4 + 2;
                *(short *)(pMVar6 + -0x40) = (short)(MVar2 << 4);
                pMVar6 = pMVar6 + 2;
            } while (iVar4 != 0x40);
            strLUT_00.u2NumOfPoints = 0x100;
            strLUT_00.u16Y = (MS_U16 *)pMVar3;
            strLUT_00.u16X = (MS_U16 *)pMVar5;
            *(short *)((handle->iq_sub).IQ_WDRLOC.data + 0x4fa) = *(short *)((handle->iq_sub).IQ_GAMA_C2A_ISP.data + 0x400) << 2;
            MVar2 = Interp_LUT_IQ_P(strLUT_00,0x3fc);
            *(short *)((handle->iq_sub).IQ_WDRLOC.data + 0x4b8) = (short)(MVar2 << 4);
        }
    }
    return 0;
}

int IQ_Patch_WDRLOC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;

    if ((handle->IqInput->nMode == IQ_MODE_HDR) && (handle->doIPMode[0x14] != IQ_OP_API20))
    {
        (handle->iq_sub).IQ_WDRLOC.data[0] = 1;
        memcpy((handle->iq_sub).IQ_WDRLOC.data + 0x234,(handle->iq).IQ_WDRLOC[0xc].data + 0x234,0x200);
    }
    IQ_Patch_WDRLOC_SyncGamma(handle);
    if (*(short *)((handle->iq_sub).IQ_WDRLOC.data + 0x478) == 0)
    {
        (handle->iq_sub).IQ_WDRLOC.data[0x478] = 1;
        (handle->iq_sub).IQ_WDRLOC.data[0x479] = 0;
    }
    if (*(short *)((handle->iq_sub).IQ_WDRLOC.data + 0x4ba) == 0)
    {
        (handle->iq_sub).IQ_WDRLOC.data[0x4ba] = 1;
        (handle->iq_sub).IQ_WDRLOC.data[0x4bb] = 0;
    }
    memcpy((handle->IspRegShd->Shd).tbl_wdr,(handle->iq_sub).IQ_WDRLOC.data + 0x4ba,0x42);
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        pMVar1 = (handle->iq_sub).IQ_WDRLOC.data + 0x1ee;
    }
    else
    {
        pMVar1 = (handle->iq_sub).IQ_RGBIR.data + 0x2a;
    }
    memcpy((handle->IspRegShd->Shd).tbl_wdr + 99,pMVar1 + 0x46,0x200);
    memcpy((handle->IspRegShd->Shd).tbl_wdr + 0x263,(handle->iq_sub).IQ_WDRLOC.data + 0x436,0x42);
    memcpy((handle->IspRegShd->Shd).tbl_wdr + 0x2a5,(handle->iq_sub).IQ_WDRLOC.data + 0x478,0x42);
    return 0;
}

int IQ_Patch_SpikeNR(iq_handle_t *handle)
{
    MS_U8 u8NRDeSpikeRatio;

    u8NRDeSpikeRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRDeSpikeRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRDeSpikeRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRDeSpikeRatio);

    IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] * u8NRDeSpikeRatio / 50, 15);

    return 0;
}

inline int IQ_Patch_SDC(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_DM(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_R2Y(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_NLM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_XNR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YEE(iq_handle_t *handle)
{
    u8 u8SharpnessRatio[2] = {0x32, 0};
    u8 i;
    u32 uVal;

    for (i = 0; i < 2; i++)
    {
        u8SharpnessRatio[i] = IQ_DOINTER_TEMP(handle, (&handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRLumaRatio)[i + 1],
                                              (&handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRLumaRatio)[i + 1],
                                              (&handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRLumaRatio)[i + 1]);
    }

    uVal = u8SharpnessRatio[0] * *(u16 *)(handle->iq_sub.IQ_YEE.data + 0x92);
    *(u16 *)(handle->iq_sub.IQ_YEE.data + 0x92) = (uVal > 0xc7ff) ? 0x3ff : (int)uVal / 0x32;
    uVal = u8SharpnessRatio[1] * *(u16 *)(handle->iq_sub.IQ_YEE.data + 0x94);
    *(u16 *)(handle->iq_sub.IQ_YEE.data + 0x94) = (uVal > 0xc7ff) ? 0x3ff : (int)uVal / 0x32;

    return 0;
}


inline int IQ_Patch_SIIR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ACLUT(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_PFC(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GNR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_UVM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRGBL(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_ADJUV(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_MXNR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_YUVGAMA(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YCUVM10(iq_handle_t *handle)
{
    MS_U8 u8SaturationRatio;

    u8SaturationRatio = IQ_DOINTER_TEMP(handle,
                                        handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8SaturationRatio,
                                        handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8SaturationRatio,
                                        handle->IQAPI20.TEMP.stManual.stParaAPI.u8SaturationRatio);

    IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] * u8SaturationRatio / 50, 127);

    IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] * u8SaturationRatio / 50, 127);

    if (handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 1;
    }

    return 0;
}

inline int IQ_Patch_COLORTRANS(iq_handle_t *handle)
{
    return 0;
}

#define IQ_IP_ITP_PRINT(BLK) \
    { \
        int i; \
        for (i = 0; i < IQ_NUM(BLK); i++) \
            if (IQ_Debug_Print_Flag) \
                CamOsPrintf("%s: %d \n", name##BLK[i], handle->doIPInterp[DBG_IQ_##BLK##_START + 1 + i]); \
    }

#define IQ_IP_SET_OFF(BLK, str) \
    IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
    handle->doIPEn[ENU_##BLK] = IQ_OFF; \
    if (IQ_Debug_Print_Flag) \
        CamOsPrintf("%s %s \n", str, name_IP[ENU_##BLK]);

#define IQ_IP_RESET(BLK) \
    if (handle->doIPEn[ENU_##BLK] == IQ_OFF) \
    { \
        handle->doIPEn[ENU_##BLK] = IQ_ON; \
        handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ENU_##BLK); \
    } \
    if (IQ_Debug_Print_Flag) \
        CamOsPrintf("Reset %s \n", name_IP[ENU_##BLK]);

int IQ_IP_ITP_EnGet_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID)
{
    int iVar1;

    switch(ENU_ID)
    {
        case 0:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameDECOMP[iVar1],handle->doIPInterp[iVar1 + 0x154]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x11);
        break;
        case 1:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameBNR[iVar1],handle->doIPInterp[iVar1 + 0x167]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 10);
        break;
        case 2:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameNR3D[iVar1],handle->doIPInterp[iVar1 + 0x173]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x36);
        break;
        case 6:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameOBC[iVar1],handle->doIPInterp[iVar1 + 0x1ab]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 10);
        break;
        case '\a':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameOBC_P1[iVar1],handle->doIPInterp[iVar1 + 0x1b7]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 10);
        break;
        case '\n':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameLSC[iVar1],handle->doIPInterp[iVar1 + 0x1c3]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 9);
        break;
        case '\f':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameALSC[iVar1],handle->doIPInterp[iVar1 + 0x1ce]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x10);
        break;
        case 14:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameHDR[iVar1],handle->doIPInterp[iVar1 + 0x1e0]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x43);
        break;
        case 15:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameGAMA_16to12[iVar1],handle->doIPInterp[iVar1 + 0x225]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 5);
        break;
        case 16:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameDPC[iVar1],handle->doIPInterp[iVar1 + 0x22c]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x28);
        break;
        case 18:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameANTICT[iVar1],handle->doIPInterp[iVar1 + 0x256]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 8);
        break;
        case 19:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameRGBIR[iVar1],handle->doIPInterp[iVar1 + 0x260]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0xc);
        break;
        case 20:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameWDRLOC[iVar1],handle->doIPInterp[iVar1 + 0x26e]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x20);
        break;
        case 21:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameSpikeNR[iVar1],handle->doIPInterp[iVar1 + 0x290]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0xf);
        break;
        case 22:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameSDC[iVar1],handle->doIPInterp[iVar1 + 0x2a1]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 7);
        break;
        case 23:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameDM[iVar1],handle->doIPInterp[iVar1 + 0x2aa]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0xe);
        break;
        case 24:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameCCM[iVar1],handle->doIPInterp[iVar1 + 0x2ba]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 6);
        break;
        case 25:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameHSV[iVar1],handle->doIPInterp[iVar1 + 0x2c2]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 3);
        break;
        case 26:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameGAMA_C2A_ISP[iVar1],handle->doIPInterp[iVar1 + 0x2c7]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 6);
        break;
        case 27:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameR2Y[iVar1],handle->doIPInterp[iVar1 + 0x2cf]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 3);
        break;
        case 30:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameYEE[iVar1],handle->doIPInterp[iVar1 + 0x2d4]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x41);
        break;
        case 31:
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameSIIR[iVar1],handle->doIPInterp[iVar1 + 0x317]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0xf);
        break;
        case '!':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",namePFC[iVar1],handle->doIPInterp[iVar1 + 0x328]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x1f);
        break;
        case '\"':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameGNR[iVar1],handle->doIPInterp[iVar1 + 0x349]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x12);
        break;
        case '#':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameUVM[iVar1],handle->doIPInterp[iVar1 + 0x35d]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 3);
        break;
        case '%':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameADJUV[iVar1],handle->doIPInterp[iVar1 + 0x362]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 0x11);
        break;
        case '&':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameMXNR[iVar1],handle->doIPInterp[iVar1 + 0x375]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 7);
        break;
        case '\'':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameYUVGAMA[iVar1],handle->doIPInterp[iVar1 + 0x37e]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 9);
        break;
        case '(':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameYCUVM10[iVar1],handle->doIPInterp[iVar1 + 0x389]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 5);
        break;
        case ')':
        iVar1 = 0;
        do
        {
            if (IQ_Debug_Print_Flag != 0)
            {
                CamOsPrintf("%s: %d \n",nameCOLORTRANS[iVar1],handle->doIPInterp[iVar1 + 0x390]);
            }
            iVar1 = iVar1 + 1;
        } while (iVar1 != 7);
    }
    return 0;
}

int IQ_IP_Bypass_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID)
{
    char (*pacVar1) [15];
    switch(ENU_ID)
    {
        case 0:
        (handle->iq_sub).IQ_DECOMP.data[0] = 0;
        IspRegSetDECOMP(handle,&(handle->iq_sub).IQ_DECOMP);
        handle->doIPEn[0] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP;
        break;
        case 1:
        (handle->iq_sub).IQ_BNR.data[0] = 0;
        IspRegSetBNR(handle,&(handle->iq_sub).IQ_BNR);
        handle->doIPEn[1] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 1;
        break;
        case 2:
        (handle->iq_sub).IQ_NR3D.data[0x10] = 0;
        (handle->iq_sub).IQ_NR3D.data[0x12] = 0;
        IspRegSetNR3D(handle,&(handle->iq_sub).IQ_NR3D);
        handle->doIPEn[2] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 2;
        break;
        default:
        goto LAB_000a45ee;
        case 6:
        (handle->iq_sub).IQ_OBC.data[0] = 0;
        IspRegSetOBC(handle,&(handle->iq_sub).IQ_OBC);
        handle->doIPEn[6] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 6;
        break;
        case '\a':
        (handle->iq_sub).IQ_OBC_P1.data[0] = 0;
        IspRegSetOBC_P1(handle,&(handle->iq_sub).IQ_OBC_P1);
        handle->doIPEn[7] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 7;
        break;
        case '\n':
        (handle->iq_sub).IQ_LSC.data[0] = 0;
        IspRegSetLSC(handle,&(handle->iq_sub).IQ_LSC);
        handle->doIPEn[10] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 10;
        break;
        case '\f':
        (handle->iq_sub).IQ_ALSC.data[0] = 0;
        IspRegSetALSC(handle,&(handle->iq_sub).IQ_ALSC);
        handle->doIPEn[0xc] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 12;
        break;
        case 15:
        (handle->iq_sub).IQ_GAMA_16to12.data[0] = 0;
        IspRegSetGAMA_16to12(handle,&(handle->iq_sub).IQ_GAMA_16to12);
        handle->doIPEn[0xf] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 15;
        break;
        case 16:
        (handle->iq_sub).IQ_DPC.data[0] = 0;
        IspRegSetDPC(handle,&(handle->iq_sub).IQ_DPC);
        handle->doIPEn[0x10] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 16;
        break;
        case 18:
        (handle->iq_sub).IQ_ANTICT.data[0] = 0;
        IspRegSetANTICT(handle,&(handle->iq_sub).IQ_ANTICT);
        handle->doIPEn[0x12] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 18;
        break;
        case 19:
        (handle->iq_sub).IQ_RGBIR.data[0] = 0;
        IspRegSetRGBIR(handle,&(handle->iq_sub).IQ_RGBIR);
        handle->doIPEn[0x13] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 19;
        break;
        case 20:
        (handle->iq_sub).IQ_WDRLOC.data[0] = 0;
        IspRegSetWDRLOC(handle,&(handle->iq_sub).IQ_WDRLOC);
        handle->doIPEn[0x14] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 20;
        break;
        case 21:
        (handle->iq_sub).IQ_SpikeNR.data[0] = 0;
        IspRegSetSpikeNR(handle,&(handle->iq_sub).IQ_SpikeNR);
        handle->doIPEn[0x15] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 21;
        break;
        case 22:
        (handle->iq_sub).IQ_SDC.data[0] = 0;
        IspRegSetSDC(handle,&(handle->iq_sub).IQ_SDC);
        handle->doIPEn[0x16] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 22;
        break;
        case 23:
        (handle->iq_sub).IQ_DM.data[0] = 0;
        IspRegSetDM(handle,&(handle->iq_sub).IQ_DM);
        handle->doIPEn[0x17] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 23;
        break;
        case 24:
        (handle->iq_sub).IQ_CCM.data[0] = 0;
        IspRegSetCCM(handle,&(handle->iq_sub).IQ_CCM);
        handle->doIPEn[0x18] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 24;
        break;
        case 25:
        (handle->iq_sub).IQ_HSV.data[0] = 0;
        IspRegSetHSV(handle,&(handle->iq_sub).IQ_HSV);
        handle->doIPEn[0x19] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 25;
        break;
        case 26:
        (handle->iq_sub).IQ_GAMA_C2A_ISP.data[0] = 0;
        IspRegSetGAMA_C2A_ISP(handle,&(handle->iq_sub).IQ_GAMA_C2A_ISP);
        handle->doIPEn[0x1a] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 26;
        break;
        case 30:
        (handle->iq_sub).IQ_YEE.data[0x3e] = 0;
        IspRegSetYEE(handle,&(handle->iq_sub).IQ_YEE);
        handle->doIPEn[0x1e] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 30;
        break;
        case 31:
        (handle->iq_sub).IQ_SIIR.data[0] = 0;
        IspRegSetSIIR(handle,&(handle->iq_sub).IQ_SIIR);
        handle->doIPEn[0x1f] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 31;
        break;
        case '!':
        (handle->iq_sub).IQ_PFC.data[0] = 0;
        IspRegSetPFC(handle,&(handle->iq_sub).IQ_PFC);
        handle->doIPEn[0x21] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 33;
        break;
        case '\"':
        (handle->iq_sub).IQ_GNR.data[0] = 0;
        IspRegSetGNR(handle,&(handle->iq_sub).IQ_GNR);
        handle->doIPEn[0x22] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 34;
        break;
        case '#':
        (handle->iq_sub).IQ_UVM.data[0] = 0;
        IspRegSetUVM(handle,&(handle->iq_sub).IQ_UVM);
        handle->doIPEn[0x23] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 35;
        break;
        case '%':
        (handle->iq_sub).IQ_ADJUV.data[0] = 0;
        (handle->iq_sub).IQ_ADJUV.data[4] = 0;
        IspRegSetADJUV(handle,&(handle->iq_sub).IQ_ADJUV);
        handle->doIPEn[0x25] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 37;
        break;
        case '&':
        (handle->iq_sub).IQ_MXNR.data[0] = 0;
        IspRegSetMXNR(handle,&(handle->iq_sub).IQ_MXNR);
        handle->doIPEn[0x26] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 38;
        break;
        case '\'':
        (handle->iq_sub).IQ_YUVGAMA.data[0] = 0;
        IspRegSetYUVGAMA(handle,&(handle->iq_sub).IQ_YUVGAMA);
        handle->doIPEn[0x27] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 39;
        break;
        case '(':
        (handle->iq_sub).IQ_YCUVM10.data[0] = 0;
        IspRegSetYCUVM10(handle,&(handle->iq_sub).IQ_YCUVM10);
        handle->doIPEn[0x28] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 40;
        break;
        case ')':
        (handle->iq_sub).IQ_COLORTRANS.data[0] = 0;
        IspRegSetCOLORTRANS(handle,&(handle->iq_sub).IQ_COLORTRANS);
        handle->doIPEn[0x29] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 41;
    }
    CamOsPrintf("%s %s \n","Disable",pacVar1);
LAB_000a45ee:
    return 0;
}

int IQ_IP_Reset_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID)
{
    char (*pacVar1) [15];
    switch(ENU_ID)
    {
        case 0:
        if (handle->doIPEn[0] == IQ_OFF)
        {
            handle->doIPEn[0] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,0);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP;
        break;
        case 1:
        if (handle->doIPEn[1] == IQ_OFF)
        {
            handle->doIPEn[1] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,1);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 1;
        break;
        case 2:
        if (handle->doIPEn[2] == IQ_OFF)
        {
            handle->doIPEn[2] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,2);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 2;
        break;
        default:
        goto LAB_000a4aa6;
        case 6:
        if (handle->doIPEn[6] == IQ_OFF)
        {
            handle->doIPEn[6] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,6);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 6;
        break;
        case '\a':
        if (handle->doIPEn[7] == IQ_OFF)
        {
            handle->doIPEn[7] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'\a');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 7;
        break;
        case '\n':
        if (handle->doIPEn[10] == IQ_OFF)
        {
            handle->doIPEn[10] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'\n');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 10;
        break;
        case '\f':
        if (handle->doIPEn[0xc] == IQ_OFF)
        {
            handle->doIPEn[0xc] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'\f');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 12;
        break;
        case 14:
        if (handle->doIPEn[0xe] == IQ_OFF)
        {
            handle->doIPEn[0xe] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,14);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 14;
        break;
        case 15:
        if (handle->doIPEn[0xf] == IQ_OFF)
        {
            handle->doIPEn[0xf] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,15);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 15;
        break;
        case 16:
        if (handle->doIPEn[0x10] == IQ_OFF)
        {
            handle->doIPEn[0x10] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,16);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 16;
        break;
        case 18:
        if (handle->doIPEn[0x12] == IQ_OFF)
        {
            handle->doIPEn[0x12] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,18);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 18;
        break;
        case 19:
        if (handle->doIPEn[0x13] == IQ_OFF)
        {
            handle->doIPEn[0x13] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,19);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 19;
        break;
        case 20:
        if (handle->doIPEn[0x14] == IQ_OFF)
        {
            handle->doIPEn[0x14] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,20);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 20;
        break;
        case 21:
        if (handle->doIPEn[0x15] == IQ_OFF)
        {
            handle->doIPEn[0x15] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,21);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 21;
        break;
        case 22:
        if (handle->doIPEn[0x16] == IQ_OFF)
        {
            handle->doIPEn[0x16] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,22);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 22;
        break;
        case 23:
        if (handle->doIPEn[0x17] == IQ_OFF)
        {
            handle->doIPEn[0x17] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,23);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 23;
        break;
        case 24:
        if (handle->doIPEn[0x18] == IQ_OFF)
        {
            handle->doIPEn[0x18] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,24);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 24;
        break;
        case 25:
        if (handle->doIPEn[0x19] == IQ_OFF)
        {
            handle->doIPEn[0x19] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,25);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 25;
        break;
        case 26:
        if (handle->doIPEn[0x1a] == IQ_OFF)
        {
            handle->doIPEn[0x1a] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,26);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 26;
        break;
        case 27:
        if (handle->doIPEn[0x1b] == IQ_OFF)
        {
            handle->doIPEn[0x1b] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,27);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 27;
        break;
        case 30:
        if (handle->doIPEn[0x1e] == IQ_OFF)
        {
            handle->doIPEn[0x1e] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,30);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 30;
        break;
        case 31:
        if (handle->doIPEn[0x1f] == IQ_OFF)
        {
            handle->doIPEn[0x1f] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,31);
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 31;
        break;
        case '!':
        if (handle->doIPEn[0x21] == IQ_OFF)
        {
            handle->doIPEn[0x21] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'!');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 33;
        break;
        case '\"':
        if (handle->doIPEn[0x22] == IQ_OFF)
        {
            handle->doIPEn[0x22] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'\"');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 34;
        break;
        case '#':
        if (handle->doIPEn[0x23] == IQ_OFF)
        {
            handle->doIPEn[0x23] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'#');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 35;
        break;
        case '%':
        if (handle->doIPEn[0x25] == IQ_OFF)
        {
            handle->doIPEn[0x25] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'%');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 37;
        break;
        case '&':
        if (handle->doIPEn[0x26] == IQ_OFF)
        {
            handle->doIPEn[0x26] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'&');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 38;
        break;
        case '\'':
        if (handle->doIPEn[0x27] == IQ_OFF)
        {
            handle->doIPEn[0x27] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'\'');
        }
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pacVar1 = name_IP + 39;
        break;
        case '(':
        if (handle->doIPEn[0x28] == IQ_OFF)
        {
            handle->doIPEn[0x28] = IQ_ON;
            (*handle->pIQ_IQTrigger)(handle,4,'('); } if (IQ_Debug_Print_Flag == 0) { return 0; } pacVar1 = name_IP + 40; break; case ')': if (handle->doIPEn[0x29] == IQ_OFF)
            {
                handle->doIPEn[0x29] = IQ_ON;
                (*handle->pIQ_IQTrigger)(handle,4,')'); } if (IQ_Debug_Print_Flag == 0) { return 0; } pacVar1 = name_IP + 41; } CamOsPrintf("Reset %s \n",pacVar1); LAB_000a4aa6: return 0;
}

int IQ_IP_Special_ALL(iq_handle_t *handle, unsigned char IQ_Debug_Print_Flag, unsigned char ENU_ID)
{
    u8 bVar1;
    IQ_GAMA_C2A_ISP_CFG *pIVar2;
    char *pcVar3;
    IQ_GAMA_C2A_ISP_CFG *cfg;
    u32 uVar4;
    u16 uVar5;
    u32 uVar6;
    int iVar7;
    int iVar8;
    MS_U8 *pMVar9;
    MS_U8 *pMVar10;
    MS_U8 *pMVar11;
    u8 *puVar12;
    u64 uVar13;

    if (ENU_ID == 20)
    {
        iVar8 = 0;
        pMVar9 = (handle->iq_sub).IQ_WDRLOC.data + 0x34;
        (handle->iq_sub).IQ_WDRLOC.data[0] = 1;
        (handle->iq_sub).IQ_WDRLOC.data[0x14] = 0xff;
        (handle->iq_sub).IQ_WDRLOC.data[0x15] = 0;
        do
        {
            iVar7 = iVar8 * 0x80;
            if (handle->IqInput->nMode == IQ_MODE_HDR)
            {
                if (0xffe < iVar7)
                {
                    iVar7 = 0xfff;
                }
                *(short *)(pMVar9 + 0x200) = (short)iVar7;
            }
            else
            {
                if (0xffe < iVar7)
                {
                    iVar7 = 0xfff;
                }
                *(short *)pMVar9 = (short)iVar7;
            }
            iVar8 = iVar8 + 1;
            pMVar9 = pMVar9 + 2;
        } while (iVar8 != 0x100);
        IspRegSetWDRLOC(handle,&(handle->iq_sub).IQ_WDRLOC);
        handle->doIPEn[0x14] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pcVar3 = "Test Mload (bright image):";
        uVar4 = &name_IP[20];
    }
    else if (ENU_ID < 0x15)
    {
        if (ENU_ID != '\f')
        {
            return 0;
        }
        puVar12 = &handle->uALSCTblW;
        (handle->iq_sub).IQ_ALSC.data[0] = 1;
        pMVar10 = (handle->iq_sub).IQ_ALSC.data + 0x776;
        pMVar9 = (handle->iq_sub).IQ_ALSC.data + 0x3e0;
        pMVar11 = (handle->iq_sub).IQ_ALSC.data + 0x4a;
        for (iVar8 = 0; iVar8 < (int)(short)(u16)*puVar12 * (int)(short)(u16)handle->uALSCTblH; iVar8 = iVar8 + 1)
        {
            pMVar11[0] = 0;
            pMVar11[1] = 4;
            pMVar9[0] = 0;
            pMVar9[1] = 4;
            pMVar10[0] = 0;
            pMVar10[1] = 4;
            uVar13 = (((u64)(u32)((int)(iVar8) % (int)((u32)*puVar12)) << 32) | (u32)((int)(iVar8) / (int)((u32)*puVar12)));
            if ((int)(uVar13 >> 0x20) == 0)
            {
                uVar5 = 0x1fff;
            }
            else
            {
                uVar5 = *(u16 *)pMVar11;
            }
            *(u16 *)pMVar11 = uVar5;
            bVar1 = *puVar12;
            uVar13 = (((u64)(u32)((int)(iVar8) % (int)((u32)bVar1)) << 32) | (u32)((int)(iVar8) / (int)((u32)bVar1)));
            if ((int)(uVar13 >> 0x20) == bVar1 - 1)
            {
                uVar5 = 0x1fff;
            }
            else
            {
                uVar5 = *(u16 *)pMVar9;
            }
            *(u16 *)pMVar9 = uVar5;
            uVar6 = (u32)handle->uALSCTblH;
            if ((iVar8 < (int)uVar6) || ((int)((*puVar12 - 1) * uVar6) < iVar8))
            {
                pMVar10[0] = 0xff;
                pMVar10[1] = 31;
            }
            pMVar10 = pMVar10 + 2;
            pMVar9 = pMVar9 + 2;
            pMVar11 = pMVar11 + 2;
        }
        IspRegSetALSC(handle,&(handle->iq_sub).IQ_ALSC);
        handle->doIPEn[0xc] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pcVar3 = "Test Mload (outside larger):";
        uVar4 = &name_IP[12];
    }
    else if (ENU_ID == 26)
    {
        cfg = &(handle->iq_sub).IQ_GAMA_C2A_ISP;
        (handle->iq_sub).IQ_GAMA_C2A_ISP.data[0] = 1;
        iVar8 = 0;
        pIVar2 = cfg;
        do
        {
            iVar7 = iVar8 * 0x20;
            iVar8 = iVar8 + 1;
            if (0x3fe < iVar7)
            {
                iVar7 = 0x3ff;
            }
            uVar5 = (u16)iVar7;
            *(u16 *)((IQ_GAMA_C2A_ISP_CFG *)(pIVar2->data + 2))->data = uVar5;
            *(u16 *)(pIVar2->data + 0x202) = uVar5;
            *(u16 *)(pIVar2->data + 0x402) = uVar5;
            pIVar2 = (IQ_GAMA_C2A_ISP_CFG *)(pIVar2->data + 2);
        } while (iVar8 != 0x100);
        IspRegSetGAMA_C2A_ISP(handle,cfg);
        handle->doIPEn[0x1a] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pcVar3 = "Test Mload (bright image):";
        uVar4 = &name_IP[26];
    }
    else
    {
        if (ENU_ID != '\'')
        {
            return 0;
        }
        (handle->iq_sub).IQ_YUVGAMA.data[0] = 1;
        pMVar9 = (handle->iq_sub).IQ_YUVGAMA.data + 0x202;
        do
        {
            pMVar10 = pMVar9 + 2;
            pMVar10[0] = 0;
            pMVar10[1] = 0;
            pMVar9[0x102] = 0;
            pMVar9[0x103] = 0;
            pMVar9 = pMVar10;
        } while (pMVar10 != (handle->iq_sub).IQ_YUVGAMA.data + 0x302);
        IspRegSetYUVGAMA(handle,&(handle->iq_sub).IQ_YUVGAMA);
        handle->doIPEn[0x27] = IQ_OFF;
        if (IQ_Debug_Print_Flag == 0)
        {
            return 0;
        }
        pcVar3 = "Test Mload (gray image):";
        uVar4 = &name_IP[39];
    }
    CamOsPrintf("%s %s \n",pcVar3,uVar4);
    return 0;
}

int IQ_Debug_Log(iq_handle_t *handle)
{
    MS_U16 IQ_Debug_Log_ID_Base_ITP = 0x400;
    MS_U16 IQ_Debug_Log_ID_Base_Bypass = 0x500;
    MS_U16 IQ_Debug_Log_ID_Base_Reset = 0x600;
    MS_U16 IQ_Debug_Log_ID_Base_Special = 0x700;
    MS_U16 IQ_Debug_Value;
    MS_U16 IQ_Debug_Log_Tag;
    MS_U16 IQ_Debug_Log_ID;
    MS_U8 IQ_Debug_Print_Flag = 0;
    MS_U8 i;

    IQ_Debug_Value = handle->IqInput->pNE0->dummy2;

    if (IQ_Debug_Value == 0 || IQ_Debug_Value == 0xdb)
    {
        if (handle->IQ_Debug_Log_ID != 0)
            handle->IQ_Debug_Log_ID = 0;
        if (handle->IQ_Debug_Log_ID_pre != 0)
            handle->IQ_Debug_Log_ID_pre = 0;
    }
    else
    {
        IQ_Debug_Log_ID = IQ_Debug_Value & 0xfff;
        handle->IQ_Debug_Log_ID = IQ_Debug_Log_ID;
        IQ_Debug_Log_Tag = IQ_Debug_Value >> 12;

        if (IQ_Debug_Log_Tag == 1 || handle->IQ_Debug_Log_ID_pre != IQ_Debug_Log_ID)
        {
            IQ_Debug_Print_Flag = 1;
        }

        handle->IQ_Debug_Log_ID_pre = IQ_Debug_Log_ID;

        if (IQ_Debug_Print_Flag == 1)
        {
            CamOsPrintf("[%s] Frame Count = %d, Debug Value = 0x%x \n", __FUNCTION__, handle->frameCnt, handle->IqInput->pNE0->dummy2);

            switch (IQ_Debug_Log_ID)
            {
                case 1:
                    CamOsPrintf("[%s] iso_ind_now = %d, AEGain_now = %d \n", __FUNCTION__, handle->iq_info3a.iso_ind_now, handle->iq_info3a.AEGain_now);
                    break;
                case 2:
                    CamOsPrintf("[%s] cct_ind_now = %d, cct_now = %d \n", __FUNCTION__, handle->iq_info3a.cct_ind_now, handle->iq_info3a.cct_now);
                    break;
                case 3:
                    CamOsPrintf("[%s] cct_ind_alsc_now = %d, cct_now = %d \n", __FUNCTION__, handle->iq_info3a.cct_ind_alsc_now, handle->iq_info3a.cct_now);
                    CamOsPrintf("[%s] cct_thr_alsc = (%d, %d, %d) \n", __FUNCTION__, handle->iq_info3a.cct_thr_alsc[0], handle->iq_info3a.cct_thr_alsc[1], handle->iq_info3a.cct_thr_alsc[2]);
                    break;
                case 0x102:
                    for (i = 0; i < 52; i++)
                        CamOsPrintf("[%s] doAPIen[%d] == %d \n", __FUNCTION__, i, handle->doAPIen[i]);
                    break;
                case 0x103:
                    for (i = 0; i < 50; i++)
                        CamOsPrintf("[%s] doIPMode[%d] == %d \n", __FUNCTION__, i, handle->doIPMode[i]);
                    break;
                case 0x104:
                    for (i = 0; i < 50; i++)
                        CamOsPrintf("[%s] doIPEn[%d] == %d \n", __FUNCTION__, i, handle->doIPEn[i]);
                    break;
                default:
                    break;
            }
        }

        if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_ITP && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Bypass)
        {
            IQ_IP_ITP_EnGet_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_ITP);
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Bypass && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Reset)
        {
            IQ_IP_Bypass_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Bypass);
            if (IQ_Debug_Log_ID == IQ_Debug_Log_ID_Base_Bypass + 0xff)
            {
                for (i = 0; i < ENU_BLKMAX; i++)
                    IQ_IP_Bypass_ALL(handle, IQ_Debug_Print_Flag, i);
            }
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Reset && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Special)
        {
            IQ_IP_Reset_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Reset);
            if (IQ_Debug_Log_ID == IQ_Debug_Log_ID_Base_Reset + 0xff)
            {
                for (i = 0; i < ENU_BLKMAX; i++)
                    IQ_IP_Reset_ALL(handle, IQ_Debug_Print_Flag, i);
            }
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Special && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Special + 0x100)
        {
            IQ_IP_Special_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Special);
        }
    }

    return 0;
}

int hal_IQ_InitTriggerMode(iq_handle_t *handle)
{
    int i;

    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;

    handle->doIP[ENU_DECOMP] = IQ_PA_ISO;
    handle->doIP[ENU_BNR] = IQ_PA_ISO;
    handle->doIP[ENU_NR3D] = IQ_PA_ISO;
    handle->doIP[ENU_OBC] = IQ_PA_ISO;
    handle->doIP[ENU_OBC_P1] = IQ_PA_ISO;
    handle->doIP[ENU_LSC] = IQ_PA_CCT;
    handle->doIP[ENU_ALSC] = IQ_PA_CCT;
    handle->doIP[ENU_HDR] = IQ_PA_ISO;
    handle->doIP[ENU_GAMA_16to12] = IQ_PA_ISO;
    handle->doIP[ENU_DPC] = IQ_PA_ISO;
    handle->doIP[ENU_ANTICT] = IQ_PA_ISO;
    handle->doIP[ENU_RGBIR] = IQ_PA_ISO;
    handle->doIP[ENU_WDRLOC] = IQ_PA_ISO;
    handle->doIP[ENU_SpikeNR] = IQ_PA_ISO;
    handle->doIP[ENU_SDC] = IQ_PA_ISO;
    handle->doIP[ENU_DM] = IQ_PA_ISO;
    handle->doIP[ENU_CCM] = IQ_PA_ALL;
    handle->doIP[ENU_HSV] = IQ_PA_ALL;
    handle->doIP[ENU_GAMA_C2A_ISP] = IQ_PA_ISO;
    handle->doIP[ENU_R2Y] = IQ_PA_ISO;
    handle->doIP[ENU_YEE] = IQ_PA_ISO;
    handle->doIP[ENU_SIIR] = IQ_PA_ISO;
    handle->doIP[ENU_PFC] = IQ_PA_ISO;
    handle->doIP[ENU_GNR] = IQ_PA_ISO;
    handle->doIP[ENU_UVM] = IQ_PA_ISO;
    handle->doIP[ENU_ADJUV] = IQ_PA_ISO;
    handle->doIP[ENU_MXNR] = IQ_PA_ISO;
    handle->doIP[ENU_YUVGAMA] = IQ_PA_ISO;
    handle->doIP[ENU_YCUVM10] = IQ_PA_ISO;
    handle->doIP[ENU_COLORTRANS] = IQ_PA_ISO;
    handle->doIP[ENU_ITP] = IQ_PA_INIT;
    handle->doIP[ENU_IQINFO] = IQ_PA_INIT;
    handle->doIP[ENU_SHOWLUT] = IQ_PA_INIT;
    handle->doIP[ENU_INDTBL] = IQ_PA_INIT;
    handle->doIP[ENU_TEMPTURE] = IQ_PA_INIT;
    handle->doIP[ENU_PARAINTER] = IQ_PA_INIT;

    for (i = 0; i < ENU_BLKMAX; i++)
    {
        if (handle->doIP[i] != IQ_PA_INIT && handle->doIP[i] != IQ_PA_KEEP)
        {
            handle->doALL[handle->doALLCnt] = i;
            handle->doALLCnt++;

            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_ISO)
            {
                handle->doISO[handle->doISOCnt] = i;
                handle->doISOCnt++;
            }

            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_CCT)
            {
                handle->doCCT[handle->doCCTCnt] = i;
                handle->doCCTCnt++;
            }
        }

        handle->doIPMode[i] = IQ_OP_TUN;
        handle->doIPTrig[i] = IQ_IP_TRIG_KEEP;
        handle->doIPStatus[i] = 255;
    }

    return 0;
}

int hal_IQ_InitIPstatus(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < ENU_BLKMAX; i++)
        handle->doIPEn[i] = IQ_ON;

    return 0;
}

int hal_IQ_InitParameters(iq_handle_t *handle)
{
    memset((handle->ne0).cal_motion_th,0x40,0x100);
    memset(&handle->ne0,0x40,0x100);
    memset((handle->ne1).cal_motion_th,0x40,0x100);
    memset(&handle->ne1,0x40,0x100);
    return 0;
}

int hal_IQ_Set_INIT(iq_handle_t *handle)
{
    IQ_SET_INIT(handle, IQ_OP_TUN);
    IQ_SET_ITP(handle, IQ_OP_TUN);

    return 0;
}

int hal_IQ_Set_ALL(iq_handle_t *handle, unsigned char ip_ind, unsigned char isoind, unsigned char mod)
{
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;

    if (handle->doIPEn[ip_ind] == IQ_OFF)
        return 0;

    if (handle->doIPStatus[ip_ind] == handle->frameCnt && handle->doIPStatus[ip_ind] != 0)
        return 0;

    handle->doIPStatus[ip_ind] = handle->frameCnt;

    switch (ip_ind)
    {
        case ENU_DECOMP:
            IQ_SET_PARA_ONE(DECOMP, mod)
            break;
        case ENU_BNR:
            IQ_SET_PARA_ISO(BNR, isoind, mod)
            break;
        case ENU_NR3D:
            IQ_SET_PARA_ISO(NR3D, isoind, mod)
            break;
        case ENU_OBC:
            IQ_SET_PARA_ISO(OBC, isoind, mod)
            break;
        case ENU_OBC_P1:
            IQ_SET_PARA_ISO(OBC_P1, isoind, mod)
            break;
        case ENU_LSC:
            IQ_SET_PARA_CCT(LSC, mod)
            break;
        case ENU_ALSC:
            IQ_SET_PARA_CCT(ALSC, mod)
            break;
        case ENU_HDR:
            IQ_SET_PARA_ISO(HDR, isoind, mod)
            break;
        case ENU_GAMA_16to12:
            IQ_SET_PARA_ONE(GAMA_16to12, mod)
            break;
        case ENU_DPC:
            IQ_SET_PARA_ISO(DPC, isoind, mod)
            break;
        case ENU_ANTICT:
            IQ_SET_PARA_ISO(ANTICT, isoind, mod)
            break;
        case ENU_RGBIR:
            IQ_SET_PARA_ISO(RGBIR, isoind, mod)
            break;
        case ENU_WDRLOC:
            IQ_SET_PARA_ISO(WDRLOC, isoind, mod)
            break;
        case ENU_SpikeNR:
            IQ_SET_PARA_ISO(SpikeNR, isoind, mod)
            break;
        case ENU_SDC:
            IQ_SET_PARA_ONE(SDC, mod)
            break;
        case ENU_DM:
            IQ_SET_PARA_ISO(DM, isoind, mod)
            break;
        case ENU_CCM:
            IQ_SET_CCM(handle, isoind, cctind, mod);
        case ENU_HSV:
            IQ_SET_HSV(handle, isoind, cctind, mod);
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_SET_PARA_ISO(GAMA_C2A_ISP, isoind, mod)
            IQ_SET_PARA_ISO(WDRLOC, isoind, handle->doIPMode[ENU_WDRLOC])
            break;
        case ENU_R2Y:
            IQ_SET_PARA_ONE(R2Y, mod)
            break;
        case ENU_YEE:
            IQ_SET_PARA_ISO(YEE, isoind, mod)
            break;
        case ENU_SIIR:
            IQ_SET_PARA_ISO(SIIR, isoind, mod)
            break;
        case ENU_PFC:
            IQ_SET_PARA_ISO(PFC, isoind, mod)
            break;
        case ENU_GNR:
            IQ_SET_PARA_ISO(GNR, isoind, mod)
            break;
        case ENU_UVM:
            IQ_SET_PARA_ISO(UVM, isoind, mod)
            break;
        case ENU_ADJUV:
            IQ_SET_PARA_ISO(ADJUV, isoind, mod)
            break;
        case ENU_MXNR:
            IQ_SET_PARA_ISO(MXNR, isoind, mod)
            break;
        case ENU_YUVGAMA:
            IQ_SET_PARA_ISO(YUVGAMA, isoind, mod)
            break;
        case ENU_YCUVM10:
            IQ_SET_PARA_ISO(YCUVM10, isoind, mod)
            break;
        case ENU_COLORTRANS:
            IQ_SET_PARA_ONE(COLORTRANS, mod)
            break;
        default:
            break;
    }

    return 0;
}

int hal_DoIQ(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IqInput->nMultiLS_CaliCCMUpdate == MS_TRUE)
        hal_IQ_Set_ALL(handle, ENU_CCM, isoind, handle->doIPMode[ENU_CCM]);

    if (handle->IQAPI20.CTG_Flag.uGrayToColor == 1 || handle->IQAPI20.CTG_Flag.uColorToGray == 1)
        hal_IQ_Set_ALL(handle, ENU_YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10]);

    if (handle->IqInput->nMode == IQ_MODE_HDR)
        hal_IQ_Set_ALL(handle, ENU_HDR, isoind, handle->doIPMode[ENU_HDR]);

    IQ_Patch_NR3D_bAEAccControlMdThGain(handle);

    return 0;
}

int hal_DoIQPerFrame(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    static MS_U32 nTotalGain_past;
    static MS_U32 nIspGain_past;
    static MS_U32 nIspGainHDR_past;

    if (handle->IqInput->nTotalGain != nTotalGain_past || handle->IqInput->nIspGain != nIspGain_past ||
        handle->IqInput->nIspGainHDR != nIspGainHDR_past)
    {
        nTotalGain_past = handle->IqInput->nTotalGain;
        nIspGain_past = handle->IqInput->nIspGain;
        nIspGainHDR_past = handle->IqInput->nIspGainHDR;

        hal_IQ_Set_ALL(handle, ENU_OBC, isoind, handle->doIPMode[ENU_OBC]);
        hal_IQ_Set_ALL(handle, ENU_OBC_P1, isoind, handle->doIPMode[ENU_OBC_P1]);
    }
    IQ_Patch_NR3D_bAEAccControlMdThGain(handle);

    if (handle->IQAPI20.CTG_Flag.uGrayToColor == 1 || handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        IQ_SET_PARA_ISO(YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10])
    }

    if (handle->IQAPI20.ADAPT_GMA.bEnable == SS_TRUE && handle->IQAPI20.GMA.bEnable == SS_TRUE)
    {
        hal_IQ_API20_SET_ALL(handle, API20_GMA, isoind);
        hal_IQ_Set_ALL(handle, ENU_GAMA_C2A_ISP, isoind, handle->doIPMode[ENU_GAMA_C2A_ISP]);
    }

    IQ_Debug_Log(handle);

    return 0;
}
