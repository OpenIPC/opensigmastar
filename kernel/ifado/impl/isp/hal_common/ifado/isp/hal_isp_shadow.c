#include "../ifado_reg_dsc_dec0.h"
#include "../ifado_reg_dsc_dec1.h"
#include "../ifado_reg_dsc_enc0.h"
#include "../ifado_reg_dsc_enc1.h"
#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dmag_fbc.h"
#include "../ifado_reg_isp_dmag_fbd.h"
#include "../ifado_reg_isp_dmagr.h"
#include "../ifado_reg_isp_dmagw.h"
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
#include "../ifado_reg_isp_gain0.h"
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
#include "../ifado_reg_isp_vif.h"
#include "../ifado_reg_isp_wdma420.h"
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
#include "../ifado_reg_isp_ldc.h"
#include "../ifado_reg_sgrdma.h"
#include "../ifado_reg_sgrgrp.h"
#include "../ifado_reg_sgwdma.h"
#include "../ifado_reg_sgwgrp.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../hal_isp.h"
#include "../hal_isp_private.h"
#include "../../drv_ms_isp_general.h"
#include "../hal_isp_shadow.h"
#include "../hal_reg_rw.h"

#define ISP_HND(hnd) ((IspHalHandle_t *)(hnd))
#define ISP_REG_WM(base, reg, val) _ISP_REG_WM(base, reg, val)
#define _ISP_REG_WM(base, off, mask, val) IspRegWM(ISP_HND(hnd), (void *)(base), off, val, mask)
#define ISP_SHD_WRITE(dest, src, start, end) _HalIspRegW(hnd, (unsigned short *)(dest) + (start), (unsigned short *)(src) + (start), (unsigned short *)(src) + (end))
#define ISP_WBG_CLAMP(v, max) (((v) >= (max)) ? (max) : (v))

#define ALSC_REG_COEF_BUF_ADR 0x8E, 0x00FF
#define ALSC_REG_COEF_BUF_RE 0x8E, 0x0400
#define ALSC_REG_COEF_BUF_WD 0x8A, 0xFFFF
#define ALSC_REG_COEF_BUF_WD_1 0x8C, 0xFFFF
#define ALSC_REG_COEF_BUF_WE 0x8E, 0x0200
#define ALSC_REG_EN_ALSC 0x80, 0x0001
#define CI_REG_DEMOIRE_EN 0x00, 0x0010
#define CI_REG_DEMOSAIC_HBLANK 0x02, 0xFFFF
#define CT_SPK_REG_CI_ANTI_CT_EN 0x00, 0x0001
#define CT_SPK_REG_SPIKE_NR_EN 0x40, 0x0001
#define DECOMP_REG_DECOMP_EN 0x00, 0x0001
#define DNR03_REG_COMPRESS_EDGEFISRT_ENABLE 0x62, 0x0008
#define DNR03_REG_COMPRESS_EDGEFISRT_FINALTH 0x64, 0x0FFF
#define DNR03_REG_COMPRESS_EDGEMIN_RATIO 0x68, 0x00FF
#define DNR03_REG_COMPRESS_EDGEMIN_TH 0x66, 0x0FFF
#define DNR03_REG_DPCM_PMIN_LSB_UPDATE_EN 0x62, 0x0080
#define DNR03_REG_DPCM_STEPSIZE_EXPANSION_EN 0x62, 0x0060
#define DNR03_REG_EDGE_DIFFMIN_TH 0x6A, 0x0FFF
#define DOBC_REG_DOBC_EN 0x00, 0x0001
#define DPC_REG_DEFPIXEL_STILL_EN 0xD4, 0x0001
#define DPC_REG_DPC_DARK_EN 0x00, 0x0040
#define DPC_REG_DPC_LIGHT_EN 0x00, 0x0020
#define EE_REG_444TO422_MD 0x8A, 0x0001
#define EE_REG_C_FILTER 0x8A, 0x0007
#define EE_REG_IPM_H_MIRROR 0x8A, 0x0008
#define FPN_REG_FPN_DF_BUF_ADR 0x8E, 0x00FF
#define FPN_REG_FPN_DF_BUF_RE 0x8E, 0x0400
#define FPN_REG_FPN_DF_BUF_WD 0x8A, 0xFFFF
#define FPN_REG_FPN_DF_BUF_WD_1 0x8C, 0xFFFF
#define FPN_REG_FPN_DF_BUF_WE 0x8E, 0x0200
#define FPN_REG_FPN_EN 0x80, 0x0001
#define GAIN0_REG_ISP_OBC0_EN 0x00, 0x0001
#define GAIN0_REG_ISP_OBC_EN 0xA0, 0x0001
#define GAIN0_REG_ISP_POST_WBG_EN 0x80, 0x0001
#define GAIN0_REG_ISP_PRE_WBG_EN 0x60, 0x0001
#define GAIN1_REG_ISP_OBC1_EN 0x00, 0x0001
#define HDR_REG_HDR_LONG_WBG_GAIN_B 0xD2, 0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_GB 0xD0, 0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_GR 0xCE, 0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_R 0xCC, 0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_B 0xE4, 0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_GB 0xE2, 0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_GR 0xE0, 0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_R 0xDE, 0x3FFF
#define ISP0_REG_MASK_ISP_MISC_FRAME_DONE 0x46, 0x0001
#define LOG_REG_GAMMA16TO12_EN 0x00, 0x0001
#define LSC_REG_LSC_EN 0x00, 0x0001
#define MLNR0_REG_MLNR_EN 0x00, 0x0001
#define MLNR0_REG_MLNR_STR_BY_ROI_EN 0x00, 0x0040
#define PXL0_REG_HSY_EN 0x40, 0x0001
#define PXL0_REG_HSY_HUE_EN 0x40, 0x0002
#define PXL0_REG_HSY_LUMA_EN 0x40, 0x0008
#define PXL0_REG_HSY_SAT_EN 0x40, 0x0004
#define PXL0_REG_ISP_CC_CMC_EN 0x00, 0x0001
#define PXL1_REG_ISP_GAMMA_12TO10_EN 0x00, 0x0001
#define PXL1_REG_YUV422IN_EN 0x60, 0x0001
#define SHP0_REG_SIIR_EN 0x00, 0x0001
#define SHP_REG_SIIR_EN 0x00, 0x0001
#define TNR_REG_A0_6 0xA0, 0x0040
#define TNR_REG_AA_10 0xAA, 0x0400
#define TNR_REG_AA_11 0xAA, 0x0800
#define TNR_REG_AA_6 0xAA, 0x0040
#define TNR_REG_B0_3 0xB0, 0x0008
#define TNR_REG_B0_6 0xB0, 0x0040
#define TNR_REG_COMPRESS_EDGEFIRST_ENABLE 0xAA, 0x0100
#define TNR_REG_COMPRESS_EDGEFIRST_FINALTH 0xA8, 0x03FF
#define TNR_REG_COMPRESS_EDGEMIN_RATIO 0xAA, 0x0003
#define TNR_REG_COMPRESS_EDGEMIN_TH 0xA6, 0x03FF
#define TNR_REG_DPCM_PMIN_LSB_UPDATE_EN 0xAA, 0x0080
#define TNR_REG_DPCM_STEPSIZE_EXPANSION 0xAA, 0x0030
#define TNR_REG_EDGE_DIFFMIN_TH 0xA4, 0x03FF
#define TNR_REG_EG_PMIN_LSB_UPDATE_EN 0xAA, 0x0200
#define TNR_REG_TNR_STR_C 0x62, 0x7F00
#define TNR_REG_TNR_STR_Y 0x62, 0x007F
#define WDR0_REG_WDR_BYPASS 0x00, 0x0002
#define WDR0_REG_WDR_EFR_BASE 0x06, 0xC000
#define WDR0_REG_WDR_EFR_RATIO 0x06, 0x0FFF
#define WDR0_REG_WDR_EF_BASE 0x04, 0xC000
#define WDR0_REG_WDR_EF_RATIO 0x04, 0x0FFF
#define WDR0_REG_WDR_EN 0x00, 0x0001
#define WDR1_REG_WDR_BG1_SIGMA_0_MSK 0x00, 0x0001
#define XNR_PFC_REG_PFC_EN 0x80, 0x0001
#define XNR_PFC_REG_XNR_EN 0x00, 0x0001
#define XNR_REG_PFC_EN 0x80, 0x0001
#define XNR_REG_XNR_EN 0x00, 0x0001
#define YEE00_REG_YEE_EN 0x00, 0x0001
#define YEE00_REG_YEE_ROI_EN 0x00, 0x0020
#define YEE0_REG_YEE_EN 0x00, 0x0001
#define YEE10_REG_YEE_EN 0x00, 0x0001
#define YEE10_REG_YEE_ROI_EN 0x00, 0x0020
#define YUV_REG_ADJ_UV_BY_S_OPT 0x40, 0x000C
#define YUV_REG_ADJ_UV_BY_Y_EN 0x40, 0x0001
#define YUV_REG_MIX_EN 0xD0, 0x0001
#define YUV_REG_YC10UVM10_EN 0xC0, 0x0001
#define YUV_REG_YUV_GAMMA_EN 0x80, 0x0001
#define YUV_REG_YUV_GAMMA_ROI_EN 0x80, 0x0080

