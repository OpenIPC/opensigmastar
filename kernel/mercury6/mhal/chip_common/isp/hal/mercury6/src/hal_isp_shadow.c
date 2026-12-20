#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../pub/hal_isp_shadow.h"
#include "../inc/hal_reg_rw.h"

static int _HalIsp_RegW(ISP_HAL_HANDLE hnd, short unsigned int *dest, short unsigned int *src_start, short unsigned int *src_end);
int HalIsp_ApplyOBC_b(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyRGBIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyGAMA16to16ISP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyGAMAC2C_P1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_ApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalISP_ApplyShadow(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ApplyWDR_LOC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
inline int HalIsp_SetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
inline int HalIsp_GetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl);
int HalIsp_ApplyWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);
int HalIsp_ReadWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage);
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
static inline void _ISP_IQ_WB_PrePostGain_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg, u8 nPrePost, u8 nIsHdr);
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
#define BPFC_REG_PFC_U_STR_MASK                          0x007F
#define BPFC_REG_PFC_V_STR_OFFSET                        0x7C
#define BPFC_REG_PFC_V_STR_MASK                          0x007F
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
#define DPC_REG_DEF_PIX_NO_MASK                          0x01FF
#define DPC_REG_DEF_PIX_CROP_X_OFFSET                    0xD8
#define DPC_REG_DEF_PIX_CROP_X_MASK                      0x1FFF
#define DPC_REG_DEF_PIX_CROP_Y_OFFSET                    0xDA
#define DPC_REG_DEF_PIX_CROP_Y_MASK                      0x1FFF
#define DPC_REG_DEF_PIX_CROP_X_END_OFFSET                0xDC
#define DPC_REG_DEF_PIX_CROP_X_END_MASK                  0x1FFF
#define DPC_REG_DEF_PIX_CROP_Y_END_OFFSET                0xDE
#define DPC_REG_DEF_PIX_CROP_Y_END_MASK                  0x1FFF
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
#define SHP_REG_SIIR_SIGSLOPE_X_OFFSET                   0x04
#define SHP_REG_SIIR_SIGSLOPE_X_MASK                     0x00FF
#define SHP_REG_SIIR_SIGMAX_X_OFFSET                     0x06
#define SHP_REG_SIIR_SIGMAX_X_MASK                       0x00FF
#define SHP_REG_SIIR_SIGCOR_X_OFFSET                     0x06
#define SHP_REG_SIIR_SIGCOR_X_MASK                       0x3F00
#define SHP_REG_SIIR_SIGSLOPE_Y_OFFSET                   0x08
#define SHP_REG_SIIR_SIGSLOPE_Y_MASK                     0x00FF
#define SHP_REG_SIIR_SIGMAX_Y_OFFSET                     0x0A
#define SHP_REG_SIIR_SIGMAX_Y_MASK                       0x00FF
#define SHP_REG_SIIR_SIGCOR_Y_OFFSET                     0x0A
#define SHP_REG_SIIR_SIGCOR_Y_MASK                       0x3F00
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
#define SHP_REG_SIIR_KER_MOTLIM_0_OFFSET                 0x70
#define SHP_REG_SIIR_KER_MOTLIM_0_MASK                   0x003F
#define SHP_REG_SIIR_KER_MOTLIM_14_OFFSET                0x7E
#define SHP_REG_SIIR_KER_MOTLIM_14_MASK                  0x003F
#define SHP_REG_EE_STDV_GAIN0_OFFSET                     0x94
#define SHP_REG_EE_STDV_GAIN0_MASK                       0x00FF
#define SHP_REG_EE_STDV_GAIN6_OFFSET                     0x9A
#define SHP_REG_EE_STDV_GAIN6_MASK                       0x00FF
#define SHP_REG_EE_STDV_GAIN_SFT_X0_OFFSET               0x9C
#define SHP_REG_EE_STDV_GAIN_SFT_X0_MASK                 0x000F
#define SHP_REG_EE_STDV_GAIN_SFT_X1_OFFSET               0x9C
#define SHP_REG_EE_STDV_GAIN_SFT_X1_MASK                 0x00F0
#define SHP_REG_EE_STDV_GAIN_SFT_X2_OFFSET               0x9C
#define SHP_REG_EE_STDV_GAIN_SFT_X2_MASK                 0x0F00
#define SHP_REG_EE_STDV_GAIN_SFT_X3_OFFSET               0x9C
#define SHP_REG_EE_STDV_GAIN_SFT_X3_MASK                 0xF000
#define SHP_REG_EE_STDV_GAIN_SFT_X4_OFFSET               0x9E
#define SHP_REG_EE_STDV_GAIN_SFT_X4_MASK                 0x000F
#define SHP_REG_EE_STDV_GAIN_SFT_X5_OFFSET               0x9E
#define SHP_REG_EE_STDV_GAIN_SFT_X5_MASK                 0x00F0
#define SHP_REG_EE_ADJBYHUE0_OFFSET                      0xA0
#define SHP_REG_EE_ADJBYHUE0_MASK                        0x00FF
#define SHP_REG_EE_ADJBYHUE22_OFFSET                     0xB6
#define SHP_REG_EE_ADJBYHUE22_MASK                       0x00FF
#define SHP_REG_EE_SAT_TH1_OFFSET                        0xB8
#define SHP_REG_EE_SAT_TH1_MASK                          0x007F
#define SHP_REG_EE_SAT_TH2_OFFSET                        0xB8
#define SHP_REG_EE_SAT_TH2_MASK                          0x7F00
#define SHP_REG_EE_SAT_SLOPE_OFFSET                      0xBA
#define SHP_REG_EE_SAT_SLOPE_MASK                        0x1FFF
#define SHP_REG_EE_SAT_LOWBOUND_OFFSET                   0xBC
#define SHP_REG_EE_SAT_LOWBOUND_MASK                     0x03FF
#define SHP_REG_EE_SAT_OFFSET_OFFSET                     0xBE
#define SHP_REG_EE_SAT_OFFSET_MASK                       0x03FF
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
#define SHP_REG_EE_GAINBYHUE_EN_OFFSET                   0xE4
#define SHP_REG_EE_GAINBYHUE_EN_MASK                     0x0020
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
#define YEE0_REG_YEE_CUSTOMFLT_VH_H0_OFFSET              0x00
#define YEE0_REG_YEE_CUSTOMFLT_VH_H0_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_H8_OFFSET              0x08
#define YEE0_REG_YEE_CUSTOMFLT_VH_H8_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_H7_OFFSET              0x10
#define YEE0_REG_YEE_CUSTOMFLT_NZ_H7_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H0_OFFSET             0x12
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H0_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H1_OFFSET             0x12
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H1_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H2_OFFSET             0x14
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H2_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H3_OFFSET             0x14
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H3_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H4_OFFSET             0x16
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H4_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H5_OFFSET             0x16
#define YEE0_REG_YEE_CUSTOMFLT_ALL_H5_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_VH_M0_OFFSET              0x18
#define YEE0_REG_YEE_CUSTOMFLT_VH_M0_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_M8_OFFSET              0x20
#define YEE0_REG_YEE_CUSTOMFLT_VH_M8_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_M0_OFFSET              0x24
#define YEE0_REG_YEE_CUSTOMFLT_NZ_M0_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_M8_OFFSET              0x2C
#define YEE0_REG_YEE_CUSTOMFLT_NZ_M8_MASK                0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M0_OFFSET             0x2C
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M0_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M1_OFFSET             0x2E
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M1_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M2_OFFSET             0x2E
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M2_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M3_OFFSET             0x30
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M3_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M4_OFFSET             0x30
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M4_MASK               0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M5_OFFSET             0x32
#define YEE0_REG_YEE_CUSTOMFLT_ALL_M5_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_H11_OFFSET          0x3E
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_H11_MASK            0x007F
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_M0_OFFSET           0x40
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_M0_MASK             0x007F
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_M12_OFFSET          0x4C
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_M12_MASK            0x007F
#define YEE0_REG_YEE_CUSTOMFLT_VH_ML7_OFFSET             0x54
#define YEE0_REG_YEE_CUSTOMFLT_VH_ML7_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_ML0_OFFSET             0x56
#define YEE0_REG_YEE_CUSTOMFLT_NZ_ML0_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_NZ_ML8_OFFSET             0x5E
#define YEE0_REG_YEE_CUSTOMFLT_NZ_ML8_MASK               0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML0_OFFSET            0x5E
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML0_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML1_OFFSET            0x60
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML1_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML2_OFFSET            0x60
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML2_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML3_OFFSET            0x62
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML3_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML4_OFFSET            0x62
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML4_MASK              0x7F00
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML5_OFFSET            0x64
#define YEE0_REG_YEE_CUSTOMFLT_ALL_ML5_MASK              0x007F
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_ML11_OFFSET         0x70
#define YEE0_REG_YEE_CUSTOMFLT_EIGHT_ML11_MASK           0x007F
#define YEE0_REG_YEE_MAT_SFT_VH_H_OFFSET                 0x80
#define YEE0_REG_YEE_MAT_SFT_VH_H_MASK                   0x0007
#define YEE0_REG_YEE_MAT_SFT_VH_M_OFFSET                 0x80
#define YEE0_REG_YEE_MAT_SFT_VH_M_MASK                   0x0070
#define YEE0_REG_YEE_MAT_SFT_NZ_H_OFFSET                 0x80
#define YEE0_REG_YEE_MAT_SFT_NZ_H_MASK                   0x0700
#define YEE0_REG_YEE_MAT_SFT_NZ_M_OFFSET                 0x80
#define YEE0_REG_YEE_MAT_SFT_NZ_M_MASK                   0x7000
#define YEE0_REG_YEE_MAT_SFT_EI_H_OFFSET                 0x82
#define YEE0_REG_YEE_MAT_SFT_EI_H_MASK                   0x0007
#define YEE0_REG_YEE_MAT_SFT_EI_M_OFFSET                 0x82
#define YEE0_REG_YEE_MAT_SFT_EI_M_MASK                   0x0070
#define YEE0_REG_YEE_MAT_SFT_ALL_H_OFFSET                0x82
#define YEE0_REG_YEE_MAT_SFT_ALL_H_MASK                  0x0700
#define YEE0_REG_YEE_MAT_SFT_ALL_M_OFFSET                0x82
#define YEE0_REG_YEE_MAT_SFT_ALL_M_MASK                  0x7000
#define YEE0_REG_YEE_MAT_SFT_VH_ML_OFFSET                0x84
#define YEE0_REG_YEE_MAT_SFT_VH_ML_MASK                  0x0007
#define YEE0_REG_YEE_MAT_SFT_NZ_ML_OFFSET                0x84
#define YEE0_REG_YEE_MAT_SFT_NZ_ML_MASK                  0x0070
#define YEE0_REG_YEE_MAT_SFT_EI_ML_OFFSET                0x84
#define YEE0_REG_YEE_MAT_SFT_EI_ML_MASK                  0x0700
#define YEE0_REG_YEE_MAT_SFT_ALL_ML_OFFSET               0x84
#define YEE0_REG_YEE_MAT_SFT_ALL_ML_MASK                 0x7000
#define YEE0_REG_YEE_MAT_GAIN_VH_H_OFFSET                0x86
#define YEE0_REG_YEE_MAT_GAIN_VH_H_MASK                  0x007F
#define YEE0_REG_YEE_MAT_GAIN_VH_M_OFFSET                0x86
#define YEE0_REG_YEE_MAT_GAIN_VH_M_MASK                  0x7F00
#define YEE0_REG_YEE_MAT_GAIN_NZ_H_OFFSET                0x88
#define YEE0_REG_YEE_MAT_GAIN_NZ_H_MASK                  0x007F
#define YEE0_REG_YEE_MAT_GAIN_NZ_M_OFFSET                0x88
#define YEE0_REG_YEE_MAT_GAIN_NZ_M_MASK                  0x7F00
#define YEE0_REG_YEE_MAT_GAIN_EI_H_OFFSET                0x8A
#define YEE0_REG_YEE_MAT_GAIN_EI_H_MASK                  0x007F
#define YEE0_REG_YEE_MAT_GAIN_EI_M_OFFSET                0x8A
#define YEE0_REG_YEE_MAT_GAIN_EI_M_MASK                  0x7F00
#define YEE0_REG_YEE_MAT_GAIN_ALL_H_OFFSET               0x8C
#define YEE0_REG_YEE_MAT_GAIN_ALL_H_MASK                 0x007F
#define YEE0_REG_YEE_MAT_GAIN_ALL_M_OFFSET               0x8C
#define YEE0_REG_YEE_MAT_GAIN_ALL_M_MASK                 0x7F00
#define YEE0_REG_YEE_MAT_GAIN_VH_ML_OFFSET               0x8E
#define YEE0_REG_YEE_MAT_GAIN_VH_ML_MASK                 0x007F
#define YEE0_REG_YEE_MAT_GAIN_NZ_ML_OFFSET               0x8E
#define YEE0_REG_YEE_MAT_GAIN_NZ_ML_MASK                 0x7F00
#define YEE0_REG_YEE_MAT_GAIN_EI_ML_OFFSET               0x90
#define YEE0_REG_YEE_MAT_GAIN_EI_ML_MASK                 0x007F
#define YEE0_REG_YEE_MAT_GAIN_ALL_ML_OFFSET              0x90
#define YEE0_REG_YEE_MAT_GAIN_ALL_ML_MASK                0x7F00
#define YEE0_REG_YEE_SBL_SFT_X0_OFFSET                   0x92
#define YEE0_REG_YEE_SBL_SFT_X0_MASK                     0x000F
#define YEE0_REG_YEE_SBL_SFT_X1_OFFSET                   0x92
#define YEE0_REG_YEE_SBL_SFT_X1_MASK                     0x00F0
#define YEE0_REG_YEE_SBL_SFT_X2_OFFSET                   0x92
#define YEE0_REG_YEE_SBL_SFT_X2_MASK                     0x0F00
#define YEE0_REG_YEE_SBL_SFT_X3_OFFSET                   0x92
#define YEE0_REG_YEE_SBL_SFT_X3_MASK                     0xF000
#define YEE0_REG_YEE_SBL_SFT_X4_OFFSET                   0x94
#define YEE0_REG_YEE_SBL_SFT_X4_MASK                     0x000F
#define YEE0_REG_YEE_SBL_LUT_Y0_OFFSET                   0x94
#define YEE0_REG_YEE_SBL_LUT_Y0_MASK                     0x7F00
#define YEE0_REG_YEE_SBL_LUT_Y1_OFFSET                   0x96
#define YEE0_REG_YEE_SBL_LUT_Y1_MASK                     0x007F
#define YEE0_REG_YEE_SBL_LUT_Y2_OFFSET                   0x96
#define YEE0_REG_YEE_SBL_LUT_Y2_MASK                     0x7F00
#define YEE0_REG_YEE_SBL_LUT_Y3_OFFSET                   0x98
#define YEE0_REG_YEE_SBL_LUT_Y3_MASK                     0x007F
#define YEE0_REG_YEE_SBL_LUT_Y4_OFFSET                   0x98
#define YEE0_REG_YEE_SBL_LUT_Y4_MASK                     0x7F00
#define YEE0_REG_YEE_SBL_LUT_Y5_OFFSET                   0x9A
#define YEE0_REG_YEE_SBL_LUT_Y5_MASK                     0x007F
#define YEE0_REG_YEE_DIR_GAIN_H_OFFSET                   0x9C
#define YEE0_REG_YEE_DIR_GAIN_H_MASK                     0x007F
#define YEE0_REG_YEE_ALL_GAIN_H_OFFSET                   0x9C
#define YEE0_REG_YEE_ALL_GAIN_H_MASK                     0x7F00
#define YEE0_REG_YEE_DIR_GAIN_M_OFFSET                   0x9E
#define YEE0_REG_YEE_DIR_GAIN_M_MASK                     0x007F
#define YEE0_REG_YEE_ALL_GAIN_M_OFFSET                   0x9E
#define YEE0_REG_YEE_ALL_GAIN_M_MASK                     0x7F00
#define YEE0_REG_YEE_LIMIT_H_OFFSET                      0xA0
#define YEE0_REG_YEE_LIMIT_H_MASK                        0x03FF
#define YEE0_REG_YEE_LIMIT_M_OFFSET                      0xA2
#define YEE0_REG_YEE_LIMIT_M_MASK                        0x03FF
#define YEE0_REG_YEE_COR1_DIR_H_OFFSET                   0xA4
#define YEE0_REG_YEE_COR1_DIR_H_MASK                     0x003F
#define YEE0_REG_YEE_COR1_ALL_H_OFFSET                   0xA4
#define YEE0_REG_YEE_COR1_ALL_H_MASK                     0x3F00
#define YEE0_REG_YEE_COR1_DIR_M_OFFSET                   0xA6
#define YEE0_REG_YEE_COR1_DIR_M_MASK                     0x003F
#define YEE0_REG_YEE_COR1_ALL_M_OFFSET                   0xA6
#define YEE0_REG_YEE_COR1_ALL_M_MASK                     0x3F00
#define YEE0_REG_YEE_DIR_GAIN_ML_OFFSET                  0xA8
#define YEE0_REG_YEE_DIR_GAIN_ML_MASK                    0x007F
#define YEE0_REG_YEE_ALL_GAIN_ML_OFFSET                  0xA8
#define YEE0_REG_YEE_ALL_GAIN_ML_MASK                    0x7F00
#define YEE0_REG_YEE_LIMIT_ML_OFFSET                     0xAA
#define YEE0_REG_YEE_LIMIT_ML_MASK                       0x03FF
#define YEE0_REG_YEE_COR1_DIR_ML_OFFSET                  0xAC
#define YEE0_REG_YEE_COR1_DIR_ML_MASK                    0x003F
#define YEE0_REG_YEE_COR1_ALL_ML_OFFSET                  0xAC
#define YEE0_REG_YEE_COR1_ALL_ML_MASK                    0x3F00
#define YEE0_REG_YEE_EN_OFFSET                           0xC0
#define YEE0_REG_YEE_EN_MASK                             0x0001
#define YEE0_REG_YEE_MOT_EN_OFFSET                       0xC0
#define YEE0_REG_YEE_MOT_EN_MASK                         0x0002
#define YEE0_REG_SW_YEE_AUTO_PROFILE_OFFSET              0xC0
#define YEE0_REG_SW_YEE_AUTO_PROFILE_MASK                0x0004
#define YEE0_REG_SW_YEE_GAIN_SMOOTH_OFFSET               0xC0
#define YEE0_REG_SW_YEE_GAIN_SMOOTH_MASK                 0xFF00
#define YEE0_REG_YEE_LUMA_SEG0_OFFSET                    0xC2
#define YEE0_REG_YEE_LUMA_SEG0_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG1_OFFSET                    0xC4
#define YEE0_REG_YEE_LUMA_SEG1_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG2_OFFSET                    0xC6
#define YEE0_REG_YEE_LUMA_SEG2_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG3_OFFSET                    0xC8
#define YEE0_REG_YEE_LUMA_SEG3_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG4_OFFSET                    0xCA
#define YEE0_REG_YEE_LUMA_SEG4_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG5_OFFSET                    0xCC
#define YEE0_REG_YEE_LUMA_SEG5_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG6_OFFSET                    0xCE
#define YEE0_REG_YEE_LUMA_SEG6_MASK                      0x03FF
#define YEE0_REG_YEE_LUMA_SEG7_OFFSET                    0xD0
#define YEE0_REG_YEE_LUMA_SEG7_MASK                      0x03FF
#define YEE0_REG_YEE_SMOT0_OFFSET                        0xD2
#define YEE0_REG_YEE_SMOT0_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT1_OFFSET                        0xD4
#define YEE0_REG_YEE_SMOT1_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT2_OFFSET                        0xD6
#define YEE0_REG_YEE_SMOT2_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT3_OFFSET                        0xD8
#define YEE0_REG_YEE_SMOT3_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT4_OFFSET                        0xDA
#define YEE0_REG_YEE_SMOT4_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT5_OFFSET                        0xDC
#define YEE0_REG_YEE_SMOT5_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT6_OFFSET                        0xDE
#define YEE0_REG_YEE_SMOT6_MASK                          0x03FF
#define YEE0_REG_YEE_SMOT7_OFFSET                        0xE0
#define YEE0_REG_YEE_SMOT7_MASK                          0x03FF
#define YEE0_REG_YEE_MOT_NR_STR0_OFFSET                  0xE2
#define YEE0_REG_YEE_MOT_NR_STR0_MASK                    0x003F
#define YEE0_REG_YEE_MOT_NR_STR15_OFFSET                 0xF2
#define YEE0_REG_YEE_MOT_NR_STR15_MASK                   0x3F00
#define YEE1_REG_YEE_MOT_NR_GAIN_OFFSET                  0x00
#define YEE1_REG_YEE_MOT_NR_GAIN_MASK                    0x001F
#define YEE1_REG_YEE_MOT_GAIN_STDV0_OFFSET               0x02
#define YEE1_REG_YEE_MOT_GAIN_STDV0_MASK                 0x003F
#define YEE1_REG_YEE_MOT_GAIN_STDV14_OFFSET              0x10
#define YEE1_REG_YEE_MOT_GAIN_STDV14_MASK                0x003F
#define YEE1_REG_YEE_DN_RATIO_SFT_X0_OFFSET              0x12
#define YEE1_REG_YEE_DN_RATIO_SFT_X0_MASK                0x000F
#define YEE1_REG_YEE_DN_RATIO_SFT_X1_OFFSET              0x12
#define YEE1_REG_YEE_DN_RATIO_SFT_X1_MASK                0x00F0
#define YEE1_REG_YEE_DN_RATIO_SFT_X2_OFFSET              0x12
#define YEE1_REG_YEE_DN_RATIO_SFT_X2_MASK                0x0F00
#define YEE1_REG_YEE_DN_RATIO_SFT_X3_OFFSET              0x12
#define YEE1_REG_YEE_DN_RATIO_SFT_X3_MASK                0xF000
#define YEE1_REG_YEE_DN_RATIO_SFT_X4_OFFSET              0x14
#define YEE1_REG_YEE_DN_RATIO_SFT_X4_MASK                0x000F
#define YEE1_REG_YEE_DN_RATIO_SFT_X5_OFFSET              0x14
#define YEE1_REG_YEE_DN_RATIO_SFT_X5_MASK                0x00F0
#define YEE1_REG_YEE_DN_RATIO0_OFFSET                    0x14
#define YEE1_REG_YEE_DN_RATIO0_MASK                      0x1F00
#define YEE1_REG_YEE_DN_RATIO1_OFFSET                    0x16
#define YEE1_REG_YEE_DN_RATIO1_MASK                      0x001F
#define YEE1_REG_YEE_DN_RATIO2_OFFSET                    0x16
#define YEE1_REG_YEE_DN_RATIO2_MASK                      0x1F00
#define YEE1_REG_YEE_DN_RATIO3_OFFSET                    0x18
#define YEE1_REG_YEE_DN_RATIO3_MASK                      0x001F
#define YEE1_REG_YEE_DN_RATIO4_OFFSET                    0x18
#define YEE1_REG_YEE_DN_RATIO4_MASK                      0x1F00
#define YEE1_REG_YEE_DN_RATIO5_OFFSET                    0x1A
#define YEE1_REG_YEE_DN_RATIO5_MASK                      0x001F
#define YEE1_REG_YEE_DN_RATIO6_OFFSET                    0x1A
#define YEE1_REG_YEE_DN_RATIO6_MASK                      0x1F00
#define YEE1_REG_YEE_NN_RATIO_SFT_X0_OFFSET              0x1C
#define YEE1_REG_YEE_NN_RATIO_SFT_X0_MASK                0x000F
#define YEE1_REG_YEE_NN_RATIO_SFT_X1_OFFSET              0x1C
#define YEE1_REG_YEE_NN_RATIO_SFT_X1_MASK                0x00F0
#define YEE1_REG_YEE_NN_RATIO_SFT_X2_OFFSET              0x1C
#define YEE1_REG_YEE_NN_RATIO_SFT_X2_MASK                0x0F00
#define YEE1_REG_YEE_NN_RATIO_SFT_X3_OFFSET              0x1C
#define YEE1_REG_YEE_NN_RATIO_SFT_X3_MASK                0xF000
#define YEE1_REG_YEE_NN_RATIO_SFT_X4_OFFSET              0x1E
#define YEE1_REG_YEE_NN_RATIO_SFT_X4_MASK                0x000F
#define YEE1_REG_YEE_NN_RATIO_SFT_X5_OFFSET              0x1E
#define YEE1_REG_YEE_NN_RATIO_SFT_X5_MASK                0x00F0
#define YEE1_REG_YEE_NN_RATIO0_OFFSET                    0x1E
#define YEE1_REG_YEE_NN_RATIO0_MASK                      0x1F00
#define YEE1_REG_YEE_NN_RATIO1_OFFSET                    0x20
#define YEE1_REG_YEE_NN_RATIO1_MASK                      0x001F
#define YEE1_REG_YEE_NN_RATIO2_OFFSET                    0x20
#define YEE1_REG_YEE_NN_RATIO2_MASK                      0x1F00
#define YEE1_REG_YEE_NN_RATIO3_OFFSET                    0x22
#define YEE1_REG_YEE_NN_RATIO3_MASK                      0x001F
#define YEE1_REG_YEE_NN_RATIO4_OFFSET                    0x22
#define YEE1_REG_YEE_NN_RATIO4_MASK                      0x1F00
#define YEE1_REG_YEE_NN_RATIO5_OFFSET                    0x24
#define YEE1_REG_YEE_NN_RATIO5_MASK                      0x001F
#define YEE1_REG_YEE_NN_RATIO6_OFFSET                    0x24
#define YEE1_REG_YEE_NN_RATIO6_MASK                      0x1F00
#define YEE1_REG_YEE_DNRSEL_OFFSET                       0x26
#define YEE1_REG_YEE_DNRSEL_MASK                         0x0001
#define YEE1_REG_YEE_NNRSEL_OFFSET                       0x26
#define YEE1_REG_YEE_NNRSEL_MASK                         0x0002
#define YEE1_REG_YEE_MOTIONNRSEL_OFFSET                  0x26
#define YEE1_REG_YEE_MOTIONNRSEL_MASK                    0x000C
#define YEE1_REG_YEE_LABEL_SEL_OFFSET                    0x2A
#define YEE1_REG_YEE_LABEL_SEL_MASK                      0x0001
#define YEE1_REG_YEE_STATE_COR_OFFSET                    0x2C
#define YEE1_REG_YEE_STATE_COR_MASK                      0x00FF
#define YEE1_REG_YEE_STATE_GAIN_OFFSET                   0x2C
#define YEE1_REG_YEE_STATE_GAIN_MASK                     0x0700
#define YEE1_REG_YEE_STATE_SFT_OFFSET                    0x2C
#define YEE1_REG_YEE_STATE_SFT_MASK                      0x3000
#define YEE1_REG_YEE_MID_DIR_MOT0_OFFSET                 0x2E
#define YEE1_REG_YEE_MID_DIR_MOT0_MASK                   0x01FF
#define YEE1_REG_YEE_MID_DIR_MOT15_OFFSET                0x4C
#define YEE1_REG_YEE_MID_DIR_MOT15_MASK                  0x01FF
#define YEE1_REG_YEE_MID_ALL_MOT0_OFFSET                 0x4E
#define YEE1_REG_YEE_MID_ALL_MOT0_MASK                   0x01FF
#define YEE1_REG_YEE_MID_ALL_MOT15_OFFSET                0x6C
#define YEE1_REG_YEE_MID_ALL_MOT15_MASK                  0x01FF
#define YEE1_REG_YEE_HIGH_DIR0_OFFSET                    0x6E
#define YEE1_REG_YEE_HIGH_DIR0_MASK                      0x01FF
#define YEE1_REG_YEE_HIGH_DIR1_OFFSET                    0x70
#define YEE1_REG_YEE_HIGH_DIR1_MASK                      0x01FF
#define YEE1_REG_YEE_HIGH_DIR2_OFFSET                    0x72
#define YEE1_REG_YEE_HIGH_DIR2_MASK                      0x01FF
#define YEE1_REG_YEE_HIGH_ALL0_OFFSET                    0x74
#define YEE1_REG_YEE_HIGH_ALL0_MASK                      0x01FF
#define YEE1_REG_YEE_HIGH_ALL1_OFFSET                    0x76
#define YEE1_REG_YEE_HIGH_ALL1_MASK                      0x01FF
#define YEE1_REG_YEE_HIGH_ALL2_OFFSET                    0x78
#define YEE1_REG_YEE_HIGH_ALL2_MASK                      0x01FF
#define YEE1_REG_YEE_DTL_EN_OFFSET                       0x7A
#define YEE1_REG_YEE_DTL_EN_MASK                         0x0001
#define YEE1_REG_YEE_DTL_GAIN_OFFSET                     0x7A
#define YEE1_REG_YEE_DTL_GAIN_MASK                       0x00F8
#define YEE1_REG_YEE_DIR_STR_OFFSET                      0x7A
#define YEE1_REG_YEE_DIR_STR_MASK                        0x0F00
#define YEE1_REG_YEE_DTL_MOT_GAIN0_OFFSET                0x7C
#define YEE1_REG_YEE_DTL_MOT_GAIN0_MASK                  0x01FF
#define YEE1_REG_YEE_DTL_MOT_GAIN15_OFFSET               0x9A
#define YEE1_REG_YEE_DTL_MOT_GAIN15_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR0_OFFSET               0x9C
#define YEE1_REG_YEE_LABELE_WEISTR0_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR1_OFFSET               0x9E
#define YEE1_REG_YEE_LABELE_WEISTR1_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR2_OFFSET               0xA0
#define YEE1_REG_YEE_LABELE_WEISTR2_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR3_OFFSET               0xA2
#define YEE1_REG_YEE_LABELE_WEISTR3_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR4_OFFSET               0xA4
#define YEE1_REG_YEE_LABELE_WEISTR4_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR5_OFFSET               0xA6
#define YEE1_REG_YEE_LABELE_WEISTR5_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR6_OFFSET               0xA8
#define YEE1_REG_YEE_LABELE_WEISTR6_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR7_OFFSET               0xAA
#define YEE1_REG_YEE_LABELE_WEISTR7_MASK                 0x01FF
#define YEE1_REG_YEE_LABELE_WEISTR8_OFFSET               0xAC
#define YEE1_REG_YEE_LABELE_WEISTR8_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR0_OFFSET               0xAE
#define YEE1_REG_YEE_LABELN_WEISTR0_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR1_OFFSET               0xB0
#define YEE1_REG_YEE_LABELN_WEISTR1_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR2_OFFSET               0xB2
#define YEE1_REG_YEE_LABELN_WEISTR2_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR3_OFFSET               0xB4
#define YEE1_REG_YEE_LABELN_WEISTR3_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR4_OFFSET               0xB6
#define YEE1_REG_YEE_LABELN_WEISTR4_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR5_OFFSET               0xB8
#define YEE1_REG_YEE_LABELN_WEISTR5_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR6_OFFSET               0xBC
#define YEE1_REG_YEE_LABELN_WEISTR6_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR7_OFFSET               0xBE
#define YEE1_REG_YEE_LABELN_WEISTR7_MASK                 0x01FF
#define YEE1_REG_YEE_LABELN_WEISTR8_OFFSET               0xC0
#define YEE1_REG_YEE_LABELN_WEISTR8_MASK                 0x01FF
#define YEE1_REG_YEE_N_AREA_GAIN_OFFSET                  0xC2
#define YEE1_REG_YEE_N_AREA_GAIN_MASK                    0x007F
#define YEE1_REG_YEE_STDVY0_OFFSET                       0xCA
#define YEE1_REG_YEE_STDVY0_MASK                         0x00FF
#define YEE1_REG_YEE_STDVY1_OFFSET                       0xCA
#define YEE1_REG_YEE_STDVY1_MASK                         0xFF00
#define YEE1_REG_YEE_STDVY2_OFFSET                       0xCC
#define YEE1_REG_YEE_STDVY2_MASK                         0x00FF
#define YEE1_REG_YEE_STDVY3_OFFSET                       0xCC
#define YEE1_REG_YEE_STDVY3_MASK                         0xFF00
#define YEE1_REG_YEE_STDVY4_OFFSET                       0xCE
#define YEE1_REG_YEE_STDVY4_MASK                         0x00FF
#define YEE1_REG_YEE_STDVY5_OFFSET                       0xCE
#define YEE1_REG_YEE_STDVY5_MASK                         0xFF00
#define YEE1_REG_YEE_STDVY6_OFFSET                       0xD0
#define YEE1_REG_YEE_STDVY6_MASK                         0x00FF
#define YEE1_REG_YEE_STDVY7_OFFSET                       0xD0
#define YEE1_REG_YEE_STDVY7_MASK                         0xFF00
#define YEE1_REG_YEE_STDVY8_OFFSET                       0xD2
#define YEE1_REG_YEE_STDVY8_MASK                         0x00FF
#define YEE1_REG_YEE_STDV_GAIN_SFT_X0_OFFSET             0xD4
#define YEE1_REG_YEE_STDV_GAIN_SFT_X0_MASK               0x000F
#define YEE1_REG_YEE_STDV_GAIN_SFT_X1_OFFSET             0xD4
#define YEE1_REG_YEE_STDV_GAIN_SFT_X1_MASK               0x00F0
#define YEE1_REG_YEE_STDV_GAIN_SFT_X2_OFFSET             0xD4
#define YEE1_REG_YEE_STDV_GAIN_SFT_X2_MASK               0x0F00
#define YEE1_REG_YEE_STDV_GAIN_SFT_X3_OFFSET             0xD4
#define YEE1_REG_YEE_STDV_GAIN_SFT_X3_MASK               0xF000
#define YEE1_REG_YEE_STDV_GAIN_SFT_X4_OFFSET             0xD6
#define YEE1_REG_YEE_STDV_GAIN_SFT_X4_MASK               0x000F
#define YEE1_REG_YEE_STDV_GAIN_SFT_X5_OFFSET             0xD6
#define YEE1_REG_YEE_STDV_GAIN_SFT_X5_MASK               0x00F0
#define YEE1_REG_YEE_STDV_GAIN0_OFFSET                   0xD8
#define YEE1_REG_YEE_STDV_GAIN0_MASK                     0x00FF
#define YEE1_REG_YEE_STDV_GAIN1_OFFSET                   0xD8
#define YEE1_REG_YEE_STDV_GAIN1_MASK                     0xFF00
#define YEE1_REG_YEE_STDV_GAIN2_OFFSET                   0xDA
#define YEE1_REG_YEE_STDV_GAIN2_MASK                     0x00FF
#define YEE1_REG_YEE_STDV_GAIN3_OFFSET                   0xDA
#define YEE1_REG_YEE_STDV_GAIN3_MASK                     0xFF00
#define YEE1_REG_YEE_STDV_GAIN4_OFFSET                   0xDC
#define YEE1_REG_YEE_STDV_GAIN4_MASK                     0x00FF
#define YEE1_REG_YEE_STDV_GAIN5_OFFSET                   0xDC
#define YEE1_REG_YEE_STDV_GAIN5_MASK                     0xFF00
#define YEE1_REG_YEE_STDV_GAIN6_OFFSET                   0xDE
#define YEE1_REG_YEE_STDV_GAIN6_MASK                     0x00FF
#define YEE2_REG_YEE_FIL_SFT_OFFSET                      0x00
#define YEE2_REG_YEE_FIL_SFT_MASK                        0x0007
#define YEE2_REG_YEE_FIL_CLP_MIN_OFFSET                  0x00
#define YEE2_REG_YEE_FIL_CLP_MIN_MASK                    0x00F0
#define YEE2_REG_YEE_FIL_CLP_MAX_OFFSET                  0x00
#define YEE2_REG_YEE_FIL_CLP_MAX_MASK                    0x0F00
#define YEE2_REG_YEE_FIL_RATIO_OFFSET                    0x00
#define YEE2_REG_YEE_FIL_RATIO_MASK                      0x3000
#define YEE2_REG_YEE_FIL_CENTER_OFFSET                   0x02
#define YEE2_REG_YEE_FIL_CENTER_MASK                     0x000F
#define YEE2_REG_YEE_EDGE_GAIN_OFFSET                    0x04
#define YEE2_REG_YEE_EDGE_GAIN_MASK                      0x03FF
#define YEE2_REG_YEE_COR_MOT_GAIN0_OFFSET                0x06
#define YEE2_REG_YEE_COR_MOT_GAIN0_MASK                  0x00FF
#define YEE2_REG_YEE_COR_MOT_GAIN14_OFFSET               0x14
#define YEE2_REG_YEE_COR_MOT_GAIN14_MASK                 0x00FF
#define YEE2_REG_YEE_COR_P0_OFFSET                       0x16
#define YEE2_REG_YEE_COR_P0_MASK                         0x00FF
#define YEE2_REG_YEE_COR_P1_OFFSET                       0x16
#define YEE2_REG_YEE_COR_P1_MASK                         0xFF00
#define YEE2_REG_YEE_COR_P2_OFFSET                       0x18
#define YEE2_REG_YEE_COR_P2_MASK                         0x00FF
#define YEE2_REG_YEE_COR_P3_OFFSET                       0x18
#define YEE2_REG_YEE_COR_P3_MASK                         0xFF00
#define YEE2_REG_YEE_COR_P4_OFFSET                       0x1A
#define YEE2_REG_YEE_COR_P4_MASK                         0x00FF
#define YEE2_REG_YEE_COR_P5_OFFSET                       0x1A
#define YEE2_REG_YEE_COR_P5_MASK                         0xFF00
#define YEE2_REG_YEE_COR_P6_OFFSET                       0x1C
#define YEE2_REG_YEE_COR_P6_MASK                         0x00FF
#define YEE2_REG_YEE_COR_P7_OFFSET                       0x1C
#define YEE2_REG_YEE_COR_P7_MASK                         0xFF00
#define YEE2_REG_YEE_COR_P8_OFFSET                       0x1E
#define YEE2_REG_YEE_COR_P8_MASK                         0x00FF
#define YEE2_REG_YEE_COR_N0_OFFSET                       0x1E
#define YEE2_REG_YEE_COR_N0_MASK                         0xFF00
#define YEE2_REG_YEE_COR_N1_OFFSET                       0x20
#define YEE2_REG_YEE_COR_N1_MASK                         0x00FF
#define YEE2_REG_YEE_COR_N2_OFFSET                       0x20
#define YEE2_REG_YEE_COR_N2_MASK                         0xFF00
#define YEE2_REG_YEE_COR_N3_OFFSET                       0x22
#define YEE2_REG_YEE_COR_N3_MASK                         0x00FF
#define YEE2_REG_YEE_COR_N4_OFFSET                       0x22
#define YEE2_REG_YEE_COR_N4_MASK                         0xFF00
#define YEE2_REG_YEE_COR_N5_OFFSET                       0x24
#define YEE2_REG_YEE_COR_N5_MASK                         0x00FF
#define YEE2_REG_YEE_COR_N6_OFFSET                       0x24
#define YEE2_REG_YEE_COR_N6_MASK                         0xFF00
#define YEE2_REG_YEE_COR_N7_OFFSET                       0x26
#define YEE2_REG_YEE_COR_N7_MASK                         0x00FF
#define YEE2_REG_YEE_COR_N8_OFFSET                       0x26
#define YEE2_REG_YEE_COR_N8_MASK                         0xFF00
#define YEE2_REG_YEE_SCALE_P0_OFFSET                     0x28
#define YEE2_REG_YEE_SCALE_P0_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_P1_OFFSET                     0x28
#define YEE2_REG_YEE_SCALE_P1_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_P2_OFFSET                     0x2A
#define YEE2_REG_YEE_SCALE_P2_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_P3_OFFSET                     0x2A
#define YEE2_REG_YEE_SCALE_P3_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_P4_OFFSET                     0x2C
#define YEE2_REG_YEE_SCALE_P4_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_P5_OFFSET                     0x2C
#define YEE2_REG_YEE_SCALE_P5_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_P6_OFFSET                     0x2E
#define YEE2_REG_YEE_SCALE_P6_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_P7_OFFSET                     0x2E
#define YEE2_REG_YEE_SCALE_P7_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_P8_OFFSET                     0x30
#define YEE2_REG_YEE_SCALE_P8_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_N0_OFFSET                     0x30
#define YEE2_REG_YEE_SCALE_N0_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_N1_OFFSET                     0x32
#define YEE2_REG_YEE_SCALE_N1_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_N2_OFFSET                     0x32
#define YEE2_REG_YEE_SCALE_N2_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_N3_OFFSET                     0x34
#define YEE2_REG_YEE_SCALE_N3_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_N4_OFFSET                     0x34
#define YEE2_REG_YEE_SCALE_N4_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_N5_OFFSET                     0x36
#define YEE2_REG_YEE_SCALE_N5_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_N6_OFFSET                     0x36
#define YEE2_REG_YEE_SCALE_N6_MASK                       0xFF00
#define YEE2_REG_YEE_SCALE_N7_OFFSET                     0x38
#define YEE2_REG_YEE_SCALE_N7_MASK                       0x00FF
#define YEE2_REG_YEE_SCALE_N8_OFFSET                     0x38
#define YEE2_REG_YEE_SCALE_N8_MASK                       0xFF00
#define YEE2_REG_YEE_ETC_SFT_X0_OFFSET                   0x3A
#define YEE2_REG_YEE_ETC_SFT_X0_MASK                     0x000F
#define YEE2_REG_YEE_ETC_SFT_X1_OFFSET                   0x3A
#define YEE2_REG_YEE_ETC_SFT_X1_MASK                     0x00F0
#define YEE2_REG_YEE_ETC_SFT_X2_OFFSET                   0x3A
#define YEE2_REG_YEE_ETC_SFT_X2_MASK                     0x0F00
#define YEE2_REG_YEE_ETC_SFT_X3_OFFSET                   0x3A
#define YEE2_REG_YEE_ETC_SFT_X3_MASK                     0xF000
#define YEE2_REG_YEE_ETC_SFT_X4_OFFSET                   0x3C
#define YEE2_REG_YEE_ETC_SFT_X4_MASK                     0x000F
#define YEE2_REG_YEE_ETC_SFT_X5_OFFSET                   0x3C
#define YEE2_REG_YEE_ETC_SFT_X5_MASK                     0x00F0
#define YEE2_REG_YEE_ETC_P0_OFFSET                       0x40
#define YEE2_REG_YEE_ETC_P0_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P1_OFFSET                       0x42
#define YEE2_REG_YEE_ETC_P1_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P2_OFFSET                       0x44
#define YEE2_REG_YEE_ETC_P2_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P3_OFFSET                       0x46
#define YEE2_REG_YEE_ETC_P3_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P4_OFFSET                       0x48
#define YEE2_REG_YEE_ETC_P4_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P5_OFFSET                       0x4A
#define YEE2_REG_YEE_ETC_P5_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_P6_OFFSET                       0x4C
#define YEE2_REG_YEE_ETC_P6_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N0_OFFSET                       0x4E
#define YEE2_REG_YEE_ETC_N0_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N1_OFFSET                       0x50
#define YEE2_REG_YEE_ETC_N1_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N2_OFFSET                       0x52
#define YEE2_REG_YEE_ETC_N2_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N3_OFFSET                       0x54
#define YEE2_REG_YEE_ETC_N3_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N4_OFFSET                       0x56
#define YEE2_REG_YEE_ETC_N4_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N5_OFFSET                       0x58
#define YEE2_REG_YEE_ETC_N5_MASK                         0x03FF
#define YEE2_REG_YEE_ETC_N6_OFFSET                       0x5A
#define YEE2_REG_YEE_ETC_N6_MASK                         0x03FF
#define YEE2_REG_YEE_OVERSHOOT_TH_OFFSET                 0x5C
#define YEE2_REG_YEE_OVERSHOOT_TH_MASK                   0x03FF
#define YEE2_REG_YEE_UNDERSHOOT_TH_OFFSET                0x5E
#define YEE2_REG_YEE_UNDERSHOOT_TH_MASK                  0x03FF
#define YEE2_REG_YEE_GAIN_BYMOT0_OFFSET                  0x60
#define YEE2_REG_YEE_GAIN_BYMOT0_MASK                    0x00FF
#define YEE2_REG_YEE_GAIN_BYMOT14_OFFSET                 0x6E
#define YEE2_REG_YEE_GAIN_BYMOT14_MASK                   0x00FF
#define YEE2_REG_YEE_BOUNDARY_TH_Y0_OFFSET               0x70
#define YEE2_REG_YEE_BOUNDARY_TH_Y0_MASK                 0x00FF
#define YEE2_REG_YEE_BOUNDARY_TH_Y1_OFFSET               0x70
#define YEE2_REG_YEE_BOUNDARY_TH_Y1_MASK                 0xFF00
#define YEE2_REG_YEE_BOUNDARY_TH_Y2_OFFSET               0x72
#define YEE2_REG_YEE_BOUNDARY_TH_Y2_MASK                 0x00FF
#define YEE2_REG_YEE_BOUNDARY_TH_Y3_OFFSET               0x72
#define YEE2_REG_YEE_BOUNDARY_TH_Y3_MASK                 0xFF00
#define YEE2_REG_YEE_BOUNDARY_TH_Y4_OFFSET               0x74
#define YEE2_REG_YEE_BOUNDARY_TH_Y4_MASK                 0x00FF
#define YEE2_REG_YEE_BOUNDARY_TH_Y5_OFFSET               0x74
#define YEE2_REG_YEE_BOUNDARY_TH_Y5_MASK                 0xFF00
#define YEE2_REG_YEE_BOUNDARY_TH_Y6_OFFSET               0x76
#define YEE2_REG_YEE_BOUNDARY_TH_Y6_MASK                 0x00FF
#define YEE2_REG_YEE_BOUNDARY_TH_Y7_OFFSET               0x76
#define YEE2_REG_YEE_BOUNDARY_TH_Y7_MASK                 0xFF00
#define YEE2_REG_YEE_BOUNDARY_TH_Y8_OFFSET               0x78
#define YEE2_REG_YEE_BOUNDARY_TH_Y8_MASK                 0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN0_OFFSET           0x78
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN0_MASK             0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN1_OFFSET           0x7A
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN1_MASK             0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN2_OFFSET           0x7A
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN2_MASK             0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN3_OFFSET           0x7C
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN3_MASK             0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN4_OFFSET           0x7C
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN4_MASK             0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN5_OFFSET           0x7E
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN5_MASK             0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN6_OFFSET           0x7E
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN6_MASK             0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN7_OFFSET           0x80
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN7_MASK             0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN8_OFFSET           0x80
#define YEE2_REG_YEE_BOUNDARY_LUT_GAIN8_MASK             0xFF00
#define YEE2_REG_YEE_BOUNDARY_SFT_X0_OFFSET              0x82
#define YEE2_REG_YEE_BOUNDARY_SFT_X0_MASK                0x000F
#define YEE2_REG_YEE_BOUNDARY_SFT_X1_OFFSET              0x82
#define YEE2_REG_YEE_BOUNDARY_SFT_X1_MASK                0x00F0
#define YEE2_REG_YEE_BOUNDARY_SFT_X2_OFFSET              0x82
#define YEE2_REG_YEE_BOUNDARY_SFT_X2_MASK                0x0F00
#define YEE2_REG_YEE_BOUNDARY_SFT_X3_OFFSET              0x82
#define YEE2_REG_YEE_BOUNDARY_SFT_X3_MASK                0xF000
#define YEE2_REG_YEE_BOUNDARY_SFT_X4_OFFSET              0x84
#define YEE2_REG_YEE_BOUNDARY_SFT_X4_MASK                0x000F
#define YEE2_REG_YEE_BOUNDARY_SFT_X5_OFFSET              0x84
#define YEE2_REG_YEE_BOUNDARY_SFT_X5_MASK                0x00F0
#define YEE2_REG_YEE_BOUNDARY_LUT0_OFFSET                0x86
#define YEE2_REG_YEE_BOUNDARY_LUT0_MASK                  0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT1_OFFSET                0x86
#define YEE2_REG_YEE_BOUNDARY_LUT1_MASK                  0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT2_OFFSET                0x88
#define YEE2_REG_YEE_BOUNDARY_LUT2_MASK                  0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT3_OFFSET                0x88
#define YEE2_REG_YEE_BOUNDARY_LUT3_MASK                  0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT4_OFFSET                0x8A
#define YEE2_REG_YEE_BOUNDARY_LUT4_MASK                  0x00FF
#define YEE2_REG_YEE_BOUNDARY_LUT5_OFFSET                0x8A
#define YEE2_REG_YEE_BOUNDARY_LUT5_MASK                  0xFF00
#define YEE2_REG_YEE_BOUNDARY_LUT6_OFFSET                0x8C
#define YEE2_REG_YEE_BOUNDARY_LUT6_MASK                  0x00FF
#define YEE2_REG_YEE_ROI_EN_OFFSET                       0xA0
#define YEE2_REG_YEE_ROI_EN_MASK                         0x0001
#define YEE2_REG_YEE_ROI_STR0_OFFSET                     0xA2
#define YEE2_REG_YEE_ROI_STR0_MASK                       0x00FF
#define YEE2_REG_YEE_ROI_STR1_OFFSET                     0xA2
#define YEE2_REG_YEE_ROI_STR1_MASK                       0xFF00
#define YEE2_REG_YEE_ROI_STR2_OFFSET                     0xA4
#define YEE2_REG_YEE_ROI_STR2_MASK                       0x00FF
#define YEE2_REG_YEE_ROI_STR3_OFFSET                     0xA4
#define YEE2_REG_YEE_ROI_STR3_MASK                       0xFF00
#define YEE2_REG_YEE_ROI_STR4_OFFSET                     0xA6
#define YEE2_REG_YEE_ROI_STR4_MASK                       0x00FF
#define YEE2_REG_YEE_ROI_STR5_OFFSET                     0xA6
#define YEE2_REG_YEE_ROI_STR5_MASK                       0xFF00
#define YEE2_REG_YEE_ROI_STR6_OFFSET                     0xA8
#define YEE2_REG_YEE_ROI_STR6_MASK                       0x00FF
#define YEE2_REG_YEE_ROI_STR7_OFFSET                     0xA8
#define YEE2_REG_YEE_ROI_STR7_MASK                       0xFF00
#define YEE2_REG_YEE_HIGH_DIR_MOT0_OFFSET                0xAA
#define YEE2_REG_YEE_HIGH_DIR_MOT0_MASK                  0x01FF
#define YEE2_REG_YEE_HIGH_DIR_MOT15_OFFSET               0xC8
#define YEE2_REG_YEE_HIGH_DIR_MOT15_MASK                 0x01FF
#define YEE2_REG_YEE_HIGH_ALL_MOT0_OFFSET                0xCA
#define YEE2_REG_YEE_HIGH_ALL_MOT0_MASK                  0x01FF
#define YEE2_REG_YEE_HIGH_ALL_MOT15_OFFSET               0xE8
#define YEE2_REG_YEE_HIGH_ALL_MOT15_MASK                 0x01FF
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
    Mercury6_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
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
    Mercury6_reg_isp_gain0 *src = &pIspShdPerFrame->isp_gain0_cfg;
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
    volatile Mercury6_reg_isp_dpc *dest = hal->isp_dpc_cfg;
    Mercury6_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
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
    Mercury6_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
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

