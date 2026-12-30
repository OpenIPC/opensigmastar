#include "../pub/infinity6e_reg_isp_3dnr0.h"
#include "../pub/infinity6e_reg_isp_3dnr2.h"
#include "../pub/infinity6e_reg_isp_3dnr3.h"
#include "../pub/infinity6e_reg_isp_3dnr4.h"
#include "../pub/infinity6e_reg_isp_3dnr5.h"
#include "../pub/infinity6e_reg_isp_af.h"
#include "../pub/infinity6e_reg_isp_af1.h"
#include "../pub/infinity6e_reg_isp_alsc.h"
#include "../pub/infinity6e_reg_isp_bnr.h"
#include "../pub/infinity6e_reg_isp_bpfc.h"
#include "../pub/infinity6e_reg_isp_ci.h"
#include "../pub/infinity6e_reg_isp_ct_spk.h"
#include "../pub/infinity6e_reg_isp_decomp.h"
#include "../pub/infinity6e_reg_isp_dma_fbc.h"
#include "../pub/infinity6e_reg_isp_dma0.h"
#include "../pub/infinity6e_reg_isp_dma1.h"
#include "../pub/infinity6e_reg_isp_dma420.h"
#include "../pub/infinity6e_reg_isp_dpc.h"
#include "../pub/infinity6e_reg_isp_gain0.h"
#include "../pub/infinity6e_reg_isp_gain1.h"
#include "../pub/infinity6e_reg_isp_gnr0.h"
#include "../pub/infinity6e_reg_isp_gnr1.h"
#include "../pub/infinity6e_reg_isp_hdr.h"
#include "../pub/infinity6e_reg_isp_log.h"
#include "../pub/infinity6e_reg_isp_lsc.h"
#include "../pub/infinity6e_reg_isp_mload.h"
#include "../pub/infinity6e_reg_isp_pxl0.h"
#include "../pub/infinity6e_reg_isp_pxl1.h"
#include "../pub/infinity6e_reg_isp_rgbir.h"
#include "../pub/infinity6e_reg_isp_rot.h"
#include "../pub/infinity6e_reg_isp_shp.h"
#include "../pub/infinity6e_reg_isp_sta.h"
#include "../pub/infinity6e_reg_isp_wdr0.h"
#include "../pub/infinity6e_reg_isp_wdr1.h"
#include "../pub/infinity6e_reg_isp_yee0.h"
#include "../pub/infinity6e_reg_isp_yee1.h"
#include "../pub/infinity6e_reg_isp_yee2.h"
#include "../pub/infinity6e_reg_isp_yuv.h"
#include "../pub/infinity6e_reg_isp0.h"
#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../pub/hal_isp_shadow.h"
#include "../inc/hal_reg_rw.h"
#include "../../../drv/inc/isplog.h"

