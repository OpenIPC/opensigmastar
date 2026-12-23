#ifndef _CHIP_COMMON_ISP_HAL_MERCURY6_INC_HAL_ISP_PRIVATE_H_
#define _CHIP_COMMON_ISP_HAL_MERCURY6_INC_HAL_ISP_PRIVATE_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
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
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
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
#include "../pub/Mercury6_reg_isp_scl.h"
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
#include "../pub/Mercury6_reg_isp_yuv2bay.h"

typedef struct
{
    char ae0[4096];
    char awb[34560];
    char histo0[512];
    char histo1[512];
    char af[7168];
    char awb_short_frame[34560];
    char histo0_short_frame[512];
    char rgbir[512];
    char ne[576];
} HalIspStaticMem_t;

typedef struct
{
    volatile Mercury6_reg_isp0 *isp0_cfg;
    volatile Mercury6_reg_isp1 *isp1_cfg;
    volatile Mercury6_reg_isp_decomp *isp_decomp_cfg;
    volatile Mercury6_reg_isp_gain0 *isp_gain0_cfg;
    volatile Mercury6_reg_isp_gain1 *isp_gain1_cfg;
    volatile Mercury6_reg_isp_dpc *isp_dpc_cfg;
    volatile Mercury6_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile Mercury6_reg_isp_rgbir *isp_rgbir_cfg;
    volatile Mercury6_reg_isp_lsc *isp_lsc_cfg;
    volatile Mercury6_reg_isp_af *isp_af_cfg;
    volatile Mercury6_reg_isp_sta *isp_sta_cfg;
    volatile Mercury6_reg_isp_af1 *isp_af1_cfg;
    volatile Mercury6_reg_isp_alsc *isp_alsc_cfg;
    volatile Mercury6_reg_isp_hdr *isp_hdr_cfg;
    volatile Mercury6_reg_isp_log *isp_log_cfg;
    volatile Mercury6_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile Mercury6_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile Mercury6_reg_isp_ci *isp_ci_cfg;
    volatile Mercury6_reg_isp_bnr *isp_bnr_cfg;
    volatile Mercury6_reg_isp_bpfc *isp_bpfc_cfg;
    volatile Mercury6_reg_isp_3dnr0 *isp_3dnr0_cfg;
    volatile Mercury6_reg_isp_3dnr1 *isp_3dnr1_cfg;
    volatile Mercury6_reg_isp_3dnr2 *isp_3dnr2_cfg;
    volatile Mercury6_reg_isp_3dnr3 *isp_3dnr3_cfg;
    volatile Mercury6_reg_isp_3dnr4 *isp_3dnr4_cfg;
    volatile Mercury6_reg_isp_3dnr5 *isp_3dnr5_cfg;
    volatile Mercury6_reg_isp_mlnr0 *isp_mlnr0_cfg;
    volatile Mercury6_reg_isp_mlnr1 *isp_mlnr1_cfg;
    volatile Mercury6_reg_isp_xnr *isp_xnr_cfg;
    volatile Mercury6_reg_isp_xvr *isp_xvr_cfg;
    volatile Mercury6_reg_isp_yee0 *isp_yee0_cfg;
    volatile Mercury6_reg_isp_yee1 *isp_yee1_cfg;
    volatile Mercury6_reg_isp_yee2 *isp_yee2_cfg;
    volatile Mercury6_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile Mercury6_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile Mercury6_reg_isp_shp *isp_shp_cfg;
    volatile Mercury6_reg_isp_yuv *isp_yuv_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma0_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma2_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma3_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc0_cfg;
    volatile Mercury6_reg_isp_dma1 *rdma0_cfg;
    volatile Mercury6_reg_isp_dma1 *rdma1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma4_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma5_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma6_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma7_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma8_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma9_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma10_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma11_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc2_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma12_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma13_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma14_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma15_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc3_cfg;
    volatile Mercury6_reg_isp_dma420 *dma420_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd0_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd1_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd2_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd3_cfg;
    volatile Mercury6_reg_isp_mload *mload_cfg;
    volatile Mercury6_reg_isp_rot *rot_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl0_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl1_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl2_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl3_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl4_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl5_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl6_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl7_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer0_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer1_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer2_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer3_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer4_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer5_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer6_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer7_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} isp_handle_t;

