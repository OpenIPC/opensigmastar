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
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/common/iq_reg_map.h"
#include "../../inc/camalgo/iq_shadow.h"
#include "cam_os_wrapper.h"

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef MINMAX
#define MINMAX(v, a, b) (((v) < (a)) ? (a) : (((v) > (b)) ? (b) : (v)))
#endif

void WriteRegs(ISP_DBGBUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, unsigned char *src, unsigned int tag);
int IspRegSetINIT(iq_handle_t *handle);
int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);
int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg);
int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);
int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg);
int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg);
int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg);
int IspRegSetOBC(iq_handle_t *handle, IQ_OBC_CFG *cfg);
int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg);
int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg);
int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg);
int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg);
int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg);
int IspRegSetALSC_MirrorFlipTbl(short unsigned int *src, short unsigned int *dst, IQ_ORIT orit_cur, unsigned char tblW, unsigned char tblH);
int IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip);
int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg);
int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg);
int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg);
int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);
int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);
int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg);
int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);
int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg);
void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadow_t *handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio);
int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);
int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg);
int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg);
int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg);
int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg);
int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg);
int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);
int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);
int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg);
int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);
int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg);
int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);
int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg);
int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);
int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);
int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg);
int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg);
int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);
int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg);
int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);
int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);
int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);
int IspMLoadSetFPN(iq_handle_t *handle);
int IspMLoadSetFPN_P1(iq_handle_t *handle);
int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle);
int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle);
int IspMLoadSetALSC(iq_handle_t *handle);
int IspMLoadSetALSC_P1(iq_handle_t *handle);
int IspMLoadSetWDRLOC(iq_handle_t *handle);
int IspMLoadSetSDC(iq_handle_t *handle);
int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle);
int IspMLoadSetYUVGAMA(iq_handle_t *handle);

static const short unsigned int iq_OBC_P1_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20};

static const short unsigned int iq_OBC_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20};

static const short unsigned int iq_INIT_offset[72] = {
    0, 2, 4, 6, 8, 10, 12, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 54, 58, 60, 62, 64, 72, 80, 88, 96, 104,
    120, 122, 124, 126, 128, 130, 132, 134, 136, 138, 140, 142, 144, 146, 148, 150, 152, 154, 156, 158, 160, 162, 172,
    180, 190, 200, 208, 218, 220, 222, 224, 226, 228, 230, 232, 234, 236, 238, 240, 242, 244, 246, 248,
};

static const short unsigned int iq_DECOMP_offset[18] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34};

static const short unsigned int iq_BNR_offset[11] = {0, 2, 4, 6, 8, 10, 12, 14, 18, 22, 54};

static const short unsigned int iq_NR3D_offset[55] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 42, 58, 74, 98, 122, 146, 170, 194, 218, 242, 266, 290, 314,
    338, 362, 364, 366, 390, 414, 438, 462, 486, 510, 542, 544, 546, 548, 550, 552, 554, 558, 570, 572, 574, 576, 578,
    580, 582, 584, 586, 588,
};

static const short unsigned int iq_LSC_offset[10] = {0, 2, 4, 6, 8, 10, 12, 76, 140, 204};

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

static const short unsigned int iq_SpikeNR_offset[16] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 30, 40, 52, 54, 70};

static const short unsigned int iq_DM_offset[15] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28};

static const short unsigned int iq_CCM_offset[7] = {0, 2, 4, 6, 24, 26, 58};

static const short unsigned int iq_HSV_offset[4] = {0, 2, 26, 50};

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

static const short unsigned int iq_YCUVM10_offset[6] = {0, 2, 4, 6, 8, 12};

static const short unsigned int iq_COLORTRANS_offset[8] = {0, 2, 4, 6, 24, 26, 28, 30};

static const short unsigned int iq_ALSC_offset[17] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 46, 72, 74, 992, 1910, 2828};

static const short unsigned int iq_WDRLOC_offset[33] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 564, 1076,
    1078, 1144, 1210, 1276,
};

static const short unsigned int iq_SDC_offset[8] = {0, 2, 4, 6, 8, 10, 12, 1036};

static const short unsigned int iq_GAMA_C2A_ISP_offset[7] = {0, 2, 514, 1026, 1538, 1540, 1542};

static const short unsigned int iq_YUVGAMA_offset[10] = {0, 2, 4, 516, 772, 1028, 1030, 1032, 1034, 1036};