static int _HalIsp_RegW(ISP_HAL_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end);
int HalIsp_ApplyOBC_b(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyRGBIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGAMA16to16ISP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGAMAC2C_P1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalISP_ApplyShadow(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyWDR_LOC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_SetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIsp_GetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIsp_ApplyWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ReadWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage);
void _HalIsp_Apply3DNR_4_5_Bank(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIsp_Apply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIsp_Apply3DNR_NE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);
int HalIsp_ApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyHSV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyR2Y(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplySIIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyPFC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyADJ_UV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyMXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyYUV_GAMA(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyYCUVM10(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyCOLOR_TRANS(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGAMA16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyBNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyUVM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int ISP_IQ_Init_Cfg(ISP_HAL_HANDLE hnd);
int HalIsp_ApplyIspBypassMode(ISP_HAL_HANDLE hnd);
static void _ISP_IQ_WB_PrePostGain_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg, u8 nPrePost, u8 nIsHdr);
int ISP_IQ_WBG_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg);
int ISP_IQ_WBG_LSC_ALSC_SrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource);
int ISP_IQ_Init_Cfg_CameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);
int HalIsp_LoadBank(ISP_HAL_HANDLE hnd, volatile u16 *dest, volatile u16 *src);
int HalIsp_ReadBank(ISP_HAL_HANDLE hnd, volatile u16 *dest, volatile u16 *src);

#define ISP_REG_IDX(reg) {reg##_OFFSET, reg##_MASK}
#define ISP_REG_VAL(reg, val) {reg##_OFFSET, reg##_MASK, val}
#define ISP_REG_WM(base, reg, val) ISP_RegWM((void *)(base), reg##_OFFSET, (val), reg##_MASK)
#define WBG_CLIP(v, max) (((v) >= (max)) ? (max) : (v))

#define DNR0_REG_DIFFBLUR_EN_OFFSET                      0x06
#define DNR0_REG_DIFFBLUR_EN_MASK                        0x0010
#define DNR0_REG_RGBIR_MODE_OFFSET                       0x06
#define DNR0_REG_RGBIR_MODE_MASK                         0x0700
#define DNR0_REG_MOTION_INIT_OFFSET                      0x06
#define DNR0_REG_MOTION_INIT_MASK                        0xF000
#define DNR0_REG_1ST_FRAME_OFFSET                        0x08
#define DNR0_REG_1ST_FRAME_MASK                          0x0001
#define DNR0_REG_SAD_H_SEL_OFFSET                        0x0A
#define DNR0_REG_SAD_H_SEL_MASK                          0x0300
#define DNR0_REG_SW_DBG_EN_OFFSET                        0x0A
#define DNR0_REG_SW_DBG_EN_MASK                          0x8000
#define DNR0_REG_DIFF_BLUR_DF_OFST_OFFSET                0x0C
#define DNR0_REG_DIFF_BLUR_DF_OFST_MASK                  0x0FFF
#define DNR0_REG_DIFF_BLUR_DF_SFT_OFFSET                 0x0C
#define DNR0_REG_DIFF_BLUR_DF_SFT_MASK                   0x7000
#define DNR0_REG_NR_STR_OFFSET                           0x40
#define DNR0_REG_NR_STR_MASK                             0x007F
#define DNR0_REG_NR_STR_FIR_OFFSET                       0x40
#define DNR0_REG_NR_STR_FIR_MASK                         0x7F00
#define DNR0_REG_STICKY_SOLVER_EN_OFFSET                 0x42
#define DNR0_REG_STICKY_SOLVER_EN_MASK                   0x0001
#define DNR0_REG_STICKY_SOLVER_TH_OFFSET                 0x44
#define DNR0_REG_STICKY_SOLVER_TH_MASK                   0x0FFF
#define DNR0_REG_STICKY_SOLVER_EN_TH_OFFSET              0x46
#define DNR0_REG_STICKY_SOLVER_EN_TH_MASK                0x0FFF
#define DNR0_REG_NR_HISTMOV_EN_OFFSET                    0x60
#define DNR0_REG_NR_HISTMOV_EN_MASK                      0x0001
#define DNR0_REG_NR_HISTALPHA_M2S_OFFSET                 0x60
#define DNR0_REG_NR_HISTALPHA_M2S_MASK                   0x001E
#define DNR0_REG_NR_HISTALPHA_S2M_OFFSET                 0x60
#define DNR0_REG_NR_HISTALPHA_S2M_MASK                   0x01E0
#define DNR0_REG_NR_HISTW_LUT_M2S_00_OFFSET              0x62
#define DNR0_REG_NR_HISTW_LUT_M2S_00_MASK                0x001F
#define DNR0_REG_NR_HISTW_LUT_S2M_14_OFFSET              0x76
#define DNR0_REG_NR_HISTW_LUT_S2M_14_MASK                0x001F
#define DNR0_REG_HIST_MOT_MAP_SW_OFFSET                  0x78
#define DNR0_REG_HIST_MOT_MAP_SW_MASK                    0x0004
#define DNR0_REG_HIST_UPDATE_PERIOD_0_OFFSET             0x78
#define DNR0_REG_HIST_UPDATE_PERIOD_0_MASK               0x0380
#define DNR0_REG_HIST_UPDATE_PERIOD_1_OFFSET             0x78
#define DNR0_REG_HIST_UPDATE_PERIOD_1_MASK               0x1C00
#define DNR0_REG_HIST_UPDATE_PERIOD_2_OFFSET             0x78
#define DNR0_REG_HIST_UPDATE_PERIOD_2_MASK               0xE000
#define DNR0_REG_HIST_UPDATE_PERIOD_3_OFFSET             0x7A
#define DNR0_REG_HIST_UPDATE_PERIOD_3_MASK               0x0007
#define DNR0_REG_HIST_UPDATE_PERIOD_13_OFFSET            0x7E
#define DNR0_REG_HIST_UPDATE_PERIOD_13_MASK              0x0007
#define DNR0_REG_ALPHA_REFINE_ENABLE_OFFSET              0x88
#define DNR0_REG_ALPHA_REFINE_ENABLE_MASK                0x0001
#define DNR0_REG_AR_MOT_TH0_OFFSET                       0x8A
#define DNR0_REG_AR_MOT_TH0_MASK                         0x00FF
#define DNR0_REG_AR_MOT_TH1_OFFSET                       0x8A
#define DNR0_REG_AR_MOT_TH1_MASK                         0xFF00
#define DNR0_REG_AR_LUMA_TH0_OFFSET                      0x8C
#define DNR0_REG_AR_LUMA_TH0_MASK                        0x00FF
#define DNR0_REG_AR_LUMA_TH1_OFFSET                      0x8C
#define DNR0_REG_AR_LUMA_TH1_MASK                        0xFF00
#define DNR0_REG_AR_MOT_SLOPE_OFFSET                     0x8E
#define DNR0_REG_AR_MOT_SLOPE_MASK                       0x1FFF
#define DNR0_REG_AR_LUMA_SLOPE_OFFSET                    0x90
#define DNR0_REG_AR_LUMA_SLOPE_MASK                      0x1FFF
#define DNR0_REG_IIR_BLENDING_W0_OFFSET                  0xB4
#define DNR0_REG_IIR_BLENDING_W0_MASK                    0x001F
#define DNR0_REG_IIR_BLENDING_WB_W14_OFFSET              0xD2
#define DNR0_REG_IIR_BLENDING_WB_W14_MASK                0x001F
#define DNR0_REG_PR_EN_OFFSET                            0xE0
#define DNR0_REG_PR_EN_MASK                              0x0001
#define DNR0_REG_PR_PFC_DIFF_TH_OFFSET                   0xE2
#define DNR0_REG_PR_PFC_DIFF_TH_MASK                     0x0FFF
#define DNR0_REG_PR_MOT_TH0_OFFSET                       0xE4
#define DNR0_REG_PR_MOT_TH0_MASK                         0x00FF
#define DNR0_REG_PR_MOT_TH1_OFFSET                       0xE4
#define DNR0_REG_PR_MOT_TH1_MASK                         0xFF00
#define DNR0_REG_PR_MOT_SLOPE_OFFSET                     0xE6
#define DNR0_REG_PR_MOT_SLOPE_MASK                       0x1FFF
#define DNR0_REG_PR_CONTRAST_TH0_OFFSET                  0xE8
#define DNR0_REG_PR_CONTRAST_TH0_MASK                    0x000F
#define DNR0_REG_PR_CONTRAST_TH1_OFFSET                  0xE8
#define DNR0_REG_PR_CONTRAST_TH1_MASK                    0x00F0
#define DNR0_REG_PR_CONTRAST_SLOPE_OFFSET                0xEA
#define DNR0_REG_PR_CONTRAST_SLOPE_MASK                  0x01FF
#define DNR0_REG_PR_RATIO_CONF_0_OFFSET                  0xEC
#define DNR0_REG_PR_RATIO_CONF_0_MASK                    0x001F
#define DNR0_REG_PR_RATIO_CONF_1_OFFSET                  0xEC
#define DNR0_REG_PR_RATIO_CONF_1_MASK                    0x03E0
#define DNR0_REG_PR_RATIO_CONF_2_OFFSET                  0xEE
#define DNR0_REG_PR_RATIO_CONF_2_MASK                    0x001F
#define DNR0_REG_PR_RATIO_CONF_3_OFFSET                  0xEE
#define DNR0_REG_PR_RATIO_CONF_3_MASK                    0x03E0
#define DNR1_REG_NE_BLK_MEAN_LB_OFFSET                   0x00
#define DNR1_REG_NE_BLK_MEAN_LB_MASK                     0x001F
#define DNR1_REG_NE_BLK_MEAN_UB_OFFSET                   0x00
#define DNR1_REG_NE_BLK_MEAN_UB_MASK                     0xFF00
#define DNR1_REG_NE_BLK_SAD_DC_UB_OFFSET                 0x02
#define DNR1_REG_NE_BLK_SAD_DC_UB_MASK                   0x001F
#define DNR1_REG_NE_BLK_SAD_UB_OFFSET                    0x04
#define DNR1_REG_NE_BLK_SAD_UB_MASK                      0x0FFF
#define DNR1_REG_NE_BLK_SAD_MIN_LB_OFFSET                0x06
#define DNR1_REG_NE_BLK_SAD_MIN_LB_MASK                  0x003F
#define DNR1_REG_NE_NOISE_MEAN_TH_GAIN_OFFSET            0x08
#define DNR1_REG_NE_NOISE_MEAN_TH_GAIN_MASK              0x000F
#define DNR1_REG_NE_NOISE_STD_TH_GAIN_OFFSET             0x08
#define DNR1_REG_NE_NOISE_STD_TH_GAIN_MASK               0x0F00
#define DNR1_REG_NE_NOISE_MIN_R_0_OFFSET                 0x0A
#define DNR1_REG_NE_NOISE_MIN_R_0_MASK                   0x3FFF
#define DNR1_REG_NE_NOISE_MIN_R_11_OFFSET                0x20
#define DNR1_REG_NE_NOISE_MIN_R_11_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MIN_G_0_OFFSET                 0x34
#define DNR1_REG_NE_NOISE_MIN_G_0_MASK                   0x3FFF
#define DNR1_REG_NE_NOISE_MIN_G_11_OFFSET                0x4A
#define DNR1_REG_NE_NOISE_MIN_G_11_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MIN_B_0_OFFSET                 0x4C
#define DNR1_REG_NE_NOISE_MIN_B_0_MASK                   0x3FFF
#define DNR1_REG_NE_NOISE_MIN_B_11_OFFSET                0x62
#define DNR1_REG_NE_NOISE_MIN_B_11_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_R_0_OFFSET                0x64
#define DNR1_REG_NE_NOISE_MEAN_R_0_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_R_11_OFFSET               0x7A
#define DNR1_REG_NE_NOISE_MEAN_R_11_MASK                 0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_G_0_OFFSET                0x7C
#define DNR1_REG_NE_NOISE_MEAN_G_0_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_G_11_OFFSET               0x92
#define DNR1_REG_NE_NOISE_MEAN_G_11_MASK                 0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_B_0_OFFSET                0x94
#define DNR1_REG_NE_NOISE_MEAN_B_0_MASK                  0x3FFF
#define DNR1_REG_NE_NOISE_MEAN_B_11_OFFSET               0xAA
#define DNR1_REG_NE_NOISE_MEAN_B_11_MASK                 0x3FFF
#define DNR1_REG_NE_SEG_NUM_OFFSET                       0xAC
#define DNR1_REG_NE_SEG_NUM_MASK                         0x001F
#define DNR1_REG_NE_SEG_NODE_0_OFFSET                    0xAE
#define DNR1_REG_NE_SEG_NODE_0_MASK                      0x00FF
#define DNR1_REG_NE_SEG_NODE_10_OFFSET                   0xB8
#define DNR1_REG_NE_SEG_NODE_10_MASK                     0x00FF
#define DNR1_REG_PIX_SAMPLE_STEP_OFFSET                  0xE0
#define DNR1_REG_PIX_SAMPLE_STEP_MASK                    0x001F
#define DNR1_REG_LINE_SAMPLE_STEP_OFFSET                 0xE0
#define DNR1_REG_LINE_SAMPLE_STEP_MASK                   0x1F00
#define DNR1_REG_NE_INI_INDEX_OFFSET                     0xE2
#define DNR1_REG_NE_INI_INDEX_MASK                       0x01FF
#define DNR1_REG_NE_INDEX_MODE_OFFSET                    0xE2
#define DNR1_REG_NE_INDEX_MODE_MASK                      0x0200
#define DNR1_REG_SW_UPDATE_NE_INFO_MASK_OFFSET           0xE2
#define DNR1_REG_SW_UPDATE_NE_INFO_MASK_MASK             0x0400
#define DNR1_REG_NE_STATUS_CURRENT_INDEX_OFFSET          0xE4
#define DNR1_REG_NE_STATUS_CURRENT_INDEX_MASK            0x01FF
#define DNR1_REG_NE_FRAME_CNT_FREERUN_OFFSET             0xE4
#define DNR1_REG_NE_FRAME_CNT_FREERUN_MASK               0x7800
#define DNR1_REG_3DNR_NE_STATUS0_OFFSET                  0xE6
#define DNR1_REG_3DNR_NE_STATUS0_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS1_OFFSET                  0xE8
#define DNR1_REG_3DNR_NE_STATUS1_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS2_OFFSET                  0xEA
#define DNR1_REG_3DNR_NE_STATUS2_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS3_OFFSET                  0xEC
#define DNR1_REG_3DNR_NE_STATUS3_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS4_OFFSET                  0xEE
#define DNR1_REG_3DNR_NE_STATUS4_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS5_OFFSET                  0xF0
#define DNR1_REG_3DNR_NE_STATUS5_MASK                    0xFFFF
#define DNR1_REG_3DNR_NE_STATUS6_OFFSET                  0xF2
#define DNR1_REG_3DNR_NE_STATUS6_MASK                    0xFFFF
#define DNR2_REG_MOTION_TH_R_0_OFFSET                    0x00
#define DNR2_REG_MOTION_TH_R_0_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_1_OFFSET                    0x02
#define DNR2_REG_MOTION_TH_R_1_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_2_OFFSET                    0x04
#define DNR2_REG_MOTION_TH_R_2_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_3_OFFSET                    0x06
#define DNR2_REG_MOTION_TH_R_3_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_4_OFFSET                    0x08
#define DNR2_REG_MOTION_TH_R_4_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_5_OFFSET                    0x0A
#define DNR2_REG_MOTION_TH_R_5_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_6_OFFSET                    0x0C
#define DNR2_REG_MOTION_TH_R_6_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_7_OFFSET                    0x0E
#define DNR2_REG_MOTION_TH_R_7_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_8_OFFSET                    0x10
#define DNR2_REG_MOTION_TH_R_8_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_9_OFFSET                    0x12
#define DNR2_REG_MOTION_TH_R_9_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_R_10_OFFSET                   0x14
#define DNR2_REG_MOTION_TH_R_10_MASK                     0x3FFF
#define DNR2_REG_MOTION_TH_R_11_OFFSET                   0x16
#define DNR2_REG_MOTION_TH_R_11_MASK                     0x3FFF
#define DNR2_REG_MOTION_TH_G_0_OFFSET                    0x1A
#define DNR2_REG_MOTION_TH_G_0_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_1_OFFSET                    0x1C
#define DNR2_REG_MOTION_TH_G_1_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_2_OFFSET                    0x1E
#define DNR2_REG_MOTION_TH_G_2_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_3_OFFSET                    0x20
#define DNR2_REG_MOTION_TH_G_3_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_4_OFFSET                    0x22
#define DNR2_REG_MOTION_TH_G_4_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_5_OFFSET                    0x24
#define DNR2_REG_MOTION_TH_G_5_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_6_OFFSET                    0x26
#define DNR2_REG_MOTION_TH_G_6_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_7_OFFSET                    0x28
#define DNR2_REG_MOTION_TH_G_7_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_8_OFFSET                    0x2A
#define DNR2_REG_MOTION_TH_G_8_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_9_OFFSET                    0x2C
#define DNR2_REG_MOTION_TH_G_9_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_G_10_OFFSET                   0x2E
#define DNR2_REG_MOTION_TH_G_10_MASK                     0x3FFF
#define DNR2_REG_MOTION_TH_G_11_OFFSET                   0x30
#define DNR2_REG_MOTION_TH_G_11_MASK                     0x3FFF
#define DNR2_REG_MOTION_TH_B_0_OFFSET                    0x34
#define DNR2_REG_MOTION_TH_B_0_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_1_OFFSET                    0x36
#define DNR2_REG_MOTION_TH_B_1_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_2_OFFSET                    0x38
#define DNR2_REG_MOTION_TH_B_2_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_3_OFFSET                    0x3A
#define DNR2_REG_MOTION_TH_B_3_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_4_OFFSET                    0x3C
#define DNR2_REG_MOTION_TH_B_4_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_5_OFFSET                    0x3E
#define DNR2_REG_MOTION_TH_B_5_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_6_OFFSET                    0x40
#define DNR2_REG_MOTION_TH_B_6_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_7_OFFSET                    0x42
#define DNR2_REG_MOTION_TH_B_7_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_8_OFFSET                    0x44
#define DNR2_REG_MOTION_TH_B_8_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_9_OFFSET                    0x46
#define DNR2_REG_MOTION_TH_B_9_MASK                      0x3FFF
#define DNR2_REG_MOTION_TH_B_10_OFFSET                   0x48
#define DNR2_REG_MOTION_TH_B_10_MASK                     0x3FFF
#define DNR2_REG_MOTION_TH_B_11_OFFSET                   0x4A
#define DNR2_REG_MOTION_TH_B_11_MASK                     0x3FFF
#define DNR2_REG_MOTION_GAIN_R_0_OFFSET                  0x4E
#define DNR2_REG_MOTION_GAIN_R_0_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_1_OFFSET                  0x50
#define DNR2_REG_MOTION_GAIN_R_1_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_2_OFFSET                  0x52
#define DNR2_REG_MOTION_GAIN_R_2_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_3_OFFSET                  0x54
#define DNR2_REG_MOTION_GAIN_R_3_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_4_OFFSET                  0x56
#define DNR2_REG_MOTION_GAIN_R_4_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_5_OFFSET                  0x58
#define DNR2_REG_MOTION_GAIN_R_5_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_6_OFFSET                  0x5A
#define DNR2_REG_MOTION_GAIN_R_6_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_7_OFFSET                  0x5C
#define DNR2_REG_MOTION_GAIN_R_7_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_8_OFFSET                  0x5E
#define DNR2_REG_MOTION_GAIN_R_8_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_9_OFFSET                  0x60
#define DNR2_REG_MOTION_GAIN_R_9_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_R_10_OFFSET                 0x62
#define DNR2_REG_MOTION_GAIN_R_10_MASK                   0x1FFF
#define DNR2_REG_MOTION_GAIN_R_11_OFFSET                 0x64
#define DNR2_REG_MOTION_GAIN_R_11_MASK                   0x1FFF
#define DNR2_REG_MOTION_GAIN_G_0_OFFSET                  0x68
#define DNR2_REG_MOTION_GAIN_G_0_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_1_OFFSET                  0x6A
#define DNR2_REG_MOTION_GAIN_G_1_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_2_OFFSET                  0x6C
#define DNR2_REG_MOTION_GAIN_G_2_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_3_OFFSET                  0x6E
#define DNR2_REG_MOTION_GAIN_G_3_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_4_OFFSET                  0x70
#define DNR2_REG_MOTION_GAIN_G_4_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_5_OFFSET                  0x72
#define DNR2_REG_MOTION_GAIN_G_5_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_6_OFFSET                  0x74
#define DNR2_REG_MOTION_GAIN_G_6_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_7_OFFSET                  0x76
#define DNR2_REG_MOTION_GAIN_G_7_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_8_OFFSET                  0x78
#define DNR2_REG_MOTION_GAIN_G_8_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_9_OFFSET                  0x7A
#define DNR2_REG_MOTION_GAIN_G_9_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_G_10_OFFSET                 0x7C
#define DNR2_REG_MOTION_GAIN_G_10_MASK                   0x1FFF
#define DNR2_REG_MOTION_GAIN_G_11_OFFSET                 0x7E
#define DNR2_REG_MOTION_GAIN_G_11_MASK                   0x1FFF
#define DNR2_REG_MOTION_GAIN_B_0_OFFSET                  0x82
#define DNR2_REG_MOTION_GAIN_B_0_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_1_OFFSET                  0x84
#define DNR2_REG_MOTION_GAIN_B_1_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_2_OFFSET                  0x86
#define DNR2_REG_MOTION_GAIN_B_2_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_3_OFFSET                  0x88
#define DNR2_REG_MOTION_GAIN_B_3_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_4_OFFSET                  0x8A
#define DNR2_REG_MOTION_GAIN_B_4_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_5_OFFSET                  0x8C
#define DNR2_REG_MOTION_GAIN_B_5_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_6_OFFSET                  0x8E
#define DNR2_REG_MOTION_GAIN_B_6_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_7_OFFSET                  0x90
#define DNR2_REG_MOTION_GAIN_B_7_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_8_OFFSET                  0x92
#define DNR2_REG_MOTION_GAIN_B_8_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_9_OFFSET                  0x94
#define DNR2_REG_MOTION_GAIN_B_9_MASK                    0x1FFF
#define DNR2_REG_MOTION_GAIN_B_10_OFFSET                 0x96
#define DNR2_REG_MOTION_GAIN_B_10_MASK                   0x1FFF
#define DNR2_REG_MOTION_GAIN_B_11_OFFSET                 0x98
#define DNR2_REG_MOTION_GAIN_B_11_MASK                   0x1FFF
#define DNR2_REG_DNR_LUT_0_OFFSET                        0xA0
#define DNR2_REG_DNR_LUT_0_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_1_OFFSET                        0xA2
#define DNR2_REG_DNR_LUT_1_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_2_OFFSET                        0xA4
#define DNR2_REG_DNR_LUT_2_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_3_OFFSET                        0xA6
#define DNR2_REG_DNR_LUT_3_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_4_OFFSET                        0xA8
#define DNR2_REG_DNR_LUT_4_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_5_OFFSET                        0xAA
#define DNR2_REG_DNR_LUT_5_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_6_OFFSET                        0xAC
#define DNR2_REG_DNR_LUT_6_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_7_OFFSET                        0xAE
#define DNR2_REG_DNR_LUT_7_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_8_OFFSET                        0xB0
#define DNR2_REG_DNR_LUT_8_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_9_OFFSET                        0xB2
#define DNR2_REG_DNR_LUT_9_MASK                          0x0FFF
#define DNR2_REG_DNR_LUT_10_OFFSET                       0xB4
#define DNR2_REG_DNR_LUT_10_MASK                         0x0FFF
#define DNR2_REG_DNR_LUT_11_OFFSET                       0xB6
#define DNR2_REG_DNR_LUT_11_MASK                         0x0FFF
#define DNR2_REG_DNR_LUT_12_OFFSET                       0xB8
#define DNR2_REG_DNR_LUT_12_MASK                         0x0FFF
#define DNR2_REG_DNR_LUT_13_OFFSET                       0xBA
#define DNR2_REG_DNR_LUT_13_MASK                         0x0FFF
#define DNR2_REG_DNR_LUT_14_OFFSET                       0xBC
#define DNR2_REG_DNR_LUT_14_MASK                         0x0FFF
#define DNR2_REG_DNR_LUT_15_OFFSET                       0xBE
#define DNR2_REG_DNR_LUT_15_MASK                         0x0FFF
#define DNR2_REG_NPF_NODE_DIST_0_OFFSET                  0xC0
#define DNR2_REG_NPF_NODE_DIST_0_MASK                    0x000F
#define DNR2_REG_NPF_NODE_DIST_11_OFFSET                 0xE2
#define DNR2_REG_NPF_NODE_DIST_11_MASK                   0x000F
#define DNR3_REG_COMP_ENC_TRUN_RND_OFFSET                0x62
#define DNR3_REG_COMP_ENC_TRUN_RND_MASK                  0x0001
#define DNR3_REG_COMP_DE_TR_ROUND_MD_OFFSET              0x62
#define DNR3_REG_COMP_DE_TR_ROUND_MD_MASK                0x0002
#define DNR3_REG_COMP_DE_TR_ROUND_ZERO_OFFSET            0x62
#define DNR3_REG_COMP_DE_TR_ROUND_ZERO_MASK              0x0004
#define DNR3_REG_COMPRESS_EDGEFISRT_ENABLE_OFFSET        0x62
#define DNR3_REG_COMPRESS_EDGEFISRT_ENABLE_MASK          0x0008
#define DNR3_REG_DPCM_STEPSIZE_EXPANSION_EN_OFFSET       0x62
#define DNR3_REG_DPCM_STEPSIZE_EXPANSION_EN_MASK         0x0060
#define DNR3_REG_DPCM_PMIN_LSB_UPDATE_EN_OFFSET          0x62
#define DNR3_REG_DPCM_PMIN_LSB_UPDATE_EN_MASK            0x0080
#define DNR3_REG_DPCM_SWING_ROUNDER_EN_OFFSET            0x62
#define DNR3_REG_DPCM_SWING_ROUNDER_EN_MASK              0x0100
#define DNR3_REG_TR_EXT_EN_OFFSET                        0x62
#define DNR3_REG_TR_EXT_EN_MASK                          0x0200
#define DNR3_REG_AUTO_SWING_ROUNDER_EN_OFFSET            0x62
#define DNR3_REG_AUTO_SWING_ROUNDER_EN_MASK              0x4000
#define DNR3_REG_CURVE_MODE_EN_OFFSET                    0x62
#define DNR3_REG_CURVE_MODE_EN_MASK                      0x8000
#define DNR3_REG_COMPRESS_EDGEFISRT_FINALTH_OFFSET       0x64
#define DNR3_REG_COMPRESS_EDGEFISRT_FINALTH_MASK         0x0FFF
#define DNR3_REG_COMPRESS_EDGEMIN_TH_OFFSET              0x66
#define DNR3_REG_COMPRESS_EDGEMIN_TH_MASK                0x0FFF
#define DNR3_REG_COMPRESS_EDGEMIN_RATIO_OFFSET           0x68
#define DNR3_REG_COMPRESS_EDGEMIN_RATIO_MASK             0x00FF
#define DNR3_REG_EDGE_DIFFMIN_TH_OFFSET                  0x6A
#define DNR3_REG_EDGE_DIFFMIN_TH_MASK                    0x0FFF
#define DNR3_REG_MODE_EN0_OFFSET                         0x6C
#define DNR3_REG_MODE_EN0_MASK                           0x0001
#define DNR3_REG_MODE_EN1_OFFSET                         0x6C
#define DNR3_REG_MODE_EN1_MASK                           0x0002
#define DNR3_REG_MODE_EN2_OFFSET                         0x6C
#define DNR3_REG_MODE_EN2_MASK                           0x0004
#define DNR3_REG_MODE_EN3_OFFSET                         0x6C
#define DNR3_REG_MODE_EN3_MASK                           0x0008
#define DNR3_REG_MODE_EN4_OFFSET                         0x6C
#define DNR3_REG_MODE_EN4_MASK                           0x0010
#define DNR3_REG_MODE_EN5_OFFSET                         0x6C
#define DNR3_REG_MODE_EN5_MASK                           0x0020
#define DNR3_REG_MODE_EN6_OFFSET                         0x6C
#define DNR3_REG_MODE_EN6_MASK                           0x0040
#define DNR3_REG_MODE_EN7_OFFSET                         0x6C
#define DNR3_REG_MODE_EN7_MASK                           0x0080
#define DNR3_REG_MODE_EN8_OFFSET                         0x6C
#define DNR3_REG_MODE_EN8_MASK                           0x0100
#define DNR3_REG_MODE_EN9_OFFSET                         0x6C
#define DNR3_REG_MODE_EN9_MASK                           0x0200
#define DNR3_REG_MODE_EN10_OFFSET                        0x6C
#define DNR3_REG_MODE_EN10_MASK                          0x0400
#define DNR3_REG_TR_EXT_RB_OFFSET                        0x6C
#define DNR3_REG_TR_EXT_RB_MASK                          0x1000
#define DNR3_REG_MODE_DEFINITION0_OFFSET                 0x6E
#define DNR3_REG_MODE_DEFINITION0_MASK                   0x000F
#define DNR3_REG_MODE_DEFINITION1_OFFSET                 0x6E
#define DNR3_REG_MODE_DEFINITION1_MASK                   0x00F0
#define DNR3_REG_MODE_DEFINITION2_OFFSET                 0x6E
#define DNR3_REG_MODE_DEFINITION2_MASK                   0x0F00
#define DNR3_REG_MODE_DEFINITION3_OFFSET                 0x6E
#define DNR3_REG_MODE_DEFINITION3_MASK                   0xF000
#define DNR3_REG_MODE_DEFINITION4_OFFSET                 0x70
#define DNR3_REG_MODE_DEFINITION4_MASK                   0x000F
#define DNR3_REG_MODE_DEFINITION5_OFFSET                 0x70
#define DNR3_REG_MODE_DEFINITION5_MASK                   0x00F0
#define DNR3_REG_MODE_DEFINITION6_OFFSET                 0x70
#define DNR3_REG_MODE_DEFINITION6_MASK                   0x0F00
#define DNR3_REG_MODE_DEFINITION7_OFFSET                 0x70
#define DNR3_REG_MODE_DEFINITION7_MASK                   0xF000
#define DNR3_REG_MODE_DEFINITION8_OFFSET                 0x72
#define DNR3_REG_MODE_DEFINITION8_MASK                   0x000F
#define DNR3_REG_MODE_DEFINITION9_OFFSET                 0x72
#define DNR3_REG_MODE_DEFINITION9_MASK                   0x00F0
#define DNR3_REG_MODE_DEFINITION10_OFFSET                0x72
#define DNR3_REG_MODE_DEFINITION10_MASK                  0x0F00
#define DNR3_REG_COMP_LUT_OUT1_OFFSET                    0x90
#define DNR3_REG_COMP_LUT_OUT1_MASK                      0x00FF
#define DNR3_REG_UNCOM_LUT_SLOPE16_OFFSET                0xFE
#define DNR3_REG_UNCOM_LUT_SLOPE16_MASK                  0xFFFF
#define ALSC_REG_EN_ALSC_OFFSET                          0x80
#define ALSC_REG_EN_ALSC_MASK                            0x0001
#define ALSC_REG_ALSC_DITHER_EN_OFFSET                   0x80
#define ALSC_REG_ALSC_DITHER_EN_MASK                     0x0002
#define ALSC_REG_ALSC_PORTRAIT_EN_OFFSET                 0x80
#define ALSC_REG_ALSC_PORTRAIT_EN_MASK                   0x0004
#define ALSC_REG_ALSC_OFFSETX_OFFSET                     0x82
#define ALSC_REG_ALSC_OFFSETX_MASK                       0x0FFF
#define ALSC_REG_ALSC_OFFSETY_OFFSET                     0x84
#define ALSC_REG_ALSC_OFFSETY_MASK                       0x0FFF
#define ALSC_REG_ALSC_GTBL_WIDTH_M1_OFFSET               0x86
#define ALSC_REG_ALSC_GTBL_WIDTH_M1_MASK                 0x00FF
#define ALSC_REG_ALSC_GTBL_HEIGHT_M1_OFFSET              0x86
#define ALSC_REG_ALSC_GTBL_HEIGHT_M1_MASK                0xFF00
#define ALSC_REG_ALSC_GTBL_PITCH_OFFSET                  0x88
#define ALSC_REG_ALSC_GTBL_PITCH_MASK                    0x00FF
#define ALSC_REG_COEF_BUF_WD_OFFSET                      0x8A
#define ALSC_REG_COEF_BUF_WD_MASK                        0xFFFF
#define ALSC_REG_COEF_BUF_WD_1_OFFSET                    0x8C
#define ALSC_REG_COEF_BUF_WD_1_MASK                      0xFFFF
#define ALSC_REG_COEF_BUF_ADR_OFFSET                     0x8E
#define ALSC_REG_COEF_BUF_ADR_MASK                       0x00FF
#define ALSC_REG_COEF_BUF_SEL_V_OFFSET                   0x8E
#define ALSC_REG_COEF_BUF_SEL_V_MASK                     0x0100
#define ALSC_REG_COEF_BUF_WE_OFFSET                      0x8E
#define ALSC_REG_COEF_BUF_WE_MASK                        0x0200
#define ALSC_REG_COEF_BUF_RE_OFFSET                      0x8E
#define ALSC_REG_COEF_BUF_RE_MASK                        0x0400
#define ALSC_REG_ASYMLSC_SCALE_X_OFFSET                  0x94
#define ALSC_REG_ASYMLSC_SCALE_X_MASK                    0x0FFF
#define ALSC_REG_ASYMLSC_SCALE_Y_OFFSET                  0x96
#define ALSC_REG_ASYMLSC_SCALE_Y_MASK                    0x0FFF
#define ALSC_REG_ASYM_DEL_X_LUT_0_OFFSET                 0xA0
#define ALSC_REG_ASYM_DEL_X_LUT_0_MASK                   0x001F
#define ALSC_REG_ASYM_DEL_X_LUT_24_OFFSET                0xB8
#define ALSC_REG_ASYM_DEL_X_LUT_24_MASK                  0x001F
#define ALSC_REG_ASYM_DEL_Y_LUT_0_OFFSET                 0xC0
#define ALSC_REG_ASYM_DEL_Y_LUT_0_MASK                   0x001F
#define ALSC_REG_ASYM_DEL_Y_LUT_24_OFFSET                0xD8
#define ALSC_REG_ASYM_DEL_Y_LUT_24_MASK                  0x001F
#define BNR_REG_BNR_EN_OFFSET                            0x00
#define BNR_REG_BNR_EN_MASK                              0x0001
#define BNR_REG_BNR_SPF_DPC_EN_OFFSET                    0x02
#define BNR_REG_BNR_SPF_DPC_EN_MASK                      0x0001
#define BNR_REG_BNR_G_MIX_EN_OFFSET                      0x20
#define BNR_REG_BNR_G_MIX_EN_MASK                        0x0001
#define BNR_REG_BNR_G_KSIZE_SEL_OFFSET                   0x20
#define BNR_REG_BNR_G_KSIZE_SEL_MASK                     0x0002
#define BNR_REG_BNR_FILTER_STR_OFFSET                    0x22
#define BNR_REG_BNR_FILTER_STR_MASK                      0x003F
#define BNR_REG_BNR_WEI_X_OFFSET                         0x26
#define BNR_REG_BNR_WEI_X_MASK                           0x0007
#define BNR_REG_BNR_WEICNT_TH1_OFFSET                    0x28
#define BNR_REG_BNR_WEICNT_TH1_MASK                      0x00FF
#define BNR_REG_BNR_WEICNT_TH2_OFFSET                    0x28
#define BNR_REG_BNR_WEICNT_TH2_MASK                      0xFF00
#define BNR_REG_BNR_WEICNT_Y1_OFFSET                     0x2A
#define BNR_REG_BNR_WEICNT_Y1_MASK                       0x01FF
#define BNR_REG_BNR_WEICNT_Y2_OFFSET                     0x2C
#define BNR_REG_BNR_WEICNT_Y2_MASK                       0x01FF
#define BNR_REG_BNR_WEICNT_SLOPE_OFFSET                  0x2E
#define BNR_REG_BNR_WEICNT_SLOPE_MASK                    0xFFFF
#define BNR_REG_BNR_WEICNT_SLOPE_1_OFFSET                0x30
#define BNR_REG_BNR_WEICNT_SLOPE_1_MASK                  0x0001
#define BNR_REG_BNR_WEI_Y0_OFFSET                        0x40
#define BNR_REG_BNR_WEI_Y0_MASK                          0x001F
#define BNR_REG_BNR_WEI_Y30_OFFSET                       0x5E
#define BNR_REG_BNR_WEI_Y30_MASK                         0x001F
#define BPFC_REG_PFC_EN_OFFSET                           0x00
#define BPFC_REG_PFC_EN_MASK                             0x0001
#define BPFC_REG_INSRC_MODE_OFFSET                       0x00
#define BPFC_REG_INSRC_MODE_MASK                         0x0100
#define BPFC_REG_PFC_SAT_AMP_EN_OFFSET                   0x02
#define BPFC_REG_PFC_SAT_AMP_EN_MASK                     0x0001
#define BPFC_REG_PFC_DBG_EN_OFFSET                       0x02
#define BPFC_REG_PFC_DBG_EN_MASK                         0x0010
#define BPFC_REG_PFC_HBLANK_OFFSET                       0x04
#define BPFC_REG_PFC_HBLANK_MASK                         0xFFFF
#define BPFC_REG_PFC_OBC_R_OFFSET                        0x08
#define BPFC_REG_PFC_OBC_R_MASK                          0x0FFF
#define BPFC_REG_PFC_OBC_GR_OFFSET                       0x0A
#define BPFC_REG_PFC_OBC_GR_MASK                         0x0FFF
#define BPFC_REG_PFC_OBC_GB_OFFSET                       0x0C
#define BPFC_REG_PFC_OBC_GB_MASK                         0x0FFF
#define BPFC_REG_PFC_OBC_B_OFFSET                        0x0E
#define BPFC_REG_PFC_OBC_B_MASK                          0x0FFF
#define BPFC_REG_PFC_WBG_R_OFFSET                        0x10
#define BPFC_REG_PFC_WBG_R_MASK                          0x1FFF
#define BPFC_REG_PFC_WBG_GR_OFFSET                       0x12
#define BPFC_REG_PFC_WBG_GR_MASK                         0x1FFF
#define BPFC_REG_PFC_WBG_GB_OFFSET                       0x14
#define BPFC_REG_PFC_WBG_GB_MASK                         0x1FFF
#define BPFC_REG_PFC_WBG_B_OFFSET                        0x16
#define BPFC_REG_PFC_WBG_B_MASK                          0x1FFF
#define BPFC_REG_PFC_DIV_VAL_R_OFFSET                    0x18
#define BPFC_REG_PFC_DIV_VAL_R_MASK                      0x1FFF
#define BPFC_REG_PFC_DIV_VAL_GR_OFFSET                   0x1A
#define BPFC_REG_PFC_DIV_VAL_GR_MASK                     0x1FFF
#define BPFC_REG_PFC_DIV_VAL_GB_OFFSET                   0x1C
#define BPFC_REG_PFC_DIV_VAL_GB_MASK                     0x1FFF
#define BPFC_REG_PFC_DIV_VAL_B_OFFSET                    0x1E
#define BPFC_REG_PFC_DIV_VAL_B_MASK                      0x1FFF
#define BPFC_REG_PFC_SKIP_X_OFFSET                       0x20
#define BPFC_REG_PFC_SKIP_X_MASK                         0x0001
#define BPFC_REG_PFC_YTH_SAT_0_OFFSET                    0x24
#define BPFC_REG_PFC_YTH_SAT_0_MASK                      0x001F
#define BPFC_REG_PFC_YTH_SAT_1_OFFSET                    0x26
#define BPFC_REG_PFC_YTH_SAT_1_MASK                      0x001F
#define BPFC_REG_PFC_YTH_SAT_2_OFFSET                    0x28
#define BPFC_REG_PFC_YTH_SAT_2_MASK                      0x001F
#define BPFC_REG_PFC_YTH_ADD_0_OFFSET                    0x2C
#define BPFC_REG_PFC_YTH_ADD_0_MASK                      0x001F
#define BPFC_REG_PFC_YTH_ADD_1_OFFSET                    0x2E
#define BPFC_REG_PFC_YTH_ADD_1_MASK                      0x001F
#define BPFC_REG_PFC_YTH_ADD_2_OFFSET                    0x30
#define BPFC_REG_PFC_YTH_ADD_2_MASK                      0x001F
#define BPFC_REG_PFC_HUE_STR_0_OFFSET                    0x40
#define BPFC_REG_PFC_HUE_STR_0_MASK                      0x00FF
#define BPFC_REG_PFC_HUE_STR_1_OFFSET                    0x40
#define BPFC_REG_PFC_HUE_STR_1_MASK                      0xFF00
#define BPFC_REG_PFC_HUE_STR_2_OFFSET                    0x42
#define BPFC_REG_PFC_HUE_STR_2_MASK                      0x00FF
#define BPFC_REG_PFC_HUE_STR_3_OFFSET                    0x42
#define BPFC_REG_PFC_HUE_STR_3_MASK                      0xFF00
#define BPFC_REG_PFC_HUE_STR_4_OFFSET                    0x44
#define BPFC_REG_PFC_HUE_STR_4_MASK                      0x00FF
#define BPFC_REG_PFC_HUE_STR_5_OFFSET                    0x44
#define BPFC_REG_PFC_HUE_STR_5_MASK                      0xFF00
#define BPFC_REG_PFC_HUE_STR_6_OFFSET                    0x46
#define BPFC_REG_PFC_HUE_STR_6_MASK                      0x00FF
#define BPFC_REG_PFC_HUE_STR_7_OFFSET                    0x46
#define BPFC_REG_PFC_HUE_STR_7_MASK                      0xFF00
#define BPFC_REG_PFC_HUE_STR_8_OFFSET                    0x48
#define BPFC_REG_PFC_HUE_STR_8_MASK                      0x00FF
#define BPFC_REG_PFC_HUE_STR_9_OFFSET                    0x48
#define BPFC_REG_PFC_HUE_STR_9_MASK                      0xFF00
#define BPFC_REG_PFC_HUE_STR_10_OFFSET                   0x4A
#define BPFC_REG_PFC_HUE_STR_10_MASK                     0x00FF
#define BPFC_REG_PFC_HUE_STR_11_OFFSET                   0x4A
#define BPFC_REG_PFC_HUE_STR_11_MASK                     0xFF00
#define BPFC_REG_PFC_DY_SIGMA_X_0_OFFSET                 0x50
#define BPFC_REG_PFC_DY_SIGMA_X_0_MASK                   0x000F
#define BPFC_REG_PFC_DY_SIGMA_X_1_OFFSET                 0x50
#define BPFC_REG_PFC_DY_SIGMA_X_1_MASK                   0x00F0
#define BPFC_REG_PFC_DY_SIGMA_X_2_OFFSET                 0x50
#define BPFC_REG_PFC_DY_SIGMA_X_2_MASK                   0x0F00
#define BPFC_REG_PFC_DY_SIGMA_X_3_OFFSET                 0x50
#define BPFC_REG_PFC_DY_SIGMA_X_3_MASK                   0xF000
#define BPFC_REG_PFC_DY_SIGMA_X_4_OFFSET                 0x52
#define BPFC_REG_PFC_DY_SIGMA_X_4_MASK                   0x000F
#define BPFC_REG_PFC_DY_SIGMA_X_5_OFFSET                 0x52
#define BPFC_REG_PFC_DY_SIGMA_X_5_MASK                   0x00F0
#define BPFC_REG_PFC_DY_SIGMA_X_6_OFFSET                 0x52
#define BPFC_REG_PFC_DY_SIGMA_X_6_MASK                   0x0F00
#define BPFC_REG_PFC_DY_SIGMA_Y_W_0_OFFSET               0x54
#define BPFC_REG_PFC_DY_SIGMA_Y_W_0_MASK                 0x00FF
#define BPFC_REG_PFC_DY_SIGMA_Y_W_1_OFFSET               0x54
#define BPFC_REG_PFC_DY_SIGMA_Y_W_1_MASK                 0xFF00
#define BPFC_REG_PFC_DY_SIGMA_Y_W_2_OFFSET               0x56
#define BPFC_REG_PFC_DY_SIGMA_Y_W_2_MASK                 0x00FF
#define BPFC_REG_PFC_DY_SIGMA_Y_W_3_OFFSET               0x56
#define BPFC_REG_PFC_DY_SIGMA_Y_W_3_MASK                 0xFF00
#define BPFC_REG_PFC_DY_SIGMA_Y_W_4_OFFSET               0x58
#define BPFC_REG_PFC_DY_SIGMA_Y_W_4_MASK                 0x00FF
#define BPFC_REG_PFC_DY_SIGMA_Y_W_5_OFFSET               0x58
#define BPFC_REG_PFC_DY_SIGMA_Y_W_5_MASK                 0xFF00
#define BPFC_REG_PFC_DY_SIGMA_Y_W_6_OFFSET               0x5A
#define BPFC_REG_PFC_DY_SIGMA_Y_W_6_MASK                 0x00FF
#define BPFC_REG_PFC_DY_SIGMA_Y_W_7_OFFSET               0x5A
#define BPFC_REG_PFC_DY_SIGMA_Y_W_7_MASK                 0xFF00
#define BPFC_REG_GSAT_SWITCH_OFFSET                      0x60
#define BPFC_REG_GSAT_SWITCH_MASK                        0x0001
#define BPFC_REG_PFC_CNT_SIGMA_X_0_OFFSET                0x62
#define BPFC_REG_PFC_CNT_SIGMA_X_0_MASK                  0x000F
#define BPFC_REG_PFC_CNT_SIGMA_X_1_OFFSET                0x62
#define BPFC_REG_PFC_CNT_SIGMA_X_1_MASK                  0x00F0
#define BPFC_REG_PFC_CNT_SIGMA_X_2_OFFSET                0x62
#define BPFC_REG_PFC_CNT_SIGMA_X_2_MASK                  0x0F00
#define BPFC_REG_PFC_CNT_SIGMA_X_3_OFFSET                0x62
#define BPFC_REG_PFC_CNT_SIGMA_X_3_MASK                  0xF000
#define BPFC_REG_PFC_CNT_SIGMA_X_4_OFFSET                0x64
#define BPFC_REG_PFC_CNT_SIGMA_X_4_MASK                  0x000F
#define BPFC_REG_PFC_CNT_SIGMA_X_5_OFFSET                0x64
#define BPFC_REG_PFC_CNT_SIGMA_X_5_MASK                  0x00F0
#define BPFC_REG_PFC_CNT_SIGMA_X_6_OFFSET                0x64
#define BPFC_REG_PFC_CNT_SIGMA_X_6_MASK                  0x0F00
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_0_OFFSET              0x66
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_0_MASK                0x007F
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_1_OFFSET              0x66
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_1_MASK                0x7F00
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_2_OFFSET              0x68
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_2_MASK                0x007F
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_3_OFFSET              0x68
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_3_MASK                0x7F00
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_4_OFFSET              0x6A
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_4_MASK                0x007F
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_5_OFFSET              0x6A
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_5_MASK                0x7F00
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_6_OFFSET              0x6C
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_6_MASK                0x007F
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_7_OFFSET              0x6C
#define BPFC_REG_PFC_CNT_SIGMA_Y_W_7_MASK                0x7F00
#define BPFC_REG_PFC_CLIP_SHIFT_OFFSET                   0x74
#define BPFC_REG_PFC_CLIP_SHIFT_MASK                     0x0007
#define BPFC_REG_PFC_CLIP_OFFSET_OFFSET                  0x76
#define BPFC_REG_PFC_CLIP_OFFSET_MASK                    0x007F
#define BPFC_REG_PFC_GBL_STR_OFFSET                      0x78
#define BPFC_REG_PFC_GBL_STR_MASK                        0x00FF
#define BPFC_REG_PFC_U_STR_OFFSET                        0x7A
#define BPFC_REG_PFC_U_STR_MASK                          0x003F
#define BPFC_REG_PFC_V_STR_OFFSET                        0x7C
#define BPFC_REG_PFC_V_STR_MASK                          0x003F
#define BPFC_REG_PFC_G_SKIP_OFFSET                       0x7E
#define BPFC_REG_PFC_G_SKIP_MASK                         0x0001
#define CI_REG_DEMOSAIC_EN_OFFSET                        0x00
#define CI_REG_DEMOSAIC_EN_MASK                          0x0001
#define CI_REG_DEMOIRE_EN_OFFSET                         0x00
#define CI_REG_DEMOIRE_EN_MASK                           0x0010
#define CI_REG_HDTL_EN_OFFSET                            0x00
#define CI_REG_HDTL_EN_MASK                              0x0100
#define CI_REG_MDTL_EN_OFFSET                            0x00
#define CI_REG_MDTL_EN_MASK                              0x0200
#define CI_REG_SMOOTH_EN_OFFSET                          0x00
#define CI_REG_SMOOTH_EN_MASK                            0x0400
#define CI_REG_DBG_MODE_OFFSET                           0x00
#define CI_REG_DBG_MODE_MASK                             0x3000
#define CI_REG_DEMOSAIC_BYPASS_OFFSET                    0x00
#define CI_REG_DEMOSAIC_BYPASS_MASK                      0x8000
#define CI_REG_DEMOSAIC_HBLANK_OFFSET                    0x02
#define CI_REG_DEMOSAIC_HBLANK_MASK                      0xFFFF
#define CI_REG_DEMOSAIC_ALPHA_OFFSET                     0x04
#define CI_REG_DEMOSAIC_ALPHA_MASK                       0x003F
#define CI_REG_DEMOSAIC_ISO_TH_OFFSET                    0x06
#define CI_REG_DEMOSAIC_ISO_TH_MASK                      0x007F
#define CI_REG_DEMOSAIC_GRADIENT_THRESH_OFFSET           0x08
#define CI_REG_DEMOSAIC_GRADIENT_THRESH_MASK             0x003F
#define CI_REG_BYPASS_COLORCHECK_OFFSET                  0x0A
#define CI_REG_BYPASS_COLORCHECK_MASK                    0x0001
#define CI_REG_COLOR_OFT_OFFSET                          0x0A
#define CI_REG_COLOR_OFT_MASK                            0x3F00
#define CI_REG_COLOR_RATIO_OFFSET                        0x0C
#define CI_REG_COLOR_RATIO_MASK                          0x00FF
#define CI_REG_HDTL_GAIN_X0_OFFSET                       0x0E
#define CI_REG_HDTL_GAIN_X0_MASK                         0x0007
#define CI_REG_MDTL_GAIN_YP6_OFFSET                      0x34
#define CI_REG_MDTL_GAIN_YP6_MASK                        0x003F
#define CI_REG_SMOOTH_RANGE_OFFSET                       0x36
#define CI_REG_SMOOTH_RANGE_MASK                         0x0007
#define CI_REG_SMOOTH_STR_OFFSET                         0x38
#define CI_REG_SMOOTH_STR_MASK                           0x00FF
#define CI_REG_DEMOIRE_COLOR_SPACE_SEL_OFFSET            0x3A
#define CI_REG_DEMOIRE_COLOR_SPACE_SEL_MASK              0x0001
#define CI_REG_DEMOIRE_RBVAR_MODE_SEL_OFFSET             0x3A
#define CI_REG_DEMOIRE_RBVAR_MODE_SEL_MASK               0x0002
#define CI_REG_DEMOIRE_FD_MODE_SEL_OFFSET                0x3A
#define CI_REG_DEMOIRE_FD_MODE_SEL_MASK                  0x0004
#define CI_REG_DEMOIRE_PRESERVE_OFFSET                   0x3A
#define CI_REG_DEMOIRE_PRESERVE_MASK                     0x0070
#define CI_REG_DEMOIRE_COR_OFFSET                        0x3C
#define CI_REG_DEMOIRE_COR_MASK                          0x00FF
#define CI_REG_DEMOIRE_STR_OFFSET                        0x3E
#define CI_REG_DEMOIRE_STR_MASK                          0x001F
#define CI_REG_CDW_EDGE_PRESERVE_OFFSET                  0x40
#define CI_REG_CDW_EDGE_PRESERVE_MASK                    0x0007
#define CI_REG_CDW_COR_OFFSET                            0x42
#define CI_REG_CDW_COR_MASK                              0x00FF
#define CI_REG_CDW_STR_OFFSET                            0x44
#define CI_REG_CDW_STR_MASK                              0x001F
#define CI_REG_CDW_REMAP_X0_OFFSET                       0x46
#define CI_REG_CDW_REMAP_X0_MASK                         0x0007
#define CI_REG_CDW_REMAP_X1_OFFSET                       0x46
#define CI_REG_CDW_REMAP_X1_MASK                         0x0070
#define CI_REG_CDW_REMAP_X2_OFFSET                       0x46
#define CI_REG_CDW_REMAP_X2_MASK                         0x0700
#define CI_REG_CDW_REMAP_Y0_OFFSET                       0x48
#define CI_REG_CDW_REMAP_Y0_MASK                         0x00FF
#define CI_REG_CDW_REMAP_Y1_OFFSET                       0x48
#define CI_REG_CDW_REMAP_Y1_MASK                         0xFF00
#define CI_REG_CDW_REMAP_Y2_OFFSET                       0x4A
#define CI_REG_CDW_REMAP_Y2_MASK                         0x00FF
#define CT_SPK_REG_CI_ANTI_CT_EN_OFFSET                  0x00
#define CT_SPK_REG_CI_ANTI_CT_EN_MASK                    0x0001
#define CT_SPK_REG_CI_ANTI_CT_LPF_EN_OFFSET              0x00
#define CT_SPK_REG_CI_ANTI_CT_LPF_EN_MASK                0x0002
#define CT_SPK_REG_CI_ANTI_CT_Y_EN_OFFSET                0x00
#define CT_SPK_REG_CI_ANTI_CT_Y_EN_MASK                  0x0004
#define CT_SPK_REG_CI_ANTI_CT_TH_OFFSET                  0x08
#define CT_SPK_REG_CI_ANTI_CT_TH_MASK                    0x00FF
#define CT_SPK_REG_CI_ANTI_CT_SFT_OFFSET                 0x0A
#define CT_SPK_REG_CI_ANTI_CT_SFT_MASK                   0x00FF
#define CT_SPK_REG_CI_ANTI_CT_TH_OFFSET_OFFSET           0x0C
#define CT_SPK_REG_CI_ANTI_CT_TH_OFFSET_MASK             0x0FFF
#define CT_SPK_REG_CI_ANTI_CT_Y_SHIFT_OFFSET             0x0E
#define CT_SPK_REG_CI_ANTI_CT_Y_SHIFT_MASK               0x000F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT0_OFFSET              0x10
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT0_MASK                0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT1_OFFSET              0x10
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT1_MASK                0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT2_OFFSET              0x12
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT2_MASK                0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT3_OFFSET              0x12
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT3_MASK                0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT4_OFFSET              0x14
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT4_MASK                0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT5_OFFSET              0x14
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT5_MASK                0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT6_OFFSET              0x16
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT6_MASK                0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT7_OFFSET              0x16
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT7_MASK                0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT8_OFFSET              0x18
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT8_MASK                0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT9_OFFSET              0x18
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT9_MASK                0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT10_OFFSET             0x1A
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT10_MASK               0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT11_OFFSET             0x1A
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT11_MASK               0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT12_OFFSET             0x1C
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT12_MASK               0x007F
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT13_OFFSET             0x1C
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT13_MASK               0x7F00
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT14_OFFSET             0x1E
#define CT_SPK_REG_CI_ANTI_CT_Y_LUT14_MASK               0x007F
#define CT_SPK_REG_SPIKE_NR_EN_OFFSET                    0x40
#define CT_SPK_REG_SPIKE_NR_EN_MASK                      0x0001
#define CT_SPK_REG_SPIKE_Y_EN_OFFSET                     0x40
#define CT_SPK_REG_SPIKE_Y_EN_MASK                       0x0002
#define CT_SPK_REG_SPIKE_NR_COEF_OFFSET                  0x42
#define CT_SPK_REG_SPIKE_NR_COEF_MASK                    0x000F
#define CT_SPK_REG_P_THRD_OFFSET                         0x44
#define CT_SPK_REG_P_THRD_MASK                           0x03FF
#define CT_SPK_REG_P_THRD_1_OFFSET                       0x46
#define CT_SPK_REG_P_THRD_1_MASK                         0x001F
#define CT_SPK_REG_P_THRD_2_OFFSET                       0x48
#define CT_SPK_REG_P_THRD_2_MASK                         0x03FF
#define CT_SPK_REG_D_11_21_STEP_OFFSET                   0x4A
#define CT_SPK_REG_D_11_21_STEP_MASK                     0x0007
#define CT_SPK_REG_D_31_STEP_OFFSET                      0x4C
#define CT_SPK_REG_D_31_STEP_MASK                        0x0007
#define CT_SPK_REG_YP_22_STEP_OFFSET                     0x4E
#define CT_SPK_REG_YP_22_STEP_MASK                       0x0007
#define CT_SPK_REG_P_THRD_3_OFFSET                       0x50
#define CT_SPK_REG_P_THRD_3_MASK                         0x03FF
#define CT_SPK_REG_SPK_BLEND_IN0_OFFSET                  0x60
#define CT_SPK_REG_SPK_BLEND_IN0_MASK                    0x0FFF
#define CT_SPK_REG_SPK_BLEND_IN1_OFFSET                  0x62
#define CT_SPK_REG_SPK_BLEND_IN1_MASK                    0x0FFF
#define CT_SPK_REG_SPK_BLEND_IN2_OFFSET                  0x64
#define CT_SPK_REG_SPK_BLEND_IN2_MASK                    0x0FFF
#define CT_SPK_REG_SPK_BLEND_IN3_OFFSET                  0x66
#define CT_SPK_REG_SPK_BLEND_IN3_MASK                    0x0FFF
#define CT_SPK_REG_SPK_BLEND_IN4_OFFSET                  0x68
#define CT_SPK_REG_SPK_BLEND_IN4_MASK                    0x0FFF
#define CT_SPK_REG_SPK_BLEND_OUT0_OFFSET                 0x6A
#define CT_SPK_REG_SPK_BLEND_OUT0_MASK                   0x07FF
#define CT_SPK_REG_SPK_BLEND_OUT1_OFFSET                 0x6C
#define CT_SPK_REG_SPK_BLEND_OUT1_MASK                   0x07FF
#define CT_SPK_REG_SPK_BLEND_OUT2_OFFSET                 0x6E
#define CT_SPK_REG_SPK_BLEND_OUT2_MASK                   0x07FF
#define CT_SPK_REG_SPK_BLEND_OUT3_OFFSET                 0x70
#define CT_SPK_REG_SPK_BLEND_OUT3_MASK                   0x07FF
#define CT_SPK_REG_SPK_BLEND_OUT4_OFFSET                 0x72
#define CT_SPK_REG_SPK_BLEND_OUT4_MASK                   0x07FF
#define CT_SPK_REG_SPK_BLEND_SLOPE0_OFFSET               0x74
#define CT_SPK_REG_SPK_BLEND_SLOPE0_MASK                 0xFFFF
#define CT_SPK_REG_SPK_BLEND_SLOPE1_OFFSET               0x76
#define CT_SPK_REG_SPK_BLEND_SLOPE1_MASK                 0xFFFF
#define CT_SPK_REG_SPK_BLEND_SLOPE2_OFFSET               0x78
#define CT_SPK_REG_SPK_BLEND_SLOPE2_MASK                 0xFFFF
#define CT_SPK_REG_SPK_BLEND_SLOPE3_OFFSET               0x7A
#define CT_SPK_REG_SPK_BLEND_SLOPE3_MASK                 0xFFFF
#define CT_SPK_REG_SPK_BLEND_SLOPE4_OFFSET               0x7C
#define CT_SPK_REG_SPK_BLEND_SLOPE4_MASK                 0xFFFF
#define CT_SPK_REG_SPK_BLEND_SLOPE5_OFFSET               0x7E
#define CT_SPK_REG_SPK_BLEND_SLOPE5_MASK                 0xFFFF
#define CT_SPK_REG_SPK_SRCBASE_OFFSET                    0x80
#define CT_SPK_REG_SPK_SRCBASE_MASK                      0x000F
#define CT_SPK_REG_SPK_Y_LUT0_OFFSET                     0x82
#define CT_SPK_REG_SPK_Y_LUT0_MASK                       0x007F
#define CT_SPK_REG_SPK_Y_LUT1_OFFSET                     0x82
#define CT_SPK_REG_SPK_Y_LUT1_MASK                       0x7F00
#define CT_SPK_REG_SPK_Y_LUT2_OFFSET                     0x84
#define CT_SPK_REG_SPK_Y_LUT2_MASK                       0x007F
#define CT_SPK_REG_SPK_Y_LUT3_OFFSET                     0x84
#define CT_SPK_REG_SPK_Y_LUT3_MASK                       0x7F00
#define CT_SPK_REG_SPK_Y_LUT4_OFFSET                     0x86
#define CT_SPK_REG_SPK_Y_LUT4_MASK                       0x007F
#define CT_SPK_REG_SPK_Y_LUT5_OFFSET                     0x86
#define CT_SPK_REG_SPK_Y_LUT5_MASK                       0x7F00
#define CT_SPK_REG_SPK_Y_LUT6_OFFSET                     0x88
#define CT_SPK_REG_SPK_Y_LUT6_MASK                       0x007F
#define CT_SPK_REG_SPK_Y_LUT7_OFFSET                     0x88
#define CT_SPK_REG_SPK_Y_LUT7_MASK                       0x7F00
#define CT_SPK_REG_SPK_Y_LUT8_OFFSET                     0x8A
#define CT_SPK_REG_SPK_Y_LUT8_MASK                       0x007F
#define CT_SPK_REG_SPK_Y_LUT9_OFFSET                     0x8A
#define CT_SPK_REG_SPK_Y_LUT9_MASK                       0x7F00
#define CT_SPK_REG_SPK_Y_LUT10_OFFSET                    0x8C
#define CT_SPK_REG_SPK_Y_LUT10_MASK                      0x007F
#define CT_SPK_REG_SPK_Y_LUT11_OFFSET                    0x8C
#define CT_SPK_REG_SPK_Y_LUT11_MASK                      0x7F00
#define CT_SPK_REG_SPK_Y_LUT12_OFFSET                    0x8E
#define CT_SPK_REG_SPK_Y_LUT12_MASK                      0x007F
#define CT_SPK_REG_SPK_Y_LUT13_OFFSET                    0x8E
#define CT_SPK_REG_SPK_Y_LUT13_MASK                      0x7F00
#define CT_SPK_REG_SPK_Y_LUT14_OFFSET                    0x90
#define CT_SPK_REG_SPK_Y_LUT14_MASK                      0x007F
#define DECOMP_REG_DECOMP_EN_OFFSET                      0x00
#define DECOMP_REG_DECOMP_EN_MASK                        0x0001
#define DECOMP_REG_DECOMP_R0_F0_OFFSET                   0x02
#define DECOMP_REG_DECOMP_R0_F0_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R0_F1_OFFSET                   0x04
#define DECOMP_REG_DECOMP_R0_F1_MASK                     0x000F
#define DECOMP_REG_DECOMP_R0_F2_OFFSET                   0x06
#define DECOMP_REG_DECOMP_R0_F2_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R1_F0_OFFSET                   0x08
#define DECOMP_REG_DECOMP_R1_F0_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R1_F1_OFFSET                   0x0A
#define DECOMP_REG_DECOMP_R1_F1_MASK                     0x000F
#define DECOMP_REG_DECOMP_R1_F2_OFFSET                   0x0C
#define DECOMP_REG_DECOMP_R1_F2_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R2_F0_OFFSET                   0x0E
#define DECOMP_REG_DECOMP_R2_F0_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R2_F1_OFFSET                   0x10
#define DECOMP_REG_DECOMP_R2_F1_MASK                     0x000F
#define DECOMP_REG_DECOMP_R2_F2_OFFSET                   0x12
#define DECOMP_REG_DECOMP_R2_F2_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R3_F0_OFFSET                   0x14
#define DECOMP_REG_DECOMP_R3_F0_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_R3_F1_OFFSET                   0x16
#define DECOMP_REG_DECOMP_R3_F1_MASK                     0x000F
#define DECOMP_REG_DECOMP_R3_F2_OFFSET                   0x18
#define DECOMP_REG_DECOMP_R3_F2_MASK                     0xFFFF
#define DECOMP_REG_DECOMP_RANGE0_OFFSET                  0x1A
#define DECOMP_REG_DECOMP_RANGE0_MASK                    0xFFFF
#define DECOMP_REG_DECOMP_RANGE1_OFFSET                  0x1C
#define DECOMP_REG_DECOMP_RANGE1_MASK                    0xFFFF
#define DECOMP_REG_DECOMP_RANGE2_OFFSET                  0x1E
#define DECOMP_REG_DECOMP_RANGE2_MASK                    0xFFFF
#define DECOMP_REG_DECOMP_FORMAT_OFFSET                  0x20
#define DECOMP_REG_DECOMP_FORMAT_MASK                    0x0003
#define DPC_REG_DPC_EN_OFFSET                            0x00
#define DPC_REG_DPC_EN_MASK                              0x0001
#define DPC_REG_DPC_MODE_OFFSET                          0x00
#define DPC_REG_DPC_MODE_MASK                            0x0006
#define DPC_REG_DPC_EDGE_MODE_OFFSET                     0x00
#define DPC_REG_DPC_EDGE_MODE_MASK                       0x0010
#define DPC_REG_DPC_LIGHT_EN_OFFSET                      0x00
#define DPC_REG_DPC_LIGHT_EN_MASK                        0x0020
#define DPC_REG_DPC_DARK_EN_OFFSET                       0x00
#define DPC_REG_DPC_DARK_EN_MASK                         0x0040
#define DPC_REG_DPC_BLEND_EN_OFFSET                      0x00
#define DPC_REG_DPC_BLEND_EN_MASK                        0x0100
#define DPC_REG_DPC_TH_R_OFFSET                          0x02
#define DPC_REG_DPC_TH_R_MASK                            0x0FFF
#define DPC_REG_DPC_TH_GR_OFFSET                         0x04
#define DPC_REG_DPC_TH_GR_MASK                           0x0FFF
#define DPC_REG_DPC_TH_GB_OFFSET                         0x06
#define DPC_REG_DPC_TH_GB_MASK                           0x0FFF
#define DPC_REG_DPC_TH_B_OFFSET                          0x08
#define DPC_REG_DPC_TH_B_MASK                            0x0FFF
#define DPC_REG_DPC_CLUSTER_LR_EN_OFFSET                 0x0A
#define DPC_REG_DPC_CLUSTER_LR_EN_MASK                   0x0001
#define DPC_REG_DPC_CLUSTER_LGR_EN_OFFSET                0x0A
#define DPC_REG_DPC_CLUSTER_LGR_EN_MASK                  0x0002
#define DPC_REG_DPC_CLUSTER_LGB_EN_OFFSET                0x0A
#define DPC_REG_DPC_CLUSTER_LGB_EN_MASK                  0x0004
#define DPC_REG_DPC_CLUSTER_LB_EN_OFFSET                 0x0A
#define DPC_REG_DPC_CLUSTER_LB_EN_MASK                   0x0008
#define DPC_REG_DPC_CLUSTER_MODE_LOFF_OFFSET             0x0A
#define DPC_REG_DPC_CLUSTER_MODE_LOFF_MASK               0x0010
#define DPC_REG_DPC_CLUSTER_DR_EN_OFFSET                 0x0A
#define DPC_REG_DPC_CLUSTER_DR_EN_MASK                   0x0100
#define DPC_REG_DPC_CLUSTER_DGR_EN_OFFSET                0x0A
#define DPC_REG_DPC_CLUSTER_DGR_EN_MASK                  0x0200
#define DPC_REG_DPC_CLUSTER_DGB_EN_OFFSET                0x0A
#define DPC_REG_DPC_CLUSTER_DGB_EN_MASK                  0x0400
#define DPC_REG_DPC_CLUSTER_DB_EN_OFFSET                 0x0A
#define DPC_REG_DPC_CLUSTER_DB_EN_MASK                   0x0800
#define DPC_REG_DPC_CLUSTER_MODE_DOFF_OFFSET             0x0A
#define DPC_REG_DPC_CLUSTER_MODE_DOFF_MASK               0x1000
#define DPC_REG_DPC_NEI_SMOOTH_OFFSET                    0x10
#define DPC_REG_DPC_NEI_SMOOTH_MASK                      0x00FF
#define DPC_REG_DPC_NEI_DELTA_TH_OFFSET                  0x12
#define DPC_REG_DPC_NEI_DELTA_TH_MASK                    0x0FFF
#define DPC_REG_DPC_NEI_DELTA_SFT_X0_OFFSET              0x14
#define DPC_REG_DPC_NEI_DELTA_SFT_X0_MASK                0x000F
#define DPC_REG_DPC_NEI_DELTA_SFT_X1_OFFSET              0x14
#define DPC_REG_DPC_NEI_DELTA_SFT_X1_MASK                0x0F00
#define DPC_REG_DPC_NEI_DELTA_SFT_X2_OFFSET              0x16
#define DPC_REG_DPC_NEI_DELTA_SFT_X2_MASK                0x000F
#define DPC_REG_DPC_NEI_DELTA_SFT_X3_OFFSET              0x16
#define DPC_REG_DPC_NEI_DELTA_SFT_X3_MASK                0x0F00
#define DPC_REG_DPC_NEI_DELTA_SFT_X4_OFFSET              0x18
#define DPC_REG_DPC_NEI_DELTA_SFT_X4_MASK                0x000F
#define DPC_REG_DPC_NEI_DELTA_GAIN0_OFFSET               0x1A
#define DPC_REG_DPC_NEI_DELTA_GAIN0_MASK                 0x00FF
#define DPC_REG_DPC_NEI_DELTA_GAIN1_OFFSET               0x1A
#define DPC_REG_DPC_NEI_DELTA_GAIN1_MASK                 0xFF00
#define DPC_REG_DPC_NEI_DELTA_GAIN2_OFFSET               0x1C
#define DPC_REG_DPC_NEI_DELTA_GAIN2_MASK                 0x00FF
#define DPC_REG_DPC_NEI_DELTA_GAIN3_OFFSET               0x1C
#define DPC_REG_DPC_NEI_DELTA_GAIN3_MASK                 0xFF00
#define DPC_REG_DPC_NEI_DELTA_GAIN4_OFFSET               0x1E
#define DPC_REG_DPC_NEI_DELTA_GAIN4_MASK                 0x00FF
#define DPC_REG_DPC_NEI_DELTA_GAIN5_OFFSET               0x1E
#define DPC_REG_DPC_NEI_DELTA_GAIN5_MASK                 0xFF00
#define DPC_REG_DPC_COLOR_RATIO_LR_OFFSET                0x20
#define DPC_REG_DPC_COLOR_RATIO_LR_MASK                  0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_LGR_OFFSET               0x22
#define DPC_REG_DPC_COLOR_RATIO_LGR_MASK                 0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_LGB_OFFSET               0x24
#define DPC_REG_DPC_COLOR_RATIO_LGB_MASK                 0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_LB_OFFSET                0x26
#define DPC_REG_DPC_COLOR_RATIO_LB_MASK                  0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_LOFF_OFFSET              0x28
#define DPC_REG_DPC_COLOR_RATIO_LOFF_MASK                0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_DR_OFFSET                0x2A
#define DPC_REG_DPC_COLOR_RATIO_DR_MASK                  0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_DGR_OFFSET               0x2C
#define DPC_REG_DPC_COLOR_RATIO_DGR_MASK                 0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_DGB_OFFSET               0x2E
#define DPC_REG_DPC_COLOR_RATIO_DGB_MASK                 0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_DB_OFFSET                0x30
#define DPC_REG_DPC_COLOR_RATIO_DB_MASK                  0x0FFF
#define DPC_REG_DPC_COLOR_RATIO_DOFF_OFFSET              0x32
#define DPC_REG_DPC_COLOR_RATIO_DOFF_MASK                0x0FFF
#define DPC_REG_DPC_THR_LUT_IN0_OFFSET                   0x34
#define DPC_REG_DPC_THR_LUT_IN0_MASK                     0x0FFF
#define DPC_REG_DPC_THR_LUT_IN1_OFFSET                   0x36
#define DPC_REG_DPC_THR_LUT_IN1_MASK                     0x0FFF
#define DPC_REG_DPC_THR_LUT_IN2_OFFSET                   0x38
#define DPC_REG_DPC_THR_LUT_IN2_MASK                     0x0FFF
#define DPC_REG_DPC_THR_LUT_IN3_OFFSET                   0x3A
#define DPC_REG_DPC_THR_LUT_IN3_MASK                     0x0FFF
#define DPC_REG_DPC_THR_LUT_IN4_OFFSET                   0x3C
#define DPC_REG_DPC_THR_LUT_IN4_MASK                     0x0FFF
#define DPC_REG_DPC_THR_LUT_OUT0_OFFSET                  0x3E
#define DPC_REG_DPC_THR_LUT_OUT0_MASK                    0x07FF
#define DPC_REG_DPC_THR_LUT_OUT1_OFFSET                  0x40
#define DPC_REG_DPC_THR_LUT_OUT1_MASK                    0x07FF
#define DPC_REG_DPC_THR_LUT_OUT2_OFFSET                  0x42
#define DPC_REG_DPC_THR_LUT_OUT2_MASK                    0x07FF
#define DPC_REG_DPC_THR_LUT_OUT3_OFFSET                  0x44
#define DPC_REG_DPC_THR_LUT_OUT3_MASK                    0x07FF
#define DPC_REG_DPC_THR_LUT_OUT4_OFFSET                  0x46
#define DPC_REG_DPC_THR_LUT_OUT4_MASK                    0x07FF
#define DPC_REG_DPC_THR_LUT_SLOPE0_OFFSET                0x48
#define DPC_REG_DPC_THR_LUT_SLOPE0_MASK                  0xFFFF
#define DPC_REG_DPC_THR_LUT_SLOPE1_OFFSET                0x4A
#define DPC_REG_DPC_THR_LUT_SLOPE1_MASK                  0xFFFF
#define DPC_REG_DPC_THR_LUT_SLOPE2_OFFSET                0x4C
#define DPC_REG_DPC_THR_LUT_SLOPE2_MASK                  0xFFFF
#define DPC_REG_DPC_THR_LUT_SLOPE3_OFFSET                0x4E
#define DPC_REG_DPC_THR_LUT_SLOPE3_MASK                  0xFFFF
#define DPC_REG_DPC_THR_LUT_SLOPE4_OFFSET                0x50
#define DPC_REG_DPC_THR_LUT_SLOPE4_MASK                  0xFFFF
#define DPC_REG_DPC_THR_LUT_SLOPE5_OFFSET                0x52
#define DPC_REG_DPC_THR_LUT_SLOPE5_MASK                  0xFFFF
#define DPC_REG_DPC_Y_LUT_IN0_OFFSET                     0x54
#define DPC_REG_DPC_Y_LUT_IN0_MASK                       0x0FFF
#define DPC_REG_DPC_Y_LUT_IN1_OFFSET                     0x56
#define DPC_REG_DPC_Y_LUT_IN1_MASK                       0x0FFF
#define DPC_REG_DPC_Y_LUT_IN2_OFFSET                     0x58
#define DPC_REG_DPC_Y_LUT_IN2_MASK                       0x0FFF
#define DPC_REG_DPC_Y_LUT_IN3_OFFSET                     0x5A
#define DPC_REG_DPC_Y_LUT_IN3_MASK                       0x0FFF
#define DPC_REG_DPC_Y_LUT_IN4_OFFSET                     0x5C
#define DPC_REG_DPC_Y_LUT_IN4_MASK                       0x0FFF
#define DPC_REG_DPC_Y_LUT_OUT0_OFFSET                    0x5E
#define DPC_REG_DPC_Y_LUT_OUT0_MASK                      0x07FF
#define DPC_REG_DPC_Y_LUT_OUT1_OFFSET                    0x60
#define DPC_REG_DPC_Y_LUT_OUT1_MASK                      0x07FF
#define DPC_REG_DPC_Y_LUT_OUT2_OFFSET                    0x62
#define DPC_REG_DPC_Y_LUT_OUT2_MASK                      0x07FF
#define DPC_REG_DPC_Y_LUT_OUT3_OFFSET                    0x64
#define DPC_REG_DPC_Y_LUT_OUT3_MASK                      0x07FF
#define DPC_REG_DPC_Y_LUT_OUT4_OFFSET                    0x66
#define DPC_REG_DPC_Y_LUT_OUT4_MASK                      0x07FF
#define DPC_REG_DPC_Y_LUT_SLOPE0_OFFSET                  0x68
#define DPC_REG_DPC_Y_LUT_SLOPE0_MASK                    0xFFFF
#define DPC_REG_DPC_Y_LUT_SLOPE1_OFFSET                  0x6A
#define DPC_REG_DPC_Y_LUT_SLOPE1_MASK                    0xFFFF
#define DPC_REG_DPC_Y_LUT_SLOPE2_OFFSET                  0x6C
#define DPC_REG_DPC_Y_LUT_SLOPE2_MASK                    0xFFFF
#define DPC_REG_DPC_Y_LUT_SLOPE3_OFFSET                  0x6E
#define DPC_REG_DPC_Y_LUT_SLOPE3_MASK                    0xFFFF
#define DPC_REG_DPC_Y_LUT_SLOPE4_OFFSET                  0x70
#define DPC_REG_DPC_Y_LUT_SLOPE4_MASK                    0xFFFF
#define DPC_REG_DPC_Y_LUT_SLOPE5_OFFSET                  0x72
#define DPC_REG_DPC_Y_LUT_SLOPE5_MASK                    0xFFFF
#define DPC_REG_DPC_SORT_EN_OFFSET                       0xA0
#define DPC_REG_DPC_SORT_EN_MASK                         0x0001
#define DPC_REG_DPC_SORT_R_EN_OFFSET                     0xA0
#define DPC_REG_DPC_SORT_R_EN_MASK                       0x0002
#define DPC_REG_DPC_SORT_GR_EN_OFFSET                    0xA0
#define DPC_REG_DPC_SORT_GR_EN_MASK                      0x0004
#define DPC_REG_DPC_SORT_GB_EN_OFFSET                    0xA0
#define DPC_REG_DPC_SORT_GB_EN_MASK                      0x0008
#define DPC_REG_DPC_SORT_B_EN_OFFSET                     0xA0
#define DPC_REG_DPC_SORT_B_EN_MASK                       0x0010
#define DPC_REG_DPC_SORT_1X3_MODE_EN_OFFSET              0xA0
#define DPC_REG_DPC_SORT_1X3_MODE_EN_MASK                0x0020
#define DPC_REG_DPC_SORT_LUMTBL_X0_OFFSET                0xA2
#define DPC_REG_DPC_SORT_LUMTBL_X0_MASK                  0x000F
#define DPC_REG_DPC_SORT_LUMTBL_X1_OFFSET                0xA2
#define DPC_REG_DPC_SORT_LUMTBL_X1_MASK                  0x00F0
#define DPC_REG_DPC_SORT_LUMTBL_X2_OFFSET                0xA2
#define DPC_REG_DPC_SORT_LUMTBL_X2_MASK                  0x0F00
#define DPC_REG_DPC_SORT_LUMTBL_X3_OFFSET                0xA2
#define DPC_REG_DPC_SORT_LUMTBL_X3_MASK                  0xF000
#define DPC_REG_DPC_SORT_LUMTBL_X4_OFFSET                0xA4
#define DPC_REG_DPC_SORT_LUMTBL_X4_MASK                  0x000F
#define DPC_REG_DPC_SORT_LUMTBL_L0_OFFSET                0xA6
#define DPC_REG_DPC_SORT_LUMTBL_L0_MASK                  0x0FFF
#define DPC_REG_DPC_SORT_LUMTBL_L5_OFFSET                0xB0
#define DPC_REG_DPC_SORT_LUMTBL_L5_MASK                  0x0FFF
#define DPC_REG_DPC_SORT_LUMTBL_D0_OFFSET                0xB2
#define DPC_REG_DPC_SORT_LUMTBL_D0_MASK                  0x0FFF
#define DPC_REG_DPC_SORT_LUMTBL_D5_OFFSET                0xBC
#define DPC_REG_DPC_SORT_LUMTBL_D5_MASK                  0x0FFF
#define DPC_REG_DPC_SORT_LUMTBL_S0_OFFSET                0xBE
#define DPC_REG_DPC_SORT_LUMTBL_S0_MASK                  0x0FFF
#define DPC_REG_DPC_SORT_LUMTBL_S5_OFFSET                0xC8
#define DPC_REG_DPC_SORT_LUMTBL_S5_MASK                  0x0FFF
#define DPC_REG_DEFPIXEL_STILL_EN_OFFSET                 0xD4
#define DPC_REG_DEFPIXEL_STILL_EN_MASK                   0x0001
#define DPC_REG_DEF_PIX_NO_OFFSET                        0xD6
#define DPC_REG_DEF_PIX_NO_MASK                          0x07FF
#define DPC_REG_DEF_PIX_CROP_X_OFFSET                    0xD8
#define DPC_REG_DEF_PIX_CROP_X_MASK                      0x0FFF
#define DPC_REG_DEF_PIX_CROP_Y_OFFSET                    0xDA
#define DPC_REG_DEF_PIX_CROP_Y_MASK                      0x0FFF
#define DPC_REG_DEF_PIX_CROP_X_END_OFFSET                0xDC
#define DPC_REG_DEF_PIX_CROP_X_END_MASK                  0x0FFF
#define DPC_REG_DEF_PIX_CROP_Y_END_OFFSET                0xDE
#define DPC_REG_DEF_PIX_CROP_Y_END_MASK                  0x0FFF
#define GAIN0_REG_ISP_OBC0_EN_OFFSET                     0x00
#define GAIN0_REG_ISP_OBC0_EN_MASK                       0x0001
#define GAIN0_REG_ISP_OBC0_DITHER_EN_OFFSET              0x00
#define GAIN0_REG_ISP_OBC0_DITHER_EN_MASK                0x0002
#define GAIN0_REG_ISP_OBC0_R_OFST_OFFSET                 0x02
#define GAIN0_REG_ISP_OBC0_R_OFST_MASK                   0xFFFF
#define GAIN0_REG_ISP_OBC0_GR_OFST_OFFSET                0x04
#define GAIN0_REG_ISP_OBC0_GR_OFST_MASK                  0xFFFF
#define GAIN0_REG_ISP_OBC0_GB_OFST_OFFSET                0x06
#define GAIN0_REG_ISP_OBC0_GB_OFST_MASK                  0xFFFF
#define GAIN0_REG_ISP_OBC0_B_OFST_OFFSET                 0x08
#define GAIN0_REG_ISP_OBC0_B_OFST_MASK                   0xFFFF
#define GAIN0_REG_ISP_OBC0_R_GAIN_OFFSET                 0x0A
#define GAIN0_REG_ISP_OBC0_R_GAIN_MASK                   0x3FFF
#define GAIN0_REG_ISP_OBC0_GR_GAIN_OFFSET                0x0C
#define GAIN0_REG_ISP_OBC0_GR_GAIN_MASK                  0x3FFF
#define GAIN0_REG_ISP_OBC0_GB_GAIN_OFFSET                0x0E
#define GAIN0_REG_ISP_OBC0_GB_GAIN_MASK                  0x3FFF
#define GAIN0_REG_ISP_OBC0_B_GAIN_OFFSET                 0x10
#define GAIN0_REG_ISP_OBC0_B_GAIN_MASK                   0x3FFF
#define GAIN0_REG_ISP_PRE_WBG_EN_OFFSET                  0x60
#define GAIN0_REG_ISP_PRE_WBG_EN_MASK                    0x0001
#define GAIN0_REG_ISP_PRE_WBG_DITH_EN_OFFSET             0x60
#define GAIN0_REG_ISP_PRE_WBG_DITH_EN_MASK               0x0002
#define GAIN0_REG_ISP_PRE_WBG_R_GAIN_OFFSET              0x62
#define GAIN0_REG_ISP_PRE_WBG_R_GAIN_MASK                0x1FFF
#define GAIN0_REG_ISP_PRE_WBG_R_OFFSET_OFFSET            0x64
#define GAIN0_REG_ISP_PRE_WBG_R_OFFSET_MASK              0xFFFF
#define GAIN0_REG_ISP_PRE_WBG_GR_GAIN_OFFSET             0x68
#define GAIN0_REG_ISP_PRE_WBG_GR_GAIN_MASK               0x1FFF
#define GAIN0_REG_ISP_PRE_WBG_GR_OFFSET_OFFSET           0x6A
#define GAIN0_REG_ISP_PRE_WBG_GR_OFFSET_MASK             0xFFFF
#define GAIN0_REG_ISP_PRE_WBG_GB_GAIN_OFFSET             0x6E
#define GAIN0_REG_ISP_PRE_WBG_GB_GAIN_MASK               0x1FFF
#define GAIN0_REG_ISP_PRE_WBG_GB_OFFSET_OFFSET           0x70
#define GAIN0_REG_ISP_PRE_WBG_GB_OFFSET_MASK             0xFFFF
#define GAIN0_REG_ISP_PRE_WBG_B_GAIN_OFFSET              0x74
#define GAIN0_REG_ISP_PRE_WBG_B_GAIN_MASK                0x1FFF
#define GAIN0_REG_ISP_PRE_WBG_B_OFFSET_OFFSET            0x76
#define GAIN0_REG_ISP_PRE_WBG_B_OFFSET_MASK              0xFFFF
#define GAIN0_REG_ISP_POST_WBG_EN_OFFSET                 0x80
#define GAIN0_REG_ISP_POST_WBG_EN_MASK                   0x0001
#define GAIN0_REG_ISP_POST_WBG_DITH_EN_OFFSET            0x80
#define GAIN0_REG_ISP_POST_WBG_DITH_EN_MASK              0x0002
#define GAIN0_REG_ISP_POST_WBG_R_GAIN_OFFSET             0x82
#define GAIN0_REG_ISP_POST_WBG_R_GAIN_MASK               0x1FFF
#define GAIN0_REG_ISP_POST_WBG_R_OFFSET_OFFSET           0x84
#define GAIN0_REG_ISP_POST_WBG_R_OFFSET_MASK             0xFFFF
#define GAIN0_REG_ISP_POST_WBG_GR_GAIN_OFFSET            0x88
#define GAIN0_REG_ISP_POST_WBG_GR_GAIN_MASK              0x1FFF
#define GAIN0_REG_ISP_POST_WBG_GR_OFFSET_OFFSET          0x8A
#define GAIN0_REG_ISP_POST_WBG_GR_OFFSET_MASK            0xFFFF
#define GAIN0_REG_ISP_POST_WBG_GB_GAIN_OFFSET            0x8E
#define GAIN0_REG_ISP_POST_WBG_GB_GAIN_MASK              0x1FFF
#define GAIN0_REG_ISP_POST_WBG_GB_OFFSET_OFFSET          0x90
#define GAIN0_REG_ISP_POST_WBG_GB_OFFSET_MASK            0xFFFF
#define GAIN0_REG_ISP_POST_WBG_B_GAIN_OFFSET             0x94
#define GAIN0_REG_ISP_POST_WBG_B_GAIN_MASK               0x1FFF
#define GAIN0_REG_ISP_POST_WBG_B_OFFSET_OFFSET           0x96
#define GAIN0_REG_ISP_POST_WBG_B_OFFSET_MASK             0xFFFF
#define GAIN0_REG_ISP_OBC_EN_OFFSET                      0xA0
#define GAIN0_REG_ISP_OBC_EN_MASK                        0x0001
#define GAIN0_REG_ISP_OBC_DITHER_EN_OFFSET               0xA0
#define GAIN0_REG_ISP_OBC_DITHER_EN_MASK                 0x0002
#define GAIN0_REG_ISP_OBC_R_OFST_OFFSET                  0xA2
#define GAIN0_REG_ISP_OBC_R_OFST_MASK                    0xFFFF
#define GAIN0_REG_ISP_OBC_GR_OFST_OFFSET                 0xA4
#define GAIN0_REG_ISP_OBC_GR_OFST_MASK                   0xFFFF
#define GAIN0_REG_ISP_OBC_GB_OFST_OFFSET                 0xA6
#define GAIN0_REG_ISP_OBC_GB_OFST_MASK                   0xFFFF
#define GAIN0_REG_ISP_OBC_B_OFST_OFFSET                  0xA8
#define GAIN0_REG_ISP_OBC_B_OFST_MASK                    0xFFFF
#define GAIN0_REG_ISP_OBC_R_GAIN_OFFSET                  0xAA
#define GAIN0_REG_ISP_OBC_R_GAIN_MASK                    0x3FFF
#define GAIN0_REG_ISP_OBC_GR_GAIN_OFFSET                 0xAC
#define GAIN0_REG_ISP_OBC_GR_GAIN_MASK                   0x3FFF
#define GAIN0_REG_ISP_OBC_GB_GAIN_OFFSET                 0xAE
#define GAIN0_REG_ISP_OBC_GB_GAIN_MASK                   0x3FFF
#define GAIN0_REG_ISP_OBC_B_GAIN_OFFSET                  0xB0
#define GAIN0_REG_ISP_OBC_B_GAIN_MASK                    0x3FFF
#define GAIN1_REG_ISP_OBC1_EN_OFFSET                     0x00
#define GAIN1_REG_ISP_OBC1_EN_MASK                       0x0001
#define GAIN1_REG_ISP_OBC1_DITHER_EN_OFFSET              0x00
#define GAIN1_REG_ISP_OBC1_DITHER_EN_MASK                0x0002
#define GAIN1_REG_ISP_OBC1_R_OFST_OFFSET                 0x02
#define GAIN1_REG_ISP_OBC1_R_OFST_MASK                   0xFFFF
#define GAIN1_REG_ISP_OBC1_GR_OFST_OFFSET                0x04
#define GAIN1_REG_ISP_OBC1_GR_OFST_MASK                  0xFFFF
#define GAIN1_REG_ISP_OBC1_GB_OFST_OFFSET                0x06
#define GAIN1_REG_ISP_OBC1_GB_OFST_MASK                  0xFFFF
#define GAIN1_REG_ISP_OBC1_B_OFST_OFFSET                 0x08
#define GAIN1_REG_ISP_OBC1_B_OFST_MASK                   0xFFFF
#define GAIN1_REG_ISP_OBC1_R_GAIN_OFFSET                 0x0A
#define GAIN1_REG_ISP_OBC1_R_GAIN_MASK                   0x3FFF
#define GAIN1_REG_ISP_OBC1_GR_GAIN_OFFSET                0x0C
#define GAIN1_REG_ISP_OBC1_GR_GAIN_MASK                  0x3FFF
#define GAIN1_REG_ISP_OBC1_GB_GAIN_OFFSET                0x0E
#define GAIN1_REG_ISP_OBC1_GB_GAIN_MASK                  0x3FFF
#define GAIN1_REG_ISP_OBC1_B_GAIN_OFFSET                 0x10
#define GAIN1_REG_ISP_OBC1_B_GAIN_MASK                   0x3FFF
#define HDR_REG_HDR_MOTION_BLEND_LUMA_EN_OFFSET          0x00
#define HDR_REG_HDR_MOTION_BLEND_LUMA_EN_MASK            0x0002
#define HDR_REG_HDR_LONG_OBC_EN_OFFSET                   0x00
#define HDR_REG_HDR_LONG_OBC_EN_MASK                     0x0004
#define HDR_REG_HDR_LONG_WBG_EN_OFFSET                   0x00
#define HDR_REG_HDR_LONG_WBG_EN_MASK                     0x0008
#define HDR_REG_HDR_SHORT_OBC_EN_OFFSET                  0x00
#define HDR_REG_HDR_SHORT_OBC_EN_MASK                    0x0010
#define HDR_REG_HDR_SHORT_WBG_EN_OFFSET                  0x00
#define HDR_REG_HDR_SHORT_WBG_EN_MASK                    0x0020
#define HDR_REG_HDR_DBG_MODE_OFFSET                      0x00
#define HDR_REG_HDR_DBG_MODE_MASK                        0x0100
#define HDR_REG_HDR_VAL_SCALING_OFFSET                   0x02
#define HDR_REG_HDR_VAL_SCALING_MASK                     0x1FFF
#define HDR_REG_HDR_NR_EN_OFFSET                         0x04
#define HDR_REG_HDR_NR_EN_MASK                           0x0001
#define HDR_REG_HDR_VAR_CNT_OFFSET                       0x04
#define HDR_REG_HDR_VAR_CNT_MASK                         0x000E
#define HDR_REG_HDR_VAR_TH_OFFSET                        0x04
#define HDR_REG_HDR_VAR_TH_MASK                          0x7F00
#define HDR_REG_HDR_EDGE_TH1_OFFSET                      0x06
#define HDR_REG_HDR_EDGE_TH1_MASK                        0x3FFF
#define HDR_REG_HDR_EDGE_TH2_OFFSET                      0x08
#define HDR_REG_HDR_EDGE_TH2_MASK                        0x3FFF
#define HDR_REG_HDR_NR_BLEND_NORM_OFFSET                 0x0A
#define HDR_REG_HDR_NR_BLEND_NORM_MASK                   0xFFFF
#define HDR_REG_HDR_RATIO_OFFSET                         0x0C
#define HDR_REG_HDR_RATIO_MASK                           0x07FF
#define HDR_REG_HDR_C_REF_SEL_OFFSET                     0x0C
#define HDR_REG_HDR_C_REF_SEL_MASK                       0x4000
#define HDR_REG_HDR_DYN_RATIO_EN_OFFSET                  0x0C
#define HDR_REG_HDR_DYN_RATIO_EN_MASK                    0x8000
#define HDR_REG_HDR_BIN_WIDTH_NORM_OFFSET                0x0E
#define HDR_REG_HDR_BIN_WIDTH_NORM_MASK                  0xFFFF
#define HDR_REG_HDR_BIN_X_TH1_OFFSET                     0x10
#define HDR_REG_HDR_BIN_X_TH1_MASK                       0x1FFF
#define HDR_REG_HDR_BIN_X_TH2_OFFSET                     0x12
#define HDR_REG_HDR_BIN_X_TH2_MASK                       0x1FFF
#define HDR_REG_HDR_UPPER_BND_OFFSET                     0x14
#define HDR_REG_HDR_UPPER_BND_MASK                       0x0003
#define HDR_REG_HDR_LOWER_BND_OFFSET                     0x14
#define HDR_REG_HDR_LOWER_BND_MASK                       0x000C
#define HDR_REG_HDR_DYN_RATIO0_OFFSET                    0x16
#define HDR_REG_HDR_DYN_RATIO0_MASK                      0x07FF
#define HDR_REG_HDR_DYN_RATIO15_OFFSET                   0x34
#define HDR_REG_HDR_DYN_RATIO15_MASK                     0x07FF
#define HDR_REG_HDR_Y_SRC_SEL_OFFSET                     0x56
#define HDR_REG_HDR_Y_SRC_SEL_MASK                       0x0003
#define HDR_REG_HDR_MOTION_LUMA_SEL_OFFSET               0x56
#define HDR_REG_HDR_MOTION_LUMA_SEL_MASK                 0x0008
#define HDR_REG_HDR_MOTION_MAXVAL_MODE_OFFSET            0x56
#define HDR_REG_HDR_MOTION_MAXVAL_MODE_MASK              0x0030
#define HDR_REG_HDR_NOISE_LEVEL_LUMA_SEL_OFFSET          0x56
#define HDR_REG_HDR_NOISE_LEVEL_LUMA_SEL_MASK            0x00C0
#define HDR_REG_HDR_MOTION_TABLE_SEL_OFFSET              0x56
#define HDR_REG_HDR_MOTION_TABLE_SEL_MASK                0x0100
#define HDR_REG_HDR_YWT_TH1_OFFSET                       0x58
#define HDR_REG_HDR_YWT_TH1_MASK                         0x03FF
#define HDR_REG_HDR_YWT_TH2_OFFSET                       0x5A
#define HDR_REG_HDR_YWT_TH2_MASK                         0x03FF
#define HDR_REG_HDR_YWT_NORM_OFFSET                      0x5C
#define HDR_REG_HDR_YWT_NORM_MASK                        0xFFFF
#define HDR_REG_HDR_MOTION_TH_OFFSET                     0x5E
#define HDR_REG_HDR_MOTION_TH_MASK                       0x01FF
#define HDR_REG_HDR_NOISE_LEVEL_0_OFFSET                 0x60
#define HDR_REG_HDR_NOISE_LEVEL_0_MASK                   0x03FF
#define HDR_REG_HDR_NOISE_LEVEL_15_OFFSET                0x7E
#define HDR_REG_HDR_NOISE_LEVEL_15_MASK                  0x03FF
#define HDR_REG_HDR_MOTION_NORM_FACTOR_OFFSET            0x80
#define HDR_REG_HDR_MOTION_NORM_FACTOR_MASK              0x0FFF
#define HDR_REG_HDR_MOTION_BLEND_LUMA_TH_OFFSET          0x82
#define HDR_REG_HDR_MOTION_BLEND_LUMA_TH_MASK            0x03FF
#define HDR_REG_HDR_MOTIONP_ADJ_X0_OFFSET                0x84
#define HDR_REG_HDR_MOTIONP_ADJ_X0_MASK                  0x0007
#define HDR_REG_HDR_MOTIONP_ADJ_X1_OFFSET                0x84
#define HDR_REG_HDR_MOTIONP_ADJ_X1_MASK                  0x0070
#define HDR_REG_HDR_MOTIONP_ADJ_X2_OFFSET                0x84
#define HDR_REG_HDR_MOTIONP_ADJ_X2_MASK                  0x0700
#define HDR_REG_HDR_MOTIONP_ADJ_X3_OFFSET                0x84
#define HDR_REG_HDR_MOTIONP_ADJ_X3_MASK                  0x7000
#define HDR_REG_HDR_MOTIONP_ADJ_X4_OFFSET                0x86
#define HDR_REG_HDR_MOTIONP_ADJ_X4_MASK                  0x0007
#define HDR_REG_HDR_MOTIONP_ADJ_X5_OFFSET                0x86
#define HDR_REG_HDR_MOTIONP_ADJ_X5_MASK                  0x0070
#define HDR_REG_HDR_MOTIONP_ADJ_Y0_OFFSET                0x88
#define HDR_REG_HDR_MOTIONP_ADJ_Y0_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y1_OFFSET                0x8A
#define HDR_REG_HDR_MOTIONP_ADJ_Y1_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y2_OFFSET                0x8C
#define HDR_REG_HDR_MOTIONP_ADJ_Y2_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y3_OFFSET                0x8E
#define HDR_REG_HDR_MOTIONP_ADJ_Y3_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y4_OFFSET                0x90
#define HDR_REG_HDR_MOTIONP_ADJ_Y4_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y5_OFFSET                0x92
#define HDR_REG_HDR_MOTIONP_ADJ_Y5_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONP_ADJ_Y6_OFFSET                0x94
#define HDR_REG_HDR_MOTIONP_ADJ_Y6_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_X0_OFFSET                0x96
#define HDR_REG_HDR_MOTIONN_ADJ_X0_MASK                  0x0007
#define HDR_REG_HDR_MOTIONN_ADJ_X1_OFFSET                0x96
#define HDR_REG_HDR_MOTIONN_ADJ_X1_MASK                  0x0070
#define HDR_REG_HDR_MOTIONN_ADJ_X2_OFFSET                0x96
#define HDR_REG_HDR_MOTIONN_ADJ_X2_MASK                  0x0700
#define HDR_REG_HDR_MOTIONN_ADJ_X3_OFFSET                0x96
#define HDR_REG_HDR_MOTIONN_ADJ_X3_MASK                  0x7000
#define HDR_REG_HDR_MOTIONN_ADJ_X4_OFFSET                0x98
#define HDR_REG_HDR_MOTIONN_ADJ_X4_MASK                  0x0007
#define HDR_REG_HDR_MOTIONN_ADJ_X5_OFFSET                0x98
#define HDR_REG_HDR_MOTIONN_ADJ_X5_MASK                  0x0070
#define HDR_REG_HDR_MOTIONN_ADJ_Y0_OFFSET                0x9A
#define HDR_REG_HDR_MOTIONN_ADJ_Y0_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y1_OFFSET                0x9C
#define HDR_REG_HDR_MOTIONN_ADJ_Y1_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y2_OFFSET                0x9E
#define HDR_REG_HDR_MOTIONN_ADJ_Y2_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y3_OFFSET                0xA0
#define HDR_REG_HDR_MOTIONN_ADJ_Y3_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y4_OFFSET                0xA2
#define HDR_REG_HDR_MOTIONN_ADJ_Y4_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y5_OFFSET                0xA4
#define HDR_REG_HDR_MOTIONN_ADJ_Y5_MASK                  0x07FF
#define HDR_REG_HDR_MOTIONN_ADJ_Y6_OFFSET                0xA6
#define HDR_REG_HDR_MOTIONN_ADJ_Y6_MASK                  0x07FF
#define HDR_REG_HDR_EXP_RATIO_OFFSET                     0xA8
#define HDR_REG_HDR_EXP_RATIO_MASK                       0x0FFF
#define HDR_REG_HDR_OB_ADD_OFT_R_OFFSET                  0xAA
#define HDR_REG_HDR_OB_ADD_OFT_R_MASK                    0xFFFF
#define HDR_REG_HDR_OB_ADD_OFT_GR_OFFSET                 0xAC
#define HDR_REG_HDR_OB_ADD_OFT_GR_MASK                   0xFFFF
#define HDR_REG_HDR_OB_ADD_OFT_GB_OFFSET                 0xAE
#define HDR_REG_HDR_OB_ADD_OFT_GB_MASK                   0xFFFF
#define HDR_REG_HDR_OB_ADD_OFT_B_OFFSET                  0xB0
#define HDR_REG_HDR_OB_ADD_OFT_B_MASK                    0xFFFF
#define HDR_REG_HDR_SHORT_YC_UP_OFFSET                   0xB2
#define HDR_REG_HDR_SHORT_YC_UP_MASK                     0x0FFF
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_R_OFFSET           0xB4
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_R_MASK             0xFFFF
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_R_1_OFFSET         0xB6
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_R_1_MASK           0x0003
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR_OFFSET          0xB8
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR_MASK            0xFFFF
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR_1_OFFSET        0xBA
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR_1_MASK          0x0003
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB_OFFSET          0xBC
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB_MASK            0xFFFF
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB_1_OFFSET        0xBE
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB_1_MASK          0x0003
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_B_OFFSET           0xC0
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_B_MASK             0xFFFF
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_B_1_OFFSET         0xC2
#define HDR_REG_HDR_LUMA_OB_MINUS_OFT_B_1_MASK           0x0003
#define HDR_REG_HDR_LONG_OBC_OFT_R_OFFSET                0xC4
#define HDR_REG_HDR_LONG_OBC_OFT_R_MASK                  0xFFFF
#define HDR_REG_HDR_LONG_OBC_OFT_GR_OFFSET               0xC6
#define HDR_REG_HDR_LONG_OBC_OFT_GR_MASK                 0xFFFF
#define HDR_REG_HDR_LONG_OBC_OFT_GB_OFFSET               0xC8
#define HDR_REG_HDR_LONG_OBC_OFT_GB_MASK                 0xFFFF
#define HDR_REG_HDR_LONG_OBC_OFT_B_OFFSET                0xCA
#define HDR_REG_HDR_LONG_OBC_OFT_B_MASK                  0xFFFF
#define HDR_REG_HDR_LONG_WBG_GAIN_R_OFFSET               0xCC
#define HDR_REG_HDR_LONG_WBG_GAIN_R_MASK                 0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_GR_OFFSET              0xCE
#define HDR_REG_HDR_LONG_WBG_GAIN_GR_MASK                0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_GB_OFFSET              0xD0
#define HDR_REG_HDR_LONG_WBG_GAIN_GB_MASK                0x3FFF
#define HDR_REG_HDR_LONG_WBG_GAIN_B_OFFSET               0xD2
#define HDR_REG_HDR_LONG_WBG_GAIN_B_MASK                 0x3FFF
#define HDR_REG_HDR_LONG_CLIP_UB_OFFSET                  0xD4
#define HDR_REG_HDR_LONG_CLIP_UB_MASK                    0xFFFF
#define HDR_REG_HDR_SHORT_OBC_OFT_R_OFFSET               0xD6
#define HDR_REG_HDR_SHORT_OBC_OFT_R_MASK                 0xFFFF
#define HDR_REG_HDR_SHORT_OBC_OFT_GR_OFFSET              0xD8
#define HDR_REG_HDR_SHORT_OBC_OFT_GR_MASK                0xFFFF
#define HDR_REG_HDR_SHORT_OBC_OFT_GB_OFFSET              0xDA
#define HDR_REG_HDR_SHORT_OBC_OFT_GB_MASK                0xFFFF
#define HDR_REG_HDR_SHORT_OBC_OFT_B_OFFSET               0xDC
#define HDR_REG_HDR_SHORT_OBC_OFT_B_MASK                 0xFFFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_R_OFFSET              0xDE
#define HDR_REG_HDR_SHORT_WBG_GAIN_R_MASK                0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_GR_OFFSET             0xE0
#define HDR_REG_HDR_SHORT_WBG_GAIN_GR_MASK               0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_GB_OFFSET             0xE2
#define HDR_REG_HDR_SHORT_WBG_GAIN_GB_MASK               0x3FFF
#define HDR_REG_HDR_SHORT_WBG_GAIN_B_OFFSET              0xE4
#define HDR_REG_HDR_SHORT_WBG_GAIN_B_MASK                0x3FFF
#define HDR_REG_HDR_SHORT_CLIP_UB_OFFSET                 0xE6
#define HDR_REG_HDR_SHORT_CLIP_UB_MASK                   0xFFFF
#define LOG_REG_GAMMA16TO12_IN0_OFFSET                   0x02
#define LOG_REG_GAMMA16TO12_IN0_MASK                     0xFFFF
#define LOG_REG_GAMMA16TO12_IN14_OFFSET                  0x1E
#define LOG_REG_GAMMA16TO12_IN14_MASK                    0xFFFF
#define LOG_REG_GAMMA16TO12_OUT0_OFFSET                  0x20
#define LOG_REG_GAMMA16TO12_OUT0_MASK                    0x0FFF
#define LOG_REG_GAMMA16TO12_OUT14_OFFSET                 0x3C
#define LOG_REG_GAMMA16TO12_OUT14_MASK                   0x0FFF
#define LOG_REG_GAMMA16TO12_SLOPE0_OFFSET                0x40
#define LOG_REG_GAMMA16TO12_SLOPE0_MASK                  0x07FF
#define LOG_REG_GAMMA16TO12_SLOPE15_OFFSET               0x5E
#define LOG_REG_GAMMA16TO12_SLOPE15_MASK                 0x07FF
#define LOG_REG_DEGAMMA12TO16_SLOPE0_OFFSET              0x60
#define LOG_REG_DEGAMMA12TO16_SLOPE0_MASK                0xFFFF
#define LOG_REG_DEGAMMA12TO16_SLOPE0_1_OFFSET            0x62
#define LOG_REG_DEGAMMA12TO16_SLOPE0_1_MASK              0x000F
#define LOG_REG_DEGAMMA12TO16_SLOPE15_OFFSET             0x9C
#define LOG_REG_DEGAMMA12TO16_SLOPE15_MASK               0xFFFF
#define LOG_REG_DEGAMMA12TO16_SLOPE15_1_OFFSET           0x9E
#define LOG_REG_DEGAMMA12TO16_SLOPE15_1_MASK             0x000F
#define LSC_REG_LSC_EN_OFFSET                            0x00
#define LSC_REG_LSC_EN_MASK                              0x0001
#define LSC_REG_LSC_DITH_EN_OFFSET                       0x00
#define LSC_REG_LSC_DITH_EN_MASK                         0x0002
#define LSC_REG_ISP_LSC_CENTER_X_OFFSET                  0x02
#define LSC_REG_ISP_LSC_CENTER_X_MASK                    0x1FFF
#define LSC_REG_ISP_LSC_CENTER_Y_OFFSET                  0x04
#define LSC_REG_ISP_LSC_CENTER_Y_MASK                    0x1FFF
#define LSC_REG_ISP_LSC_SHIFT_OFFSET                     0x06
#define LSC_REG_ISP_LSC_SHIFT_MASK                       0x001F
#define LSC_REG_ISP_LSC_GLB_GAIN_OFFSET                  0x08
#define LSC_REG_ISP_LSC_GLB_GAIN_MASK                    0x00FF
#define LSC_REG_ISP_LSC_RATE_X_OFFSET                    0x0A
#define LSC_REG_ISP_LSC_RATE_X_MASK                      0x07FF
#define LSC_REG_ISP_LSC_RATE_Y_OFFSET                    0x0C
#define LSC_REG_ISP_LSC_RATE_Y_MASK                      0x07FF
#define LSC_REG_ISP_LSC_R_GAIN_TABLE_0_OFFSET            0x20
#define LSC_REG_ISP_LSC_R_GAIN_TABLE_0_MASK              0x03FF
#define LSC_REG_ISP_LSC_R_GAIN_TABLE_31_OFFSET           0x5E
#define LSC_REG_ISP_LSC_R_GAIN_TABLE_31_MASK             0x03FF
#define LSC_REG_ISP_LSC_G_GAIN_TABLE_0_OFFSET            0x60
#define LSC_REG_ISP_LSC_G_GAIN_TABLE_0_MASK              0x03FF
#define LSC_REG_ISP_LSC_G_GAIN_TABLE_31_OFFSET           0x9E
#define LSC_REG_ISP_LSC_G_GAIN_TABLE_31_MASK             0x03FF
#define LSC_REG_ISP_LSC_B_GAIN_TABLE_0_OFFSET            0xA0
#define LSC_REG_ISP_LSC_B_GAIN_TABLE_0_MASK              0x03FF
#define LSC_REG_ISP_LSC_B_GAIN_TABLE_31_OFFSET           0xDE
#define LSC_REG_ISP_LSC_B_GAIN_TABLE_31_MASK             0x03FF
#define MLNR0_REG_MLNR_EN_OFFSET                         0x00
#define MLNR0_REG_MLNR_EN_MASK                           0x0001
#define MLNR0_REG_MLNR_STR_BY_MOT_EN_OFFSET              0x00
#define MLNR0_REG_MLNR_STR_BY_MOT_EN_MASK                0x0002
#define MLNR0_REG_MLNR_EDGE_BY_MOT_EN_OFFSET             0x00
#define MLNR0_REG_MLNR_EDGE_BY_MOT_EN_MASK               0x0004
#define MLNR0_REG_MLNR_STR_BY_HUE_EN_OFFSET              0x00
#define MLNR0_REG_MLNR_STR_BY_HUE_EN_MASK                0x0008
#define MLNR0_REG_MLNR_EDGE_DBG_EN_OFFSET                0x00
#define MLNR0_REG_MLNR_EDGE_DBG_EN_MASK                  0x0030
#define MLNR0_REG_MLNR_STR_BY_ROI_EN_OFFSET              0x00
#define MLNR0_REG_MLNR_STR_BY_ROI_EN_MASK                0x0040
#define MLNR0_REG_MLNR_SMO_BY_MOT_EN_OFFSET              0x00
#define MLNR0_REG_MLNR_SMO_BY_MOT_EN_MASK                0x0080
#define MLNR0_REG_MLNR_EDGE_BY_MOT_TH0_OFFSET            0x02
#define MLNR0_REG_MLNR_EDGE_BY_MOT_TH0_MASK              0x000F
#define MLNR0_REG_MLNR_EDGE_BY_MOT_TH1_OFFSET            0x02
#define MLNR0_REG_MLNR_EDGE_BY_MOT_TH1_MASK              0x00F0
#define MLNR0_REG_MLNR_STR_BY_MOT_LUT0_OFFSET            0x04
#define MLNR0_REG_MLNR_STR_BY_MOT_LUT0_MASK              0x007F
#define MLNR0_REG_MLNR_STR_BY_MOT_LUT14_OFFSET           0x12
#define MLNR0_REG_MLNR_STR_BY_MOT_LUT14_MASK             0x007F
#define MLNR0_REG_MLNR_LUMA_SEG0_OFFSET                  0x14
#define MLNR0_REG_MLNR_LUMA_SEG0_MASK                    0x03FF
#define MLNR0_REG_MLNR_LUMA_SEG7_OFFSET                  0x22
#define MLNR0_REG_MLNR_LUMA_SEG7_MASK                    0x03FF
#define MLNR0_REG_MLNR_NRSTR0_OFFSET                     0x24
#define MLNR0_REG_MLNR_NRSTR0_MASK                       0x01FF
#define MLNR0_REG_MLNR_NRSTR1_OFFSET                     0x26
#define MLNR0_REG_MLNR_NRSTR1_MASK                       0x01FF
#define MLNR0_REG_MLNR_SMOX_OFFSET                       0x28
#define MLNR0_REG_MLNR_SMOX_MASK                         0x000F
#define MLNR0_REG_MLNR_SMOW0_OFFSET                      0x30
#define MLNR0_REG_MLNR_SMOW0_MASK                        0x003F
#define MLNR0_REG_MLNR_SMOW14_OFFSET                     0x3E
#define MLNR0_REG_MLNR_SMOW14_MASK                       0x003F
#define MLNR0_REG_MLNR_EDGT0_OFFSET                      0x40
#define MLNR0_REG_MLNR_EDGT0_MASK                        0x1FFF
#define MLNR0_REG_MLNR_EDGT15_OFFSET                     0x5E
#define MLNR0_REG_MLNR_EDGT15_MASK                       0x1FFF
#define MLNR0_REG_MLNR_SMOT0_OFFSET                      0x60
#define MLNR0_REG_MLNR_SMOT0_MASK                        0x03FF
#define MLNR0_REG_MLNR_SMOT15_OFFSET                     0x7E
#define MLNR0_REG_MLNR_SMOT15_MASK                       0x03FF
#define MLNR0_REG_MLNR_STR_BY_HUE_LUT0_OFFSET            0x80
#define MLNR0_REG_MLNR_STR_BY_HUE_LUT0_MASK              0x007F
#define MLNR0_REG_MLNR_STR_BY_HUE_LUT22_OFFSET           0x96
#define MLNR0_REG_MLNR_STR_BY_HUE_LUT22_MASK             0x007F
#define MLNR0_REG_MLNR_STR_BY_SAT_TH1_OFFSET             0x98
#define MLNR0_REG_MLNR_STR_BY_SAT_TH1_MASK               0x007F
#define MLNR0_REG_MLNR_STR_BY_SAT_TH2_OFFSET             0x98
#define MLNR0_REG_MLNR_STR_BY_SAT_TH2_MASK               0x7F00
#define MLNR0_REG_MLNR_STR_BY_SAT_SLOPE_OFFSET           0x9A
#define MLNR0_REG_MLNR_STR_BY_SAT_SLOPE_MASK             0x1FFF
#define MLNR0_REG_MLNR_STR_BY_SAT_OFF_OFFSET             0x9C
#define MLNR0_REG_MLNR_STR_BY_SAT_OFF_MASK               0x03FF
#define MLNR0_REG_MLNR_STR_BY_SAT_LB_OFFSET              0x9E
#define MLNR0_REG_MLNR_STR_BY_SAT_LB_MASK                0x03FF
#define MLNR0_REG_ROI0_STR_OFFSET                        0xA0
#define MLNR0_REG_ROI0_STR_MASK                          0x007F
#define MLNR0_REG_ROI6_STR_OFFSET                        0xA6
#define MLNR0_REG_ROI6_STR_MASK                          0x007F
#define MLNR0_REG_MLNR_SMO_BY_MOT_LUT0_OFFSET            0xB0
#define MLNR0_REG_MLNR_SMO_BY_MOT_LUT0_MASK              0x007F
#define MLNR0_REG_MLNR_SMO_BY_MOT_LUT14_OFFSET           0xBE
#define MLNR0_REG_MLNR_SMO_BY_MOT_LUT14_MASK             0x007F
#define MLNR1_REG_ROI0_SX_OFFSET                         0x00
#define MLNR1_REG_ROI0_SX_MASK                           0x1FFF
#define MLNR1_REG_ROI7_SEGH_OFFSET                       0x7A
#define MLNR1_REG_ROI7_SEGH_MASK                         0x3FFF
#define PXL0_REG_ISP_CC_CMC_EN_OFFSET                    0x00
#define PXL0_REG_ISP_CC_CMC_EN_MASK                      0x0001
#define PXL0_REG_ISP_CC_KEEP_HUE_EN_OFFSET               0x00
#define PXL0_REG_ISP_CC_KEEP_HUE_EN_MASK                 0x0010
#define PXL0_REG_ISP_CC_HUE_TH_OFFSET                    0x02
#define PXL0_REG_ISP_CC_HUE_TH_MASK                      0xFFFF
#define PXL0_REG_ISP_CC_Y_SUB_16_EN_OFFSET               0x06
#define PXL0_REG_ISP_CC_Y_SUB_16_EN_MASK                 0x0001
#define PXL0_REG_ISP_CC_R_SUB_16_EN_OFFSET               0x06
#define PXL0_REG_ISP_CC_R_SUB_16_EN_MASK                 0x0010
#define PXL0_REG_ISP_CC_B_SUB_16_EN_OFFSET               0x06
#define PXL0_REG_ISP_CC_B_SUB_16_EN_MASK                 0x0100
#define PXL0_REG_ISP_CC_Y_ADD_16_POST_EN_OFFSET          0x08
#define PXL0_REG_ISP_CC_Y_ADD_16_POST_EN_MASK            0x0001
#define PXL0_REG_ISP_CC_R_ADD_16_POST_EN_OFFSET          0x08
#define PXL0_REG_ISP_CC_R_ADD_16_POST_EN_MASK            0x0010
#define PXL0_REG_ISP_CC_B_ADD_16_POST_EN_OFFSET          0x08
#define PXL0_REG_ISP_CC_B_ADD_16_POST_EN_MASK            0x0100
#define PXL0_REG_ISP_CC_CB_ADD_128_POST_EN_OFFSET        0x0A
#define PXL0_REG_ISP_CC_CB_ADD_128_POST_EN_MASK          0x0001
#define PXL0_REG_ISP_CC_CR_ADD_128_POST_EN_OFFSET        0x0A
#define PXL0_REG_ISP_CC_CR_ADD_128_POST_EN_MASK          0x0010
#define PXL0_REG_ISP_CC_RRAN_OFFSET                      0x0C
#define PXL0_REG_ISP_CC_RRAN_MASK                        0x0001
#define PXL0_REG_ISP_CC_GRAN_OFFSET                      0x0C
#define PXL0_REG_ISP_CC_GRAN_MASK                        0x0010
#define PXL0_REG_ISP_CC_BRAN_OFFSET                      0x0C
#define PXL0_REG_ISP_CC_BRAN_MASK                        0x0100
#define PXL0_REG_ISP_CC_COEFF_11_OFFSET                  0x10
#define PXL0_REG_ISP_CC_COEFF_11_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_12_OFFSET                  0x12
#define PXL0_REG_ISP_CC_COEFF_12_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_13_OFFSET                  0x14
#define PXL0_REG_ISP_CC_COEFF_13_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_21_OFFSET                  0x16
#define PXL0_REG_ISP_CC_COEFF_21_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_22_OFFSET                  0x18
#define PXL0_REG_ISP_CC_COEFF_22_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_23_OFFSET                  0x1A
#define PXL0_REG_ISP_CC_COEFF_23_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_31_OFFSET                  0x1C
#define PXL0_REG_ISP_CC_COEFF_31_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_32_OFFSET                  0x1E
#define PXL0_REG_ISP_CC_COEFF_32_MASK                    0x1FFF
#define PXL0_REG_ISP_CC_COEFF_33_OFFSET                  0x20
#define PXL0_REG_ISP_CC_COEFF_33_MASK                    0x1FFF
#define PXL0_REG_HSV_ADJ_EN_OFFSET                       0x40
#define PXL0_REG_HSV_ADJ_EN_MASK                         0x0001
#define PXL0_REG_HUE_ADJ_LUT_X0_OFFSET                   0x42
#define PXL0_REG_HUE_ADJ_LUT_X0_MASK                     0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X1_OFFSET                   0x42
#define PXL0_REG_HUE_ADJ_LUT_X1_MASK                     0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X2_OFFSET                   0x44
#define PXL0_REG_HUE_ADJ_LUT_X2_MASK                     0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X3_OFFSET                   0x44
#define PXL0_REG_HUE_ADJ_LUT_X3_MASK                     0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X4_OFFSET                   0x46
#define PXL0_REG_HUE_ADJ_LUT_X4_MASK                     0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X5_OFFSET                   0x46
#define PXL0_REG_HUE_ADJ_LUT_X5_MASK                     0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X6_OFFSET                   0x48
#define PXL0_REG_HUE_ADJ_LUT_X6_MASK                     0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X7_OFFSET                   0x48
#define PXL0_REG_HUE_ADJ_LUT_X7_MASK                     0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X8_OFFSET                   0x4A
#define PXL0_REG_HUE_ADJ_LUT_X8_MASK                     0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X9_OFFSET                   0x4A
#define PXL0_REG_HUE_ADJ_LUT_X9_MASK                     0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X10_OFFSET                  0x4C
#define PXL0_REG_HUE_ADJ_LUT_X10_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X11_OFFSET                  0x4C
#define PXL0_REG_HUE_ADJ_LUT_X11_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X12_OFFSET                  0x4E
#define PXL0_REG_HUE_ADJ_LUT_X12_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X13_OFFSET                  0x4E
#define PXL0_REG_HUE_ADJ_LUT_X13_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X14_OFFSET                  0x50
#define PXL0_REG_HUE_ADJ_LUT_X14_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X15_OFFSET                  0x50
#define PXL0_REG_HUE_ADJ_LUT_X15_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X16_OFFSET                  0x52
#define PXL0_REG_HUE_ADJ_LUT_X16_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X17_OFFSET                  0x52
#define PXL0_REG_HUE_ADJ_LUT_X17_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X18_OFFSET                  0x54
#define PXL0_REG_HUE_ADJ_LUT_X18_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X19_OFFSET                  0x54
#define PXL0_REG_HUE_ADJ_LUT_X19_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X20_OFFSET                  0x56
#define PXL0_REG_HUE_ADJ_LUT_X20_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X21_OFFSET                  0x56
#define PXL0_REG_HUE_ADJ_LUT_X21_MASK                    0xFF00
#define PXL0_REG_HUE_ADJ_LUT_X22_OFFSET                  0x58
#define PXL0_REG_HUE_ADJ_LUT_X22_MASK                    0x00FF
#define PXL0_REG_HUE_ADJ_LUT_X23_OFFSET                  0x58
#define PXL0_REG_HUE_ADJ_LUT_X23_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X0_OFFSET                   0x5A
#define PXL0_REG_SAT_ADJ_LUT_X0_MASK                     0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X1_OFFSET                   0x5A
#define PXL0_REG_SAT_ADJ_LUT_X1_MASK                     0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X2_OFFSET                   0x5C
#define PXL0_REG_SAT_ADJ_LUT_X2_MASK                     0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X3_OFFSET                   0x5C
#define PXL0_REG_SAT_ADJ_LUT_X3_MASK                     0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X4_OFFSET                   0x5E
#define PXL0_REG_SAT_ADJ_LUT_X4_MASK                     0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X5_OFFSET                   0x5E
#define PXL0_REG_SAT_ADJ_LUT_X5_MASK                     0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X6_OFFSET                   0x60
#define PXL0_REG_SAT_ADJ_LUT_X6_MASK                     0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X7_OFFSET                   0x60
#define PXL0_REG_SAT_ADJ_LUT_X7_MASK                     0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X8_OFFSET                   0x62
#define PXL0_REG_SAT_ADJ_LUT_X8_MASK                     0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X9_OFFSET                   0x62
#define PXL0_REG_SAT_ADJ_LUT_X9_MASK                     0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X10_OFFSET                  0x64
#define PXL0_REG_SAT_ADJ_LUT_X10_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X11_OFFSET                  0x64
#define PXL0_REG_SAT_ADJ_LUT_X11_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X12_OFFSET                  0x66
#define PXL0_REG_SAT_ADJ_LUT_X12_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X13_OFFSET                  0x66
#define PXL0_REG_SAT_ADJ_LUT_X13_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X14_OFFSET                  0x68
#define PXL0_REG_SAT_ADJ_LUT_X14_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X15_OFFSET                  0x68
#define PXL0_REG_SAT_ADJ_LUT_X15_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X16_OFFSET                  0x6A
#define PXL0_REG_SAT_ADJ_LUT_X16_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X17_OFFSET                  0x6A
#define PXL0_REG_SAT_ADJ_LUT_X17_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X18_OFFSET                  0x6C
#define PXL0_REG_SAT_ADJ_LUT_X18_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X19_OFFSET                  0x6C
#define PXL0_REG_SAT_ADJ_LUT_X19_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X20_OFFSET                  0x6E
#define PXL0_REG_SAT_ADJ_LUT_X20_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X21_OFFSET                  0x6E
#define PXL0_REG_SAT_ADJ_LUT_X21_MASK                    0xFF00
#define PXL0_REG_SAT_ADJ_LUT_X22_OFFSET                  0x70
#define PXL0_REG_SAT_ADJ_LUT_X22_MASK                    0x00FF
#define PXL0_REG_SAT_ADJ_LUT_X23_OFFSET                  0x70
#define PXL0_REG_SAT_ADJ_LUT_X23_MASK                    0xFF00
#define PXL1_REG_ISP_GAMMA_12TO10_EN_OFFSET              0x00
#define PXL1_REG_ISP_GAMMA_12TO10_EN_MASK                0x0001
#define PXL1_REG_ISP_GAMMA_12TO10_MAX_EN_OFFSET          0x04
#define PXL1_REG_ISP_GAMMA_12TO10_MAX_EN_MASK            0x0001
#define PXL1_REG_ISP_GAMMA_12TO10_MAX_DATA_OFFSET        0x06
#define PXL1_REG_ISP_GAMMA_12TO10_MAX_DATA_MASK          0x03FF
#define PXL1_REG_ISP_R2Y_CMC_EN_OFFSET                   0x20
#define PXL1_REG_ISP_R2Y_CMC_EN_MASK                     0x0001
#define PXL1_REG_ISP_R2Y_Y_SUB_16_EN_OFFSET              0x22
#define PXL1_REG_ISP_R2Y_Y_SUB_16_EN_MASK                0x0001
#define PXL1_REG_ISP_R2Y_R_SUB_16_EN_OFFSET              0x22
#define PXL1_REG_ISP_R2Y_R_SUB_16_EN_MASK                0x0010
#define PXL1_REG_ISP_R2Y_B_SUB_16_EN_OFFSET              0x22
#define PXL1_REG_ISP_R2Y_B_SUB_16_EN_MASK                0x0100
#define PXL1_REG_ISP_R2Y_Y_ADD_16_POST_EN_OFFSET         0x24
#define PXL1_REG_ISP_R2Y_Y_ADD_16_POST_EN_MASK           0x0001
#define PXL1_REG_ISP_R2Y_R_ADD_16_POST_EN_OFFSET         0x24
#define PXL1_REG_ISP_R2Y_R_ADD_16_POST_EN_MASK           0x0010
#define PXL1_REG_ISP_R2Y_B_ADD_16_POST_EN_OFFSET         0x24
#define PXL1_REG_ISP_R2Y_B_ADD_16_POST_EN_MASK           0x0100
#define PXL1_REG_ISP_R2Y_CB_ADD_128_POST_EN_OFFSET       0x26
#define PXL1_REG_ISP_R2Y_CB_ADD_128_POST_EN_MASK         0x0001
#define PXL1_REG_ISP_R2Y_CR_ADD_128_POST_EN_OFFSET       0x26
#define PXL1_REG_ISP_R2Y_CR_ADD_128_POST_EN_MASK         0x0010
#define PXL1_REG_ISP_R2Y_RRAN_OFFSET                     0x28
#define PXL1_REG_ISP_R2Y_RRAN_MASK                       0x0001
#define PXL1_REG_ISP_R2Y_GRAN_OFFSET                     0x28
#define PXL1_REG_ISP_R2Y_GRAN_MASK                       0x0010
#define PXL1_REG_ISP_R2Y_BRAN_OFFSET                     0x28
#define PXL1_REG_ISP_R2Y_BRAN_MASK                       0x0100
#define PXL1_REG_ISP_R2Y_COEFF_11_OFFSET                 0x2A
#define PXL1_REG_ISP_R2Y_COEFF_11_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_12_OFFSET                 0x2C
#define PXL1_REG_ISP_R2Y_COEFF_12_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_13_OFFSET                 0x2E
#define PXL1_REG_ISP_R2Y_COEFF_13_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_21_OFFSET                 0x30
#define PXL1_REG_ISP_R2Y_COEFF_21_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_22_OFFSET                 0x32
#define PXL1_REG_ISP_R2Y_COEFF_22_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_23_OFFSET                 0x34
#define PXL1_REG_ISP_R2Y_COEFF_23_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_31_OFFSET                 0x36
#define PXL1_REG_ISP_R2Y_COEFF_31_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_32_OFFSET                 0x38
#define PXL1_REG_ISP_R2Y_COEFF_32_MASK                   0x1FFF
#define PXL1_REG_ISP_R2Y_COEFF_33_OFFSET                 0x3A
#define PXL1_REG_ISP_R2Y_COEFF_33_MASK                   0x1FFF
#define PXL1_REG_C_FILTER_OFFSET                         0x40
#define PXL1_REG_C_FILTER_MASK                           0x0007
#define RGBIR_REG_IR_MODE_OFFSET                         0x00
#define RGBIR_REG_IR_MODE_MASK                           0x0004
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0_OFFSET       0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0_MASK         0x000F
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1_OFFSET       0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1_MASK         0x00F0
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2_OFFSET       0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2_MASK         0x0F00
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3_OFFSET       0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3_MASK         0xF000
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4_OFFSET       0x0A
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4_MASK         0x000F
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0_OFFSET           0x0C
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1_OFFSET           0x0E
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2_OFFSET           0x10
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3_OFFSET           0x12
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4_OFFSET           0x14
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5_OFFSET           0x16
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0_OFFSET           0x18
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1_OFFSET           0x1A
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2_OFFSET           0x1C
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3_OFFSET           0x1E
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4_OFFSET           0x20
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5_OFFSET           0x22
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0_OFFSET           0x24
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1_OFFSET           0x26
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2_OFFSET           0x28
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3_OFFSET           0x2A
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4_OFFSET           0x2C
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5_OFFSET           0x2E
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5_MASK             0x0FFF
#define RGBIR_REG_IR_OFT_CMP_RATIO_OFFSET                0x32
#define RGBIR_REG_IR_OFT_CMP_RATIO_MASK                  0x0FFF
#define RGBIR_REG_IR_DIR_SCALER_OFFSET                   0x32
#define RGBIR_REG_IR_DIR_SCALER_MASK                     0xF000
#define SHP_REG_SIIR_EN_OFFSET                           0x00
#define SHP_REG_SIIR_EN_MASK                             0x0001
#define SHP_REG_SIIR_BYMOT_EN_OFFSET                     0x02
#define SHP_REG_SIIR_BYMOT_EN_MASK                       0x0001
#define SHP_REG_SIIR_WEIDIFF_SFT_OFFSET                  0x02
#define SHP_REG_SIIR_WEIDIFF_SFT_MASK                    0x0030
#define SHP_REG_SIIR_SIGSLOPE_OFFSET                     0x04
#define SHP_REG_SIIR_SIGSLOPE_MASK                       0x00FF
#define SHP_REG_SIIR_SIGMAX_OFFSET                       0x06
#define SHP_REG_SIIR_SIGMAX_MASK                         0x00FF
#define SHP_REG_SIIR_SIGCOR_OFFSET                       0x06
#define SHP_REG_SIIR_SIGCOR_MASK                         0x3F00
#define SHP_REG_SIIR_SIG_DEC_OFFSET                      0x08
#define SHP_REG_SIIR_SIG_DEC_MASK                        0x003F
#define SHP_REG_SIIR_MOTION_CLIP_GAIN_OFFSET             0x0C
#define SHP_REG_SIIR_MOTION_CLIP_GAIN_MASK               0x07FF
#define SHP_REG_SIIR_MOTION_CLIP_OFFSET                  0x0E
#define SHP_REG_SIIR_MOTION_CLIP_MASK                    0x00FF
#define SHP_REG_SIIR_KER_DYLIM_0_OFFSET                  0x10
#define SHP_REG_SIIR_KER_DYLIM_0_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_1_OFFSET                  0x12
#define SHP_REG_SIIR_KER_DYLIM_1_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_2_OFFSET                  0x14
#define SHP_REG_SIIR_KER_DYLIM_2_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_3_OFFSET                  0x16
#define SHP_REG_SIIR_KER_DYLIM_3_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_4_OFFSET                  0x18
#define SHP_REG_SIIR_KER_DYLIM_4_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_5_OFFSET                  0x1A
#define SHP_REG_SIIR_KER_DYLIM_5_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_6_OFFSET                  0x1C
#define SHP_REG_SIIR_KER_DYLIM_6_MASK                    0x003F
#define SHP_REG_SIIR_KER_DYLIM_7_OFFSET                  0x1E
#define SHP_REG_SIIR_KER_DYLIM_7_MASK                    0x003F
#define SHP_REG_SIIR_WEIGHT_Y_Y_0_OFFSET                 0x20
#define SHP_REG_SIIR_WEIGHT_Y_Y_0_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_1_OFFSET                 0x22
#define SHP_REG_SIIR_WEIGHT_Y_Y_1_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_2_OFFSET                 0x24
#define SHP_REG_SIIR_WEIGHT_Y_Y_2_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_3_OFFSET                 0x26
#define SHP_REG_SIIR_WEIGHT_Y_Y_3_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_4_OFFSET                 0x28
#define SHP_REG_SIIR_WEIGHT_Y_Y_4_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_5_OFFSET                 0x2A
#define SHP_REG_SIIR_WEIGHT_Y_Y_5_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_6_OFFSET                 0x2C
#define SHP_REG_SIIR_WEIGHT_Y_Y_6_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_Y_7_OFFSET                 0x2E
#define SHP_REG_SIIR_WEIGHT_Y_Y_7_MASK                   0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_0_OFFSET                0x30
#define SHP_REG_SIIR_WEIGHT_Y_CB_0_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_1_OFFSET                0x32
#define SHP_REG_SIIR_WEIGHT_Y_CB_1_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_2_OFFSET                0x34
#define SHP_REG_SIIR_WEIGHT_Y_CB_2_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_3_OFFSET                0x36
#define SHP_REG_SIIR_WEIGHT_Y_CB_3_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_4_OFFSET                0x38
#define SHP_REG_SIIR_WEIGHT_Y_CB_4_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_5_OFFSET                0x3A
#define SHP_REG_SIIR_WEIGHT_Y_CB_5_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_6_OFFSET                0x3C
#define SHP_REG_SIIR_WEIGHT_Y_CB_6_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CB_7_OFFSET                0x3E
#define SHP_REG_SIIR_WEIGHT_Y_CB_7_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_0_OFFSET                0x40
#define SHP_REG_SIIR_WEIGHT_Y_CR_0_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_1_OFFSET                0x42
#define SHP_REG_SIIR_WEIGHT_Y_CR_1_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_2_OFFSET                0x44
#define SHP_REG_SIIR_WEIGHT_Y_CR_2_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_3_OFFSET                0x46
#define SHP_REG_SIIR_WEIGHT_Y_CR_3_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_4_OFFSET                0x48
#define SHP_REG_SIIR_WEIGHT_Y_CR_4_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_5_OFFSET                0x4A
#define SHP_REG_SIIR_WEIGHT_Y_CR_5_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_6_OFFSET                0x4C
#define SHP_REG_SIIR_WEIGHT_Y_CR_6_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_CR_7_OFFSET                0x4E
#define SHP_REG_SIIR_WEIGHT_Y_CR_7_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_0_OFFSET                0x50
#define SHP_REG_SIIR_WEIGHT_Y_DY_0_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_1_OFFSET                0x52
#define SHP_REG_SIIR_WEIGHT_Y_DY_1_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_2_OFFSET                0x54
#define SHP_REG_SIIR_WEIGHT_Y_DY_2_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_3_OFFSET                0x56
#define SHP_REG_SIIR_WEIGHT_Y_DY_3_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_4_OFFSET                0x58
#define SHP_REG_SIIR_WEIGHT_Y_DY_4_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_5_OFFSET                0x5A
#define SHP_REG_SIIR_WEIGHT_Y_DY_5_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_6_OFFSET                0x5C
#define SHP_REG_SIIR_WEIGHT_Y_DY_6_MASK                  0x00FF
#define SHP_REG_SIIR_WEIGHT_Y_DY_7_OFFSET                0x5E
#define SHP_REG_SIIR_WEIGHT_Y_DY_7_MASK                  0x00FF
#define SHP_REG_SIIR_MOTION_CGAIN_0_OFFSET               0x60
#define SHP_REG_SIIR_MOTION_CGAIN_0_MASK                 0x00FF
#define SHP_REG_SIIR_MOTION_CGAIN_14_OFFSET              0x6E
#define SHP_REG_SIIR_MOTION_CGAIN_14_MASK                0x00FF
#define SHP_REG_EE_ADJBYHUE0_OFFSET                      0xA0
#define SHP_REG_EE_ADJBYHUE0_MASK                        0x00FF
#define SHP_REG_EE_ADJBYHUE22_OFFSET                     0xB6
#define SHP_REG_EE_ADJBYHUE22_MASK                       0x00FF
#define SHP_REG_YUV2RGB_M11_OFFSET                       0xC0
#define SHP_REG_YUV2RGB_M11_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M12_OFFSET                       0xC2
#define SHP_REG_YUV2RGB_M12_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M13_OFFSET                       0xC4
#define SHP_REG_YUV2RGB_M13_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M21_OFFSET                       0xC6
#define SHP_REG_YUV2RGB_M21_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M22_OFFSET                       0xC8
#define SHP_REG_YUV2RGB_M22_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M23_OFFSET                       0xCA
#define SHP_REG_YUV2RGB_M23_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M31_OFFSET                       0xCC
#define SHP_REG_YUV2RGB_M31_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M32_OFFSET                       0xCE
#define SHP_REG_YUV2RGB_M32_MASK                         0x0FFF
#define SHP_REG_YUV2RGB_M33_OFFSET                       0xD0
#define SHP_REG_YUV2RGB_M33_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M11_OFFSET                       0xD2
#define SHP_REG_RGB2YUV_M11_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M12_OFFSET                       0xD4
#define SHP_REG_RGB2YUV_M12_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M13_OFFSET                       0xD6
#define SHP_REG_RGB2YUV_M13_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M21_OFFSET                       0xD8
#define SHP_REG_RGB2YUV_M21_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M22_OFFSET                       0xDA
#define SHP_REG_RGB2YUV_M22_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M23_OFFSET                       0xDC
#define SHP_REG_RGB2YUV_M23_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M31_OFFSET                       0xDE
#define SHP_REG_RGB2YUV_M31_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M32_OFFSET                       0xE0
#define SHP_REG_RGB2YUV_M32_MASK                         0x0FFF
#define SHP_REG_RGB2YUV_M33_OFFSET                       0xE2
#define SHP_REG_RGB2YUV_M33_MASK                         0x0FFF
#define SHP_REG_EE_MERGE_EN_OFFSET                       0xE4
#define SHP_REG_EE_MERGE_EN_MASK                         0x0001
#define SHP_REG_EE_CBCR_EN_OFFSET                        0xE4
#define SHP_REG_EE_CBCR_EN_MASK                          0x0002
#define SHP_REG_EE_DBG_EN_OFFSET                         0xE4
#define SHP_REG_EE_DBG_EN_MASK                           0x0004
#define STA_REG_STA_SYNC_3T_DIS_OFFSET                   0x30
#define STA_REG_STA_SYNC_3T_DIS_MASK                     0x0001
#define WDR0_REG_WDR_WINW_OFFSET                         0x00
#define WDR0_REG_WDR_WINW_MASK                           0x01FF
#define WDR0_REG_WDR_WINH_OFFSET                         0x02
#define WDR0_REG_WDR_WINH_MASK                           0x01FF
#define WDR0_REG_WDR_RECI_WW_OFFSET                      0x04
#define WDR0_REG_WDR_RECI_WW_MASK                        0x0FFF
#define WDR0_REG_WDR_RECI_WH_OFFSET                      0x06
#define WDR0_REG_WDR_RECI_WH_MASK                        0x0FFF
#define WDR0_REG_WDR_OPS_I_OFFSET                        0x08
#define WDR0_REG_WDR_OPS_I_MASK                          0x0FFF
#define WDR0_REG_WDR_FIR_DH_0_OFFSET                     0x52
#define WDR0_REG_WDR_FIR_DH_0_MASK                       0x001F
#define WDR0_REG_WDR_FIR_DH_1_OFFSET                     0x52
#define WDR0_REG_WDR_FIR_DH_1_MASK                       0x03E0
#define WDR0_REG_WDR_FIR_DH_2_OFFSET                     0x52
#define WDR0_REG_WDR_FIR_DH_2_MASK                       0x7C00
#define WDR0_REG_WDR_FIR_DV_0_OFFSET                     0x54
#define WDR0_REG_WDR_FIR_DV_0_MASK                       0x001F
#define WDR0_REG_WDR_FIR_DV_1_OFFSET                     0x54
#define WDR0_REG_WDR_FIR_DV_1_MASK                       0x03E0
#define WDR0_REG_WDR_FIR_DV_2_OFFSET                     0x54
#define WDR0_REG_WDR_FIR_DV_2_MASK                       0x7C00
#define WDR0_REG_WDR_FIR_BLEND_OFFSET                    0x56
#define WDR0_REG_WDR_FIR_BLEND_MASK                      0x01FF
#define WDR0_REG_WDR_EF_RATIO_OFFSET                     0xC0
#define WDR0_REG_WDR_EF_RATIO_MASK                       0x0FFF
#define WDR0_REG_WDR_EF_BASE_OFFSET                      0xC2
#define WDR0_REG_WDR_EF_BASE_MASK                        0x0003
#define WDR0_REG_WDR_EFR_RATIO_OFFSET                    0xC4
#define WDR0_REG_WDR_EFR_RATIO_MASK                      0x0FFF
#define WDR0_REG_WDR_EFR_BASE_OFFSET                     0xC6
#define WDR0_REG_WDR_EFR_BASE_MASK                       0x0003
#define WDR1_REG_WDR_EN_OFFSET                           0x00
#define WDR1_REG_WDR_EN_MASK                             0x0001
#define WDR1_REG_WDR_ACDC_EN_OFFSET                      0x00
#define WDR1_REG_WDR_ACDC_EN_MASK                        0x0002
#define WDR1_REG_WDR_BLEND_F_OFFSET                      0x00
#define WDR1_REG_WDR_BLEND_F_MASK                        0x0004
#define WDR1_REG_WDR_DITHER_EN_OFFSET                    0x00
#define WDR1_REG_WDR_DITHER_EN_MASK                      0x0018
#define WDR1_REG_WDR_BNDL_DC_OFFSET                      0x00
#define WDR1_REG_WDR_BNDL_DC_MASK                        0x0040
#define WDR1_REG_WDR_FRAME_1ST_EN_OFFSET                 0x00
#define WDR1_REG_WDR_FRAME_1ST_EN_MASK                   0x0200
#define WDR1_REG_WDR_TRUNC_EN_OFFSET                     0x00
#define WDR1_REG_WDR_TRUNC_EN_MASK                       0x0400
#define WDR1_REG_WDR_F_BYPASS_OFFSET                     0x00
#define WDR1_REG_WDR_F_BYPASS_MASK                       0x0800
#define WDR1_REG_WDR_BLEND_GAMMA_OFFSET                  0x00
#define WDR1_REG_WDR_BLEND_GAMMA_MASK                    0x1000
#define WDR1_REG_WDR_ALPHA_GAMMA_OFFSET                  0x00
#define WDR1_REG_WDR_ALPHA_GAMMA_MASK                    0x2000
#define WDR1_REG_WDR_SAT_SRC_OFFSET                      0x00
#define WDR1_REG_WDR_SAT_SRC_MASK                        0xC000
#define WDR1_REG_WDR_BLEND_V_OFFSET                      0x02
#define WDR1_REG_WDR_BLEND_V_MASK                        0x00FF
#define WDR1_REG_WDR_STRENGTH_OFFSET                     0x0A
#define WDR1_REG_WDR_STRENGTH_MASK                       0x00FF
#define WDR1_REG_WDR_BOXW_OFFSET                         0x0C
#define WDR1_REG_WDR_BOXW_MASK                           0x0FFF
#define WDR1_REG_WDR_BOXH_OFFSET                         0x0E
#define WDR1_REG_WDR_BOXH_MASK                           0x0FFF
#define WDR1_REG_WDR_BOX_XNUM_M1_OFFSET                  0x10
#define WDR1_REG_WDR_BOX_XNUM_M1_MASK                    0x001F
#define WDR1_REG_WDR_BOX_YNUM_M1_OFFSET                  0x10
#define WDR1_REG_WDR_BOX_YNUM_M1_MASK                    0x1F00
#define WDR1_REG_WDR_RECI_MW_OFFSET                      0x12
#define WDR1_REG_WDR_RECI_MW_MASK                        0x1FFF
#define WDR1_REG_WDR_RECI_MH_OFFSET                      0x14
#define WDR1_REG_WDR_RECI_MH_MASK                        0x1FFF
#define WDR1_REG_WDR_FRAMEW_M1_LOCAL_OFFSET              0x16
#define WDR1_REG_WDR_FRAMEW_M1_LOCAL_MASK                0x1FFF
#define WDR1_REG_WDR_FRAMEH_M1_LOCAL_OFFSET              0x18
#define WDR1_REG_WDR_FRAMEH_M1_LOCAL_MASK                0x1FFF
#define WDR1_REG_WDR_FIR_CH10_OFFSET                     0x20
#define WDR1_REG_WDR_FIR_CH10_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH11_OFFSET                     0x22
#define WDR1_REG_WDR_FIR_CH11_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH12_OFFSET                     0x24
#define WDR1_REG_WDR_FIR_CH12_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH13_OFFSET                     0x26
#define WDR1_REG_WDR_FIR_CH13_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV10_OFFSET                     0x28
#define WDR1_REG_WDR_FIR_CV10_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV11_OFFSET                     0x2A
#define WDR1_REG_WDR_FIR_CV11_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV12_OFFSET                     0x2C
#define WDR1_REG_WDR_FIR_CV12_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV13_OFFSET                     0x2E
#define WDR1_REG_WDR_FIR_CV13_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH20_OFFSET                     0x30
#define WDR1_REG_WDR_FIR_CH20_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH21_OFFSET                     0x32
#define WDR1_REG_WDR_FIR_CH21_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH22_OFFSET                     0x34
#define WDR1_REG_WDR_FIR_CH22_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CH23_OFFSET                     0x36
#define WDR1_REG_WDR_FIR_CH23_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV20_OFFSET                     0x38
#define WDR1_REG_WDR_FIR_CV20_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV21_OFFSET                     0x3A
#define WDR1_REG_WDR_FIR_CV21_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV22_OFFSET                     0x3C
#define WDR1_REG_WDR_FIR_CV22_MASK                       0x01FF
#define WDR1_REG_WDR_FIR_CV23_OFFSET                     0x3E
#define WDR1_REG_WDR_FIR_CV23_MASK                       0x01FF
#define WDR1_REG_WDR_SYN_L1_OFFSET                       0x60
#define WDR1_REG_WDR_SYN_L1_MASK                         0x00FF
#define WDR1_REG_WDR_SYN_L2_OFFSET                       0x60
#define WDR1_REG_WDR_SYN_L2_MASK                         0xFF00
#define WDR1_REG_WDR_SYN_C1_OFFSET                       0x64
#define WDR1_REG_WDR_SYN_C1_MASK                         0x00FF
#define WDR1_REG_WDR_SYN_C2_OFFSET                       0x64
#define WDR1_REG_WDR_SYN_C2_MASK                         0xFF00
#define WDR1_REG_WDR_SYN_SLP_OFFSET                      0x68
#define WDR1_REG_WDR_SYN_SLP_MASK                        0x00FF
#define WDR1_REG_WDR_AMPLIMIT_BRIGHT_OFFSET              0x6A
#define WDR1_REG_WDR_AMPLIMIT_BRIGHT_MASK                0x0FFF
#define WDR1_REG_WDR_AMPLIMIT_DARK_OFFSET                0x6C
#define WDR1_REG_WDR_AMPLIMIT_DARK_MASK                  0x0FFF
#define WDR1_REG_WDR_ACGAIN_G_OFFSET                     0x6E
#define WDR1_REG_WDR_ACGAIN_G_MASK                       0x00FF
#define WDR1_REG_WDR_OPS_S0_OFFSET                       0xE6
#define WDR1_REG_WDR_OPS_S0_MASK                         0x001F
#define WDR1_REG_WDR_OPS_S1_OFFSET                       0xE6
#define WDR1_REG_WDR_OPS_S1_MASK                         0x03E0
#define WDR1_REG_WDR_OPS_S2_OFFSET                       0xE6
#define WDR1_REG_WDR_OPS_S2_MASK                         0x7C00
#define WDR1_REG_WDR_OPS_S3_OFFSET                       0xE8
#define WDR1_REG_WDR_OPS_S3_MASK                         0x001F
#define WDR1_REG_WDR_OPS_S4_OFFSET                       0xE8
#define WDR1_REG_WDR_OPS_S4_MASK                         0x03E0
#define WDR1_REG_WDR_OPS_S5_OFFSET                       0xE8
#define WDR1_REG_WDR_OPS_S5_MASK                         0x7C00
#define WDR1_REG_WDR_OPS_S6_OFFSET                       0xEA
#define WDR1_REG_WDR_OPS_S6_MASK                         0x001F
#define WDR1_REG_WDR_OPS_V0_OFFSET                       0xEC
#define WDR1_REG_WDR_OPS_V0_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V1_OFFSET                       0xEE
#define WDR1_REG_WDR_OPS_V1_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V2_OFFSET                       0xF0
#define WDR1_REG_WDR_OPS_V2_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V3_OFFSET                       0xF2
#define WDR1_REG_WDR_OPS_V3_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V4_OFFSET                       0xF4
#define WDR1_REG_WDR_OPS_V4_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V5_OFFSET                       0xF6
#define WDR1_REG_WDR_OPS_V5_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V6_OFFSET                       0xF8
#define WDR1_REG_WDR_OPS_V6_MASK                         0x0FFF
#define WDR1_REG_WDR_OPS_V7_OFFSET                       0xFA
#define WDR1_REG_WDR_OPS_V7_MASK                         0x0FFF
#define XNR_REG_XNR_EN_OFFSET                            0x00
#define XNR_REG_XNR_EN_MASK                              0x0001
#define XNR_REG_XNR_DW_TH_U_OFFSET                       0x08
#define XNR_REG_XNR_DW_TH_U_MASK                         0x03FF
#define XNR_REG_XNR_DW_TH_V_OFFSET                       0x0A
#define XNR_REG_XNR_DW_TH_V_MASK                         0x03FF
#define XNR_REG_XNR_DW_TH_BND_U_OFFSET                   0x0C
#define XNR_REG_XNR_DW_TH_BND_U_MASK                     0x03FF
#define XNR_REG_XNR_DW_TH_BND_V_OFFSET                   0x0E
#define XNR_REG_XNR_DW_TH_BND_V_MASK                     0x03FF
#define XNR_REG_XNR_MEAN_YTH_OFFSET                      0x10
#define XNR_REG_XNR_MEAN_YTH_MASK                        0x03FF
#define XNR_REG_XNR_MEAN_UTH_OFFSET                      0x12
#define XNR_REG_XNR_MEAN_UTH_MASK                        0x03FF
#define XNR_REG_XNR_MEAN_VTH_OFFSET                      0x14
#define XNR_REG_XNR_MEAN_VTH_MASK                        0x03FF
#define XNR_REG_XNR_MED_YTH_OFFSET                       0x16
#define XNR_REG_XNR_MED_YTH_MASK                         0x03FF
#define XNR_REG_XNR_MED_UTH_OFFSET                       0x18
#define XNR_REG_XNR_MED_UTH_MASK                         0x03FF
#define XNR_REG_XNR_MED_VTH_OFFSET                       0x1A
#define XNR_REG_XNR_MED_VTH_MASK                         0x03FF
#define XNR_REG_XNR_MODE_OFFSET                          0x20
#define XNR_REG_XNR_MODE_MASK                            0x0003
#define XNR_REG_XNR_DUV_LW_OFFSET                        0x24
#define XNR_REG_XNR_DUV_LW_MASK                          0x03FF
#define XNR_REG_XNR_DUV_GAP_OFFSET                       0x26
#define XNR_REG_XNR_DUV_GAP_MASK                         0x000F
#define XNR_REG_XNR_MOT_Y_TH_INC_OFFSET                  0x2C
#define XNR_REG_XNR_MOT_Y_TH_INC_MASK                    0x007F
#define XNR_REG_XNR_MOT_U_TH_INC_OFFSET                  0x2E
#define XNR_REG_XNR_MOT_U_TH_INC_MASK                    0x007F
#define XNR_REG_XNR_MOT_V_TH_INC_OFFSET                  0x30
#define XNR_REG_XNR_MOT_V_TH_INC_MASK                    0x007F
#define XNR_REG_XNR_UVM_STRENGTH_OFFSET                  0x36
#define XNR_REG_XNR_UVM_STRENGTH_MASK                    0x00FF
#define XNR_REG_XNR_BLEND_OFFSET                         0x38
#define XNR_REG_XNR_BLEND_MASK                           0x01FF
#define XNR_REG_XNR_SAT_MOT_EN_OFFSET                    0x3A
#define XNR_REG_XNR_SAT_MOT_EN_MASK                      0x0001
#define XNR_REG_XNR_DESAT_BYMOT_0_OFFSET                 0x40
#define XNR_REG_XNR_DESAT_BYMOT_0_MASK                   0x00FF
#define XNR_REG_XNR_DESAT_BYMOT_15_OFFSET                0x5E
#define XNR_REG_XNR_DESAT_BYMOT_15_MASK                  0x00FF
#define YEE0_REG_YEE_CUSTOMFLT_VH0_OFFSET                0x80
#define YEE0_REG_YEE_CUSTOMFLT_VH0_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH1_OFFSET                0x80
#define YEE0_REG_YEE_CUSTOMFLT_VH1_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH2_OFFSET                0x82
#define YEE0_REG_YEE_CUSTOMFLT_VH2_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH3_OFFSET                0x82
#define YEE0_REG_YEE_CUSTOMFLT_VH3_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH4_OFFSET                0x84
#define YEE0_REG_YEE_CUSTOMFLT_VH4_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH5_OFFSET                0x84
#define YEE0_REG_YEE_CUSTOMFLT_VH5_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH6_OFFSET                0x86
#define YEE0_REG_YEE_CUSTOMFLT_VH6_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH7_OFFSET                0x86
#define YEE0_REG_YEE_CUSTOMFLT_VH7_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH8_OFFSET                0x88
#define YEE0_REG_YEE_CUSTOMFLT_VH8_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH9_OFFSET                0x88
#define YEE0_REG_YEE_CUSTOMFLT_VH9_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL0_OFFSET               0x92
#define YEE0_REG_YEE_CUSTOMFLT_ALL0_MASK                 0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL1_OFFSET               0x92
#define YEE0_REG_YEE_CUSTOMFLT_ALL1_MASK                 0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL2_OFFSET               0x94
#define YEE0_REG_YEE_CUSTOMFLT_ALL2_MASK                 0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL3_OFFSET               0x94
#define YEE0_REG_YEE_CUSTOMFLT_ALL3_MASK                 0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL4_OFFSET               0x96
#define YEE0_REG_YEE_CUSTOMFLT_ALL4_MASK                 0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL5_OFFSET               0x96
#define YEE0_REG_YEE_CUSTOMFLT_ALL5_MASK                 0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL6_OFFSET               0x98
#define YEE0_REG_YEE_CUSTOMFLT_ALL6_MASK                 0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ0_OFFSET                0xA0
#define YEE0_REG_YEE_CUSTOMFLT_NZ0_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ1_OFFSET                0xA0
#define YEE0_REG_YEE_CUSTOMFLT_NZ1_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ2_OFFSET                0xA2
#define YEE0_REG_YEE_CUSTOMFLT_NZ2_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ3_OFFSET                0xA2
#define YEE0_REG_YEE_CUSTOMFLT_NZ3_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ4_OFFSET                0xA4
#define YEE0_REG_YEE_CUSTOMFLT_NZ4_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ5_OFFSET                0xA4
#define YEE0_REG_YEE_CUSTOMFLT_NZ5_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ6_OFFSET                0xA6
#define YEE0_REG_YEE_CUSTOMFLT_NZ6_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ7_OFFSET                0xA6
#define YEE0_REG_YEE_CUSTOMFLT_NZ7_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ8_OFFSET                0xA8
#define YEE0_REG_YEE_CUSTOMFLT_NZ8_MASK                  0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ9_OFFSET                0xA8
#define YEE0_REG_YEE_CUSTOMFLT_NZ9_MASK                  0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF0_OFFSET            0xC0
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF0_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF1_OFFSET            0xC0
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF1_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF2_OFFSET            0xC2
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF2_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF3_OFFSET            0xC2
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF3_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF4_OFFSET            0xC4
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF4_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF5_OFFSET            0xC4
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF5_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF6_OFFSET            0xC6
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF6_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF7_OFFSET            0xC6
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF7_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF8_OFFSET            0xC8
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF8_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF9_OFFSET            0xC8
#define YEE0_REG_YEE_CUSTOMFLT_VH_LPF9_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF0_OFFSET           0xD2
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF0_MASK             0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF1_OFFSET           0xD2
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF1_MASK             0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF2_OFFSET           0xD4
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF2_MASK             0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF3_OFFSET           0xD4
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF3_MASK             0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF4_OFFSET           0xD6
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF4_MASK             0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF5_OFFSET           0xD6
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF5_MASK             0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF6_OFFSET           0xD8
#define YEE0_REG_YEE_CUSTOMFLT_ALL_LPF6_MASK             0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF0_OFFSET            0xE0
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF0_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF1_OFFSET            0xE0
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF1_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF2_OFFSET            0xE2
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF2_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF3_OFFSET            0xE2
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF3_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF4_OFFSET            0xE4
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF4_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF5_OFFSET            0xE4
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF5_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF6_OFFSET            0xE6
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF6_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF7_OFFSET            0xE6
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF7_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF8_OFFSET            0xE8
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF8_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF9_OFFSET            0xE8
#define YEE0_REG_YEE_CUSTOMFLT_NZ_LPF9_MASK              0x7F00
#define YEE0_REG_YEE_OVERSHOOT_TH_OFFSET                 0xF8
#define YEE0_REG_YEE_OVERSHOOT_TH_MASK                   0x03FF
#define YEE0_REG_YEE_UNDERSHOOT_TH_OFFSET                0xFA
#define YEE0_REG_YEE_UNDERSHOOT_TH_MASK                  0x03FF
#define YEE1_REG_YEE_COR_SFT_X0_OFFSET                   0x00
#define YEE1_REG_YEE_COR_SFT_X0_MASK                     0x000F
#define YEE1_REG_YEE_COR_SFT_X1_OFFSET                   0x00
#define YEE1_REG_YEE_COR_SFT_X1_MASK                     0x0F00
#define YEE1_REG_YEE_COR_SFT_X2_OFFSET                   0x02
#define YEE1_REG_YEE_COR_SFT_X2_MASK                     0x000F
#define YEE1_REG_YEE_COR_SFT_X3_OFFSET                   0x02
#define YEE1_REG_YEE_COR_SFT_X3_MASK                     0x0F00
#define YEE1_REG_YEE_COR_SFT_X4_OFFSET                   0x04
#define YEE1_REG_YEE_COR_SFT_X4_MASK                     0x000F
#define YEE1_REG_YEE_COR_P0_OFFSET                       0x06
#define YEE1_REG_YEE_COR_P0_MASK                         0x00FF
#define YEE1_REG_YEE_COR_P1_OFFSET                       0x06
#define YEE1_REG_YEE_COR_P1_MASK                         0xFF00
#define YEE1_REG_YEE_COR_P2_OFFSET                       0x08
#define YEE1_REG_YEE_COR_P2_MASK                         0x00FF
#define YEE1_REG_YEE_COR_P3_OFFSET                       0x08
#define YEE1_REG_YEE_COR_P3_MASK                         0xFF00
#define YEE1_REG_YEE_COR_P4_OFFSET                       0x0A
#define YEE1_REG_YEE_COR_P4_MASK                         0x00FF
#define YEE1_REG_YEE_COR_P5_OFFSET                       0x0A
#define YEE1_REG_YEE_COR_P5_MASK                         0xFF00
#define YEE1_REG_YEE_COR_M0_OFFSET                       0x0C
#define YEE1_REG_YEE_COR_M0_MASK                         0x00FF
#define YEE1_REG_YEE_COR_M1_OFFSET                       0x0C
#define YEE1_REG_YEE_COR_M1_MASK                         0xFF00
#define YEE1_REG_YEE_COR_M2_OFFSET                       0x0E
#define YEE1_REG_YEE_COR_M2_MASK                         0x00FF
#define YEE1_REG_YEE_COR_M3_OFFSET                       0x0E
#define YEE1_REG_YEE_COR_M3_MASK                         0xFF00
#define YEE1_REG_YEE_COR_M4_OFFSET                       0x10
#define YEE1_REG_YEE_COR_M4_MASK                         0x00FF
#define YEE1_REG_YEE_COR_M5_OFFSET                       0x10
#define YEE1_REG_YEE_COR_M5_MASK                         0xFF00
#define YEE1_REG_YEE_SCALE_SFT_X0_OFFSET                 0x12
#define YEE1_REG_YEE_SCALE_SFT_X0_MASK                   0x000F
#define YEE1_REG_YEE_SCALE_SFT_X1_OFFSET                 0x12
#define YEE1_REG_YEE_SCALE_SFT_X1_MASK                   0x0F00
#define YEE1_REG_YEE_SCALE_SFT_X2_OFFSET                 0x14
#define YEE1_REG_YEE_SCALE_SFT_X2_MASK                   0x000F
#define YEE1_REG_YEE_SCALE_SFT_X3_OFFSET                 0x14
#define YEE1_REG_YEE_SCALE_SFT_X3_MASK                   0x0F00
#define YEE1_REG_YEE_SCALE_SFT_X4_OFFSET                 0x16
#define YEE1_REG_YEE_SCALE_SFT_X4_MASK                   0x000F
#define YEE1_REG_YEE_SCALE_P0_OFFSET                     0x18
#define YEE1_REG_YEE_SCALE_P0_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_P1_OFFSET                     0x18
#define YEE1_REG_YEE_SCALE_P1_MASK                       0xFF00
#define YEE1_REG_YEE_SCALE_P2_OFFSET                     0x1A
#define YEE1_REG_YEE_SCALE_P2_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_P3_OFFSET                     0x1A
#define YEE1_REG_YEE_SCALE_P3_MASK                       0xFF00
#define YEE1_REG_YEE_SCALE_P4_OFFSET                     0x1C
#define YEE1_REG_YEE_SCALE_P4_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_P5_OFFSET                     0x1C
#define YEE1_REG_YEE_SCALE_P5_MASK                       0xFF00
#define YEE1_REG_YEE_SCALE_M0_OFFSET                     0x1E
#define YEE1_REG_YEE_SCALE_M0_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_M1_OFFSET                     0x1E
#define YEE1_REG_YEE_SCALE_M1_MASK                       0xFF00
#define YEE1_REG_YEE_SCALE_M2_OFFSET                     0x20
#define YEE1_REG_YEE_SCALE_M2_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_M3_OFFSET                     0x20
#define YEE1_REG_YEE_SCALE_M3_MASK                       0xFF00
#define YEE1_REG_YEE_SCALE_M4_OFFSET                     0x22
#define YEE1_REG_YEE_SCALE_M4_MASK                       0x00FF
#define YEE1_REG_YEE_SCALE_M5_OFFSET                     0x22
#define YEE1_REG_YEE_SCALE_M5_MASK                       0xFF00
#define YEE1_REG_YEE_ETC_SFT_X0_OFFSET                   0x24
#define YEE1_REG_YEE_ETC_SFT_X0_MASK                     0x000F
#define YEE1_REG_YEE_ETC_SFT_X1_OFFSET                   0x24
#define YEE1_REG_YEE_ETC_SFT_X1_MASK                     0x0F00
#define YEE1_REG_YEE_ETC_SFT_X2_OFFSET                   0x26
#define YEE1_REG_YEE_ETC_SFT_X2_MASK                     0x000F
#define YEE1_REG_YEE_ETC_SFT_X3_OFFSET                   0x26
#define YEE1_REG_YEE_ETC_SFT_X3_MASK                     0x0F00
#define YEE1_REG_YEE_ETC_SFT_X4_OFFSET                   0x28
#define YEE1_REG_YEE_ETC_SFT_X4_MASK                     0x000F
#define YEE1_REG_YEE_ETC_P0_OFFSET                       0x2A
#define YEE1_REG_YEE_ETC_P0_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_P1_OFFSET                       0x2C
#define YEE1_REG_YEE_ETC_P1_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_P2_OFFSET                       0x2E
#define YEE1_REG_YEE_ETC_P2_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_P3_OFFSET                       0x30
#define YEE1_REG_YEE_ETC_P3_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_P4_OFFSET                       0x32
#define YEE1_REG_YEE_ETC_P4_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_P5_OFFSET                       0x34
#define YEE1_REG_YEE_ETC_P5_MASK                         0x03FF
#define YEE1_REG_Y_CLIP_OFFSET                           0x3A
#define YEE1_REG_Y_CLIP_MASK                             0x0FFF
#define YEE1_REG_YEE_DIR_THL_OFFSET                      0x3C
#define YEE1_REG_YEE_DIR_THL_MASK                        0x00FF
#define YEE1_REG_YEE_DIR_THW_OFFSET                      0x3E
#define YEE1_REG_YEE_DIR_THW_MASK                        0x000F
#define YEE1_REG_YEE_COR_PGAIN_OFFSET                    0x40
#define YEE1_REG_YEE_COR_PGAIN_MASK                      0x00FF
#define YEE1_REG_YEE_COR_MGAIN_OFFSET                    0x40
#define YEE1_REG_YEE_COR_MGAIN_MASK                      0xFF00
#define YEE1_REG_YEE_SCL_PGAIN_OFFSET                    0x42
#define YEE1_REG_YEE_SCL_PGAIN_MASK                      0x03FF
#define YEE1_REG_YEE_SCL_MGAIN_OFFSET                    0x44
#define YEE1_REG_YEE_SCL_MGAIN_MASK                      0x03FF
#define YEE1_REG_YEE_COF_ALL_OFFSET                      0x46
#define YEE1_REG_YEE_COF_ALL_MASK                        0x03FF
#define YEE1_REG_YEE_COF_DIR_OFFSET                      0x48
#define YEE1_REG_YEE_COF_DIR_MASK                        0x03FF
#define YEE1_REG_YEE_DTL_EN_OFFSET                       0x4A
#define YEE1_REG_YEE_DTL_EN_MASK                         0x0001
#define YEE1_REG_YNR_EE_EN_OFFSET                        0x4A
#define YEE1_REG_YNR_EE_EN_MASK                          0x0004
#define YEE1_REG_YEE_DTL_THL_OFFSET                      0x4C
#define YEE1_REG_YEE_DTL_THL_MASK                        0x0FFF
#define YEE1_REG_YEE_DTL_THW_OFFSET                      0x4C
#define YEE1_REG_YEE_DTL_THW_MASK                        0xF000
#define YEE1_REG_YNR_ORIENT_OFFSET                       0x4E
#define YEE1_REG_YNR_ORIENT_MASK                         0x0007
#define YEE1_REG_YNR_DG_EN_OFFSET                        0x4E
#define YEE1_REG_YNR_DG_EN_MASK                          0x0008
#define YEE1_REG_YNR_OFFSET_X_OFFSET                     0x50
#define YEE1_REG_YNR_OFFSET_X_MASK                       0x1FFF
#define YEE1_REG_YNR_OFFSET_Y_OFFSET                     0x52
#define YEE1_REG_YNR_OFFSET_Y_MASK                       0x1FFF
#define YEE1_REG_YNR_CEN_X_OFFSET                        0x54
#define YEE1_REG_YNR_CEN_X_MASK                          0x1FFF
#define YEE1_REG_YNR_CEN_Y_OFFSET                        0x56
#define YEE1_REG_YNR_CEN_Y_MASK                          0x1FFF
#define YEE1_REG_YNR_RATE_X_OFFSET                       0x58
#define YEE1_REG_YNR_RATE_X_MASK                         0x00FF
#define YEE1_REG_YNR_RATE_Y_OFFSET                       0x58
#define YEE1_REG_YNR_RATE_Y_MASK                         0xFF00
#define YEE1_REG_YNR_EE_VGAIN_OFFSET                     0x5A
#define YEE1_REG_YNR_EE_VGAIN_MASK                       0x00FF
#define YEE1_REG_YNR_EE_HGAIN_OFFSET                     0x5A
#define YEE1_REG_YNR_EE_HGAIN_MASK                       0xFF00
#define YEE1_REG_YNR_EE_NGAIN_OFFSET                     0x5C
#define YEE1_REG_YNR_EE_NGAIN_MASK                       0x00FF
#define YEE1_REG_YNR_EE_ZGAIN_OFFSET                     0x5C
#define YEE1_REG_YNR_EE_ZGAIN_MASK                       0xFF00
#define YEE1_REG_YNR_DIST_SFT_X0_OFFSET                  0x5E
#define YEE1_REG_YNR_DIST_SFT_X0_MASK                    0x000F
#define YEE1_REG_YNR_DIST_SFT_X1_OFFSET                  0x5E
#define YEE1_REG_YNR_DIST_SFT_X1_MASK                    0x0F00
#define YEE1_REG_YNR_DIST_SFT_X2_OFFSET                  0x60
#define YEE1_REG_YNR_DIST_SFT_X2_MASK                    0x000F
#define YEE1_REG_YNR_DIST_SFT_X3_OFFSET                  0x60
#define YEE1_REG_YNR_DIST_SFT_X3_MASK                    0x0F00
#define YEE1_REG_YNR_DIST_SFT_X4_OFFSET                  0x62
#define YEE1_REG_YNR_DIST_SFT_X4_MASK                    0x000F
#define YEE1_REG_YNR_DIST_LUT_Y0_OFFSET                  0x64
#define YEE1_REG_YNR_DIST_LUT_Y0_MASK                    0x00FF
#define YEE1_REG_YNR_DIST_LUT_Y1_OFFSET                  0x64
#define YEE1_REG_YNR_DIST_LUT_Y1_MASK                    0xFF00
#define YEE1_REG_YNR_DIST_LUT_Y2_OFFSET                  0x66
#define YEE1_REG_YNR_DIST_LUT_Y2_MASK                    0x00FF
#define YEE1_REG_YNR_DIST_LUT_Y3_OFFSET                  0x66
#define YEE1_REG_YNR_DIST_LUT_Y3_MASK                    0xFF00
#define YEE1_REG_YNR_DIST_LUT_Y4_OFFSET                  0x68
#define YEE1_REG_YNR_DIST_LUT_Y4_MASK                    0x00FF
#define YEE1_REG_YNR_DIST_LUT_Y5_OFFSET                  0x68
#define YEE1_REG_YNR_DIST_LUT_Y5_MASK                    0xFF00
#define YEE1_REG_YEE_SBL_SFT_OFFSET                      0x70
#define YEE1_REG_YEE_SBL_SFT_MASK                        0x000F
#define YEE1_REG_YEE_SBL_SFT_X0_OFFSET                   0x72
#define YEE1_REG_YEE_SBL_SFT_X0_MASK                     0x000F
#define YEE1_REG_YEE_SBL_SFT_X1_OFFSET                   0x72
#define YEE1_REG_YEE_SBL_SFT_X1_MASK                     0x0F00
#define YEE1_REG_YEE_SBL_SFT_X2_OFFSET                   0x74
#define YEE1_REG_YEE_SBL_SFT_X2_MASK                     0x000F
#define YEE1_REG_YEE_SBL_SFT_X3_OFFSET                   0x74
#define YEE1_REG_YEE_SBL_SFT_X3_MASK                     0x0F00
#define YEE1_REG_YEE_SBL_SFT_X4_OFFSET                   0x76
#define YEE1_REG_YEE_SBL_SFT_X4_MASK                     0x000F
#define YEE1_REG_YEE_SBL_LUT_Y0_OFFSET                   0x78
#define YEE1_REG_YEE_SBL_LUT_Y0_MASK                     0x00FF
#define YEE1_REG_YEE_SBL_LUT_Y1_OFFSET                   0x78
#define YEE1_REG_YEE_SBL_LUT_Y1_MASK                     0xFF00
#define YEE1_REG_YEE_SBL_LUT_Y2_OFFSET                   0x7A
#define YEE1_REG_YEE_SBL_LUT_Y2_MASK                     0x00FF
#define YEE1_REG_YEE_SBL_LUT_Y3_OFFSET                   0x7A
#define YEE1_REG_YEE_SBL_LUT_Y3_MASK                     0xFF00
#define YEE1_REG_YEE_SBL_LUT_Y4_OFFSET                   0x7C
#define YEE1_REG_YEE_SBL_LUT_Y4_MASK                     0x00FF
#define YEE1_REG_YEE_SBL_LUT_Y5_OFFSET                   0x7C
#define YEE1_REG_YEE_SBL_LUT_Y5_MASK                     0xFF00
#define YEE1_REG_YEE_SBL2_SFT_OFFSET                     0x80
#define YEE1_REG_YEE_SBL2_SFT_MASK                       0x000F
#define YEE1_REG_YEE_SBL2_SFT_X0_OFFSET                  0x82
#define YEE1_REG_YEE_SBL2_SFT_X0_MASK                    0x000F
#define YEE1_REG_YEE_SBL2_SFT_X1_OFFSET                  0x82
#define YEE1_REG_YEE_SBL2_SFT_X1_MASK                    0x0F00
#define YEE1_REG_YEE_SBL2_SFT_X2_OFFSET                  0x84
#define YEE1_REG_YEE_SBL2_SFT_X2_MASK                    0x000F
#define YEE1_REG_YEE_SBL2_SFT_X3_OFFSET                  0x84
#define YEE1_REG_YEE_SBL2_SFT_X3_MASK                    0x0F00
#define YEE1_REG_YEE_SBL2_SFT_X4_OFFSET                  0x86
#define YEE1_REG_YEE_SBL2_SFT_X4_MASK                    0x000F
#define YEE1_REG_YEE_SBL2_LUT_Y0_OFFSET                  0x88
#define YEE1_REG_YEE_SBL2_LUT_Y0_MASK                    0x00FF
#define YEE1_REG_YEE_SBL2_LUT_Y1_OFFSET                  0x88
#define YEE1_REG_YEE_SBL2_LUT_Y1_MASK                    0xFF00
#define YEE1_REG_YEE_SBL2_LUT_Y2_OFFSET                  0x8A
#define YEE1_REG_YEE_SBL2_LUT_Y2_MASK                    0x00FF
#define YEE1_REG_YEE_SBL2_LUT_Y3_OFFSET                  0x8A
#define YEE1_REG_YEE_SBL2_LUT_Y3_MASK                    0xFF00
#define YEE1_REG_YEE_SBL2_LUT_Y4_OFFSET                  0x8C
#define YEE1_REG_YEE_SBL2_LUT_Y4_MASK                    0x00FF
#define YEE1_REG_YEE_SBL2_LUT_Y5_OFFSET                  0x8C
#define YEE1_REG_YEE_SBL2_LUT_Y5_MASK                    0xFF00
#define YEE1_REG_Y2ES_EDGE_LMTP_OFFSET                   0xAA
#define YEE1_REG_Y2ES_EDGE_LMTP_MASK                     0x0FFF
#define YEE1_REG_Y2ES_EDGE_LMTM_OFFSET                   0xAC
#define YEE1_REG_Y2ES_EDGE_LMTM_MASK                     0x0FFF
#define YEE1_REG_DIR_SEL_OFFSET                          0xAE
#define YEE1_REG_DIR_SEL_MASK                            0x0001
#define YEE1_REG_YEE_LPF_Y_OFFSET                        0xAE
#define YEE1_REG_YEE_LPF_Y_MASK                          0x0002
#define YEE1_REG_DIR_EDGE_CTL_EN_OFFSET                  0xAE
#define YEE1_REG_DIR_EDGE_CTL_EN_MASK                    0x0008
#define YEE1_REG_YEE_DERING_EN_OFFSET                    0xAE
#define YEE1_REG_YEE_DERING_EN_MASK                      0x0010
#define YEE1_REG_YEE_MOT_EN_OFFSET                       0xAE
#define YEE1_REG_YEE_MOT_EN_MASK                         0x0020
#define YEE1_REG_YEE_ETC_M0_OFFSET                       0xB0
#define YEE1_REG_YEE_ETC_M0_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_M1_OFFSET                       0xB2
#define YEE1_REG_YEE_ETC_M1_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_M2_OFFSET                       0xB4
#define YEE1_REG_YEE_ETC_M2_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_M3_OFFSET                       0xB6
#define YEE1_REG_YEE_ETC_M3_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_M4_OFFSET                       0xB8
#define YEE1_REG_YEE_ETC_M4_MASK                         0x03FF
#define YEE1_REG_YEE_ETC_M5_OFFSET                       0xBA
#define YEE1_REG_YEE_ETC_M5_MASK                         0x03FF
#define YEE2_REG_YEE_LPF_DEDGE_GAIN_OFFSET               0x00
#define YEE2_REG_YEE_LPF_DEDGE_GAIN_MASK                 0x00FF
#define YEE2_REG_YEE_LPF_AEDGE_GAIN_OFFSET               0x00
#define YEE2_REG_YEE_LPF_AEDGE_GAIN_MASK                 0xFF00
#define YEE2_REG_YEE_COF_ALL_LPF_OFFSET                  0x02
#define YEE2_REG_YEE_COF_ALL_LPF_MASK                    0x03FF
#define YEE2_REG_YEE_COF_DIR_LPF_OFFSET                  0x04
#define YEE2_REG_YEE_COF_DIR_LPF_MASK                    0x03FF
#define YEE2_REG_YEE_COR1_ALL_OFFSET                     0x06
#define YEE2_REG_YEE_COR1_ALL_MASK                       0x003F
#define YEE2_REG_YEE_COR1_ALL_LPF_OFFSET                 0x06
#define YEE2_REG_YEE_COR1_ALL_LPF_MASK                   0x3F00
#define YEE2_REG_YEE_COR1_DIR_OFFSET                     0x08
#define YEE2_REG_YEE_COR1_DIR_MASK                       0x003F
#define YEE2_REG_YEE_COR1_DIR_LPF_OFFSET                 0x08
#define YEE2_REG_YEE_COR1_DIR_LPF_MASK                   0x3F00
#define YEE2_REG_YEE_FIL_SFT_OFFSET                      0x0A
#define YEE2_REG_YEE_FIL_SFT_MASK                        0x0007
#define YEE2_REG_YEE_FIL_CLP_MIN_OFFSET                  0x0A
#define YEE2_REG_YEE_FIL_CLP_MIN_MASK                    0x00F0
#define YEE2_REG_YEE_FIL_CLP_MAX_OFFSET                  0x0A
#define YEE2_REG_YEE_FIL_CLP_MAX_MASK                    0x0F00
#define YEE2_REG_YEE_FIL_RATIO_OFFSET                    0x0A
#define YEE2_REG_YEE_FIL_RATIO_MASK                      0x3000
#define YEE2_REG_YEE_FIL_CENTER_OFFSET                   0x0C
#define YEE2_REG_YEE_FIL_CENTER_MASK                     0x000F
#define YEE2_REG_EDGE_ETC_LV_BASE_OFFSET                 0x0E
#define YEE2_REG_EDGE_ETC_LV_BASE_MASK                   0x0007
#define YEE2_REG_YNR_EE_VGAIN_LP_OFFSET                  0x10
#define YEE2_REG_YNR_EE_VGAIN_LP_MASK                    0x00FF
#define YEE2_REG_YNR_EE_HGAIN_LP_OFFSET                  0x10
#define YEE2_REG_YNR_EE_HGAIN_LP_MASK                    0xFF00
#define YEE2_REG_YNR_EE_NGAIN_LP_OFFSET                  0x12
#define YEE2_REG_YNR_EE_NGAIN_LP_MASK                    0x00FF
#define YEE2_REG_YNR_EE_ZGAIN_LP_OFFSET                  0x12
#define YEE2_REG_YNR_EE_ZGAIN_LP_MASK                    0xFF00
#define YEE2_REG_YEE_COR1_MOT_GAIN0_OFFSET               0x62
#define YEE2_REG_YEE_COR1_MOT_GAIN0_MASK                 0x00FF
#define YEE2_REG_YEE_COR1_MOT_GAIN14_OFFSET              0x70
#define YEE2_REG_YEE_COR1_MOT_GAIN14_MASK                0x00FF
#define YEE2_REG_YEE_DTL_X0_OFFSET                       0x72
#define YEE2_REG_YEE_DTL_X0_MASK                         0x000F
#define YEE2_REG_YEE_DTL_X1_OFFSET                       0x72
#define YEE2_REG_YEE_DTL_X1_MASK                         0x00F0
#define YEE2_REG_YEE_DTL_X2_OFFSET                       0x72
#define YEE2_REG_YEE_DTL_X2_MASK                         0x0F00
#define YEE2_REG_YEE_DTL_X3_OFFSET                       0x72
#define YEE2_REG_YEE_DTL_X3_MASK                         0xF000
#define YEE2_REG_YEE_DTL_X4_OFFSET                       0x74
#define YEE2_REG_YEE_DTL_X4_MASK                         0x000F
#define YEE2_REG_YEE_DTL_Y0_OFFSET                       0x76
#define YEE2_REG_YEE_DTL_Y0_MASK                         0x00FF
#define YEE2_REG_YEE_DTL_Y1_OFFSET                       0x76
#define YEE2_REG_YEE_DTL_Y1_MASK                         0xFF00
#define YEE2_REG_YEE_DTL_Y2_OFFSET                       0x78
#define YEE2_REG_YEE_DTL_Y2_MASK                         0x00FF
#define YEE2_REG_YEE_DTL_Y3_OFFSET                       0x78
#define YEE2_REG_YEE_DTL_Y3_MASK                         0xFF00
#define YEE2_REG_YEE_DTL_Y4_OFFSET                       0x7A
#define YEE2_REG_YEE_DTL_Y4_MASK                         0x00FF
#define YEE2_REG_YEE_DTL_Y5_OFFSET                       0x7A
#define YEE2_REG_YEE_DTL_Y5_MASK                         0xFF00
#define YEE2_REG_YEE_DIR_OFFA_OFFSET                     0x7C
#define YEE2_REG_YEE_DIR_OFFA_MASK                       0x00FF
#define YEE2_REG_YEE_DIR_OFFDIR_OFFSET                   0x7C
#define YEE2_REG_YEE_DIR_OFFDIR_MASK                     0xFF00
#define YEE2_REG_YEE_GAIN_BYMOT0_OFFSET                  0x80
#define YEE2_REG_YEE_GAIN_BYMOT0_MASK                    0x00FF
#define YEE2_REG_YEE_GAIN_BYMOT14_OFFSET                 0x8E
#define YEE2_REG_YEE_GAIN_BYMOT14_MASK                   0x00FF
#define YEE2_REG_YEE_DTL_OFFSET0_OFFSET                  0x90
#define YEE2_REG_YEE_DTL_OFFSET0_MASK                    0x00FF
#define YEE2_REG_YEE_DTL_OFFSET14_OFFSET                 0x9E
#define YEE2_REG_YEE_DTL_OFFSET14_MASK                   0x00FF
#define YEE2_REG_YEE_MAX_RATIO_OFFSET                    0xA0
#define YEE2_REG_YEE_MAX_RATIO_MASK                      0x00FF
#define YUV_REG_YUV8_NR_EN_OFFSET                        0x00
#define YUV_REG_YUV8_NR_EN_MASK                          0x0001
#define YUV_REG_YUV8_IN_SIGN_OFFSET                      0x00
#define YUV_REG_YUV8_IN_SIGN_MASK                        0x0002
#define YUV_REG_YUV8_NR_MATCH_CNT_OFFSET                 0x02
#define YUV_REG_YUV8_NR_MATCH_CNT_MASK                   0x007F
#define YUV_REG_YUV8_NR_CNT_TH_OFFSET                    0x02
#define YUV_REG_YUV8_NR_CNT_TH_MASK                      0xFF00
#define YUV_REG_YUV8_NR_UTH_OFFSET                       0x04
#define YUV_REG_YUV8_NR_UTH_MASK                         0x03FF
#define YUV_REG_YUV8_NR_VTH_OFFSET                       0x06
#define YUV_REG_YUV8_NR_VTH_MASK                         0x03FF
#define YUV_REG_YUV8_NR_WEI_Y0_OFFSET                    0x08
#define YUV_REG_YUV8_NR_WEI_Y0_MASK                      0x03FF
#define YUV_REG_YUV8_NR_WEI_Y1_OFFSET                    0x0A
#define YUV_REG_YUV8_NR_WEI_Y1_MASK                      0x03FF
#define YUV_REG_YUV8_NR_WEI_Y2_OFFSET                    0x0C
#define YUV_REG_YUV8_NR_WEI_Y2_MASK                      0x03FF
#define YUV_REG_YUV8_NR_WEI_Y3_OFFSET                    0x0E
#define YUV_REG_YUV8_NR_WEI_Y3_MASK                      0x03FF
#define YUV_REG_YUV8_NR_WEI_Y4_OFFSET                    0x10
#define YUV_REG_YUV8_NR_WEI_Y4_MASK                      0x03FF
#define YUV_REG_YUV8_NR_WEI_Y5_OFFSET                    0x12
#define YUV_REG_YUV8_NR_WEI_Y5_MASK                      0x03FF
#define YUV_REG_ADJ_UV_BY_Y_EN_OFFSET                    0x40
#define YUV_REG_ADJ_UV_BY_Y_EN_MASK                      0x0001
#define YUV_REG_ADJ_YUV_EN_OFFSET                        0x40
#define YUV_REG_ADJ_YUV_EN_MASK                          0x0002
#define YUV_REG_ADJ_UV_BY_S_OPT_OFFSET                   0x40
#define YUV_REG_ADJ_UV_BY_S_OPT_MASK                     0x000C
#define YUV_REG_ADJ_Y_OPT_OFFSET                         0x40
#define YUV_REG_ADJ_Y_OPT_MASK                           0x0010
#define YUV_REG_ADJ_YUV_OPT_OFFSET                       0x40
#define YUV_REG_ADJ_YUV_OPT_MASK                         0x0060
#define YUV_REG_ADJ_YUV_IN_SIGN_OFFSET                   0x40
#define YUV_REG_ADJ_YUV_IN_SIGN_MASK                     0x0080
#define YUV_REG_ADJ_UV_BY_Y_SFT_X0_OFFSET                0x42
#define YUV_REG_ADJ_UV_BY_Y_SFT_X0_MASK                  0x000F
#define YUV_REG_ADJ_UV_BY_Y_SFT_X1_OFFSET                0x42
#define YUV_REG_ADJ_UV_BY_Y_SFT_X1_MASK                  0x00F0
#define YUV_REG_ADJ_UV_BY_Y_SFT_X2_OFFSET                0x42
#define YUV_REG_ADJ_UV_BY_Y_SFT_X2_MASK                  0x0F00
#define YUV_REG_ADJ_UV_BY_Y_SFT_X3_OFFSET                0x42
#define YUV_REG_ADJ_UV_BY_Y_SFT_X3_MASK                  0xF000
#define YUV_REG_ADJ_UV_BY_Y_SFT_X4_OFFSET                0x44
#define YUV_REG_ADJ_UV_BY_Y_SFT_X4_MASK                  0x000F
#define YUV_REG_ADJ_UV_BY_UV_SFT_X0_OFFSET               0x44
#define YUV_REG_ADJ_UV_BY_UV_SFT_X0_MASK                 0x00F0
#define YUV_REG_ADJ_UV_BY_UV_SFT_X1_OFFSET               0x44
#define YUV_REG_ADJ_UV_BY_UV_SFT_X1_MASK                 0x0F00
#define YUV_REG_ADJ_UV_BY_UV_SFT_X2_OFFSET               0x44
#define YUV_REG_ADJ_UV_BY_UV_SFT_X2_MASK                 0xF000
#define YUV_REG_ADJ_UV_BY_UV_SFT_X3_OFFSET               0x46
#define YUV_REG_ADJ_UV_BY_UV_SFT_X3_MASK                 0x000F
#define YUV_REG_ADJ_UV_BY_UV_SFT_X4_OFFSET               0x46
#define YUV_REG_ADJ_UV_BY_UV_SFT_X4_MASK                 0x00F0
#define YUV_REG_ADJ_YUV_Y_SFT_X0_OFFSET                  0x46
#define YUV_REG_ADJ_YUV_Y_SFT_X0_MASK                    0x0F00
#define YUV_REG_ADJ_YUV_Y_SFT_X1_OFFSET                  0x46
#define YUV_REG_ADJ_YUV_Y_SFT_X1_MASK                    0xF000
#define YUV_REG_ADJ_YUV_Y_SFT_X2_OFFSET                  0x48
#define YUV_REG_ADJ_YUV_Y_SFT_X2_MASK                    0x000F
#define YUV_REG_ADJ_YUV_Y_SFT_X3_OFFSET                  0x48
#define YUV_REG_ADJ_YUV_Y_SFT_X3_MASK                    0x00F0
#define YUV_REG_ADJ_YUV_Y_SFT_X4_OFFSET                  0x48
#define YUV_REG_ADJ_YUV_Y_SFT_X4_MASK                    0x0F00
#define YUV_REG_ADJ_YUV_UV_SFT_X0_OFFSET                 0x48
#define YUV_REG_ADJ_YUV_UV_SFT_X0_MASK                   0xF000
#define YUV_REG_ADJ_YUV_UV_SFT_X1_OFFSET                 0x4A
#define YUV_REG_ADJ_YUV_UV_SFT_X1_MASK                   0x000F
#define YUV_REG_ADJ_YUV_UV_SFT_X2_OFFSET                 0x4A
#define YUV_REG_ADJ_YUV_UV_SFT_X2_MASK                   0x00F0
#define YUV_REG_ADJ_YUV_UV_SFT_X3_OFFSET                 0x4A
#define YUV_REG_ADJ_YUV_UV_SFT_X3_MASK                   0x0F00
#define YUV_REG_ADJ_YUV_UV_SFT_X4_OFFSET                 0x4A
#define YUV_REG_ADJ_YUV_UV_SFT_X4_MASK                   0xF000
#define YUV_REG_ADJ_U_BY_Y_TBL_Y0_OFFSET                 0x4C
#define YUV_REG_ADJ_U_BY_Y_TBL_Y0_MASK                   0x00FF
#define YUV_REG_ADJ_U_BY_Y_TBL_Y1_OFFSET                 0x4C
#define YUV_REG_ADJ_U_BY_Y_TBL_Y1_MASK                   0xFF00
#define YUV_REG_ADJ_U_BY_Y_TBL_Y2_OFFSET                 0x4E
#define YUV_REG_ADJ_U_BY_Y_TBL_Y2_MASK                   0x00FF
#define YUV_REG_ADJ_U_BY_Y_TBL_Y3_OFFSET                 0x4E
#define YUV_REG_ADJ_U_BY_Y_TBL_Y3_MASK                   0xFF00
#define YUV_REG_ADJ_U_BY_Y_TBL_Y4_OFFSET                 0x50
#define YUV_REG_ADJ_U_BY_Y_TBL_Y4_MASK                   0x00FF
#define YUV_REG_ADJ_U_BY_Y_TBL_Y5_OFFSET                 0x50
#define YUV_REG_ADJ_U_BY_Y_TBL_Y5_MASK                   0xFF00
#define YUV_REG_ADJ_V_BY_Y_TBL_Y0_OFFSET                 0x52
#define YUV_REG_ADJ_V_BY_Y_TBL_Y0_MASK                   0x00FF
#define YUV_REG_ADJ_V_BY_Y_TBL_Y1_OFFSET                 0x52
#define YUV_REG_ADJ_V_BY_Y_TBL_Y1_MASK                   0xFF00
#define YUV_REG_ADJ_V_BY_Y_TBL_Y2_OFFSET                 0x54
#define YUV_REG_ADJ_V_BY_Y_TBL_Y2_MASK                   0x00FF
#define YUV_REG_ADJ_V_BY_Y_TBL_Y3_OFFSET                 0x54
#define YUV_REG_ADJ_V_BY_Y_TBL_Y3_MASK                   0xFF00
#define YUV_REG_ADJ_V_BY_Y_TBL_Y4_OFFSET                 0x56
#define YUV_REG_ADJ_V_BY_Y_TBL_Y4_MASK                   0x00FF
#define YUV_REG_ADJ_V_BY_Y_TBL_Y5_OFFSET                 0x56
#define YUV_REG_ADJ_V_BY_Y_TBL_Y5_MASK                   0xFF00
#define YUV_REG_ADJ_U_BY_UV_TBL_Y0_OFFSET                0x58
#define YUV_REG_ADJ_U_BY_UV_TBL_Y0_MASK                  0x00FF
#define YUV_REG_ADJ_U_BY_UV_TBL_Y1_OFFSET                0x58
#define YUV_REG_ADJ_U_BY_UV_TBL_Y1_MASK                  0xFF00
#define YUV_REG_ADJ_U_BY_UV_TBL_Y2_OFFSET                0x5A
#define YUV_REG_ADJ_U_BY_UV_TBL_Y2_MASK                  0x00FF
#define YUV_REG_ADJ_U_BY_UV_TBL_Y3_OFFSET                0x5A
#define YUV_REG_ADJ_U_BY_UV_TBL_Y3_MASK                  0xFF00
#define YUV_REG_ADJ_U_BY_UV_TBL_Y4_OFFSET                0x5C
#define YUV_REG_ADJ_U_BY_UV_TBL_Y4_MASK                  0x00FF
#define YUV_REG_ADJ_U_BY_UV_TBL_Y5_OFFSET                0x5C
#define YUV_REG_ADJ_U_BY_UV_TBL_Y5_MASK                  0xFF00
#define YUV_REG_ADJ_V_BY_UV_TBL_Y0_OFFSET                0x5E
#define YUV_REG_ADJ_V_BY_UV_TBL_Y0_MASK                  0x00FF
#define YUV_REG_ADJ_V_BY_UV_TBL_Y1_OFFSET                0x5E
#define YUV_REG_ADJ_V_BY_UV_TBL_Y1_MASK                  0xFF00
#define YUV_REG_ADJ_V_BY_UV_TBL_Y2_OFFSET                0x60
#define YUV_REG_ADJ_V_BY_UV_TBL_Y2_MASK                  0x00FF
#define YUV_REG_ADJ_V_BY_UV_TBL_Y3_OFFSET                0x60
#define YUV_REG_ADJ_V_BY_UV_TBL_Y3_MASK                  0xFF00
#define YUV_REG_ADJ_V_BY_UV_TBL_Y4_OFFSET                0x62
#define YUV_REG_ADJ_V_BY_UV_TBL_Y4_MASK                  0x00FF
#define YUV_REG_ADJ_V_BY_UV_TBL_Y5_OFFSET                0x62
#define YUV_REG_ADJ_V_BY_UV_TBL_Y5_MASK                  0xFF00
#define YUV_REG_ADJ_YUV_Y_TBL_Y0_OFFSET                  0x64
#define YUV_REG_ADJ_YUV_Y_TBL_Y0_MASK                    0x00FF
#define YUV_REG_ADJ_YUV_Y_TBL_Y1_OFFSET                  0x64
#define YUV_REG_ADJ_YUV_Y_TBL_Y1_MASK                    0xFF00
#define YUV_REG_ADJ_YUV_Y_TBL_Y2_OFFSET                  0x66
#define YUV_REG_ADJ_YUV_Y_TBL_Y2_MASK                    0x00FF
#define YUV_REG_ADJ_YUV_Y_TBL_Y3_OFFSET                  0x66
#define YUV_REG_ADJ_YUV_Y_TBL_Y3_MASK                    0xFF00
#define YUV_REG_ADJ_YUV_Y_TBL_Y4_OFFSET                  0x68
#define YUV_REG_ADJ_YUV_Y_TBL_Y4_MASK                    0x00FF
#define YUV_REG_ADJ_YUV_Y_TBL_Y5_OFFSET                  0x68
#define YUV_REG_ADJ_YUV_Y_TBL_Y5_MASK                    0xFF00
#define YUV_REG_ADJ_YUV_UV_TBL_Y0_OFFSET                 0x6A
#define YUV_REG_ADJ_YUV_UV_TBL_Y0_MASK                   0x00FF
#define YUV_REG_ADJ_YUV_UV_TBL_Y1_OFFSET                 0x6A
#define YUV_REG_ADJ_YUV_UV_TBL_Y1_MASK                   0xFF00
#define YUV_REG_ADJ_YUV_UV_TBL_Y2_OFFSET                 0x6C
#define YUV_REG_ADJ_YUV_UV_TBL_Y2_MASK                   0x00FF
#define YUV_REG_ADJ_YUV_UV_TBL_Y3_OFFSET                 0x6C
#define YUV_REG_ADJ_YUV_UV_TBL_Y3_MASK                   0xFF00
#define YUV_REG_ADJ_YUV_UV_TBL_Y4_OFFSET                 0x6E
#define YUV_REG_ADJ_YUV_UV_TBL_Y4_MASK                   0x00FF
#define YUV_REG_ADJ_YUV_UV_TBL_Y5_OFFSET                 0x6E
#define YUV_REG_ADJ_YUV_UV_TBL_Y5_MASK                   0xFF00
#define YUV_REG_CORING_UV_BY_UV0_OFFSET                  0x70
#define YUV_REG_CORING_UV_BY_UV0_MASK                    0x00FF
#define YUV_REG_CORING_UV_BY_UV1_OFFSET                  0x70
#define YUV_REG_CORING_UV_BY_UV1_MASK                    0xFF00
#define YUV_REG_CORING_UV_BY_UV2_OFFSET                  0x72
#define YUV_REG_CORING_UV_BY_UV2_MASK                    0x00FF
#define YUV_REG_CORING_UV_BY_UV3_OFFSET                  0x72
#define YUV_REG_CORING_UV_BY_UV3_MASK                    0xFF00
#define YUV_REG_CORING_UV_BY_UV4_OFFSET                  0x74
#define YUV_REG_CORING_UV_BY_UV4_MASK                    0x00FF
#define YUV_REG_CORING_UV_BY_UV5_OFFSET                  0x74
#define YUV_REG_CORING_UV_BY_UV5_MASK                    0xFF00
#define YUV_REG_YUV_GAMMA_EN_OFFSET                      0x80
#define YUV_REG_YUV_GAMMA_EN_MASK                        0x0001
#define YUV_REG_YUV_GAMMA_CBCR_OFFSET                    0x80
#define YUV_REG_YUV_GAMMA_CBCR_MASK                      0x0002
#define YUV_REG_YUV_GAMMA_MAX_EN_OFFSET                  0x96
#define YUV_REG_YUV_GAMMA_MAX_EN_MASK                    0x0001
#define YUV_REG_YUV_GAMMA_MAX_Y_OFFSET                   0x98
#define YUV_REG_YUV_GAMMA_MAX_Y_MASK                     0x03FF
#define YUV_REG_YUV_GAMMA_MAX_U_OFFSET                   0x9A
#define YUV_REG_YUV_GAMMA_MAX_U_MASK                     0x01FF
#define YUV_REG_YUV_GAMMA_MAX_V_OFFSET                   0x9C
#define YUV_REG_YUV_GAMMA_MAX_V_MASK                     0x01FF
#define YUV_REG_YC10UVM10_EN_OFFSET                      0xC0
#define YUV_REG_YC10UVM10_EN_MASK                        0x0001
#define YUV_REG_CBCR_MODE_OFFSET                         0xC0
#define YUV_REG_CBCR_MODE_MASK                           0x0002
#define YUV_REG_YC_OFFSET_OFFSET                         0xC2
#define YUV_REG_YC_OFFSET_MASK                           0x00FF
#define YUV_REG_YC_GAIN_OFFSET                           0xC4
#define YUV_REG_YC_GAIN_MASK                             0x007F
#define YUV_REG_UV_M22_OFFSET                            0xC6
#define YUV_REG_UV_M22_MASK                              0x00FF
#define YUV_REG_UV_M23_OFFSET                            0xC8
#define YUV_REG_UV_M23_MASK                              0x00FF
#define YUV_REG_UV_M32_OFFSET                            0xCA
#define YUV_REG_UV_M32_MASK                              0x00FF
#define YUV_REG_UV_M33_OFFSET                            0xCC
#define YUV_REG_UV_M33_MASK                              0x00FF
#define YUV_REG_MIX_EN_OFFSET                            0xD0
#define YUV_REG_MIX_EN_MASK                              0x0001
#define YUV_REG_PREOFFSET_OFFSET                         0xD0
#define YUV_REG_PREOFFSET_MASK                           0x0002
#define YUV_REG_DITHERING_MODE_OFFSET                    0xD0
#define YUV_REG_DITHERING_MODE_MASK                      0x0004
#define YUV_REG_M_11_OFFSET                              0xD2
#define YUV_REG_M_11_MASK                                0x03FF
#define YUV_REG_M_12_OFFSET                              0xD4
#define YUV_REG_M_12_MASK                                0x03FF
#define YUV_REG_M_13_OFFSET                              0xD6
#define YUV_REG_M_13_MASK                                0x03FF
#define YUV_REG_M_21_OFFSET                              0xD8
#define YUV_REG_M_21_MASK                                0x03FF
#define YUV_REG_M_22_OFFSET                              0xDA
#define YUV_REG_M_22_MASK                                0x03FF
#define YUV_REG_M_23_OFFSET                              0xDC
#define YUV_REG_M_23_MASK                                0x03FF
#define YUV_REG_M_31_OFFSET                              0xDE
#define YUV_REG_M_31_MASK                                0x03FF
#define YUV_REG_M_32_OFFSET                              0xE0
#define YUV_REG_M_32_MASK                                0x03FF
#define YUV_REG_M_33_OFFSET                              0xE2
#define YUV_REG_M_33_MASK                                0x03FF
#define YUV_REG_Y_OFFSET_OFFSET                          0xE4
#define YUV_REG_Y_OFFSET_MASK                            0x07FF
#define YUV_REG_U_OFFSET_OFFSET                          0xE6
#define YUV_REG_U_OFFSET_MASK                            0x07FF
#define YUV_REG_V_OFFSET_OFFSET                          0xE8
#define YUV_REG_V_OFFSET_MASK                            0x07FF

static int _HalIsp_RegW(ISP_HAL_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end)
{
    int n;
    int nRegs = ((u32)src_end - (u32)src_start) >> 2;

    for (n = 0; n <= nRegs; n++)
    {
        ISP_RegW(hnd, dest + n * 2, 0, src_start[n * 2]);
    }
    return 0;
}

int HalIsp_ApplyOBC_b(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
    static tIspRegIndexTableWM tApplyOBC_b_RegTable[] =
    {
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_DITHER_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_R_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_GR_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_GB_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_B_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_R_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_GR_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_GB_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC_B_GAIN),
    };

    ISP_RegIndexTableWM((void *)hal->isp_gain0_cfg, src, tApplyOBC_b_RegTable, sizeof(tApplyOBC_b_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
    static tIspRegIndexTableWM tApplyOBC_RegTable[] =
    {
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_DITHER_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_R_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_GR_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_GB_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_B_OFST),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_R_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_GR_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_GB_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_OBC0_B_GAIN),
    };

    ISP_RegIndexTableWM((void *)hal->isp_gain0_cfg, src, tApplyOBC_RegTable, sizeof(tApplyOBC_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile infinity6e_reg_isp_dpc *dest = hal->isp_dpc_cfg;
    infinity6e_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
    static tIspRegIndexTableWM tApplyDPC_RegTable_0[] =
    {
        ISP_REG_IDX(DPC_REG_DPC_EN),
        ISP_REG_IDX(DPC_REG_DPC_MODE),
        ISP_REG_IDX(DPC_REG_DPC_EDGE_MODE),
        ISP_REG_IDX(DPC_REG_DPC_LIGHT_EN),
        ISP_REG_IDX(DPC_REG_DPC_DARK_EN),
        ISP_REG_IDX(DPC_REG_DPC_BLEND_EN),
        ISP_REG_IDX(DPC_REG_DPC_TH_R),
        ISP_REG_IDX(DPC_REG_DPC_TH_GR),
        ISP_REG_IDX(DPC_REG_DPC_TH_GB),
        ISP_REG_IDX(DPC_REG_DPC_TH_B),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_LR_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_LGR_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_LGB_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_LB_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_MODE_LOFF),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_DR_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_DGR_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_DGB_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_DB_EN),
        ISP_REG_IDX(DPC_REG_DPC_CLUSTER_MODE_DOFF),
        ISP_REG_IDX(DPC_REG_DPC_NEI_SMOOTH),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_TH),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_SFT_X0),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_SFT_X1),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_SFT_X2),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_SFT_X3),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_SFT_X4),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN0),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN1),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN2),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN3),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN4),
        ISP_REG_IDX(DPC_REG_DPC_NEI_DELTA_GAIN5),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_LR),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_LGR),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_LGB),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_LB),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_LOFF),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_DR),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_DGR),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_DGB),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_DB),
        ISP_REG_IDX(DPC_REG_DPC_COLOR_RATIO_DOFF),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_IN0),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_IN1),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_IN2),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_IN3),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_IN4),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_OUT0),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_OUT1),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_OUT2),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_OUT3),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_OUT4),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE0),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE1),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE2),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE3),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE4),
        ISP_REG_IDX(DPC_REG_DPC_THR_LUT_SLOPE5),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_IN0),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_IN1),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_IN2),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_IN3),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_IN4),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_OUT0),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_OUT1),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_OUT2),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_OUT3),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_OUT4),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE0),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE1),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE2),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE3),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE4),
        ISP_REG_IDX(DPC_REG_DPC_Y_LUT_SLOPE5),
        ISP_REG_IDX(DPC_REG_DPC_SORT_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_R_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_GR_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_GB_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_B_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_1X3_MODE_EN),
        ISP_REG_IDX(DPC_REG_DPC_SORT_LUMTBL_X0),
        ISP_REG_IDX(DPC_REG_DPC_SORT_LUMTBL_X1),
        ISP_REG_IDX(DPC_REG_DPC_SORT_LUMTBL_X2),
        ISP_REG_IDX(DPC_REG_DPC_SORT_LUMTBL_X3),
        ISP_REG_IDX(DPC_REG_DPC_SORT_LUMTBL_X4),
    };

    ISP_RegIndexTableWM((void *)hal->isp_dpc_cfg, src, tApplyDPC_RegTable_0, sizeof(tApplyDPC_RegTable_0) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + DPC_REG_DPC_SORT_LUMTBL_L0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_L0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_L5_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + DPC_REG_DPC_SORT_LUMTBL_D0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_D0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_D5_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + DPC_REG_DPC_SORT_LUMTBL_S0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_S0_OFFSET, (u16 *)src + DPC_REG_DPC_SORT_LUMTBL_S5_OFFSET);
    return 0;
}