inline int HalIsp_ApplyBSNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_ci *dest = hal->isp_ci_cfg;
    Mercury6_reg_isp_ci *src = &pIspShd->isp_ci_cfg;
    static tIspRegIndexTableWM tApplyDM_RegTable[] =
    {
        ISP_REG_IDX(CI_REG_DEMOSAIC_EN),
        ISP_REG_IDX(CI_REG_DEMOIRE_EN),
        ISP_REG_IDX(CI_REG_HDTL_EN),
        ISP_REG_IDX(CI_REG_MDTL_EN),
        ISP_REG_IDX(CI_REG_SMOOTH_EN),
        ISP_REG_IDX(CI_REG_DBG_MODE),
        ISP_REG_IDX(CI_REG_DEMOSAIC_BYPASS),
        ISP_REG_IDX(CI_REG_DEMOSAIC_HBLANK),
        ISP_REG_IDX(CI_REG_DEMOSAIC_ALPHA),
        ISP_REG_IDX(CI_REG_DEMOSAIC_ISO_TH),
        ISP_REG_IDX(CI_REG_DEMOSAIC_GRADIENT_THRESH),
        ISP_REG_IDX(CI_REG_BYPASS_COLORCHECK),
        ISP_REG_IDX(CI_REG_COLOR_OFT),
        ISP_REG_IDX(CI_REG_COLOR_RATIO),
        ISP_REG_IDX(CI_REG_SMOOTH_RANGE),
        ISP_REG_IDX(CI_REG_SMOOTH_STR),
        ISP_REG_IDX(CI_REG_DEMOIRE_COLOR_SPACE_SEL),
        ISP_REG_IDX(CI_REG_DEMOIRE_RBVAR_MODE_SEL),
        ISP_REG_IDX(CI_REG_DEMOIRE_FD_MODE_SEL),
        ISP_REG_IDX(CI_REG_DEMOIRE_PRESERVE),
        ISP_REG_IDX(CI_REG_DEMOIRE_COR),
        ISP_REG_IDX(CI_REG_DEMOIRE_STR),
        ISP_REG_IDX(CI_REG_CDW_EDGE_PRESERVE),
        ISP_REG_IDX(CI_REG_CDW_COR),
        ISP_REG_IDX(CI_REG_CDW_STR),
        ISP_REG_IDX(CI_REG_CDW_REMAP_X0),
        ISP_REG_IDX(CI_REG_CDW_REMAP_X1),
        ISP_REG_IDX(CI_REG_CDW_REMAP_X2),
        ISP_REG_IDX(CI_REG_CDW_REMAP_Y0),
        ISP_REG_IDX(CI_REG_CDW_REMAP_Y1),
        ISP_REG_IDX(CI_REG_CDW_REMAP_Y2),
    };

    ISP_RegIndexTableWM((void *)hal->isp_ci_cfg, src, tApplyDM_RegTable, sizeof(tApplyDM_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + CI_REG_HDTL_GAIN_X0_OFFSET, (u16 *)src + CI_REG_HDTL_GAIN_X0_OFFSET, (u16 *)src + CI_REG_MDTL_GAIN_YP6_OFFSET);
    return 0;
}