Reginfo Regmap[953] = {
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {40, 3, 16},
    {40, 3, 1792},
    {40, 3, 0xF000},
    {40, 48, 1},
    {40, 48, 30},
    {40, 48, 480},
    {40, 54, 992},
    {22, 5, 1},
    {22, 5, 2},
    {22, 5, 4},
    {22, 5, 8},
    {22, 5, 16},
    {22, 5, 256},
    {22, 5, 512},
    {22, 5, 1024},
    {22, 5, 2048},
    {22, 5, 0x1000},
    {33, 4, 4095},
    {33, 41, 31},
    {33, 42, 31},
    {33, 43, 511},
    {34, 0, 4},
    {34, 0, 24},
    {34, 16, 511},
    {34, 20, 511},
    {34, 24, 511},
    {34, 28, 511},
    {34, 115, 31},
    {34, 118, 4095},
    {56, 3, 1},
    {56, 3, 16},
    {56, 3, 256},
    {56, 4, 1},
    {56, 4, 16},
    {56, 4, 256},
    {56, 5, 1},
    {56, 5, 16},
    {56, 6, 1},
    {56, 6, 16},
    {56, 6, 256},
    {57, 17, 1},
    {57, 17, 16},
    {57, 17, 256},
    {57, 18, 16},
    {57, 18, 256},
    {57, 19, 1},
    {57, 19, 16},
    {57, 20, 1},
    {57, 20, 16},
    {57, 20, 256},
    {51, 64, 255},
    {51, 73, 255},
    {51, 80, 255},
    {51, 96, 255},
    {51, 105, 255},
    {51, 112, 255},
    {52, 39, 7},
    {52, 40, 0x1FFF},
    {52, 41, 0x1FFF},
    {52, 42, 0x1FFF},
    {52, 43, 0x1FFF},
    {52, 44, 255},
    {52, 44, 255},
    {52, 45, 255},
    {52, 45, 0xFF00},
    {52, 46, 255},
    {52, 46, 0xFF00},
    {53, 8, 255},
    {53, 8, 0xFF00},
    {53, 9, 255},
    {53, 9, 0xFF00},
    {0},
    {0},
    {17, 0, 1},
    {17, 1, 0xFFFF},
    {17, 2, 15},
    {17, 3, 0xFFFF},
    {17, 4, 0xFFFF},
    {17, 5, 15},
    {17, 6, 0xFFFF},
    {17, 7, 0xFFFF},
    {17, 8, 15},
    {17, 9, 0xFFFF},
    {17, 10, 0xFFFF},
    {17, 11, 15},
    {17, 12, 0xFFFF},
    {17, 13, 0xFFFF},
    {17, 14, 0xFFFF},
    {17, 15, 0xFFFF},
    {17, 16, 3},
    {0},
    {0},
    {38, 0, 1},
    {38, 1, 1},
    {38, 16, 1},
    {38, 16, 2},
    {38, 17, 63},
    {38, 19, 7},
    {38, 20, 255},
    {38, 21, 511},
    {38, 23, 0x1FFFF},
    {38, 32, 255},
    {0},
    {0},
    {40, 3, 1},
    {40, 20, 1},
    {40, 20, 6},
    {40, 20, 8},
    {40, 21, 255},
    {40, 22, 255},
    {40, 23, 0x1FFF},
    {40, 24, 0x1FFF},
    {40, 32, 127},
    {40, 32, 0x7F00},
    {40, 33, 1},
    {40, 34, 4095},
    {40, 35, 4095},
    {40, 49, 31},
    {40, 90, 255},
    {40, 98, 255},
    {255, 100, 0x3FFF},
    {255, 124, 0x3FFF},
    {255, 148, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 100, 0x3FFF},
    {255, 124, 0x3FFF},
    {255, 148, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 0, 0x3FFF},
    {255, 0, 255},
    {255, 0, 255},
    {42, 0, 0x3FFF},
    {42, 13, 0x3FFF},
    {42, 26, 0x3FFF},
    {42, 39, 0x1FFF},
    {42, 52, 0x1FFF},
    {42, 65, 0x1FFF},
    {42, 80, 4095},
    {43, 16, 1},
    {43, 17, 4095},
    {43, 18, 255},
    {43, 19, 0x1FFF},
    {43, 20, 15},
    {43, 21, 511},
    {43, 22, 31},
    {43, 32, 0xFFFF},
    {43, 80, 1},
    {43, 81, 2},
    {43, 81, 4},
    {43, 81, 8},
    {43, 81, 16},
    {43, 82, 4095},
    {43, 83, 4095},
    {43, 84, 255},
    {43, 85, 4095},
    {0},
    {0},
    {18, 0, 1},
    {18, 0, 2},
    {18, 1, 0xFFFF},
    {18, 2, 0xFFFF},
    {18, 3, 0xFFFF},
    {18, 4, 0xFFFF},
    {18, 5, 0x3FFF},
    {18, 6, 0x3FFF},
    {18, 7, 0x3FFF},
    {18, 8, 0x3FFF},
    {0},
    {0},
    {19, 0, 1},
    {19, 0, 2},
    {19, 1, 0xFFFF},
    {19, 2, 0xFFFF},
    {19, 3, 0xFFFF},
    {19, 4, 0xFFFF},
    {19, 5, 0x3FFF},
    {19, 6, 0x3FFF},
    {19, 7, 0x3FFF},
    {19, 8, 0x3FFF},
    {0},
    {0},
    {25, 0, 1},
    {25, 0, 2},
    {25, 1, 4095},
    {25, 2, 4095},
    {25, 3, 31},
    {25, 4, 255},
    {25, 16, 1023},
    {25, 48, 1023},
    {25, 80, 1023},
    {0},
    {0},
    {29, 64, 1},
    {29, 64, 2},
    {29, 64, 4},
    {29, 65, 4095},
    {29, 66, 4095},
    {29, 67, 255},
    {29, 67, 0xFF00},
    {29, 68, 255},
    {29, 74, 4095},
    {29, 75, 4095},
    {29, 80, 255},
    {29, 96, 255},
    {255},
    {255},
    {255},
    {255},
    {0},
    {0},
    {30, 0, 1},
    {30, 0, 2},
    {30, 0, 4},
    {30, 0, 8},
    {30, 0, 16},
    {30, 0, 32},
    {255},
    {30, 1, 0x1FFF},
    {30, 2, 1},
    {30, 2, 14},
    {30, 2, 0x7F00},
    {30, 3, 0x3FFF},
    {30, 4, 0x3FFF},
    {30, 5, 0xFFFF},
    {30, 6, 2047},
    {30, 6, 0x4000},
    {30, 6, 0x8000},
    {30, 7, 0xFFFF},
    {30, 8, 0x1FFF},
    {30, 9, 0x1FFF},
    {30, 10, 3},
    {30, 10, 12},
    {30, 11, 2047},
    {30, 43, 3},
    {30, 43, 8},
    {30, 43, 48},
    {30, 43, 192},
    {30, 43, 256},
    {30, 44, 1023},
    {30, 45, 1023},
    {30, 46, 0xFFFF},
    {30, 47, 511},
    {30, 48, 1023},
    {30, 64, 4095},
    {30, 65, 1023},
    {30, 66, 15},
    {30, 68, 2047},
    {30, 75, 15},
    {30, 77, 2047},
    {30, 84, 4095},
    {30, 85, 0xFFFF},
    {30, 86, 0xFFFF},
    {30, 87, 0xFFFF},
    {30, 88, 0xFFFF},
    {30, 89, 4095},
    {30, 90, 0x3FFFF},
    {30, 92, 0x3FFFF},
    {30, 94, 0x3FFFF},
    {30, 96, 0x3FFFF},
    {30, 98, 0xFFFF},
    {30, 99, 0xFFFF},
    {30, 100, 0xFFFF},
    {30, 101, 0xFFFF},
    {30, 102, 0x3FFF},
    {30, 103, 0x3FFF},
    {30, 104, 0x3FFF},
    {30, 105, 0x3FFF},
    {30, 106, 0xFFFF},
    {30, 107, 0xFFFF},
    {30, 108, 0xFFFF},
    {30, 109, 0xFFFF},
    {30, 110, 0xFFFF},
    {30, 111, 0x3FFF},
    {30, 112, 0x3FFF},
    {30, 113, 0x3FFF},
    {30, 114, 0x3FFF},
    {30, 115, 0xFFFF},
    {0},
    {0},
    {32, 0, 1},
    {32, 1, 0xFFFF},
    {32, 16, 4095},
    {32, 32, 2047},
    {32, 48, 0xFFFFF},
    {0},
    {0},
    {22, 0, 1},
    {22, 0, 6},
    {22, 0, 16},
    {22, 0, 32},
    {22, 0, 64},
    {22, 0, 256},
    {22, 1, 4095},
    {22, 2, 4095},
    {22, 3, 4095},
    {22, 4, 4095},
    {22, 8, 255},
    {22, 9, 4095},
    {22, 10, 255},
    {22, 13, 255},
    {22, 16, 4095},
    {22, 17, 4095},
    {22, 18, 4095},
    {22, 19, 4095},
    {22, 20, 4095},
    {22, 21, 4095},
    {22, 22, 4095},
    {22, 23, 4095},
    {22, 24, 4095},
    {22, 25, 4095},
    {22, 26, 4095},
    {22, 31, 2047},
    {22, 36, 0xFFFF},
    {22, 42, 4095},
    {22, 47, 2047},
    {22, 52, 0xFFFF},
    {22, 80, 1},
    {22, 80, 2},
    {22, 80, 4},
    {22, 80, 8},
    {22, 80, 16},
    {22, 80, 32},
    {22, 81, 15},
    {22, 83, 4095},
    {22, 89, 4095},
    {22, 95, 4095},
    {0},
    {0},
    {23, 0, 1},
    {23, 0, 2},
    {23, 0, 4},
    {23, 4, 255},
    {23, 5, 255},
    {23, 6, 4095},
    {23, 7, 15},
    {23, 8, 255},
    {0},
    {0},
    {24, 0, 1},
    {24, 0, 2},
    {24, 0, 4},
    {24, 0, 8},
    {24, 0, 16},
    {24, 0, 32},
    {24, 4, 15},
    {24, 6, 4095},
    {24, 12, 4095},
    {24, 18, 4095},
    {24, 25, 4095},
    {24, 25, 0xF000},
    {0},
    {0},
    {34, 0, 1},
    {255},
    {33, 0, 511},
    {33, 1, 511},
    {33, 2, 4095},
    {33, 3, 4095},
    {34, 0, 2},
    {34, 0, 64},
    {34, 0, 768},
    {34, 1, 255},
    {34, 5, 255},
    {33, 6, 4095},
    {33, 7, 4095},
    {33, 8, 31},
    {33, 8, 0x1F00},
    {33, 9, 0x1FFF},
    {33, 10, 0x1FFF},
    {33, 11, 0x1FFF},
    {33, 12, 0x1FFF},
    {33, 13, 0xFFFF},
    {34, 48, 255},
    {34, 50, 255},
    {34, 52, 255},
    {34, 53, 4095},
    {34, 54, 4095},
    {34, 55, 255},
    {255},
    {255},
    {34, 67, 4095},
    {255},
    {255},
    {255},
    {0},
    {0},
    {23, 32, 1},
    {23, 32, 2},
    {23, 33, 15},
    {23, 34, 1023},
    {23, 35, 31},
    {23, 36, 1023},
    {23, 37, 7},
    {23, 38, 7},
    {23, 39, 7},
    {23, 40, 1023},
    {23, 48, 4095},
    {23, 53, 2047},
    {23, 58, 0xFFFF},
    {23, 64, 15},
    {23, 65, 255},
    {0},
    {0},
    {22, 106, 1},
    {22, 107, 2047},
    {22, 108, 4095},
    {22, 109, 4095},
    {22, 110, 4095},
    {22, 111, 4095},
    {255},
    {0},
    {0},
    {37, 0, 1},
    {37, 0, 16},
    {37, 1, 15},
    {37, 2, 15},
    {37, 4, 63},
    {37, 6, 127},
    {37, 7, 255},
    {37, 14, 255},
    {37, 15, 255},
    {37, 16, 127},
    {37, 17, 127},
    {37, 18, 127},
    {37, 19, 7},
    {37, 19, 1792},
    {0},
    {0},
    {56, 0, 1},
    {56, 0, 16},
    {56, 1, 0xFFFF},
    {56, 8, 0x1FFF},
    {255},
    {255},
    {0},
    {0},
    {56, 32, 1},
    {56, 33, 255},
    {56, 45, 255},
    {0},
    {0},
    {57, 0, 1},
    {255, 0, 4095},
    {255, 0, 4095},
    {255, 0, 4095},
    {57, 2, 1},
    {57, 3, 1023},
    {0},
    {0},
    {57, 16, 1},
    {57, 21, 0x1FFF},
    {57, 18, 1},
    {0},
    {0},
    {52, 37, 4},
    {58, 80, 255},
    {58, 96, 4095},
    {58, 105, 4095},
    {58, 114, 1},
    {58, 114, 2},
    {58, 114, 4},
    {51, 124, 1023},
    {51, 125, 1023},
    {52, 0, 255},
    {52, 3, 255},
    {52, 6, 255},
    {52, 9, 255},
    {52, 12, 255},
    {52, 15, 255},
    {52, 18, 255},
    {52, 21, 1023},
    {52, 88, 1023},
    {52, 30, 255},
    {52, 31, 15},
    {52, 32, 255},
    {52, 32, 0xFF00},
    {52, 33, 1023},
    {52, 34, 1023},
    {52, 35, 1023},
    {52, 36, 1023},
    {52, 37, 1},
    {52, 38, 4095},
    {52, 38, 0xF000},
    {52, 39, 8},
    {52, 47, 255},
    {52, 50, 255},
    {52, 56, 15},
    {52, 57, 255},
    {52, 60, 255},
    {52, 64, 15},
    {52, 65, 255},
    {52, 68, 255},
    {52, 87, 1},
    {52, 87, 2},
    {52, 87, 8},
    {52, 87, 16},
    {52, 87, 32},
    {53, 0, 255},
    {53, 0, 0xFF00},
    {53, 1, 1023},
    {53, 2, 1023},
    {53, 3, 63},
    {53, 3, 0x3F00},
    {53, 4, 63},
    {53, 4, 0x3F00},
    {53, 5, 7},
    {53, 5, 240},
    {53, 5, 3840},
    {53, 5, 0x3000},
    {53, 6, 15},
    {53, 7, 7},
    {53, 49, 255},
    {53, 57, 15},
    {53, 59, 255},
    {53, 62, 255},
    {53, 62, 0xFF00},
    {53, 64, 255},
    {53, 72, 255},
    {53, 80, 255},
    {0},
    {0},
    {58, 0, 1},
    {58, 1, 1},
    {58, 1, 48},
    {58, 2, 255},
    {58, 3, 255},
    {58, 3, 0x3F00},
    {58, 4, 63},
    {58, 6, 2047},
    {58, 7, 255},
    {58, 8, 511},
    {58, 16, 511},
    {58, 24, 511},
    {58, 32, 511},
    {58, 40, 511},
    {58, 48, 255},
    {0},
    {0},
    {39, 0, 1},
    {39, 0, 256},
    {39, 1, 1},
    {39, 1, 16},
    {39, 4, 4095},
    {39, 5, 4095},
    {39, 6, 4095},
    {39, 7, 4095},
    {39, 8, 0x1FFF},
    {39, 9, 0x1FFF},
    {39, 10, 0x1FFF},
    {39, 11, 0x1FFF},
    {39, 12, 0x1FFF},
    {39, 13, 0x1FFF},
    {39, 14, 0x1FFF},
    {39, 15, 0x1FFF},
    {39, 16, 1},
    {39, 18, 511},
    {39, 22, 511},
    {39, 32, 255},
    {39, 40, 15},
    {39, 42, 255},
    {39, 48, 1},
    {39, 49, 15},
    {39, 51, 255},
    {39, 58, 7},
    {39, 59, 127},
    {39, 60, 255},
    {39, 61, 63},
    {39, 62, 63},
    {39, 63, 1},
    {0},
    {0},
    {48, 0, 1},
    {48, 0, 2},
    {48, 0, 4},
    {48, 0, 16},
    {48, 0, 64},
    {48, 0, 128},
    {48, 1, 511},
    {48, 2, 15},
    {48, 26, 15},
    {48, 50, 1023},
    {48, 58, 0x3FFF},
    {48, 66, 0x1FFFF},
    {48, 82, 255},
    {48, 90, 255},
    {48, 98, 15},
    {48, 101, 255},
    {49, 0, 255},
    {49, 32, 255},
    {0},
    {0},
    {48, 112, 1},
    {48, 113, 255},
    {48, 114, 255},
    {0},
    {0},
    {62, 32, 1},
    {62, 32, 2},
    {62, 32, 12},
    {62, 32, 16},
    {62, 32, 96},
    {62, 32, 128},
    {62, 33, 15},
    {62, 34, 240},
    {62, 35, 3840},
    {62, 36, 0xF000},
    {62, 38, 255},
    {62, 41, 255},
    {62, 44, 255},
    {62, 47, 255},
    {62, 50, 255},
    {62, 53, 255},
    {62, 56, 255},
    {0},
    {0},
    {62, 0, 1},
    {62, 0, 2},
    {62, 1, 127},
    {62, 1, 0xFF00},
    {62, 2, 1023},
    {62, 3, 1023},
    {62, 4, 1023},
    {0},
    {0},
    {62, 64, 1},
    {62, 64, 2},
    {255, 0, 1023},
    {255, 0, 511},
    {255, 0, 511},
    {62, 75, 1},
    {62, 76, 1023},
    {62, 77, 511},
    {62, 78, 511},
    {0},
    {0},
    {62, 96, 1},
    {62, 96, 2},
    {62, 97, 255},
    {62, 98, 127},
    {62, 99, 0xFFFF},
    {0},
    {0},
    {62, 104, 1},
    {62, 104, 2},
    {62, 104, 4},
    {62, 105, 1023},
    {62, 114, 2047},
    {62, 115, 2047},
    {62, 116, 2047},
};