int HalIsp_ApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
    static tIspRegIndexTableWM tApplySpikeNR_RegTable[] =
    {
        ISP_REG_IDX(CT_SPK_REG_SPIKE_NR_EN),
        ISP_REG_IDX(CT_SPK_REG_SPIKE_Y_EN),
        ISP_REG_IDX(CT_SPK_REG_SPIKE_NR_COEF),
        ISP_REG_IDX(CT_SPK_REG_P_THRD),
        ISP_REG_IDX(CT_SPK_REG_P_THRD_1),
        ISP_REG_IDX(CT_SPK_REG_P_THRD_2),
        ISP_REG_IDX(CT_SPK_REG_D_11_21_STEP),
        ISP_REG_IDX(CT_SPK_REG_D_31_STEP),
        ISP_REG_IDX(CT_SPK_REG_YP_22_STEP),
        ISP_REG_IDX(CT_SPK_REG_P_THRD_3),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_IN0),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_IN1),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_IN2),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_IN3),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_IN4),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_OUT0),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_OUT1),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_OUT2),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_OUT3),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_OUT4),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE0),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE1),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE2),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE3),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE4),
        ISP_REG_IDX(CT_SPK_REG_SPK_BLEND_SLOPE5),
        ISP_REG_IDX(CT_SPK_REG_SPK_SRCBASE),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT0),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT1),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT2),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT3),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT4),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT5),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT6),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT7),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT8),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT9),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT10),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT11),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT12),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT13),
        ISP_REG_IDX(CT_SPK_REG_SPK_Y_LUT14),
    };

    ISP_RegIndexTableWM((void *)hal->isp_ct_spk_cfg, src, tApplySpikeNR_RegTable, sizeof(tApplySpikeNR_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyDM_RegTable[14] = { {0, 1}, {0, 16}, {2, 15}, {4, 15}, {8, 63}, {12, 127}, {14, 255}, {28, 255}, {30, 255}, {32, 127}, {34, 127}, {36, 127}, {38, 7}, {38, 1792}, };
    u16 nVal;

    nVal = (&pIspShd->isp_ci_cfg)->reg_demosaic_en;
    if ((&pIspShd->isp_ci_cfg)->reg_demosaic_en != 0)
        nVal = 1;
    ISP_RegWM(*(void **)hnd,0xc,nVal,8);
    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x40),(&pIspShd->isp_ci_cfg), tApplyDM_RegTable,0xe);
    return 0;
}