int HalIsp_ApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
    static tIspRegIndexTableWM tApplyGammaC2A_RegTable[] =
    {
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_EN),
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_MAX_EN),
        ISP_REG_IDX(PXL1_REG_ISP_GAMMA_12TO10_MAX_DATA),
    };

    ISP_RegIndexTableWM((void *)hal->isp_pxl1_cfg, src, tApplyGammaC2A_RegTable, sizeof(tApplyGammaC2A_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

inline int HalIsp_ApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_ct_spk *src = &pIspShd->isp_ct_spk_cfg;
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
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_rgbir *src = &pIspShd->isp_rgbir_cfg;
    static tIspRegIndexTableWM tApplyRGBIR_RegTable[] =
    {
        ISP_REG_IDX(RGBIR_REG_IR_MODE),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5),
        ISP_REG_IDX(RGBIR_REG_IR_OFT_CMP_RATIO),
        ISP_REG_IDX(RGBIR_REG_IR_DIR_SCALER),
    };

    ISP_RegIndexTableWM((void *)hal->isp_rgbir_cfg, src, tApplyRGBIR_RegTable, sizeof(tApplyRGBIR_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

inline int HalIsp_ApplyFalseColor(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyDECOMP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_decomp *src = &pIspShd->isp_decomp_cfg;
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

inline int HalIsp_ApplyFPN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

inline int HalIsp_ApplyFPNP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyOBCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_gain1 *src = &pIspShdPerFrame->isp_gain1_cfg;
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

inline int HalIsp_ApplyGAMA16to16ISP(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

inline int HalIsp_ApplyGAMAC2C_P1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyLSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_lsc *dest1 = hal->isp_lsc_cfg;
    Mercury6_reg_isp_lsc *src1 = &pIspShd->isp_lsc_cfg;
    static tIspRegIndexTableWM tApplyLSC_RegTable[] =
    {
        ISP_REG_IDX(LSC_REG_LSC_EN),
        ISP_REG_IDX(LSC_REG_LSC_DITH_EN),
        ISP_REG_IDX(LSC_REG_ISP_LSC_CENTER_X),
        ISP_REG_IDX(LSC_REG_ISP_LSC_CENTER_Y),
        ISP_REG_IDX(LSC_REG_ISP_LSC_SHIFT),
        ISP_REG_IDX(LSC_REG_ISP_LSC_GLB_GAIN),
        ISP_REG_IDX(LSC_REG_ISP_LSC_RATE_X),
        ISP_REG_IDX(LSC_REG_ISP_LSC_RATE_Y),
    };

    ISP_RegIndexTableWM((void *)hal->isp_lsc_cfg, src1, tApplyLSC_RegTable, sizeof(tApplyLSC_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest1 + LSC_REG_ISP_LSC_R_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_R_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_R_GAIN_TABLE_31_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest1 + LSC_REG_ISP_LSC_G_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_G_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_G_GAIN_TABLE_31_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest1 + LSC_REG_ISP_LSC_B_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_B_GAIN_TABLE_0_OFFSET, (u16 *)src1 + LSC_REG_ISP_LSC_B_GAIN_TABLE_31_OFFSET);
    return 0;
}

inline int HalIsp_ApplyLSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyALSC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_alsc *dest = hal->isp_alsc_cfg;
    Mercury6_reg_isp_alsc *src = &pIspShd->isp_alsc_cfg;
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

inline int HalIsp_ApplyALSCP1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplyHDR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_hdr *dest = hal->isp_hdr_cfg;
    Mercury6_reg_isp_hdr *src = &pIspShd->isp_hdr_cfg;
    static tIspRegIndexTableWM tApplyHDR_RegTable[] =
    {
        ISP_REG_IDX(HDR_REG_HDR_MOTION_BLEND_LUMA_EN),
        ISP_REG_IDX(HDR_REG_HDR_LONG_OBC_EN),
        ISP_REG_IDX(HDR_REG_HDR_LONG_WBG_EN),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_OBC_EN),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_WBG_EN),
        ISP_REG_IDX(HDR_REG_HDR_DBG_MODE),
        ISP_REG_IDX(HDR_REG_HDR_VAL_SCALING),
        ISP_REG_IDX(HDR_REG_HDR_NR_EN),
        ISP_REG_IDX(HDR_REG_HDR_VAR_CNT),
        ISP_REG_IDX(HDR_REG_HDR_VAR_TH),
        ISP_REG_IDX(HDR_REG_HDR_EDGE_TH1),
        ISP_REG_IDX(HDR_REG_HDR_EDGE_TH2),
        ISP_REG_IDX(HDR_REG_HDR_NR_BLEND_NORM),
        ISP_REG_IDX(HDR_REG_HDR_RATIO),
        ISP_REG_IDX(HDR_REG_HDR_C_REF_SEL),
        ISP_REG_IDX(HDR_REG_HDR_DYN_RATIO_EN),
        ISP_REG_IDX(HDR_REG_HDR_BIN_WIDTH_NORM),
        ISP_REG_IDX(HDR_REG_HDR_BIN_X_TH1),
        ISP_REG_IDX(HDR_REG_HDR_BIN_X_TH2),
        ISP_REG_IDX(HDR_REG_HDR_UPPER_BND),
        ISP_REG_IDX(HDR_REG_HDR_LOWER_BND),
        ISP_REG_IDX(HDR_REG_HDR_Y_SRC_SEL),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_LUMA_SEL),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_MAXVAL_MODE),
        ISP_REG_IDX(HDR_REG_HDR_NOISE_LEVEL_LUMA_SEL),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_TABLE_SEL),
        ISP_REG_IDX(HDR_REG_HDR_YWT_TH1),
        ISP_REG_IDX(HDR_REG_HDR_YWT_TH2),
        ISP_REG_IDX(HDR_REG_HDR_YWT_NORM),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_TH),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_NORM_FACTOR),
        ISP_REG_IDX(HDR_REG_HDR_MOTION_BLEND_LUMA_TH),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X0),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X1),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X2),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X3),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X4),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_X5),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y0),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y1),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y2),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y3),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y4),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y5),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONP_ADJ_Y6),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X0),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X1),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X2),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X3),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X4),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_X5),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y0),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y1),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y2),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y3),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y4),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y5),
        ISP_REG_IDX(HDR_REG_HDR_MOTIONN_ADJ_Y6),
        ISP_REG_IDX(HDR_REG_HDR_EXP_RATIO),
        ISP_REG_IDX(HDR_REG_HDR_OB_ADD_OFT_R),
        ISP_REG_IDX(HDR_REG_HDR_OB_ADD_OFT_GR),
        ISP_REG_IDX(HDR_REG_HDR_OB_ADD_OFT_GB),
        ISP_REG_IDX(HDR_REG_HDR_OB_ADD_OFT_B),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_YC_UP),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_R),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_R_1),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_GR_1),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_GB_1),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_B),
        ISP_REG_IDX(HDR_REG_HDR_LUMA_OB_MINUS_OFT_B_1),
        ISP_REG_IDX(HDR_REG_HDR_LONG_OBC_OFT_R),
        ISP_REG_IDX(HDR_REG_HDR_LONG_OBC_OFT_GR),
        ISP_REG_IDX(HDR_REG_HDR_LONG_OBC_OFT_GB),
        ISP_REG_IDX(HDR_REG_HDR_LONG_OBC_OFT_B),
        ISP_REG_IDX(HDR_REG_HDR_LONG_CLIP_UB),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_OBC_OFT_R),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_OBC_OFT_GR),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_OBC_OFT_GB),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_OBC_OFT_B),
        ISP_REG_IDX(HDR_REG_HDR_SHORT_CLIP_UB),
    };

    ISP_RegIndexTableWM((void *)hal->isp_hdr_cfg, src, tApplyHDR_RegTable, sizeof(tApplyHDR_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + HDR_REG_HDR_DYN_RATIO0_OFFSET, (u16 *)src + HDR_REG_HDR_DYN_RATIO0_OFFSET, (u16 *)src + HDR_REG_HDR_DYN_RATIO15_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + HDR_REG_HDR_NOISE_LEVEL_0_OFFSET, (u16 *)src + HDR_REG_HDR_NOISE_LEVEL_0_OFFSET, (u16 *)src + HDR_REG_HDR_NOISE_LEVEL_15_OFFSET);
    return 0;
}

