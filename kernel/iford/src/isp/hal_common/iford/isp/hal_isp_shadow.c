#include "../iford_reg_dsc_dec0.h"
#include "../iford_reg_dsc_dec1.h"
#include "../iford_reg_dsc_enc0.h"
#include "../iford_reg_dsc_enc1.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dmag_fbc.h"
#include "../iford_reg_isp_dmag_fbd.h"
#include "../iford_reg_isp_dmagr.h"
#include "../iford_reg_isp_dmagw.h"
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
#include "../iford_reg_isp_gain0.h"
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
#include "../iford_reg_isp_vif.h"
#include "../iford_reg_isp_wdma420.h"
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
#include "../iford_reg_isp_ldc.h"
#include "../iford_reg_sgrdma.h"
#include "../iford_reg_sgrgrp.h"
#include "../iford_reg_sgwdma.h"
#include "../iford_reg_sgwgrp.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../hal_isp.h"
#include "../hal_isp_private.h"
#include "../../drv_ms_isp_general.h"
#include "../hal_isp_shadow.h"
#include "../hal_reg_rw.h"

static int _HalIspRegW(HAL_ISP_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end);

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

static int _HalIspRegW(HAL_ISP_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end);
static void _HalIspIqWbPrePostGainCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost, u8 nIsHdr);
int HalIspApplyOBCb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDPC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySpikeNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyBSNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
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
int HalIspSetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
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

static void _HalIspIqWbPrePostGainCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost, u8 nIsHdr)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stIspIqWbPreGainCfgIsp1RegTable[13] = { {.nOffsetReg = 96, .nMaskReg = 2}, {.nOffsetReg = 98, .nMaskReg = 0x1fff}, {.nOffsetReg = 100, .nMaskReg = 0xffff}, {.nOffsetReg = 102, .nMaskReg = 1}, {.nOffsetReg = 104, .nMaskReg = 0x1fff}, {.nOffsetReg = 106, .nMaskReg = 0xffff}, {.nOffsetReg = 108, .nMaskReg = 1}, {.nOffsetReg = 116, .nMaskReg = 0x1fff}, {.nOffsetReg = 118, .nMaskReg = 0xffff}, {.nOffsetReg = 120, .nMaskReg = 1}, {.nOffsetReg = 110, .nMaskReg = 0x1fff}, {.nOffsetReg = 112, .nMaskReg = 0xffff}, {.nOffsetReg = 114, .nMaskReg = 1}, };
    static IspRegIndexTableWM_t stIspIqWbPostGainCfgIsp6RegTable[13] = { {.nOffsetReg = 128, .nMaskReg = 2}, {.nOffsetReg = 130, .nMaskReg = 0x1fff}, {.nOffsetReg = 132, .nMaskReg = 0xffff}, {.nOffsetReg = 134, .nMaskReg = 1}, {.nOffsetReg = 136, .nMaskReg = 0x1fff}, {.nOffsetReg = 138, .nMaskReg = 0xffff}, {.nOffsetReg = 140, .nMaskReg = 1}, {.nOffsetReg = 148, .nMaskReg = 0x1fff}, {.nOffsetReg = 150, .nMaskReg = 0xffff}, {.nOffsetReg = 152, .nMaskReg = 1}, {.nOffsetReg = 142, .nMaskReg = 0x1fff}, {.nOffsetReg = 144, .nMaskReg = 0xffff}, {.nOffsetReg = 146, .nMaskReg = 1}, };
    u16 uVar1;
    u16 nVal;
    int iVar2;
    IspRegIndexTableWM_t *pIVar3;
    void *pVirtBase;
    u16 nMask;
    pVirtBase = (void *)handle->isp_gain0_cfg;
    pIVar3 = stIspIqWbPostGainCfgIsp6RegTable;
    if (nPrePost != 0)
        pIVar3 = stIspIqWbPreGainCfgIsp1RegTable;
    uVar1 = (u16)wbg->dither;
    if (nIsHdr == 0)
    {
        IspRegWM(hnd,pVirtBase,pIVar3->nOffsetReg,uVar1,pIVar3->nMaskReg);
        iVar2 = wbg->r_gain;
        if (0x1ffe < iVar2)
            iVar2 = 0x1fff;
        IspRegWM(hnd,pVirtBase,pIVar3[1].nOffsetReg,(u16)iVar2,pIVar3[1].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[2].nOffsetReg,(u16)wbg->r_offset,pIVar3[2].nMaskReg);
        iVar2 = wbg->r_offset;
        if (0xfffe < iVar2)
            iVar2 = 0;
        IspRegWM(hnd,pVirtBase,pIVar3[3].nOffsetReg,(u16)((u32)(iVar2 << 0xf) >> 0x1f), pIVar3[3].nMaskReg);
        iVar2 = wbg->gr_gain;
        if (0x1ffe < iVar2)
            iVar2 = 0x1fff;
        IspRegWM(hnd,pVirtBase,pIVar3[4].nOffsetReg,(u16)iVar2,pIVar3[4].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[5].nOffsetReg,(u16)wbg->gr_offset,pIVar3[5].nMaskReg);
        iVar2 = wbg->gr_offset;
        if (0xfffe < iVar2)
            iVar2 = 0;
        IspRegWM(hnd,pVirtBase,pIVar3[6].nOffsetReg,(u16)((u32)(iVar2 << 0xf) >> 0x1f), pIVar3[6].nMaskReg);
        iVar2 = wbg->b_gain;
        if (0x1ffe < iVar2)
            iVar2 = 0x1fff;
        IspRegWM(hnd,pVirtBase,pIVar3[7].nOffsetReg,(u16)iVar2,pIVar3[7].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[8].nOffsetReg,(u16)wbg->b_offset,pIVar3[8].nMaskReg);
        iVar2 = wbg->b_offset;
        if (0xfffe < iVar2)
            iVar2 = 0;
        IspRegWM(hnd,pVirtBase,pIVar3[9].nOffsetReg,(u16)((u32)(iVar2 << 0xf) >> 0x1f), pIVar3[9].nMaskReg);
        iVar2 = wbg->gb_gain;
        if (0x1ffe < iVar2)
            iVar2 = 0x1fff;
        IspRegWM(hnd,pVirtBase,pIVar3[10].nOffsetReg,(u16)iVar2,pIVar3[10].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[0xb].nOffsetReg,(u16)wbg->gb_offset,pIVar3[0xb].nMaskReg);
        uVar1 = pIVar3[0xc].nOffsetReg;
        iVar2 = 0;
        if (wbg->gb_offset < 0x10000)
            iVar2 = wbg->gb_offset;
        nMask = pIVar3[0xc].nMaskReg;
        nVal = (u16)((u32)(iVar2 << 0xf) >> 0x1f);
    }
    else
    {
        IspRegWM(hnd,pVirtBase,pIVar3->nOffsetReg,uVar1,pIVar3->nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[1].nOffsetReg,0x400,pIVar3[1].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[2].nOffsetReg,0,pIVar3[2].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[3].nOffsetReg,0,pIVar3[3].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[4].nOffsetReg,0x400,pIVar3[4].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[5].nOffsetReg,0,pIVar3[5].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[6].nOffsetReg,0,pIVar3[6].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[7].nOffsetReg,0x400,pIVar3[7].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[8].nOffsetReg,0,pIVar3[8].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[9].nOffsetReg,0,pIVar3[9].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[10].nOffsetReg,0x400,pIVar3[10].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[0xb].nOffsetReg,0,pIVar3[0xb].nMaskReg);
        IspRegWM(hnd,pVirtBase,pIVar3[0xc].nOffsetReg,0,pIVar3[0xc].nMaskReg);
        iVar2 = wbg->r_gain;
        pVirtBase = (void *)handle->isp_hdr_cfg;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xcc,(u16)iVar2,0x3fff);
        iVar2 = wbg->gr_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xce,(u16)iVar2,0x3fff);
        iVar2 = wbg->gb_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xd0,(u16)iVar2,0x3fff);
        iVar2 = wbg->b_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xd2,(u16)iVar2,0x3fff);
        iVar2 = wbg->r_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xde,(u16)iVar2,0x3fff);
        iVar2 = wbg->gr_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xe0,(u16)iVar2,0x3fff);
        iVar2 = wbg->gb_gain;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        IspRegWM(hnd,pVirtBase,0xe2,(u16)iVar2,0x3fff);
        iVar2 = wbg->b_gain;
        uVar1 = 0xe4;
        nMask = 0x3fff;
        if (0x3ffe < iVar2)
            iVar2 = 0x3fff;
        nVal = (u16)iVar2;
    }
    IspRegWM(hnd,pVirtBase,uVar1,nVal,nMask);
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
    static IspRegIndexTableWM_t stApplyDOBC1RegTable[11] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 8}, {.nOffsetReg = 160, .nMaskReg = 0xffff}, {.nOffsetReg = 162, .nMaskReg = 0xffff}, {.nOffsetReg = 164, .nMaskReg = 0xffff}, {.nOffsetReg = 166, .nMaskReg = 0xffff}, {.nOffsetReg = 128, .nMaskReg = 0x3fff}, {.nOffsetReg = 130, .nMaskReg = 0x3fff}, {.nOffsetReg = 132, .nMaskReg = 0x3fff}, {.nOffsetReg = 134, .nMaskReg = 0x3fff}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_dobc *pVirtBankBase;
    pVirtBankBase = hal->isp_dobc1_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_dobc1_cfg, stApplyDOBC1RegTable,0xb);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_dobc1_cfg + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_dobc1_cfg) + 0xd8));
    return 0;
}

int HalIspApplyOBC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyDOBC0RegTable[11] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 8}, {.nOffsetReg = 160, .nMaskReg = 0xffff}, {.nOffsetReg = 162, .nMaskReg = 0xffff}, {.nOffsetReg = 164, .nMaskReg = 0xffff}, {.nOffsetReg = 166, .nMaskReg = 0xffff}, {.nOffsetReg = 128, .nMaskReg = 0x3fff}, {.nOffsetReg = 130, .nMaskReg = 0x3fff}, {.nOffsetReg = 132, .nMaskReg = 0x3fff}, {.nOffsetReg = 134, .nMaskReg = 0x3fff}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_dobc *pVirtBankBase;
    pVirtBankBase = hal->isp_dobc0_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_dobc0_cfg, stApplyDOBC0RegTable,0xb);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_dobc0_cfg + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_dobc0_cfg) + 0xd8));
    return 0;
}

int HalIspApplyDPC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stApplyDPCRegTable0[86] = { {.nMaskReg = 1}, {.nMaskReg = 6}, {.nMaskReg = 16}, {.nMaskReg = 32}, {.nMaskReg = 64}, {.nMaskReg = 256}, {.nOffsetReg = 2, .nMaskReg = 4095}, {.nOffsetReg = 4, .nMaskReg = 4095}, {.nOffsetReg = 6, .nMaskReg = 4095}, {.nOffsetReg = 8, .nMaskReg = 4095}, {.nOffsetReg = 10, .nMaskReg = 1}, {.nOffsetReg = 10, .nMaskReg = 2}, {.nOffsetReg = 10, .nMaskReg = 4}, {.nOffsetReg = 10, .nMaskReg = 8}, {.nOffsetReg = 10, .nMaskReg = 16}, {.nOffsetReg = 10, .nMaskReg = 256}, {.nOffsetReg = 10, .nMaskReg = 512}, {.nOffsetReg = 10, .nMaskReg = 1024}, {.nOffsetReg = 10, .nMaskReg = 2048}, {.nOffsetReg = 10, .nMaskReg = 0x1000}, {.nOffsetReg = 16, .nMaskReg = 255}, {.nOffsetReg = 18, .nMaskReg = 4095}, {.nOffsetReg = 20, .nMaskReg = 15}, {.nOffsetReg = 20, .nMaskReg = 3840}, {.nOffsetReg = 22, .nMaskReg = 15}, {.nOffsetReg = 22, .nMaskReg = 3840}, {.nOffsetReg = 24, .nMaskReg = 15}, {.nOffsetReg = 26, .nMaskReg = 255}, {.nOffsetReg = 26, .nMaskReg = 0xff00}, {.nOffsetReg = 28, .nMaskReg = 255}, {.nOffsetReg = 28, .nMaskReg = 0xff00}, {.nOffsetReg = 30, .nMaskReg = 255}, {.nOffsetReg = 30, .nMaskReg = 0xff00}, {.nOffsetReg = 32, .nMaskReg = 4095}, {.nOffsetReg = 34, .nMaskReg = 4095}, {.nOffsetReg = 36, .nMaskReg = 4095}, {.nOffsetReg = 38, .nMaskReg = 4095}, {.nOffsetReg = 40, .nMaskReg = 4095}, {.nOffsetReg = 42, .nMaskReg = 4095}, {.nOffsetReg = 44, .nMaskReg = 4095}, {.nOffsetReg = 46, .nMaskReg = 4095}, {.nOffsetReg = 48, .nMaskReg = 4095}, {.nOffsetReg = 50, .nMaskReg = 4095}, {.nOffsetReg = 52, .nMaskReg = 4095}, {.nOffsetReg = 54, .nMaskReg = 4095}, {.nOffsetReg = 56, .nMaskReg = 4095}, {.nOffsetReg = 58, .nMaskReg = 4095}, {.nOffsetReg = 60, .nMaskReg = 4095}, {.nOffsetReg = 62, .nMaskReg = 2047}, {.nOffsetReg = 64, .nMaskReg = 2047}, {.nOffsetReg = 66, .nMaskReg = 2047}, {.nOffsetReg = 68, .nMaskReg = 2047}, {.nOffsetReg = 70, .nMaskReg = 2047}, {.nOffsetReg = 72, .nMaskReg = 0xffff}, {.nOffsetReg = 74, .nMaskReg = 0xffff}, {.nOffsetReg = 76, .nMaskReg = 0xffff}, {.nOffsetReg = 78, .nMaskReg = 0xffff}, {.nOffsetReg = 80, .nMaskReg = 0xffff}, {.nOffsetReg = 82, .nMaskReg = 0xffff}, {.nOffsetReg = 84, .nMaskReg = 4095}, {.nOffsetReg = 86, .nMaskReg = 4095}, {.nOffsetReg = 88, .nMaskReg = 4095}, {.nOffsetReg = 90, .nMaskReg = 4095}, {.nOffsetReg = 92, .nMaskReg = 4095}, {.nOffsetReg = 94, .nMaskReg = 2047}, {.nOffsetReg = 96, .nMaskReg = 2047}, {.nOffsetReg = 98, .nMaskReg = 2047}, {.nOffsetReg = 100, .nMaskReg = 2047}, {.nOffsetReg = 102, .nMaskReg = 2047}, {.nOffsetReg = 104, .nMaskReg = 0xffff}, {.nOffsetReg = 106, .nMaskReg = 0xffff}, {.nOffsetReg = 108, .nMaskReg = 0xffff}, {.nOffsetReg = 110, .nMaskReg = 0xffff}, {.nOffsetReg = 112, .nMaskReg = 0xffff}, {.nOffsetReg = 114, .nMaskReg = 0xffff}, {.nOffsetReg = 160, .nMaskReg = 1}, {.nOffsetReg = 160, .nMaskReg = 2}, {.nOffsetReg = 160, .nMaskReg = 4}, {.nOffsetReg = 160, .nMaskReg = 8}, {.nOffsetReg = 160, .nMaskReg = 16}, {.nOffsetReg = 160, .nMaskReg = 32}, {.nOffsetReg = 162, .nMaskReg = 15}, {.nOffsetReg = 162, .nMaskReg = 240}, {.nOffsetReg = 162, .nMaskReg = 3840}, {.nOffsetReg = 162, .nMaskReg = 0xf000}, {.nOffsetReg = 164, .nMaskReg = 15}, };
    void *pVirtBankBase;
    pVirtBankBase = (void *)handle->isp_dpc_cfg;
    IspRegIndexTableWM(hnd,pVirtBankBase,&pIspShd->isp_dpc_cfg,stApplyDPCRegTable0, 0x56);
    _HalIspRegW(hnd,(u16 *)((int)pVirtBankBase + 0x14c), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x14c), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x160));
    _HalIspRegW(hnd,(u16 *)((int)pVirtBankBase + 0x164), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x164), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x178));
    _HalIspRegW(hnd,(u16 *)((int)pVirtBankBase + 0x17c), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x17c), (u16 *)((u8 *)&(pIspShd->isp_dpc_cfg) + 0x190));
    return 0;
}

int HalIspApplySpikeNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stApplySpikeNRRegTable[42] = { {.nOffsetReg = 64, .nMaskReg = 1}, {.nOffsetReg = 64, .nMaskReg = 2}, {.nOffsetReg = 66, .nMaskReg = 15}, {.nOffsetReg = 68, .nMaskReg = 1023}, {.nOffsetReg = 70, .nMaskReg = 31}, {.nOffsetReg = 72, .nMaskReg = 1023}, {.nOffsetReg = 74, .nMaskReg = 7}, {.nOffsetReg = 76, .nMaskReg = 7}, {.nOffsetReg = 78, .nMaskReg = 7}, {.nOffsetReg = 80, .nMaskReg = 1023}, {.nOffsetReg = 96, .nMaskReg = 4095}, {.nOffsetReg = 98, .nMaskReg = 4095}, {.nOffsetReg = 100, .nMaskReg = 4095}, {.nOffsetReg = 102, .nMaskReg = 4095}, {.nOffsetReg = 104, .nMaskReg = 4095}, {.nOffsetReg = 106, .nMaskReg = 2047}, {.nOffsetReg = 108, .nMaskReg = 2047}, {.nOffsetReg = 110, .nMaskReg = 2047}, {.nOffsetReg = 112, .nMaskReg = 2047}, {.nOffsetReg = 114, .nMaskReg = 2047}, {.nOffsetReg = 116, .nMaskReg = 0xffff}, {.nOffsetReg = 118, .nMaskReg = 0xffff}, {.nOffsetReg = 120, .nMaskReg = 0xffff}, {.nOffsetReg = 122, .nMaskReg = 0xffff}, {.nOffsetReg = 124, .nMaskReg = 0xffff}, {.nOffsetReg = 126, .nMaskReg = 0xffff}, {.nOffsetReg = 128, .nMaskReg = 15}, {.nOffsetReg = 130, .nMaskReg = 127}, {.nOffsetReg = 130, .nMaskReg = 0x7f00}, {.nOffsetReg = 132, .nMaskReg = 127}, {.nOffsetReg = 132, .nMaskReg = 0x7f00}, {.nOffsetReg = 134, .nMaskReg = 127}, {.nOffsetReg = 134, .nMaskReg = 0x7f00}, {.nOffsetReg = 136, .nMaskReg = 127}, {.nOffsetReg = 136, .nMaskReg = 0x7f00}, {.nOffsetReg = 138, .nMaskReg = 127}, {.nOffsetReg = 138, .nMaskReg = 0x7f00}, {.nOffsetReg = 140, .nMaskReg = 127}, {.nOffsetReg = 140, .nMaskReg = 0x7f00}, {.nOffsetReg = 142, .nMaskReg = 127}, {.nOffsetReg = 142, .nMaskReg = 0x7f00}, {.nOffsetReg = 144, .nMaskReg = 127}, };
    IspRegIndexTableWM(hnd,handle->isp_ct_spk_cfg,&pIspShd->isp_ct_spk_cfg, stApplySpikeNRRegTable,0x2a);
    return 0;
}

inline int HalIspApplyBSNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyDM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyDMRegTable[34] = { {.nMaskReg = 1}, {.nMaskReg = 16}, {.nMaskReg = 256}, {.nMaskReg = 1024}, {.nMaskReg = 0x3000}, {.nMaskReg = 0x8000}, {.nOffsetReg = 4, .nMaskReg = 63}, {.nOffsetReg = 8, .nMaskReg = 63}, {.nOffsetReg = 10, .nMaskReg = 15}, {.nOffsetReg = 14, .nMaskReg = 7}, {.nOffsetReg = 14, .nMaskReg = 112}, {.nOffsetReg = 14, .nMaskReg = 1792}, {.nOffsetReg = 14, .nMaskReg = 0x7000}, {.nOffsetReg = 16, .nMaskReg = 7}, {.nOffsetReg = 16, .nMaskReg = 112}, {.nOffsetReg = 16, .nMaskReg = 1792}, {.nOffsetReg = 16, .nMaskReg = 0x7000}, {.nOffsetReg = 54, .nMaskReg = 7}, {.nOffsetReg = 56, .nMaskReg = 255}, {.nOffsetReg = 58, .nMaskReg = 1}, {.nOffsetReg = 58, .nMaskReg = 2}, {.nOffsetReg = 58, .nMaskReg = 4}, {.nOffsetReg = 58, .nMaskReg = 112}, {.nOffsetReg = 60, .nMaskReg = 255}, {.nOffsetReg = 62, .nMaskReg = 31}, {.nOffsetReg = 64, .nMaskReg = 7}, {.nOffsetReg = 66, .nMaskReg = 255}, {.nOffsetReg = 68, .nMaskReg = 31}, {.nOffsetReg = 70, .nMaskReg = 7}, {.nOffsetReg = 70, .nMaskReg = 112}, {.nOffsetReg = 70, .nMaskReg = 1792}, {.nOffsetReg = 72, .nMaskReg = 255}, {.nOffsetReg = 72, .nMaskReg = 0xff00}, {.nOffsetReg = 74, .nMaskReg = 255}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_ci *pVirtBankBase;
    pVirtBankBase = hal->isp_ci_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_ci_cfg,stApplyDMRegTable,0x22);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x24), (u16 *)((u8 *)&pIspShd->isp_ci_cfg + 0x24), (u16 *)((u8 *)&pIspShd->isp_ci_cfg + 0x30));
    return 0;
}

int HalIspApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyGammaC2ARegTable[3] = {{.nMaskReg = 1}, {.nOffsetReg = 4, .nMaskReg = 1}, {.nOffsetReg = 6, .nMaskReg = 1023}};
    IspHalHandle_t *hal = (void *)hnd;

    IspRegIndexTableWM(hal,hal->isp_pxl1_cfg,&pIspShd->isp_pxl1_cfg, stApplyGammaC2ARegTable,3);
    return 0;
}

int HalIspApplyGE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyANTICT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyANTICTRegTable[23] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 4}, {.nMaskReg = 8}, {.nOffsetReg = 8, .nMaskReg = 255}, {.nOffsetReg = 10, .nMaskReg = 255}, {.nOffsetReg = 12, .nMaskReg = 4095}, {.nOffsetReg = 14, .nMaskReg = 15}, {.nOffsetReg = 16, .nMaskReg = 127}, {.nOffsetReg = 16, .nMaskReg = 0x7f00}, {.nOffsetReg = 18, .nMaskReg = 127}, {.nOffsetReg = 18, .nMaskReg = 0x7f00}, {.nOffsetReg = 20, .nMaskReg = 127}, {.nOffsetReg = 20, .nMaskReg = 0x7f00}, {.nOffsetReg = 22, .nMaskReg = 127}, {.nOffsetReg = 22, .nMaskReg = 0x7f00}, {.nOffsetReg = 24, .nMaskReg = 127}, {.nOffsetReg = 24, .nMaskReg = 0x7f00}, {.nOffsetReg = 26, .nMaskReg = 127}, {.nOffsetReg = 26, .nMaskReg = 0x7f00}, {.nOffsetReg = 28, .nMaskReg = 127}, {.nOffsetReg = 28, .nMaskReg = 0x7f00}, {.nOffsetReg = 30, .nMaskReg = 127}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_ct_spk_cfg,&pIspShd->isp_ct_spk_cfg, stApplyANTICTRegTable,0x17);
    return 0;
}

int HalIspApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stApplyRgbirRegTable[26] = { {.nMaskReg = 4}, {.nOffsetReg = 8, .nMaskReg = 15}, {.nOffsetReg = 8, .nMaskReg = 240}, {.nOffsetReg = 8, .nMaskReg = 3840}, {.nOffsetReg = 8, .nMaskReg = 0xf000}, {.nOffsetReg = 10, .nMaskReg = 15}, {.nOffsetReg = 12, .nMaskReg = 4095}, {.nOffsetReg = 14, .nMaskReg = 4095}, {.nOffsetReg = 16, .nMaskReg = 4095}, {.nOffsetReg = 18, .nMaskReg = 4095}, {.nOffsetReg = 20, .nMaskReg = 4095}, {.nOffsetReg = 22, .nMaskReg = 4095}, {.nOffsetReg = 24, .nMaskReg = 4095}, {.nOffsetReg = 26, .nMaskReg = 4095}, {.nOffsetReg = 28, .nMaskReg = 4095}, {.nOffsetReg = 30, .nMaskReg = 4095}, {.nOffsetReg = 32, .nMaskReg = 4095}, {.nOffsetReg = 34, .nMaskReg = 4095}, {.nOffsetReg = 36, .nMaskReg = 4095}, {.nOffsetReg = 38, .nMaskReg = 4095}, {.nOffsetReg = 40, .nMaskReg = 4095}, {.nOffsetReg = 42, .nMaskReg = 4095}, {.nOffsetReg = 44, .nMaskReg = 4095}, {.nOffsetReg = 46, .nMaskReg = 4095}, {.nOffsetReg = 50, .nMaskReg = 4095}, {.nOffsetReg = 50, .nMaskReg = 0xf000}, };
    IspRegIndexTableWM(hnd,handle->isp_rgbir_cfg,&pIspShd->isp_rgbir_cfg, stApplyRgbirRegTable,0x1a);
    return 0;
}

int HalIspApplyFalseColor(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDECOMP(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyDECOMPIsp6RegTable[2] = {{.nMaskReg = 1}, {.nOffsetReg = 120, .nMaskReg = 3}};
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_decomp *pVirtBankBase;

    pVirtBankBase = hal->isp_decomp_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_decomp_cfg, stApplyDECOMPIsp6RegTable,2);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x4),(u16 *)((u8 *)&pIspShd->isp_decomp_cfg + 0x4), (u16 *)((u8 *)&pIspShd->isp_decomp_cfg + 0xec));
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
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stApplyOBCP1RegTable[10] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nOffsetReg = 2, .nMaskReg = 0xffff}, {.nOffsetReg = 4, .nMaskReg = 0xffff}, {.nOffsetReg = 6, .nMaskReg = 0xffff}, {.nOffsetReg = 8, .nMaskReg = 0xffff}, {.nOffsetReg = 10, .nMaskReg = 0x3fff}, {.nOffsetReg = 12, .nMaskReg = 0x3fff}, {.nOffsetReg = 14, .nMaskReg = 0x3fff}, {.nOffsetReg = 16, .nMaskReg = 0x3fff}, };
    IspRegIndexTableWM(hnd,handle->isp_gain1_cfg,pIspShdPerFrame, stApplyOBCP1RegTable,10);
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
    static IspRegIndexTableWM_t stApplyLSCRegTable[8] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nOffsetReg = 2, .nMaskReg = 0x1fff}, {.nOffsetReg = 4, .nMaskReg = 0x1fff}, {.nOffsetReg = 6, .nMaskReg = 31}, {.nOffsetReg = 8, .nMaskReg = 255}, {.nOffsetReg = 10, .nMaskReg = 2047}, {.nOffsetReg = 12, .nMaskReg = 2047}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_lsc *pVirtBankBase;
    pVirtBankBase = hal->isp_lsc_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_lsc_cfg,stApplyLSCRegTable,8);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x40),(u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x40), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0xbc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xc0),(u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x13c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x140), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x140), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x1bc));
    return 0;
}

int HalIspApplyLSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyALSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyALSCRegTable[10] = { {.nOffsetReg = 128, .nMaskReg = 1}, {.nOffsetReg = 128, .nMaskReg = 2}, {.nOffsetReg = 128, .nMaskReg = 4}, {.nOffsetReg = 130, .nMaskReg = 4095}, {.nOffsetReg = 132, .nMaskReg = 4095}, {.nOffsetReg = 134, .nMaskReg = 255}, {.nOffsetReg = 134, .nMaskReg = 0xff00}, {.nOffsetReg = 136, .nMaskReg = 255}, {.nOffsetReg = 148, .nMaskReg = 4095}, {.nOffsetReg = 150, .nMaskReg = 4095}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_alsc *pVirtBankBase;
    pVirtBankBase = hal->isp_alsc_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_alsc_cfg,stApplyALSCRegTable, 10);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x140), (u16 *)((u8 *)&(pIspShd->isp_alsc_cfg) + 0x140), (u16 *)((u8 *)&(pIspShd->isp_alsc_cfg) + 0x170));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x180), (u16 *)((u8 *)&(pIspShd->isp_alsc_cfg) + 0x180), (u16 *)((u8 *)&(pIspShd->isp_alsc_cfg) + 0x1b0));
    return 0;
}

int HalIspApplyALSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyHDR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyHdrRegTable[70] = { {.nMaskReg = 4}, {.nMaskReg = 8}, {.nMaskReg = 16}, {.nMaskReg = 32}, {.nMaskReg = 64}, {.nMaskReg = 128}, {.nMaskReg = 256}, {.nOffsetReg = 4, .nMaskReg = 255}, {.nOffsetReg = 4, .nMaskReg = 0xff00}, {.nOffsetReg = 12, .nMaskReg = 2047}, {.nOffsetReg = 12, .nMaskReg = 0x4000}, {.nOffsetReg = 12, .nMaskReg = 0x8000}, {.nOffsetReg = 20, .nMaskReg = 3}, {.nOffsetReg = 20, .nMaskReg = 12}, {.nOffsetReg = 86, .nMaskReg = 1}, {.nOffsetReg = 86, .nMaskReg = 192}, {.nOffsetReg = 86, .nMaskReg = 0x7000}, {.nOffsetReg = 88, .nMaskReg = 1023}, {.nOffsetReg = 90, .nMaskReg = 1023}, {.nOffsetReg = 92, .nMaskReg = 0xffff}, {.nOffsetReg = 132, .nMaskReg = 7}, {.nOffsetReg = 132, .nMaskReg = 112}, {.nOffsetReg = 132, .nMaskReg = 1792}, {.nOffsetReg = 132, .nMaskReg = 0x7000}, {.nOffsetReg = 134, .nMaskReg = 7}, {.nOffsetReg = 134, .nMaskReg = 112}, {.nOffsetReg = 136, .nMaskReg = 511}, {.nOffsetReg = 138, .nMaskReg = 511}, {.nOffsetReg = 140, .nMaskReg = 511}, {.nOffsetReg = 142, .nMaskReg = 511}, {.nOffsetReg = 144, .nMaskReg = 511}, {.nOffsetReg = 146, .nMaskReg = 511}, {.nOffsetReg = 148, .nMaskReg = 511}, {.nOffsetReg = 150, .nMaskReg = 7}, {.nOffsetReg = 150, .nMaskReg = 112}, {.nOffsetReg = 150, .nMaskReg = 1792}, {.nOffsetReg = 150, .nMaskReg = 0x7000}, {.nOffsetReg = 152, .nMaskReg = 7}, {.nOffsetReg = 152, .nMaskReg = 112}, {.nOffsetReg = 154, .nMaskReg = 511}, {.nOffsetReg = 156, .nMaskReg = 511}, {.nOffsetReg = 158, .nMaskReg = 511}, {.nOffsetReg = 160, .nMaskReg = 511}, {.nOffsetReg = 162, .nMaskReg = 511}, {.nOffsetReg = 164, .nMaskReg = 511}, {.nOffsetReg = 166, .nMaskReg = 511}, {.nOffsetReg = 170, .nMaskReg = 0xffff}, {.nOffsetReg = 172, .nMaskReg = 0xffff}, {.nOffsetReg = 174, .nMaskReg = 0xffff}, {.nOffsetReg = 176, .nMaskReg = 0xffff}, {.nOffsetReg = 180, .nMaskReg = 0xffff}, {.nOffsetReg = 182, .nMaskReg = 3}, {.nOffsetReg = 184, .nMaskReg = 0xffff}, {.nOffsetReg = 186, .nMaskReg = 3}, {.nOffsetReg = 188, .nMaskReg = 0xffff}, {.nOffsetReg = 190, .nMaskReg = 3}, {.nOffsetReg = 192, .nMaskReg = 0xffff}, {.nOffsetReg = 194, .nMaskReg = 3}, {.nOffsetReg = 196, .nMaskReg = 4095}, {.nOffsetReg = 198, .nMaskReg = 4095}, {.nOffsetReg = 200, .nMaskReg = 4095}, {.nOffsetReg = 202, .nMaskReg = 4095}, {.nOffsetReg = 214, .nMaskReg = 4095}, {.nOffsetReg = 216, .nMaskReg = 4095}, {.nOffsetReg = 218, .nMaskReg = 4095}, {.nOffsetReg = 220, .nMaskReg = 4095}, {.nOffsetReg = 230, .nMaskReg = 4095}, {.nOffsetReg = 232, .nMaskReg = 1023}, {.nOffsetReg = 234, .nMaskReg = 1023}, {.nOffsetReg = 236, .nMaskReg = 0xffff}, };
    static IspRegIndexTableWM_t stApplyHdr1RegTable[44] = { {.nMaskReg = 7}, {.nMaskReg = 112}, {.nMaskReg = 1792}, {.nMaskReg = 0x7000}, {.nOffsetReg = 2, .nMaskReg = 7}, {.nOffsetReg = 2, .nMaskReg = 112}, {.nOffsetReg = 4, .nMaskReg = 511}, {.nOffsetReg = 6, .nMaskReg = 511}, {.nOffsetReg = 8, .nMaskReg = 511}, {.nOffsetReg = 10, .nMaskReg = 511}, {.nOffsetReg = 12, .nMaskReg = 511}, {.nOffsetReg = 14, .nMaskReg = 511}, {.nOffsetReg = 16, .nMaskReg = 511}, {.nOffsetReg = 32, .nMaskReg = 1023}, {.nOffsetReg = 34, .nMaskReg = 511}, {.nOffsetReg = 36, .nMaskReg = 15}, {.nOffsetReg = 38, .nMaskReg = 511}, {.nOffsetReg = 40, .nMaskReg = 511}, {.nOffsetReg = 42, .nMaskReg = 511}, {.nOffsetReg = 48, .nMaskReg = 2047}, {.nOffsetReg = 50, .nMaskReg = 2047}, {.nOffsetReg = 52, .nMaskReg = 2047}, {.nOffsetReg = 54, .nMaskReg = 2047}, {.nOffsetReg = 56, .nMaskReg = 2047}, {.nOffsetReg = 58, .nMaskReg = 2047}, {.nOffsetReg = 60, .nMaskReg = 2047}, {.nOffsetReg = 62, .nMaskReg = 2047}, {.nOffsetReg = 64, .nMaskReg = 7}, {.nOffsetReg = 64, .nMaskReg = 112}, {.nOffsetReg = 64, .nMaskReg = 1792}, {.nOffsetReg = 64, .nMaskReg = 0x7000}, {.nOffsetReg = 66, .nMaskReg = 7}, {.nOffsetReg = 66, .nMaskReg = 112}, {.nOffsetReg = 68, .nMaskReg = 511}, {.nOffsetReg = 70, .nMaskReg = 511}, {.nOffsetReg = 72, .nMaskReg = 511}, {.nOffsetReg = 74, .nMaskReg = 511}, {.nOffsetReg = 76, .nMaskReg = 511}, {.nOffsetReg = 78, .nMaskReg = 511}, {.nOffsetReg = 80, .nMaskReg = 511}, {.nOffsetReg = 128, .nMaskReg = 1}, {.nOffsetReg = 130, .nMaskReg = 63}, {.nOffsetReg = 130, .nMaskReg = 0x3f00}, {.nOffsetReg = 156, .nMaskReg = 7}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_hdr1 *piVar1;
    volatile iford_reg_isp_hdr *pVirtBankBase;
    pVirtBankBase = hal->isp_hdr_cfg;
    piVar1 = hal->isp_hdr1_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_hdr_cfg, stApplyHdrRegTable,0x46);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x2c),(u16 *)((u8 *)&(pIspShd->isp_hdr_cfg) + 0x2c), (u16 *)((u8 *)&(pIspShd->isp_hdr_cfg) + 0x68));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xc0),(u16 *)((u8 *)&(pIspShd->isp_hdr_cfg) + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_hdr_cfg) + 0xfc));
    IspRegIndexTableWM(hal,hal->isp_hdr1_cfg,&pIspShd->isp_hdr1_cfg, stApplyHdr1RegTable,0x2c);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x108),(u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x108), (u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x10c));
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar1 + 0x110), (u16 *)(u16 *)((u8 *)&pIspShd->isp_hdr1_cfg + 0x110), (u16 *)(u16 *)((u8 *)&pIspShd->isp_hdr1_cfg + 0x11c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x120),(u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x120), (u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x124));
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar1 + 0x128), (u16 *)(u16 *)((u8 *)&pIspShd->isp_hdr1_cfg + 0x128), (u16 *)(u16 *)((u8 *)&pIspShd->isp_hdr1_cfg + 0x134));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x140),(u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x140), (u16 *)((u8 *)&(pIspShd->isp_hdr1_cfg) + 0x17c));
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
    static IspRegIndexTableWM_t stApplyWdrLocWdr0RegTable[53] = { {.nMaskReg = 1}, {.nMaskReg = 12}, {.nMaskReg = 48}, {.nMaskReg = 128}, {.nMaskReg = 512}, {.nMaskReg = 2048}, {.nMaskReg = 0x1000}, {.nMaskReg = 0x2000}, {.nMaskReg = 0xc000}, {.nOffsetReg = 2, .nMaskReg = 1}, {.nOffsetReg = 2, .nMaskReg = 2}, {.nOffsetReg = 2, .nMaskReg = 4}, {.nOffsetReg = 2, .nMaskReg = 8}, {.nOffsetReg = 2, .nMaskReg = 16}, {.nOffsetReg = 2, .nMaskReg = 32}, {.nOffsetReg = 2, .nMaskReg = 128}, {.nOffsetReg = 2, .nMaskReg = 0xff00}, {.nOffsetReg = 4, .nMaskReg = 4095}, {.nOffsetReg = 4, .nMaskReg = 0xc000}, {.nOffsetReg = 6, .nMaskReg = 4095}, {.nOffsetReg = 6, .nMaskReg = 0xc000}, {.nOffsetReg = 8, .nMaskReg = 255}, {.nOffsetReg = 8, .nMaskReg = 0xff00}, {.nOffsetReg = 14, .nMaskReg = 255}, {.nOffsetReg = 14, .nMaskReg = 0x7f00}, {.nOffsetReg = 14, .nMaskReg = 0x8000}, {.nOffsetReg = 16, .nMaskReg = 15}, {.nOffsetReg = 16, .nMaskReg = 240}, {.nOffsetReg = 16, .nMaskReg = 3840}, {.nOffsetReg = 24, .nMaskReg = 1}, {.nOffsetReg = 24, .nMaskReg = 2}, {.nOffsetReg = 24, .nMaskReg = 4}, {.nOffsetReg = 24, .nMaskReg = 0xff00}, {.nOffsetReg = 26, .nMaskReg = 7}, {.nOffsetReg = 26, .nMaskReg = 48}, {.nOffsetReg = 26, .nMaskReg = 1792}, {.nOffsetReg = 26, .nMaskReg = 0x3000}, {.nOffsetReg = 36, .nMaskReg = 255}, {.nOffsetReg = 36, .nMaskReg = 0xff00}, {.nOffsetReg = 38, .nMaskReg = 255}, {.nOffsetReg = 38, .nMaskReg = 0xff00}, {.nOffsetReg = 40, .nMaskReg = 255}, {.nOffsetReg = 40, .nMaskReg = 0xff00}, {.nOffsetReg = 42, .nMaskReg = 255}, {.nOffsetReg = 42, .nMaskReg = 0xff00}, {.nOffsetReg = 44, .nMaskReg = 255}, {.nOffsetReg = 46, .nMaskReg = 4095}, {.nOffsetReg = 48, .nMaskReg = 4095}, {.nOffsetReg = 52, .nMaskReg = 2047}, {.nOffsetReg = 54, .nMaskReg = 2047}, {.nOffsetReg = 56, .nMaskReg = 2047}, {.nOffsetReg = 58, .nMaskReg = 2047}, {.nOffsetReg = 232, .nMaskReg = 768}, };
    static IspRegIndexTableWM_t stApplyWdrLocWdr1RegTable[9] = { {.nMaskReg = 4095}, {.nOffsetReg = 2, .nMaskReg = 4095}, {.nOffsetReg = 4, .nMaskReg = 4095}, {.nOffsetReg = 18, .nMaskReg = 4095}, {.nOffsetReg = 20, .nMaskReg = 4095}, {.nOffsetReg = 22, .nMaskReg = 0x1fff}, {.nOffsetReg = 24, .nMaskReg = 0x1fff}, {.nOffsetReg = 26, .nMaskReg = 31}, {.nOffsetReg = 26, .nMaskReg = 0x1f00}, };
    static IspRegIndexTableWM_t stApplyWdrLocWdr2RegTable[20] = { {.nMaskReg = 15}, {.nMaskReg = 0xff00}, {.nOffsetReg = 2, .nMaskReg = 255}, {.nOffsetReg = 4, .nMaskReg = 255}, {.nOffsetReg = 6, .nMaskReg = 3}, {.nOffsetReg = 6, .nMaskReg = 1792}, {.nOffsetReg = 8, .nMaskReg = 127}, {.nOffsetReg = 10, .nMaskReg = 127}, {.nOffsetReg = 12, .nMaskReg = 255}, {.nOffsetReg = 14, .nMaskReg = 15}, {.nOffsetReg = 14, .nMaskReg = 0x7ff0}, {.nOffsetReg = 16, .nMaskReg = 1}, {.nOffsetReg = 18, .nMaskReg = 255}, {.nOffsetReg = 20, .nMaskReg = 255}, {.nOffsetReg = 22, .nMaskReg = 1023}, {.nOffsetReg = 24, .nMaskReg = 1}, {.nOffsetReg = 26, .nMaskReg = 255}, {.nOffsetReg = 28, .nMaskReg = 255}, {.nOffsetReg = 30, .nMaskReg = 1023}, {.nOffsetReg = 32, .nMaskReg = 63}, };
    IspHalHandle_t *hal = (void *)hnd;
    u8 bVar1;
    u8 bVar2;
    u16 uVar5;
    volatile iford_reg_isp_wdr0 *pVirtBankBase;
    u16 uVar6;
    volatile iford_reg_isp_wdr1 *piVar7;
    pVirtBankBase = hal->isp_wdr0_cfg;
    piVar7 = hal->isp_wdr1_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_wdr0_cfg, stApplyWdrLocWdr0RegTable,0x35);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xa0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xa0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xbc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xc0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xc0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xdc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xe0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xe0), (u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0xfc));
    uVar5 = pIspShdPerFrame->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1;
    uVar6 = pIspShdPerFrame->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1;
    HalIspWdrSetWdmaConfig(hal,uVar5,uVar6,E_ISP_WDR_PIPE_BIG,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    HalIspWdrSetRdmaConfig(hal,uVar5,uVar6,E_ISP_WDR_PIPE_BIG,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    IspRegIndexTableWM(hal,hal->isp_wdr1_cfg,&pIspShdPerFrame->isp_wdr1_cfg, stApplyWdrLocWdr1RegTable,9);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar7 + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_wdr1_cfg) + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_wdr1_cfg) + 0x4c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar7 + 0x80), (u16 *)((u8 *)&(pIspShdPerFrame->isp_wdr1_cfg) + 0x80), (u16 *)((u8 *)&(pIspShdPerFrame->isp_wdr1_cfg) + 0x8c));
    bVar1 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly2_xm1;
    bVar2 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1;
    HalIspWdrSetWdmaConfig(hal,(u16)bVar1,(u16)bVar2,E_ISP_WDR_PIPE_LY2, pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    uVar5 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly3_xm1;
    HalIspWdrSetRdmaConfig(hal,(u16)bVar1,(u16)bVar2,E_ISP_WDR_PIPE_LY2, pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    uVar6 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly3_ym1;
    HalIspWdrSetWdmaConfig(hal,uVar5,uVar6,E_ISP_WDR_PIPE_LY3,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    HalIspWdrSetRdmaConfig(hal,uVar5,uVar6,E_ISP_WDR_PIPE_LY3,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_en);
    IspRegIndexTableWM(hal,hal->isp_wdr2_cfg,&pIspShdPerFrame->isp_wdr2_cfg, stApplyWdrLocWdr2RegTable,0x14);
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
    static IspRegIndexTableWM_t stApply3dnr0RegTable[24] = { {.nOffsetReg = 6, .nMaskReg = 16}, {.nOffsetReg = 6, .nMaskReg = 8}, {.nOffsetReg = 6, .nMaskReg = 32}, {.nOffsetReg = 6, .nMaskReg = 64}, {.nOffsetReg = 6, .nMaskReg = 128}, {.nOffsetReg = 96, .nMaskReg = 240}, {.nOffsetReg = 6, .nMaskReg = 768}, {.nOffsetReg = 6, .nMaskReg = 0x8000}, {.nOffsetReg = 10, .nMaskReg = 15}, {.nOffsetReg = 10, .nMaskReg = 240}, {.nOffsetReg = 76, .nMaskReg = 31}, {.nOffsetReg = 76, .nMaskReg = 992}, {.nOffsetReg = 76, .nMaskReg = 0x7c00}, {.nOffsetReg = 78, .nMaskReg = 31}, {.nOffsetReg = 78, .nMaskReg = 992}, {.nOffsetReg = 64, .nMaskReg = 127}, {.nOffsetReg = 96, .nMaskReg = 1}, {.nOffsetReg = 96, .nMaskReg = 0x1f00}, {.nOffsetReg = 192, .nMaskReg = 0x7fff}, {.nOffsetReg = 194, .nMaskReg = 0x7fff}, {.nOffsetReg = 196, .nMaskReg = 0x7fff}, {.nOffsetReg = 198, .nMaskReg = 0x7fff}, {.nOffsetReg = 154, .nMaskReg = 127}, {.nOffsetReg = 154, .nMaskReg = 256}, };
    static IspRegIndexTableWM_t stApply3dnr2RegTable[72] = { {.nMaskReg = 0x3fff}, {.nOffsetReg = 2, .nMaskReg = 0x3fff}, {.nOffsetReg = 4, .nMaskReg = 0x3fff}, {.nOffsetReg = 6, .nMaskReg = 0x3fff}, {.nOffsetReg = 8, .nMaskReg = 0x3fff}, {.nOffsetReg = 10, .nMaskReg = 0x3fff}, {.nOffsetReg = 12, .nMaskReg = 0x3fff}, {.nOffsetReg = 14, .nMaskReg = 0x3fff}, {.nOffsetReg = 16, .nMaskReg = 0x3fff}, {.nOffsetReg = 18, .nMaskReg = 0x3fff}, {.nOffsetReg = 20, .nMaskReg = 0x3fff}, {.nOffsetReg = 22, .nMaskReg = 0x3fff}, {.nOffsetReg = 26, .nMaskReg = 0x3fff}, {.nOffsetReg = 28, .nMaskReg = 0x3fff}, {.nOffsetReg = 30, .nMaskReg = 0x3fff}, {.nOffsetReg = 32, .nMaskReg = 0x3fff}, {.nOffsetReg = 34, .nMaskReg = 0x3fff}, {.nOffsetReg = 36, .nMaskReg = 0x3fff}, {.nOffsetReg = 38, .nMaskReg = 0x3fff}, {.nOffsetReg = 40, .nMaskReg = 0x3fff}, {.nOffsetReg = 42, .nMaskReg = 0x3fff}, {.nOffsetReg = 44, .nMaskReg = 0x3fff}, {.nOffsetReg = 46, .nMaskReg = 0x3fff}, {.nOffsetReg = 48, .nMaskReg = 0x3fff}, {.nOffsetReg = 52, .nMaskReg = 0x3fff}, {.nOffsetReg = 54, .nMaskReg = 0x3fff}, {.nOffsetReg = 56, .nMaskReg = 0x3fff}, {.nOffsetReg = 58, .nMaskReg = 0x3fff}, {.nOffsetReg = 60, .nMaskReg = 0x3fff}, {.nOffsetReg = 62, .nMaskReg = 0x3fff}, {.nOffsetReg = 64, .nMaskReg = 0x3fff}, {.nOffsetReg = 66, .nMaskReg = 0x3fff}, {.nOffsetReg = 68, .nMaskReg = 0x3fff}, {.nOffsetReg = 70, .nMaskReg = 0x3fff}, {.nOffsetReg = 72, .nMaskReg = 0x3fff}, {.nOffsetReg = 74, .nMaskReg = 0x3fff}, {.nOffsetReg = 78, .nMaskReg = 0x1fff}, {.nOffsetReg = 80, .nMaskReg = 0x1fff}, {.nOffsetReg = 82, .nMaskReg = 0x1fff}, {.nOffsetReg = 84, .nMaskReg = 0x1fff}, {.nOffsetReg = 86, .nMaskReg = 0x1fff}, {.nOffsetReg = 88, .nMaskReg = 0x1fff}, {.nOffsetReg = 90, .nMaskReg = 0x1fff}, {.nOffsetReg = 92, .nMaskReg = 0x1fff}, {.nOffsetReg = 94, .nMaskReg = 0x1fff}, {.nOffsetReg = 96, .nMaskReg = 0x1fff}, {.nOffsetReg = 98, .nMaskReg = 0x1fff}, {.nOffsetReg = 100, .nMaskReg = 0x1fff}, {.nOffsetReg = 104, .nMaskReg = 0x1fff}, {.nOffsetReg = 106, .nMaskReg = 0x1fff}, {.nOffsetReg = 108, .nMaskReg = 0x1fff}, {.nOffsetReg = 110, .nMaskReg = 0x1fff}, {.nOffsetReg = 112, .nMaskReg = 0x1fff}, {.nOffsetReg = 114, .nMaskReg = 0x1fff}, {.nOffsetReg = 116, .nMaskReg = 0x1fff}, {.nOffsetReg = 118, .nMaskReg = 0x1fff}, {.nOffsetReg = 120, .nMaskReg = 0x1fff}, {.nOffsetReg = 122, .nMaskReg = 0x1fff}, {.nOffsetReg = 124, .nMaskReg = 0x1fff}, {.nOffsetReg = 126, .nMaskReg = 0x1fff}, {.nOffsetReg = 130, .nMaskReg = 0x1fff}, {.nOffsetReg = 132, .nMaskReg = 0x1fff}, {.nOffsetReg = 134, .nMaskReg = 0x1fff}, {.nOffsetReg = 136, .nMaskReg = 0x1fff}, {.nOffsetReg = 138, .nMaskReg = 0x1fff}, {.nOffsetReg = 140, .nMaskReg = 0x1fff}, {.nOffsetReg = 142, .nMaskReg = 0x1fff}, {.nOffsetReg = 144, .nMaskReg = 0x1fff}, {.nOffsetReg = 146, .nMaskReg = 0x1fff}, {.nOffsetReg = 148, .nMaskReg = 0x1fff}, {.nOffsetReg = 150, .nMaskReg = 0x1fff}, {.nOffsetReg = 152, .nMaskReg = 0x1fff}, };
    static IspRegIndexTableWM_t stApplyTnrRegTable[4] = { {.nMaskReg = 2}, {.nOffsetReg = 2, .nMaskReg = 127}, {.nOffsetReg = 2, .nMaskReg = 0x7f00}, {.nOffsetReg = 24, .nMaskReg = 768}, };
    static IspRegIndexTableWM_t stApplyTnrLogRegTable[2] = {{.nMaskReg = 1}, {.nMaskReg = 2}};
    IspHalHandle_t *hal = (void *)hnd;
    int iVar1;
    volatile iford_reg_isp_dnr02 *pVirtBankBase;
    volatile iford_reg_isp_tnr *pVirtBankBase_00;
    volatile iford_reg_isp_dnr01 *dest;
    volatile iford_reg_isp_tnr_log *pVirtBankBase_01;
    volatile iford_reg_isp_dnr00 *pVirtBankBase_02;
    pVirtBankBase = hal->isp_3dnr2_cfg;
    pVirtBankBase_02 = hal->isp_3dnr0_cfg;
    dest = hal->isp_3dnr1_cfg;
    pVirtBankBase_00 = hal->isp_tnr_cfg;
    pVirtBankBase_01 = hal->isp_tnr_log_cfg;
    if (dnr_engine == 0)
    {
        IspRegIndexTableWM(hal,pVirtBankBase_02,&pIspShdPerFrame->isp_3dnr0_cfg, stApply3dnr0RegTable,0x18);
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_02 + 0xc4), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0xc4), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0x100));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_02 + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0x110));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_02 + 0x114), (u16 *)((u8 *)&pIspShdPerFrame->isp_3dnr0_cfg + 0x114), (u16 *)((u8 *)&pIspShdPerFrame->isp_3dnr0_cfg + 0x130));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_02 + 0x190), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0x190), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr0_cfg) + 0x19c));
        _HalIspRegW(hal,(u16 *)dest,(u16 *)&pIspShdPerFrame->isp_3dnr1_cfg, (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x2c));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x34), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x34), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x60));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x68), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x68), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x94));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x9c), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x9c), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0xc8));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xd0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0xd0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0xfc));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x130));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x134), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x134), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x150));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x154), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x154), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x170));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x174), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x174), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x190));
        _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x194), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x194), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr1_cfg) + 0x1b0));
        IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_3dnr2_cfg, stApply3dnr2RegTable,0x48);
        _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x180), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr2_cfg) + 0x180), (u16 *)((u8 *)&(pIspShdPerFrame->isp_3dnr2_cfg) + 0x1c0));
        IspRegWM(hal,hal->isp0_cfg,0x46,pIspShd->isp0_cfg.reg_mask_isp_misc_frame_done,1);
        IspRegIndexTableWM(hal,pVirtBankBase_00,&pIspShd->isp_tnr_cfg, stApplyTnrRegTable,4);
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_00 + 0x40), (u16 *)((u8 *)&(pIspShd->isp_tnr_cfg) + 0x40), (u16 *)((u8 *)&(pIspShd->isp_tnr_cfg) + 0x5c));
        IspRegIndexTableWM(hal,pVirtBankBase_01,&pIspShd->isp_tnr_log_cfg, stApplyTnrLogRegTable,2);
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x4), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x4), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x3c));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x40), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x40), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x78));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x80), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x80), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0xbc));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0xfc));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x100), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x100), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x138));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x140), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x140), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x178));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x180), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x180), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x1bc));
        _HalIspRegW(hal,(u16 *)((u8 *)pVirtBankBase_01 + 0x1c0), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x1c0), (u16 *)((u8 *)&(pIspShd->isp_tnr_log_cfg) + 0x1fc));
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspApply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{

    return 0;
}