static int _HalIspRegW(HAL_ISP_HANDLE hnd, u16 *dest, u16 *src_start, u16 *src_end);
static void _HalIspIqWbPrePostGainCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost);
int HalIspApplyOBCb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDPC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySpikeNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIspApplyBSNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyANTICT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFalseColor(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDECOMP(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFPN(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFPNP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBCP2(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama16to16Isp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGamaC2CP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyALSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyALSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHDR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHDR16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySDC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyNM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyPostDN(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyWdrLoc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIspSetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIspGetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIspApplyWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspReadWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage);
int HalIspApply3DNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIspApply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIspApplyCCM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHSV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCCT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyROI(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYEE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYEE1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySIIR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyPFC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLCE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDLC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyUVC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyIXC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFCC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyACK(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyAdjUv(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyMXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYuvGama(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCUVM10(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyColorTrans(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama12to16(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyUVM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDS(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDEFOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCLPF(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspIqInitCfg(HAL_ISP_HANDLE hnd);
int HalIspApplyIspBypassMode(HAL_ISP_HANDLE hnd);
int HalIspIqWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg);
int HalIspIqWbgLscAlscSrcSel(HAL_ISP_HANDLE hnd, u8 wbg_cource);
int HalIspIqInitCfgCameraOpen(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

static IspRegIndexTableWM_t stApplyDOBC1RegTable[11] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x8},
    {0xa0, 0xffff},
    {0xa2, 0xffff},
    {0xa4, 0xffff},
    {0xa6, 0xffff},
    {0x80, 0x3fff},
    {0x82, 0x3fff},
    {0x84, 0x3fff},
    {0x86, 0x3fff},
};

static IspRegIndexTableWM_t stApplyDOBC0RegTable[11] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x8},
    {0xa0, 0xffff},
    {0xa2, 0xffff},
    {0xa4, 0xffff},
    {0xa6, 0xffff},
    {0x80, 0x3fff},
    {0x82, 0x3fff},
    {0x84, 0x3fff},
    {0x86, 0x3fff},
};

static IspRegIndexTableWM_t stApplyDPCRegTable0[67] = {
    {0x0, 0x1},
    {0x0, 0x20},
    {0x0, 0x40},
    {0x0, 0x100},
    {0x0, 0x200},
    {0xa, 0x1},
    {0xa, 0x2},
    {0xa, 0x4},
    {0xa, 0x8},
    {0xa, 0x10},
    {0xa, 0x100},
    {0xa, 0x200},
    {0xa, 0x400},
    {0xa, 0x800},
    {0xa, 0x1000},
    {0x20, 0xfff},
    {0x22, 0xfff},
    {0x24, 0xfff},
    {0x26, 0xfff},
    {0x28, 0xfff},
    {0x2a, 0xfff},
    {0x2c, 0xfff},
    {0x2e, 0xfff},
    {0x30, 0xfff},
    {0x32, 0xfff},
    {0x34, 0xfff},
    {0x36, 0xfff},
    {0x38, 0xfff},
    {0x3a, 0xfff},
    {0x3c, 0xfff},
    {0x3e, 0x7ff},
    {0x40, 0x7ff},
    {0x42, 0x7ff},
    {0x44, 0x7ff},
    {0x46, 0x7ff},
    {0x48, 0xffff},
    {0x4a, 0xffff},
    {0x4c, 0xffff},
    {0x4e, 0xffff},
    {0x50, 0xffff},
    {0x52, 0xffff},
    {0x54, 0xfff},
    {0x56, 0xfff},
    {0x58, 0xfff},
    {0x5a, 0xfff},
    {0x5c, 0xfff},
    {0x5e, 0x7ff},
    {0x60, 0x7ff},
    {0x62, 0x7ff},
    {0x64, 0x7ff},
    {0x66, 0x7ff},
    {0x68, 0xffff},
    {0x6a, 0xffff},
    {0x6c, 0xffff},
    {0x6e, 0xffff},
    {0x70, 0xffff},
    {0x72, 0xffff},
    {0xa0, 0x1},
    {0xa0, 0x2},
    {0xa0, 0x4},
    {0xa0, 0x8},
    {0xa0, 0x10},
    {0xa2, 0xf},
    {0xa2, 0xf0},
    {0xa2, 0xf00},
    {0xa2, 0xf000},
    {0xa4, 0xf},
};

static IspRegIndexTableWM_t stApplySpikeNRRegTable[23] = {
    {0x40, 0x1},
    {0x40, 0x2},
    {0x42, 0x1f},
    {0x40, 0x30},
    {0x80, 0xf},
    {0x82, 0x7f},
    {0x82, 0x7f00},
    {0x84, 0x7f},
    {0x84, 0x7f00},
    {0x86, 0x7f},
    {0x86, 0x7f00},
    {0x88, 0x7f},
    {0x88, 0x7f00},
    {0x8a, 0x7f},
    {0x8a, 0x7f00},
    {0x8c, 0x7f},
    {0x8c, 0x7f00},
    {0x8e, 0x7f},
    {0x8e, 0x7f00},
    {0x90, 0x7f},
    {0xc2, 0x1f},
    {0xc2, 0xf00},
    {0xc4, 0x7f},
};

static IspRegIndexTableWM_t stApplyDMRegTable[36] = {
    {0x0, 0x1},
    {0x0, 0x10},
    {0x0, 0x40},
    {0x0, 0x100},
    {0x0, 0x400},
    {0x0, 0x3000},
    {0x0, 0x8000},
    {0x4, 0x3f},
    {0x6, 0x1f},
    {0x8, 0x3f},
    {0xa, 0xf},
    {0xc, 0x7},
    {0xc, 0x70},
    {0xc, 0x700},
    {0xc, 0x7000},
    {0xe, 0x7},
    {0xe, 0x70},
    {0xe, 0x700},
    {0xe, 0x7000},
    {0x36, 0x7},
    {0x38, 0xff},
    {0x3a, 0x1},
    {0x3a, 0x2},
    {0x3a, 0x4},
    {0x3a, 0x70},
    {0x3c, 0xff},
    {0x3e, 0x1f},
    {0x40, 0x7},
    {0x42, 0xff},
    {0x44, 0x1f},
    {0x46, 0x7},
    {0x46, 0x70},
    {0x46, 0x700},
    {0x48, 0xff},
    {0x48, 0xff00},
    {0x4a, 0xff},
};

static IspRegIndexTableWM_t stApplyGammaC2ARegTable[3] = {
    {0x0, 0x1},
    {0x4, 0x1},
    {0x6, 0x3ff},
};

static IspRegIndexTableWM_t stApplyANTICTRegTable[23] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x4},
    {0x0, 0x8},
    {0x8, 0xff},
    {0xa, 0xff},
    {0xc, 0xfff},
    {0xe, 0xf},
    {0x10, 0x7f},
    {0x10, 0x7f00},
    {0x12, 0x7f},
    {0x12, 0x7f00},
    {0x14, 0x7f},
    {0x14, 0x7f00},
    {0x16, 0x7f},
    {0x16, 0x7f00},
    {0x18, 0x7f},
    {0x18, 0x7f00},
    {0x1a, 0x7f},
    {0x1a, 0x7f00},
    {0x1c, 0x7f},
    {0x1c, 0x7f00},
    {0x1e, 0x7f},
};

static IspRegIndexTableWM_t stApplyDECOMPIsp6RegTable[2] = {
    {0x0, 0x1},
    {0x78, 0x3},
};

static IspRegIndexTableWM_t stApplyLSCRegTable[8] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x2, 0x1fff},
    {0x4, 0x1fff},
    {0x6, 0x1f},
    {0x8, 0xff},
    {0xa, 0x7ff},
    {0xc, 0x7ff},
};

static IspRegIndexTableWM_t stApplyALSCRegTable[10] = {
    {0x80, 0x1},
    {0x80, 0x2},
    {0x80, 0x4},
    {0x82, 0xfff},
    {0x84, 0xfff},
    {0x86, 0xff},
    {0x86, 0xff00},
    {0x88, 0xff},
    {0x94, 0xfff},
    {0x96, 0xfff},
};

static IspRegIndexTableWM_t stApplyWdrLocRegTable[19] = {
    {0x0, 0xff},
    {0x2, 0xff},
    {0x4, 0xfff},
    {0x6, 0xfff},
    {0x10, 0xf},
    {0x10, 0xf0},
    {0x10, 0xf00},
    {0x4c, 0x700},
    {0x52, 0x1f},
    {0x52, 0x3e0},
    {0x52, 0x7c00},
    {0x54, 0x1f},
    {0x54, 0x3e0},
    {0x54, 0x7c00},
    {0x56, 0x1ff},
    {0xc0, 0xfff},
    {0xc2, 0x3},
    {0xc4, 0xfff},
    {0xc6, 0x3},
};

static IspRegIndexTableWM_t stApplyWdrLocRegTable2[56] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x4},
    {0x0, 0x18},
    {0x0, 0x40},
    {0x0, 0x400},
    {0x0, 0x800},
    {0x0, 0x1000},
    {0x2, 0xff},
    {0x2, 0x3000},
    {0x4, 0x2},
    {0x4, 0xff00},
    {0x6, 0x7e},
    {0x6, 0x3f00},
    {0x8, 0x1ff},
    {0xa, 0xff},
    {0xc, 0xfff},
    {0xe, 0xfff},
    {0x10, 0x1f},
    {0x10, 0x1f00},
    {0x12, 0x1fff},
    {0x14, 0x1fff},
    {0x1a, 0xffff},
    {0x1c, 0x1},
    {0x1c, 0x2},
    {0x1c, 0x4},
    {0x1c, 0x8},
    {0x1c, 0x10},
    {0x1e, 0xff},
    {0x20, 0x1ff},
    {0x22, 0x1ff},
    {0x24, 0x1ff},
    {0x26, 0x1ff},
    {0x28, 0x1ff},
    {0x2a, 0x1ff},
    {0x2c, 0x1ff},
    {0x2e, 0x1ff},
    {0x30, 0x1ff},
    {0x32, 0x1ff},
    {0x34, 0x1ff},
    {0x36, 0x1ff},
    {0x38, 0x1ff},
    {0x3a, 0x1ff},
    {0x3c, 0x1ff},
    {0x3e, 0x1ff},
    {0x46, 0x7f},
    {0x46, 0x100},
    {0x60, 0xff},
    {0x60, 0xff00},
    {0x64, 0xff},
    {0x64, 0xff00},
    {0x68, 0xff},
    {0x6a, 0xfff},
    {0x6c, 0xfff},
    {0x6e, 0xff},
    {0xa0, 0x7},
};

static IspRegIndexTableWM_t stApply3dnr0RegTable[36] = {
    {0x6, 0x10},
    {0x6, 0x8},
    {0x6, 0x20},
    {0x6, 0x40},
    {0x6, 0x80},
    {0x60, 0xf0},
    {0x6, 0x300},
    {0x6, 0x8000},
    {0x42, 0x3},
    {0x42, 0xc},
    {0x42, 0x30},
    {0x42, 0xc0},
    {0x42, 0x700},
    {0x4c, 0x1f},
    {0x4c, 0x3e0},
    {0x4c, 0x7c00},
    {0x4e, 0x1f},
    {0x4e, 0x3e0},
    {0x40, 0x7f},
    {0x60, 0x1},
    {0x60, 0x1f00},
    {0x9c, 0x1},
    {0x9c, 0x1fe},
    {0x9c, 0xe00},
    {0x9c, 0xf000},
    {0x9e, 0xf},
    {0xa0, 0x3fff},
    {0xa2, 0xf},
    {0xa2, 0xf0},
    {0xa2, 0xf00},
    {0xc0, 0x7fff},
    {0xc2, 0x7fff},
    {0xc4, 0x7fff},
    {0xc6, 0x7fff},
    {0x9a, 0x7f},
    {0x9a, 0x100},
};

static IspRegIndexTableWM_t stApply3dnr2RegTable[72] = {
    {0x0, 0x3fff},
    {0x2, 0x3fff},
    {0x4, 0x3fff},
    {0x6, 0x3fff},
    {0x8, 0x3fff},
    {0xa, 0x3fff},
    {0xc, 0x3fff},
    {0xe, 0x3fff},
    {0x10, 0x3fff},
    {0x12, 0x3fff},
    {0x14, 0x3fff},
    {0x16, 0x3fff},
    {0x1a, 0x3fff},
    {0x1c, 0x3fff},
    {0x1e, 0x3fff},
    {0x20, 0x3fff},
    {0x22, 0x3fff},
    {0x24, 0x3fff},
    {0x26, 0x3fff},
    {0x28, 0x3fff},
    {0x2a, 0x3fff},
    {0x2c, 0x3fff},
    {0x2e, 0x3fff},
    {0x30, 0x3fff},
    {0x34, 0x3fff},
    {0x36, 0x3fff},
    {0x38, 0x3fff},
    {0x3a, 0x3fff},
    {0x3c, 0x3fff},
    {0x3e, 0x3fff},
    {0x40, 0x3fff},
    {0x42, 0x3fff},
    {0x44, 0x3fff},
    {0x46, 0x3fff},
    {0x48, 0x3fff},
    {0x4a, 0x3fff},
    {0x4e, 0x1fff},
    {0x50, 0x1fff},
    {0x52, 0x1fff},
    {0x54, 0x1fff},
    {0x56, 0x1fff},
    {0x58, 0x1fff},
    {0x5a, 0x1fff},
    {0x5c, 0x1fff},
    {0x5e, 0x1fff},
    {0x60, 0x1fff},
    {0x62, 0x1fff},
    {0x64, 0x1fff},
    {0x68, 0x1fff},
    {0x6a, 0x1fff},
    {0x6c, 0x1fff},
    {0x6e, 0x1fff},
    {0x70, 0x1fff},
    {0x72, 0x1fff},
    {0x74, 0x1fff},
    {0x76, 0x1fff},
    {0x78, 0x1fff},
    {0x7a, 0x1fff},
    {0x7c, 0x1fff},
    {0x7e, 0x1fff},
    {0x82, 0x1fff},
    {0x84, 0x1fff},
    {0x86, 0x1fff},
    {0x88, 0x1fff},
    {0x8a, 0x1fff},
    {0x8c, 0x1fff},
    {0x8e, 0x1fff},
    {0x90, 0x1fff},
    {0x92, 0x1fff},
    {0x94, 0x1fff},
    {0x96, 0x1fff},
    {0x98, 0x1fff},
};

static IspRegIndexTableWM_t stApplyTnrLogRegTable[4] = {
    {0x60, 0x2},
    {0x62, 0x7f},
    {0x62, 0x7f00},
    {0x78, 0x300},
};

static IspRegIndexTableWM_t stApplyCCMIsp8RegTable[24] = {
    {0x0, 0x1},
    {0x6, 0x1},
    {0x6, 0x10},
    {0x6, 0x100},
    {0x8, 0x1},
    {0x8, 0x10},
    {0x8, 0x100},
    {0xa, 0x1},
    {0xa, 0x10},
    {0xc, 0x1},
    {0xc, 0x10},
    {0xc, 0x100},
    {0x10, 0x1fff},
    {0x12, 0x1fff},
    {0x14, 0x1fff},
    {0x16, 0x1fff},
    {0x18, 0x1fff},
    {0x1a, 0x1fff},
    {0x1c, 0x1fff},
    {0x1e, 0x1fff},
    {0x20, 0x1fff},
    {0x22, 0x1fff},
    {0x24, 0x1fff},
    {0x26, 0x1fff},
};

static IspRegIndexTableWM_t stApplyHSVRegTable[49] = {
    {0x40, 0x1},
    {0x42, 0xff},
    {0x42, 0xff00},
    {0x44, 0xff},
    {0x44, 0xff00},
    {0x46, 0xff},
    {0x46, 0xff00},
    {0x48, 0xff},
    {0x48, 0xff00},
    {0x4a, 0xff},
    {0x4a, 0xff00},
    {0x4c, 0xff},
    {0x4c, 0xff00},
    {0x4e, 0xff},
    {0x4e, 0xff00},
    {0x50, 0xff},
    {0x50, 0xff00},
    {0x52, 0xff},
    {0x52, 0xff00},
    {0x54, 0xff},
    {0x54, 0xff00},
    {0x56, 0xff},
    {0x56, 0xff00},
    {0x58, 0xff},
    {0x58, 0xff00},
    {0x5a, 0xff},
    {0x5a, 0xff00},
    {0x5c, 0xff},
    {0x5c, 0xff00},
    {0x5e, 0xff},
    {0x5e, 0xff00},
    {0x60, 0xff},
    {0x60, 0xff00},
    {0x62, 0xff},
    {0x62, 0xff00},
    {0x64, 0xff},
    {0x64, 0xff00},
    {0x66, 0xff},
    {0x66, 0xff00},
    {0x68, 0xff},
    {0x68, 0xff00},
    {0x6a, 0xff},
    {0x6a, 0xff00},
    {0x6c, 0xff},
    {0x6c, 0xff00},
    {0x6e, 0xff},
    {0x6e, 0xff00},
    {0x70, 0xff},
    {0x70, 0xff00},
};

static IspRegIndexTableWM_t stApplyYCCTRegTable[16] = {
    {0x60, 0x1},
    {0x62, 0x3ff},
    {0x64, 0x3ff},
    {0x66, 0x3ff},
    {0x68, 0xfff},
    {0x6a, 0xfff},
    {0x6c, 0xfff},
    {0x6e, 0x3ff},
    {0x70, 0x3ff},
    {0x72, 0x3ff},
    {0x74, 0x3ff},
    {0x76, 0x3ff},
    {0x78, 0x3ff},
    {0x7a, 0x3ff},
    {0x7c, 0x3ff},
    {0x7e, 0x3ff},
};

static IspRegIndexTableWM_t stApplyR2YRegTable[21] = {
    {0x20, 0x1},
    {0x22, 0x1},
    {0x22, 0x10},
    {0x22, 0x100},
    {0x24, 0x1},
    {0x24, 0x10},
    {0x24, 0x100},
    {0x26, 0x1},
    {0x26, 0x10},
    {0x28, 0x1},
    {0x28, 0x10},
    {0x28, 0x100},
    {0x2a, 0x1fff},
    {0x2c, 0x1fff},
    {0x2e, 0x1fff},
    {0x30, 0x1fff},
    {0x32, 0x1fff},
    {0x34, 0x1fff},
    {0x36, 0x1fff},
    {0x38, 0x1fff},
    {0x3a, 0x1fff},
};

static IspRegIndexTableWM_t stApplyXNRRegTable[36] = {
    {0x0, 0x1},
    {0x8, 0x3ff},
    {0xa, 0x3ff},
    {0xc, 0x3ff},
    {0xe, 0x3ff},
    {0x10, 0x3ff},
    {0x12, 0x3ff},
    {0x14, 0x3ff},
    {0x16, 0x3ff},
    {0x18, 0x3ff},
    {0x1a, 0x3ff},
    {0x20, 0x3},
    {0x24, 0x3ff},
    {0x26, 0xf},
    {0x2c, 0x7f},
    {0x2e, 0x7f},
    {0x30, 0x7f},
    {0x38, 0x1ff},
    {0x3a, 0x1},
    {0x40, 0xff},
    {0x42, 0xff},
    {0x44, 0xff},
    {0x46, 0xff},
    {0x48, 0xff},
    {0x4a, 0xff},
    {0x4c, 0xff},
    {0x4e, 0xff},
    {0x50, 0xff},
    {0x52, 0xff},
    {0x54, 0xff},
    {0x56, 0xff},
    {0x58, 0xff},
    {0x5a, 0xff},
    {0x5c, 0xff},
    {0x5e, 0xff},
    {0x36, 0xff},
};

static IspRegIndexTableWM_t stApplyYEERegTable[34] = {
    {0x0, 0x2},
    {0x0, 0x4},
    {0x0, 0x8},
    {0x0, 0x10},
    {0x28, 0xf},
    {0x2a, 0xf0},
    {0x2a, 0xf00},
    {0x2a, 0xf000},
    {0x2c, 0xf},
    {0x2c, 0xf0},
    {0x46, 0x7f},
    {0x46, 0x7f00},
    {0x48, 0x1fff},
    {0x4a, 0x3ff},
    {0x4c, 0x3ff},
    {0x4e, 0xff},
    {0x60, 0xfff},
    {0x62, 0xfff},
    {0x64, 0xfff},
    {0x66, 0xfff},
    {0x68, 0xfff},
    {0x6a, 0xfff},
    {0x6c, 0xfff},
    {0x6e, 0xfff},
    {0x70, 0xfff},
    {0x72, 0xfff},
    {0x74, 0xfff},
    {0x76, 0xfff},
    {0x78, 0xfff},
    {0x7a, 0xfff},
    {0x7c, 0xfff},
    {0x7e, 0xfff},
    {0x80, 0xfff},
    {0x82, 0xfff},
};

static IspRegIndexTableWM_t stApplyYEERegTable2[47] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x8},
    {0x0, 0x4},
    {0x0, 0x300},
    {0x2, 0x3f},
    {0x2, 0x3f00},
    {0x4, 0x3f},
    {0x4, 0x3f00},
    {0x6, 0x3f},
    {0x6, 0x3f00},
    {0x8, 0x3f},
    {0x8, 0x3f00},
    {0xa, 0x3f},
    {0xa, 0x3f00},
    {0xc, 0x3f},
    {0xc, 0x3f00},
    {0x96, 0x7},
    {0x96, 0x70},
    {0x96, 0x700},
    {0x96, 0x7000},
    {0x98, 0x7},
    {0x98, 0x70},
    {0x98, 0x700},
    {0x98, 0x7000},
    {0x9a, 0x7},
    {0x9a, 0x70},
    {0x9a, 0x700},
    {0x9a, 0x7000},
    {0x9c, 0x7f},
    {0x9e, 0x7f},
    {0xa0, 0x7f},
    {0xa2, 0x7f},
    {0x9c, 0x7f00},
    {0x9e, 0x7f00},
    {0xa0, 0x7f00},
    {0xa2, 0x7f00},
    {0xa4, 0x7f},
    {0xa4, 0x7f00},
    {0xa6, 0x7f},
    {0xa6, 0x7f00},
    {0xa8, 0x7f},
    {0xa8, 0x7f00},
    {0xaa, 0x7f},
    {0xaa, 0x7f00},
    {0xb4, 0x7f},
    {0xb4, 0x7f00},
};

static IspRegIndexTableWM_t stApplyYEERegTable3[15] = {
    {0x0, 0xff},
    {0x2, 0x1f00},
    {0x4, 0x3},
    {0x6, 0xff},
    {0x8, 0x1f00},
    {0xa, 0x3},
    {0xc, 0x1ff},
    {0xe, 0x1ff},
    {0x10, 0x1ff},
    {0x12, 0x1ff},
    {0x14, 0x1ff},
    {0x16, 0x1ff},
    {0x18, 0x1ff},
    {0x1a, 0x1ff},
    {0x1c, 0xf},
};

static IspRegIndexTableWM_t stApplyYEERegTable4[3] = {
    {0x14, 0x3ff},
    {0xbc, 0xf},
    {0xbc, 0xf0},
};

static IspRegIndexTableWM_t stApplyYEE1RegTable[14] = {
    {0x10, 0x2},
    {0x10, 0x4},
    {0x10, 0x8},
    {0xa8, 0xf},
    {0xaa, 0xf0},
    {0xaa, 0xf00},
    {0xaa, 0xf000},
    {0xac, 0xf},
    {0xac, 0xf0},
    {0xc6, 0x7f},
    {0xc6, 0x7f00},
    {0xc8, 0x1fff},
    {0xca, 0x3ff},
    {0xcc, 0x3ff},
};

static IspRegIndexTableWM_t stApplyYEE1RegTable2[13] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x8},
    {0x0, 0x10},
    {0x0, 0x300},
    {0x4, 0x3f00},
    {0x8, 0x3f00},
    {0x98, 0x700},
    {0x98, 0x7000},
    {0xa2, 0x7f},
    {0xa2, 0x7f00},
    {0xa8, 0x7f00},
    {0xaa, 0x7f00},
};

