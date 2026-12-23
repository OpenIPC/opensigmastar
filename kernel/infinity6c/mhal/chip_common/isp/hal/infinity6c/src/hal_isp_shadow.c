#include "../pub/Infinity6c_reg_dsc_dec0.h"
#include "../pub/Infinity6c_reg_dsc_dec1.h"
#include "../pub/Infinity6c_reg_dsc_enc0.h"
#include "../pub/Infinity6c_reg_dsc_enc1.h"
#include "../pub/Infinity6c_reg_isp_3dnr00.h"
#include "../pub/Infinity6c_reg_isp_3dnr01.h"
#include "../pub/Infinity6c_reg_isp_3dnr02.h"
#include "../pub/Infinity6c_reg_isp_3dnr03.h"
#include "../pub/Infinity6c_reg_isp_af.h"
#include "../pub/Infinity6c_reg_isp_af1.h"
#include "../pub/Infinity6c_reg_isp_alsc.h"
#include "../pub/Infinity6c_reg_isp_ci.h"
#include "../pub/Infinity6c_reg_isp_ct_spk.h"
#include "../pub/Infinity6c_reg_isp_decomp.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbc.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbd.h"
#include "../pub/Infinity6c_reg_isp_dmagr.h"
#include "../pub/Infinity6c_reg_isp_dmagw.h"
#include "../pub/Infinity6c_reg_isp_dpc.h"
#include "../pub/Infinity6c_reg_isp_ee.h"
#include "../pub/Infinity6c_reg_isp_fbcd.h"
#include "../pub/Infinity6c_reg_isp_fpn.h"
#include "../pub/Infinity6c_reg_isp_gain0.h"
#include "../pub/Infinity6c_reg_isp_gain1.h"
#include "../pub/Infinity6c_reg_isp_hdr.h"
#include "../pub/Infinity6c_reg_isp_hdr1.h"
#include "../pub/Infinity6c_reg_isp_ldc.h"
#include "../pub/Infinity6c_reg_isp_log.h"
#include "../pub/Infinity6c_reg_isp_lsc.h"
#include "../pub/Infinity6c_reg_isp_mlnr0.h"
#include "../pub/Infinity6c_reg_isp_mlnr1.h"
#include "../pub/Infinity6c_reg_isp_mload.h"
#include "../pub/Infinity6c_reg_isp_patgen.h"
#include "../pub/Infinity6c_reg_isp_pxl0.h"
#include "../pub/Infinity6c_reg_isp_pxl1.h"
#include "../pub/Infinity6c_reg_isp_rgbir.h"
#include "../pub/Infinity6c_reg_isp_rot.h"
#include "../pub/Infinity6c_reg_isp_shp.h"
#include "../pub/Infinity6c_reg_isp_sta.h"
#include "../pub/Infinity6c_reg_isp_tnr.h"
#include "../pub/Infinity6c_reg_isp_vif.h"
#include "../pub/Infinity6c_reg_isp_wdr0.h"
#include "../pub/Infinity6c_reg_isp_wdr1.h"
#include "../pub/Infinity6c_reg_isp_wdr2.h"
#include "../pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../pub/Infinity6c_reg_isp_xvr.h"
#include "../pub/Infinity6c_reg_isp_yee00.h"
#include "../pub/Infinity6c_reg_isp_yee01.h"
#include "../pub/Infinity6c_reg_isp_yee02.h"
#include "../pub/Infinity6c_reg_isp_yee10.h"
#include "../pub/Infinity6c_reg_isp_yee11.h"
#include "../pub/Infinity6c_reg_isp_yee12.h"
#include "../pub/Infinity6c_reg_isp_yuv.h"
#include "../pub/Infinity6c_reg_isp0.h"
#include "../pub/Infinity6c_reg_isp1.h"
#include "../pub/Infinity6c_reg_isp2.h"
#include "../pub/Infinity6c_reg_sc_linux.h"
#include "../pub/Infinity6c_reg_sgdma_grpr.h"
#include "../pub/Infinity6c_reg_sgdma_grpw.h"
#include "../pub/Infinity6c_reg_sgdmar.h"
#include "../pub/Infinity6c_reg_sgdmaw.h"
#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../pub/hal_isp_shadow.h"
#include "../inc/hal_reg_rw.h"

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
#define DPC_REG_DEFPIXEL_STILL_EN 0xD4, 0x0001
#define DPC_REG_DPC_DARK_EN 0x00, 0x0040
#define DPC_REG_DPC_LIGHT_EN 0x00, 0x0020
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
#define SHP_REG_SIIR_EN 0x00, 0x0001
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
#define XNR_PFC_REG_PFC_EN 0x80, 0x0001
#define XNR_PFC_REG_XNR_EN 0x00, 0x0001
#define YEE00_REG_YEE_EN 0x00, 0x0001
#define YEE00_REG_YEE_ROI_EN 0x00, 0x0020
#define YEE10_REG_YEE_EN 0x00, 0x0001
#define YEE10_REG_YEE_ROI_EN 0x00, 0x0020
#define YUV_REG_ADJ_UV_BY_S_OPT 0x40, 0x000C
#define YUV_REG_ADJ_UV_BY_Y_EN 0x40, 0x0001
#define YUV_REG_MIX_EN 0xD0, 0x0001
#define YUV_REG_YC10UVM10_EN 0xC0, 0x0001
#define YUV_REG_YUV_GAMMA_EN 0x80, 0x0001
#define YUV_REG_YUV_GAMMA_ROI_EN 0x80, 0x0080