void WriteRegs(ISP_DBGBUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, unsigned char *src, unsigned int tag)
{
    u8 bVar1;
    u8 bVar2;
    int iVar3;
    int b;
    int iVar4;
    int iVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar9;
    int iVar10;
    u8 *pbVar11;
    u8 *pbVar12;
    int b_00;
    u32 uVar13;
    u8 *pbVar14;
    int iVar15;
    int iVar16;
    int iVar17;
    u32 uVar18;
    u32 local_58;
    iq_cfg_info info;

    bVar2 = Regmap[tag].bank;
    bVar1 = Regmap[tag].offset;
    cfg_getcfg_info_byenum(iq_dbg,tag,NULL,&info);
    iVar3 = IQ_PARAMETER_TYPE(info.type);
    if (bVar2 < 0x3f)
    {
        switch (bVar2)
        {
            case 2:
                pbVar12 = ((u8 *)&(handle->isp0_cfg) + 0x0) + (u32)bVar1 * 4;
                goto LAB_000a8d44;
            case 0x11:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_decomp_cfg;
                break;
            case 0x12:
                break;
            case 0x13:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle1->isp_gain1_cfg;
                break;
            case 0x16:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_dpc_cfg;
                break;
            case 0x17:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_ct_spk_cfg;
                break;
            case 0x18:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_rgbir_cfg;
                break;
            case 0x19:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_lsc_cfg;
                break;
            case 0x1a:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_af_cfg;
                break;
            case 0x1b:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_sta_cfg;
                break;
            case 0x1c:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_af1_cfg;
                break;
            case 0x1d:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_alsc_cfg;
                break;
            case 0x1e:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_hdr_cfg;
                break;
            case 0x20:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_log_cfg;
                break;
            case 0x21:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_wdr0_cfg;
                break;
            case 0x22:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_wdr1_cfg;
                break;
            case 0x25:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_ci_cfg;
                break;
            case 0x26:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_bnr_cfg;
                break;
            case 0x27:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_bpfc_cfg;
                break;
            case 0x28:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_3dnr0_cfg;
                break;
            case 0x2a:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_3dnr2_cfg;
                break;
            case 0x2b:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_3dnr3_cfg;
                break;
            case 0x2c:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_3dnr4_cfg;
                break;
            case 0x2d:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_3dnr5_cfg;
                break;
            case 0x30:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_gnr0_cfg;
                break;
            case 0x31:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_gnr1_cfg;
                break;
            case 0x33:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_yee0_cfg;
                break;
            case 0x34:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_yee1_cfg;
                break;
            case 0x35:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_yee2_cfg;
                break;
            case 0x38:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_pxl0_cfg;
                break;
            case 0x39:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_pxl1_cfg;
                break;
            case 0x3a:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_shp_cfg;
                break;
            case 0x3e:
                handle1 = (HalIspRegShadowPerFrame_t *)&handle->isp_yuv_cfg;
                break;
            default:
                goto LAB_000a8d3c;
        }
        pbVar12 = ((u8 *)&(handle1->isp_gain0_cfg) + 0x0) + (u32)bVar1 * 4;
    }
    else
    {
        if (bVar2 == 0xff)
            return;
    LAB_000a8d3c:
        pbVar12 = NULL;
    }
LAB_000a8d44:
    iVar10 = 0x10;
    b_00 = 0;
    uVar9 = Regmap[tag].mask;
    do
    {
        iVar5 = uVar9 << 0x1f;
        uVar9 = (int)uVar9 >> 1;
        if (iVar5 < 0)
            b_00 = b_00 + 1;
        iVar10 = iVar10 + -1;
    } while (iVar10 != 0);
    uVar9 = Regmap[tag].mask;
    for (local_58 = 0; local_58 < 0x10; local_58++)
    {
        if (uVar9 & 0x1)
            break;
        uVar9 = (int)uVar9 >> 1;
    }
    iVar5 = ((int)(0x10 - local_58) / (int)(b_00));
    b = ((int)(0x10) / (int)(b_00));
    iVar6 = (int)(((((u64)(u32)((int)(info.col - iVar5) % (int)(b)) << 32) | (u32)((int)(info.col - iVar5) / (int)(b)))) >> 0x20);
    iVar4 = 0;
    uVar7 = 0;
    iVar10 = 0;
    do
    {
        while ( true )
        {
            if (info.col <= iVar10)
                return;
            pbVar11 = pbVar12 + iVar4 * 2;
            if (tag != 0x19e)
                break;
            uVar7 = (u32)src[iVar10] | (u32)src[iVar10 + 1] << 5;
            *(short *)(pbVar12 + iVar4 * 2) = (short)uVar7;
            iVar17 = iVar10 + 2;
        LAB_000a8e8a:
            iVar4 = iVar4 + 2;
            iVar10 = iVar17;
        }
        if ((b_00 < 9) && (1 < info.col))
        {
            if ((local_58 == 0) || (iVar10 != 0))
            {
                if (info.col - iVar6 == iVar10)
                {
                    uVar18 = 0;
                    pbVar14 = src + iVar10;
                    for (iVar15 = 0; iVar17 = iVar6, iVar15 < iVar6; iVar15 = iVar15 + 1)
                    {
                        iVar16 = 0;
                        uVar13 = (u32)*pbVar14 << (uVar18 & 0xff);
                        uVar7 = uVar13 & 0xffff;
                        for (iVar17 = 0; iVar17 < b_00; iVar17 = iVar17 + 1)
                            iVar16 = iVar16 + (1 << (iVar17 + uVar18 & 0xff));
                        uVar18 = uVar18 + b_00;
                        *(u16 *)pbVar11 = *(u16 *)pbVar11 ^ (*(u16 *)pbVar11 ^ (u16)uVar13) & (u16)iVar16;
                        pbVar14 = pbVar14 + 1;
                    }
                }
                else
                {
                    uVar18 = 0;
                    pbVar14 = src + iVar10;
                    for (iVar15 = 0; iVar17 = b, iVar15 < b; iVar15 = iVar15 + 1)
                    {
                        iVar16 = 0;
                        uVar13 = (u32)*pbVar14 << (uVar18 & 0xff);
                        uVar7 = uVar13 & 0xffff;
                        for (iVar17 = 0; iVar17 < b_00; iVar17 = iVar17 + 1)
                            iVar16 = iVar16 + (1 << (iVar17 + uVar18 & 0xff));
                        uVar18 = uVar18 + b_00;
                        *(u16 *)pbVar11 = *(u16 *)pbVar11 ^ (*(u16 *)pbVar11 ^ (u16)uVar13) & (u16)iVar16;
                        pbVar14 = pbVar14 + 1;
                    }
                }
                iVar17 = iVar10 + iVar17;
            }
            else
            {
                uVar18 = local_58;
                for (iVar10 = 0; iVar17 = iVar5, iVar10 < iVar5; iVar10 = iVar10 + 1)
                {
                    iVar15 = 0;
                    uVar13 = (u32)src[iVar10] << (uVar18 & 0xff);
                    uVar7 = uVar13 & 0xffff;
                    for (iVar17 = 0; iVar17 < b_00; iVar17 = iVar17 + 1)
                        iVar15 = iVar15 + (1 << (iVar17 + uVar18 & 0xff));
                    uVar18 = uVar18 + b_00;
                    *(u16 *)pbVar11 = *(u16 *)pbVar11 ^ (*(u16 *)pbVar11 ^ (u16)uVar13) & (u16)iVar15;
                }
            }
            goto LAB_000a8e8a;
        }
        iVar17 = iVar10 + 1;
        if ((int)Regmap[tag].mask < 0x10000)
        {
            if (iVar3 == 1)
            {
                uVar7 = (u32)src[iVar10];
            }
            else if (iVar3 == 2)
                uVar7 = (u32)*(u16 *)(src + iVar10 * 2);
            iVar10 = 0x10;
            uVar18 = Regmap[tag].mask;
            do
            {
                if ((uVar18 & 1) != 0)
                    break;
                iVar10 = iVar10 + -1;
                uVar18 = (int)uVar18 >> 1;
                uVar7 = (uVar7 & 0x7fff) << 1;
            } while (iVar10 != 0);
            *(u16 *)pbVar11 = *(u16 *)pbVar11 ^ (*(u16 *)pbVar11 ^ (u16)uVar7) & (u16)Regmap[tag].mask ;
            goto LAB_000a8e8a;
        }
        iVar4 = iVar4 + 4;
        *(u16 *)pbVar11 = (u16)*(u32 *)(src + iVar10 * 4);
        uVar7 = *(u32 *)(src + iVar10 * 4) >> 0x10;
        *(u16 *)(pbVar11 + 4) = (u16)(*(u32 *)(src + iVar10 * 4) >> 0x10);
        iVar10 = iVar17;
    } while ( true );
}