static IspRegIndexTableWM_t stApplyYEE1RegTable3[8] = {
    {0x0, 0xff},
    {0x2, 0x1f00},
    {0x4, 0x3},
    {0x14, 0x1ff},
    {0x16, 0x1ff},
    {0x18, 0x1ff},
    {0x1a, 0x1ff},
    {0x6e, 0x1f00},
};

static IspRegIndexTableWM_t stApplyYEE1RegTable4[5] = {
    {0x14, 0x3ff},
    {0x3c, 0xfff},
    {0x3e, 0xfff},
    {0x40, 0x7ff},
    {0x42, 0x7ff},
};

static IspRegIndexTableWM_t stApplySIIRRegTable[51] = {
    {0x0, 0x1},
    {0x2, 0x1},
    {0x2, 0x30},
    {0x4, 0xff},
    {0x6, 0xff},
    {0x6, 0x3f00},
    {0x8, 0xff},
    {0xa, 0xff},
    {0xa, 0x3f00},
    {0xc, 0x7ff},
    {0xe, 0xff},
    {0x10, 0x3f},
    {0x12, 0x3f},
    {0x14, 0x3f},
    {0x16, 0x3f},
    {0x18, 0x3f},
    {0x1a, 0x3f},
    {0x1c, 0x3f},
    {0x1e, 0x3f},
    {0x20, 0xff},
    {0x22, 0xff},
    {0x24, 0xff},
    {0x26, 0xff},
    {0x28, 0xff},
    {0x2a, 0xff},
    {0x2c, 0xff},
    {0x2e, 0xff},
    {0x30, 0xff},
    {0x32, 0xff},
    {0x34, 0xff},
    {0x36, 0xff},
    {0x38, 0xff},
    {0x3a, 0xff},
    {0x3c, 0xff},
    {0x3e, 0xff},
    {0x40, 0xff},
    {0x42, 0xff},
    {0x44, 0xff},
    {0x46, 0xff},
    {0x48, 0xff},
    {0x4a, 0xff},
    {0x4c, 0xff},
    {0x4e, 0xff},
    {0x50, 0xff},
    {0x52, 0xff},
    {0x54, 0xff},
    {0x56, 0xff},
    {0x58, 0xff},
    {0x5a, 0xff},
    {0x5c, 0xff},
    {0x5e, 0xff},
};