int HalIsp_ApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
    static tIspRegIndexTableWM tApplyGammaC2A_RegTable[] =
    {
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_EN),
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_MAX_EN),
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_MAX_DATA),
    };

    ISP_RegIndexTableWM((void *)hal->isp_pxl1_cfg, src, tApplyGammaC2A_RegTable, sizeof(tApplyGammaC2A_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
    static tIspRegIndexTableWM tApplyANTICT_RegTable[] =
    {
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_EN),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_LPF_EN),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_EN),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_TH),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_SFT),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_TH_OFFSET),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_SHIFT),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT0),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT1),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT2),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT3),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT4),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT5),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT6),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT7),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT8),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT9),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT10),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT11),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT12),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT13),
        ISP_REG_IDX(CT_SPK_REG_CI_ANTI_CT_Y_LUT14),
    };

    ISP_RegIndexTableWM((void *)hal->isp_ct_spk_cfg, src, tApplyANTICT_RegTable, sizeof(tApplyANTICT_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyRGBIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyRGBIR_RegTable[25] = { {0, 4}, {8, 240}, {8, 3840}, {8, 0xF000}, {10, 15}, {12, 4095}, {14, 4095}, {16, 4095}, {18, 4095}, {20, 4095}, {22, 4095}, {24, 4095}, {26, 4095}, {28, 4095}, {30, 4095}, {32, 4095}, {34, 4095}, {36, 4095}, {38, 4095}, {40, 4095}, {42, 4095}, {44, 4095}, {46, 4095}, {50, 4095}, {50, 0xF000}, };

    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x18),&pIspShd->isp_rgbir_cfg, tApplyRGBIR_RegTable,0x19);
    return 0;
}