int IspRegSetINIT(iq_handle_t *handle)
{
    int i;
    int str = DBG_IQ_INIT_START + 1;
    int cnt = DBG_IQ_INIT_END - DBG_IQ_INIT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], str + i);
    return 0;
}

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DECOMP_START + 1;
    int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DECOMP_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_DECOMP] = 1;

    return 0;
}

int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_BNR_START + 1;
    int cnt = DBG_IQ_BNR_END - DBG_IQ_BNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_BNR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_BNR] = 1;

    {
        iNfinity6b0_reg_isp_bnr *isp_bnr_cfg = &handle->IspRegShd->Shd.isp_bnr_cfg;
        MS_S32 bnr_weicnt_slope;

        bnr_weicnt_slope = ((isp_bnr_cfg->reg_bnr_weicnt_y2 - isp_bnr_cfg->reg_bnr_weicnt_y1) * 256) / (isp_bnr_cfg->reg_bnr_weicnt_th2 - isp_bnr_cfg->reg_bnr_weicnt_th1);
        bnr_weicnt_slope = MINMAX(bnr_weicnt_slope, -0xFFFF, 0xFFFF);
        isp_bnr_cfg->reg_bnr_weicnt_slope = bnr_weicnt_slope;
        isp_bnr_cfg->reg_bnr_weicnt_slope_1 = bnr_weicnt_slope >> 16;
    }

    return 0;
}

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    int iVar7;
    int b;
    u32 tag;
    u32 uVar8;
    DrvIspShd_t *pDVar9;

    tag = 0x173;
    do
    {
        uVar8 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + iq_NR3D_offset[tag - 0x173],tag);
        tag = uVar8;
    } while (uVar8 != 0x1a9);
    handle->IspRegShd->dirty[1] = 1;
    pDVar9 = handle->IspRegShd;
    iVar7 = (u32)(pDVar9->Shd).isp_3dnr0_cfg.reg_ar_mot_th1 - (u32)(pDVar9->Shd).isp_3dnr0_cfg.reg_ar_mot_th0;
    if (iVar7 < 1)
    {
        iVar7 = 1;
    }
    iVar7 = ((int)(-0x1000) / (int)(iVar7));
    bVar2 = (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x5d));
    bVar3 = (pDVar9->Shd).isp_3dnr0_cfg.reg_ar_luma_th0;
    (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x5c)) = (char)iVar7;
    bVar4 = (pDVar9->Shd).isp_3dnr0_cfg.reg_ar_luma_th1;
    (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x5d)) = (u8)((u32)(iVar7 << 0x13) >> 0x1b) | bVar2 & 0xe0;
    iVar7 = (u32)bVar4 - (u32)bVar3;
    if (iVar7 < 1)
    {
        iVar7 = 1;
    }
    iVar7 = ((int)(-0x1000) / (int)(iVar7));
    bVar2 = (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x61));
    (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x60)) = (char)iVar7;
    (*((u8 *)&(pDVar9->Shd).isp_3dnr0_cfg + 0x61)) = (u8)((u32)(iVar7 << 0x13) >> 0x1b) | bVar2 & 0xe0;
    iVar7 = (u32)(pDVar9->Shd).isp_3dnr3_cfg.reg_pr_mot_th1 - (u32)(pDVar9->Shd).isp_3dnr3_cfg.reg_pr_mot_th0;
    if (iVar7 < 1)
    {
        iVar7 = 1;
    }
    iVar7 = ((int)(0x1000) / (int)(iVar7));
    bVar2 = (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x4d));
    (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x4c)) = (char)iVar7;
    b = (pDVar9->Shd).isp_3dnr3_cfg.reg_pr_contrast_th1 - (pDVar9->Shd).isp_3dnr3_cfg.reg_pr_contrast_th0;
    (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x4d)) = (u8)((u32)(iVar7 << 0x13) >> 0x1b) | bVar2 & 0xe0;
    if (b < 1)
    {
        b = 1;
    }
    iVar7 = ((int)(0x100) / (int)(b));
    bVar2 = (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x55));
    (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x54)) = (char)iVar7;
    (*((u8 *)&(pDVar9->Shd).isp_3dnr3_cfg + 0x55)) = (u8)((u32)(iVar7 << 0x17) >> 0x1f) | bVar2 & 0xfe;
    if (handle->IspRotate_En == IQ_ON)
    {
        (pDVar9->Shd).isp_3dnr3_cfg.reg_pr_en = 1;
    }
    if ((handle->doIP1st[2] == 0) && (cfg->data[0x10] != 0))
    {
        (pDVar9->Shd).isp_3dnr0_cfg.reg_1st_frame = 1;
        handle->doIP1st[2] = 1;
    }
    else
    {
        (pDVar9->Shd).isp_3dnr0_cfg.reg_1st_frame = 0;
    }
    return 0;
}