inline int HalIsp_ApplyHDR16to12(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalIsp_ApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_dpc *src = &pIspShd->isp_dpc_cfg;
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

inline int HalIsp_ApplyNM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

inline int HalIsp_ApplyPostDN(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return 0;
}

int HalISP_ApplyShadow(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;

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
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_wdr0 *src0 = &pIspShd->isp_wdr0_cfg;
    Mercury6_reg_isp_wdr1 *src1 = &pIspShd->isp_wdr1_cfg;

    {
        static tIspRegIndexTableWM tApplyWDR_LOC_WDR0_RegTable[] =
        {
            ISP_REG_IDX(WDR0_REG_WDR_WINW),
            ISP_REG_IDX(WDR0_REG_WDR_WINH),
            ISP_REG_IDX(WDR0_REG_WDR_RECI_WW),
            ISP_REG_IDX(WDR0_REG_WDR_RECI_WH),
            ISP_REG_IDX(WDR0_REG_WDR_OPS_I),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DH_0),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DH_1),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DH_2),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DV_0),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DV_1),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_DV_2),
            ISP_REG_IDX(WDR0_REG_WDR_FIR_BLEND),
            ISP_REG_IDX(WDR0_REG_WDR_EF_RATIO),
            ISP_REG_IDX(WDR0_REG_WDR_EF_BASE),
            ISP_REG_IDX(WDR0_REG_WDR_EFR_RATIO),
            ISP_REG_IDX(WDR0_REG_WDR_EFR_BASE),
        };

        ISP_RegIndexTableWM((void *)hal->isp_wdr0_cfg, src0, tApplyWDR_LOC_WDR0_RegTable, sizeof(tApplyWDR_LOC_WDR0_RegTable) / sizeof(tIspRegIndexTableWM));
    }
    {
        static tIspRegIndexTableWM tApplyWDR_LOC_WDR1_RegTable[] =
        {
            ISP_REG_IDX(WDR1_REG_WDR_EN),
            ISP_REG_IDX(WDR1_REG_WDR_ACDC_EN),
            ISP_REG_IDX(WDR1_REG_WDR_BLEND_F),
            ISP_REG_IDX(WDR1_REG_WDR_DITHER_EN),
            ISP_REG_IDX(WDR1_REG_WDR_BNDL_DC),
            ISP_REG_IDX(WDR1_REG_WDR_FRAME_1ST_EN),
            ISP_REG_IDX(WDR1_REG_WDR_TRUNC_EN),
            ISP_REG_IDX(WDR1_REG_WDR_F_BYPASS),
            ISP_REG_IDX(WDR1_REG_WDR_BLEND_GAMMA),
            ISP_REG_IDX(WDR1_REG_WDR_ALPHA_GAMMA),
            ISP_REG_IDX(WDR1_REG_WDR_SAT_SRC),
            ISP_REG_IDX(WDR1_REG_WDR_BLEND_V),
            ISP_REG_IDX(WDR1_REG_WDR_STRENGTH),
            ISP_REG_IDX(WDR1_REG_WDR_BOXW),
            ISP_REG_IDX(WDR1_REG_WDR_BOXH),
            ISP_REG_IDX(WDR1_REG_WDR_BOX_XNUM_M1),
            ISP_REG_IDX(WDR1_REG_WDR_BOX_YNUM_M1),
            ISP_REG_IDX(WDR1_REG_WDR_RECI_MW),
            ISP_REG_IDX(WDR1_REG_WDR_RECI_MH),
            ISP_REG_IDX(WDR1_REG_WDR_FRAMEW_M1_LOCAL),
            ISP_REG_IDX(WDR1_REG_WDR_FRAMEH_M1_LOCAL),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH10),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH11),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH12),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH13),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV10),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV11),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV12),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV13),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH20),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH21),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH22),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CH23),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV20),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV21),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV22),
            ISP_REG_IDX(WDR1_REG_WDR_FIR_CV23),
            ISP_REG_IDX(WDR1_REG_WDR_SYN_L1),
            ISP_REG_IDX(WDR1_REG_WDR_SYN_L2),
            ISP_REG_IDX(WDR1_REG_WDR_SYN_C1),
            ISP_REG_IDX(WDR1_REG_WDR_SYN_C2),
            ISP_REG_IDX(WDR1_REG_WDR_SYN_SLP),
            ISP_REG_IDX(WDR1_REG_WDR_AMPLIMIT_BRIGHT),
            ISP_REG_IDX(WDR1_REG_WDR_AMPLIMIT_DARK),
            ISP_REG_IDX(WDR1_REG_WDR_ACGAIN_G),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S0),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S1),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S2),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S3),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S4),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S5),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_S6),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V0),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V1),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V2),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V3),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V4),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V5),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V6),
            ISP_REG_IDX(WDR1_REG_WDR_OPS_V7),
        };

        ISP_RegIndexTableWM((void *)hal->isp_wdr1_cfg, src1, tApplyWDR_LOC_WDR1_RegTable, sizeof(tApplyWDR_LOC_WDR1_RegTable) / sizeof(tIspRegIndexTableWM));
    }
    return 0;
}