int HalIsp_ApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_decomp *src = &pIspShd->isp_decomp_cfg;
    static tIspRegIndexTableWM tApplyDECOMP_ISP6_RegTable[] =
    {
        ISP_REG_IDX(DECOMP_REG_DECOMP_EN),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R0_F0),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R0_F1),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R0_F2),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R1_F0),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R1_F1),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R1_F2),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R2_F0),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R2_F1),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R2_F2),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R3_F0),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R3_F1),
        ISP_REG_IDX(DECOMP_REG_DECOMP_R3_F2),
        ISP_REG_IDX(DECOMP_REG_DECOMP_RANGE0),
        ISP_REG_IDX(DECOMP_REG_DECOMP_RANGE1),
        ISP_REG_IDX(DECOMP_REG_DECOMP_RANGE2),
        ISP_REG_IDX(DECOMP_REG_DECOMP_FORMAT),
    };

    ISP_RegIndexTableWM((void *)hal->isp_decomp_cfg, src, tApplyDECOMP_ISP6_RegTable, sizeof(tApplyDECOMP_ISP6_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_gain1 *src = &pIspShdPerFrame->isp_gain1_cfg;
    static tIspRegIndexTableWM tApplyOBCP1_RegTable[] =
    {
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_EN),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_DITHER_EN),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_R_OFST),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_GR_OFST),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_GB_OFST),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_B_OFST),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_R_GAIN),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_GR_GAIN),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_GB_GAIN),
        ISP_REG_IDX(GAIN1_REG_ISP_OBC1_B_GAIN),
    };

    ISP_RegIndexTableWM((void *)hal->isp_gain1_cfg, src, tApplyOBCP1_RegTable, sizeof(tApplyOBCP1_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyGAMA16to16ISP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyGAMAC2C_P1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyLSC_RegTable[6] = {{0, 1}, {0, 2}, {2, 4095}, {4, 4095}, {6, 31}, {8, 255}};
    void *pVirtBankBase;

    pVirtBankBase = *(void **)((int)hnd + 0x1c);
    ISP_RegIndexTableWM(pVirtBankBase,&pIspShd->isp_lsc_cfg, tApplyLSC_RegTable,6);
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x40), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x40), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0xbc));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0xc0), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x13c));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x140), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x140), (u16 *)((u8 *)&(pIspShd->isp_lsc_cfg) + 0x1bc));
    return 0;
}