int HalIspApplyCCM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyCCMIsp8RegTable[24] = { {.nMaskReg = 1}, {.nOffsetReg = 6, .nMaskReg = 1}, {.nOffsetReg = 6, .nMaskReg = 16}, {.nOffsetReg = 6, .nMaskReg = 256}, {.nOffsetReg = 8, .nMaskReg = 1}, {.nOffsetReg = 8, .nMaskReg = 16}, {.nOffsetReg = 8, .nMaskReg = 256}, {.nOffsetReg = 10, .nMaskReg = 1}, {.nOffsetReg = 10, .nMaskReg = 16}, {.nOffsetReg = 12, .nMaskReg = 1}, {.nOffsetReg = 12, .nMaskReg = 16}, {.nOffsetReg = 12, .nMaskReg = 256}, {.nOffsetReg = 16, .nMaskReg = 0x1fff}, {.nOffsetReg = 18, .nMaskReg = 0x1fff}, {.nOffsetReg = 20, .nMaskReg = 0x1fff}, {.nOffsetReg = 22, .nMaskReg = 0x1fff}, {.nOffsetReg = 24, .nMaskReg = 0x1fff}, {.nOffsetReg = 26, .nMaskReg = 0x1fff}, {.nOffsetReg = 28, .nMaskReg = 0x1fff}, {.nOffsetReg = 30, .nMaskReg = 0x1fff}, {.nOffsetReg = 32, .nMaskReg = 0x1fff}, {.nOffsetReg = 34, .nMaskReg = 0x1fff}, {.nOffsetReg = 36, .nMaskReg = 0x1fff}, {.nOffsetReg = 38, .nMaskReg = 0x1fff}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_pxl0_cfg,&pIspShd->isp_pxl0_cfg, stApplyCCMIsp8RegTable,0x18);
    return 0;
}

int HalIspApplyHSV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyHSVRegTable[31] = { {.nOffsetReg = 64, .nMaskReg = 1}, {.nOffsetReg = 64, .nMaskReg = 2}, {.nOffsetReg = 64, .nMaskReg = 4}, {.nOffsetReg = 64, .nMaskReg = 8}, {.nOffsetReg = 64, .nMaskReg = 48}, {.nOffsetReg = 64, .nMaskReg = 192}, {.nOffsetReg = 64, .nMaskReg = 768}, {.nOffsetReg = 64, .nMaskReg = 3072}, {.nOffsetReg = 64, .nMaskReg = 0x3000}, {.nOffsetReg = 64, .nMaskReg = 0x4000}, {.nOffsetReg = 64, .nMaskReg = 0x8000}, {.nOffsetReg = 66, .nMaskReg = 1}, {.nOffsetReg = 66, .nMaskReg = 2}, {.nOffsetReg = 66, .nMaskReg = 4}, {.nOffsetReg = 66, .nMaskReg = 8}, {.nOffsetReg = 66, .nMaskReg = 16}, {.nOffsetReg = 66, .nMaskReg = 32}, {.nOffsetReg = 66, .nMaskReg = 64}, {.nOffsetReg = 66, .nMaskReg = 128}, {.nOffsetReg = 66, .nMaskReg = 256}, {.nOffsetReg = 66, .nMaskReg = 512}, {.nOffsetReg = 66, .nMaskReg = 1024}, {.nOffsetReg = 66, .nMaskReg = 2048}, {.nOffsetReg = 66, .nMaskReg = 0x1000}, {.nOffsetReg = 66, .nMaskReg = 0x2000}, {.nOffsetReg = 66, .nMaskReg = 0x4000}, {.nOffsetReg = 130, .nMaskReg = 1023}, {.nOffsetReg = 130, .nMaskReg = 0xe000}, {.nOffsetReg = 244, .nMaskReg = 511}, {.nOffsetReg = 244, .nMaskReg = 0xfc00}, {.nOffsetReg = 254, .nMaskReg = 0xff00}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_pxl0 *pVirtBankBase;
    volatile iford_reg_isp_pxl1 *piVar1;
    u8 *pbVar2;
    pVirtBankBase = hal->isp_pxl0_cfg;
    piVar1 = hal->isp_pxl1_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_pxl0_cfg,stApplyHSVRegTable, 0x1f);
    pbVar2 = ((u8 *)&pIspShd->isp_pxl0_cfg + 0xe0);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x88), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0x88), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0xcc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xd0), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0xd0),(u16 *)pbVar2);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xe0),(u16 *)pbVar2, (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0xf0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xf4),(u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0xf4) ,(u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0xf8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xfc),(u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0xfc) ,(u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x100));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x108), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0x108), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0x14c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x150), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x150), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x170));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x174), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x174), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x194));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x198), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x198), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x1b8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1bc), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x1bc), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x1dc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1e0), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x1e0), (u16 *)((u8 *)&(pIspShd->isp_pxl0_cfg) + 0x1e4));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1ec), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0x1ec), (u16 *)((u8 *)&pIspShd->isp_pxl0_cfg + 0x1fc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x100),(u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x100), (u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x104));
    pbVar2 = ((u8 *)&pIspShd->isp_pxl1_cfg + 0x1b0);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x108),(u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x108), (u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x10c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x110),(u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x110), (u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x19c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1a0), (u16 *)((u8 *)&pIspShd->isp_pxl1_cfg + 0x1a0),(u16 *)pbVar2);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1b0),(u16 *)pbVar2, (u16 *)((u8 *)&pIspShd->isp_pxl1_cfg + 0x1c0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1c4),(u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x1c4), (u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x1c8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1cc),(u16 *)((u8 *)&(pIspShd->isp_pxl1_cfg) + 0x1cc), (u16 *)((u8 *)&pIspShd->isp_pxl1_cfg + 0x1fc));
    return 0;
}

int HalIspApplyYCCT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyYCCTRegTable[16] = { {.nOffsetReg = 96, .nMaskReg = 1}, {.nOffsetReg = 98, .nMaskReg = 1023}, {.nOffsetReg = 100, .nMaskReg = 1023}, {.nOffsetReg = 102, .nMaskReg = 1023}, {.nOffsetReg = 104, .nMaskReg = 4095}, {.nOffsetReg = 106, .nMaskReg = 4095}, {.nOffsetReg = 108, .nMaskReg = 4095}, {.nOffsetReg = 110, .nMaskReg = 1023}, {.nOffsetReg = 112, .nMaskReg = 1023}, {.nOffsetReg = 114, .nMaskReg = 1023}, {.nOffsetReg = 116, .nMaskReg = 1023}, {.nOffsetReg = 118, .nMaskReg = 1023}, {.nOffsetReg = 120, .nMaskReg = 1023}, {.nOffsetReg = 122, .nMaskReg = 1023}, {.nOffsetReg = 124, .nMaskReg = 1023}, {.nOffsetReg = 126, .nMaskReg = 1023}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_pxl1_cfg,&pIspShd->isp_pxl1_cfg, stApplyYCCTRegTable,0x10);
    return 0;
}

int HalIspApplyROI(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    volatile iford_reg_isp_wdr0 *piVar1;
    volatile iford_reg_isp_mlnr1 *dest;
    volatile iford_reg_isp_mlnr0 *piVar2;
    volatile iford_reg_isp_yee11 *piVar3;
    volatile iford_reg_isp_yee1 *piVar4;
    IspHalHandle_t *hal = (void *)hnd;

    piVar1 = hal->isp_wdr0_cfg;
    piVar2 = hal->isp_mlnr0_cfg;
    dest = hal->isp_mlnr1_cfg;
    piVar4 = hal->isp_yee1_cfg;
    piVar3 = hal->isp_yee11_cfg;
    IspRegWM(hal,hal->isp_yee0_cfg,0,pIspShd->isp_yee00_cfg.reg_yee_roi_gbl_en,0x40);
    IspRegWM(hal,hal->isp_yee10_cfg,0,pIspShd->isp_yee10_cfg.reg_yee_roi_gbl_en,0x40);
    IspRegWM(hal,hal->isp_mlnr0_cfg,0,pIspShdPerFrame->isp_mlnr0_cfg.reg_mlnr_str_by_roi_en,0x40);
    IspRegWM(hal,hal->isp_yuv0_cfg,0x80,pIspShd->isp_yuv_cfg.reg_yuv_gamma_roi_en,0x80);
    IspRegWM(hal,hal->isp_wdr0_cfg,0xa0,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_roi_en,1);
    IspRegWM(hal,hal->isp_wdr0_cfg,0xa0,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_roi_str_first,0x10);
    IspRegWM(hal,hal->isp_wdr0_cfg,0xa0,pIspShdPerFrame->isp_wdr0_cfg.reg_wdr_roi_syn,0x700);
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar4 + 0xec), (u16 *)(u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xec), (u16 *)(u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xf8));
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar3 + 0xec), (u16 *)(u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xec), (u16 *)(u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xf8));
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar2 + 0x140), (u16 *)(u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x140), (u16 *)(u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x14c));
    _HalIspRegW(hal,(u16 *)dest,(u16 *)&pIspShd->isp_mlnr1_cfg, (u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0xf4));
    _HalIspRegW(hal,(u16 *)(u16 *)((volatile u8 *)piVar1 + 0x144), (u16 *)(u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0x144), (u16 *)(u16 *)((u8 *)&pIspShdPerFrame->isp_wdr0_cfg + 0x150));
    return 0;
}

int HalIspApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyR2YRegTable[21] = { {.nOffsetReg = 32, .nMaskReg = 1}, {.nOffsetReg = 34, .nMaskReg = 1}, {.nOffsetReg = 34, .nMaskReg = 16}, {.nOffsetReg = 34, .nMaskReg = 256}, {.nOffsetReg = 36, .nMaskReg = 1}, {.nOffsetReg = 36, .nMaskReg = 16}, {.nOffsetReg = 36, .nMaskReg = 256}, {.nOffsetReg = 38, .nMaskReg = 1}, {.nOffsetReg = 38, .nMaskReg = 16}, {.nOffsetReg = 40, .nMaskReg = 1}, {.nOffsetReg = 40, .nMaskReg = 16}, {.nOffsetReg = 40, .nMaskReg = 256}, {.nOffsetReg = 42, .nMaskReg = 0x1fff}, {.nOffsetReg = 44, .nMaskReg = 0x1fff}, {.nOffsetReg = 46, .nMaskReg = 0x1fff}, {.nOffsetReg = 48, .nMaskReg = 0x1fff}, {.nOffsetReg = 50, .nMaskReg = 0x1fff}, {.nOffsetReg = 52, .nMaskReg = 0x1fff}, {.nOffsetReg = 54, .nMaskReg = 0x1fff}, {.nOffsetReg = 56, .nMaskReg = 0x1fff}, {.nOffsetReg = 58, .nMaskReg = 0x1fff}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_pxl1_cfg,&pIspShd->isp_pxl1_cfg,stApplyR2YRegTable ,0x15);
    return 0;
}

int HalIspApplyXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyXNRRegTable[36] = { {.nMaskReg = 1}, {.nOffsetReg = 8, .nMaskReg = 1023}, {.nOffsetReg = 10, .nMaskReg = 1023}, {.nOffsetReg = 12, .nMaskReg = 1023}, {.nOffsetReg = 14, .nMaskReg = 1023}, {.nOffsetReg = 16, .nMaskReg = 1023}, {.nOffsetReg = 18, .nMaskReg = 1023}, {.nOffsetReg = 20, .nMaskReg = 1023}, {.nOffsetReg = 22, .nMaskReg = 1023}, {.nOffsetReg = 24, .nMaskReg = 1023}, {.nOffsetReg = 26, .nMaskReg = 1023}, {.nOffsetReg = 32, .nMaskReg = 3}, {.nOffsetReg = 36, .nMaskReg = 1023}, {.nOffsetReg = 38, .nMaskReg = 15}, {.nOffsetReg = 44, .nMaskReg = 127}, {.nOffsetReg = 46, .nMaskReg = 127}, {.nOffsetReg = 48, .nMaskReg = 127}, {.nOffsetReg = 56, .nMaskReg = 511}, {.nOffsetReg = 58, .nMaskReg = 1}, {.nOffsetReg = 64, .nMaskReg = 255}, {.nOffsetReg = 66, .nMaskReg = 255}, {.nOffsetReg = 68, .nMaskReg = 255}, {.nOffsetReg = 70, .nMaskReg = 255}, {.nOffsetReg = 72, .nMaskReg = 255}, {.nOffsetReg = 74, .nMaskReg = 255}, {.nOffsetReg = 76, .nMaskReg = 255}, {.nOffsetReg = 78, .nMaskReg = 255}, {.nOffsetReg = 80, .nMaskReg = 255}, {.nOffsetReg = 82, .nMaskReg = 255}, {.nOffsetReg = 84, .nMaskReg = 255}, {.nOffsetReg = 86, .nMaskReg = 255}, {.nOffsetReg = 88, .nMaskReg = 255}, {.nOffsetReg = 90, .nMaskReg = 255}, {.nOffsetReg = 92, .nMaskReg = 255}, {.nOffsetReg = 94, .nMaskReg = 255}, {.nOffsetReg = 54, .nMaskReg = 255}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_xnr_cfg,&pIspShd->isp_xnr_cfg,stApplyXNRRegTable, 0x24);
    return 0;
}