inline int HalIsp_SetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    int bRet = 0;

    return bRet;
}

inline int HalIsp_GetWDRTbl(ISP_HAL_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    int bRet = 0;

    return bRet;
}

int HalIsp_ApplyWDRTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    return HalIsp_SetWDRTbl(hnd, ISP_WDR_TBL_NL, pIspShd->tbl_wdr);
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

int HalIsp_Apply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    void *dest0 = (void *)hal->isp_3dnr0_cfg;
    void *dest1 = (void *)hal->isp_3dnr1_cfg;
    void *dest2 = (void *)hal->isp_3dnr2_cfg;
    void *dest3 = (void *)hal->isp_3dnr3_cfg;
    Mercury6_reg_isp_3dnr0 *src0 = &pIspShd->isp_3dnr0_cfg;
    Mercury6_reg_isp_3dnr1 *src1 = &pIspShd->isp_3dnr1_cfg;
    Mercury6_reg_isp_3dnr2 *src2 = &pIspShd->isp_3dnr2_cfg;
    Mercury6_reg_isp_3dnr3 *src3 = &pIspShd->isp_3dnr3_cfg;

    if (dnr_engine != 0)
        return -1;

    {
        static tIspRegIndexTableWM tApply3DNR_3DNR0_RegTable[] =
        {
            ISP_REG_IDX(DNR0_REG_DIFFBLUR_EN),
            ISP_REG_IDX(DNR0_REG_RGBIR_MODE),
            ISP_REG_IDX(DNR0_REG_MOTION_INIT),
            ISP_REG_IDX(DNR0_REG_1ST_FRAME),
            ISP_REG_IDX(DNR0_REG_SAD_H_SEL),
            ISP_REG_IDX(DNR0_REG_SW_DBG_EN),
            ISP_REG_IDX(DNR0_REG_DIFF_BLUR_DF_OFST),
            ISP_REG_IDX(DNR0_REG_DIFF_BLUR_DF_SFT),
            ISP_REG_IDX(DNR0_REG_NR_STR),
            ISP_REG_IDX(DNR0_REG_NR_STR_FIR),
            ISP_REG_IDX(DNR0_REG_STICKY_SOLVER_EN),
            ISP_REG_IDX(DNR0_REG_STICKY_SOLVER_TH),
            ISP_REG_IDX(DNR0_REG_STICKY_SOLVER_EN_TH),
            ISP_REG_IDX(DNR0_REG_NR_HISTMOV_EN),
            ISP_REG_IDX(DNR0_REG_NR_HISTALPHA_M2S),
            ISP_REG_IDX(DNR0_REG_NR_HISTALPHA_S2M),
            ISP_REG_IDX(DNR0_REG_HIST_MOT_MAP_SW),
            ISP_REG_IDX(DNR0_REG_ALPHA_REFINE_ENABLE),
            ISP_REG_IDX(DNR0_REG_AR_MOT_TH0),
            ISP_REG_IDX(DNR0_REG_AR_MOT_TH1),
            ISP_REG_IDX(DNR0_REG_AR_LUMA_TH0),
            ISP_REG_IDX(DNR0_REG_AR_LUMA_TH1),
            ISP_REG_IDX(DNR0_REG_AR_MOT_SLOPE),
            ISP_REG_IDX(DNR0_REG_AR_LUMA_SLOPE),
            ISP_REG_IDX(DNR0_REG_PR_EN),
            ISP_REG_IDX(DNR0_REG_PR_PFC_DIFF_TH),
            ISP_REG_IDX(DNR0_REG_PR_MOT_TH0),
            ISP_REG_IDX(DNR0_REG_PR_MOT_TH1),
            ISP_REG_IDX(DNR0_REG_PR_MOT_SLOPE),
            ISP_REG_IDX(DNR0_REG_PR_CONTRAST_TH0),
            ISP_REG_IDX(DNR0_REG_PR_CONTRAST_TH1),
            ISP_REG_IDX(DNR0_REG_PR_CONTRAST_SLOPE),
            ISP_REG_IDX(DNR0_REG_PR_RATIO_CONF_0),
            ISP_REG_IDX(DNR0_REG_PR_RATIO_CONF_1),
            ISP_REG_IDX(DNR0_REG_PR_RATIO_CONF_2),
            ISP_REG_IDX(DNR0_REG_PR_RATIO_CONF_3),
            ISP_REG_IDX(DNR0_REG_HIST_UPDATE_PERIOD_0),
            ISP_REG_IDX(DNR0_REG_HIST_UPDATE_PERIOD_1),
            ISP_REG_IDX(DNR0_REG_HIST_UPDATE_PERIOD_2),
        };

        ISP_RegIndexTableWM(dest0, src0, tApply3DNR_3DNR0_RegTable, sizeof(tApply3DNR_3DNR0_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest0 + DNR0_REG_NR_HISTW_LUT_M2S_00_OFFSET, (u16 *)src0 + DNR0_REG_NR_HISTW_LUT_M2S_00_OFFSET, (u16 *)src0 + DNR0_REG_NR_HISTW_LUT_S2M_14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + DNR0_REG_HIST_UPDATE_PERIOD_3_OFFSET, (u16 *)src0 + DNR0_REG_HIST_UPDATE_PERIOD_3_OFFSET, (u16 *)src0 + DNR0_REG_HIST_UPDATE_PERIOD_13_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + DNR0_REG_IIR_BLENDING_W0_OFFSET, (u16 *)src0 + DNR0_REG_IIR_BLENDING_W0_OFFSET, (u16 *)src0 + DNR0_REG_IIR_BLENDING_WB_W14_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApply3DNR_3DNR1_RegTable[] =
        {
            ISP_REG_IDX(DNR1_REG_NE_BLK_MEAN_LB),
            ISP_REG_IDX(DNR1_REG_NE_BLK_MEAN_UB),
            ISP_REG_IDX(DNR1_REG_NE_BLK_SAD_DC_UB),
            ISP_REG_IDX(DNR1_REG_NE_BLK_SAD_UB),
            ISP_REG_IDX(DNR1_REG_NE_BLK_SAD_MIN_LB),
            ISP_REG_IDX(DNR1_REG_NE_NOISE_MEAN_TH_GAIN),
            ISP_REG_IDX(DNR1_REG_NE_NOISE_STD_TH_GAIN),
            ISP_REG_IDX(DNR1_REG_NE_SEG_NUM),
            ISP_REG_IDX(DNR1_REG_PIX_SAMPLE_STEP),
            ISP_REG_IDX(DNR1_REG_LINE_SAMPLE_STEP),
            ISP_REG_IDX(DNR1_REG_NE_INI_INDEX),
            ISP_REG_IDX(DNR1_REG_NE_INDEX_MODE),
            ISP_REG_IDX(DNR1_REG_SW_UPDATE_NE_INFO_MASK),
            ISP_REG_IDX(DNR1_REG_NE_STATUS_CURRENT_INDEX),
            ISP_REG_IDX(DNR1_REG_NE_FRAME_CNT_FREERUN),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS0),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS1),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS2),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS3),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS4),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS5),
            ISP_REG_IDX(DNR1_REG_3DNR_NE_STATUS6),
        };

        ISP_RegIndexTableWM(dest1, src1, tApply3DNR_3DNR1_RegTable, sizeof(tApply3DNR_3DNR1_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MIN_R_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_R_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_R_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MIN_G_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_G_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_G_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MIN_B_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_B_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MIN_B_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MEAN_R_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_R_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_R_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MEAN_G_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_G_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_G_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_NOISE_MEAN_B_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_B_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_NOISE_MEAN_B_11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + DNR1_REG_NE_SEG_NODE_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_SEG_NODE_0_OFFSET, (u16 *)src1 + DNR1_REG_NE_SEG_NODE_10_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApply3DNR_3DNR2_RegTable[] =
        {
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_0),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_1),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_2),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_3),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_4),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_5),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_6),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_7),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_8),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_9),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_10),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_R_11),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_0),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_1),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_2),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_3),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_4),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_5),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_6),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_7),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_8),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_9),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_10),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_G_11),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_0),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_1),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_2),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_3),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_4),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_5),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_6),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_7),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_8),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_9),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_10),
            ISP_REG_IDX(DNR2_REG_MOTION_TH_B_11),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_0),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_1),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_2),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_3),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_4),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_5),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_6),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_7),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_8),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_9),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_10),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_R_11),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_0),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_1),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_2),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_3),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_4),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_5),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_6),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_7),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_8),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_9),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_10),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_G_11),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_0),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_1),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_2),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_3),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_4),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_5),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_6),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_7),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_8),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_9),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_10),
            ISP_REG_IDX(DNR2_REG_MOTION_GAIN_B_11),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_0),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_1),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_2),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_3),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_4),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_5),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_6),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_7),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_8),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_9),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_10),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_11),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_12),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_13),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_14),
            ISP_REG_IDX(DNR2_REG_DNR_LUT_15),
        };

        ISP_RegIndexTableWM(dest2, src2, tApply3DNR_3DNR2_RegTable, sizeof(tApply3DNR_3DNR2_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest2 + DNR2_REG_NPF_NODE_DIST_0_OFFSET, (u16 *)src2 + DNR2_REG_NPF_NODE_DIST_0_OFFSET, (u16 *)src2 + DNR2_REG_NPF_NODE_DIST_11_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApply3DNR_3DNR3_RegTable[] =
        {
            ISP_REG_IDX(DNR3_REG_COMP_ENC_TRUN_RND),
            ISP_REG_IDX(DNR3_REG_COMP_DE_TR_ROUND_MD),
            ISP_REG_IDX(DNR3_REG_COMP_DE_TR_ROUND_ZERO),
            ISP_REG_IDX(DNR3_REG_COMPRESS_EDGEFISRT_ENABLE),
            ISP_REG_IDX(DNR3_REG_DPCM_STEPSIZE_EXPANSION_EN),
            ISP_REG_IDX(DNR3_REG_DPCM_PMIN_LSB_UPDATE_EN),
            ISP_REG_IDX(DNR3_REG_DPCM_SWING_ROUNDER_EN),
            ISP_REG_IDX(DNR3_REG_TR_EXT_EN),
            ISP_REG_IDX(DNR3_REG_AUTO_SWING_ROUNDER_EN),
            ISP_REG_IDX(DNR3_REG_CURVE_MODE_EN),
            ISP_REG_IDX(DNR3_REG_COMPRESS_EDGEFISRT_FINALTH),
            ISP_REG_IDX(DNR3_REG_COMPRESS_EDGEMIN_TH),
            ISP_REG_IDX(DNR3_REG_COMPRESS_EDGEMIN_RATIO),
            ISP_REG_IDX(DNR3_REG_EDGE_DIFFMIN_TH),
            ISP_REG_IDX(DNR3_REG_MODE_EN0),
            ISP_REG_IDX(DNR3_REG_MODE_EN1),
            ISP_REG_IDX(DNR3_REG_MODE_EN2),
            ISP_REG_IDX(DNR3_REG_MODE_EN3),
            ISP_REG_IDX(DNR3_REG_MODE_EN4),
            ISP_REG_IDX(DNR3_REG_MODE_EN5),
            ISP_REG_IDX(DNR3_REG_MODE_EN6),
            ISP_REG_IDX(DNR3_REG_MODE_EN7),
            ISP_REG_IDX(DNR3_REG_MODE_EN8),
            ISP_REG_IDX(DNR3_REG_MODE_EN9),
            ISP_REG_IDX(DNR3_REG_MODE_EN10),
            ISP_REG_IDX(DNR3_REG_TR_EXT_RB),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION0),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION1),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION2),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION3),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION4),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION5),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION6),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION7),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION8),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION9),
            ISP_REG_IDX(DNR3_REG_MODE_DEFINITION10),
        };

        ISP_RegIndexTableWM(dest3, src3, tApply3DNR_3DNR3_RegTable, sizeof(tApply3DNR_3DNR3_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest3 + DNR3_REG_COMP_LUT_OUT1_OFFSET, (u16 *)src3 + DNR3_REG_COMP_LUT_OUT1_OFFSET, (u16 *)src3 + DNR3_REG_UNCOM_LUT_SLOPE16_OFFSET);
    }

    return 0;
}