static IspRegIndexTableWM_t stApplyPFCRegTable[19] = {
    {0x2, 0x4000},
    {0x6, 0x1},
    {0x1c, 0x20},
    {0x1c, 0x40},
    {0x1c, 0x80},
    {0x1c, 0x1f00},
    {0x80, 0x1},
    {0x80, 0x2},
    {0x80, 0x30},
    {0x80, 0x300},
    {0x82, 0x3},
    {0x84, 0xff},
    {0x86, 0x3f},
    {0x88, 0xff},
    {0x8a, 0x3f},
    {0x8c, 0x1},
    {0x8e, 0xf},
    {0x90, 0xf},
    {0x92, 0xf},
};

static IspRegIndexTableWM_t stApplyPFCRegTable2[1] = {
    {0x4c, 0x7},
};

static IspRegIndexTableWM_t stApplyADJUVRegTable[43] = {
    {0x40, 0x1},
    {0x40, 0xc},
    {0x40, 0x10},
    {0x42, 0xf},
    {0x42, 0xf0},
    {0x42, 0xf00},
    {0x42, 0xf000},
    {0x44, 0xf},
    {0x44, 0xf0},
    {0x44, 0xf00},
    {0x44, 0xf000},
    {0x46, 0xf},
    {0x46, 0xf0},
    {0x4c, 0xff},
    {0x4c, 0xff00},
    {0x4e, 0xff},
    {0x4e, 0xff00},
    {0x50, 0xff},
    {0x50, 0xff00},
    {0x52, 0xff},
    {0x52, 0xff00},
    {0x54, 0xff},
    {0x54, 0xff00},
    {0x56, 0xff},
    {0x56, 0xff00},
    {0x58, 0xff},
    {0x58, 0xff00},
    {0x5a, 0xff},
    {0x5a, 0xff00},
    {0x5c, 0xff},
    {0x5c, 0xff00},
    {0x5e, 0xff},
    {0x5e, 0xff00},
    {0x60, 0xff},
    {0x60, 0xff00},
    {0x62, 0xff},
    {0x62, 0xff00},
    {0x70, 0xff},
    {0x70, 0xff00},
    {0x72, 0xff},
    {0x72, 0xff00},
    {0x74, 0xff},
    {0x74, 0xff00},
};