int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetOBC(iq_handle_t *handle, IQ_OBC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_OBC_START + 1;
    int cnt = DBG_IQ_OBC_END - DBG_IQ_OBC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_OBC] = 1;

    {
        iNfinity6b0_reg_isp_gain0 *isp_gain0_cfg = &handle->IspRegShd->ShdPerFrame.isp_gain0_cfg;

        MS_U32 OB_remainder;
        MS_U32 ISPGain;
        MS_U8 obc_aft_en;
        MS_U8 obc_bef_en;
        MS_U16 obc_gain_bef[4];
        MS_U16 obc_gain_aft[4];
        MS_U16 obc_offset_cur[4];
        MS_U32 obc_offset_bef[4];
        MS_U32 obc_offset_aft[4];

        if ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED) || (handle->IqInput->nMode == IQ_MODE_RGBIR))
        {
            isp_gain0_cfg->reg_isp_obc_en = 0;
        }
        else if (handle->IqInput->nMode == IQ_MODE_NORMAL)
        {
            ISPGain = handle->IqInput->nIspGain;

            obc_aft_en = handle->iq_sub.IQ_OBC.data[0];
            obc_offset_cur[0] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[4];
            obc_offset_cur[1] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[6];
            obc_offset_cur[2] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[8];
            obc_offset_cur[3] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[10];

            for (i = 0; i < 4; i++)
            {
                OB_remainder = (obc_offset_cur[i] * ISPGain) >> 10;
                if (OB_remainder > 1024)
                {
                    obc_offset_bef[i] = ((OB_remainder - 1024) << 10) / ISPGain;
                    obc_offset_aft[i] = OB_remainder - ((obc_offset_bef[i] * ISPGain) >> 10);
                }
                else
                {
                    obc_offset_bef[i] = 0;
                    obc_offset_aft[i] = OB_remainder;
                }
            }

            obc_gain_bef[0] = 1024;
            obc_gain_bef[1] = 1024;
            obc_gain_bef[2] = 1024;
            obc_gain_bef[3] = 1024;
            obc_gain_aft[0] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[12];
            obc_gain_aft[1] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[14];
            obc_gain_aft[2] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[16];
            obc_gain_aft[3] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[18];

            if (obc_aft_en)
            {
                obc_bef_en = 1;
                obc_aft_en = 1;
            }
            else
            {
                obc_bef_en = 0;
                obc_aft_en = 0;
            }

            isp_gain0_cfg->reg_isp_obc0_en = obc_bef_en;
            isp_gain0_cfg->reg_isp_obc0_r_ofst = obc_offset_bef[0];
            isp_gain0_cfg->reg_isp_obc0_gr_ofst = obc_offset_bef[1];
            isp_gain0_cfg->reg_isp_obc0_gb_ofst = obc_offset_bef[2];
            isp_gain0_cfg->reg_isp_obc0_b_ofst = obc_offset_bef[3];
            isp_gain0_cfg->reg_isp_obc0_r_gain = obc_gain_bef[0];
            isp_gain0_cfg->reg_isp_obc0_gr_gain = obc_gain_bef[1];
            isp_gain0_cfg->reg_isp_obc0_gb_gain = obc_gain_bef[2];
            isp_gain0_cfg->reg_isp_obc0_b_gain = obc_gain_bef[3];

            isp_gain0_cfg->reg_isp_obc_en = obc_aft_en;
            isp_gain0_cfg->reg_isp_obc_r_ofst = obc_offset_aft[0];
            isp_gain0_cfg->reg_isp_obc_gr_ofst = obc_offset_aft[1];
            isp_gain0_cfg->reg_isp_obc_gb_ofst = obc_offset_aft[2];
            isp_gain0_cfg->reg_isp_obc_b_ofst = obc_offset_aft[3];
            isp_gain0_cfg->reg_isp_obc_r_gain = obc_gain_aft[0];
            isp_gain0_cfg->reg_isp_obc_gr_gain = obc_gain_aft[1];
            isp_gain0_cfg->reg_isp_obc_gb_gain = obc_gain_aft[2];
            isp_gain0_cfg->reg_isp_obc_b_gain = obc_gain_aft[3];
        }
    }

    return 0;
}

int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg)
{
    int i;
    int str = DBG_IQ_OBC_P1_START + 1;
    int cnt = DBG_IQ_OBC_P1_END - DBG_IQ_OBC_P1_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_P1_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_OBC_P1] = 1;

    return 0;
}

int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_LSC_START + 1;
    int cnt = DBG_IQ_LSC_END - DBG_IQ_LSC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_LSC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_LSC] = 1;

    {
        iNfinity6b0_reg_isp_lsc *isp_lsc_cfg = &handle->IspRegShd->Shd.isp_lsc_cfg;

        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        int Dx, Dy, distance, log2_distance = 0;

        if (handle->iq_sub.IQ_LSC.data[8] == 0)
        {
            Dx = ImgWidth / 2;
            Dy = ImgHeight / 2;
            distance = Dx * Dx + Dy * Dy;
            while (distance > 1)
            {
                distance = distance >> 1;
                log2_distance++;
            }
            isp_lsc_cfg->reg_isp_lsc_center_x = Dx;
            isp_lsc_cfg->reg_isp_lsc_center_y = Dy;
            isp_lsc_cfg->reg_isp_lsc_shift = MINMAX(log2_distance - 8, 0, 31);
        }
    }

    return 0;
}

