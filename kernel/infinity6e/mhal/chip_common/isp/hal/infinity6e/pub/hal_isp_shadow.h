#ifndef _CHIP_COMMON_ISP_HAL_INFINITY6E_PUB_HAL_ISP_SHADOW_H_
#define _CHIP_COMMON_ISP_HAL_INFINITY6E_PUB_HAL_ISP_SHADOW_H_

#include "cam_os_wrapper.h"
#include "hal_isp.h"
#include "infinity6e_reg_isp0.h"
#include "infinity6e_reg_isp_3dnr0.h"
#include "infinity6e_reg_isp_3dnr2.h"
#include "infinity6e_reg_isp_3dnr3.h"
#include "infinity6e_reg_isp_3dnr4.h"
#include "infinity6e_reg_isp_3dnr5.h"
#include "infinity6e_reg_isp_af.h"
#include "infinity6e_reg_isp_af1.h"
#include "infinity6e_reg_isp_alsc.h"
#include "infinity6e_reg_isp_bnr.h"
#include "infinity6e_reg_isp_bpfc.h"
#include "infinity6e_reg_isp_ci.h"
#include "infinity6e_reg_isp_ct_spk.h"
#include "infinity6e_reg_isp_decomp.h"
#include "infinity6e_reg_isp_dpc.h"
#include "infinity6e_reg_isp_gain0.h"
#include "infinity6e_reg_isp_gain1.h"
#include "infinity6e_reg_isp_gnr0.h"
#include "infinity6e_reg_isp_gnr1.h"
#include "infinity6e_reg_isp_hdr.h"
#include "infinity6e_reg_isp_log.h"
#include "infinity6e_reg_isp_lsc.h"
#include "infinity6e_reg_isp_pxl0.h"
#include "infinity6e_reg_isp_pxl1.h"
#include "infinity6e_reg_isp_rgbir.h"
#include "infinity6e_reg_isp_shp.h"
#include "infinity6e_reg_isp_sta.h"
#include "infinity6e_reg_isp_wdr0.h"
#include "infinity6e_reg_isp_wdr1.h"
#include "infinity6e_reg_isp_yee0.h"
#include "infinity6e_reg_isp_yee1.h"
#include "infinity6e_reg_isp_yee2.h"
#include "infinity6e_reg_isp_yuv.h"

typedef enum
{
    ISP_WDR_TBL_NL = 0,
    ISP_WDR_TBL_SAT = 1,
    ISP_WDR_TBL_FMAP = 2,
    ISP_WDR_TBL_ALPHA = 3,
    ISP_WDR_TBL_L = 4,
    ISP_WDR_TBL_NUM = 5,
} ISP_WDR_TBL_TYPE_e;

typedef struct
{
    infinity6e_reg_isp0 isp0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_decomp isp_decomp_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_dpc isp_dpc_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_ct_spk isp_ct_spk_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_rgbir isp_rgbir_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_lsc isp_lsc_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_af isp_af_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_sta isp_sta_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_af1 isp_af1_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_alsc isp_alsc_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_hdr isp_hdr_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_log isp_log_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_wdr0 isp_wdr0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_wdr1 isp_wdr1_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_ci isp_ci_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_bnr isp_bnr_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_bpfc isp_bpfc_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_3dnr0 isp_3dnr0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_3dnr2 isp_3dnr2_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_3dnr3 isp_3dnr3_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_3dnr4 isp_3dnr4_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_3dnr5 isp_3dnr5_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_gnr0 isp_gnr0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_gnr1 isp_gnr1_cfg;
    infinity6e_reg_isp_yee0 isp_yee0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_yee1 isp_yee1_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_yee2 isp_yee2_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_pxl0 isp_pxl0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_pxl1 isp_pxl1_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_shp isp_shp_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_yuv isp_yuv_cfg __attribute__((aligned(1)));
    IQ_WBG_CFG wbg;
    u8 tbl_wdr[743];
    u32 isp_gain_p0;
    u32 isp_gain_p1;
    u32 isp_gain_post;
} __attribute__((aligned(4))) HalIspRegShadow_t;

typedef struct
{
    infinity6e_reg_isp_gain0 isp_gain0_cfg __attribute__((aligned(1)));
    infinity6e_reg_isp_gain1 isp_gain1_cfg __attribute__((aligned(1)));
} __attribute__((aligned(1))) HalIspRegShadowPerFrame_t;

typedef enum
{
    eIspShdInit = 0,
    eIspShdRuntime = 1,
    eIspShdVsyncEnd = 2,
} IspShdStage_e;

int HalIsp_ApplyOBC_b(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyRGBIR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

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

int HalIsp_ApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIsp_ApplyWDR_LOC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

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

int HalIsp_ApplyIspBypassMode(ISP_HAL_HANDLE hnd);

int ISP_IQ_Init_Cfg(ISP_HAL_HANDLE hnd);

int ISP_IQ_WBG_Cfg(ISP_HAL_HANDLE hnd, IQ_WBG_CFG *wbg);

int ISP_IQ_WBG_LSC_ALSC_SrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource);

int ISP_IQ_Init_Cfg_CameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

#endif