static IspRegIndexTableWM_t stApplyYUVGamaRegTable[6] = {
    {0x80, 0x1},
    {0x82, 0x40},
    {0x96, 0x1},
    {0x98, 0x3ff},
    {0x9a, 0x3ff},
    {0x9c, 0x3ff},
};

static IspRegIndexTableWM_t stApplyYCUVM10RegTable[8] = {
    {0xc0, 0x1},
    {0xc0, 0x2},
    {0xc2, 0xff},
    {0xc4, 0x7f},
    {0xc6, 0xff},
    {0xc8, 0xff},
    {0xca, 0xff},
    {0xcc, 0xff},
};

static IspRegIndexTableWM_t stApplyColorTransRegTable[19] = {
    {0xd0, 0x1},
    {0xd0, 0x2},
    {0xd0, 0xc},
    {0xd2, 0x3ff},
    {0xd4, 0x3ff},
    {0xd6, 0x3ff},
    {0xd8, 0x3ff},
    {0xda, 0x3ff},
    {0xdc, 0x3ff},
    {0xde, 0x3ff},
    {0xe0, 0x3ff},
    {0xe2, 0x3ff},
    {0xe4, 0x7ff},
    {0xe6, 0x7ff},
    {0xe8, 0x7ff},
    {0xec, 0x3ff},
    {0xee, 0x3ff},
    {0xf0, 0x3ff},
    {0xf2, 0x3ff},
};

static IspRegIndexTableWM_t stApplyGama16to12RegTable[1] = {
    {0x0, 0x1},
};

static IspRegIndexTableWM_t stApplyMLNR0RegTable[45] = {
    {0x0, 0x1},
    {0x0, 0x2},
    {0x0, 0x4},
    {0x0, 0x8},
    {0x0, 0x30},
    {0x0, 0x80},
    {0x0, 0x100},
    {0x0, 0x200},
    {0x0, 0x400},
    {0x0, 0x800},
    {0x0, 0x1000},
    {0x0, 0x2000},
    {0x0, 0x4000},
    {0x2, 0xf},
    {0x2, 0xf0},
    {0x24, 0x1ff},
    {0x26, 0x1ff},
    {0x28, 0xf},
    {0x1c, 0x7ff},
    {0x1e, 0x7ff},
    {0x20, 0x1fff},
    {0x22, 0x1fff},
    {0x60, 0xff},
    {0x60, 0xff00},
    {0x62, 0xff},
    {0x62, 0xff00},
    {0x64, 0xff},
    {0x64, 0xff00},
    {0x66, 0xff},
    {0x66, 0xff00},
    {0x98, 0x7f},
    {0x98, 0x7f00},
    {0x9a, 0x1fff},
    {0x9c, 0x3ff},
    {0x9e, 0x3ff},
    {0xa8, 0xf},
    {0xa8, 0xf0},
    {0xaa, 0x1f},
    {0xd0, 0xff},
    {0xd0, 0xff00},
    {0xd2, 0xf},
    {0x0, 0x8000},
    {0xde, 0x1},
    {0xde, 0x2},
    {0x28, 0xff00},
};