int HalIsp_ApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile infinity6e_reg_isp_alsc *dest = hal->isp_alsc_cfg;
    infinity6e_reg_isp_alsc *src = &pIspShd->isp_alsc_cfg;
    static tIspRegIndexTableWM tApplyALSC_RegTable[] =
    {
        ISP_REG_IDX(ALSC_REG_EN_ALSC),
        ISP_REG_IDX(ALSC_REG_ALSC_DITHER_EN),
        ISP_REG_IDX(ALSC_REG_ALSC_PORTRAIT_EN),
        ISP_REG_IDX(ALSC_REG_ALSC_OFFSETX),
        ISP_REG_IDX(ALSC_REG_ALSC_OFFSETY),
        ISP_REG_IDX(ALSC_REG_ALSC_GTBL_WIDTH_M1),
        ISP_REG_IDX(ALSC_REG_ALSC_GTBL_HEIGHT_M1),
        ISP_REG_IDX(ALSC_REG_ALSC_GTBL_PITCH),
        ISP_REG_IDX(ALSC_REG_ASYMLSC_SCALE_X),
        ISP_REG_IDX(ALSC_REG_ASYMLSC_SCALE_Y),
    };

    ISP_RegIndexTableWM((void *)hal->isp_alsc_cfg, src, tApplyALSC_RegTable, sizeof(tApplyALSC_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + ALSC_REG_ASYM_DEL_X_LUT_0_OFFSET, (u16 *)src + ALSC_REG_ASYM_DEL_X_LUT_0_OFFSET, (u16 *)src + ALSC_REG_ASYM_DEL_X_LUT_24_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + ALSC_REG_ASYM_DEL_Y_LUT_0_OFFSET, (u16 *)src + ALSC_REG_ASYM_DEL_Y_LUT_0_OFFSET, (u16 *)src + ALSC_REG_ASYM_DEL_Y_LUT_24_OFFSET);
    return 0;
}

