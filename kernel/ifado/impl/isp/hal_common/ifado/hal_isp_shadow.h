#ifndef _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_SHADOW_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_SHADOW_H_

#include "cam_os_wrapper.h"
#include "hal_isp.h"
#include "infinity6d_reg_isp0.h"
#include "infinity6d_reg_isp1.h"
#include "infinity6d_reg_isp2.h"
#include "infinity6d_reg_isp_af.h"
#include "infinity6d_reg_isp_af1.h"
#include "infinity6d_reg_isp_alsc.h"
#include "infinity6d_reg_isp_ci.h"
#include "infinity6d_reg_isp_ct_spk.h"
#include "infinity6d_reg_isp_decomp.h"
#include "infinity6d_reg_isp_dnr00.h"
#include "infinity6d_reg_isp_dnr01.h"
#include "infinity6d_reg_isp_dnr02.h"
#include "infinity6d_reg_isp_dnr03.h"
#include "infinity6d_reg_isp_dnr04.h"
#include "infinity6d_reg_isp_dnr05.h"
#include "infinity6d_reg_isp_dnr06.h"
#include "infinity6d_reg_isp_dnr07.h"
#include "infinity6d_reg_isp_dobc.h"
#include "infinity6d_reg_isp_dpc.h"
#include "infinity6d_reg_isp_ee.h"
#include "infinity6d_reg_isp_fbcd.h"
#include "infinity6d_reg_isp_gain1.h"
#include "infinity6d_reg_isp_hdr.h"
#include "infinity6d_reg_isp_hdr1.h"
#include "infinity6d_reg_isp_log.h"
#include "infinity6d_reg_isp_lsc.h"
#include "infinity6d_reg_isp_mlnr0.h"
#include "infinity6d_reg_isp_mlnr1.h"
#include "infinity6d_reg_isp_mload.h"
#include "infinity6d_reg_isp_patgen.h"
#include "infinity6d_reg_isp_pxl0.h"
#include "infinity6d_reg_isp_pxl1.h"
#include "infinity6d_reg_isp_rgbir.h"
#include "infinity6d_reg_isp_rot.h"
#include "infinity6d_reg_isp_shp0.h"
#include "infinity6d_reg_isp_sta.h"
#include "infinity6d_reg_isp_tnr.h"
#include "infinity6d_reg_isp_tnr_log.h"
#include "infinity6d_reg_isp_wdr0.h"
#include "infinity6d_reg_isp_wdr1.h"
#include "infinity6d_reg_isp_wdr2.h"
#include "infinity6d_reg_isp_wdr3.h"
#include "infinity6d_reg_isp_wdr4.h"
#include "infinity6d_reg_isp_wdr5.h"
#include "infinity6d_reg_isp_wdr6.h"
#include "infinity6d_reg_isp_xnr.h"
#include "infinity6d_reg_isp_xvr.h"
#include "infinity6d_reg_isp_xvr2.h"
#include "infinity6d_reg_isp_yee0.h"
#include "infinity6d_reg_isp_yee1.h"
#include "infinity6d_reg_isp_yee10.h"
#include "infinity6d_reg_isp_yee11.h"
#include "infinity6d_reg_isp_yee12.h"
#include "infinity6d_reg_isp_yee2.h"
#include "infinity6d_reg_isp_yuv0.h"
#include "ms_platform.h"

typedef enum
{
    E_ISP_WDR_TBL_NL = 0,
    E_ISP_WDR_TBL_SAT = 1,
    E_ISP_WDR_TBL_FMAP = 2,
    E_ISP_WDR_TBL_ALPHA = 3,
    E_ISP_WDR_TBL_L = 4,
    E_ISP_WDR_TBL_NUM = 5,
} ISP_WDR_TBL_TYPE_e;

typedef struct
{
    infinity6d_reg_isp0 isp0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp1 isp1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp2 isp2_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_af isp_af_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_af1 isp_af1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_alsc isp_alsc_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_ci isp_ci_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_ct_spk isp_ct_spk_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_mlnr1 isp_mlnr1_cfg __attribute__((aligned(2)));
    infinity6d_reg_isp_dnr03 isp_3dnr3_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr04 isp_3dnr4_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr05 isp_3dnr5_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr06 isp_3dnr6_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr07 isp_3dnr7_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_decomp isp_decomp_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dpc isp_dpc_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_ee isp_ee_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_fbcd isp_fbcd0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_fbcd isp_fbcd1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_fbcd isp_fbcd2_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_fbcd isp_fbcd3_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_hdr isp_hdr_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_hdr1 isp_hdr1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_lsc isp_lsc_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_mload isp_mload_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_patgen isp_patgen_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_pxl0 isp_pxl0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_pxl1 isp_pxl1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_rgbir isp_rgbir_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_rot isp_rot_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_shp0 isp_shp_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_sta isp_sta_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_tnr_log isp_tnr_log_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_tnr isp_tnr_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr3 isp_wdr3_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr4 isp_wdr4_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr5 isp_wdr5_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr6 isp_wdr6_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_xnr isp_xnr_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_xvr isp_xvr_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_xvr2 isp_xvr2_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yee0 isp_yee00_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yee1 isp_yee01_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yee10 isp_yee10_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yee11 isp_yee11_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yuv0 isp_yuv_cfg __attribute__((aligned(1)));
    IqWbgCfg_t wbg;
    u8 tbl_wdr[743];
    u32 isp_gain_p0;
    u32 isp_gain_p1;
    u32 isp_gain_post;
} __attribute__((aligned(4))) HalIspRegShadow_t;

typedef struct
{
    infinity6d_reg_isp_gain1 isp_gain1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dobc isp_dobc0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dobc isp_dobc1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_log isp_log_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr0 isp_wdr0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr1 isp_wdr1_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_wdr2 isp_wdr2_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr00 isp_3dnr0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_dnr01 isp_3dnr1_cfg __attribute__((aligned(2)));
    infinity6d_reg_isp_dnr02 isp_3dnr2_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_mlnr0 isp_mlnr0_cfg __attribute__((aligned(1)));
    infinity6d_reg_isp_yee2 isp_yee02_cfg __attribute__((aligned(2)));
    infinity6d_reg_isp_yee12 isp_yee12_cfg __attribute__((aligned(2)));
} __attribute__((aligned(2))) HalIspRegShadowPerFrame_t;

typedef enum
{
    E_ISP_SHAD_INIT = 0,
    E_ISP_SHAD_RUNTIME = 1,
    E_ISP_SHAD_VSYNC_END = 2,
} IspShdStage_e;

int HalIspApplyOBCb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyOBC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDPC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplySpikeNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyANTICT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDECOMP(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyFPN(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyFPNP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyOBCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGama16to16Isp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGamaC2CP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyLSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyLSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyALSC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyALSCP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyHDR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplySDC(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyWdrLoc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApply3DNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);

int HalIspApply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);

int HalIspApplyCCM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyHSV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyXNR(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyYEE(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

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

int HalIspApplyGama16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGama12to16(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyUVM(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDS(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDEFOG(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyYEE1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyYCCT(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyIspBypassMode(HAL_ISP_HANDLE hnd);

int HalIspIqInitCfg(HAL_ISP_HANDLE hnd);

int HalIspIqWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg);

int HalIspIqWbgLscAlscSrcSel(HAL_ISP_HANDLE hnd, u8 wbg_cource);

int HalIspIqInitCfgCameraOpen(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

#endif