static int _HalIspRegW(ISP_HAL_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end);
int HalIspApplyOBCb(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIspApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyRgbir(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama16to16Isp(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGamaC2CP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyWdrLoc(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIspSetWdrTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
inline int HalIspGetWdrTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIspApplyWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspReadWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage);
int HalIspApply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIspApply3dnrNe(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIspApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyHSV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCCT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyROI(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyR2Y(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYEE1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplySIIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyPFC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyLCE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDLC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyUVC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyIXC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyFCC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyACK(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyAdjUv(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyMXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYuvGama(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCUVM10(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyColorTrans(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGama12to16(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyBnr(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyGnr(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyUVM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyDS(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspApplyYCLPF(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIspIqInitCfg(ISP_HAL_HANDLE hnd);
int HalIspApplyIspBypassMode(ISP_HAL_HANDLE hnd);
int HalIspDisableIqMotionMode(ISP_HAL_HANDLE hnd);
static inline void _HalIspIqWbPrePostGainCfg(ISP_HAL_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost, u8 nIsHdr);
int HalIspIqWbgCfg(ISP_HAL_HANDLE hnd, IqWbgCfg_t *wbg);
int HalIspIqWbgLscAlscSrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource);
int HalIspIqInitCfgCameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

static int _HalIspRegW(ISP_HAL_HANDLE hnd, unsigned short *dest, unsigned short *src_start, unsigned short *src_end)
{
    int n;
    int nRegs = ((u32)src_end - (u32)src_start) >> 2;

    for (n = 0; n <= nRegs; n++)
        IspRegW(hnd, dest + n * 2, 0, src_start[n * 2]);

    return 0;
}

int HalIspApplyOBCb(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
    static IspRegIndexTableWM_t stApplyOBCbRegTable[10] = {{0xA0, 1}, {0xA0, 2}, {0xA2, 0xFFFF}, {0xA4, 0xFFFF}, {0xA6, 0xFFFF}, {0xA8, 0xFFFF}, {0xAA, 0x3FFF}, {0xAC, 0x3FFF}, {0xAE, 0x3FFF}, {0xB0, 0x3FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_gain0_cfg, (void *)src, stApplyOBCbRegTable, sizeof(stApplyOBCbRegTable) / sizeof(stApplyOBCbRegTable[0]));

    return 0;
}

int HalIspApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
    static IspRegIndexTableWM_t stApplyOBCRegTable[10] = {{0, 1}, {0, 2}, {2, 0xFFFF}, {4, 0xFFFF}, {6, 0xFFFF}, {8, 0xFFFF}, {0xA, 0x3FFF}, {0xC, 0x3FFF}, {0xE, 0x3FFF}, {0x10, 0x3FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_gain0_cfg, (void *)src, stApplyOBCRegTable, sizeof(stApplyOBCRegTable) / sizeof(stApplyOBCRegTable[0]));

    return 0;
}

int HalIspApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_dpc *dest = hal->isp_dpc_cfg;
    Infinity6c_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
    static IspRegIndexTableWM_t stApplyDPCRegTable0[86] = {{0, 1}, {0, 6}, {0, 0x10}, {0, 0x20}, {0, 0x40}, {0, 0x100}, {2, 0xFFF}, {4, 0xFFF}, {6, 0xFFF}, {8, 0xFFF}, {0xA, 1}, {0xA, 2}, {0xA, 4}, {0xA, 8}, {0xA, 0x10}, {0xA, 0x100}, {0xA, 0x200}, {0xA, 0x400}, {0xA, 0x800}, {0xA, 0x1000}, {0x10, 0xFF}, {0x12, 0xFFF}, {0x14, 0xF}, {0x14, 0xF00}, {0x16, 0xF}, {0x16, 0xF00}, {0x18, 0xF}, {0x1A, 0xFF}, {0x1A, 0xFF00}, {0x1C, 0xFF}, {0x1C, 0xFF00}, {0x1E, 0xFF}, {0x1E, 0xFF00}, {0x20, 0xFFF}, {0x22, 0xFFF}, {0x24, 0xFFF}, {0x26, 0xFFF}, {0x28, 0xFFF}, {0x2A, 0xFFF}, {0x2C, 0xFFF}, {0x2E, 0xFFF}, {0x30, 0xFFF}, {0x32, 0xFFF}, {0x34, 0xFFF}, {0x36, 0xFFF}, {0x38, 0xFFF}, {0x3A, 0xFFF}, {0x3C, 0xFFF}, {0x3E, 0x7FF}, {0x40, 0x7FF}, {0x42, 0x7FF}, {0x44, 0x7FF}, {0x46, 0x7FF}, {0x48, 0xFFFF}, {0x4A, 0xFFFF}, {0x4C, 0xFFFF}, {0x4E, 0xFFFF}, {0x50, 0xFFFF}, {0x52, 0xFFFF}, {0x54, 0xFFF}, {0x56, 0xFFF}, {0x58, 0xFFF}, {0x5A, 0xFFF}, {0x5C, 0xFFF}, {0x5E, 0x7FF}, {0x60, 0x7FF}, {0x62, 0x7FF}, {0x64, 0x7FF}, {0x66, 0x7FF}, {0x68, 0xFFFF}, {0x6A, 0xFFFF}, {0x6C, 0xFFFF}, {0x6E, 0xFFFF}, {0x70, 0xFFFF}, {0x72, 0xFFFF}, {0xA0, 1}, {0xA0, 2}, {0xA0, 4}, {0xA0, 8}, {0xA0, 0x10}, {0xA0, 0x20}, {0xA2, 0xF}, {0xA2, 0xF0}, {0xA2, 0xF00}, {0xA2, 0xF000}, {0xA4, 0xF}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyDPCRegTable0, sizeof(stApplyDPCRegTable0) / sizeof(stApplyDPCRegTable0[0]));
    ISP_SHD_WRITE(dest, src, 0xA6, 0xB0);
    ISP_SHD_WRITE(dest, src, 0xB2, 0xBC);
    ISP_SHD_WRITE(dest, src, 0xBE, 0xC8);

    return 0;
}

int HalIspApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
    static IspRegIndexTableWM_t stApplySpikeNRRegTable[42] = {{0x40, 1}, {0x40, 2}, {0x42, 0xF}, {0x44, 0x3FF}, {0x46, 0x1F}, {0x48, 0x3FF}, {0x4A, 7}, {0x4C, 7}, {0x4E, 7}, {0x50, 0x3FF}, {0x60, 0xFFF}, {0x62, 0xFFF}, {0x64, 0xFFF}, {0x66, 0xFFF}, {0x68, 0xFFF}, {0x6A, 0x7FF}, {0x6C, 0x7FF}, {0x6E, 0x7FF}, {0x70, 0x7FF}, {0x72, 0x7FF}, {0x74, 0xFFFF}, {0x76, 0xFFFF}, {0x78, 0xFFFF}, {0x7A, 0xFFFF}, {0x7C, 0xFFFF}, {0x7E, 0xFFFF}, {0x80, 0xF}, {0x82, 0x7F}, {0x82, 0x7F00}, {0x84, 0x7F}, {0x84, 0x7F00}, {0x86, 0x7F}, {0x86, 0x7F00}, {0x88, 0x7F}, {0x88, 0x7F00}, {0x8A, 0x7F}, {0x8A, 0x7F00}, {0x8C, 0x7F}, {0x8C, 0x7F00}, {0x8E, 0x7F}, {0x8E, 0x7F00}, {0x90, 0x7F}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_ct_spk_cfg, (void *)src, stApplySpikeNRRegTable, sizeof(stApplySpikeNRRegTable) / sizeof(stApplySpikeNRRegTable[0]));

    return 0;
}

int HalIspApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIspApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_ci *dest = hal->isp_ci_cfg;
    Infinity6c_reg_isp_ci *src = &pIspShd->isp_ci_cfg;
    static IspRegIndexTableWM_t stApplyDMRegTable[30] = {{0, 1}, {0, 0x10}, {0, 0x100}, {0, 0x200}, {0, 0x400}, {0, 0x3000}, {0, 0x8000}, {4, 0x3F}, {6, 0x7F}, {8, 0x3F}, {0xA, 1}, {0xA, 0x3F00}, {0xC, 0xFF}, {0x36, 7}, {0x38, 0xFF}, {0x3A, 1}, {0x3A, 2}, {0x3A, 4}, {0x3A, 0x70}, {0x3C, 0xFF}, {0x3E, 0x1F}, {0x40, 7}, {0x42, 0xFF}, {0x44, 0x1F}, {0x46, 7}, {0x46, 0x70}, {0x46, 0x700}, {0x48, 0xFF}, {0x48, 0xFF00}, {0x4A, 0xFF}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyDMRegTable, sizeof(stApplyDMRegTable) / sizeof(stApplyDMRegTable[0]));
    ISP_SHD_WRITE(dest, src, 0xE, 0x34);

    return 0;
}

int HalIspApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
    static IspRegIndexTableWM_t stApplyGammaC2ARegTable[3] = {{0, 1}, {4, 1}, {6, 0x3FF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_pxl1_cfg, (void *)src, stApplyGammaC2ARegTable, sizeof(stApplyGammaC2ARegTable) / sizeof(stApplyGammaC2ARegTable[0]));

    return 0;
}

int HalIspApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
    static IspRegIndexTableWM_t stApplyANTICTRegTable[22] = {{0, 1}, {0, 2}, {0, 4}, {8, 0xFF}, {0xA, 0xFF}, {0xC, 0xFFF}, {0xE, 0xF}, {0x10, 0x7F}, {0x10, 0x7F00}, {0x12, 0x7F}, {0x12, 0x7F00}, {0x14, 0x7F}, {0x14, 0x7F00}, {0x16, 0x7F}, {0x16, 0x7F00}, {0x18, 0x7F}, {0x18, 0x7F00}, {0x1A, 0x7F}, {0x1A, 0x7F00}, {0x1C, 0x7F}, {0x1C, 0x7F00}, {0x1E, 0x7F}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_ct_spk_cfg, (void *)src, stApplyANTICTRegTable, sizeof(stApplyANTICTRegTable) / sizeof(stApplyANTICTRegTable[0]));

    return 0;
}

int HalIspApplyRgbir(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_rgbir *src = &pIspShd->isp_rgbir_cfg;
    static IspRegIndexTableWM_t stApplyRgbirRegTable[26] = {{0, 4}, {8, 0xF}, {8, 0xF0}, {8, 0xF00}, {8, 0xF000}, {0xA, 0xF}, {0xC, 0xFFF}, {0xE, 0xFFF}, {0x10, 0xFFF}, {0x12, 0xFFF}, {0x14, 0xFFF}, {0x16, 0xFFF}, {0x18, 0xFFF}, {0x1A, 0xFFF}, {0x1C, 0xFFF}, {0x1E, 0xFFF}, {0x20, 0xFFF}, {0x22, 0xFFF}, {0x24, 0xFFF}, {0x26, 0xFFF}, {0x28, 0xFFF}, {0x2A, 0xFFF}, {0x2C, 0xFFF}, {0x2E, 0xFFF}, {0x32, 0xFFF}, {0x32, 0xF000}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_rgbir_cfg, (void *)src, stApplyRgbirRegTable, sizeof(stApplyRgbirRegTable) / sizeof(stApplyRgbirRegTable[0]));

    return 0;
}

int HalIspApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_decomp *dest = hal->isp_decomp_cfg;
    Infinity6c_reg_isp_decomp *src = &pIspShd->isp_decomp_cfg;
    static IspRegIndexTableWM_t stApplyDECOMPIsp6RegTable[2] = {{0, 1}, {0x78, 3}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyDECOMPIsp6RegTable, sizeof(stApplyDECOMPIsp6RegTable) / sizeof(stApplyDECOMPIsp6RegTable[0]));
    ISP_SHD_WRITE(dest, src, 0x2, 0x76);

    return 0;
}

int HalIspApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_fpn *dest = hal->isp_fpn_cfg;
    Infinity6c_reg_isp_fpn *src = &pIspShd->isp_fpn_cfg;
    static IspRegIndexTableWM_t stApplyFPNIsp6RegTable[27] = {{0x80, 1}, {0x80, 0x18}, {0xDA, 1}, {0xDC, 0xFF}, {0xDE, 0xF}, {0xE0, 0xFFFF}, {0xE2, 0xFF}, {0xE4, 0xF}, {0xE6, 0xFFFF}, {0xE8, 0xFF}, {0xEA, 0xF}, {0xEC, 0xFFFF}, {0xEE, 0xFF}, {0xF0, 0xF}, {0xF2, 0xFFFF}, {0xF4, 0xFF}, {0xF6, 0xFF}, {0xF8, 0xFF}, {0x80, 4}, {0x80, 2}, {0x82, 0xFFF}, {0x84, 0xFFF}, {0x94, 0xFFF}, {0x96, 0xFFF}, {0x88, 0xFF}, {0x86, 0xFF}, {0x86, 0xFF00}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyFPNIsp6RegTable, sizeof(stApplyFPNIsp6RegTable) / sizeof(stApplyFPNIsp6RegTable[0]));
    ISP_SHD_WRITE(dest, src, 0xA0, 0xB8);
    ISP_SHD_WRITE(dest, src, 0xC0, 0xD8);

    return 0;
}

int HalIspApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_gain1 *src = &pIspShdPerFrame->isp_gain1_cfg;
    static IspRegIndexTableWM_t stApplyOBCP1RegTable[10] = {{0, 1}, {0, 2}, {2, 0xFFFF}, {4, 0xFFFF}, {6, 0xFFFF}, {8, 0xFFFF}, {0xA, 0x3FFF}, {0xC, 0x3FFF}, {0xE, 0x3FFF}, {0x10, 0x3FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_gain1_cfg, (void *)src, stApplyOBCP1RegTable, sizeof(stApplyOBCP1RegTable) / sizeof(stApplyOBCP1RegTable[0]));

    return 0;
}

int HalIspApplyGama16to16Isp(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyGamaC2CP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_lsc *dest1 = hal->isp_lsc_cfg;
    Infinity6c_reg_isp_lsc *src1 = &pIspShd->isp_lsc_cfg;
    static IspRegIndexTableWM_t stApplyLSCRegTable[8] = {{0, 1}, {0, 2}, {2, 0x1FFF}, {4, 0x1FFF}, {6, 0x1F}, {8, 0xFF}, {0xA, 0x7FF}, {0xC, 0x7FF}};

    IspRegIndexTableWM(hnd, (void *)dest1, (void *)src1, stApplyLSCRegTable, sizeof(stApplyLSCRegTable) / sizeof(stApplyLSCRegTable[0]));
    ISP_SHD_WRITE(dest1, src1, 0x20, 0x5E);
    ISP_SHD_WRITE(dest1, src1, 0x60, 0x9E);
    ISP_SHD_WRITE(dest1, src1, 0xA0, 0xDE);

    return 0;
}

int HalIspApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_alsc *dest = hal->isp_alsc_cfg;
    Infinity6c_reg_isp_alsc *src = &pIspShd->isp_alsc_cfg;
    static IspRegIndexTableWM_t stApplyALSCRegTable[10] = {{0x80, 1}, {0x80, 2}, {0x80, 4}, {0x82, 0xFFF}, {0x84, 0xFFF}, {0x86, 0xFF}, {0x86, 0xFF00}, {0x88, 0xFF}, {0x94, 0xFFF}, {0x96, 0xFFF}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyALSCRegTable, sizeof(stApplyALSCRegTable) / sizeof(stApplyALSCRegTable[0]));
    ISP_SHD_WRITE(dest, src, 0xA0, 0xB8);
    ISP_SHD_WRITE(dest, src, 0xC0, 0xD8);

    return 0;
}

int HalIspApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_hdr *dest = hal->isp_hdr_cfg;
    volatile Infinity6c_reg_isp_hdr1 *dest1 = hal->isp_hdr1_cfg;
    Infinity6c_reg_isp_hdr *src = &pIspShd->isp_hdr_cfg;
    Infinity6c_reg_isp_hdr1 *src1 = &pIspShd->isp_hdr1_cfg;

    {
        static IspRegIndexTableWM_t stApplyHdrRegTable[73] = {{0, 4}, {0, 8}, {0, 0x10}, {0, 0x20}, {0, 0x40}, {0, 0x80}, {0, 0x100}, {2, 0x1FFF}, {4, 0xFF}, {4, 0xFF00}, {0xC, 0x7FF}, {0xC, 0x4000}, {0xC, 0x8000}, {0xE, 0xFFFF}, {0x10, 0x1FFF}, {0x12, 0x1FFF}, {0x14, 3}, {0x14, 0xC}, {0x56, 1}, {0x56, 0xC0}, {0x56, 0x7000}, {0x58, 0x3FF}, {0x5A, 0x3FF}, {0x5C, 0xFFFF}, {0x84, 7}, {0x84, 0x70}, {0x84, 0x700}, {0x84, 0x7000}, {0x86, 7}, {0x86, 0x70}, {0x88, 0x1FF}, {0x8A, 0x1FF}, {0x8C, 0x1FF}, {0x8E, 0x1FF}, {0x90, 0x1FF}, {0x92, 0x1FF}, {0x94, 0x1FF}, {0x96, 7}, {0x96, 0x70}, {0x96, 0x700}, {0x96, 0x7000}, {0x98, 7}, {0x98, 0x70}, {0x9A, 0x1FF}, {0x9C, 0x1FF}, {0x9E, 0x1FF}, {0xA0, 0x1FF}, {0xA2, 0x1FF}, {0xA4, 0x1FF}, {0xA6, 0x1FF}, {0xA8, 0xFFF}, {0xAA, 0xFFFF}, {0xAC, 0xFFFF}, {0xAE, 0xFFFF}, {0xB0, 0xFFFF}, {0xB2, 0xFFF}, {0xB4, 0xFFFF}, {0xB8, 0xFFFF}, {0xBC, 0xFFFF}, {0xC0, 0xFFFF}, {0xC4, 0xFFF}, {0xC6, 0xFFF}, {0xC8, 0xFFF}, {0xCA, 0xFFF}, {0xD4, 0xFFFF}, {0xD6, 0xFFF}, {0xD8, 0xFFF}, {0xDA, 0xFFF}, {0xDC, 0xFFF}, {0xE6, 0xFFF}, {0xE8, 0x3FF}, {0xEA, 0x3FF}, {0xEC, 0xFFFF}};

        IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyHdrRegTable, sizeof(stApplyHdrRegTable) / sizeof(stApplyHdrRegTable[0]));
        ISP_SHD_WRITE(dest, src, 0x16, 0x34);
        ISP_SHD_WRITE(dest, src, 0x60, 0x7E);
    }
    {
        static IspRegIndexTableWM_t stApplyHdr1RegTable[44] = {{0, 7}, {0, 0x70}, {0, 0x700}, {0, 0x7000}, {2, 7}, {2, 0x70}, {4, 0x1FF}, {6, 0x1FF}, {8, 0x1FF}, {0xA, 0x1FF}, {0xC, 0x1FF}, {0xE, 0x1FF}, {0x10, 0x1FF}, {0x20, 0x3FF}, {0x22, 0x1FF}, {0x24, 0xF}, {0x26, 0x1FF}, {0x28, 0x1FF}, {0x2A, 0x1FF}, {0x30, 0x7FF}, {0x32, 0x7FF}, {0x34, 0x7FF}, {0x36, 0x7FF}, {0x38, 0x7FF}, {0x3A, 0x7FF}, {0x3C, 0x7FF}, {0x3E, 0x7FF}, {0x40, 7}, {0x40, 0x70}, {0x40, 0x700}, {0x40, 0x7000}, {0x42, 7}, {0x42, 0x70}, {0x44, 0x1FF}, {0x46, 0x1FF}, {0x48, 0x1FF}, {0x4A, 0x1FF}, {0x4C, 0x1FF}, {0x4E, 0x1FF}, {0x50, 0x1FF}, {0x80, 1}, {0x82, 0x3F}, {0x82, 0x3F00}, {0x9C, 7}};

        IspRegIndexTableWM(hnd, (void *)dest1, (void *)src1, stApplyHdr1RegTable, sizeof(stApplyHdr1RegTable) / sizeof(stApplyHdr1RegTable[0]));
        ISP_SHD_WRITE(dest1, src1, 0x84, 0x86);
        ISP_SHD_WRITE(dest1, src1, 0x88, 0x8E);
        ISP_SHD_WRITE(dest1, src1, 0x90, 0x92);
        ISP_SHD_WRITE(dest1, src1, 0x94, 0x9A);
        ISP_SHD_WRITE(dest1, src1, 0xA0, 0xBE);
    }

    return 0;
}

int HalIspApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
    static IspRegIndexTableWM_t stApplyDPCRegTable[6] = {{0xD4, 1}, {0xD6, 0x1FF}, {0xD8, 0x1FFF}, {0xDA, 0x1FFF}, {0xDC, 0x1FFF}, {0xDE, 0x1FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_dpc_cfg, (void *)src, stApplyDPCRegTable, sizeof(stApplyDPCRegTable) / sizeof(stApplyDPCRegTable[0]));

    return 0;
}

int HalIspApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyWdrLoc(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_wdr0 *dest0 = hal->isp_wdr0_cfg;
    volatile Infinity6c_reg_isp_wdr1 *dest1 = hal->isp_wdr1_cfg;
    Infinity6c_reg_isp_wdr0 *src0 = &pIspShdPerFrame->isp_wdr0_cfg;
    Infinity6c_reg_isp_wdr1 *src1 = &pIspShdPerFrame->isp_wdr1_cfg;
    Infinity6c_reg_isp_wdr2 *src2 = &pIspShdPerFrame->isp_wdr2_cfg;

    {
        static IspRegIndexTableWM_t stApplyWdrLocWdr0RegTable[46] = {{0, 1}, {0, 2}, {0, 0xC}, {0, 0x40}, {0, 0x80}, {0, 0x400}, {0, 0x800}, {0, 0x1000}, {0, 0x2000}, {0, 0xC000}, {2, 1}, {2, 2}, {2, 4}, {2, 8}, {2, 0x10}, {2, 0x20}, {2, 0xFF00}, {4, 0xFFF}, {4, 0xC000}, {6, 0xFFF}, {6, 0xC000}, {8, 0xFF00}, {0x10, 0xF}, {0x10, 0xF0}, {0x10, 0xF00}, {0xE, 0xFF}, {0xE, 0x7F00}, {0x18, 1}, {0x18, 2}, {0x18, 4}, {0x18, 0xFF00}, {0x24, 0xFF}, {0x24, 0xFF00}, {0x26, 0xFF}, {0x26, 0xFF00}, {0x28, 0xFF}, {0x28, 0xFF00}, {0x2A, 0xFF}, {0x2A, 0xFF00}, {0x2C, 0xFF}, {0x2E, 0xFFF}, {0x30, 0xFFF}, {0x34, 0x3FF}, {0x36, 0x3FF}, {0x38, 0x3FF}, {0x3A, 0x3FF}};

        IspRegIndexTableWM(hnd, (void *)dest0, (void *)src0, stApplyWdrLocWdr0RegTable, sizeof(stApplyWdrLocWdr0RegTable) / sizeof(stApplyWdrLocWdr0RegTable[0]));
        ISP_SHD_WRITE(dest0, src0, 0x60, 0x6E);
        ISP_SHD_WRITE(dest0, src0, 0x70, 0x7E);
    }
    {
        u16 _reg_wdr_bg1_xnum_m1 = src1->reg_wdr_bg1_xnum_m1;
        u16 _reg_wdr_bg1_ynum_m1 = src1->reg_wdr_bg1_ynum_m1;
        static IspRegIndexTableWM_t stApplyWdrLocWdr1RegTable[9] = {{0, 0xFFF}, {2, 0xFFF}, {4, 0xFFF}, {0x12, 0xFFF}, {0x14, 0xFFF}, {0x16, 0x1FFF}, {0x18, 0x1FFF}, {0x1A, 0x1F}, {0x1A, 0x1F00}};

        HalIspWdrSetWdmaConfig(hnd, _reg_wdr_bg1_xnum_m1, _reg_wdr_bg1_ynum_m1, E_ISP_WDR_PIPE_BIG, src0->reg_wdr_en);
        HalIspWdrSetRdmaConfig(hnd, _reg_wdr_bg1_xnum_m1, _reg_wdr_bg1_ynum_m1, E_ISP_WDR_PIPE_BIG, src0->reg_wdr_en);
        IspRegIndexTableWM(hnd, (void *)hal->isp_wdr1_cfg, (void *)src1, stApplyWdrLocWdr1RegTable, sizeof(stApplyWdrLocWdr1RegTable) / sizeof(stApplyWdrLocWdr1RegTable[0]));
        ISP_SHD_WRITE(dest1, src1, 0x20, 0x26);
        ISP_SHD_WRITE(dest1, src1, 0x40, 0x46);
    }
    {
        u16 _reg_wdr_bg2_ly2_xm1 = src2->reg_wdr_bg2_ly2_xm1;
        u16 _reg_wdr_bg2_ly2_ym1 = src2->reg_wdr_bg2_ly2_ym1;
        u16 _reg_wdr_bg2_ly3_xm1 = src2->reg_wdr_bg2_ly3_xm1;
        u16 _reg_wdr_bg2_ly3_ym1 = src2->reg_wdr_bg2_ly3_ym1;
        static IspRegIndexTableWM_t stApplyWdrLocWdr2RegTable[9] = {{0, 0xF}, {0, 0xFF00}, {2, 0x1FF}, {4, 0x1FF}, {6, 3}, {6, 0x700}, {8, 0xFF}, {0xA, 0xFF}, {0xC, 0xFF}};

        HalIspWdrSetWdmaConfig(hnd, _reg_wdr_bg2_ly2_xm1, _reg_wdr_bg2_ly2_ym1, E_ISP_WDR_PIPE_LY2, src0->reg_wdr_en);
        HalIspWdrSetRdmaConfig(hnd, _reg_wdr_bg2_ly2_xm1, _reg_wdr_bg2_ly2_ym1, E_ISP_WDR_PIPE_LY2, src0->reg_wdr_en);
        HalIspWdrSetWdmaConfig(hnd, _reg_wdr_bg2_ly3_xm1, _reg_wdr_bg2_ly3_ym1, E_ISP_WDR_PIPE_LY3, src0->reg_wdr_en);
        HalIspWdrSetRdmaConfig(hnd, _reg_wdr_bg2_ly3_xm1, _reg_wdr_bg2_ly3_ym1, E_ISP_WDR_PIPE_LY3, src0->reg_wdr_en);
        IspRegIndexTableWM(hnd, (void *)hal->isp_wdr2_cfg, (void *)src2, stApplyWdrLocWdr2RegTable, sizeof(stApplyWdrLocWdr2RegTable) / sizeof(stApplyWdrLocWdr2RegTable[0]));
    }

    return 0;
}

inline int HalIspSetWdrTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{

    return 0;
}

inline int HalIspGetWdrTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{

    return 0;
}

int HalIspApplyWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspReadWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_3dnr00 *dest = hal->isp_3dnr0_cfg;
    volatile Infinity6c_reg_isp_3dnr01 *dest1 = hal->isp_3dnr1_cfg;
    volatile Infinity6c_reg_isp_3dnr02 *dest2 = hal->isp_3dnr2_cfg;
    volatile Infinity6c_reg_isp_tnr *dest_tnr = hal->isp_tnr_cfg;
    Infinity6c_reg_isp_3dnr00 *src = &pIspShdPerFrame->isp_3dnr0_cfg;
    Infinity6c_reg_isp_3dnr01 *src1 = &pIspShd->isp_3dnr1_cfg;
    Infinity6c_reg_isp_3dnr02 *src2 = &pIspShd->isp_3dnr2_cfg;
    Infinity6c_reg_isp_tnr *src_tnr = &pIspShd->isp_tnr_cfg;

    if (dnr_engine != 0)
        return -1;

    {
        static IspRegIndexTableWM_t stApply3dnr0RegTable[31] = {{6, 0x10}, {6, 8}, {6, 0x20}, {6, 0x40}, {6, 0x80}, {0x7E, 0xF00}, {8, 1}, {6, 0x8000}, {0x4C, 0x1F}, {0x4C, 0x3E0}, {0x4C, 0x7C00}, {0x4E, 0x1F}, {0x4E, 0x3E0}, {0x40, 0x7F}, {0x60, 1}, {0x60, 0x3E}, {0x7E, 4}, {0x7E, 0x10}, {0xBE, 0xFFF}, {0xC0, 0x7FFF}, {0xC2, 0x7FFF}, {0xC4, 0x7FFF}, {0xC6, 0x7FFF}, {0xE8, 1}, {0xEA, 0xFF}, {0xEC, 0xFF}, {0xEC, 0xFF00}, {0xEE, 0xFF}, {0xEE, 0xFF00}, {0xF0, 0xFFF}, {0xF2, 0xFFF}};

        IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApply3dnr0RegTable, sizeof(stApply3dnr0RegTable) / sizeof(stApply3dnr0RegTable[0]));
        ISP_SHD_WRITE(dest, src, 0x62, 0x70);
        ISP_SHD_WRITE(dest, src, 0x86, 0x8C);
        ISP_SHD_WRITE(dest, src, 0x8E, 0x9C);
        ISP_SHD_WRITE(dest, src, 0x9C, 0xAA);
        ISP_SHD_WRITE(dest, src, 0xAC, 0xB2);
        ISP_SHD_WRITE(dest, src, 0xC8, 0xCE);
    }

    ISP_SHD_WRITE(dest1, src1, 0x0, 0x16);
    ISP_SHD_WRITE(dest1, src1, 0x1A, 0x30);
    ISP_SHD_WRITE(dest1, src1, 0x34, 0x4A);
    ISP_SHD_WRITE(dest1, src1, 0x4E, 0x64);
    ISP_SHD_WRITE(dest1, src1, 0x68, 0x7E);
    ISP_SHD_WRITE(dest1, src1, 0x82, 0x98);

    {
        static IspRegIndexTableWM_t stApply3dnr2RegTable[88] = {{0, 0x3FFF}, {2, 0x3FFF}, {4, 0x3FFF}, {6, 0x3FFF}, {8, 0x3FFF}, {0xA, 0x3FFF}, {0xC, 0x3FFF}, {0xE, 0x3FFF}, {0x10, 0x3FFF}, {0x12, 0x3FFF}, {0x14, 0x3FFF}, {0x16, 0x3FFF}, {0x1A, 0x3FFF}, {0x1C, 0x3FFF}, {0x1E, 0x3FFF}, {0x20, 0x3FFF}, {0x22, 0x3FFF}, {0x24, 0x3FFF}, {0x26, 0x3FFF}, {0x28, 0x3FFF}, {0x2A, 0x3FFF}, {0x2C, 0x3FFF}, {0x2E, 0x3FFF}, {0x30, 0x3FFF}, {0x34, 0x3FFF}, {0x36, 0x3FFF}, {0x38, 0x3FFF}, {0x3A, 0x3FFF}, {0x3C, 0x3FFF}, {0x3E, 0x3FFF}, {0x40, 0x3FFF}, {0x42, 0x3FFF}, {0x44, 0x3FFF}, {0x46, 0x3FFF}, {0x48, 0x3FFF}, {0x4A, 0x3FFF}, {0x4E, 0x1FFF}, {0x50, 0x1FFF}, {0x52, 0x1FFF}, {0x54, 0x1FFF}, {0x56, 0x1FFF}, {0x58, 0x1FFF}, {0x5A, 0x1FFF}, {0x5C, 0x1FFF}, {0x5E, 0x1FFF}, {0x60, 0x1FFF}, {0x62, 0x1FFF}, {0x64, 0x1FFF}, {0x68, 0x1FFF}, {0x6A, 0x1FFF}, {0x6C, 0x1FFF}, {0x6E, 0x1FFF}, {0x70, 0x1FFF}, {0x72, 0x1FFF}, {0x74, 0x1FFF}, {0x76, 0x1FFF}, {0x78, 0x1FFF}, {0x7A, 0x1FFF}, {0x7C, 0x1FFF}, {0x7E, 0x1FFF}, {0x82, 0x1FFF}, {0x84, 0x1FFF}, {0x86, 0x1FFF}, {0x88, 0x1FFF}, {0x8A, 0x1FFF}, {0x8C, 0x1FFF}, {0x8E, 0x1FFF}, {0x90, 0x1FFF}, {0x92, 0x1FFF}, {0x94, 0x1FFF}, {0x96, 0x1FFF}, {0x98, 0x1FFF}, {0xA0, 0xFFF}, {0xA2, 0xFFF}, {0xA4, 0xFFF}, {0xA6, 0xFFF}, {0xA8, 0xFFF}, {0xAA, 0xFFF}, {0xAC, 0xFFF}, {0xAE, 0xFFF}, {0xB0, 0xFFF}, {0xB2, 0xFFF}, {0xB4, 0xFFF}, {0xB6, 0xFFF}, {0xB8, 0xFFF}, {0xBA, 0xFFF}, {0xBC, 0xFFF}, {0xBE, 0xFFF}};

        IspRegIndexTableWM(hnd, (void *)dest2, (void *)src2, stApply3dnr2RegTable, sizeof(stApply3dnr2RegTable) / sizeof(stApply3dnr2RegTable[0]));
        ISP_SHD_WRITE(dest2, src2, 0xC0, 0xE0);
    }

    if (src_tnr->reg_tnr_dbg)
        ISP_REG_WM(hal->isp0_cfg, ISP0_REG_MASK_ISP_MISC_FRAME_DONE, pIspShd->isp0_cfg.reg_mask_isp_misc_frame_done);

    {
        static IspRegIndexTableWM_t stApplyTnrRegTable[4] = {{0x60, 2}, {0x62, 0x7F}, {0x62, 0x7F00}, {0x78, 0x300}};

        IspRegIndexTableWM(hnd, (void *)dest_tnr, (void *)src_tnr, stApplyTnrRegTable, sizeof(stApplyTnrRegTable) / sizeof(stApplyTnrRegTable[0]));
        ISP_SHD_WRITE(dest_tnr, src_tnr, 0x80, 0x8E);
    }

    return 0;
}

int HalIspApply3dnrNe(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{

    return 0;
}

int HalIspApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
    static IspRegIndexTableWM_t stApplyCCMIsp8RegTable[21] = {{0, 1}, {6, 1}, {6, 0x10}, {6, 0x100}, {8, 1}, {8, 0x10}, {8, 0x100}, {0xA, 1}, {0xA, 0x10}, {0xC, 1}, {0xC, 0x10}, {0xC, 0x100}, {0x10, 0x1FFF}, {0x12, 0x1FFF}, {0x14, 0x1FFF}, {0x16, 0x1FFF}, {0x18, 0x1FFF}, {0x1A, 0x1FFF}, {0x1C, 0x1FFF}, {0x1E, 0x1FFF}, {0x20, 0x1FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_pxl0_cfg, (void *)src, stApplyCCMIsp8RegTable, sizeof(stApplyCCMIsp8RegTable) / sizeof(stApplyCCMIsp8RegTable[0]));

    return 0;
}

int HalIspApplyHSV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
    Infinity6c_reg_isp_pxl1 *src1 = &pIspShd->isp_pxl1_cfg;
    static IspRegIndexTableWM_t stApplyHSVRegTable[31] = {{0x40, 1}, {0x40, 2}, {0x40, 4}, {0x40, 8}, {0x40, 0x30}, {0x40, 0xC0}, {0x40, 0x300}, {0x40, 0xC00}, {0x40, 0x3000}, {0x40, 0x4000}, {0x40, 0x8000}, {0x42, 1}, {0x42, 2}, {0x42, 4}, {0x42, 8}, {0x42, 0x10}, {0x42, 0x20}, {0x42, 0x40}, {0x42, 0x80}, {0x42, 0x100}, {0x42, 0x200}, {0x42, 0x400}, {0x42, 0x800}, {0x42, 0x1000}, {0x42, 0x2000}, {0x42, 0x4000}, {0x82, 0x3FF}, {0x82, 0xE000}, {0xF4, 0x1FF}, {0xF4, 0xFC00}, {0xFE, 0xFF00}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_pxl0_cfg, (void *)src, stApplyHSVRegTable, sizeof(stApplyHSVRegTable) / sizeof(stApplyHSVRegTable[0]));
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x44, 0x66);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x68, 0x70);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x70, 0x78);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x7A, 0x7C);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x7E, 0x80);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0x84, 0xA6);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xA8, 0xB8);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xBA, 0xCA);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xCC, 0xDC);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xDE, 0xEE);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xF0, 0xF2);
    ISP_SHD_WRITE(hal->isp_pxl0_cfg, src, 0xF6, 0xFE);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0x80, 0x82);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0x84, 0x86);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0x88, 0xCE);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0xD0, 0xD8);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0xD8, 0xE0);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0xE2, 0xE4);
    ISP_SHD_WRITE(hal->isp_pxl1_cfg, src1, 0xE6, 0xFE);

    return 0;
}