int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetALSC_MirrorFlipTbl(short unsigned int *src, short unsigned int *dst, IQ_ORIT orit_cur, unsigned char tblW, unsigned char tblH)
{
    int i, j;
    MS_U16 *pS = src, *pD = dst, *pTemp;

    if ((orit_cur == IQ_ORIT_M1F0R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[i * tblW + (tblW - 1 - j)];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if ((orit_cur == IQ_ORIT_M0F1R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[(tblH - 1 - i) * tblW + j];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if ((orit_cur == IQ_ORIT_M0F0R1) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[j * tblH + i] = pS[i * tblW + j];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if (pS != dst)
    {
        memcpy(dst, pS, tblW * tblH * sizeof(MS_U16));
    }

    return 0;
}

int IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    MS_U16 *para_u16Arr_src = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));
    MS_U16 *para_u16Arr_dst = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));

    if (MirrorFlip)
    {
        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[74], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[74], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));

        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[992], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[992], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));

        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[1910], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[1910], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
    }

    CamOsMemRelease(para_u16Arr_src);
    CamOsMemRelease(para_u16Arr_dst);

    return 0;
}

int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ALSC_START + 1;
    int cnt = DBG_IQ_ALSC_END - DBG_IQ_ALSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ALSC_offset[i], str + i);
    handle->IspRegShd->dirty[SHAD_ALSC] = 1;
    if ((cfg->data[0] == 1) && (handle->orit_cur != IQ_ORIT_M0F0R0))
        IspRegSetALSC_MirrorFlip(handle, handle->orit_cur);
    if (cfg->data[0] == 1)
        IspMLoadSetALSC(handle);
    {
        iNfinity6b0_reg_isp_alsc *isp_alsc_cfg = &handle->IspRegShd->Shd.isp_alsc_cfg;
        int scale_tbl_w = 0, scale_tbl_h = 0;
        MS_U16 i_del_x_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_X_LUT - DBG_IQ_ALSC_START - 1];
        MS_U16 i_del_y_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_Y_LUT - DBG_IQ_ALSC_START - 1];
        if (handle->IspRotate_En == IQ_ON)
        {
            isp_alsc_cfg->reg_alsc_portrait_en = 1;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblH;
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_x_lut], DBG_IQ_ALSC_DEL_Y_LUT);
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_y_lut], DBG_IQ_ALSC_DEL_X_LUT);
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_y_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_x_lut + i] * 16;
        }
        else
        {
            isp_alsc_cfg->reg_alsc_portrait_en = 0;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblW;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_x_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_y_lut + i] * 16;
        }
        isp_alsc_cfg->reg_asymlsc_scale_x = (scale_tbl_w << 10) / handle->IqInput->nCropSizeW;
        isp_alsc_cfg->reg_asymlsc_scale_y = (scale_tbl_h << 10) / handle->IqInput->nCropSizeH;
    }
    return 0;
}

int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HDR_START + 1;
    int cnt = DBG_IQ_HDR_END - DBG_IQ_HDR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HDR_offset[i], str + i);
    handle->IspRegShd->dirty[SHAD_HDR] = 1;
    {
        iNfinity6b0_reg_isp_hdr *isp_hdr_cfg = &handle->IspRegShd->Shd.isp_hdr_cfg;
        MS_U16 *dynamic_gain_tbl = handle->IqInput->pHDRDyn->nalignGain;
        MS_U16 sw_hdr_sensor_exp_ratio = *(MS_U16 *)&cfg->data[12] >> 10;
        MS_U16 sw_hdr_bin_x_min;
        MS_U16 sw_hdr_bin_x_max;
        static MS_U16 fin_gain = 1024;
        MS_U16 fin_gain_uptol = fin_gain * 3 / 2;
        MS_U16 fin_gain_lotol = fin_gain / 2;
        MS_U16 tmp_gain = 0;
        isp_hdr_cfg->reg_hdr_val_scaling = MINMAX(0x4000 / sw_hdr_sensor_exp_ratio, 0x100, 0x1FFF);
        sw_hdr_bin_x_min = isp_hdr_cfg->reg_hdr_bin_x_th1 = (isp_hdr_cfg->reg_hdr_val_scaling * 10) >> 10;
        sw_hdr_bin_x_max = isp_hdr_cfg->reg_hdr_bin_x_th2 = (isp_hdr_cfg->reg_hdr_val_scaling * 1000) >> 10;
        {
            MS_U16 bin_width;
            bin_width = sw_hdr_bin_x_max - sw_hdr_bin_x_min;
            isp_hdr_cfg->reg_hdr_bin_width_norm = MINMAX(0x10000 / (bin_width >> 4), 0x80, 0xFFFF);
        }
        cnt = 0;
        for (i = 0; i < 16; i++)
        {
            if ((dynamic_gain_tbl[i] > fin_gain_lotol) && (dynamic_gain_tbl[i] < fin_gain_uptol))
            {
                tmp_gain += dynamic_gain_tbl[i];
                cnt++;
            }
        }
        tmp_gain = (cnt != 0) ? tmp_gain / cnt : 1024;
        fin_gain = (fin_gain * 3 + tmp_gain) >> 2;
        isp_hdr_cfg->reg_hdr_dyn_ratio0 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio1 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio2 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio3 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio4 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio5 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio6 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio7 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio8 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio9 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio10 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio11 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio12 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio13 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio14 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio15 = fin_gain;
        isp_hdr_cfg->reg_hdr_nr_blend_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_edge_th2 - isp_hdr_cfg->reg_hdr_edge_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_ywt_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_ywt_th2 - isp_hdr_cfg->reg_hdr_ywt_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_motion_norm_factor = MIN(0x100000 / MAX(isp_hdr_cfg->reg_hdr_val_scaling, 1), 0xFFF);
        isp_hdr_cfg->reg_hdr_exp_ratio = MINMAX(sw_hdr_sensor_exp_ratio * 64, 0x80, 0xFFF);
        isp_hdr_cfg->reg_hdr_ob_add_oft_r = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_gr = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_gb = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_b = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_r = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_r_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gr = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gr_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gb = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gb_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_b = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_b_1 = 0;
        isp_hdr_cfg->reg_hdr_long_obc_en = 0;
        isp_hdr_cfg->reg_hdr_short_obc_en = 0;
        isp_hdr_cfg->reg_hdr_long_wbg_en = 1;
        isp_hdr_cfg->reg_hdr_short_wbg_en = 1;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_r = handle->IqInput->nAwbRx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_gr = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_gb = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_b = handle->IqInput->nAwbBx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_r = handle->IqInput->nAwbRx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_gr = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_gb = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_b = handle->IqInput->nAwbBx1024;
        isp_hdr_cfg->reg_hdr_short_yc_up = 0xFFF / sw_hdr_sensor_exp_ratio;
        isp_hdr_cfg->reg_hdr_long_clip_ub = (isp_hdr_cfg->reg_hdr_val_scaling * 0xFFF + 512) >> 10;
        isp_hdr_cfg->reg_hdr_short_clip_ub = MINMAX((fin_gain << 16) / 1024, 0, 0xFFFF);
    }
    return 0;
}

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_16to12_START + 1;
    int cnt = DBG_IQ_GAMA_16to12_END - DBG_IQ_GAMA_16to12_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_16to12_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_GAMA_16to12] = 1;

    return 0;
}

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DPC_START + 1;
    int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DPC_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_DPC] = 1;

    return 0;
}

int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg)
{
    return 0;
}

int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ANTICT_START + 1;
    int cnt = DBG_IQ_ANTICT_END - DBG_IQ_ANTICT_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ANTICT_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_ANTICT] = 1;

    return 0;
}

int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_RGBIR_START + 1;
    int cnt = DBG_IQ_RGBIR_END - DBG_IQ_RGBIR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_RGBIR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_RGBIR] = 1;

    return 0;
}