int HalIsp_ApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyHDR_RegTable[113] = { {0, 2}, {0, 4}, {0, 8}, {0, 16}, {0, 32}, {2, 0x1FFF}, {4, 1}, {4, 14}, {4, 0x7F00}, {6, 0x3FFF}, {8, 0x3FFF}, {10, 0xFFFF}, {12, 2047}, {12, 0x4000}, {12, 0x8000}, {14, 0xFFFF}, {16, 0x1FFF}, {18, 0x1FFF}, {20, 3}, {20, 12}, {22, 2047}, {24, 2047}, {26, 2047}, {28, 2047}, {30, 2047}, {32, 2047}, {34, 2047}, {36, 2047}, {38, 2047}, {40, 2047}, {42, 2047}, {44, 2047}, {46, 2047}, {48, 2047}, {50, 2047}, {52, 2047}, {86, 3}, {86, 8}, {86, 48}, {86, 192}, {86, 256}, {88, 1023}, {90, 1023}, {92, 0xFFFF}, {94, 511}, {96, 1023}, {98, 1023}, {100, 1023}, {102, 1023}, {104, 1023}, {106, 1023}, {108, 1023}, {110, 1023}, {112, 1023}, {114, 1023}, {116, 1023}, {118, 1023}, {120, 1023}, {122, 1023}, {124, 1023}, {126, 1023}, {128, 4095}, {130, 1023}, {132, 7}, {132, 112}, {132, 1792}, {132, 0x7000}, {134, 7}, {134, 112}, {136, 2047}, {138, 2047}, {140, 2047}, {142, 2047}, {144, 2047}, {146, 2047}, {148, 2047}, {150, 7}, {150, 112}, {150, 1792}, {150, 0x7000}, {152, 7}, {152, 112}, {154, 2047}, {156, 2047}, {158, 2047}, {160, 2047}, {162, 2047}, {164, 2047}, {166, 2047}, {168, 4095}, {170, 0xFFFF}, {172, 0xFFFF}, {174, 0xFFFF}, {176, 0xFFFF}, {178, 4095}, {180, 0xFFFF}, {182, 3}, {184, 0xFFFF}, {186, 3}, {188, 0xFFFF}, {190, 3}, {192, 0xFFFF}, {194, 3}, {196, 0xFFFF}, {198, 0xFFFF}, {200, 0xFFFF}, {202, 0xFFFF}, {212, 0xFFFF}, {214, 0xFFFF}, {216, 0xFFFF}, {218, 0xFFFF}, {220, 0xFFFF}, {230, 0xFFFF}, };

    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x30),&pIspShd->isp_hdr_cfg, tApplyHDR_RegTable,0x71);
    return 0;
}

int HalIsp_ApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
    static tIspRegIndexTableWM tApplyDPC_RegTable[] =
    {
        ISP_REG_IDX(DPC_REG_DEFPIXEL_STILL_EN),
        ISP_REG_IDX(DPC_REG_DEF_PIX_NO),
        ISP_REG_IDX(DPC_REG_DEF_PIX_CROP_X),
        ISP_REG_IDX(DPC_REG_DEF_PIX_CROP_Y),
        ISP_REG_IDX(DPC_REG_DEF_PIX_CROP_X_END),
        ISP_REG_IDX(DPC_REG_DEF_PIX_CROP_Y_END),
    };

    ISP_RegIndexTableWM((void *)hal->isp_dpc_cfg, src, tApplyDPC_RegTable, sizeof(tApplyDPC_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalISP_ApplyShadow(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{

    if (eStage == eIspShdInit)
    {
        HalIsp_ApplyOBC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyDPC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplySpikeNR(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyDM(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyGammaC2A(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyCCM(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyHSV(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyR2Y(hnd, pIspShd, pIspShdPerFrame, eStage);
    }
    else if (eStage == eIspShdRuntime)
    {
        ISP_IQ_WBG_Cfg(hnd, &pIspShd->wbg);
        HalIsp_ApplyDECOMP(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyOBC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyOBCP1(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyLSC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyALSC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyHDR(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplySDC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyDPC(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyANTICT(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyRGBIR(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplySpikeNR(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyDM(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyGammaC2A(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyCCM(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyHSV(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyR2Y(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyYEE(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyADJ_UV(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyMXNR(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyYUV_GAMA(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyYCUVM10(hnd, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyCOLOR_TRANS(hnd, pIspShd, pIspShdPerFrame, eStage);
    }

    return 0;
}

int HalIsp_ApplyWDR_LOC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyWDR_LOC_WDR0_RegTable[12] = { {0, 511}, {2, 511}, {4, 4095}, {6, 4095}, {8, 4095}, {82, 31}, {82, 992}, {82, 0x7C00}, {84, 31}, {84, 992}, {84, 0x7C00}, {86, 511}, };
    static tIspRegIndexTableWM tApplyWDR_LOC_WDR1_RegTable[54] = { {0, 1}, {0, 2}, {0, 4}, {0, 24}, {0, 64}, {0, 512}, {2, 255}, {10, 255}, {12, 4095}, {14, 4095}, {16, 31}, {16, 0x1F00}, {18, 0x1FFF}, {20, 0x1FFF}, {32, 511}, {34, 511}, {36, 511}, {38, 511}, {40, 511}, {42, 511}, {44, 511}, {46, 511}, {48, 511}, {50, 511}, {52, 511}, {54, 511}, {56, 511}, {58, 511}, {60, 511}, {62, 511}, {96, 255}, {96, 0xFF00}, {100, 255}, {100, 0xFF00}, {104, 255}, {106, 4095}, {108, 4095}, {110, 255}, {134, 4095}, {230, 31}, {230, 992}, {230, 0x7C00}, {232, 31}, {232, 992}, {232, 0x7C00}, {234, 31}, {236, 4095}, {238, 4095}, {240, 4095}, {242, 4095}, {244, 4095}, {246, 4095}, {248, 4095}, {250, 4095}, };

    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x38),&pIspShd->isp_wdr0_cfg, tApplyWDR_LOC_WDR0_RegTable,0xc);
    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x3c),&pIspShd->isp_wdr1_cfg, tApplyWDR_LOC_WDR1_RegTable,0x36);
    return 0;
}

int HalIsp_SetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    short sVar1;
    u32 uVar2;
    u16 nVal;
    u16 *puVar3;
    void *pVirtBase;
    int iVar4;
    u32 uVar5;
    u16 nOffset;
    u16 uVar6;
    int iVar7;
    u16 *puVar8;

    if (pTbl == NULL)
    {
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x1)
            CamOsPrintf("[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x3bc);
        return -1;
    }
    if (enWdrType == ISP_WDR_TBL_NL)
    {
        pVirtBase = *(void **)((int)hnd + 0x38);
        iVar4 = 0x80;
    }
    else
    {
        if (enWdrType == ISP_WDR_TBL_SAT)
        {
            pVirtBase = *(void **)((int)hnd + 0x38);
            pTbl = (void *)((int)pTbl + 0x42);
        LAB_00029a26:
            iVar4 = 0;
            do
            {
                sVar1 = (short)iVar4;
                if (iVar4 == 4)
                {
                    ISP_RegWM(pVirtBase,2,(u16)*(u8 *)((int)pTbl + 0x20),0xff);
                }
                else
                {
                    puVar8 = (u16 *)((int)pTbl + iVar4 * 8);
                    nOffset = 2;
                    do
                    {
                        uVar6 = nOffset + 2;
                        ISP_RegWM(pVirtBase,nOffset,*puVar8,0xffff);
                        puVar8 = puVar8 + 1;
                        nOffset = uVar6;
                    } while (uVar6 != 10);
                }
                iVar4 = iVar4 + 1;
                ISP_RegWM(pVirtBase,0,sVar1 + 0x1100,0xffff);
            } while (iVar4 != 5);
            return 0;
        }
        if (enWdrType == ISP_WDR_TBL_FMAP)
        {
            iVar4 = *(int *)((int)hnd + 0x3c);
            puVar3 = (u16 *)((int)pTbl + 0x61);
            *(u8 *)(iVar4 + 0x10c) = 0;
            *(u8 *)(iVar4 + 0x10d) = *(u8 *)(iVar4 + 0x10d) & 0xf0 | 1;
            uVar2 = 0;
            do
            {
                puVar3 = puVar3 + 1;
                nVal = *puVar3;
                uVar5 = uVar2 + 1;
                if (0xffe < nVal)
                    nVal = 0xfff;
                ISP_RegWM(*(void **)((int)hnd + 0x3c),0x82,nVal,0xfff);
                ISP_RegWM(*(void **)((int)hnd + 0x3c),0x80,(u16)uVar2 & 1,0x100);
                ISP_RegWM(*(void **)((int)hnd + 0x3c),0x80,(u16)((uVar2 & 0xffff) >> 1),0xff);
                ISP_RegWM(*(void **)((int)hnd + 0x3c),0x80,1,0x200);
                uVar2 = uVar5;
            } while (uVar5 != 0x100);
            return 0;
        }
        if (enWdrType == ISP_WDR_TBL_ALPHA)
        {
            pVirtBase = *(void **)((int)hnd + 0x3c);
            pTbl = (void *)((int)pTbl + 0x263);
            iVar4 = 0xa2;
        }
        else if (enWdrType == ISP_WDR_TBL_L)
        {
            pVirtBase = *(void **)((int)hnd + 0x3c);
            pTbl = (void *)((int)pTbl + 0x2a5);
            iVar4 = 0xc4;
        }
        else
        {
            pVirtBase = NULL;
            iVar4 = 0;
            if (enWdrType == ISP_WDR_TBL_SAT)
                goto LAB_00029a26;
        }
    }
    iVar7 = 0;
    do
    {
        sVar1 = (short)iVar7;
        if (iVar7 == 4)
        {
            ISP_RegWM(pVirtBase,(u16)(iVar4 + 2U),*(u16 *)((int)pTbl + 0x40),0xffff);
        }
        else
        {
            uVar2 = iVar4 + 2U;
            puVar8 = (u16 *)((int)pTbl + iVar7 * 0x10);
            do
            {
                ISP_RegWM(pVirtBase,(u16)uVar2,*puVar8,0xffff);
                uVar2 = uVar2 + 2 & 0xffff;
                puVar8 = puVar8 + 1;
            } while (uVar2 != iVar4 + 0x12U);
        }
        iVar7 = iVar7 + 1;
        ISP_RegWM(pVirtBase,(u16)iVar4,sVar1 + 0x1100,0xffff);
    } while (iVar7 != 5);
    return 0;
}

int HalIsp_GetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    int bRet = 0;

    return bRet;
}

int HalIsp_ApplyWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    ISP_WDR_TBL_TYPE_e enWdrType;

    enWdrType = ISP_WDR_TBL_NL;
    do
    {
        if (1 < enWdrType - ISP_WDR_TBL_SAT)
        {
            HalIsp_SetWDRTbl(hnd,enWdrType,pIspShd->tbl_wdr);
        }
        enWdrType = enWdrType + ISP_WDR_TBL_SAT;
    } while (enWdrType != ISP_WDR_TBL_NUM);
    return 0;
}

int HalIsp_ReadWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage)
{
    ISP_WDR_TBL_TYPE_e enWdrType;

    for (enWdrType = ISP_WDR_TBL_NL; enWdrType < ISP_WDR_TBL_NUM; enWdrType++)
    {
        HalIsp_GetWDRTbl(hnd, enWdrType, pIspShd->tbl_wdr);
    }
    return 0;
}

void _HalIsp_Apply3DNR_4_5_Bank(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{

}

int HalIsp_Apply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    static tIspRegIndexTableWM tApply3DNR_3DNR0_RegTable[84] = { {6, 16}, {6, 1792}, {6, 0xF000}, {8, 1}, {40, 1}, {40, 8}, {42, 255}, {42, 0xFF00}, {44, 255}, {44, 0xFF00}, {46, 0x1FFF}, {48, 0x1FFF}, {64, 127}, {64, 0x7F00}, {66, 1}, {68, 4095}, {70, 4095}, {96, 1}, {96, 30}, {96, 480}, {98, 31}, {98, 992}, {98, 0x7C00}, {100, 31}, {100, 992}, {100, 0x7C00}, {102, 31}, {102, 992}, {102, 0x7C00}, {104, 31}, {104, 992}, {104, 0x7C00}, {106, 31}, {106, 992}, {106, 0x7C00}, {108, 31}, {108, 992}, {108, 0x7C00}, {110, 31}, {110, 992}, {110, 0x7C00}, {112, 31}, {112, 992}, {112, 0x7C00}, {114, 31}, {114, 992}, {114, 0x7C00}, {116, 31}, {116, 992}, {116, 0x7C00}, {118, 31}, {118, 992}, {180, 31}, {180, 0x1F00}, {182, 31}, {182, 0x1F00}, {184, 31}, {184, 0x1F00}, {186, 31}, {186, 0x1F00}, {188, 31}, {188, 0x1F00}, {190, 31}, {190, 0x1F00}, {192, 31}, {192, 0x1F00}, {194, 31}, {194, 0x1F00}, {196, 31}, {196, 0x1F00}, {198, 31}, {198, 0x1F00}, {200, 31}, {200, 0x1F00}, {202, 31}, {202, 0x1F00}, {204, 31}, {204, 0x1F00}, {206, 31}, {206, 0x1F00}, {208, 31}, {208, 0x1F00}, {210, 31}, {210, 0x1F00}, };
    static tIspRegIndexTableWM tApply3DNR_3DNR2_RegTable[88] = { {0, 0x3FFF}, {2, 0x3FFF}, {4, 0x3FFF}, {6, 0x3FFF}, {8, 0x3FFF}, {10, 0x3FFF}, {12, 0x3FFF}, {14, 0x3FFF}, {16, 0x3FFF}, {18, 0x3FFF}, {20, 0x3FFF}, {22, 0x3FFF}, {26, 0x3FFF}, {28, 0x3FFF}, {30, 0x3FFF}, {32, 0x3FFF}, {34, 0x3FFF}, {36, 0x3FFF}, {38, 0x3FFF}, {40, 0x3FFF}, {42, 0x3FFF}, {44, 0x3FFF}, {46, 0x3FFF}, {48, 0x3FFF}, {52, 0x3FFF}, {54, 0x3FFF}, {56, 0x3FFF}, {58, 0x3FFF}, {60, 0x3FFF}, {62, 0x3FFF}, {64, 0x3FFF}, {66, 0x3FFF}, {68, 0x3FFF}, {70, 0x3FFF}, {72, 0x3FFF}, {74, 0x3FFF}, {78, 0x1FFF}, {80, 0x1FFF}, {82, 0x1FFF}, {84, 0x1FFF}, {86, 0x1FFF}, {88, 0x1FFF}, {90, 0x1FFF}, {92, 0x1FFF}, {94, 0x1FFF}, {96, 0x1FFF}, {98, 0x1FFF}, {100, 0x1FFF}, {104, 0x1FFF}, {106, 0x1FFF}, {108, 0x1FFF}, {110, 0x1FFF}, {112, 0x1FFF}, {114, 0x1FFF}, {116, 0x1FFF}, {118, 0x1FFF}, {120, 0x1FFF}, {122, 0x1FFF}, {124, 0x1FFF}, {126, 0x1FFF}, {130, 0x1FFF}, {132, 0x1FFF}, {134, 0x1FFF}, {136, 0x1FFF}, {138, 0x1FFF}, {140, 0x1FFF}, {142, 0x1FFF}, {144, 0x1FFF}, {146, 0x1FFF}, {148, 0x1FFF}, {150, 0x1FFF}, {152, 0x1FFF}, {160, 4095}, {162, 4095}, {164, 4095}, {166, 4095}, {168, 4095}, {170, 4095}, {172, 4095}, {174, 4095}, {176, 4095}, {178, 4095}, {180, 4095}, {182, 4095}, {184, 4095}, {186, 4095}, {188, 4095}, {190, 4095}, };
    static tIspRegIndexTableWM tApply3DNR_3DNR3_RegTable[32] = { {32, 1}, {34, 4095}, {36, 255}, {36, 0xFF00}, {38, 0x1FFF}, {40, 15}, {40, 240}, {42, 511}, {44, 31}, {44, 992}, {46, 31}, {46, 992}, {64, 15}, {66, 15}, {68, 15}, {70, 15}, {72, 15}, {74, 15}, {76, 15}, {78, 15}, {80, 15}, {82, 15}, {84, 15}, {86, 15}, {162, 2}, {162, 4}, {162, 8}, {162, 16}, {164, 4095}, {166, 4095}, {168, 255}, {170, 4095}, };
    void *pVirtBankBase;
    void *pVirtBankBase_00;

    pVirtBankBase_00 = *(void **)((int)hnd + 0x50);
    pVirtBankBase = *(void **)((int)hnd + 0x54);
    if (dnr_engine != 0)
        return -1;
    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x4c),&pIspShd->isp_3dnr0_cfg, tApply3DNR_3DNR0_RegTable,0x54);
    ISP_RegIndexTableWM(pVirtBankBase_00,&pIspShd->isp_3dnr2_cfg, tApply3DNR_3DNR2_RegTable,0x58);
    ISP_RegIndexTableWM(pVirtBankBase,&pIspShd->isp_3dnr3_cfg, tApply3DNR_3DNR3_RegTable,0x20);
    return 0;
}

int HalIsp_Apply3DNR_NE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    static tIspRegIndexTableWM tApply3DNR_3DNR2_RegTable[72] = { {0, 0x3FFF}, {2, 0x3FFF}, {4, 0x3FFF}, {6, 0x3FFF}, {8, 0x3FFF}, {10, 0x3FFF}, {12, 0x3FFF}, {14, 0x3FFF}, {16, 0x3FFF}, {18, 0x3FFF}, {20, 0x3FFF}, {22, 0x3FFF}, {26, 0x3FFF}, {28, 0x3FFF}, {30, 0x3FFF}, {32, 0x3FFF}, {34, 0x3FFF}, {36, 0x3FFF}, {38, 0x3FFF}, {40, 0x3FFF}, {42, 0x3FFF}, {44, 0x3FFF}, {46, 0x3FFF}, {48, 0x3FFF}, {52, 0x3FFF}, {54, 0x3FFF}, {56, 0x3FFF}, {58, 0x3FFF}, {60, 0x3FFF}, {62, 0x3FFF}, {64, 0x3FFF}, {66, 0x3FFF}, {68, 0x3FFF}, {70, 0x3FFF}, {72, 0x3FFF}, {74, 0x3FFF}, {78, 0x1FFF}, {80, 0x1FFF}, {82, 0x1FFF}, {84, 0x1FFF}, {86, 0x1FFF}, {88, 0x1FFF}, {90, 0x1FFF}, {92, 0x1FFF}, {94, 0x1FFF}, {96, 0x1FFF}, {98, 0x1FFF}, {100, 0x1FFF}, {104, 0x1FFF}, {106, 0x1FFF}, {108, 0x1FFF}, {110, 0x1FFF}, {112, 0x1FFF}, {114, 0x1FFF}, {116, 0x1FFF}, {118, 0x1FFF}, {120, 0x1FFF}, {122, 0x1FFF}, {124, 0x1FFF}, {126, 0x1FFF}, {130, 0x1FFF}, {132, 0x1FFF}, {134, 0x1FFF}, {136, 0x1FFF}, {138, 0x1FFF}, {140, 0x1FFF}, {142, 0x1FFF}, {144, 0x1FFF}, {146, 0x1FFF}, {148, 0x1FFF}, {150, 0x1FFF}, {152, 0x1FFF}, };

    if (dnr_engine != 0)
        return -1;
    ISP_RegIndexTableWM(*(void **)((int)hnd + 0x50),&pIspShd->isp_3dnr2_cfg, tApply3DNR_3DNR2_RegTable,0x48);
    return 0;
}

int HalIsp_ApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
    static tIspRegIndexTableWM tApplyCCM_ISP8_RegTable[] =
    {
        ISP_REG_IDX(PXL0_REG_ISP_CC_CMC_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_KEEP_HUE_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_HUE_TH),
        ISP_REG_IDX(PXL0_REG_ISP_CC_Y_SUB_16_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_R_SUB_16_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_B_SUB_16_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_Y_ADD_16_POST_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_R_ADD_16_POST_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_B_ADD_16_POST_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_CB_ADD_128_POST_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_CR_ADD_128_POST_EN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_RRAN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_GRAN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_BRAN),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_11),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_12),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_13),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_21),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_22),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_23),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_31),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_32),
        ISP_REG_IDX(PXL0_REG_ISP_CC_COEFF_33),
    };

    ISP_RegIndexTableWM((void *)hal->isp_pxl0_cfg, src, tApplyCCM_ISP8_RegTable, sizeof(tApplyCCM_ISP8_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyHSV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
    static tIspRegIndexTableWM tApplyHSV_RegTable[] =
    {
        ISP_REG_IDX(PXL0_REG_HSV_ADJ_EN),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X0),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X1),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X2),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X3),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X4),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X5),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X6),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X7),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X8),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X9),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X10),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X11),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X12),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X13),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X14),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X15),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X16),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X17),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X18),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X19),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X20),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X21),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X22),
        ISP_REG_IDX(PXL0_REG_HUE_ADJ_LUT_X23),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X0),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X1),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X2),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X3),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X4),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X5),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X6),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X7),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X8),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X9),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X10),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X11),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X12),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X13),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X14),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X15),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X16),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X17),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X18),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X19),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X20),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X21),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X22),
        ISP_REG_IDX(PXL0_REG_SAT_ADJ_LUT_X23),
    };

    ISP_RegIndexTableWM((void *)hal->isp_pxl0_cfg, src, tApplyHSV_RegTable, sizeof(tApplyHSV_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyR2Y(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
    static tIspRegIndexTableWM tApplyR2Y_RegTable[] =
    {
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_CMC_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_Y_SUB_16_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_R_SUB_16_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_B_SUB_16_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_Y_ADD_16_POST_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_R_ADD_16_POST_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_B_ADD_16_POST_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_CB_ADD_128_POST_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_CR_ADD_128_POST_EN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_RRAN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_GRAN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_BRAN),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_11),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_12),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_13),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_21),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_22),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_23),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_31),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_32),
        ISP_REG_IDX(PXL1_REG_ISP_R2Y_COEFF_33),
    };

    ISP_RegIndexTableWM((void *)hal->isp_pxl1_cfg, src, tApplyR2Y_RegTable, sizeof(tApplyR2Y_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_shp *src = &pIspShd->isp_shp_cfg;
    infinity6e_reg_isp_yee0 *src0 = &pIspShd->isp_yee0_cfg;
    infinity6e_reg_isp_yee1 *src1 = &pIspShd->isp_yee1_cfg;
    infinity6e_reg_isp_yee2 *src2 = &pIspShd->isp_yee2_cfg;

    {
        static tIspRegIndexTableWM tApplyYEE_SHP_RegTable[] =
        {
            ISP_REG_IDX(SHP_REG_YUV2RGB_M11),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M12),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M13),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M21),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M22),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M23),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M31),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M32),
            ISP_REG_IDX(SHP_REG_YUV2RGB_M33),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M11),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M12),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M13),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M21),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M22),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M23),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M31),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M32),
            ISP_REG_IDX(SHP_REG_RGB2YUV_M33),
            ISP_REG_IDX(SHP_REG_EE_MERGE_EN),
            ISP_REG_IDX(SHP_REG_EE_CBCR_EN),
            ISP_REG_IDX(SHP_REG_EE_DBG_EN),
        };

        ISP_RegIndexTableWM(hal->isp_shp_cfg, src, tApplyYEE_SHP_RegTable, sizeof(tApplyYEE_SHP_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)hal->isp_shp_cfg + SHP_REG_EE_ADJBYHUE0_OFFSET, (u16 *)src + SHP_REG_EE_ADJBYHUE0_OFFSET, (u16 *)src + SHP_REG_EE_ADJBYHUE22_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE0_RegTable[] =
        {
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH7),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH8),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH9),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ7),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ8),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ9),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF7),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF8),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_VH_LPF9),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_LPF6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF6),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF7),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF8),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_NZ_LPF9),
            ISP_REG_IDX(YEE0_REG_YEE_OVERSHOOT_TH),
            ISP_REG_IDX(YEE0_REG_YEE_UNDERSHOOT_TH),
        };

        ISP_RegIndexTableWM(hal->isp_yee0_cfg, src0, tApplyYEE_YEE0_RegTable, sizeof(tApplyYEE_YEE0_RegTable) / sizeof(tIspRegIndexTableWM));
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE1_RegTable[] =
        {
            ISP_REG_IDX(YEE1_REG_YEE_COR_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_COR_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_COR_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_COR_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_COR_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P0),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P1),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P2),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P3),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P4),
            ISP_REG_IDX(YEE1_REG_YEE_COR_P5),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M0),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M1),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M2),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M3),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M4),
            ISP_REG_IDX(YEE1_REG_YEE_COR_M5),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P0),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P1),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P2),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P3),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P4),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_P5),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M0),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M1),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M2),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M3),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M4),
            ISP_REG_IDX(YEE1_REG_YEE_SCALE_M5),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P0),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P1),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P2),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P3),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P4),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_P5),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M0),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M1),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M2),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M3),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M4),
            ISP_REG_IDX(YEE1_REG_YEE_ETC_M5),
            ISP_REG_IDX(YEE1_REG_Y_CLIP),
            ISP_REG_IDX(YEE1_REG_YEE_DIR_THL),
            ISP_REG_IDX(YEE1_REG_YEE_DIR_THW),
            ISP_REG_IDX(YEE1_REG_YEE_COR_PGAIN),
            ISP_REG_IDX(YEE1_REG_YEE_COR_MGAIN),
            ISP_REG_IDX(YEE1_REG_YEE_SCL_PGAIN),
            ISP_REG_IDX(YEE1_REG_YEE_SCL_MGAIN),
            ISP_REG_IDX(YEE1_REG_YEE_COF_ALL),
            ISP_REG_IDX(YEE1_REG_YEE_COF_DIR),
            ISP_REG_IDX(YEE1_REG_YEE_DTL_EN),
            ISP_REG_IDX(YEE1_REG_YNR_EE_EN),
            ISP_REG_IDX(YEE1_REG_YEE_DTL_THL),
            ISP_REG_IDX(YEE1_REG_YEE_DTL_THW),
            ISP_REG_IDX(YEE1_REG_YNR_ORIENT),
            ISP_REG_IDX(YEE1_REG_YNR_DG_EN),
            ISP_REG_IDX(YEE1_REG_YNR_OFFSET_X),
            ISP_REG_IDX(YEE1_REG_YNR_OFFSET_Y),
            ISP_REG_IDX(YEE1_REG_YNR_CEN_X),
            ISP_REG_IDX(YEE1_REG_YNR_CEN_Y),
            ISP_REG_IDX(YEE1_REG_YNR_RATE_X),
            ISP_REG_IDX(YEE1_REG_YNR_RATE_Y),
            ISP_REG_IDX(YEE1_REG_YNR_EE_VGAIN),
            ISP_REG_IDX(YEE1_REG_YNR_EE_HGAIN),
            ISP_REG_IDX(YEE1_REG_YNR_EE_NGAIN),
            ISP_REG_IDX(YEE1_REG_YNR_EE_ZGAIN),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y0),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y1),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y2),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y3),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y4),
            ISP_REG_IDX(YEE1_REG_YNR_DIST_LUT_Y5),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y0),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y1),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y2),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y3),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y4),
            ISP_REG_IDX(YEE1_REG_YEE_SBL_LUT_Y5),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y0),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y1),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y2),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y3),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y4),
            ISP_REG_IDX(YEE1_REG_YEE_SBL2_LUT_Y5),
            ISP_REG_IDX(YEE1_REG_Y2ES_EDGE_LMTP),
            ISP_REG_IDX(YEE1_REG_Y2ES_EDGE_LMTM),
            ISP_REG_IDX(YEE1_REG_DIR_SEL),
            ISP_REG_IDX(YEE1_REG_YEE_LPF_Y),
            ISP_REG_IDX(YEE1_REG_DIR_EDGE_CTL_EN),
            ISP_REG_IDX(YEE1_REG_YEE_DERING_EN),
            ISP_REG_IDX(YEE1_REG_YEE_MOT_EN),
        };

        ISP_RegIndexTableWM(hal->isp_yee1_cfg, src1, tApplyYEE_YEE1_RegTable, sizeof(tApplyYEE_YEE1_RegTable) / sizeof(tIspRegIndexTableWM));
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE2_RegTable[] =
        {
            ISP_REG_IDX(YEE2_REG_YEE_LPF_DEDGE_GAIN),
            ISP_REG_IDX(YEE2_REG_YEE_LPF_AEDGE_GAIN),
            ISP_REG_IDX(YEE2_REG_YEE_COF_ALL_LPF),
            ISP_REG_IDX(YEE2_REG_YEE_COF_DIR_LPF),
            ISP_REG_IDX(YEE2_REG_YEE_COR1_ALL),
            ISP_REG_IDX(YEE2_REG_YEE_COR1_ALL_LPF),
            ISP_REG_IDX(YEE2_REG_YEE_COR1_DIR),
            ISP_REG_IDX(YEE2_REG_YEE_COR1_DIR_LPF),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_SFT),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CLP_MIN),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CLP_MAX),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_RATIO),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CENTER),
            ISP_REG_IDX(YEE2_REG_EDGE_ETC_LV_BASE),
            ISP_REG_IDX(YEE2_REG_YNR_EE_VGAIN_LP),
            ISP_REG_IDX(YEE2_REG_YNR_EE_HGAIN_LP),
            ISP_REG_IDX(YEE2_REG_YNR_EE_NGAIN_LP),
            ISP_REG_IDX(YEE2_REG_YNR_EE_ZGAIN_LP),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_X0),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_X1),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_X2),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_X3),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_X4),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y0),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y1),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y2),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y3),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y4),
            ISP_REG_IDX(YEE2_REG_YEE_DTL_Y5),
            ISP_REG_IDX(YEE2_REG_YEE_DIR_OFFA),
            ISP_REG_IDX(YEE2_REG_YEE_DIR_OFFDIR),
            ISP_REG_IDX(YEE2_REG_YEE_MAX_RATIO),
        };

        ISP_RegIndexTableWM(hal->isp_yee2_cfg, src2, tApplyYEE_YEE2_RegTable, sizeof(tApplyYEE_YEE2_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)hal->isp_yee2_cfg + YEE2_REG_YEE_COR1_MOT_GAIN0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_COR1_MOT_GAIN0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_COR1_MOT_GAIN14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)hal->isp_yee2_cfg + YEE2_REG_YEE_GAIN_BYMOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_GAIN_BYMOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_GAIN_BYMOT14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)hal->isp_yee2_cfg + YEE2_REG_YEE_DTL_OFFSET0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_DTL_OFFSET0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_DTL_OFFSET14_OFFSET);
    }
    return 0;
}