int HalIspApplyYCCT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_pxl1 *src1 = &pIspShd->isp_pxl1_cfg;
    static IspRegIndexTableWM_t stApplyYCCTRegTable[16] = {{0x60, 1}, {0x62, 0x3FF}, {0x64, 0x3FF}, {0x66, 0x3FF}, {0x68, 0xFFF}, {0x6A, 0xFFF}, {0x6C, 0xFFF}, {0x6E, 0x3FF}, {0x70, 0x3FF}, {0x72, 0x3FF}, {0x74, 0x3FF}, {0x76, 0x3FF}, {0x78, 0x3FF}, {0x7A, 0x3FF}, {0x7C, 0x3FF}, {0x7E, 0x3FF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_pxl1_cfg, (void *)src1, stApplyYCCTRegTable, sizeof(stApplyYCCTRegTable) / sizeof(stApplyYCCTRegTable[0]));

    return 0;
}

int HalIspApplyROI(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_mlnr0 *dest = hal->isp_mlnr0_cfg;
    volatile Infinity6c_reg_isp_mlnr1 *dest1 = hal->isp_mlnr1_cfg;
    volatile Infinity6c_reg_isp_yee01 *dest_yee01 = hal->isp_yee01_cfg;
    volatile Infinity6c_reg_isp_yee11 *dest_yee11 = hal->isp_yee11_cfg;

    ISP_REG_WM(hal->isp_yee00_cfg, YEE00_REG_YEE_ROI_EN, pIspShd->isp_yee00_cfg.reg_yee_roi_en);
    ISP_REG_WM(hal->isp_yee10_cfg, YEE10_REG_YEE_ROI_EN, pIspShd->isp_yee10_cfg.reg_yee_roi_en);
    ISP_REG_WM(hal->isp_mlnr0_cfg, MLNR0_REG_MLNR_STR_BY_ROI_EN, pIspShdPerFrame->isp_mlnr0_cfg.reg_mlnr_str_by_roi_en);
    ISP_REG_WM(hal->isp_yuv_cfg, YUV_REG_YUV_GAMMA_ROI_EN, pIspShd->isp_yuv_cfg.reg_yuv_gamma_roi_en);
    ISP_SHD_WRITE(dest_yee01, &pIspShd->isp_yee01_cfg, 0x76, 0x7C);
    ISP_SHD_WRITE(dest_yee11, &pIspShd->isp_yee11_cfg, 0x76, 0x7C);
    ISP_SHD_WRITE(dest, &pIspShdPerFrame->isp_mlnr0_cfg, 0xA0, 0xA6);
    ISP_SHD_WRITE(dest1, &pIspShd->isp_mlnr1_cfg, 0x0, 0x7A);

    return 0;
}