int HalIsp_Apply3DNR_NE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine)
{
    return 0;
}

int HalIsp_ApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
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
    Mercury6_reg_isp_pxl0 *src = &pIspShd->isp_pxl0_cfg;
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
    Mercury6_reg_isp_pxl1 *src = &pIspShd->isp_pxl1_cfg;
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
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_xnr *src = &pIspShd->isp_xnr_cfg;
    static tIspRegIndexTableWM tApplyXNR_RegTable[] =
    {
        ISP_REG_IDX(XNR_REG_XNR_EN),
        ISP_REG_IDX(XNR_REG_XNR_DW_TH_U),
        ISP_REG_IDX(XNR_REG_XNR_DW_TH_V),
        ISP_REG_IDX(XNR_REG_XNR_DW_TH_BND_U),
        ISP_REG_IDX(XNR_REG_XNR_DW_TH_BND_V),
        ISP_REG_IDX(XNR_REG_XNR_MEAN_YTH),
        ISP_REG_IDX(XNR_REG_XNR_MEAN_UTH),
        ISP_REG_IDX(XNR_REG_XNR_MEAN_VTH),
        ISP_REG_IDX(XNR_REG_XNR_MED_YTH),
        ISP_REG_IDX(XNR_REG_XNR_MED_UTH),
        ISP_REG_IDX(XNR_REG_XNR_MED_VTH),
        ISP_REG_IDX(XNR_REG_XNR_MODE),
        ISP_REG_IDX(XNR_REG_XNR_DUV_LW),
        ISP_REG_IDX(XNR_REG_XNR_DUV_GAP),
        ISP_REG_IDX(XNR_REG_XNR_MOT_Y_TH_INC),
        ISP_REG_IDX(XNR_REG_XNR_MOT_U_TH_INC),
        ISP_REG_IDX(XNR_REG_XNR_MOT_V_TH_INC),
        ISP_REG_IDX(XNR_REG_XNR_BLEND),
    };

    ISP_RegIndexTableWM((void *)hal->isp_xnr_cfg, src, tApplyXNR_RegTable, sizeof(tApplyXNR_RegTable) / sizeof(tIspRegIndexTableWM));
    return 0;
}