int HalIspApplyYEE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyYeeShpRegTable[36] = { {.nOffsetReg = 40, .nMaskReg = 15}, {.nOffsetReg = 42, .nMaskReg = 240}, {.nOffsetReg = 42, .nMaskReg = 3840}, {.nOffsetReg = 42, .nMaskReg = 0xf000}, {.nOffsetReg = 44, .nMaskReg = 15}, {.nOffsetReg = 44, .nMaskReg = 240}, {.nOffsetReg = 70, .nMaskReg = 127}, {.nOffsetReg = 70, .nMaskReg = 0x7f00}, {.nOffsetReg = 72, .nMaskReg = 0x1fff}, {.nOffsetReg = 74, .nMaskReg = 1023}, {.nOffsetReg = 76, .nMaskReg = 1023}, {.nOffsetReg = 78, .nMaskReg = 255}, {.nOffsetReg = 96, .nMaskReg = 4095}, {.nOffsetReg = 98, .nMaskReg = 4095}, {.nOffsetReg = 100, .nMaskReg = 4095}, {.nOffsetReg = 102, .nMaskReg = 4095}, {.nOffsetReg = 104, .nMaskReg = 4095}, {.nOffsetReg = 106, .nMaskReg = 4095}, {.nOffsetReg = 108, .nMaskReg = 4095}, {.nOffsetReg = 110, .nMaskReg = 4095}, {.nOffsetReg = 112, .nMaskReg = 4095}, {.nOffsetReg = 114, .nMaskReg = 4095}, {.nOffsetReg = 116, .nMaskReg = 4095}, {.nOffsetReg = 118, .nMaskReg = 4095}, {.nOffsetReg = 120, .nMaskReg = 4095}, {.nOffsetReg = 122, .nMaskReg = 4095}, {.nOffsetReg = 124, .nMaskReg = 4095}, {.nOffsetReg = 126, .nMaskReg = 4095}, {.nOffsetReg = 128, .nMaskReg = 4095}, {.nOffsetReg = 130, .nMaskReg = 4095}, {.nMaskReg = 2}, {.nMaskReg = 4}, {.nMaskReg = 8}, {.nMaskReg = 16}, {.nMaskReg = 32}, {.nMaskReg = 64}, };
    static IspRegIndexTableWM_t stApplyYee0RegTable[51] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 8}, {.nMaskReg = 4}, {.nMaskReg = 16}, {.nMaskReg = 32}, {.nMaskReg = 64}, {.nMaskReg = 128}, {.nMaskReg = 768}, {.nOffsetReg = 2, .nMaskReg = 63}, {.nOffsetReg = 2, .nMaskReg = 0x3f00}, {.nOffsetReg = 4, .nMaskReg = 63}, {.nOffsetReg = 4, .nMaskReg = 0x3f00}, {.nOffsetReg = 6, .nMaskReg = 63}, {.nOffsetReg = 6, .nMaskReg = 0x3f00}, {.nOffsetReg = 8, .nMaskReg = 63}, {.nOffsetReg = 8, .nMaskReg = 0x3f00}, {.nOffsetReg = 10, .nMaskReg = 63}, {.nOffsetReg = 10, .nMaskReg = 0x3f00}, {.nOffsetReg = 12, .nMaskReg = 63}, {.nOffsetReg = 12, .nMaskReg = 0x3f00}, {.nOffsetReg = 150, .nMaskReg = 7}, {.nOffsetReg = 150, .nMaskReg = 112}, {.nOffsetReg = 150, .nMaskReg = 1792}, {.nOffsetReg = 150, .nMaskReg = 0x7000}, {.nOffsetReg = 152, .nMaskReg = 7}, {.nOffsetReg = 152, .nMaskReg = 112}, {.nOffsetReg = 152, .nMaskReg = 1792}, {.nOffsetReg = 152, .nMaskReg = 0x7000}, {.nOffsetReg = 154, .nMaskReg = 7}, {.nOffsetReg = 154, .nMaskReg = 112}, {.nOffsetReg = 154, .nMaskReg = 1792}, {.nOffsetReg = 154, .nMaskReg = 0x7000}, {.nOffsetReg = 156, .nMaskReg = 127}, {.nOffsetReg = 158, .nMaskReg = 127}, {.nOffsetReg = 160, .nMaskReg = 127}, {.nOffsetReg = 162, .nMaskReg = 127}, {.nOffsetReg = 156, .nMaskReg = 0x7f00}, {.nOffsetReg = 158, .nMaskReg = 0x7f00}, {.nOffsetReg = 160, .nMaskReg = 0x7f00}, {.nOffsetReg = 162, .nMaskReg = 0x7f00}, {.nOffsetReg = 164, .nMaskReg = 127}, {.nOffsetReg = 164, .nMaskReg = 0x7f00}, {.nOffsetReg = 166, .nMaskReg = 127}, {.nOffsetReg = 166, .nMaskReg = 0x7f00}, {.nOffsetReg = 168, .nMaskReg = 127}, {.nOffsetReg = 168, .nMaskReg = 0x7f00}, {.nOffsetReg = 170, .nMaskReg = 127}, {.nOffsetReg = 170, .nMaskReg = 0x7f00}, {.nOffsetReg = 180, .nMaskReg = 127}, {.nOffsetReg = 180, .nMaskReg = 0x7f00}, };
    static IspRegIndexTableWM_t stApplyYee1RegTable[16] = { {.nMaskReg = 255}, {.nOffsetReg = 2, .nMaskReg = 0x1f00}, {.nOffsetReg = 4, .nMaskReg = 3}, {.nOffsetReg = 6, .nMaskReg = 255}, {.nOffsetReg = 8, .nMaskReg = 0x1f00}, {.nOffsetReg = 10, .nMaskReg = 3}, {.nOffsetReg = 12, .nMaskReg = 511}, {.nOffsetReg = 14, .nMaskReg = 511}, {.nOffsetReg = 16, .nMaskReg = 511}, {.nOffsetReg = 18, .nMaskReg = 511}, {.nOffsetReg = 20, .nMaskReg = 511}, {.nOffsetReg = 22, .nMaskReg = 511}, {.nOffsetReg = 24, .nMaskReg = 511}, {.nOffsetReg = 26, .nMaskReg = 511}, {.nOffsetReg = 28, .nMaskReg = 15}, {.nOffsetReg = 110, .nMaskReg = 0x1f00}, };
    static IspRegIndexTableWM_t stApplyYee2RegTable[7] = { {.nOffsetReg = 20, .nMaskReg = 1023}, {.nOffsetReg = 60, .nMaskReg = 0x1fff}, {.nOffsetReg = 62, .nMaskReg = 0x1fff}, {.nOffsetReg = 64, .nMaskReg = 2047}, {.nOffsetReg = 66, .nMaskReg = 2047}, {.nOffsetReg = 188, .nMaskReg = 15}, {.nOffsetReg = 188, .nMaskReg = 240}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_yee1 *piVar1;
    volatile iford_reg_isp_yee2 *dest;
    volatile iford_reg_isp_yee0 *piVar2;
    volatile iford_reg_isp_ee *pVirtBankBase;
    pVirtBankBase = hal->isp_ee_cfg;
    piVar2 = hal->isp_yee0_cfg;
    piVar1 = hal->isp_yee1_cfg;
    dest = hal->isp_yee2_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_ee_cfg, stApplyYeeShpRegTable,0x24);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x40), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x40), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x4c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x5c), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x5c), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x88));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xa0),(u16 *)((u8 *)&(pIspShd->isp_ee_cfg) + 0xa0), (u16 *)((u8 *)&(pIspShd->isp_ee_cfg) + 0xa4));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xa8), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0xa8), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0xb4));
    IspRegIndexTableWM(hal,hal->isp_yee0_cfg,&pIspShd->isp_yee00_cfg, stApplyYee0RegTable,0x33);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x40),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x40), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x4c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x50),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x50), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x5c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xa0),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xa0), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xb4));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x60),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x60), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x68));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x70),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x70), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x7c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x80),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x80), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x8c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xc0),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xd4));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x90),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x90), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x98));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xe0),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xe0), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xec));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xf0),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xf0), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0xfc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x100),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x100), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x114));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x120),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x120), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x128));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x180),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x180), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x1bc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x1c0),(u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x1c0), (u16 *)((u8 *)&(pIspShd->isp_yee00_cfg) + 0x1fc));
    IspRegIndexTableWM(hal,hal->isp_yee1_cfg,&pIspShd->isp_yee01_cfg, stApplyYee1RegTable,0x10);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x3c),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x3c), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x5c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x60),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x60), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x7c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0xc0), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xc0), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xd0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0xd8),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0xd8), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0xdc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0xe0), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xe0), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xe8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0xec), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xec), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0xf8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x100),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x100), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x104));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x108), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0x108), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0x114));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x118),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x118), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x11c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x120), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0x120), (u16 *)((u8 *)&pIspShd->isp_yee01_cfg + 0x12c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x180),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x180), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x184));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x188),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x188), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1a0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1a4),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1a4), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1bc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1c0),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1c0), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1c4));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1c8),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1c8), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1e0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1e4),(u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1e4), (u16 *)((u8 *)&(pIspShd->isp_yee01_cfg) + 0x1fc));
    IspRegIndexTableWM(hal,hal->isp_yee2_cfg,&pIspShdPerFrame->isp_yee02_cfg, stApplyYee2RegTable,7);
    _HalIspRegW(hal,(u16 *)dest,(u16 *)&pIspShdPerFrame->isp_yee02_cfg, (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x10));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x14), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x14), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x24));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x50));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x60), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x60), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x70));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x8c),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x8c) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x90));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x94), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x94), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x9c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xe0),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0xe0) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x100));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x124));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x128), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x128), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x12c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x130), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x130), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee02_cfg) + 0x134));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x138), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x138), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x144));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x148), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x148), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x154));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x158), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x158), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x174));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee02_cfg + 0x19c));
    return 0;
}

int HalIspApplyYEE1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyYeeShpRegTable[16] = { {.nOffsetReg = 168, .nMaskReg = 15}, {.nOffsetReg = 170, .nMaskReg = 240}, {.nOffsetReg = 170, .nMaskReg = 3840}, {.nOffsetReg = 170, .nMaskReg = 0xf000}, {.nOffsetReg = 172, .nMaskReg = 15}, {.nOffsetReg = 172, .nMaskReg = 240}, {.nOffsetReg = 198, .nMaskReg = 127}, {.nOffsetReg = 198, .nMaskReg = 0x7f00}, {.nOffsetReg = 200, .nMaskReg = 0x1fff}, {.nOffsetReg = 202, .nMaskReg = 1023}, {.nOffsetReg = 204, .nMaskReg = 1023}, {.nOffsetReg = 16, .nMaskReg = 2}, {.nOffsetReg = 16, .nMaskReg = 4}, {.nOffsetReg = 16, .nMaskReg = 8}, {.nOffsetReg = 16, .nMaskReg = 32}, {.nOffsetReg = 16, .nMaskReg = 64}, };
    static IspRegIndexTableWM_t stApplyYee0RegTable[16] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 8}, {.nMaskReg = 16}, {.nMaskReg = 32}, {.nMaskReg = 64}, {.nMaskReg = 128}, {.nMaskReg = 768}, {.nOffsetReg = 4, .nMaskReg = 0x3f00}, {.nOffsetReg = 8, .nMaskReg = 0x3f00}, {.nOffsetReg = 152, .nMaskReg = 1792}, {.nOffsetReg = 152, .nMaskReg = 0x7000}, {.nOffsetReg = 162, .nMaskReg = 127}, {.nOffsetReg = 162, .nMaskReg = 0x7f00}, {.nOffsetReg = 168, .nMaskReg = 0x7f00}, {.nOffsetReg = 170, .nMaskReg = 0x7f00}, };
    static IspRegIndexTableWM_t stApplyYee1RegTable[8] = { {.nMaskReg = 255}, {.nOffsetReg = 2, .nMaskReg = 0x1f00}, {.nOffsetReg = 4, .nMaskReg = 3}, {.nOffsetReg = 20, .nMaskReg = 511}, {.nOffsetReg = 22, .nMaskReg = 511}, {.nOffsetReg = 24, .nMaskReg = 511}, {.nOffsetReg = 26, .nMaskReg = 511}, {.nOffsetReg = 110, .nMaskReg = 0x1f00}, };
    static IspRegIndexTableWM_t stApplyYee2RegTable[5] = { {.nOffsetReg = 20, .nMaskReg = 1023}, {.nOffsetReg = 60, .nMaskReg = 0x1fff}, {.nOffsetReg = 62, .nMaskReg = 0x1fff}, {.nOffsetReg = 64, .nMaskReg = 2047}, {.nOffsetReg = 66, .nMaskReg = 2047}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_yee10 *piVar1;
    volatile iford_reg_isp_yee12 *dest;
    volatile iford_reg_isp_yee11 *piVar2;
    volatile iford_reg_isp_ee *pVirtBankBase;
    pVirtBankBase = hal->isp_ee_cfg;
    piVar1 = hal->isp_yee10_cfg;
    piVar2 = hal->isp_yee11_cfg;
    dest = hal->isp_yee12_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_ee_cfg, stApplyYeeShpRegTable,0x10);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x140), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x140), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x14c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x15c), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x15c), (u16 *)((u8 *)&pIspShd->isp_ee_cfg + 0x188));
    IspRegIndexTableWM(hal,hal->isp_yee10_cfg,&pIspShd->isp_yee10_cfg, stApplyYee0RegTable,0x10);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x60),(u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x60), (u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x68));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x90),(u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x90), (u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x98));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar1 + 0x1c0),(u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x1c0), (u16 *)((u8 *)&(pIspShd->isp_yee10_cfg) + 0x1fc));
    IspRegIndexTableWM(hal,hal->isp_yee11_cfg,&pIspShd->isp_yee11_cfg, stApplyYee1RegTable,8);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0x60),(u16 *)((u8 *)&(pIspShd->isp_yee11_cfg) + 0x60), (u16 *)((u8 *)&(pIspShd->isp_yee11_cfg) + 0x7c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xc0), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xc0), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xd0));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xd8),(u16 *)((u8 *)&(pIspShd->isp_yee11_cfg) + 0xd8), (u16 *)((u8 *)&(pIspShd->isp_yee11_cfg) + 0xdc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xe0), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xe0), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xe8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)piVar2 + 0xec), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xec), (u16 *)((u8 *)&pIspShd->isp_yee11_cfg + 0xf8));
    IspRegIndexTableWM(hal,hal->isp_yee12_cfg,&pIspShdPerFrame->isp_yee12_cfg, stApplyYee2RegTable,5);
    _HalIspRegW(hal,(u16 *)dest,(u16 *)&pIspShdPerFrame->isp_yee12_cfg, (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x10));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x14), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x14), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x24));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x40), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x50));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x60), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x60), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x70));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x8c),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x8c) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x90));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x94), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x94), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x9c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xa0),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xa0) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xa4));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xa8),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xa8) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xc0));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xc4),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xc4) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xdc));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0xe0),(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0xe0) ,(u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x100));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x104), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x124));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x128), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x128), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x12c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x130), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x130), (u16 *)((u8 *)&(pIspShdPerFrame->isp_yee12_cfg) + 0x134));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x138), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x138), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x144));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x148), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x148), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x154));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x158), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x158), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x174));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_yee12_cfg + 0x19c));
    return 0;
}