int HalIspApplyR2Y(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
    static IspRegIndexTableWM_t stApplyR2YRegTable[21] = {{0x20, 1}, {0x22, 1}, {0x22, 0x10}, {0x22, 0x100}, {0x24, 1}, {0x24, 0x10}, {0x24, 0x100}, {0x26, 1}, {0x26, 0x10}, {0x28, 1}, {0x28, 0x10}, {0x28, 0x100}, {0x2A, 0x1FFF}, {0x2C, 0x1FFF}, {0x2E, 0x1FFF}, {0x30, 0x1FFF}, {0x32, 0x1FFF}, {0x34, 0x1FFF}, {0x36, 0x1FFF}, {0x38, 0x1FFF}, {0x3A, 0x1FFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_pxl1_cfg, (void *)src, stApplyR2YRegTable, sizeof(stApplyR2YRegTable) / sizeof(stApplyR2YRegTable[0]));

    return 0;
}

int HalIspApplyXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_xnr_pfc *src = &pIspShd->isp_xnr_cfg;
    static IspRegIndexTableWM_t stApplyXNRRegTable[37] = {{0x30, 0x7F}, {0, 1}, {8, 0x3FF}, {0xA, 0x3FF}, {0xC, 0x3FF}, {0xE, 0x3FF}, {0x10, 0x3FF}, {0x12, 0x3FF}, {0x14, 0x3FF}, {0x16, 0x3FF}, {0x18, 0x3FF}, {0x1A, 0x3FF}, {0x20, 3}, {0x24, 0x3FF}, {0x26, 0xF}, {0x2C, 0x7F}, {0x2E, 0x7F}, {0x30, 0x7F}, {0x38, 0x1FF}, {0x3A, 1}, {0x40, 0xFF}, {0x42, 0xFF}, {0x44, 0xFF}, {0x46, 0xFF}, {0x48, 0xFF}, {0x4A, 0xFF}, {0x4C, 0xFF}, {0x4E, 0xFF}, {0x50, 0xFF}, {0x52, 0xFF}, {0x54, 0xFF}, {0x56, 0xFF}, {0x58, 0xFF}, {0x5A, 0xFF}, {0x5C, 0xFF}, {0x5E, 0xFF}, {0x36, 0xFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_xnr_cfg, (void *)src, stApplyXNRRegTable, sizeof(stApplyXNRRegTable) / sizeof(stApplyXNRRegTable[0]));

    return 0;
}

int HalIspApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_ee *dest = hal->isp_ee_cfg;
    volatile Infinity6c_reg_isp_yee00 *dest0 = hal->isp_yee00_cfg;
    volatile Infinity6c_reg_isp_yee01 *dest1 = hal->isp_yee01_cfg;
    volatile Infinity6c_reg_isp_yee02 *dest2 = hal->isp_yee02_cfg;
    Infinity6c_reg_isp_ee *src = &pIspShd->isp_ee_cfg;
    Infinity6c_reg_isp_yee00 *src0 = &pIspShd->isp_yee00_cfg;
    Infinity6c_reg_isp_yee01 *src1 = &pIspShd->isp_yee01_cfg;
    Infinity6c_reg_isp_yee02 *src2 = &pIspShdPerFrame->isp_yee02_cfg;

    {
        static IspRegIndexTableWM_t stApplyYeeShpRegTable[34] = {{0x28, 0xF}, {0x2A, 0xF0}, {0x2A, 0xF00}, {0x2A, 0xF000}, {0x2C, 0xF}, {0x2C, 0xF0}, {0x46, 0x7F}, {0x46, 0x7F00}, {0x48, 0x1FFF}, {0x4A, 0x3FF}, {0x4C, 0x3FF}, {0x4E, 0xFF}, {0x60, 0xFFF}, {0x62, 0xFFF}, {0x64, 0xFFF}, {0x66, 0xFFF}, {0x68, 0xFFF}, {0x6A, 0xFFF}, {0x6C, 0xFFF}, {0x6E, 0xFFF}, {0x70, 0xFFF}, {0x72, 0xFFF}, {0x74, 0xFFF}, {0x76, 0xFFF}, {0x78, 0xFFF}, {0x7A, 0xFFF}, {0x7C, 0xFFF}, {0x7E, 0xFFF}, {0x80, 0xFFF}, {0x82, 0xFFF}, {0, 2}, {0, 4}, {0, 8}, {0, 0x10}};

        IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyYeeShpRegTable, sizeof(stApplyYeeShpRegTable) / sizeof(stApplyYeeShpRegTable[0]));
        ISP_SHD_WRITE(dest, src, 0x20, 0x26);
        ISP_SHD_WRITE(dest, src, 0x2E, 0x44);
        ISP_SHD_WRITE(dest, src, 0x50, 0x52);
        ISP_SHD_WRITE(dest, src, 0x54, 0x5A);
    }
    {
        static IspRegIndexTableWM_t stApplyYee0RegTable[59] = {{0, 1}, {0, 2}, {0, 8}, {0, 4}, {0, 0x80}, {0, 0x10}, {0, 0x20}, {0, 0x300}, {2, 0x3F}, {2, 0x3F00}, {4, 0x3F}, {4, 0x3F00}, {6, 0x3F}, {6, 0x3F00}, {8, 0x3F}, {8, 0x3F00}, {0xA, 0x3F}, {0xA, 0x3F00}, {0xC, 0x3F}, {0xC, 0x3F00}, {0x96, 7}, {0x96, 0x70}, {0x96, 0x700}, {0x96, 0x7000}, {0x98, 7}, {0x98, 0x70}, {0x98, 0x700}, {0x98, 0x7000}, {0x9A, 7}, {0x9A, 0x70}, {0x9A, 0x700}, {0x9A, 0x7000}, {0x9C, 0x7F}, {0x9E, 0x7F}, {0xA0, 0x7F}, {0xA2, 0x7F}, {0x9C, 0x7F00}, {0x9E, 0x7F00}, {0xA0, 0x7F00}, {0xA2, 0x7F00}, {0xA4, 0x7F}, {0xA4, 0x7F00}, {0xA6, 0x7F}, {0xA6, 0x7F00}, {0xA8, 0x7F}, {0xA8, 0x7F00}, {0xAC, 0xF}, {0xB0, 0x3F}, {0xB0, 0x3F00}, {0xAA, 0x7F}, {0xAA, 0x7F00}, {0xAE, 0xF}, {0xB2, 0x3F}, {0xB2, 0x3F00}, {0xB4, 0x7F}, {0xB4, 0x7F00}, {0xB6, 0xF}, {0xB8, 0x3F}, {0xB8, 0x3F00}};

        IspRegIndexTableWM(hnd, (void *)dest0, (void *)src0, stApplyYee0RegTable, sizeof(stApplyYee0RegTable) / sizeof(stApplyYee0RegTable[0]));
        ISP_SHD_WRITE(dest0, src0, 0x20, 0x26);
        ISP_SHD_WRITE(dest0, src0, 0x28, 0x2E);
        ISP_SHD_WRITE(dest0, src0, 0x50, 0x5A);
        ISP_SHD_WRITE(dest0, src0, 0x30, 0x34);
        ISP_SHD_WRITE(dest0, src0, 0x38, 0x3E);
        ISP_SHD_WRITE(dest0, src0, 0x40, 0x46);
        ISP_SHD_WRITE(dest0, src0, 0x60, 0x6A);
        ISP_SHD_WRITE(dest0, src0, 0x48, 0x4C);
        ISP_SHD_WRITE(dest0, src0, 0x70, 0x76);
        ISP_SHD_WRITE(dest0, src0, 0x78, 0x7E);
        ISP_SHD_WRITE(dest0, src0, 0x80, 0x8A);
        ISP_SHD_WRITE(dest0, src0, 0x90, 0x94);
        ISP_SHD_WRITE(dest0, src0, 0xC0, 0xDE);
        ISP_SHD_WRITE(dest0, src0, 0xE0, 0xFE);
    }
    {
        static IspRegIndexTableWM_t stApplyYee1RegTable[16] = {{0, 0xFF}, {2, 0x1F00}, {4, 3}, {6, 0xFF}, {8, 0x1F00}, {0xA, 3}, {0xC, 0x1FF}, {0xE, 0x1FF}, {0x10, 0x1FF}, {0x12, 0x1FF}, {0x14, 0x1FF}, {0x16, 0x1FF}, {0x18, 0x1FF}, {0x1A, 0x1FF}, {0x1C, 0xF}, {0x6E, 0x1F00}};

        IspRegIndexTableWM(hnd, (void *)dest1, (void *)src1, stApplyYee1RegTable, sizeof(stApplyYee1RegTable) / sizeof(stApplyYee1RegTable[0]));
        ISP_SHD_WRITE(dest1, src1, 0x1E, 0x2E);
        ISP_SHD_WRITE(dest1, src1, 0x30, 0x3E);
        ISP_SHD_WRITE(dest1, src1, 0x40, 0x5E);
        ISP_SHD_WRITE(dest1, src1, 0x60, 0x68);
        ISP_SHD_WRITE(dest1, src1, 0x6C, 0x6E);
        ISP_SHD_WRITE(dest1, src1, 0x70, 0x74);
        ISP_SHD_WRITE(dest1, src1, 0x76, 0x7C);
        ISP_SHD_WRITE(dest1, src1, 0x80, 0x82);
        ISP_SHD_WRITE(dest1, src1, 0x84, 0x8A);
        ISP_SHD_WRITE(dest1, src1, 0x8C, 0x8E);
        ISP_SHD_WRITE(dest1, src1, 0x90, 0x96);
        ISP_SHD_WRITE(dest1, src1, 0x98, 0x9A);
        ISP_SHD_WRITE(dest1, src1, 0x9C, 0xA2);
        ISP_SHD_WRITE(dest1, src1, 0xC0, 0xC2);
        ISP_SHD_WRITE(dest1, src1, 0xC4, 0xD0);
        ISP_SHD_WRITE(dest1, src1, 0xD2, 0xDE);
        ISP_SHD_WRITE(dest1, src1, 0xE0, 0xE2);
        ISP_SHD_WRITE(dest1, src1, 0xE4, 0xF0);
        ISP_SHD_WRITE(dest1, src1, 0xF2, 0xFE);
    }
    {
        static IspRegIndexTableWM_t stApplyYee2RegTable[7] = {{0x14, 0x3FF}, {0x3C, 0x1FFF}, {0x3E, 0x1FFF}, {0x40, 0x7FF}, {0x42, 0x7FF}, {0xBC, 0xF}, {0xBC, 0xF0}};

        IspRegIndexTableWM(hnd, (void *)dest2, (void *)src2, stApplyYee2RegTable, sizeof(stApplyYee2RegTable) / sizeof(stApplyYee2RegTable[0]));
        ISP_SHD_WRITE(dest2, src2, 0x0, 0x8);
        ISP_SHD_WRITE(dest2, src2, 0xA, 0x12);
        ISP_SHD_WRITE(dest2, src2, 0x20, 0x28);
        ISP_SHD_WRITE(dest2, src2, 0x30, 0x38);
        ISP_SHD_WRITE(dest2, src2, 0x46, 0x48);
        ISP_SHD_WRITE(dest2, src2, 0x4A, 0x4E);
        ISP_SHD_WRITE(dest2, src2, 0x50, 0x52);
        ISP_SHD_WRITE(dest2, src2, 0x54, 0x60);
        ISP_SHD_WRITE(dest2, src2, 0x62, 0x6E);
        ISP_SHD_WRITE(dest2, src2, 0x70, 0x80);
        ISP_SHD_WRITE(dest2, src2, 0x82, 0x92);
        ISP_SHD_WRITE(dest2, src2, 0x94, 0x96);
        ISP_SHD_WRITE(dest2, src2, 0x98, 0x9A);
        ISP_SHD_WRITE(dest2, src2, 0x9C, 0xA2);
        ISP_SHD_WRITE(dest2, src2, 0xA4, 0xAA);
        ISP_SHD_WRITE(dest2, src2, 0xAC, 0xBA);
        ISP_SHD_WRITE(dest2, src2, 0xC0, 0xCE);
        ISP_SHD_WRITE(dest2, src2, 0xD0, 0xD6);
        ISP_SHD_WRITE(dest2, src2, 0xE0, 0xE6);
        ISP_SHD_WRITE(dest2, src2, 0xEC, 0xEE);
        ISP_SHD_WRITE(dest2, src2, 0xF0, 0xF6);
    }

    return 0;
}