void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadow_t *handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
    u16 u16temp;
    u8 u8Mode;

    u8 u8BoxNumSet[3][4][2] = { {{8, 5}, {16, 9}, {24, 14}, {30, 17}}, {{4, 3}, {8, 6}, {16, 12}, {24, 18}}, {{4, 4}, {8, 8}, {16, 16}, {24, 24}}, };
    u8BoxNum = (u8BoxNum > 0) ? (MIN(u8BoxNum, 4) - 1) : 0;
    if (u16Width >= u16Height)
    {
        u16temp = (u16Height << 4) / u16Width;
        u8Mode = (u16temp < 10) ? 0 : (u16temp < 13) ? 1 : 2;
        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = u8BoxNumSet[u8Mode][u8BoxNum][0] - 1;
        handle->isp_wdr1_cfg.reg_wdr_boxw = (u16Width - 1 + u8BoxNumSet[u8Mode][u8BoxNum][0]) / u8BoxNumSet[u8Mode][u8BoxNum][0];
        handle->isp_wdr1_cfg.reg_wdr_boxh = handle->isp_wdr1_cfg.reg_wdr_boxw;
        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = (u16Height + (handle->isp_wdr1_cfg.reg_wdr_boxw >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxw - 1;
    }
    else
    {
        u16temp = (u16Width << 4) / u16Height;
        u8Mode = (u16temp < 10) ? 0 : (u16temp < 13) ? 1 : 2;
        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = u8BoxNumSet[u8Mode][u8BoxNum][0] - 1;
        handle->isp_wdr1_cfg.reg_wdr_boxh = (u16Height - 1 + u8BoxNumSet[u8Mode][u8BoxNum][0]) / u8BoxNumSet[u8Mode][u8BoxNum][0];
        handle->isp_wdr1_cfg.reg_wdr_boxw = handle->isp_wdr1_cfg.reg_wdr_boxh;
        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = (u16Width + (handle->isp_wdr1_cfg.reg_wdr_boxh >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxh - 1;
    }
    handle->isp_wdr1_cfg.reg_wdr_reci_mw = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxw;
    handle->isp_wdr1_cfg.reg_wdr_reci_mh = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxh;
    handle->isp_wdr0_cfg.reg_wdr_winw = handle->isp_wdr1_cfg.reg_wdr_boxw / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_winh = handle->isp_wdr1_cfg.reg_wdr_boxh / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_reci_ww = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winw;
    handle->isp_wdr0_cfg.reg_wdr_reci_wh = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winh;
}

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    MS_U32 tag;
    u16 *puVar2;

    puVar2 = iq_WDRLOC_offset;
    for (tag = 0x26e; tag < 0x28e; tag++)
    {
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar2,tag);
        puVar2 = puVar2 + 1;
    }
    if (cfg->data[0] == 1)
        IspMLoadSetWDRLOC(handle);
    handle->IspRegShd->dirty[0x12] = 1;
    handle->IspRegShd->dirty[0x1a] = 1;
    IspRegSetWDRLOC_LocalSizeEX (&handle->IspRegShd->Shd,(u16)handle->IqInput->nCropSizeW, (u16)handle->IqInput->nCropSizeH,cfg->data[2],3);
    if ((handle->doIP1st[0x14] == 0) && (cfg->data[0] == 1))
    {
        (handle->IspRegShd->Shd).isp_wdr1_cfg.reg_wdr_frame_1st_en = 1;
        handle->doIP1st[0x14] = 1;
    }
    else
        (handle->IspRegShd->Shd).isp_wdr1_cfg.reg_wdr_frame_1st_en = 0;
    return 0;
}

int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SpikeNR_START + 1;
    int cnt = DBG_IQ_SpikeNR_END - DBG_IQ_SpikeNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SpikeNR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_SpikeNR] = 1;

    {
        iNfinity6b0_reg_isp_ct_spk *isp_ct_spk_cfg = &handle->IspRegShd->Shd.isp_ct_spk_cfg;

        isp_ct_spk_cfg->reg_spk_blend_slope0 = (isp_ct_spk_cfg->reg_spk_blend_out0 * 1024) / isp_ct_spk_cfg->reg_spk_blend_in0;
        isp_ct_spk_cfg->reg_spk_blend_slope1 = ((isp_ct_spk_cfg->reg_spk_blend_out1 - isp_ct_spk_cfg->reg_spk_blend_out0) * 1024) / (isp_ct_spk_cfg->reg_spk_blend_in1 - isp_ct_spk_cfg->reg_spk_blend_in0);
        isp_ct_spk_cfg->reg_spk_blend_slope2 = ((isp_ct_spk_cfg->reg_spk_blend_out2 - isp_ct_spk_cfg->reg_spk_blend_out1) * 1024) / (isp_ct_spk_cfg->reg_spk_blend_in2 - isp_ct_spk_cfg->reg_spk_blend_in1);
        isp_ct_spk_cfg->reg_spk_blend_slope3 = ((isp_ct_spk_cfg->reg_spk_blend_out3 - isp_ct_spk_cfg->reg_spk_blend_out2) * 1024) / (isp_ct_spk_cfg->reg_spk_blend_in3 - isp_ct_spk_cfg->reg_spk_blend_in2);
        isp_ct_spk_cfg->reg_spk_blend_slope4 = ((isp_ct_spk_cfg->reg_spk_blend_out4 - isp_ct_spk_cfg->reg_spk_blend_out3) * 1024) / (isp_ct_spk_cfg->reg_spk_blend_in4 - isp_ct_spk_cfg->reg_spk_blend_in3);
        isp_ct_spk_cfg->reg_spk_blend_slope5 = ((1024 - isp_ct_spk_cfg->reg_spk_blend_out4) * 1024) / (600 - isp_ct_spk_cfg->reg_spk_blend_in4);
    }

    return 0;
}

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SDC_START + 1;
    int cnt = DBG_IQ_SDC_END - DBG_IQ_SDC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SDC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_SDC] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetSDC(handle);
    }

    {
        iNfinity6b0_reg_isp_dpc *isp_dpc_cfg = &handle->IspRegShd->Shd.isp_dpc_cfg;

        isp_dpc_cfg->reg_def_pix_crop_x_end = handle->IqInput->nCropSizeW - 1;
        isp_dpc_cfg->reg_def_pix_crop_y_end = handle->IqInput->nCropSizeH - 1;
    }

    return 0;
}

int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DM_START + 1;
    int cnt = DBG_IQ_DM_END - DBG_IQ_DM_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_DM] = 1;

    return 0;
}

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_CCM_START + 1;
    int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_CCM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_CCM] = 1;

    return 0;
}

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HSV_START + 1;
    int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HSV_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_HSV] = 1;

    return 0;
}

int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_C2A_ISP_START + 1;
    int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_C2A_ISP_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_GAMA_C2A_ISP] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetGAMA_C2A_ISP(handle);
    }

    return 0;
}

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    int i;
    int str = DBG_IQ_R2Y_START + 1;
    int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_R2Y_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_R2Y] = 1;

    return 0;
}

int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg)
{
    return 0;
}

int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg)
{
    return 0;
}

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    MS_U32 tag;
    DrvIspShd_t *pDVar6;
    u16 *puVar7;

    for (tag = 0x2d4; tag < 0x315; tag++)
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE_offset[tag - 0x2d4], tag);
    handle->IspRegShd->dirty[0x1f] = 1;
    pDVar6 = handle->IspRegShd;
    (pDVar6->Shd).isp_yee1_cfg.reg_ynr_dg_en = 1;
    uVar3 = handle->IqInput->nCropSizeW;
    uVar4 = handle->IqInput->nCropSizeH;
    (pDVar6->Shd).isp_yee1_cfg.reg_ynr_orient = 0;
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa0) = 0;
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa4) = 0;
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa1) = (*((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa1)) & 0xe0;
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa5) = *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa5) & 0xe0;
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa8) = (s8)((uVar3 << 0x17) >> 0x18);
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa9) = *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xa9) & 0xe0 | (u8)((uVar3 << 0x12) >> 0x1b);
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xac) = (s8)((uVar4 << 0x17) >> 0x18);
    *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xad) = *((u8 *)&(pDVar6->Shd).isp_yee1_cfg + 0xad) & 0xe0 | (u8)((uVar4 << 0x12) >> 0x1b);
    iVar2 = ((int)(0x7c00) / (int)(uVar3 >> 1));
    if (0x1e < iVar2)
        iVar2 = 0x1f;
    (pDVar6->Shd).isp_yee1_cfg.reg_ynr_rate_x = iVar2;
    iVar2 = ((int)(0x7c00) / (int)(uVar4 >> 1));
    if (0x1e < iVar2)
        iVar2 = 0x1f;
    (pDVar6->Shd).isp_yee1_cfg.reg_ynr_rate_y = iVar2;
    return 0;
}

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SIIR_START + 1;
    int cnt = DBG_IQ_SIIR_END - DBG_IQ_SIIR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SIIR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_SIIR] = 1;

    return 0;
}

int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg)
{
    return 0;
}