int HalIsp_ApplySIIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplySIIR_RegTable[] =
    {
        ISP_REG_IDX(SHP_REG_SIIR_EN),
        ISP_REG_IDX(SHP_REG_SIIR_BYMOT_EN),
        ISP_REG_IDX(SHP_REG_SIIR_WEIDIFF_SFT),
        ISP_REG_IDX(SHP_REG_SIIR_SIGSLOPE),
        ISP_REG_IDX(SHP_REG_SIIR_SIGMAX),
        ISP_REG_IDX(SHP_REG_SIIR_SIGCOR),
        ISP_REG_IDX(SHP_REG_SIIR_SIG_DEC),
        ISP_REG_IDX(SHP_REG_SIIR_MOTION_CLIP_GAIN),
        ISP_REG_IDX(SHP_REG_SIIR_MOTION_CLIP),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_0),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_1),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_2),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_3),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_4),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_5),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_6),
        ISP_REG_IDX(SHP_REG_SIIR_KER_DYLIM_7),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_0),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_1),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_2),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_3),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_4),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_5),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_6),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_Y_7),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_0),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_1),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_2),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_3),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_4),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_5),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_6),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CB_7),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_0),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_1),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_2),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_3),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_4),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_5),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_6),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_CR_7),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_0),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_1),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_2),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_3),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_4),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_5),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_6),
        ISP_REG_IDX(SHP_REG_SIIR_WEIGHT_Y_DY_7),
    };
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_shp *src = &pIspShd->isp_shp_cfg;

    ISP_RegIndexTableWM(hal->isp_shp_cfg, src, tApplySIIR_RegTable, sizeof(tApplySIIR_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)hal->isp_shp_cfg + SHP_REG_SIIR_MOTION_CGAIN_0_OFFSET, (u16 *)src + SHP_REG_SIIR_MOTION_CGAIN_0_OFFSET, (u16 *)src + SHP_REG_SIIR_MOTION_CGAIN_14_OFFSET);
    return 0;
}

int HalIsp_ApplyPFC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_bpfc *src = &pIspShd->isp_bpfc_cfg;
    static tIspRegIndexTableWM tApplyPFC_RegTable[] =
    {
        ISP_REG_IDX(BPFC_REG_PFC_EN),
        ISP_REG_IDX(BPFC_REG_INSRC_MODE),
        ISP_REG_IDX(BPFC_REG_PFC_SAT_AMP_EN),
        ISP_REG_IDX(BPFC_REG_PFC_DBG_EN),
        ISP_REG_IDX(BPFC_REG_PFC_HBLANK),
        ISP_REG_IDX(BPFC_REG_PFC_OBC_R),
        ISP_REG_IDX(BPFC_REG_PFC_OBC_GR),
        ISP_REG_IDX(BPFC_REG_PFC_OBC_GB),
        ISP_REG_IDX(BPFC_REG_PFC_OBC_B),
        ISP_REG_IDX(BPFC_REG_PFC_SKIP_X),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_SAT_0),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_SAT_1),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_SAT_2),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_ADD_0),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_ADD_1),
        ISP_REG_IDX(BPFC_REG_PFC_YTH_ADD_2),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_0),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_1),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_2),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_3),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_4),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_5),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_6),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_7),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_8),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_9),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_10),
        ISP_REG_IDX(BPFC_REG_PFC_HUE_STR_11),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_0),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_1),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_2),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_3),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_4),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_5),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_X_6),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_0),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_1),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_2),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_3),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_4),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_5),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_6),
        ISP_REG_IDX(BPFC_REG_PFC_DY_SIGMA_Y_W_7),
        ISP_REG_IDX(BPFC_REG_GSAT_SWITCH),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_0),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_1),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_2),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_3),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_4),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_5),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_X_6),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_0),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_1),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_2),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_3),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_4),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_5),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_6),
        ISP_REG_IDX(BPFC_REG_PFC_CNT_SIGMA_Y_W_7),
        ISP_REG_IDX(BPFC_REG_PFC_CLIP_SHIFT),
        ISP_REG_IDX(BPFC_REG_PFC_CLIP_OFFSET),
        ISP_REG_IDX(BPFC_REG_PFC_GBL_STR),
        ISP_REG_IDX(BPFC_REG_PFC_U_STR),
        ISP_REG_IDX(BPFC_REG_PFC_V_STR),
        ISP_REG_IDX(BPFC_REG_PFC_G_SKIP),
    };

    ISP_RegIndexTableWM((void *)hal->isp_bpfc_cfg, src, tApplyPFC_RegTable, sizeof(tApplyPFC_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyADJ_UV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static tIspRegIndexTableWM tApplyADJUV_RegTable[] =
    {
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_EN),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_S_OPT),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_EN),
        ISP_REG_IDX(YUV_REG_ADJ_Y_OPT),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_OPT),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_IN_SIGN),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_SFT_X0),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_SFT_X1),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_SFT_X2),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_SFT_X3),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_Y_SFT_X4),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_UV_SFT_X0),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_UV_SFT_X1),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_UV_SFT_X2),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_UV_SFT_X3),
        ISP_REG_IDX(YUV_REG_ADJ_UV_BY_UV_SFT_X4),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_SFT_X0),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_SFT_X1),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_SFT_X2),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_SFT_X3),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_SFT_X4),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_SFT_X0),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_SFT_X1),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_SFT_X2),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_SFT_X3),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_SFT_X4),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_Y_TBL_Y5),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_Y_TBL_Y5),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_U_BY_UV_TBL_Y5),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_V_BY_UV_TBL_Y5),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_Y_TBL_Y5),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y0),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y1),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y2),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y3),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y4),
        ISP_REG_IDX(YUV_REG_ADJ_YUV_UV_TBL_Y5),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV0),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV1),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV2),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV3),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV4),
        ISP_REG_IDX(YUV_REG_CORING_UV_BY_UV5),
    };

    ISP_RegIndexTableWM((void *)hal->isp_yuv_cfg, src, tApplyADJUV_RegTable, sizeof(tApplyADJUV_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyMXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static tIspRegIndexTableWM tApplyMXNR_RegTable[] =
    {
        ISP_REG_IDX(YUV_REG_YUV8_NR_EN),
        ISP_REG_IDX(YUV_REG_YUV8_IN_SIGN),
        ISP_REG_IDX(YUV_REG_YUV8_NR_MATCH_CNT),
        ISP_REG_IDX(YUV_REG_YUV8_NR_CNT_TH),
        ISP_REG_IDX(YUV_REG_YUV8_NR_UTH),
        ISP_REG_IDX(YUV_REG_YUV8_NR_VTH),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y0),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y1),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y2),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y3),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y4),
        ISP_REG_IDX(YUV_REG_YUV8_NR_WEI_Y5),
    };

    ISP_RegIndexTableWM((void *)hal->isp_yuv_cfg, src, tApplyMXNR_RegTable, sizeof(tApplyMXNR_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyYUV_GAMA(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static tIspRegIndexTableWM tApplyYUVGAMA_RegTable[] =
    {
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_EN),
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_CBCR),
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_MAX_EN),
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_MAX_Y),
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_MAX_U),
        ISP_REG_IDX(YUV_REG_YUV_GAMMA_MAX_V),
    };

    ISP_RegIndexTableWM((void *)hal->isp_yuv_cfg, src, tApplyYUVGAMA_RegTable, sizeof(tApplyYUVGAMA_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyYCUVM10(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static tIspRegIndexTableWM tApplyYCUVM10_RegTable[] =
    {
        ISP_REG_IDX(YUV_REG_YC10UVM10_EN),
        ISP_REG_IDX(YUV_REG_CBCR_MODE),
        ISP_REG_IDX(YUV_REG_YC_OFFSET),
        ISP_REG_IDX(YUV_REG_YC_GAIN),
        ISP_REG_IDX(YUV_REG_UV_M22),
        ISP_REG_IDX(YUV_REG_UV_M23),
        ISP_REG_IDX(YUV_REG_UV_M32),
        ISP_REG_IDX(YUV_REG_UV_M33),
    };

    ISP_RegIndexTableWM((void *)hal->isp_yuv_cfg, src, tApplyYCUVM10_RegTable, sizeof(tApplyYCUVM10_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyCOLOR_TRANS(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    infinity6e_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
    static tIspRegIndexTableWM tApplyCOLOR_TRANS_RegTable[] =
    {
        ISP_REG_IDX(YUV_REG_MIX_EN),
        ISP_REG_IDX(YUV_REG_PREOFFSET),
        ISP_REG_IDX(YUV_REG_DITHERING_MODE),
        ISP_REG_IDX(YUV_REG_M_11),
        ISP_REG_IDX(YUV_REG_M_12),
        ISP_REG_IDX(YUV_REG_M_13),
        ISP_REG_IDX(YUV_REG_M_21),
        ISP_REG_IDX(YUV_REG_M_22),
        ISP_REG_IDX(YUV_REG_M_23),
        ISP_REG_IDX(YUV_REG_M_31),
        ISP_REG_IDX(YUV_REG_M_32),
        ISP_REG_IDX(YUV_REG_M_33),
        ISP_REG_IDX(YUV_REG_Y_OFFSET),
        ISP_REG_IDX(YUV_REG_U_OFFSET),
        ISP_REG_IDX(YUV_REG_V_OFFSET),
    };

    ISP_RegIndexTableWM((void *)hal->isp_yuv_cfg, src, tApplyCOLOR_TRANS_RegTable, sizeof(tApplyCOLOR_TRANS_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyGAMA16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile infinity6e_reg_isp_log *dest = hal->isp_log_cfg;
    infinity6e_reg_isp_log *src = &pIspShd->isp_log_cfg;

    static tIspRegIndexTableWM tApplyGAMA16to12_RegTable[] = { };
    ISP_RegIndexTableWM((void *)hal->isp_log_cfg, src, tApplyGAMA16to12_RegTable, sizeof(tApplyGAMA16to12_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + LOG_REG_GAMMA16TO12_IN0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_IN0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_IN14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + LOG_REG_GAMMA16TO12_OUT0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_OUT0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_OUT14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + LOG_REG_GAMMA16TO12_SLOPE0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_SLOPE0_OFFSET, (u16 *)src + LOG_REG_GAMMA16TO12_SLOPE15_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + LOG_REG_DEGAMMA12TO16_SLOPE0_OFFSET, (u16 *)src + LOG_REG_DEGAMMA12TO16_SLOPE0_OFFSET, (u16 *)src + LOG_REG_DEGAMMA12TO16_SLOPE15_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + LOG_REG_DEGAMMA12TO16_SLOPE0_1_OFFSET, (u16 *)src + LOG_REG_DEGAMMA12TO16_SLOPE0_1_OFFSET, (u16 *)src + LOG_REG_DEGAMMA12TO16_SLOPE15_1_OFFSET);
    return 0;
}

int HalIsp_ApplyBNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile infinity6e_reg_isp_bnr *dest = hal->isp_bnr_cfg;
    infinity6e_reg_isp_bnr *src = &pIspShd->isp_bnr_cfg;
    static tIspRegIndexTableWM tApplyBNR_RegTable[] =
    {
        ISP_REG_IDX(BNR_REG_BNR_EN),
        ISP_REG_IDX(BNR_REG_BNR_SPF_DPC_EN),
        ISP_REG_IDX(BNR_REG_BNR_G_MIX_EN),
        ISP_REG_IDX(BNR_REG_BNR_G_KSIZE_SEL),
        ISP_REG_IDX(BNR_REG_BNR_FILTER_STR),
        ISP_REG_IDX(BNR_REG_BNR_WEI_X),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_TH1),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_TH2),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_Y1),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_Y2),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_SLOPE),
        ISP_REG_IDX(BNR_REG_BNR_WEICNT_SLOPE_1),
    };

    ISP_RegIndexTableWM((void *)hal->isp_bnr_cfg, src, tApplyBNR_RegTable, sizeof(tApplyBNR_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + BNR_REG_BNR_WEI_Y0_OFFSET, (u16 *)src + BNR_REG_BNR_WEI_Y0_OFFSET, (u16 *)src + BNR_REG_BNR_WEI_Y30_OFFSET);
    return 0;
}

int HalIsp_ApplyGNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyGNR0_RegTable[9] = {{0, 1}, {0, 2}, {0, 4}, {0, 16}, {0, 64}, {0, 128}, {2, 511}, {4, 15}, {52, 15}};
    void *pVirtBankBase;
    u16 *dest;

    pVirtBankBase = *(void **)((int)hnd + 0x60);
    dest = *(u16 **)((int)hnd + 100);
    ISP_RegIndexTableWM(pVirtBankBase,&pIspShd->isp_gnr0_cfg,tApplyGNR0_RegTable,9);
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 200), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0xc8), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0xe4));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0xe8), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0xe8), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x104));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x108),(u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x108), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x140));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x148), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x148), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x164));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x168), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x168), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x184));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x188), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x188), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x190));
    _HalIsp_RegW(hnd,(u16 *)((int)pVirtBankBase + 0x194), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x194), (u16 *)((u8 *)&(pIspShd->isp_gnr0_cfg) + 0x1a4));
    _HalIsp_RegW(hnd,dest,(u16 *)&pIspShd->isp_gnr1_cfg, (u16 *)((u8 *)&(pIspShd->isp_gnr1_cfg) + 0x1c));
    _HalIsp_RegW(hnd,dest + 0x40,(u16 *)((u8 *)&(pIspShd->isp_gnr1_cfg) + 0x80), (u16 *)((u8 *)&(pIspShd->isp_gnr1_cfg) + 0x9c));
    return 0;
}

int HalIsp_ApplyUVM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    static tIspRegIndexTableWM tApplyGNR0_RegTable[2] = {{224, 1}, {226, 255}};
    void *pVirtBankBase;

    pVirtBankBase = *(void **)((int)hnd + 0x60);
    ISP_RegIndexTableWM(pVirtBankBase,&pIspShd->isp_gnr0_cfg,tApplyGNR0_RegTable,2);
    _HalIsp_RegW(hnd, (u16 *)((int)pVirtBankBase + 0x1c8), (u16 *)((int)&pIspShd->isp_gnr0_cfg + 0x1c8), (u16 *)((int)&pIspShd->isp_gnr0_cfg + 0x1e4));
    return 0;
}

int ISP_IQ_Init_Cfg(ISP_HAL_HANDLE hnd)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    static u32 u4DefaultH[130] =
    {
        0xFD369736, 0xFD369736, 0xFD379735, 0xFD379735, 0xFD389734, 0xFD389734, 0xFD399733, 0xFD399733,
        0xFD3A9732, 0xFD3A9732, 0xFD3B9731, 0xFD3B9731, 0xFD3C9730, 0xFC3D9730, 0xFC3E972F, 0xFC3E972F,
        0xFC3F972E, 0xFC3F972E, 0xFD3F972D, 0xFD3F972D, 0xFD3F972D, 0xFD40972C, 0xFD40972C, 0xFD42962B,
        0xFD42962B, 0xFD43962A, 0xFD43962A, 0xFD449629, 0xFD449629, 0xFD459628, 0xFD459628, 0xFD459628,
        0xFD469627, 0xFD479527, 0xFD489526, 0xFD489526, 0xFD499525, 0xFD499525, 0xFD499525, 0xFD4A9524,
        0xFD4B9424, 0xFD4C9423, 0xFD4C9423, 0xFD4D9422, 0xFD4D9422, 0xFD4D9422, 0xFD4F9321, 0xFD4F9321,
        0xFD509320, 0xFD509320, 0xFD509320, 0xFD51931F, 0xFD52921F, 0xFE52921E, 0xFE52921E, 0xFE52921E,
        0xFE53921D, 0xFE54911D, 0xFE55911C, 0xFE55911C, 0xFE55911C, 0xFE57901B, 0xFE57901B, 0xFE57901B,
        0xFE58901A, 0xFE598F1A, 0xFE5A8F19, 0xFE5A8F19, 0xFE5A8F19, 0xFF5B8E18, 0xFF5B8E18, 0xFF5B8E18,
        0xFF5C8E17, 0xFF5D8D17, 0xFF5D8D17, 0xFF5E8D16, 0xFF5F8C16, 0xFF5F8C16, 0x005F8C15, 0x00608B15,
        0x00608B15, 0x00618B14, 0x00618B14, 0x00628A14, 0x00638A13, 0x00638A13, 0x00648913, 0x01648912,
        0x01648912, 0x01658812, 0x01668811, 0x01668811, 0x01678711, 0x01688710, 0x01688710, 0x02688610,
        0x02688610, 0x026A850F, 0x026A850F, 0x026A850F, 0x026C840E, 0x026C840E, 0x026C840E, 0x026D830E,
        0x036D830D, 0x036E820D, 0x036E820D, 0x036F820C, 0x046F810C, 0x046F810C, 0x0470800C, 0x0471800B,
        0x0471800B, 0x04727F0B, 0x04727F0B, 0x06727E0A, 0x05737E0A, 0x05747D0A, 0x05747D0A, 0x06747D09,
        0x06757C09, 0x06757C09, 0x06767B09, 0x07767B08, 0x07777A08, 0x07777A08, 0x07777A08, 0x07787908,
        0x07787908, 0x00000000,
    };
    static u32 u4DefaultV[130] =
    {
        0xFD369736, 0xFD369736, 0xFD379735, 0xFD379735, 0xFD389734, 0xFD389734, 0xFD399733, 0xFD399733,
        0xFD3A9732, 0xFD3A9732, 0xFD3B9731, 0xFD3B9731, 0xFD3C9730, 0xFC3D9730, 0xFC3E972F, 0xFC3E972F,
        0xFC3F972E, 0xFC3F972E, 0xFD3F972D, 0xFD3F972D, 0xFD3F972D, 0xFD40972C, 0xFD40972C, 0xFD42962B,
        0xFD42962B, 0xFD43962A, 0xFD43962A, 0xFD449629, 0xFD449629, 0xFD459628, 0xFD459628, 0xFD459628,
        0xFD469627, 0xFD479527, 0xFD489526, 0xFD489526, 0xFD499525, 0xFD499525, 0xFD499525, 0xFD4A9524,
        0xFD4B9424, 0xFD4C9423, 0xFD4C9423, 0xFD4D9422, 0xFD4D9422, 0xFD4D9422, 0xFD4F9321, 0xFD4F9321,
        0xFD509320, 0xFD509320, 0xFD509320, 0xFD51931F, 0xFD52921F, 0xFE52921E, 0xFE52921E, 0xFE52921E,
        0xFE53921D, 0xFE54911D, 0xFE55911C, 0xFE55911C, 0xFE55911C, 0xFE57901B, 0xFE57901B, 0xFE57901B,
        0xFE58901A, 0xFE598F1A, 0xFE5A8F19, 0xFE5A8F19, 0xFE5A8F19, 0xFF5B8E18, 0xFF5B8E18, 0xFF5B8E18,
        0xFF5C8E17, 0xFF5D8D17, 0xFF5D8D17, 0xFF5E8D16, 0xFF5F8C16, 0xFF5F8C16, 0x005F8C15, 0x00608B15,
        0x00608B15, 0x00618B14, 0x00618B14, 0x00628A14, 0x00638A13, 0x00638A13, 0x00648913, 0x01648912,
        0x01648912, 0x01658812, 0x01668811, 0x01668811, 0x01678711, 0x01688710, 0x01688710, 0x02688610,
        0x02688610, 0x026A850F, 0x026A850F, 0x026A850F, 0x026C840E, 0x026C840E, 0x026C840E, 0x026D830E,
        0x036D830D, 0x036E820D, 0x036E820D, 0x036F820C, 0x046F810C, 0x046F810C, 0x0470800C, 0x0471800B,
        0x0471800B, 0x04727F0B, 0x04727F0B, 0x06727E0A, 0x05737E0A, 0x05747D0A, 0x05747D0A, 0x06747D09,
        0x06757C09, 0x06757C09, 0x06767B09, 0x07767B08, 0x07777A08, 0x07777A08, 0x07777A08, 0x07787908,
        0x07787908, 0x00000000,
    };

    {
        u16 hv_loop;
        int i;

        for (hv_loop = 0; hv_loop < 4; hv_loop++)
        {
            handle->isp_alsc_cfg->reg_coef_buf_sel_v = hv_loop & 0x1;

            for (i = 0; i < 130; i++)
            {
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WD_1, (hv_loop & 0x1) ? (u4DefaultV[i] >> 16) : (u4DefaultH[i] >> 16));
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WD, (hv_loop & 0x1) ? (u4DefaultV[i] & 0xFFFF) : (u4DefaultH[i] & 0xFFFF));
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_ADR, i);
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_WE, 1);
            }

            if (hv_loop & 0x1)
                ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_COEF_BUF_RE, 0);
        }
    }

    {
        static tIspRegValueTableWM tIQ_Init_Cfg_ISP8_RegTable[] =
        {
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_CMC_EN, 0x1),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_Y_SUB_16_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_R_SUB_16_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_B_SUB_16_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_Y_ADD_16_POST_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_R_ADD_16_POST_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_B_ADD_16_POST_EN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_CB_ADD_128_POST_EN, 0x1),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_CR_ADD_128_POST_EN, 0x1),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_RRAN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_GRAN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_BRAN, 0x0),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_11, 0x200),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_12, 0x1E53),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_13, 0x1FAD),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_21, 0x132),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_22, 0x259),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_23, 0x75),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_31, 0x1F53),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_32, 0x1EAD),
            ISP_REG_VAL(PXL1_REG_ISP_R2Y_COEFF_33, 0x200),
            ISP_REG_VAL(PXL1_REG_C_FILTER, 0x4),
        };

        ISP_RegValueTableWM((void *)handle->isp_pxl1_cfg, tIQ_Init_Cfg_ISP8_RegTable, sizeof(tIQ_Init_Cfg_ISP8_RegTable) / sizeof(tIspRegValueTableWM));
    }

    handle->isp_ci_cfg->reg_demosaic_en = 1;
    handle->isp_yuv_cfg->reg_preoffset = 1;

    handle->isp_sta_cfg->reg_sta_sync_3t_dis = 0;

    return 0;
}

int HalIsp_ApplyIspBypassMode(ISP_HAL_HANDLE hnd)
{
    ISP_RegWM(*(void **)((int)hnd + 4),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x44),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x4c),0x40,0,0x7f);
    ISP_RegWM(*(void **)((int)hnd + 0x4c),0x40,0,0x7f00);
    ISP_RegWM(*(void **)((int)hnd + 8),0xa0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 8),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0xc),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x1c),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x2c),0x80,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x10),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x14),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x3c),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x14),0x40,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x10),0xd4,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x40),0,0,0x10);
    ISP_RegWM(*(void **)((int)hnd + 0x74),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x74),0x40,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x78),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x7c),0xe4,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x7c),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x48),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x60),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x60),0xe2,0,0xff);
    ISP_RegWM(*(void **)((int)hnd + 0x60),0xe0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0x40,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0x40,0,0xc);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0x80,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0xc0,0,1);
    ISP_RegWM(*(void **)((int)hnd + 0x80),0xd0,0,1);
    return 0;
}

static void _ISP_IQ_WB_PrePostGain_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg, u8 nPrePost, u8 nIsHdr)
{
    static tIspRegIndexTableWM tISP_IQ_WB_PreGain_Cfg_ISP1_RegTable[] =
    {
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_DITH_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_R_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_R_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_GR_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_GR_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_B_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_B_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_GB_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_GB_OFFSET),
    };
    static tIspRegIndexTableWM tISP_IQ_WB_PostGain_Cfg_ISP6_RegTable[] =
    {
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_DITH_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_R_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_R_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_GR_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_GR_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_B_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_B_OFFSET),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_GB_GAIN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_GB_OFFSET),
    };
    isp_handle_t *pIspHalHandle = (isp_handle_t *)hnd;
    void *pIspCfg;
    tIspRegIndexTableWM *pIspRegIndexTableWM;

    if (nPrePost)
        pIspRegIndexTableWM = tISP_IQ_WB_PreGain_Cfg_ISP1_RegTable;
    else
        pIspRegIndexTableWM = tISP_IQ_WB_PostGain_Cfg_ISP6_RegTable;

    pIspCfg = (void *)pIspHalHandle->isp_gain0_cfg;

    if (nIsHdr)
    {
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[0].nOffsetReg, wbg->dither, pIspRegIndexTableWM[0].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[1].nOffsetReg, 0x400, pIspRegIndexTableWM[1].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[2].nOffsetReg, 0, pIspRegIndexTableWM[2].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[3].nOffsetReg, 0x400, pIspRegIndexTableWM[3].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[4].nOffsetReg, 0, pIspRegIndexTableWM[4].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[5].nOffsetReg, 0x400, pIspRegIndexTableWM[5].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[6].nOffsetReg, 0, pIspRegIndexTableWM[6].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[7].nOffsetReg, 0x400, pIspRegIndexTableWM[7].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[8].nOffsetReg, 0, pIspRegIndexTableWM[8].nMaskReg);
    }
    else
    {
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[0].nOffsetReg, wbg->dither, pIspRegIndexTableWM[0].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[1].nOffsetReg, WBG_CLIP(wbg->r_gain, 0x1FFF), pIspRegIndexTableWM[1].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[2].nOffsetReg, WBG_CLIP(wbg->r_offset, 0x7FF), pIspRegIndexTableWM[2].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[3].nOffsetReg, WBG_CLIP(wbg->gr_gain, 0x1FFF), pIspRegIndexTableWM[3].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[4].nOffsetReg, WBG_CLIP(wbg->gr_offset, 0x7FF), pIspRegIndexTableWM[4].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[5].nOffsetReg, WBG_CLIP(wbg->b_gain, 0x1FFF), pIspRegIndexTableWM[5].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[6].nOffsetReg, WBG_CLIP(wbg->b_offset, 0x7FF), pIspRegIndexTableWM[6].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[7].nOffsetReg, WBG_CLIP(wbg->gb_gain, 0x1FFF), pIspRegIndexTableWM[7].nMaskReg);
        ISP_RegWM(pIspCfg, pIspRegIndexTableWM[8].nOffsetReg, WBG_CLIP(wbg->gb_offset, 0x7FF), pIspRegIndexTableWM[8].nMaskReg);
    }

    {
        tIspRegIndexTableWM tApplyPFC_RegTable[] =
        {
            ISP_REG_IDX(BPFC_REG_PFC_WBG_R),
            ISP_REG_IDX(BPFC_REG_PFC_WBG_GR),
            ISP_REG_IDX(BPFC_REG_PFC_WBG_GB),
            ISP_REG_IDX(BPFC_REG_PFC_WBG_B),
            ISP_REG_IDX(BPFC_REG_PFC_DIV_VAL_R),
            ISP_REG_IDX(BPFC_REG_PFC_DIV_VAL_GR),
            ISP_REG_IDX(BPFC_REG_PFC_DIV_VAL_GB),
            ISP_REG_IDX(BPFC_REG_PFC_DIV_VAL_B),
        };

        pIspCfg = (void *)pIspHalHandle->isp_bpfc_cfg;

        if (nIsHdr)
        {
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[0].nOffsetReg, 0x400, tApplyPFC_RegTable[0].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[1].nOffsetReg, 0x400, tApplyPFC_RegTable[1].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[2].nOffsetReg, 0x400, tApplyPFC_RegTable[2].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[3].nOffsetReg, 0x400, tApplyPFC_RegTable[3].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[4].nOffsetReg, 0x1000, tApplyPFC_RegTable[4].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[5].nOffsetReg, 0x1000, tApplyPFC_RegTable[5].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[6].nOffsetReg, 0x1000, tApplyPFC_RegTable[6].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[7].nOffsetReg, 0x1000, tApplyPFC_RegTable[7].nMaskReg);
        }
        else
        {
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[0].nOffsetReg, WBG_CLIP(wbg->r_gain, 0x1FFF), tApplyPFC_RegTable[0].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[1].nOffsetReg, WBG_CLIP(wbg->gr_gain, 0x1FFF), tApplyPFC_RegTable[1].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[2].nOffsetReg, WBG_CLIP(wbg->gb_gain, 0x1FFF), tApplyPFC_RegTable[2].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[3].nOffsetReg, WBG_CLIP(wbg->b_gain, 0x1FFF), tApplyPFC_RegTable[3].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[4].nOffsetReg, WBG_CLIP(0x400000 / wbg->r_gain, 0x1FFF), tApplyPFC_RegTable[4].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[5].nOffsetReg, WBG_CLIP(0x400000 / wbg->gr_gain, 0x1FFF), tApplyPFC_RegTable[5].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[6].nOffsetReg, WBG_CLIP(0x400000 / wbg->gb_gain, 0x1FFF), tApplyPFC_RegTable[6].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyPFC_RegTable[7].nOffsetReg, WBG_CLIP(0x400000 / wbg->b_gain, 0x1FFF), tApplyPFC_RegTable[7].nMaskReg);
        }
    }

    {
        tIspRegIndexTableWM tApplyHDR_RegTable[] =
        {
            ISP_REG_IDX(HDR_REG_HDR_LONG_WBG_GAIN_R),
            ISP_REG_IDX(HDR_REG_HDR_LONG_WBG_GAIN_GR),
            ISP_REG_IDX(HDR_REG_HDR_LONG_WBG_GAIN_GB),
            ISP_REG_IDX(HDR_REG_HDR_LONG_WBG_GAIN_B),
            ISP_REG_IDX(HDR_REG_HDR_SHORT_WBG_GAIN_R),
            ISP_REG_IDX(HDR_REG_HDR_SHORT_WBG_GAIN_GR),
            ISP_REG_IDX(HDR_REG_HDR_SHORT_WBG_GAIN_GB),
            ISP_REG_IDX(HDR_REG_HDR_SHORT_WBG_GAIN_B),
        };

        pIspCfg = (void *)pIspHalHandle->isp_hdr_cfg;

        if (nIsHdr)
        {
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[0].nOffsetReg, WBG_CLIP(wbg->r_gain, 0x3FFF), tApplyHDR_RegTable[0].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[1].nOffsetReg, WBG_CLIP(wbg->gr_gain, 0x3FFF), tApplyHDR_RegTable[1].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[2].nOffsetReg, WBG_CLIP(wbg->gb_gain, 0x3FFF), tApplyHDR_RegTable[2].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[3].nOffsetReg, WBG_CLIP(wbg->b_gain, 0x3FFF), tApplyHDR_RegTable[3].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[4].nOffsetReg, WBG_CLIP(wbg->r_gain, 0x3FFF), tApplyHDR_RegTable[4].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[5].nOffsetReg, WBG_CLIP(wbg->gr_gain, 0x3FFF), tApplyHDR_RegTable[5].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[6].nOffsetReg, WBG_CLIP(wbg->gb_gain, 0x3FFF), tApplyHDR_RegTable[6].nMaskReg);
            ISP_RegWM(pIspCfg, tApplyHDR_RegTable[7].nOffsetReg, WBG_CLIP(wbg->b_gain, 0x3FFF), tApplyHDR_RegTable[7].nMaskReg);
        }
    }
}

int ISP_IQ_WBG_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    tIspRegIndexTableWM tISP_IQ_WBG_Cfg_ISP0_RegTable[] = { ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_EN), ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_EN), };
    ISP_RegWM((void *)handle->isp_gain0_cfg, tISP_IQ_WBG_Cfg_ISP0_RegTable[0].nOffsetReg, wbg->before_denoise, tISP_IQ_WBG_Cfg_ISP0_RegTable[0].nMaskReg);
    ISP_RegWM((void *)handle->isp_gain0_cfg, tISP_IQ_WBG_Cfg_ISP0_RegTable[1].nOffsetReg, !wbg->before_denoise, tISP_IQ_WBG_Cfg_ISP0_RegTable[1].nMaskReg);
    _ISP_IQ_WB_PrePostGain_Cfg(hnd, wbg, wbg->before_denoise, wbg->bWbgIsHdrMode);
    return 0;
}

int ISP_IQ_WBG_LSC_ALSC_SrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource)
{
    return 0;
}

int ISP_IQ_Init_Cfg_CameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable)
{
    return 0;
}

int HalIsp_LoadBank(ISP_HAL_HANDLE hnd, volatile u16 *dest, volatile u16 *src)
{
    int n;

    for (n = 0; n < 256; n += 2)
    {
        ISP_RegW(hnd, (void *)dest, n, src[n]);
    }
    return 0;
}

int HalIsp_ReadBank(ISP_HAL_HANDLE hnd, volatile u16 *dest, volatile u16 *src)
{
    int n;

    for (n = 0; n < 256; n++)
    {
        dest[n] = src[n];
    }
    return 0;
}