int HalIspApplyYEE1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_ee *dest = hal->isp_ee_cfg;
    volatile Infinity6c_reg_isp_yee10 *dest0 = hal->isp_yee10_cfg;
    volatile Infinity6c_reg_isp_yee11 *dest1 = hal->isp_yee11_cfg;
    volatile Infinity6c_reg_isp_yee12 *dest2 = hal->isp_yee12_cfg;
    Infinity6c_reg_isp_ee *src = &pIspShd->isp_ee_cfg;
    Infinity6c_reg_isp_yee10 *src0 = &pIspShd->isp_yee10_cfg;
    Infinity6c_reg_isp_yee11 *src1 = &pIspShd->isp_yee11_cfg;
    Infinity6c_reg_isp_yee12 *src2 = &pIspShdPerFrame->isp_yee12_cfg;

    {
        static IspRegIndexTableWM_t stApplyYeeShpRegTable[14] = {{0xA8, 0xF}, {0xAA, 0xF0}, {0xAA, 0xF00}, {0xAA, 0xF000}, {0xAC, 0xF}, {0xAC, 0xF0}, {0xC6, 0x7F}, {0xC6, 0x7F00}, {0xC8, 0x1FFF}, {0xCA, 0x3FF}, {0xCC, 0x3FF}, {0x10, 2}, {0x10, 4}, {0x10, 8}};

        IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyYeeShpRegTable, sizeof(stApplyYeeShpRegTable) / sizeof(stApplyYeeShpRegTable[0]));
        ISP_SHD_WRITE(dest, src, 0xA0, 0xA6);
        ISP_SHD_WRITE(dest, src, 0xAE, 0xC4);
    }
    {
        static IspRegIndexTableWM_t stApplyYee0RegTable[18] = {{0, 1}, {0, 2}, {0, 8}, {0, 0x20}, {0, 0x10}, {0, 0x300}, {4, 0x3F00}, {8, 0x3F00}, {0x98, 0x700}, {0x98, 0x7000}, {0xA2, 0x7F}, {0xA2, 0x7F00}, {0xA8, 0x7F00}, {0xAC, 0xF}, {0xB0, 0x3F00}, {0xAA, 0x7F00}, {0xAE, 0xF}, {0xB2, 0x3F00}};

        IspRegIndexTableWM(hnd, (void *)dest0, (void *)src0, stApplyYee0RegTable, sizeof(stApplyYee0RegTable) / sizeof(stApplyYee0RegTable[0]));
        ISP_SHD_WRITE(dest0, src0, 0x30, 0x34);
        ISP_SHD_WRITE(dest0, src0, 0x48, 0x4C);
        ISP_SHD_WRITE(dest0, src0, 0xE0, 0xFE);
    }
    {
        static IspRegIndexTableWM_t stApplyYee1RegTable[7] = {{0, 0xFF}, {2, 0x1F00}, {4, 3}, {0x14, 0x1FF}, {0x16, 0x1FF}, {0x18, 0x1FF}, {0x1A, 0x1FF}};

        IspRegIndexTableWM(hnd, (void *)dest1, (void *)src1, stApplyYee1RegTable, sizeof(stApplyYee1RegTable) / sizeof(stApplyYee1RegTable[0]));
        ISP_SHD_WRITE(dest1, src1, 0x30, 0x3E);
        ISP_SHD_WRITE(dest1, src1, 0x40, 0x5E);
        ISP_SHD_WRITE(dest1, src1, 0x60, 0x68);
        ISP_SHD_WRITE(dest1, src1, 0x6C, 0x6E);
        ISP_SHD_WRITE(dest1, src1, 0x70, 0x74);
        ISP_SHD_WRITE(dest1, src1, 0x76, 0x7C);
        ISP_SHD_WRITE(dest1, src1, 0x98, 0x9A);
        ISP_SHD_WRITE(dest1, src1, 0x9C, 0xA2);
    }
    {
        static IspRegIndexTableWM_t stApplyYee2RegTable[5] = {{0x14, 0x3FF}, {0x3C, 0x1FFF}, {0x3E, 0x1FFF}, {0x40, 0x7FF}, {0x42, 0x7FF}};

        IspRegIndexTableWM(hnd, (void *)dest2, (void *)src2, stApplyYee2RegTable, sizeof(stApplyYee2RegTable) / sizeof(stApplyYee2RegTable[0]));
        ISP_SHD_WRITE(dest2, src2, 0x0, 0x8);
        ISP_SHD_WRITE(dest2, src2, 0xA, 0x12);
        ISP_SHD_WRITE(dest2, src2, 0x20, 0x28);
        ISP_SHD_WRITE(dest2, src2, 0x30, 0x38);
        ISP_SHD_WRITE(dest2, src2, 0x46, 0x48);
        ISP_SHD_WRITE(dest2, src2, 0x4A, 0x4E);
        ISP_SHD_WRITE(dest2, src2, 0x50, 0x52);
        ISP_SHD_WRITE(dest2, src2, 0x54, 0x60);
        ISP_SHD_WRITE(dest2, src2, 0x62, 0x6E);
        ISP_SHD_WRITE(dest2, src2, 0x70, 0x80);
        ISP_SHD_WRITE(dest2, src2, 0x82, 0x92);
        ISP_SHD_WRITE(dest2, src2, 0x94, 0x96);
        ISP_SHD_WRITE(dest2, src2, 0x98, 0x9A);
        ISP_SHD_WRITE(dest2, src2, 0x9C, 0xA2);
        ISP_SHD_WRITE(dest2, src2, 0xA4, 0xAA);
        ISP_SHD_WRITE(dest2, src2, 0xAC, 0xBA);
        ISP_SHD_WRITE(dest2, src2, 0xC0, 0xCE);
        ISP_SHD_WRITE(dest2, src2, 0xD0, 0xD6);
        ISP_SHD_WRITE(dest2, src2, 0xE0, 0xE6);
        ISP_SHD_WRITE(dest2, src2, 0xEC, 0xEE);
        ISP_SHD_WRITE(dest2, src2, 0xF0, 0xF6);
    }

    return 0;
}

int HalIspApplySIIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_shp *dest = hal->isp_shp_cfg;
    Infinity6c_reg_isp_shp *src = &pIspShd->isp_shp_cfg;
    static IspRegIndexTableWM_t stApplySiirRegTable[51] = {{0, 1}, {2, 1}, {2, 0x30}, {4, 0xFF}, {6, 0xFF}, {6, 0x3F00}, {8, 0xFF}, {0xA, 0xFF}, {0xA, 0x3F00}, {0xC, 0x7FF}, {0xE, 0xFF}, {0x10, 0x3F}, {0x12, 0x3F}, {0x14, 0x3F}, {0x16, 0x3F}, {0x18, 0x3F}, {0x1A, 0x3F}, {0x1C, 0x3F}, {0x1E, 0x3F}, {0x20, 0xFF}, {0x22, 0xFF}, {0x24, 0xFF}, {0x26, 0xFF}, {0x28, 0xFF}, {0x2A, 0xFF}, {0x2C, 0xFF}, {0x2E, 0xFF}, {0x30, 0xFF}, {0x32, 0xFF}, {0x34, 0xFF}, {0x36, 0xFF}, {0x38, 0xFF}, {0x3A, 0xFF}, {0x3C, 0xFF}, {0x3E, 0xFF}, {0x40, 0xFF}, {0x42, 0xFF}, {0x44, 0xFF}, {0x46, 0xFF}, {0x48, 0xFF}, {0x4A, 0xFF}, {0x4C, 0xFF}, {0x4E, 0xFF}, {0x50, 0xFF}, {0x52, 0xFF}, {0x54, 0xFF}, {0x56, 0xFF}, {0x58, 0xFF}, {0x5A, 0xFF}, {0x5C, 0xFF}, {0x5E, 0xFF}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplySiirRegTable, sizeof(stApplySiirRegTable) / sizeof(stApplySiirRegTable[0]));
    ISP_SHD_WRITE(dest, src, 0x60, 0x6E);
    ISP_SHD_WRITE(dest, src, 0x70, 0x7E);

    return 0;
}

int HalIspApplyPFC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_xnr_pfc *src = &pIspShd->isp_xnr_cfg;
    static IspRegIndexTableWM_t tApplyPFC_RegTable[73] = {{0x80, 1}, {0x80, 4}, {0x80, 8}, {0x80, 0x10}, {0x80, 2}, {0x88, 0x1F}, {0x88, 0x1F00}, {0x8A, 0x1F}, {0x8A, 0x1F00}, {0x8C, 0x1F}, {0x8C, 0x1F00}, {0x90, 0xFF}, {0x90, 0xFF00}, {0x92, 0xFF}, {0x92, 0xFF00}, {0x94, 0xFF}, {0x94, 0xFF00}, {0x96, 0xFF}, {0x96, 0xFF00}, {0x98, 0xFF}, {0x98, 0xFF00}, {0x9A, 0xFF}, {0x9A, 0xFF00}, {0x9C, 0xFF}, {0xA0, 0xF}, {0xA0, 0xF0}, {0xA0, 0xF00}, {0xA0, 0xF000}, {0xA2, 0xF}, {0xA2, 0xF0}, {0xA2, 0xF00}, {0xA4, 0xFF}, {0xA4, 0xFF00}, {0xA6, 0xFF}, {0xA6, 0xFF00}, {0xA8, 0xFF}, {0xA8, 0xFF00}, {0xAA, 0xFF}, {0xAA, 0xFF00}, {0xB0, 0xF}, {0xB0, 0xF0}, {0xB0, 0xF00}, {0xB0, 0xF000}, {0xB2, 0xF}, {0xB2, 0xF0}, {0xB2, 0xF00}, {0xB4, 0xFF}, {0xB4, 0xFF00}, {0xB6, 0xFF}, {0xB6, 0xFF00}, {0xB8, 0xFF}, {0xB8, 0xFF00}, {0xBA, 0xFF}, {0xBA, 0xFF00}, {0xC0, 0xF}, {0xC0, 0xF0}, {0xC0, 0xF000}, {0xC2, 0xF}, {0xC2, 0xF0}, {0xC2, 0xF00}, {0xC4, 0x7F}, {0xC4, 0x7F00}, {0xC6, 0x7F}, {0xC6, 0x7F00}, {0xC8, 0x7F}, {0xC8, 0x7F00}, {0xCA, 0x7F}, {0xCA, 0x7F00}, {0xD0, 7}, {0xD0, 0x7F00}, {0xD2, 0xFF}, {0xD4, 0x7F}, {0xD4, 0x7F00}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_xnr_cfg, (void *)src, tApplyPFC_RegTable, sizeof(tApplyPFC_RegTable) / sizeof(tApplyPFC_RegTable[0]));

    return 0;
}