int HalIspApplySIIR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplySiirRegTable[51] = { {.nMaskReg = 1}, {.nOffsetReg = 2, .nMaskReg = 1}, {.nOffsetReg = 2, .nMaskReg = 48}, {.nOffsetReg = 4, .nMaskReg = 255}, {.nOffsetReg = 6, .nMaskReg = 255}, {.nOffsetReg = 6, .nMaskReg = 0x3f00}, {.nOffsetReg = 8, .nMaskReg = 255}, {.nOffsetReg = 10, .nMaskReg = 255}, {.nOffsetReg = 10, .nMaskReg = 0x3f00}, {.nOffsetReg = 12, .nMaskReg = 2047}, {.nOffsetReg = 14, .nMaskReg = 255}, {.nOffsetReg = 16, .nMaskReg = 63}, {.nOffsetReg = 18, .nMaskReg = 63}, {.nOffsetReg = 20, .nMaskReg = 63}, {.nOffsetReg = 22, .nMaskReg = 63}, {.nOffsetReg = 24, .nMaskReg = 63}, {.nOffsetReg = 26, .nMaskReg = 63}, {.nOffsetReg = 28, .nMaskReg = 63}, {.nOffsetReg = 30, .nMaskReg = 63}, {.nOffsetReg = 32, .nMaskReg = 255}, {.nOffsetReg = 34, .nMaskReg = 255}, {.nOffsetReg = 36, .nMaskReg = 255}, {.nOffsetReg = 38, .nMaskReg = 255}, {.nOffsetReg = 40, .nMaskReg = 255}, {.nOffsetReg = 42, .nMaskReg = 255}, {.nOffsetReg = 44, .nMaskReg = 255}, {.nOffsetReg = 46, .nMaskReg = 255}, {.nOffsetReg = 48, .nMaskReg = 255}, {.nOffsetReg = 50, .nMaskReg = 255}, {.nOffsetReg = 52, .nMaskReg = 255}, {.nOffsetReg = 54, .nMaskReg = 255}, {.nOffsetReg = 56, .nMaskReg = 255}, {.nOffsetReg = 58, .nMaskReg = 255}, {.nOffsetReg = 60, .nMaskReg = 255}, {.nOffsetReg = 62, .nMaskReg = 255}, {.nOffsetReg = 64, .nMaskReg = 255}, {.nOffsetReg = 66, .nMaskReg = 255}, {.nOffsetReg = 68, .nMaskReg = 255}, {.nOffsetReg = 70, .nMaskReg = 255}, {.nOffsetReg = 72, .nMaskReg = 255}, {.nOffsetReg = 74, .nMaskReg = 255}, {.nOffsetReg = 76, .nMaskReg = 255}, {.nOffsetReg = 78, .nMaskReg = 255}, {.nOffsetReg = 80, .nMaskReg = 255}, {.nOffsetReg = 82, .nMaskReg = 255}, {.nOffsetReg = 84, .nMaskReg = 255}, {.nOffsetReg = 86, .nMaskReg = 255}, {.nOffsetReg = 88, .nMaskReg = 255}, {.nOffsetReg = 90, .nMaskReg = 255}, {.nOffsetReg = 92, .nMaskReg = 255}, {.nOffsetReg = 94, .nMaskReg = 255}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_shp0 *pVirtBankBase;
    pVirtBankBase = hal->isp_shp0_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShd->isp_shp_cfg,stApplySiirRegTable, 0x33);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xc0), (u16 *)((u8 *)&pIspShd->isp_shp_cfg + 0xc0), (u16 *)((u8 *)&pIspShd->isp_shp_cfg + 0xdc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xe0),(u16 *)((u8 *)&(pIspShd->isp_shp_cfg) + 0xe0), (u16 *)((u8 *)&(pIspShd->isp_shp_cfg) + 0xfc));
    return 0;
}

int HalIspApplyPFC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t tApplyPFC_RegTable[19] = { {.nMaskReg = 256}, {.nOffsetReg = 10, .nMaskReg = 1}, {.nOffsetReg = 10, .nMaskReg = 2}, {.nOffsetReg = 10, .nMaskReg = 4}, {.nOffsetReg = 10, .nMaskReg = 0x1f00}, {.nOffsetReg = 128, .nMaskReg = 1}, {.nOffsetReg = 128, .nMaskReg = 2}, {.nOffsetReg = 128, .nMaskReg = 48}, {.nOffsetReg = 128, .nMaskReg = 768}, {.nOffsetReg = 130, .nMaskReg = 3}, {.nOffsetReg = 132, .nMaskReg = 255}, {.nOffsetReg = 134, .nMaskReg = 63}, {.nOffsetReg = 136, .nMaskReg = 255}, {.nOffsetReg = 138, .nMaskReg = 63}, {.nOffsetReg = 140, .nMaskReg = 1}, {.nOffsetReg = 142, .nMaskReg = 15}, {.nOffsetReg = 144, .nMaskReg = 15}, {.nOffsetReg = 146, .nMaskReg = 15}, {.nOffsetReg = 232, .nMaskReg = 7}, };
    IspRegIndexTableWM(hnd,handle->isp_wdr0_cfg,&pIspShdPerFrame->isp_wdr0_cfg, tApplyPFC_RegTable,0x13);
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
    static IspRegIndexTableWM_t stApplyADJUVRegTable[43] = { {.nOffsetReg = 64, .nMaskReg = 1}, {.nOffsetReg = 64, .nMaskReg = 12}, {.nOffsetReg = 64, .nMaskReg = 16}, {.nOffsetReg = 66, .nMaskReg = 15}, {.nOffsetReg = 66, .nMaskReg = 240}, {.nOffsetReg = 66, .nMaskReg = 3840}, {.nOffsetReg = 66, .nMaskReg = 0xf000}, {.nOffsetReg = 68, .nMaskReg = 15}, {.nOffsetReg = 68, .nMaskReg = 240}, {.nOffsetReg = 68, .nMaskReg = 3840}, {.nOffsetReg = 68, .nMaskReg = 0xf000}, {.nOffsetReg = 70, .nMaskReg = 15}, {.nOffsetReg = 70, .nMaskReg = 240}, {.nOffsetReg = 76, .nMaskReg = 255}, {.nOffsetReg = 76, .nMaskReg = 0xff00}, {.nOffsetReg = 78, .nMaskReg = 255}, {.nOffsetReg = 78, .nMaskReg = 0xff00}, {.nOffsetReg = 80, .nMaskReg = 255}, {.nOffsetReg = 80, .nMaskReg = 0xff00}, {.nOffsetReg = 82, .nMaskReg = 255}, {.nOffsetReg = 82, .nMaskReg = 0xff00}, {.nOffsetReg = 84, .nMaskReg = 255}, {.nOffsetReg = 84, .nMaskReg = 0xff00}, {.nOffsetReg = 86, .nMaskReg = 255}, {.nOffsetReg = 86, .nMaskReg = 0xff00}, {.nOffsetReg = 88, .nMaskReg = 255}, {.nOffsetReg = 88, .nMaskReg = 0xff00}, {.nOffsetReg = 90, .nMaskReg = 255}, {.nOffsetReg = 90, .nMaskReg = 0xff00}, {.nOffsetReg = 92, .nMaskReg = 255}, {.nOffsetReg = 92, .nMaskReg = 0xff00}, {.nOffsetReg = 94, .nMaskReg = 255}, {.nOffsetReg = 94, .nMaskReg = 0xff00}, {.nOffsetReg = 96, .nMaskReg = 255}, {.nOffsetReg = 96, .nMaskReg = 0xff00}, {.nOffsetReg = 98, .nMaskReg = 255}, {.nOffsetReg = 98, .nMaskReg = 0xff00}, {.nOffsetReg = 112, .nMaskReg = 255}, {.nOffsetReg = 112, .nMaskReg = 0xff00}, {.nOffsetReg = 114, .nMaskReg = 255}, {.nOffsetReg = 114, .nMaskReg = 0xff00}, {.nOffsetReg = 116, .nMaskReg = 255}, {.nOffsetReg = 116, .nMaskReg = 0xff00}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_yuv0_cfg,&pIspShd->isp_yuv_cfg, stApplyADJUVRegTable,0x2b);
    return 0;
}

int HalIspApplyMXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyYuvGama(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyYUVGamaRegTable[7] = { {.nOffsetReg = 128, .nMaskReg = 1}, {.nOffsetReg = 130, .nMaskReg = 64}, {.nOffsetReg = 130, .nMaskReg = 128}, {.nOffsetReg = 150, .nMaskReg = 1}, {.nOffsetReg = 152, .nMaskReg = 1023}, {.nOffsetReg = 154, .nMaskReg = 1023}, {.nOffsetReg = 156, .nMaskReg = 1023}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_yuv0_cfg,&pIspShd->isp_yuv_cfg, stApplyYUVGamaRegTable,7);
    return 0;
}

int HalIspApplyYCUVM10(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyYCUVM10RegTable[8] = { {.nOffsetReg = 192, .nMaskReg = 1}, {.nOffsetReg = 192, .nMaskReg = 2}, {.nOffsetReg = 194, .nMaskReg = 255}, {.nOffsetReg = 196, .nMaskReg = 127}, {.nOffsetReg = 198, .nMaskReg = 255}, {.nOffsetReg = 200, .nMaskReg = 255}, {.nOffsetReg = 202, .nMaskReg = 255}, {.nOffsetReg = 204, .nMaskReg = 255}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_yuv0_cfg,&pIspShd->isp_yuv_cfg, stApplyYCUVM10RegTable,8);
    return 0;
}

int HalIspApplyColorTrans(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyColorTransRegTable[19] = { {.nOffsetReg = 208, .nMaskReg = 1}, {.nOffsetReg = 208, .nMaskReg = 2}, {.nOffsetReg = 208, .nMaskReg = 12}, {.nOffsetReg = 210, .nMaskReg = 1023}, {.nOffsetReg = 212, .nMaskReg = 1023}, {.nOffsetReg = 214, .nMaskReg = 1023}, {.nOffsetReg = 216, .nMaskReg = 1023}, {.nOffsetReg = 218, .nMaskReg = 1023}, {.nOffsetReg = 220, .nMaskReg = 1023}, {.nOffsetReg = 222, .nMaskReg = 1023}, {.nOffsetReg = 224, .nMaskReg = 1023}, {.nOffsetReg = 226, .nMaskReg = 1023}, {.nOffsetReg = 228, .nMaskReg = 2047}, {.nOffsetReg = 230, .nMaskReg = 2047}, {.nOffsetReg = 232, .nMaskReg = 2047}, {.nOffsetReg = 236, .nMaskReg = 1023}, {.nOffsetReg = 238, .nMaskReg = 1023}, {.nOffsetReg = 240, .nMaskReg = 1023}, {.nOffsetReg = 242, .nMaskReg = 1023}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_yuv0_cfg,&pIspShd->isp_yuv_cfg, stApplyColorTransRegTable,0x13);
    return 0;
}

int HalIspApplyLOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyGama16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyGama16to12RegTable[1] = {{.nMaskReg = 1}};
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_log *pVirtBankBase;

    pVirtBankBase = hal->isp_log_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_log_cfg, stApplyGama16to12RegTable,1);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x4), (u16 *)((u8 *)&pIspShdPerFrame->isp_log_cfg + 0x4), (u16 *)((u8 *)&pIspShdPerFrame->isp_log_cfg + 0x3c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_log_cfg) + 0x40), (u16 *)((u8 *)&(pIspShdPerFrame->isp_log_cfg) + 0x78));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x80), (u16 *)((u8 *)&(pIspShdPerFrame->isp_log_cfg) + 0x80), (u16 *)((u8 *)&(pIspShdPerFrame->isp_log_cfg) + 0xbc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xc0), (u16 *)((u8 *)&pIspShdPerFrame->isp_log_cfg + 0xc0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_log_cfg) + 0x13c));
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
    static IspRegIndexTableWM_t stApplyMLNR0RegTable[45] = { {.nMaskReg = 1}, {.nMaskReg = 2}, {.nMaskReg = 4}, {.nMaskReg = 8}, {.nMaskReg = 48}, {.nMaskReg = 64}, {.nMaskReg = 128}, {.nMaskReg = 256}, {.nMaskReg = 512}, {.nMaskReg = 1024}, {.nMaskReg = 2048}, {.nMaskReg = 0x1000}, {.nMaskReg = 0x2000}, {.nMaskReg = 0x4000}, {.nOffsetReg = 2, .nMaskReg = 15}, {.nOffsetReg = 2, .nMaskReg = 240}, {.nOffsetReg = 36, .nMaskReg = 511}, {.nOffsetReg = 38, .nMaskReg = 511}, {.nOffsetReg = 40, .nMaskReg = 15}, {.nOffsetReg = 28, .nMaskReg = 2047}, {.nOffsetReg = 30, .nMaskReg = 2047}, {.nOffsetReg = 32, .nMaskReg = 0x1fff}, {.nOffsetReg = 34, .nMaskReg = 0x1fff}, {.nOffsetReg = 96, .nMaskReg = 255}, {.nOffsetReg = 96, .nMaskReg = 0xff00}, {.nOffsetReg = 98, .nMaskReg = 255}, {.nOffsetReg = 98, .nMaskReg = 0xff00}, {.nOffsetReg = 100, .nMaskReg = 255}, {.nOffsetReg = 100, .nMaskReg = 0xff00}, {.nOffsetReg = 102, .nMaskReg = 255}, {.nOffsetReg = 102, .nMaskReg = 0xff00}, {.nOffsetReg = 152, .nMaskReg = 127}, {.nOffsetReg = 152, .nMaskReg = 0x7f00}, {.nOffsetReg = 154, .nMaskReg = 0x1fff}, {.nOffsetReg = 156, .nMaskReg = 1023}, {.nOffsetReg = 158, .nMaskReg = 1023}, {.nOffsetReg = 168, .nMaskReg = 15}, {.nOffsetReg = 168, .nMaskReg = 240}, {.nOffsetReg = 170, .nMaskReg = 31}, {.nOffsetReg = 208, .nMaskReg = 255}, {.nOffsetReg = 208, .nMaskReg = 0xff00}, {.nOffsetReg = 210, .nMaskReg = 15}, {.nMaskReg = 0x8000}, {.nOffsetReg = 222, .nMaskReg = 1}, {.nOffsetReg = 40, .nMaskReg = 0xff00}, };
    static IspRegIndexTableWM_t stApplyMLNR1RegTable[3] = { {.nOffsetReg = 136, .nMaskReg = 1}, {.nOffsetReg = 140, .nMaskReg = 4095}, {.nOffsetReg = 142, .nMaskReg = 4095}, };
    IspHalHandle_t *hal = (void *)hnd;
    volatile iford_reg_isp_mlnr0 *pVirtBankBase;
    volatile iford_reg_isp_mlnr1 *dest;
    pVirtBankBase = hal->isp_mlnr0_cfg;
    dest = hal->isp_mlnr1_cfg;
    IspRegIndexTableWM(hal,pVirtBankBase,&pIspShdPerFrame->isp_mlnr0_cfg, stApplyMLNR0RegTable,0x2d);
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x8), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x8), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x24));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x28), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x28), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x34));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x60), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x60), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x7c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x80), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x80), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x9c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xa0), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0xa0), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0xbc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0xe0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0xe0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0xfc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x100), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x100), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x12c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x140), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x140), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x14c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x158), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x158), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x15c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x160), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x160), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x17c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x180), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x19c));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1b0), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x1b0), (u16 *)((u8 *)&pIspShdPerFrame->isp_mlnr0_cfg + 0x1b8));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1c0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x1c0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x1dc));
    _HalIspRegW(hal,(u16 *)((volatile u8 *)pVirtBankBase + 0x1e0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x1e0), (u16 *)((u8 *)&(pIspShdPerFrame->isp_mlnr0_cfg) + 0x1e4));
    IspRegIndexTableWM(hal,hal->isp_mlnr1_cfg,&pIspShd->isp_mlnr1_cfg, stApplyMLNR1RegTable,3);
    _HalIspRegW(hal,(u16 *)dest,(u16 *)&pIspShd->isp_mlnr1_cfg, (u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0xf4));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x100),(u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0x100), (u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0x10c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x130),(u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0x130), (u16 *)((u8 *)&(pIspShd->isp_mlnr1_cfg) + 0x134));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x120), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x120), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x12c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x140), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x140), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x14c));
    _HalIspRegW(hal,(u16 *)((u8 *)dest + 0x160), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x160), (u16 *)((u8 *)&pIspShd->isp_mlnr1_cfg + 0x17c));
    return 0;
}

int HalIspApplyUVM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDS(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static IspRegIndexTableWM_t stApplyDSRegTable[10] = { {.nOffsetReg = 16, .nMaskReg = 16}, {.nOffsetReg = 206, .nMaskReg = 0x1fff}, {.nOffsetReg = 208, .nMaskReg = 0x1fff}, {.nOffsetReg = 210, .nMaskReg = 2047}, {.nOffsetReg = 212, .nMaskReg = 2047}, {.nOffsetReg = 214, .nMaskReg = 0xffff}, {.nOffsetReg = 216, .nMaskReg = 1023}, {.nOffsetReg = 218, .nMaskReg = 1023}, {.nOffsetReg = 220, .nMaskReg = 1023}, {.nOffsetReg = 222, .nMaskReg = 31}, };
    IspHalHandle_t *hal = (void *)hnd;
    IspRegIndexTableWM(hal,hal->isp_ee_cfg,&pIspShd->isp_ee_cfg,stApplyDSRegTable,10);
    return 0;
}

int HalIspApplyDEFOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegIndexTableWM_t stApplyDEFOGRegTable[5] = { {.nOffsetReg = 176, .nMaskReg = 1}, {.nOffsetReg = 178, .nMaskReg = 4095}, {.nOffsetReg = 180, .nMaskReg = 4095}, {.nOffsetReg = 182, .nMaskReg = 4095}, {.nOffsetReg = 184, .nMaskReg = 0xffff}, };
    IspRegIndexTableWM(hnd,handle->isp_wdr0_cfg,&pIspShdPerFrame->isp_wdr0_cfg, stApplyDEFOGRegTable,5);
    return 0;
}

int HalIspApplyYCLPF(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspIqInitCfg(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;
    static IspRegValueTableWM_t stIqInitCfgIsp8RegTable[24] = { {.nOffsetReg = 32, .nMaskReg = 1, .nValue = 1}, {.nOffsetReg = 34, .nMaskReg = 1}, {.nOffsetReg = 34, .nMaskReg = 16}, {.nOffsetReg = 34, .nMaskReg = 256}, {.nOffsetReg = 36, .nMaskReg = 1}, {.nOffsetReg = 36, .nMaskReg = 16}, {.nOffsetReg = 36, .nMaskReg = 256}, {.nOffsetReg = 38, .nMaskReg = 1, .nValue = 1}, {.nOffsetReg = 38, .nMaskReg = 16, .nValue = 1}, {.nOffsetReg = 40, .nMaskReg = 1}, {.nOffsetReg = 40, .nMaskReg = 16}, {.nOffsetReg = 40, .nMaskReg = 256}, {.nOffsetReg = 42, .nMaskReg = 0x1fff, .nValue = 512}, {.nOffsetReg = 44, .nMaskReg = 0x1fff, .nValue = 0x1e53}, {.nOffsetReg = 46, .nMaskReg = 0x1fff, .nValue = 0x1fad}, {.nOffsetReg = 48, .nMaskReg = 0x1fff, .nValue = 306}, {.nOffsetReg = 50, .nMaskReg = 0x1fff, .nValue = 601}, {.nOffsetReg = 52, .nMaskReg = 0x1fff, .nValue = 117}, {.nOffsetReg = 54, .nMaskReg = 0x1fff, .nValue = 0x1f53}, {.nOffsetReg = 56, .nMaskReg = 0x1fff, .nValue = 0x1ead}, {.nOffsetReg = 58, .nMaskReg = 0x1fff, .nValue = 512}, {.nOffsetReg = 64, .nMaskReg = 7, .nValue = 1}, {.nOffsetReg = 66, .nMaskReg = 1, .nValue = 1}, {.nOffsetReg = 68, .nMaskReg = 1, .nValue = 1}, };
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x6a,200,0xfff);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x66,2000,0xfff);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,100,2000,0xfff);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x68,1,0xff);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x62,0,0x60);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x62,0,0x80);
    IspRegWM(hnd,handle->isp_3dnr3_cfg,0x62,1,8);
    IspRegValueTableWM(hnd,handle->isp_pxl1_cfg, stIqInitCfgIsp8RegTable,0x18);
    IspRegWM(hnd,handle->isp_ee_cfg,0x8a,1,1);
    *(volatile u8 *)handle->isp_ci_cfg = *(volatile u8 *)handle->isp_ci_cfg | 1;
    *(volatile u8 *)((volatile u8 *)handle->isp_yuv0_cfg + 0x1a0) = *(volatile u8 *)((volatile u8 *)handle->isp_yuv0_cfg + 0x1a0) | 2;
    *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x60) = *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x60) & 0xfe;
    return 0;
}

int HalIspApplyIspBypassMode(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_wdr0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_wdr0_cfg,4,0x400,0xfff);
    IspRegWM(hnd,handle->isp_wdr0_cfg,4,0,0xc000);
    IspRegWM(hnd,handle->isp_wdr0_cfg,6,0x400,0xfff);
    IspRegWM(hnd,handle->isp_wdr0_cfg,6,0,0xc000);
    HalIspWdrSetWdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_BIG,0);
    HalIspWdrSetRdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_BIG,0);
    HalIspWdrSetWdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_LY2,0);
    HalIspWdrSetRdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_LY2,0);
    HalIspWdrSetWdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_LY3,0);
    HalIspWdrSetRdmaConfig(hnd,0,0,E_ISP_WDR_PIPE_LY3,0);
    IspRegWM(hnd,handle->isp_dobc0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_dobc1_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_gain1_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_lsc_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_alsc_cfg,0x80,0,1);
    IspRegWM(hnd,handle->isp_dpc_cfg,0,0,0x20);
    IspRegWM(hnd,handle->isp_dpc_cfg,0,0,0x40);
    IspRegWM(hnd,handle->isp_ct_spk_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_log_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_ct_spk_cfg,0x40,0,1);
    IspRegWM(hnd,handle->isp_dpc_cfg,0xd4,0,1);
    IspRegWM(hnd,handle->isp_decomp_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_tnr_cfg,2,0,0x7f00);
    IspRegWM(hnd,handle->isp_tnr_cfg,2,0,0x7f);
    IspRegWM(hnd,handle->isp_ci_cfg,0,0,0x10);
    IspRegWM(hnd,handle->isp_pxl0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_pxl0_cfg,0x40,0,1);
    IspRegWM(hnd,handle->isp_pxl0_cfg,0x40,0,2);
    IspRegWM(hnd,handle->isp_pxl0_cfg,0x40,0,4);
    IspRegWM(hnd,handle->isp_pxl0_cfg,0x40,0,8);
    IspRegWM(hnd,handle->isp_pxl1_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_pxl1_cfg,0x60,0,1);
    IspRegWM(hnd,handle->isp_xnr_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_xnr_cfg,0x80,0,1);
    IspRegWM(hnd,handle->isp_shp0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_mlnr0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_yuv0_cfg,0x40,0,1);
    IspRegWM(hnd,handle->isp_yuv0_cfg,0x40,0,0xc);
    IspRegWM(hnd,handle->isp_yuv0_cfg,0x80,0,1);
    IspRegWM(hnd,handle->isp_yuv0_cfg,0xc0,0,1);
    IspRegWM(hnd,handle->isp_yuv0_cfg,0xd0,0,1);
    IspRegWM(hnd,handle->isp_yee0_cfg,0,0,1);
    IspRegWM(hnd,handle->isp_yee10_cfg,0,0,1);
    return 0;
}

int HalIspDisableIqMotionMode(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_shp0_cfg,2,0,1);
    IspRegWM(hnd,handle->isp_xnr_cfg,0x3a,0,1);
    return 0;
}

int HalIspIqWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_gain0_cfg,0x60,(u16)wbg->before_denoise,1);
    IspRegWM(hnd,handle->isp_gain0_cfg,0x80,(u16)(wbg->before_denoise == 0),1);
    _HalIspIqWbPrePostGainCfg(hnd,wbg,(u8)wbg->before_denoise,wbg->bWbgIsHdrMode);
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