static IspRegIndexTableWM_t stApplyDSRegTable[10] = {
    {0x10, 0x10},
    {0xce, 0x1fff},
    {0xd0, 0x1fff},
    {0xd2, 0x7ff},
    {0xd4, 0x7ff},
    {0xd6, 0xffff},
    {0xd8, 0x3ff},
    {0xda, 0x3ff},
    {0xdc, 0x3ff},
    {0xde, 0x1f},
};

static IspRegValueTableWM_t stIqInitCfgIsp8RegTable[24] = {
    {0x20, 0x1, 0x0},
    {0x22, 0x1, 0x0},
    {0x22, 0x10, 0x0},
    {0x22, 0x100, 0x0},
    {0x24, 0x1, 0x0},
    {0x24, 0x10, 0x0},
    {0x24, 0x100, 0x0},
    {0x26, 0x1, 0x0},
    {0x26, 0x10, 0x0},
    {0x28, 0x1, 0x0},
    {0x28, 0x10, 0x0},
    {0x28, 0x100, 0x0},
    {0x2a, 0x1fff, 0x0},
    {0x2c, 0x1fff, 0x0},
    {0x2e, 0x1fff, 0x0},
    {0x30, 0x1fff, 0x0},
    {0x32, 0x1fff, 0x0},
    {0x34, 0x1fff, 0x0},
    {0x36, 0x1fff, 0x0},
    {0x38, 0x1fff, 0x0},
    {0x3a, 0x1fff, 0x0},
    {0x40, 0x7, 0x0},
    {0x42, 0x1, 0x0},
    {0x44, 0x1, 0x0},
};

static IspRegIndexTableWM_t stIspIqWbPostGainCfgRegTable[13] = {
    {0x80, 0x2},
    {0x82, 0x1fff},
    {0x84, 0xffff},
    {0x86, 0x1},
    {0x88, 0x1fff},
    {0x8a, 0xffff},
    {0x8c, 0x1},
    {0x94, 0x1fff},
    {0x96, 0xffff},
    {0x98, 0x1},
    {0x8e, 0x1fff},
    {0x90, 0xffff},
    {0x92, 0x1},
};

static IspRegIndexTableWM_t stIspIqWbPreGainCfgRegTable[13] = {
    {0x60, 0x2},
    {0x62, 0x1fff},
    {0x64, 0xffff},
    {0x66, 0x1},
    {0x68, 0x1fff},
    {0x6a, 0xffff},
    {0x6c, 0x1},
    {0x74, 0x1fff},
    {0x76, 0xffff},
    {0x78, 0x1},
    {0x6e, 0x1fff},
    {0x70, 0xffff},
    {0x72, 0x1},
};

static void _HalIspIqWbPrePostGainCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost)
{
    void *pIspCfg = (void *)ISP_HND(hnd)->isp_gain0_cfg;
    IspRegIndexTableWM_t *pTable = nPrePost ? stIspIqWbPreGainCfgRegTable : stIspIqWbPostGainCfgRegTable;

    IspRegWM(hnd, pIspCfg, pTable[0].nOffsetReg, wbg->dither, pTable[0].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[1].nOffsetReg, ISP_WBG_CLAMP(wbg->r_gain, 0x1FFF), pTable[1].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[2].nOffsetReg, wbg->r_offset, pTable[2].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[3].nOffsetReg, (ISP_WBG_CLAMP(wbg->r_offset, 0xFFFF) >> 16) & 1, pTable[3].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[4].nOffsetReg, ISP_WBG_CLAMP(wbg->gr_gain, 0x1FFF), pTable[4].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[5].nOffsetReg, wbg->gr_offset, pTable[5].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[6].nOffsetReg, (ISP_WBG_CLAMP(wbg->gr_offset, 0xFFFF) >> 16) & 1, pTable[6].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[7].nOffsetReg, ISP_WBG_CLAMP(wbg->b_gain, 0x1FFF), pTable[7].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[8].nOffsetReg, wbg->b_offset, pTable[8].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[9].nOffsetReg, (ISP_WBG_CLAMP(wbg->b_offset, 0xFFFF) >> 16) & 1, pTable[9].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[10].nOffsetReg, ISP_WBG_CLAMP(wbg->gb_gain, 0x1FFF), pTable[10].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[11].nOffsetReg, wbg->gb_offset, pTable[11].nMaskReg);
    IspRegWM(hnd, pIspCfg, pTable[12].nOffsetReg, (ISP_WBG_CLAMP(wbg->gb_offset, 0xFFFF) >> 16) & 1, pTable[12].nMaskReg);
}

static int _HalIspRegW(HAL_ISP_HANDLE hnd, u16 *dest, u16 *src_start, u16 *src_end)
{
    int s32Idx;
    int s32Cnt = (u32)((u8 *)src_end - (u8 *)src_start) >> 2;

    for (s32Idx = 0; s32Idx <= s32Cnt; s32Idx++)
    {
        IspRegW(hnd, dest + s32Idx * 2, 0, src_start[s32Idx * 2]);
    }
    return 0;
}












int HalIspApplyOBCb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyOBC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyDOBC1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    void *pVirtBankBase = (void *)ISP_HND(hnd)->isp_dobc1_cfg;

    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_dobc1_cfg, stApplyDOBC1RegTable, 11);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_dobc1_cfg, 0x20, 0x6c);
    return 0;
}

int HalIspApplyDOBC0(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    void *pVirtBankBase = (void *)ISP_HND(hnd)->isp_dobc0_cfg;

    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_dobc0_cfg, stApplyDOBC0RegTable, 11);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_dobc0_cfg, 0x20, 0x6c);
    return 0;
}

int HalIspApplyDPC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_dpc *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_dpc_cfg;
    u32Val = 0x43;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_dpc_cfg,
                       (IspRegIndexTableWM_t *)&stApplyDPCRegTable0, 0x43);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_dpc_cfg, 0x74, 0x76);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_dpc_cfg, 0x78, 0x86);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_dpc_cfg, 0xa6, 0xb0);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_dpc_cfg, 0xb2, 0xbc);
    return 0;
}

int HalIspApplySpikeNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_ct_spk *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_ct_spk_cfg;
    u32Val = 0x17;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_ct_spk_cfg,
                       (IspRegIndexTableWM_t *)&stApplySpikeNRRegTable, 0x17);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ct_spk_cfg, 0x48, 0x4c);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ct_spk_cfg, 0x4e, 0x64);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ct_spk_cfg, 0x68, 0x7e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ct_spk_cfg, 0x92, 0xa0);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ct_spk_cfg, 0xc8, 0xde);
    return 0;
}





inline int HalIspApplyBSNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyDM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_ci *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_ci_cfg;
    u32Val = 0x24;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_ci_cfg,
                       (IspRegIndexTableWM_t *)&stApplyDMRegTable, 0x24);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ci_cfg, 0x20, 0x22);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ci_cfg, 0x24, 0x2a);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ci_cfg, 0x10, 0x1e);
    return 0;
}

int HalIspApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl1_cfg, &pIspShd->isp_pxl1_cfg,
                       (IspRegIndexTableWM_t *)&stApplyGammaC2ARegTable, 3);
    return 0;
}



int HalIspApplyGE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyANTICT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_ct_spk_cfg, &pIspShd->isp_ct_spk_cfg,
                       (IspRegIndexTableWM_t *)&stApplyANTICTRegTable, 0x17);
    return 0;
}


int HalIspApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyFalseColor(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDECOMP(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_decomp *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_decomp_cfg;
    u32Val = 2;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_decomp_cfg,
                       (IspRegIndexTableWM_t *)&stApplyDECOMPIsp6RegTable, 2);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_decomp_cfg, 2, 0x76);
    return 0;
}



int HalIspApplyFPN(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyFPNP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyOBCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyOBCP2(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyGama16to16Isp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyGamaC2CP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyLSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_lsc *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_lsc_cfg;
    u32Val = 8;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_lsc_cfg,
                       (IspRegIndexTableWM_t *)&stApplyLSCRegTable, 8);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_lsc_cfg, 0x20, 0x5e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_lsc_cfg, 0x60, 0x9e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_lsc_cfg, 0xa0, 0xde);
    return 0;
}


int HalIspApplyLSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyALSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_alsc *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_alsc_cfg;
    u32Val = 10;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_alsc_cfg,
                       (IspRegIndexTableWM_t *)&stApplyALSCRegTable, 10);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_alsc_cfg, 0xa0, 0xb8);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_alsc_cfg, 0xc0, 0xd8);
    return 0;
}


int HalIspApplyALSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyHDR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyHDR16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplySDC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyNM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyPostDN(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyWdrLoc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_wdr0 *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadowPerFrame_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_wdr0_cfg;
    u32Val = 0x13;
    pVal = pIspShdPerFrame;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_wdr0_cfg,
                       (IspRegIndexTableWM_t *)&stApplyWdrLocRegTable, 0x13);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_wdr0_cfg, 0x20, 0x2e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_wdr0_cfg, 0x30, 0x3e);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_wdr1_cfg, &pIspShdPerFrame->isp_wdr1_cfg,
                       (IspRegIndexTableWM_t *)&stApplyWdrLocRegTable2, 0x38);
    return 0;
}


inline int HalIspSetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{

    return 0;
}

int HalIspGetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{

    return 0;
}

int HalIspApplyWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspReadWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApply3DNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    int s32Val;
    volatile ifado_reg_isp_dnr01 *pVal;
    volatile ifado_reg_isp_dnr00 *pVirtBankBase;
    volatile ifado_reg_isp_dnr02 *pVirtBankBase_00;
    volatile ifado_reg_isp_tnr *pVirtBankBase_01;

    pVirtBankBase = ISP_HND(hnd)->isp_3dnr0_cfg;
    pVal = ISP_HND(hnd)->isp_3dnr1_cfg;
    pVirtBankBase_00 = ISP_HND(hnd)->isp_3dnr2_cfg;
    pVirtBankBase_01 = ISP_HND(hnd)->isp_tnr_cfg;
    if (dnr_engine == 0)
    {
        IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_3dnr0_cfg,
                           (IspRegIndexTableWM_t *)&stApply3dnr0RegTable, 0x24);
        ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_3dnr0_cfg, 0x62, 0x80);
        ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_3dnr0_cfg, 0x82, 0x88);
        ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_3dnr0_cfg, 0x8a, 0x98);
        ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_3dnr0_cfg, 0xc8, 0xce);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0, 0x16);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x1a, 0x30);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x34, 0x4a);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x4e, 0x64);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x68, 0x7e);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x82, 0x98);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0x9a, 0xa8);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0xaa, 0xb8);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0xba, 0xc8);
        ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_3dnr1_cfg, 0xca, 0xd8);
        IspRegIndexTableWM(hnd, (void *)pVirtBankBase_00, &pIspShdPerFrame->isp_3dnr2_cfg,
                           (IspRegIndexTableWM_t *)&stApply3dnr2RegTable, 0x48);
        ISP_SHD_WRITE(pVirtBankBase_00, &pIspShdPerFrame->isp_3dnr2_cfg, 0xc0, 0xe0);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_MASK_ISP_MISC_FRAME_DONE, (pIspShd->isp0_cfg).reg_mask_isp_misc_frame_done);
        IspRegIndexTableWM(hnd, (void *)pVirtBankBase_01, &pIspShd->isp_tnr_cfg,
                           (IspRegIndexTableWM_t *)&stApplyTnrLogRegTable, 4);
        ISP_SHD_WRITE(pVirtBankBase_01, &pIspShd->isp_tnr_cfg, 0x80, 0x8e);
        s32Val = 0;
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}



int HalIspApply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{

    return 0;
}

int HalIspApplyCCM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl0_cfg, &pIspShd->isp_pxl0_cfg,
                       (IspRegIndexTableWM_t *)&stApplyCCMIsp8RegTable, 0x18);
    return 0;
}

int HalIspApplyHSV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl0_cfg, &pIspShd->isp_pxl0_cfg,
                       (IspRegIndexTableWM_t *)&stApplyHSVRegTable, 0x31);
    return 0;
}

int HalIspApplyYCCT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl1_cfg, &pIspShd->isp_pxl1_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYCCTRegTable, 0x10);
    return 0;
}




int HalIspApplyROI(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl1_cfg, &pIspShd->isp_pxl1_cfg,
                       (IspRegIndexTableWM_t *)&stApplyR2YRegTable, 0x15);
    return 0;
}

int HalIspApplyXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_xnr_cfg, &pIspShd->isp_xnr_cfg,
                       (IspRegIndexTableWM_t *)&stApplyXNRRegTable, 0x24);
    return 0;
}

int HalIspApplyYEE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_yee2 *pVal;
    volatile ifado_reg_isp_yee0 *pVal2;
    volatile ifado_reg_isp_yee1 *pVal3;
    volatile ifado_reg_isp_ee *pVirtBankBase;

    pVirtBankBase = ISP_HND(hnd)->isp_ee_cfg;
    pVal2 = ISP_HND(hnd)->isp_yee0_cfg;
    pVal3 = ISP_HND(hnd)->isp_yee1_cfg;
    pVal = ISP_HND(hnd)->isp_yee2_cfg;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_ee_cfg, (IspRegIndexTableWM_t *)&stApplyYEERegTable,
                       0x22);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0x20, 0x26);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0x2e, 0x44);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0x50, 0x52);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0x54, 0x5a);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee0_cfg, &pIspShd->isp_yee00_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEERegTable2, 0x2f);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x20, 0x26);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x28, 0x2e);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x50, 0x5a);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x30, 0x34);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x38, 0x3e);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x40, 0x46);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x60, 0x6a);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x48, 0x4c);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x70, 0x76);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x78, 0x7e);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x80, 0x8a);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0x90, 0x94);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0xc0, 0xde);
    ISP_SHD_WRITE(pVal2, &pIspShd->isp_yee00_cfg, 0xe0, 0xfe);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee1_cfg, &pIspShd->isp_yee01_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEERegTable3, 15);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x1e, 0x2e);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x30, 0x3e);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x60, 0x68);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x80, 0x82);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x84, 0x8a);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x8c, 0x8e);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0x90, 0x96);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xc0, 0xc2);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xc4, 0xd0);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xd2, 0xde);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xe0, 0xe2);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xe4, 0xf0);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee01_cfg, 0xf2, 0xfe);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee2_cfg, &pIspShdPerFrame->isp_yee02_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEERegTable4, 3);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0, 8);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 10, 0x12);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x20, 0x28);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x30, 0x38);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x70, 0x80);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x82, 0x92);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x94, 0x96);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x98, 0x9a);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0x9c, 0xa2);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0xa4, 0xaa);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0xac, 0xba);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0xc0, 0xce);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0xd0, 0xde);
    ISP_SHD_WRITE(pVal, &pIspShdPerFrame->isp_yee02_cfg, 0xe0, 0xe8);
    return 0;
}

int HalIspApplyYEE1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_yee10 *pVal;
    volatile ifado_reg_isp_yee12 *pVal2;
    volatile ifado_reg_isp_yee11 *pVal3;
    volatile ifado_reg_isp_ee *pVirtBankBase;

    pVirtBankBase = ISP_HND(hnd)->isp_ee_cfg;
    pVal = ISP_HND(hnd)->isp_yee10_cfg;
    pVal3 = ISP_HND(hnd)->isp_yee11_cfg;
    pVal2 = ISP_HND(hnd)->isp_yee12_cfg;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_ee_cfg, (IspRegIndexTableWM_t *)&stApplyYEE1RegTable,
                       14);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0xa0, 0xa6);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_ee_cfg, 0xae, 0xc4);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee10_cfg, &pIspShd->isp_yee10_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEE1RegTable2, 13);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_yee10_cfg, 0x30, 0x34);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_yee10_cfg, 0x48, 0x4c);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_yee10_cfg, 0xe0, 0xfe);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee11_cfg, &pIspShd->isp_yee11_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEE1RegTable3, 8);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee11_cfg, 0x30, 0x3e);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee11_cfg, 0x60, 0x68);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee11_cfg, 0x6c, 0x6e);
    ISP_SHD_WRITE(pVal3, &pIspShd->isp_yee11_cfg, 0x70, 0x74);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yee12_cfg, &pIspShdPerFrame->isp_yee12_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYEE1RegTable4, 5);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0, 8);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 10, 0x12);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x20, 0x28);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x30, 0x38);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x46, 0x48);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x4a, 0x4e);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x50, 0x52);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x54, 0x60);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x62, 0x6e);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x70, 0x80);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x82, 0x92);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x94, 0x96);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x98, 0x9a);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0x9c, 0xa2);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0xa4, 0xaa);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0xac, 0xba);
    ISP_SHD_WRITE(pVal2, &pIspShdPerFrame->isp_yee12_cfg, 0xc0, 0xce);
    return 0;
}