int HalIsp_ApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_shp *dest = hal->isp_shp_cfg;
    volatile Mercury6_reg_isp_yee0 *dest0 = hal->isp_yee0_cfg;
    volatile Mercury6_reg_isp_yee1 *dest1 = hal->isp_yee1_cfg;
    volatile Mercury6_reg_isp_yee2 *dest2 = hal->isp_yee2_cfg;
    Mercury6_reg_isp_shp *src = &pIspShd->isp_shp_cfg;
    Mercury6_reg_isp_yee0 *src0 = &pIspShd->isp_yee0_cfg;
    Mercury6_reg_isp_yee1 *src1 = &pIspShd->isp_yee1_cfg;
    Mercury6_reg_isp_yee2 *src2 = &pIspShd->isp_yee2_cfg;

    {
        static tIspRegIndexTableWM tApplyYEE_SHP_RegTable[] =
        {
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X0),
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X1),
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X2),
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X3),
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X4),
            ISP_REG_IDX(SHP_REG_EE_STDV_GAIN_SFT_X5),
            ISP_REG_IDX(SHP_REG_EE_SAT_TH1),
            ISP_REG_IDX(SHP_REG_EE_SAT_TH2),
            ISP_REG_IDX(SHP_REG_EE_SAT_SLOPE),
            ISP_REG_IDX(SHP_REG_EE_SAT_LOWBOUND),
            ISP_REG_IDX(SHP_REG_EE_SAT_OFFSET),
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
            ISP_REG_IDX(SHP_REG_EE_GAINBYHUE_EN),
        };

        ISP_RegIndexTableWM((void *)hal->isp_shp_cfg, src, tApplyYEE_SHP_RegTable, sizeof(tApplyYEE_SHP_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest + SHP_REG_EE_STDV_GAIN0_OFFSET, (u16 *)src + SHP_REG_EE_STDV_GAIN0_OFFSET, (u16 *)src + SHP_REG_EE_STDV_GAIN6_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest + SHP_REG_EE_ADJBYHUE0_OFFSET, (u16 *)src + SHP_REG_EE_ADJBYHUE0_OFFSET, (u16 *)src + SHP_REG_EE_ADJBYHUE22_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE0_RegTable[] =
        {
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_H5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_M5),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML0),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML1),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML2),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML3),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML4),
            ISP_REG_IDX(YEE0_REG_YEE_CUSTOMFLT_ALL_ML5),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_VH_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_VH_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_NZ_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_NZ_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_EI_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_EI_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_ALL_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_ALL_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_VH_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_NZ_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_EI_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_SFT_ALL_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_VH_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_VH_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_NZ_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_NZ_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_EI_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_EI_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_ALL_H),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_ALL_M),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_VH_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_NZ_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_EI_ML),
            ISP_REG_IDX(YEE0_REG_YEE_MAT_GAIN_ALL_ML),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_SFT_X0),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_SFT_X1),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_SFT_X2),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_SFT_X3),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_SFT_X4),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y0),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y1),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y2),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y3),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y4),
            ISP_REG_IDX(YEE0_REG_YEE_SBL_LUT_Y5),
            ISP_REG_IDX(YEE0_REG_YEE_DIR_GAIN_H),
            ISP_REG_IDX(YEE0_REG_YEE_ALL_GAIN_H),
            ISP_REG_IDX(YEE0_REG_YEE_DIR_GAIN_M),
            ISP_REG_IDX(YEE0_REG_YEE_ALL_GAIN_M),
            ISP_REG_IDX(YEE0_REG_YEE_LIMIT_H),
            ISP_REG_IDX(YEE0_REG_YEE_LIMIT_M),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_DIR_H),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_ALL_H),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_DIR_M),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_ALL_M),
            ISP_REG_IDX(YEE0_REG_YEE_DIR_GAIN_ML),
            ISP_REG_IDX(YEE0_REG_YEE_ALL_GAIN_ML),
            ISP_REG_IDX(YEE0_REG_YEE_LIMIT_ML),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_DIR_ML),
            ISP_REG_IDX(YEE0_REG_YEE_COR1_ALL_ML),
            ISP_REG_IDX(YEE0_REG_YEE_EN),
            ISP_REG_IDX(YEE0_REG_YEE_MOT_EN),
            ISP_REG_IDX(YEE0_REG_SW_YEE_AUTO_PROFILE),
            ISP_REG_IDX(YEE0_REG_SW_YEE_GAIN_SMOOTH),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG0),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG1),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG2),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG3),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG4),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG5),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG6),
            ISP_REG_IDX(YEE0_REG_YEE_LUMA_SEG7),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT0),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT1),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT2),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT3),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT4),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT5),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT6),
            ISP_REG_IDX(YEE0_REG_YEE_SMOT7),
        };

        ISP_RegIndexTableWM((void *)hal->isp_yee0_cfg, src0, tApplyYEE_YEE0_RegTable, sizeof(tApplyYEE_YEE0_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_VH_H0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_H0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_H8_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_VH_H8_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_H8_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_NZ_H7_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_VH_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_M8_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_NZ_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_NZ_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_NZ_M8_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_ALL_M5_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_ALL_M5_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_H11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_M0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_M12_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_M12_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_M12_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_VH_ML7_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_NZ_ML0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_NZ_ML0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_NZ_ML8_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_CUSTOMFLT_ALL_ML5_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_ALL_ML5_OFFSET, (u16 *)src0 + YEE0_REG_YEE_CUSTOMFLT_EIGHT_ML11_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest0 + YEE0_REG_YEE_MOT_NR_STR0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_MOT_NR_STR0_OFFSET, (u16 *)src0 + YEE0_REG_YEE_MOT_NR_STR15_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE1_RegTable[] =
        {
            ISP_REG_IDX(YEE1_REG_YEE_MOT_NR_GAIN),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO_SFT_X5),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO0),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO1),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO2),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO3),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO4),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO5),
            ISP_REG_IDX(YEE1_REG_YEE_DN_RATIO6),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO_SFT_X5),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO0),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO1),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO2),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO3),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO4),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO5),
            ISP_REG_IDX(YEE1_REG_YEE_NN_RATIO6),
            ISP_REG_IDX(YEE1_REG_YEE_DNRSEL),
            ISP_REG_IDX(YEE1_REG_YEE_NNRSEL),
            ISP_REG_IDX(YEE1_REG_YEE_MOTIONNRSEL),
            ISP_REG_IDX(YEE1_REG_YEE_LABEL_SEL),
            ISP_REG_IDX(YEE1_REG_YEE_STATE_COR),
            ISP_REG_IDX(YEE1_REG_YEE_STATE_GAIN),
            ISP_REG_IDX(YEE1_REG_YEE_STATE_SFT),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_DIR0),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_DIR1),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_DIR2),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_ALL0),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_ALL1),
            ISP_REG_IDX(YEE1_REG_YEE_HIGH_ALL2),
            ISP_REG_IDX(YEE1_REG_YEE_DTL_EN),
            ISP_REG_IDX(YEE1_REG_YEE_DTL_GAIN),
            ISP_REG_IDX(YEE1_REG_YEE_DIR_STR),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR0),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR1),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR2),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR3),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR4),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR5),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR6),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR7),
            ISP_REG_IDX(YEE1_REG_YEE_LABELE_WEISTR8),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR0),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR1),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR2),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR3),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR4),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR5),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR6),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR7),
            ISP_REG_IDX(YEE1_REG_YEE_LABELN_WEISTR8),
            ISP_REG_IDX(YEE1_REG_YEE_N_AREA_GAIN),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY0),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY1),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY2),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY3),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY4),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY5),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY6),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY7),
            ISP_REG_IDX(YEE1_REG_YEE_STDVY8),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X0),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X1),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X2),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X3),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X4),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN_SFT_X5),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN0),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN1),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN2),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN3),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN4),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN5),
            ISP_REG_IDX(YEE1_REG_YEE_STDV_GAIN6),
        };

        ISP_RegIndexTableWM((void *)hal->isp_yee1_cfg, src1, tApplyYEE_YEE1_RegTable, sizeof(tApplyYEE_YEE1_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest1 + YEE1_REG_YEE_MOT_GAIN_STDV0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MOT_GAIN_STDV0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MOT_GAIN_STDV14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + YEE1_REG_YEE_MID_DIR_MOT0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MID_DIR_MOT0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MID_DIR_MOT15_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + YEE1_REG_YEE_MID_ALL_MOT0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MID_ALL_MOT0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_MID_ALL_MOT15_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest1 + YEE1_REG_YEE_DTL_MOT_GAIN0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_DTL_MOT_GAIN0_OFFSET, (u16 *)src1 + YEE1_REG_YEE_DTL_MOT_GAIN15_OFFSET);
    }
    {
        static tIspRegIndexTableWM tApplyYEE_YEE2_RegTable[] =
        {
            ISP_REG_IDX(YEE2_REG_YEE_FIL_SFT),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CLP_MIN),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CLP_MAX),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_RATIO),
            ISP_REG_IDX(YEE2_REG_YEE_FIL_CENTER),
            ISP_REG_IDX(YEE2_REG_YEE_EDGE_GAIN),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P0),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P1),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P2),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P3),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P4),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P5),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P6),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P7),
            ISP_REG_IDX(YEE2_REG_YEE_COR_P8),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N0),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N1),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N2),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N3),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N4),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N5),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N6),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N7),
            ISP_REG_IDX(YEE2_REG_YEE_COR_N8),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P0),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P1),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P2),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P3),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P4),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P5),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P6),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P7),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_P8),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N0),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N1),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N2),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N3),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N4),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N5),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N6),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N7),
            ISP_REG_IDX(YEE2_REG_YEE_SCALE_N8),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X0),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X1),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X2),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X3),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X4),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_SFT_X5),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P0),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P1),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P2),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P3),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P4),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P5),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_P6),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N0),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N1),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N2),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N3),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N4),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N5),
            ISP_REG_IDX(YEE2_REG_YEE_ETC_N6),
            ISP_REG_IDX(YEE2_REG_YEE_OVERSHOOT_TH),
            ISP_REG_IDX(YEE2_REG_YEE_UNDERSHOOT_TH),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y0),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y1),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y2),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y3),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y4),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y5),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y6),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y7),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_TH_Y8),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN0),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN1),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN2),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN3),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN4),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN5),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN6),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN7),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT_GAIN8),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X0),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X1),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X2),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X3),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X4),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_SFT_X5),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT0),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT1),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT2),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT3),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT4),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT5),
            ISP_REG_IDX(YEE2_REG_YEE_BOUNDARY_LUT6),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_EN),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR0),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR1),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR2),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR3),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR4),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR5),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR6),
            ISP_REG_IDX(YEE2_REG_YEE_ROI_STR7),
        };

        ISP_RegIndexTableWM((void *)hal->isp_yee2_cfg, src2, tApplyYEE_YEE2_RegTable, sizeof(tApplyYEE_YEE2_RegTable) / sizeof(tIspRegIndexTableWM));
        _HalIsp_RegW(hnd, (u16 *)dest2 + YEE2_REG_YEE_COR_MOT_GAIN0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_COR_MOT_GAIN0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_COR_MOT_GAIN14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest2 + YEE2_REG_YEE_GAIN_BYMOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_GAIN_BYMOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_GAIN_BYMOT14_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest2 + YEE2_REG_YEE_HIGH_DIR_MOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_HIGH_DIR_MOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_HIGH_DIR_MOT15_OFFSET);
        _HalIsp_RegW(hnd, (u16 *)dest2 + YEE2_REG_YEE_HIGH_ALL_MOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_HIGH_ALL_MOT0_OFFSET, (u16 *)src2 + YEE2_REG_YEE_HIGH_ALL_MOT15_OFFSET);
    }

    return 0;
}

