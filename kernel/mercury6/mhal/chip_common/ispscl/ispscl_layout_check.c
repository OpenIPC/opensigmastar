#include <linux/stddef.h>
#include "common/drv_ispscl_general.h"
#include "common/ispscl_mem_api.h"
#include "drv/inc/drv_ispscl_private.h"
#include "drv/inc/ispscl_log.h"
#include "drv/pub/drv_ispscl.h"
#include "hal/mercury6/inc/hal_ispscl_private.h"
#include "hal/mercury6/inc/hal_ispscl_reg_rw.h"
#include "hal/mercury6/pub/hal_ispscl.h"
#include "hal/mercury6/pub/hal_ispscl_interrupt.h"
#include "hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_dma0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_dma1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_dma420.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_dma_fbc.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_fbcd.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_mload.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_rot.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_scl.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_yuv2bay.h"
#include "hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(ISPSCL_CROP_WIN_t, 16);
CHECK_OFF(ISPSCL_CROP_WIN_t, x_start, 0);
CHECK_OFF(ISPSCL_CROP_WIN_t, y_start, 4);
CHECK_OFF(ISPSCL_CROP_WIN_t, width, 8);
CHECK_OFF(ISPSCL_CROP_WIN_t, height, 12);
CHECK_SIZE(ISPSCL_CONFIG_t, 40);
CHECK_OFF(ISPSCL_CONFIG_t, nInWidth, 0);
CHECK_OFF(ISPSCL_CONFIG_t, nInHeight, 4);
CHECK_OFF(ISPSCL_CONFIG_t, tInCropWin, 8);
CHECK_OFF(ISPSCL_CONFIG_t, nOutWidth, 24);
CHECK_OFF(ISPSCL_CONFIG_t, nOutHeight, 28);
CHECK_OFF(ISPSCL_CONFIG_t, eBayerId, 32);
CHECK_OFF(ISPSCL_CONFIG_t, bYC_Swap, 36);
CHECK_OFF(ISPSCL_CONFIG_t, bUV_Swap, 37);
CHECK_SIZE(IspScl_Drv_Handle_t, 644);
CHECK_OFF(IspScl_Drv_Handle_t, pHalHnd, 0);
CHECK_OFF(IspScl_Drv_Handle_t, tIspSclDrvCfg, 4);
CHECK_SIZE(IspSclIntStatisCnt_t, 384);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclIntCnt, 0);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclInt2Cnt, 64);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclInt3Cnt, 128);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclInt4Cnt, 192);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclInt5Cnt, 256);
CHECK_OFF(IspSclIntStatisCnt_t, nIspSclInt6Cnt, 320);
CHECK_SIZE(Mercury6_reg_isp_3dnr0, 512);
CHECK_SIZE(Mercury6_reg_isp_3dnr1, 512);
CHECK_SIZE(Mercury6_reg_isp_3dnr2, 512);
CHECK_SIZE(Mercury6_reg_isp_3dnr3, 512);
CHECK_SIZE(Mercury6_reg_isp_3dnr4, 512);
CHECK_SIZE(Mercury6_reg_isp_3dnr5, 512);
CHECK_SIZE(Mercury6_reg_isp_af, 512);
CHECK_SIZE(Mercury6_reg_isp_af1, 512);
CHECK_SIZE(Mercury6_reg_isp_alsc, 512);
CHECK_SIZE(Mercury6_reg_isp_bnr, 512);
CHECK_SIZE(Mercury6_reg_isp_bpfc, 512);
CHECK_SIZE(Mercury6_reg_isp_ci, 512);
CHECK_SIZE(Mercury6_reg_isp_ct_spk, 512);
CHECK_SIZE(Mercury6_reg_isp_decomp, 512);
CHECK_SIZE(Mercury6_reg_isp_dma_fbc, 32);
CHECK_SIZE(Mercury6_reg_isp_dma0, 128);
CHECK_SIZE(Mercury6_reg_isp_dma1, 128);
CHECK_SIZE(Mercury6_reg_isp_dma420, 512);
CHECK_SIZE(Mercury6_reg_isp_dpc, 512);
CHECK_SIZE(Mercury6_reg_isp_fbcd, 512);
CHECK_SIZE(Mercury6_reg_isp_gain0, 512);
CHECK_SIZE(Mercury6_reg_isp_gain1, 512);
CHECK_SIZE(Mercury6_reg_isp_hdr, 512);
CHECK_SIZE(Mercury6_reg_isp_log, 512);
CHECK_SIZE(Mercury6_reg_isp_lsc, 512);
CHECK_SIZE(Mercury6_reg_isp_mlnr0, 512);
CHECK_SIZE(Mercury6_reg_isp_mlnr1, 512);
CHECK_SIZE(Mercury6_reg_isp_mload, 512);
CHECK_SIZE(Mercury6_reg_isp_pxl0, 512);
CHECK_SIZE(Mercury6_reg_isp_pxl1, 512);
CHECK_SIZE(Mercury6_reg_isp_rgbir, 512);
CHECK_SIZE(Mercury6_reg_isp_rot, 512);
CHECK_SIZE(Mercury6_reg_isp_shp, 512);
CHECK_SIZE(Mercury6_reg_isp_sta, 512);
CHECK_SIZE(Mercury6_reg_isp_wdr0, 512);
CHECK_SIZE(Mercury6_reg_isp_wdr1, 512);
CHECK_SIZE(Mercury6_reg_isp_xnr, 512);
CHECK_SIZE(Mercury6_reg_isp_xvr, 512);
CHECK_SIZE(Mercury6_reg_isp_yee0, 512);
CHECK_SIZE(Mercury6_reg_isp_yee1, 512);
CHECK_SIZE(Mercury6_reg_isp_yee2, 512);
CHECK_SIZE(Mercury6_reg_isp_yuv, 512);
CHECK_SIZE(Mercury6_reg_isp0, 512);
CHECK_SIZE(Mercury6_reg_isp1, 512);
CHECK_SIZE(Mercury6_reg_isp_scl, 260);
CHECK_SIZE(Mercury6_reg_isp_yuv2bay, 64);
CHECK_SIZE(IspScl_Hal_Handle_t, 332);
CHECK_OFF(IspScl_Hal_Handle_t, isp0_cfg, 0);
CHECK_OFF(IspScl_Hal_Handle_t, isp1_cfg, 4);
CHECK_OFF(IspScl_Hal_Handle_t, isp_decomp_cfg, 8);
CHECK_OFF(IspScl_Hal_Handle_t, isp_gain0_cfg, 12);
CHECK_OFF(IspScl_Hal_Handle_t, isp_gain1_cfg, 16);
CHECK_OFF(IspScl_Hal_Handle_t, isp_dpc_cfg, 20);
CHECK_OFF(IspScl_Hal_Handle_t, isp_ct_spk_cfg, 24);
CHECK_OFF(IspScl_Hal_Handle_t, isp_rgbir_cfg, 28);
CHECK_OFF(IspScl_Hal_Handle_t, isp_lsc_cfg, 32);
CHECK_OFF(IspScl_Hal_Handle_t, isp_af_cfg, 36);
CHECK_OFF(IspScl_Hal_Handle_t, isp_sta_cfg, 40);
CHECK_OFF(IspScl_Hal_Handle_t, isp_af1_cfg, 44);
CHECK_OFF(IspScl_Hal_Handle_t, isp_alsc_cfg, 48);
CHECK_OFF(IspScl_Hal_Handle_t, isp_hdr_cfg, 52);
CHECK_OFF(IspScl_Hal_Handle_t, isp_log_cfg, 56);
CHECK_OFF(IspScl_Hal_Handle_t, isp_wdr0_cfg, 60);
CHECK_OFF(IspScl_Hal_Handle_t, isp_wdr1_cfg, 64);
CHECK_OFF(IspScl_Hal_Handle_t, isp_ci_cfg, 68);
CHECK_OFF(IspScl_Hal_Handle_t, isp_bnr_cfg, 72);
CHECK_OFF(IspScl_Hal_Handle_t, isp_bpfc_cfg, 76);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr0_cfg, 80);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr1_cfg, 84);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr2_cfg, 88);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr3_cfg, 92);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr4_cfg, 96);
CHECK_OFF(IspScl_Hal_Handle_t, isp_3dnr5_cfg, 100);
CHECK_OFF(IspScl_Hal_Handle_t, isp_mlnr0_cfg, 104);
CHECK_OFF(IspScl_Hal_Handle_t, isp_mlnr1_cfg, 108);
CHECK_OFF(IspScl_Hal_Handle_t, isp_xnr_cfg, 112);
CHECK_OFF(IspScl_Hal_Handle_t, isp_xvr_cfg, 116);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yee0_cfg, 120);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yee1_cfg, 124);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yee2_cfg, 128);
CHECK_OFF(IspScl_Hal_Handle_t, isp_pxl0_cfg, 132);
CHECK_OFF(IspScl_Hal_Handle_t, isp_pxl1_cfg, 136);
CHECK_OFF(IspScl_Hal_Handle_t, isp_shp_cfg, 140);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv_cfg, 144);
CHECK_OFF(IspScl_Hal_Handle_t, wdma0_cfg, 148);
CHECK_OFF(IspScl_Hal_Handle_t, wdma1_cfg, 152);
CHECK_OFF(IspScl_Hal_Handle_t, wdma2_cfg, 156);
CHECK_OFF(IspScl_Hal_Handle_t, wdma3_cfg, 160);
CHECK_OFF(IspScl_Hal_Handle_t, dma_fbc0_cfg, 164);
CHECK_OFF(IspScl_Hal_Handle_t, rdma0_cfg, 168);
CHECK_OFF(IspScl_Hal_Handle_t, rdma1_cfg, 172);
CHECK_OFF(IspScl_Hal_Handle_t, wdma4_cfg, 176);
CHECK_OFF(IspScl_Hal_Handle_t, wdma5_cfg, 180);
CHECK_OFF(IspScl_Hal_Handle_t, wdma6_cfg, 184);
CHECK_OFF(IspScl_Hal_Handle_t, wdma7_cfg, 188);
CHECK_OFF(IspScl_Hal_Handle_t, dma_fbc1_cfg, 192);
CHECK_OFF(IspScl_Hal_Handle_t, wdma8_cfg, 196);
CHECK_OFF(IspScl_Hal_Handle_t, wdma9_cfg, 200);
CHECK_OFF(IspScl_Hal_Handle_t, wdma10_cfg, 204);
CHECK_OFF(IspScl_Hal_Handle_t, wdma11_cfg, 208);
CHECK_OFF(IspScl_Hal_Handle_t, dma_fbc2_cfg, 212);
CHECK_OFF(IspScl_Hal_Handle_t, wdma12_cfg, 216);
CHECK_OFF(IspScl_Hal_Handle_t, wdma13_cfg, 220);
CHECK_OFF(IspScl_Hal_Handle_t, wdma14_cfg, 224);
CHECK_OFF(IspScl_Hal_Handle_t, wdma15_cfg, 228);
CHECK_OFF(IspScl_Hal_Handle_t, dma_fbc3_cfg, 232);
CHECK_OFF(IspScl_Hal_Handle_t, dma420_cfg, 236);
CHECK_OFF(IspScl_Hal_Handle_t, fbcd0_cfg, 240);
CHECK_OFF(IspScl_Hal_Handle_t, fbcd1_cfg, 244);
CHECK_OFF(IspScl_Hal_Handle_t, fbcd2_cfg, 248);
CHECK_OFF(IspScl_Hal_Handle_t, fbcd3_cfg, 252);
CHECK_OFF(IspScl_Hal_Handle_t, mload_cfg, 256);
CHECK_OFF(IspScl_Hal_Handle_t, rot_cfg, 260);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl0_cfg, 264);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl1_cfg, 268);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl2_cfg, 272);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl3_cfg, 276);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl4_cfg, 280);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl5_cfg, 284);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl6_cfg, 288);
CHECK_OFF(IspScl_Hal_Handle_t, isp_scl7_cfg, 292);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer0_cfg, 296);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer1_cfg, 300);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer2_cfg, 304);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer3_cfg, 308);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer4_cfg, 312);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer5_cfg, 316);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer6_cfg, 320);
CHECK_OFF(IspScl_Hal_Handle_t, isp_yuv2bayer7_cfg, 324);
CHECK_OFF(IspScl_Hal_Handle_t, pIspSclHalRegCmdQ, 328);
}