int HalIspApplySIIR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_shp0 *pVirtBankBase;
    u32 u32Val;
    HalIspRegShadow_t *pVal;

    pVirtBankBase = ISP_HND(hnd)->isp_shp0_cfg;
    u32Val = 0x33;
    pVal = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShd->isp_shp_cfg, (IspRegIndexTableWM_t *)&stApplySIIRRegTable,
                       0x33);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_shp_cfg, 0x60, 0x6e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShd->isp_shp_cfg, 0x70, 0x7e);
    return 0;
}




int HalIspApplyPFC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_wdr1_cfg, &pIspShdPerFrame->isp_wdr1_cfg,
                       (IspRegIndexTableWM_t *)&stApplyPFCRegTable, 0x13);
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_wdr0_cfg, &pIspShdPerFrame->isp_wdr0_cfg,
                       (IspRegIndexTableWM_t *)&stApplyPFCRegTable2, 1);
    return 0;
}







int HalIspApplyLCE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDLC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyUVC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyIXC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyFCC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyACK(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyAdjUv(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg,
                       (IspRegIndexTableWM_t *)&stApplyADJUVRegTable, 0x2b);
    return 0;
}


int HalIspApplyMXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyYuvGama(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYUVGamaRegTable, 6);
    return 0;
}

int HalIspApplyYCUVM10(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg,
                       (IspRegIndexTableWM_t *)&stApplyYCUVM10RegTable, 8);
    return 0;
}

int HalIspApplyColorTrans(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg,
                       (IspRegIndexTableWM_t *)&stApplyColorTransRegTable, 0x13);
    return 0;
}




int HalIspApplyLOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyGama16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_log *pVirtBankBase;
    u32 u32Val;

    pVirtBankBase = ISP_HND(hnd)->isp_log_cfg;
    u32Val = 1;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_log_cfg,
                       (IspRegIndexTableWM_t *)&stApplyGama16to12RegTable, 1);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_log_cfg, 2, 0x1e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_log_cfg, 0x20, 0x3c);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_log_cfg, 0x40, 0x5e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_log_cfg, 0x60, 0x9e);
    return 0;
}



int HalIspApplyGama12to16(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyGnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile ifado_reg_isp_mlnr0 *pVirtBankBase;
    volatile ifado_reg_isp_mlnr1 *pVal;
    u32 u32Val;
    HalIspRegShadow_t *pVal2;

    pVirtBankBase = ISP_HND(hnd)->isp_mlnr0_cfg;
    pVal = ISP_HND(hnd)->isp_mlnr1_cfg;
    u32Val = 0x2d;
    pVal2 = pIspShd;
    IspRegIndexTableWM(hnd, (void *)pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg,
                       (IspRegIndexTableWM_t *)&stApplyMLNR0RegTable, 0x2d);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 4, 0x12);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x14, 0x1a);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x30, 0x3e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x40, 0x4e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x50, 0x5e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x70, 0x7e);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0x80, 0x96);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xac, 0xae);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xb0, 0xbe);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xc0, 0xce);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xd8, 0xdc);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xe0, 0xee);
    ISP_SHD_WRITE(pVirtBankBase, &pIspShdPerFrame->isp_mlnr0_cfg, 0xf0, 0xf2);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_mlnr1_cfg, 0x80, 0x86);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_mlnr1_cfg, 0x98, 0x9a);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_mlnr1_cfg, 0x90, 0x96);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_mlnr1_cfg, 0xa0, 0xa6);
    ISP_SHD_WRITE(pVal, &pIspShd->isp_mlnr1_cfg, 0xb0, 0xbe);
    return 0;
}



int HalIspApplyUVM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDS(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspRegIndexTableWM(hnd, (void *)ISP_HND(hnd)->isp_ee_cfg, &pIspShd->isp_ee_cfg,
                       (IspRegIndexTableWM_t *)&stApplyDSRegTable, 10);
    return 0;
}


int HalIspApplyDEFOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyYCLPF(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspIqInitCfg(HAL_ISP_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_EDGE_DIFFMIN_TH, 200);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_COMPRESS_EDGEMIN_TH, 2000);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_COMPRESS_EDGEFISRT_FINALTH, 2000);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_COMPRESS_EDGEMIN_RATIO, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_DPCM_STEPSIZE_EXPANSION_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_DPCM_PMIN_LSB_UPDATE_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_COMPRESS_EDGEFISRT_ENABLE, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_A0_6, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEFIRST_ENABLE, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEFIRST_FINALTH, 8);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEMIN_TH, 8);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEMIN_RATIO, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_EDGE_DIFFMIN_TH, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_AA_6, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_DPCM_PMIN_LSB_UPDATE_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_DPCM_STEPSIZE_EXPANSION, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_AA_10, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_AA_11, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_EG_PMIN_LSB_UPDATE_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_B0_3, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_B0_6, 1);
    IspRegValueTableWM(hnd, (void *)ISP_HND(hnd)->isp_pxl1_cfg, (IspRegValueTableWM_t *)&stIqInitCfgIsp8RegTable, 0x18);
    ISP_REG_WM(ISP_HND(hnd)->isp_ee_cfg, EE_REG_444TO422_MD, 1);
    ISP_HND(hnd)->isp_ci_cfg->reg_demosaic_en = 1;
    ISP_HND(hnd)->isp_yuv0_cfg->reg_preoffset = 1;
    ISP_HND(hnd)->isp_sta_cfg->reg_sta_sync_3t_dis = 0;
    return 0;
}


int HalIspApplyIspBypassMode(HAL_ISP_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_WDR_BG1_SIGMA_0_MSK, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc0_cfg, DOBC_REG_DOBC_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc1_cfg, DOBC_REG_DOBC_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_lsc_cfg, LSC_REG_LSC_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_alsc_cfg, ALSC_REG_EN_ALSC, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dpc_cfg, DPC_REG_DPC_LIGHT_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dpc_cfg, DPC_REG_DPC_DARK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_ct_spk_cfg, CT_SPK_REG_CI_ANTI_CT_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_log_cfg, LOG_REG_GAMMA16TO12_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_ct_spk_cfg, CT_SPK_REG_SPIKE_NR_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_decomp_cfg, DECOMP_REG_DECOMP_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_TNR_STR_C, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_TNR_STR_Y, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_ci_cfg, CI_REG_DEMOIRE_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_pxl0_cfg, PXL0_REG_ISP_CC_CMC_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_pxl0_cfg, PXL0_REG_HSY_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_pxl1_cfg, PXL1_REG_ISP_GAMMA_12TO10_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_pxl1_cfg, PXL1_REG_YUV422IN_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_xnr_cfg, XNR_REG_XNR_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_xnr_cfg, XNR_REG_PFC_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_shp0_cfg, SHP0_REG_SIIR_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_mlnr0_cfg, MLNR0_REG_MLNR_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_ADJ_UV_BY_Y_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_ADJ_UV_BY_S_OPT, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_YUV_GAMMA_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_YC10UVM10_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_MIX_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yee0_cfg, YEE0_REG_YEE_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_yee10_cfg, YEE10_REG_YEE_EN, 0);
    return 0;
}

int HalIspIqWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_PRE_WBG_EN, wbg->before_denoise);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_POST_WBG_EN, !wbg->before_denoise);
    _HalIspIqWbPrePostGainCfg(hnd, wbg, wbg->before_denoise);

    return 0;
}

int HalIspIqWbgLscAlscSrcSel(HAL_ISP_HANDLE hnd, u8 wbg_cource)
{

    return 0;
}

int HalIspIqInitCfgCameraOpen(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_ci_cfg, CI_REG_DEMOSAIC_HBLANK, (u16Width / 15 > 10) ? u16Width / 15 : 10);

    return 0;
}