int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_PFC_START + 1;
    int cnt = DBG_IQ_PFC_END - DBG_IQ_PFC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_PFC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_PFC] = 1;

    {
        iNfinity6b0_reg_isp_bpfc *isp_bpfc_cfg = &handle->IspRegShd->Shd.isp_bpfc_cfg;
        iNfinity6b0_reg_isp_gain0 *isp_gain0_cfg = &handle->IspRegShd->ShdPerFrame.isp_gain0_cfg;

        if (handle->IqInput->nMode == IQ_MODE_HDR)
        {
            isp_bpfc_cfg->reg_pfc_obc_r = 0;
            isp_bpfc_cfg->reg_pfc_obc_gr = 0;
            isp_bpfc_cfg->reg_pfc_obc_gb = 0;
            isp_bpfc_cfg->reg_pfc_obc_b = 0;
            isp_bpfc_cfg->reg_pfc_wbg_r = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_gr = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_gb = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_b = 1024;
            isp_bpfc_cfg->reg_pfc_div_val_r = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_gr = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_gb = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_b = 4096;
        }
        else
        {
            isp_bpfc_cfg->reg_pfc_obc_r = isp_gain0_cfg->reg_isp_obc_r_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_gr = isp_gain0_cfg->reg_isp_obc_gr_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_gb = isp_gain0_cfg->reg_isp_obc_gb_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_b = isp_gain0_cfg->reg_isp_obc_b_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_wbg_r = handle->IqInput->nAwbRx1024;
            isp_bpfc_cfg->reg_pfc_wbg_gr = handle->IqInput->nAwbGx1024;
            isp_bpfc_cfg->reg_pfc_wbg_gb = handle->IqInput->nAwbGx1024;
            isp_bpfc_cfg->reg_pfc_wbg_b = handle->IqInput->nAwbBx1024;
            isp_bpfc_cfg->reg_pfc_div_val_r = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_r;
            isp_bpfc_cfg->reg_pfc_div_val_gr = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_gr;
            isp_bpfc_cfg->reg_pfc_div_val_gb = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_gb;
            isp_bpfc_cfg->reg_pfc_div_val_b = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_b;
        }

        if (handle->IspRotate_En == IQ_ON)
        {
            isp_bpfc_cfg->reg_insrc_mode = 0;
            isp_bpfc_cfg->reg_gsat_switch = 0;
        }
        else
        {
            isp_bpfc_cfg->reg_insrc_mode = 1;
        }
    }

    return 0;
}

int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    MS_U32 tag;
    u16 *puVar2;

    puVar2 = iq_GNR_offset;
    for (tag = 0x349; tag < 0x35b; tag++)
    {
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar2,tag);
        puVar2 = puVar2 + 1;
    }
    handle->IspRegShd->dirty[0x2c] = 1;
    return 0;
}

int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_UVM_START + 1;
    int cnt = DBG_IQ_UVM_END - DBG_IQ_UVM_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_UVM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_UVM] = 1;

    return 0;
}

int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return 0;
}

int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ADJUV_START + 1;
    int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ADJUV_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_ADJUV] = 1;

    return 0;
}

int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_MXNR_START + 1;
    int cnt = DBG_IQ_MXNR_END - DBG_IQ_MXNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_MXNR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_MXNR] = 1;

    return 0;
}

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YUVGAMA_START + 1;
    int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YUVGAMA_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_YUVGAMA] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetYUVGAMA(handle);
    }

    return 0;
}

int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YCUVM10_START + 1;
    int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YCUVM10_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YCUVM10_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_YCUVM10] = 1;

    return 0;
}

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    int i;
    int str = DBG_IQ_COLORTRANS_START + 1;
    int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_COLORTRANS_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_COLORTRANS] = 1;

    return 0;
}

int IspMLoadSetFPN(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetFPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetALSC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    int iVar3;
    MS_U8 *pMVar4;
    int iVar5;

    pMVar1 = (handle->iq_sub).IQ_ALSC.data + 0x48;
    pMVar2 = (handle->iq_sub).IQ_ALSC.data + 0x3de;
    pMVar4 = (handle->iq_sub).IQ_ALSC.data + 0x774;
    iVar3 = 0;
    for (iVar5 = 0; iVar5 < (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH; iVar5 = iVar5 + 1)
    {
        pMVar1 = pMVar1 + 2;
        (handle->MloadShd->Shd).i6b0_gain_alsc[iVar3] = *(u16 *)pMVar1;
        pMVar2 = pMVar2 + 2;
        (handle->MloadShd->Shd).i6b0_gain_alsc[iVar3 + 1] = *(u16 *)pMVar2;
        pMVar4 = pMVar4 + 2;
        (handle->MloadShd->Shd).i6b0_gain_alsc[iVar3 + 2] = *(u16 *)pMVar4;
        (handle->MloadShd->Shd).i6b0_gain_alsc[iVar3 + 3] = 0;
        iVar3 = iVar3 + 4;
    }
    handle->MloadShd->dirty[0] = 1;
    return 0;
}

int IspMLoadSetALSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetWDRLOC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;

    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        pMVar1 = (handle->iq_sub).IQ_WDRLOC.data + 0x1ee;
    }
    else
    {
        pMVar1 = (handle->iq_sub).IQ_RGBIR.data + 0x2a;
    }
    memcpy((handle->MloadShd->Shd).i6b0_wdr_fmap,pMVar1 + 0x46,0x200);
    handle->MloadShd->dirty[4] = 1;
    return 0;
}

int IspMLoadSetSDC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    int iVar2;
    int iVar3;

    pMVar1 = (handle->iq_sub).IQ_SDC.data + 10;
    iVar2 = 0;
    do
    {
        iVar3 = iVar2 + 1;
        pMVar1 = pMVar1 + 2;
        (handle->MloadShd->Shd).i6b0_sdc[iVar2] = *(u16 *)pMVar1;
        iVar2 = iVar3;
    } while (iVar3 != 0x200);
    handle->MloadShd->dirty[2] = 1;
    return 0;
}

int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    int iVar3;
    int iVar4;
    IQ_GAMA_C2A_ISP_CFG *pIVar5;

    pIVar5 = &(handle->iq_sub).IQ_GAMA_C2A_ISP;
    pMVar1 = (handle->iq_sub).IQ_GAMA_C2A_ISP.data + 0x200;
    pMVar2 = (handle->iq_sub).IQ_GAMA_C2A_ISP.data + 0x400;
    iVar3 = 0;
    do
    {
        pIVar5 = (IQ_GAMA_C2A_ISP_CFG *)(pIVar5->data + 2);
        (handle->MloadShd->Shd).i6b0_gma12to10[iVar3] = *(u16 *)pIVar5->data;
        pMVar1 = pMVar1 + 2;
        (handle->MloadShd->Shd).i6b0_gma12to10[iVar3 + 1] = *(u16 *)pMVar1;
        pMVar2 = pMVar2 + 2;
        (handle->MloadShd->Shd).i6b0_gma12to10[iVar3 + 2] = *(u16 *)pMVar2;
        iVar4 = iVar3 + 4;
        (handle->MloadShd->Shd).i6b0_gma12to10[iVar3 + 3] = 0;
        iVar3 = iVar4;
    } while (iVar4 != 0x400);
    handle->MloadShd->dirty[5] = 1;
    return 0;
}

int IspMLoadSetYUVGAMA(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    DrvMloadShd_t **ppDVar3;
    int iVar4;
    int iVar5;

    pMVar1 = (handle->iq_sub).IQ_YUVGAMA.data + 2;
    ppDVar3 = &handle->MloadShd;
    iVar5 = 3;
    do
    {
        pMVar1 = pMVar1 + 2;
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5 + -1] = *(u16 *)pMVar1;
        iVar4 = iVar5 + 4;
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5] = 0;
        iVar5 = iVar4;
    } while (iVar4 != 0x403);
    pMVar1 = (handle->iq_sub).IQ_YUVGAMA.data + 0x304;
    pMVar2 = (handle->iq_sub).IQ_YUVGAMA.data + 0x204;
    iVar5 = 0;
    do
    {
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5] = *(u16 *)pMVar2;
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5 + 1] = *(u16 *)pMVar1;
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5 + 0x200] = *(u16 *)pMVar2;
        iVar4 = iVar5 + 4;
        ((*ppDVar3)->Shd).i6b0_yuv_gma[iVar5 + 0x201] = *(u16 *)pMVar1;
        pMVar1 = pMVar1 + 2;
        pMVar2 = pMVar2 + 2;
        iVar5 = iVar4;
    } while (iVar4 != 0x200);
    (*ppDVar3)->dirty[1] = 1;
    return 0;
}