typedef struct
{
    volatile Mercury6_reg_isp0 *isp0_cfg;
    volatile Mercury6_reg_isp1 *isp1_cfg;
    volatile Mercury6_reg_isp_decomp *isp_decomp_cfg;
    volatile Mercury6_reg_isp_gain0 *isp_gain0_cfg;
    volatile Mercury6_reg_isp_gain1 *isp_gain1_cfg;
    volatile Mercury6_reg_isp_dpc *isp_dpc_cfg;
    volatile Mercury6_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile Mercury6_reg_isp_rgbir *isp_rgbir_cfg;
    volatile Mercury6_reg_isp_lsc *isp_lsc_cfg;
    volatile Mercury6_reg_isp_af *isp_af_cfg;
    volatile Mercury6_reg_isp_sta *isp_sta_cfg;
    volatile Mercury6_reg_isp_af1 *isp_af1_cfg;
    volatile Mercury6_reg_isp_alsc *isp_alsc_cfg;
    volatile Mercury6_reg_isp_hdr *isp_hdr_cfg;
    volatile Mercury6_reg_isp_log *isp_log_cfg;
    volatile Mercury6_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile Mercury6_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile Mercury6_reg_isp_ci *isp_ci_cfg;
    volatile Mercury6_reg_isp_bnr *isp_bnr_cfg;
    volatile Mercury6_reg_isp_bpfc *isp_bpfc_cfg;
    volatile Mercury6_reg_isp_3dnr0 *isp_3dnr0_cfg;
    volatile Mercury6_reg_isp_3dnr1 *isp_3dnr1_cfg;
    volatile Mercury6_reg_isp_3dnr2 *isp_3dnr2_cfg;
    volatile Mercury6_reg_isp_3dnr3 *isp_3dnr3_cfg;
    volatile Mercury6_reg_isp_3dnr4 *isp_3dnr4_cfg;
    volatile Mercury6_reg_isp_3dnr5 *isp_3dnr5_cfg;
    volatile Mercury6_reg_isp_mlnr0 *isp_mlnr0_cfg;
    volatile Mercury6_reg_isp_mlnr1 *isp_mlnr1_cfg;
    volatile Mercury6_reg_isp_xnr *isp_xnr_cfg;
    volatile Mercury6_reg_isp_xvr *isp_xvr_cfg;
    volatile Mercury6_reg_isp_yee0 *isp_yee0_cfg;
    volatile Mercury6_reg_isp_yee1 *isp_yee1_cfg;
    volatile Mercury6_reg_isp_yee2 *isp_yee2_cfg;
    volatile Mercury6_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile Mercury6_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile Mercury6_reg_isp_shp *isp_shp_cfg;
    volatile Mercury6_reg_isp_yuv *isp_yuv_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma0_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma2_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma3_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc0_cfg;
    volatile Mercury6_reg_isp_dma1 *rdma0_cfg;
    volatile Mercury6_reg_isp_dma1 *rdma1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma4_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma5_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma6_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma7_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc1_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma8_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma9_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma10_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma11_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc2_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma12_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma13_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma14_cfg;
    volatile Mercury6_reg_isp_dma0 *wdma15_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc3_cfg;
    volatile Mercury6_reg_isp_dma420 *dma420_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd0_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd1_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd2_cfg;
    volatile Mercury6_reg_isp_fbcd *fbcd3_cfg;
    volatile Mercury6_reg_isp_mload *mload_cfg;
    volatile Mercury6_reg_isp_rot *rot_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl0_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl1_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl2_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl3_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl4_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl5_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl6_cfg;
    volatile Mercury6_reg_isp_scl *isp_scl7_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer0_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer1_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer2_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer3_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer4_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer5_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer6_cfg;
    volatile Mercury6_reg_isp_yuv2bay *isp_yuv2bayer7_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} isp_hal_handle;

#endif