int HalIsp_ApplySIIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_shp *dest = hal->isp_shp_cfg;
    Mercury6_reg_isp_shp *src = &pIspShd->isp_shp_cfg;
    static tIspRegIndexTableWM tApplySIIR_RegTable[] =
    {
        ISP_REG_IDX(SHP_REG_SIIR_EN),
        ISP_REG_IDX(SHP_REG_SIIR_BYMOT_EN),
        ISP_REG_IDX(SHP_REG_SIIR_WEIDIFF_SFT),
        ISP_REG_IDX(SHP_REG_SIIR_SIGSLOPE_X),
        ISP_REG_IDX(SHP_REG_SIIR_SIGMAX_X),
        ISP_REG_IDX(SHP_REG_SIIR_SIGCOR_X),
        ISP_REG_IDX(SHP_REG_SIIR_SIGSLOPE_Y),
        ISP_REG_IDX(SHP_REG_SIIR_SIGMAX_Y),
        ISP_REG_IDX(SHP_REG_SIIR_SIGCOR_Y),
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

    ISP_RegIndexTableWM((void *)hal->isp_shp_cfg, src, tApplySIIR_RegTable, sizeof(tApplySIIR_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + SHP_REG_SIIR_MOTION_CGAIN_0_OFFSET, (u16 *)src + SHP_REG_SIIR_MOTION_CGAIN_0_OFFSET, (u16 *)src + SHP_REG_SIIR_MOTION_CGAIN_14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + SHP_REG_SIIR_KER_MOTLIM_0_OFFSET, (u16 *)src + SHP_REG_SIIR_KER_MOTLIM_0_OFFSET, (u16 *)src + SHP_REG_SIIR_KER_MOTLIM_14_OFFSET);
    return 0;
}

int HalIsp_ApplyPFC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    Mercury6_reg_isp_bpfc *src = &pIspShd->isp_bpfc_cfg;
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
    Mercury6_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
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
    Mercury6_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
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
    Mercury6_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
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
    Mercury6_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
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
    Mercury6_reg_isp_yuv *src = &pIspShd->isp_yuv_cfg;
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
    volatile Mercury6_reg_isp_log *dest = hal->isp_log_cfg;
    Mercury6_reg_isp_log *src = &pIspShd->isp_log_cfg;
    static tIspRegIndexTableWM tApplyGAMA16to12_RegTable[] =
    {
    };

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
    volatile Mercury6_reg_isp_bnr *dest = hal->isp_bnr_cfg;
    Mercury6_reg_isp_bnr *src = &pIspShd->isp_bnr_cfg;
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
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_mlnr0 *dest = hal->isp_mlnr0_cfg;
    volatile Mercury6_reg_isp_mlnr1 *dest1 = hal->isp_mlnr1_cfg;
    Mercury6_reg_isp_mlnr0 *src = &pIspShd->isp_mlnr0_cfg;
    Mercury6_reg_isp_mlnr1 *src1 = &pIspShd->isp_mlnr1_cfg;
    static tIspRegIndexTableWM tApplyMLNR0_RegTable[] =
    {
        ISP_REG_IDX(MLNR0_REG_MLNR_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_MOT_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_EDGE_BY_MOT_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_HUE_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_EDGE_DBG_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_ROI_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_SMO_BY_MOT_EN),
        ISP_REG_IDX(MLNR0_REG_MLNR_EDGE_BY_MOT_TH0),
        ISP_REG_IDX(MLNR0_REG_MLNR_EDGE_BY_MOT_TH1),
        ISP_REG_IDX(MLNR0_REG_MLNR_NRSTR0),
        ISP_REG_IDX(MLNR0_REG_MLNR_NRSTR1),
        ISP_REG_IDX(MLNR0_REG_MLNR_SMOX),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_SAT_TH1),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_SAT_TH2),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_SAT_SLOPE),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_SAT_OFF),
        ISP_REG_IDX(MLNR0_REG_MLNR_STR_BY_SAT_LB),
    };

    ISP_RegIndexTableWM((void *)hal->isp_mlnr0_cfg, src, tApplyMLNR0_RegTable, sizeof(tApplyMLNR0_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_STR_BY_MOT_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_STR_BY_MOT_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_STR_BY_MOT_LUT14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_LUMA_SEG0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_LUMA_SEG0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_LUMA_SEG7_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_SMOW0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMOW0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMOW14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_EDGT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_EDGT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_EDGT15_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_SMOT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMOT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMOT15_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_STR_BY_HUE_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_STR_BY_HUE_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_STR_BY_HUE_LUT22_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_ROI0_STR_OFFSET, (u16 *)src + MLNR0_REG_ROI0_STR_OFFSET, (u16 *)src + MLNR0_REG_ROI6_STR_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest + MLNR0_REG_MLNR_SMO_BY_MOT_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMO_BY_MOT_LUT0_OFFSET, (u16 *)src + MLNR0_REG_MLNR_SMO_BY_MOT_LUT14_OFFSET);
    _HalIsp_RegW(hnd, (u16 *)dest1 + MLNR1_REG_ROI0_SX_OFFSET, (u16 *)src1 + MLNR1_REG_ROI0_SX_OFFSET, (u16 *)src1 + MLNR1_REG_ROI7_SEGH_OFFSET);
    return 0;
}

int HalIsp_ApplyUVM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage)
{
    isp_hal_handle *hal = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_xnr *dest = hal->isp_xnr_cfg;
    Mercury6_reg_isp_xnr *src = &pIspShd->isp_xnr_cfg;
    static tIspRegIndexTableWM tApplyXNR_RegTable[] =
    {
        ISP_REG_IDX(XNR_REG_XNR_UVM_STRENGTH),
        ISP_REG_IDX(XNR_REG_XNR_SAT_MOT_EN),
    };

    ISP_RegIndexTableWM((void *)hal->isp_xnr_cfg, src, tApplyXNR_RegTable, sizeof(tApplyXNR_RegTable) / sizeof(tIspRegIndexTableWM));
    _HalIsp_RegW(hnd, (u16 *)dest + XNR_REG_XNR_DESAT_BYMOT_0_OFFSET, (u16 *)src + XNR_REG_XNR_DESAT_BYMOT_0_OFFSET, (u16 *)src + XNR_REG_XNR_DESAT_BYMOT_15_OFFSET);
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
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_decomp_cfg, DECOMP_REG_DECOMP_EN, 0);
    ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, 0);

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_NR_STR, 0);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_NR_STR_FIR, 0);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC_EN, 0);
    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC0_EN, 0);
    ISP_REG_WM(handle->isp_gain1_cfg, GAIN1_REG_ISP_OBC1_EN, 0);
    ISP_REG_WM(handle->isp_lsc_cfg, LSC_REG_LSC_EN, 0);
    ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_EN_ALSC, 0);

    ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DPC_EN, 0);
    ISP_REG_WM(handle->isp_ct_spk_cfg, CT_SPK_REG_CI_ANTI_CT_EN, 0);

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_EN, 0);
    ISP_REG_WM(handle->isp_ct_spk_cfg, CT_SPK_REG_SPIKE_NR_EN, 0);
    ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DEFPIXEL_STILL_EN, 0);

    ISP_REG_WM(handle->isp_ci_cfg, CI_REG_DEMOIRE_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_ISP_CC_CMC_EN, 0);
    ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_HSV_ADJ_EN, 0);
    ISP_REG_WM(handle->isp_pxl1_cfg, PXL1_REG_ISP_GAMMA_12TO10_EN, 0);

    ISP_REG_WM(handle->isp_xnr_cfg, XNR_REG_XNR_EN, 0);
    ISP_REG_WM(handle->isp_shp_cfg, SHP_REG_EE_MERGE_EN, 0);
    ISP_REG_WM(handle->isp_shp_cfg, SHP_REG_SIIR_EN, 0);
    ISP_REG_WM(handle->isp_shp_cfg, SHP_REG_SIIR_BYMOT_EN, 0);
    ISP_REG_WM(handle->isp_bpfc_cfg, BPFC_REG_PFC_EN, 0);

    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_NRSTR0, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_NRSTR1, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_STR_BY_MOT_EN, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_STR_BY_HUE_EN, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_STR_BY_ROI_EN, 0);
    ISP_REG_WM(handle->isp_mlnr0_cfg, MLNR0_REG_MLNR_EDGE_BY_MOT_EN, 0);
    ISP_REG_WM(handle->isp_xnr_cfg, XNR_REG_XNR_UVM_STRENGTH, 0);
    ISP_REG_WM(handle->isp_xnr_cfg, XNR_REG_XNR_SAT_MOT_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_ADJ_UV_BY_Y_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_ADJ_UV_BY_S_OPT, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_YUV8_NR_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_YUV_GAMMA_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_YC10UVM10_EN, 0);
    ISP_REG_WM(handle->isp_yuv_cfg, YUV_REG_MIX_EN, 0);

    ISP_REG_WM(handle->isp_yee0_cfg, YEE0_REG_YEE_MOT_EN, 0);

    return 0;
}

static inline void _ISP_IQ_WB_PrePostGain_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg, u8 nPrePost, u8 nIsHdr)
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
    tIspRegIndexTableWM tISP_IQ_WBG_Cfg_ISP0_RegTable[] =
    {
        ISP_REG_IDX(GAIN0_REG_ISP_PRE_WBG_EN),
        ISP_REG_IDX(GAIN0_REG_ISP_POST_WBG_EN),
    };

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