int HalIspApplyLCE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDLC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyUVC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyIXC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyFCC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyACK(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyAdjUv(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static IspRegIndexTableWM_t stApplyADJUVRegTable[68] = {{0x40, 1}, {0x40, 0xC}, {0x40, 2}, {0x40, 0x10}, {0x40, 0x60}, {0x40, 0x80}, {0x42, 0xF}, {0x42, 0xF0}, {0x42, 0xF00}, {0x42, 0xF000}, {0x44, 0xF}, {0x44, 0xF0}, {0x44, 0xF00}, {0x44, 0xF000}, {0x46, 0xF}, {0x46, 0xF0}, {0x46, 0xF00}, {0x46, 0xF000}, {0x48, 0xF}, {0x48, 0xF0}, {0x48, 0xF00}, {0x48, 0xF000}, {0x4A, 0xF}, {0x4A, 0xF0}, {0x4A, 0xF00}, {0x4A, 0xF000}, {0x4C, 0xFF}, {0x4C, 0xFF00}, {0x4E, 0xFF}, {0x4E, 0xFF00}, {0x50, 0xFF}, {0x50, 0xFF00}, {0x52, 0xFF}, {0x52, 0xFF00}, {0x54, 0xFF}, {0x54, 0xFF00}, {0x56, 0xFF}, {0x56, 0xFF00}, {0x58, 0xFF}, {0x58, 0xFF00}, {0x5A, 0xFF}, {0x5A, 0xFF00}, {0x5C, 0xFF}, {0x5C, 0xFF00}, {0x5E, 0xFF}, {0x5E, 0xFF00}, {0x60, 0xFF}, {0x60, 0xFF00}, {0x62, 0xFF}, {0x62, 0xFF00}, {0x64, 0xFF}, {0x64, 0xFF00}, {0x66, 0xFF}, {0x66, 0xFF00}, {0x68, 0xFF}, {0x68, 0xFF00}, {0x6A, 0xFF}, {0x6A, 0xFF00}, {0x6C, 0xFF}, {0x6C, 0xFF00}, {0x6E, 0xFF}, {0x6E, 0xFF00}, {0x70, 0xFF}, {0x70, 0xFF00}, {0x72, 0xFF}, {0x72, 0xFF00}, {0x74, 0xFF}, {0x74, 0xFF00}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_yuv_cfg, (void *)src, stApplyADJUVRegTable, sizeof(stApplyADJUVRegTable) / sizeof(stApplyADJUVRegTable[0]));

    return 0;
}

int HalIspApplyMXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyYuvGama(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static IspRegIndexTableWM_t stApplyYUVGamaRegTable[6] = {{0x80, 1}, {0x80, 2}, {0x96, 1}, {0x98, 0x3FF}, {0x9A, 0x1FF}, {0x9C, 0x1FF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_yuv_cfg, (void *)src, stApplyYUVGamaRegTable, sizeof(stApplyYUVGamaRegTable) / sizeof(stApplyYUVGamaRegTable[0]));

    return 0;
}

int HalIspApplyYCUVM10(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static IspRegIndexTableWM_t stApplyYCUVM10RegTable[8] = {{0xC0, 1}, {0xC0, 2}, {0xC2, 0xFF}, {0xC4, 0x7F}, {0xC6, 0xFF}, {0xC8, 0xFF}, {0xCA, 0xFF}, {0xCC, 0xFF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_yuv_cfg, (void *)src, stApplyYCUVM10RegTable, sizeof(stApplyYCUVM10RegTable) / sizeof(stApplyYCUVM10RegTable[0]));

    return 0;
}

int HalIspApplyColorTrans(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static IspRegIndexTableWM_t stApplyColorTransRegTable[19] = {{0xD0, 1}, {0xD0, 2}, {0xD0, 0xC}, {0xD2, 0x3FF}, {0xD4, 0x3FF}, {0xD6, 0x3FF}, {0xD8, 0x3FF}, {0xDA, 0x3FF}, {0xDC, 0x3FF}, {0xDE, 0x3FF}, {0xE0, 0x3FF}, {0xE2, 0x3FF}, {0xE4, 0x7FF}, {0xE6, 0x7FF}, {0xE8, 0x7FF}, {0xEC, 0x3FF}, {0xEE, 0x3FF}, {0xF0, 0x3FF}, {0xF2, 0x3FF}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_yuv_cfg, (void *)src, stApplyColorTransRegTable, sizeof(stApplyColorTransRegTable) / sizeof(stApplyColorTransRegTable[0]));

    return 0;
}

int HalIspApplyGama16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_log *dest = hal->isp_log_cfg;
    Infinity6c_reg_isp_log *src = &pIspShdPerFrame->isp_log_cfg;
    static IspRegIndexTableWM_t stApplyGama16to12RegTable[1] = {{0, 1}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyGama16to12RegTable, sizeof(stApplyGama16to12RegTable) / sizeof(stApplyGama16to12RegTable[0]));
    ISP_SHD_WRITE(dest, src, 0x2, 0x1E);
    ISP_SHD_WRITE(dest, src, 0x20, 0x3C);
    ISP_SHD_WRITE(dest, src, 0x40, 0x5E);
    ISP_SHD_WRITE(dest, src, 0x60, 0x9C);
    ISP_SHD_WRITE(dest, src, 0x62, 0x9E);

    return 0;
}

int HalIspApplyGama12to16(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyBnr(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyGnr(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_isp_mlnr0 *dest = hal->isp_mlnr0_cfg;
    volatile Infinity6c_reg_isp_mlnr1 *dest1 = hal->isp_mlnr1_cfg;
    Infinity6c_reg_isp_mlnr0 *src = &pIspShdPerFrame->isp_mlnr0_cfg;
    Infinity6c_reg_isp_mlnr1 *src1 = &pIspShd->isp_mlnr1_cfg;
    static IspRegIndexTableWM_t stApplyMLNR0RegTable[42] = {{0, 1}, {0, 2}, {0, 4}, {0, 8}, {0, 0x30}, {0, 0x40}, {0, 0x80}, {0, 0x100}, {0, 0x200}, {0, 0x400}, {0, 0x800}, {0, 0x1000}, {0, 0x2000}, {0, 0x4000}, {2, 0xF}, {2, 0xF0}, {0x24, 0x1FF}, {0x26, 0x1FF}, {0x28, 0xF}, {0x1C, 0x7FF}, {0x1E, 0x7FF}, {0x20, 0x1FFF}, {0x22, 0x1FFF}, {0x60, 0xFF}, {0x60, 0xFF00}, {0x62, 0xFF}, {0x62, 0xFF00}, {0x64, 0xFF}, {0x64, 0xFF00}, {0x66, 0xFF}, {0x66, 0xFF00}, {0x98, 0x7F}, {0x98, 0x7F00}, {0x9A, 0x1FFF}, {0x9C, 0x3FF}, {0x9E, 0x3FF}, {0xA8, 0xF}, {0xA8, 0xF0}, {0xAA, 0x1F}, {0xD0, 0xFF}, {0xD0, 0xFF00}, {0xD2, 0xF}};

    IspRegIndexTableWM(hnd, (void *)dest, (void *)src, stApplyMLNR0RegTable, sizeof(stApplyMLNR0RegTable) / sizeof(stApplyMLNR0RegTable[0]));
    ISP_SHD_WRITE(dest, src, 0x4, 0x12);
    ISP_SHD_WRITE(dest, src, 0x14, 0x1A);
    ISP_SHD_WRITE(dest, src, 0x30, 0x3E);
    ISP_SHD_WRITE(dest, src, 0x40, 0x4E);
    ISP_SHD_WRITE(dest, src, 0x50, 0x5E);
    ISP_SHD_WRITE(dest, src, 0x68, 0x6E);
    ISP_SHD_WRITE(dest, src, 0x70, 0x7E);
    ISP_SHD_WRITE(dest, src, 0x80, 0x96);
    ISP_SHD_WRITE(dest, src, 0xA0, 0xA6);
    ISP_SHD_WRITE(dest, src, 0xAC, 0xAE);
    ISP_SHD_WRITE(dest, src, 0xB0, 0xBE);
    ISP_SHD_WRITE(dest, src, 0xC0, 0xCE);
    ISP_SHD_WRITE(dest, src, 0xD8, 0xDC);
    ISP_SHD_WRITE(dest, src, 0xE0, 0xEE);
    ISP_SHD_WRITE(dest, src, 0xF0, 0xF2);
    ISP_SHD_WRITE(dest1, src1, 0x0, 0x7A);
    ISP_SHD_WRITE(dest1, src1, 0x80, 0x86);

    return 0;
}

int HalIspApplyUVM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspApplyDS(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    IspHalHandle_t *hal = (IspHalHandle_t *)hnd;
    Infinity6c_reg_isp_ee *src = &pIspShd->isp_ee_cfg;
    static IspRegIndexTableWM_t stApplyDSRegTable[10] = {{0x10, 0x10}, {0xCE, 0x1FFF}, {0xD0, 0x1FFF}, {0xD2, 0x7FF}, {0xD4, 0x7FF}, {0xD6, 0xFFFF}, {0xD8, 0x3FF}, {0xDA, 0x3FF}, {0xDC, 0x3FF}, {0xDE, 0x1F}};

    IspRegIndexTableWM(hnd, (void *)hal->isp_ee_cfg, (void *)src, stApplyDSRegTable, sizeof(stApplyDSRegTable) / sizeof(stApplyDSRegTable[0]));

    return 0;
}

int HalIspApplyYCLPF(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    return 0;
}

int HalIspIqInitCfg(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    static const u32 u4DefaultH[130] = {0xFD369736, 0xFD369736, 0xFD379735, 0xFD379735, 0xFD389734, 0xFD389734, 0xFD399733, 0xFD399733, 0xFD3A9732, 0xFD3A9732, 0xFD3B9731, 0xFD3B9731, 0xFD3C9730, 0xFC3D9730, 0xFC3E972F, 0xFC3E972F, 0xFC3F972E, 0xFC3F972E, 0xFD3F972D, 0xFD3F972D, 0xFD3F972D, 0xFD40972C, 0xFD40972C, 0xFD42962B, 0xFD42962B, 0xFD43962A, 0xFD43962A, 0xFD449629, 0xFD449629, 0xFD459628, 0xFD459628, 0xFD459628, 0xFD469627, 0xFD479527, 0xFD489526, 0xFD489526, 0xFD499525, 0xFD499525, 0xFD499525, 0xFD4A9524, 0xFD4B9424, 0xFD4C9423, 0xFD4C9423, 0xFD4D9422, 0xFD4D9422, 0xFD4D9422, 0xFD4F9321, 0xFD4F9321, 0xFD509320, 0xFD509320, 0xFD509320, 0xFD51931F, 0xFD52921F, 0xFE52921E, 0xFE52921E, 0xFE52921E, 0xFE53921D, 0xFE54911D, 0xFE55911C, 0xFE55911C, 0xFE55911C, 0xFE57901B, 0xFE57901B, 0xFE57901B, 0xFE58901A, 0xFE598F1A, 0xFE5A8F19, 0xFE5A8F19, 0xFE5A8F19, 0xFF5B8E18, 0xFF5B8E18, 0xFF5B8E18, 0xFF5C8E17, 0xFF5D8D17, 0xFF5D8D17, 0xFF5E8D16, 0xFF5F8C16, 0xFF5F8C16, 0x5F8C15, 0x608B15, 0x608B15, 0x618B14, 0x618B14, 0x628A14, 0x638A13, 0x638A13, 0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26A850F, 0x26A850F, 0x26A850F, 0x26C840E, 0x26C840E, 0x26C840E, 0x26D830E, 0x36D830D, 0x36E820D, 0x36E820D, 0x36F820C, 0x46F810C, 0x46F810C, 0x470800C, 0x471800B, 0x471800B, 0x4727F0B, 0x4727F0B, 0x6727E0A, 0x5737E0A, 0x5747D0A, 0x5747D0A, 0x6747D09, 0x6757C09, 0x6757C09, 0x6767B09, 0x7767B08, 0x7777A08, 0x7777A08, 0x7777A08, 0x7787908, 0x7787908, 0};

    static const u32 u4DefaultV[130] = {0xFD369736, 0xFD369736, 0xFD379735, 0xFD379735, 0xFD389734, 0xFD389734, 0xFD399733, 0xFD399733, 0xFD3A9732, 0xFD3A9732, 0xFD3B9731, 0xFD3B9731, 0xFD3C9730, 0xFC3D9730, 0xFC3E972F, 0xFC3E972F, 0xFC3F972E, 0xFC3F972E, 0xFD3F972D, 0xFD3F972D, 0xFD3F972D, 0xFD40972C, 0xFD40972C, 0xFD42962B, 0xFD42962B, 0xFD43962A, 0xFD43962A, 0xFD449629, 0xFD449629, 0xFD459628, 0xFD459628, 0xFD459628, 0xFD469627, 0xFD479527, 0xFD489526, 0xFD489526, 0xFD499525, 0xFD499525, 0xFD499525, 0xFD4A9524, 0xFD4B9424, 0xFD4C9423, 0xFD4C9423, 0xFD4D9422, 0xFD4D9422, 0xFD4D9422, 0xFD4F9321, 0xFD4F9321, 0xFD509320, 0xFD509320, 0xFD509320, 0xFD51931F, 0xFD52921F, 0xFE52921E, 0xFE52921E, 0xFE52921E, 0xFE53921D, 0xFE54911D, 0xFE55911C, 0xFE55911C, 0xFE55911C, 0xFE57901B, 0xFE57901B, 0xFE57901B, 0xFE58901A, 0xFE598F1A, 0xFE5A8F19, 0xFE5A8F19, 0xFE5A8F19, 0xFF5B8E18, 0xFF5B8E18, 0xFF5B8E18, 0xFF5C8E17, 0xFF5D8D17, 0xFF5D8D17, 0xFF5E8D16, 0xFF5F8C16, 0xFF5F8C16, 0x5F8C15, 0x608B15, 0x608B15, 0x618B14, 0x618B14, 0x628A14, 0x638A13, 0x638A13, 0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26A850F, 0x26A850F, 0x26A850F, 0x26C840E, 0x26C840E, 0x26C840E, 0x26D830E, 0x36D830D, 0x36E820D, 0x36E820D, 0x36F820C, 0x46F810C, 0x46F810C, 0x470800C, 0x471800B, 0x471800B, 0x4727F0B, 0x4727F0B, 0x6727E0A, 0x5737E0A, 0x5747D0A, 0x5747D0A, 0x6747D09, 0x6757C09, 0x6757C09, 0x6767B09, 0x7767B08, 0x7777A08, 0x7777A08, 0x7777A08, 0x7787908, 0x7787908, 0};

    {
        u16 u16HvLoop;
        int i;

        for (u16HvLoop = 0; u16HvLoop < 4; u16HvLoop++)
        {
            handle->isp_alsc_cfg->reg_coef_buf_sel_v = u16HvLoop & 0x1;
            handle->isp_fpn_cfg->reg_fpn_df_buf_sel_v = u16HvLoop & 0x1;
            for (i = 0; i < 130; i++)
            {
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WD_1, ((u16HvLoop & 0x1) ? u4DefaultV[i] : u4DefaultH[i]) >> 16);
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WD, (u16HvLoop & 0x1) ? u4DefaultV[i] : u4DefaultH[i]);
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_ADR, i);
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WE, 1);

                ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_DF_BUF_WD_1, ((u16HvLoop & 0x1) ? u4DefaultV[i] : u4DefaultH[i]) >> 16);
                ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_DF_BUF_WD, (u16HvLoop & 0x1) ? u4DefaultV[i] : u4DefaultH[i]);
                ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_DF_BUF_ADR, i);
                ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_DF_BUF_WE, 1);
            }
            if (u16HvLoop & 0x1)
            {
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_RE, 0);
                ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_DF_BUF_RE, 0);
            }
        }
    }

    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EDGE_DIFFMIN_TH, 0x80);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEMIN_TH, 8);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEFIRST_FINALTH, 8);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEMIN_RATIO, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DPCM_STEPSIZE_EXPANSION, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DPCM_PMIN_LSB_UPDATE_EN, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_COMPRESS_EDGEFIRST_ENABLE, 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EG_PMIN_LSB_UPDATE_EN, 1);

    {
        static IspRegValueTableWM_t stIqInitCfgIsp8RegTable[24] = {{0x20, 1, 1}, {0x22, 1, 0}, {0x22, 0x10, 0}, {0x22, 0x100, 0}, {0x24, 1, 0}, {0x24, 0x10, 0}, {0x24, 0x100, 0}, {0x26, 1, 1}, {0x26, 0x10, 1}, {0x28, 1, 0}, {0x28, 0x10, 0}, {0x28, 0x100, 0}, {0x2A, 0x1FFF, 0x200}, {0x2C, 0x1FFF, 0x1E53}, {0x2E, 0x1FFF, 0x1FAD}, {0x30, 0x1FFF, 0x132}, {0x32, 0x1FFF, 0x259}, {0x34, 0x1FFF, 0x75}, {0x36, 0x1FFF, 0x1F53}, {0x38, 0x1FFF, 0x1EAD}, {0x3A, 0x1FFF, 0x200}, {0x40, 7, 1}, {0x42, 1, 1}, {0x44, 1, 1}};

        IspRegValueTableWM(hnd, (void *)handle->isp_pxl1_cfg, stIqInitCfgIsp8RegTable, sizeof(stIqInitCfgIsp8RegTable) / sizeof(stIqInitCfgIsp8RegTable[0]));
    }

    ISP_REG_WM(handle->isp_ee_cfg, EE_REG_C_FILTER, 1);
    ISP_REG_WM(handle->isp_ee_cfg, EE_REG_IPM_H_MIRROR, 1);
    handle->isp_ci_cfg->reg_demosaic_en = 1;
    handle->isp_yuv_cfg->reg_preoffset = 1;
    handle->isp_sta_cfg->reg_sta_sync_3t_dis = 0;

    return 0;
}

