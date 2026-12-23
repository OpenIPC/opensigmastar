#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_SHADOW_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_SHADOW_H_

#include "Infinity6c_reg_isp0.h"
#include "Infinity6c_reg_isp1.h"
#include "Infinity6c_reg_isp2.h"
#include "Infinity6c_reg_isp_3dnr00.h"
#include "Infinity6c_reg_isp_3dnr01.h"
#include "Infinity6c_reg_isp_3dnr02.h"
#include "Infinity6c_reg_isp_3dnr03.h"
#include "Infinity6c_reg_isp_af.h"
#include "Infinity6c_reg_isp_af1.h"
#include "Infinity6c_reg_isp_alsc.h"
#include "Infinity6c_reg_isp_ci.h"
#include "Infinity6c_reg_isp_ct_spk.h"
#include "Infinity6c_reg_isp_decomp.h"
#include "Infinity6c_reg_isp_dpc.h"
#include "Infinity6c_reg_isp_ee.h"
#include "Infinity6c_reg_isp_fbcd.h"
#include "Infinity6c_reg_isp_fpn.h"
#include "Infinity6c_reg_isp_gain0.h"
#include "Infinity6c_reg_isp_gain1.h"
#include "Infinity6c_reg_isp_hdr.h"
#include "Infinity6c_reg_isp_hdr1.h"
#include "Infinity6c_reg_isp_ldc.h"
#include "Infinity6c_reg_isp_log.h"
#include "Infinity6c_reg_isp_lsc.h"
#include "Infinity6c_reg_isp_mlnr0.h"
#include "Infinity6c_reg_isp_mlnr1.h"
#include "Infinity6c_reg_isp_mload.h"
#include "Infinity6c_reg_isp_patgen.h"
#include "Infinity6c_reg_isp_pxl0.h"
#include "Infinity6c_reg_isp_pxl1.h"
#include "Infinity6c_reg_isp_rgbir.h"
#include "Infinity6c_reg_isp_rot.h"
#include "Infinity6c_reg_isp_shp.h"
#include "Infinity6c_reg_isp_sta.h"
#include "Infinity6c_reg_isp_tnr.h"
#include "Infinity6c_reg_isp_vif.h"
#include "Infinity6c_reg_isp_wdr0.h"
#include "Infinity6c_reg_isp_wdr1.h"
#include "Infinity6c_reg_isp_wdr2.h"
#include "Infinity6c_reg_isp_xnr_pfc.h"
#include "Infinity6c_reg_isp_xvr.h"
#include "Infinity6c_reg_isp_yee00.h"
#include "Infinity6c_reg_isp_yee01.h"
#include "Infinity6c_reg_isp_yee02.h"
#include "Infinity6c_reg_isp_yee10.h"
#include "Infinity6c_reg_isp_yee11.h"
#include "Infinity6c_reg_isp_yee12.h"
#include "Infinity6c_reg_isp_yuv.h"
#include "cam_os_wrapper.h"
#include "hal_isp.h"

typedef enum
{
    E_ISP_WDR_TBL_NL = 0,
    E_ISP_WDR_TBL_L = 1,
    E_ISP_WDR_TBL_FMAP = 2,
    E_ISP_WDR_TBL_FMAP_FORE = 3,
    E_ISP_WDR_TBL_ALPHA = 4,
    E_ISP_WDR_TBL_SAT = 5,
    E_ISP_WDR_TBL_NUM = 6,
} ISP_WDR_TBL_TYPE_e;

typedef struct
{
    Infinity6c_reg_isp0 isp0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp1 isp1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp2 isp2_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_af isp_af_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_af1 isp_af1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_alsc isp_alsc_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_ci isp_ci_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_ct_spk isp_ct_spk_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_mlnr1 isp_mlnr1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_3dnr01 isp_3dnr1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_3dnr02 isp_3dnr2_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_3dnr03 isp_3dnr3_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_decomp isp_decomp_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_dpc isp_dpc_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_ee isp_ee_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_fbcd isp_fbcd_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_fpn isp_fpn_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_hdr isp_hdr_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_hdr1 isp_hdr1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_ldc isp_ldc_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_lsc isp_lsc_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_mload isp_mload_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_patgen isp_patgen_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_pxl0 isp_pxl0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_pxl1 isp_pxl1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_rgbir isp_rgbir_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_rot isp_rot_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_shp isp_shp_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_sta isp_sta_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_tnr isp_tnr_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_vif isp_vif_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_xnr_pfc isp_xnr_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_xvr isp_xvr_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee00 isp_yee00_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee01 isp_yee01_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee10 isp_yee10_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee11 isp_yee11_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yuv isp_yuv_cfg __attribute__((aligned(1)));
    IqWbgCfg_t wbg;
    u8 tbl_wdr[743];
    u32 isp_gain_p0;
    u32 isp_gain_p1;
    u32 isp_gain_post;
} __attribute__((aligned(4))) HalIspRegShadow_t;

typedef struct
{
    Infinity6c_reg_isp_gain0 isp_gain0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_gain1 isp_gain1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_log isp_log_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_wdr0 isp_wdr0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_wdr1 isp_wdr1_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_wdr2 isp_wdr2_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_3dnr00 isp_3dnr0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_mlnr0 isp_mlnr0_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee02 isp_yee02_cfg __attribute__((aligned(1)));
    Infinity6c_reg_isp_yee12 isp_yee12_cfg __attribute__((aligned(1)));
} __attribute__((aligned(1))) HalIspRegShadowPerFrame_t;

typedef enum
{
    E_ISP_SHAD_INIT = 0,
    E_ISP_SHAD_RUNTIME = 1,
    E_ISP_SHAD_VSYNC_END = 2,
} IspShdStage_e;

int HalIspApplyOBCb(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyOBC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDPC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplySpikeNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyDM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGammaC2A(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyGE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyANTICT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyRgbir(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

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

int HalIspApplySDC(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyWdrLoc(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspReadWdrTbl(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, IspShdStage_e eStage);

int HalIspApply3DNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);

int HalIspApply3dnrNe(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage, u32 dnr_engine);

int HalIspApplyCCM(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyHSV(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyR2Y(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyXNR(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyROI(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyYEE(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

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

int HalIspApplyYEE1(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyYCCT(ISP_HAL_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, IspShdStage_e eStage);

int HalIspApplyIspBypassMode(ISP_HAL_HANDLE hnd);

int HalIspDisableIqMotionMode(ISP_HAL_HANDLE hnd);

int HalIspIqInitCfg(ISP_HAL_HANDLE hnd);

int HalIspIqWbgCfg(ISP_HAL_HANDLE hnd, IqWbgCfg_t *wbg);

int HalIspIqWbgLscAlscSrcSel(ISP_HAL_HANDLE hnd, u8 wbg_cource);

int HalIspIqInitCfgCameraOpen(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

#endif