int HalIspApplyIspBypassMode(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_EN, 0);
    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_BYPASS, 1);
    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_EF_RATIO, 0x400);
    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_EF_BASE, 0);
    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_EFR_RATIO, 0x400);
    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_WDR_EFR_BASE, 0);
    HalIspWdrSetWdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_BIG, 0);
    HalIspWdrSetRdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_BIG, 0);
    HalIspWdrSetWdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_LY2, 0);
    HalIspWdrSetRdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_LY2, 0);
    HalIspWdrSetWdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_LY3, 0);
    HalIspWdrSetRdmaConfig(hnd, 0, 0, E_ISP_WDR_PIPE_LY3, 0);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC_EN, 0);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC0_EN, 0);
    ISP_REG_WM(handle->isp_gain1_cfg, GAIN1_REG_ISP_OBC1_EN, 0);
    ISP_REG_WM(handle->isp_lsc_cfg, LSC_REG_LSC_EN, 0);
    ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_EN_ALSC, 0);
    ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DPC_LIGHT_EN, 0);
    ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DPC_DARK_EN, 0);
    ISP_REG_WM(handle->isp_ct_spk_cfg, CT_SPK_REG_CI_ANTI_CT_EN, 0);
    ISP_REG_WM(handle->isp_log_cfg, LOG_REG_GAMMA16TO12_EN, 0);
    ISP_REG_WM(handle->isp_ct_spk_cfg, CT_SPK_REG_SPIKE_NR_EN, 0);
    ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DEFPIXEL_STILL_EN, 0);
    ISP_REG_WM(handle->isp_decomp_cfg, DECOMP_REG_DECOMP_EN, 0);
    ISP_REG_WM(handle->isp_fpn_cfg, FPN_REG_FPN_EN, 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_STR_C, 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_STR_Y, 0);
    ISP_REG_WM(handle->isp_ci_cfg, CI_REG_DEMOIRE_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_ISP_CC_CMC_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_HSY_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_HSY_HUE_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_HSY_SAT_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_HSY_LUMA_EN, 0);
    ISP_REG_WM(handle->isp_pxl1_cfg, PXL1_REG_ISP_GAMMA_12TO10_EN, 0);
    ISP_REG_WM(handle->isp_pxl1_cfg, PXL1_REG_YUV422IN_EN, 0);
    ISP_REG_WM(handle->isp_xnr_cfg, XNR_PFC_REG_XNR_EN, 0);
    ISP_REG_WM(handle->isp_xnr_cfg, XNR_PFC_REG_PFC_EN, 0);
    ISP_REG_WM(handle->isp_shp_cfg, SHP_REG_SIIR_EN, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_ADJ_UV_BY_Y_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_ADJ_UV_BY_S_OPT, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_YUV_GAMMA_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_YC10UVM10_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_MIX_EN, 0);
    ISP_REG_WM(handle->isp_yee00_cfg, YEE00_REG_YEE_EN, 0);
    ISP_REG_WM(handle->isp_yee10_cfg, YEE10_REG_YEE_EN, 0);

    return 0;
}

int HalIspDisableIqMotionMode(ISP_HAL_HANDLE hnd)
{

    return 0;
}

static inline void _HalIspIqWbPrePostGainCfg(ISP_HAL_HANDLE hnd, IqWbgCfg_t *wbg, u8 nPrePost, u8 nIsHdr)
{
    static IspRegIndexTableWM_t stIspIqWbPreGainCfgIsp1RegTable[9] = {{0x60, 2}, {0x62, 0x1FFF}, {0x64, 0xFFFF}, {0x68, 0x1FFF}, {0x6A, 0xFFFF}, {0x74, 0x1FFF}, {0x76, 0xFFFF}, {0x6E, 0x1FFF}, {0x70, 0xFFFF}};
    static IspRegIndexTableWM_t stIspIqWbPostGainCfgIsp6RegTable[9] = {{0x80, 2}, {0x82, 0x1FFF}, {0x84, 0xFFFF}, {0x88, 0x1FFF}, {0x8A, 0xFFFF}, {0x94, 0x1FFF}, {0x96, 0xFFFF}, {0x8E, 0x1FFF}, {0x90, 0xFFFF}};
    IspHalHandle_t *pIspHalHandle = (IspHalHandle_t *)hnd;
    void *pIspCfg = (void *)pIspHalHandle->isp_gain0_cfg;
    IspRegIndexTableWM_t *pIspRegIndexTableWM = nPrePost ? stIspIqWbPreGainCfgIsp1RegTable : stIspIqWbPostGainCfgIsp6RegTable;

    if (!nIsHdr)
    {
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[0].nOffsetReg, wbg->dither, pIspRegIndexTableWM[0].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[1].nOffsetReg, ISP_WBG_CLAMP(wbg->r_gain, 0x1FFF), pIspRegIndexTableWM[1].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[2].nOffsetReg, ISP_WBG_CLAMP(wbg->r_offset, 0x7FF), pIspRegIndexTableWM[2].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[3].nOffsetReg, ISP_WBG_CLAMP(wbg->gr_gain, 0x1FFF), pIspRegIndexTableWM[3].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[4].nOffsetReg, ISP_WBG_CLAMP(wbg->gr_offset, 0x7FF), pIspRegIndexTableWM[4].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[5].nOffsetReg, ISP_WBG_CLAMP(wbg->b_gain, 0x1FFF), pIspRegIndexTableWM[5].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[6].nOffsetReg, ISP_WBG_CLAMP(wbg->b_offset, 0x7FF), pIspRegIndexTableWM[6].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[7].nOffsetReg, ISP_WBG_CLAMP(wbg->gb_gain, 0x1FFF), pIspRegIndexTableWM[7].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[8].nOffsetReg, ISP_WBG_CLAMP(wbg->gb_offset, 0x7FF), pIspRegIndexTableWM[8].nMaskReg);
    }
    else
    {
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[0].nOffsetReg, wbg->dither, pIspRegIndexTableWM[0].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[1].nOffsetReg, 0x400, pIspRegIndexTableWM[1].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[2].nOffsetReg, 0, pIspRegIndexTableWM[2].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[3].nOffsetReg, 0x400, pIspRegIndexTableWM[3].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[4].nOffsetReg, 0, pIspRegIndexTableWM[4].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[5].nOffsetReg, 0x400, pIspRegIndexTableWM[5].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[6].nOffsetReg, 0, pIspRegIndexTableWM[6].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[7].nOffsetReg, 0x400, pIspRegIndexTableWM[7].nMaskReg);
        IspRegWM(hnd, pIspCfg, pIspRegIndexTableWM[8].nOffsetReg, 0, pIspRegIndexTableWM[8].nMaskReg);

        {
            void *pIspHdrCfg = (void *)pIspHalHandle->isp_hdr_cfg;

            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_LONG_WBG_GAIN_R, ISP_WBG_CLAMP(wbg->r_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_LONG_WBG_GAIN_GR, ISP_WBG_CLAMP(wbg->gr_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_LONG_WBG_GAIN_GB, ISP_WBG_CLAMP(wbg->gb_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_LONG_WBG_GAIN_B, ISP_WBG_CLAMP(wbg->b_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_SHORT_WBG_GAIN_R, ISP_WBG_CLAMP(wbg->r_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_SHORT_WBG_GAIN_GR, ISP_WBG_CLAMP(wbg->gr_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_SHORT_WBG_GAIN_GB, ISP_WBG_CLAMP(wbg->gb_gain, 0x3FFF));
            ISP_REG_WM(pIspHdrCfg, HDR_REG_HDR_SHORT_WBG_GAIN_B, ISP_WBG_CLAMP(wbg->b_gain, 0x3FFF));
        }
    }
}

int HalIspIqWbgCfg(ISP_HAL_HANDLE hnd, IqWbgCfg_t *wbg)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_PRE_WBG_EN, wbg->before_denoise);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_POST_WBG_EN, !wbg->before_denoise);
    _HalIspIqWbPrePostGainCfg(hnd, wbg, wbg->before_denoise, wbg->bWbgIsHdrMode);

    return 0;
}

int HalIspIqWbgLscAlscSrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource)
{

    return 0;
}

int HalIspIqInitCfgCameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_ci_cfg, CI_REG_DEMOSAIC_HBLANK, (u16Width / 15 > 10) ? u16Width / 15 : 10);

    return 0;
}
