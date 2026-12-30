#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_ISP_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_ISP_PRIVATE_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/iNfinity6b0_reg_isp0.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../pub/iNfinity6b0_reg_isp_af.h"
#include "../pub/iNfinity6b0_reg_isp_af1.h"
#include "../pub/iNfinity6b0_reg_isp_alsc.h"
#include "../pub/iNfinity6b0_reg_isp_bnr.h"
#include "../pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../pub/iNfinity6b0_reg_isp_ci.h"
#include "../pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../pub/iNfinity6b0_reg_isp_decomp.h"
#include "../pub/iNfinity6b0_reg_isp_dma0.h"
#include "../pub/iNfinity6b0_reg_isp_dma1.h"
#include "../pub/iNfinity6b0_reg_isp_dma_fbc.h"
#include "../pub/iNfinity6b0_reg_isp_dpc.h"
#include "../pub/iNfinity6b0_reg_isp_gain0.h"
#include "../pub/iNfinity6b0_reg_isp_gain1.h"
#include "../pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../pub/iNfinity6b0_reg_isp_hdr.h"
#include "../pub/iNfinity6b0_reg_isp_log.h"
#include "../pub/iNfinity6b0_reg_isp_lsc.h"
#include "../pub/iNfinity6b0_reg_isp_mload.h"
#include "../pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../pub/iNfinity6b0_reg_isp_rot.h"
#include "../pub/iNfinity6b0_reg_isp_shp.h"
#include "../pub/iNfinity6b0_reg_isp_sta.h"
#include "../pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../pub/iNfinity6b0_reg_isp_yee0.h"
#include "../pub/iNfinity6b0_reg_isp_yee1.h"
#include "../pub/iNfinity6b0_reg_isp_yee2.h"
#include "../pub/iNfinity6b0_reg_isp_yuv.h"

typedef struct
{
    char ae0[4096];
    char awb[34560];
    char histo0[512];
    char af[6912];
    char awb_short_frame[34560];
    char rgbir[512];
} HalIspStaticMem_t;

typedef struct
{
    volatile iNfinity6b0_reg_isp0 *isp0_cfg;
    volatile iNfinity6b0_reg_isp_decomp *isp_decomp_cfg;
    volatile iNfinity6b0_reg_isp_gain0 *isp_gain0_cfg;
    volatile iNfinity6b0_reg_isp_gain1 *isp_gain1_cfg;
    volatile iNfinity6b0_reg_isp_dpc *isp_dpc_cfg;
    volatile iNfinity6b0_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile iNfinity6b0_reg_isp_rgbir *isp_rgbir_cfg;
    volatile iNfinity6b0_reg_isp_lsc *isp_lsc_cfg;
    volatile iNfinity6b0_reg_isp_af *isp_af_cfg;
    volatile iNfinity6b0_reg_isp_sta *isp_sta_cfg;
    volatile iNfinity6b0_reg_isp_af1 *isp_af1_cfg;
    volatile iNfinity6b0_reg_isp_alsc *isp_alsc_cfg;
    volatile iNfinity6b0_reg_isp_hdr *isp_hdr_cfg;
    volatile iNfinity6b0_reg_isp_log *isp_log_cfg;
    volatile iNfinity6b0_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile iNfinity6b0_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile iNfinity6b0_reg_isp_ci *isp_ci_cfg;
    volatile iNfinity6b0_reg_isp_bnr *isp_bnr_cfg;
    volatile iNfinity6b0_reg_isp_bpfc *isp_bpfc_cfg;
    volatile iNfinity6b0_reg_isp_3dnr0 *isp_3dnr0_cfg;
    volatile iNfinity6b0_reg_isp_3dnr2 *isp_3dnr2_cfg;
    volatile iNfinity6b0_reg_isp_3dnr3 *isp_3dnr3_cfg;
    volatile iNfinity6b0_reg_isp_3dnr4 *isp_3dnr4_cfg;
    volatile iNfinity6b0_reg_isp_3dnr5 *isp_3dnr5_cfg;
    volatile iNfinity6b0_reg_isp_gnr0 *isp_gnr0_cfg;
    volatile iNfinity6b0_reg_isp_gnr1 *isp_gnr1_cfg;
    volatile iNfinity6b0_reg_isp_yee0 *isp_yee0_cfg;
    volatile iNfinity6b0_reg_isp_yee1 *isp_yee1_cfg;
    volatile iNfinity6b0_reg_isp_yee2 *isp_yee2_cfg;
    volatile iNfinity6b0_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile iNfinity6b0_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile iNfinity6b0_reg_isp_shp *isp_shp_cfg;
    volatile iNfinity6b0_reg_isp_yuv *isp_yuv_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma0_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma1_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma2_cfg;
    volatile iNfinity6b0_reg_isp_dma_fbc *dma_fbc_cfg;
    volatile iNfinity6b0_reg_isp_dma1 *rdma0_cfg;
    volatile iNfinity6b0_reg_isp_dma1 *rdma1_cfg;
    volatile iNfinity6b0_reg_isp_mload *mload_cfg;
    volatile iNfinity6b0_reg_isp_rot *rot_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} isp_handle_t;

typedef struct
{
    volatile iNfinity6b0_reg_isp0 *isp0_cfg;
    volatile iNfinity6b0_reg_isp_decomp *isp_decomp_cfg;
    volatile iNfinity6b0_reg_isp_gain0 *isp_gain0_cfg;
    volatile iNfinity6b0_reg_isp_gain1 *isp_gain1_cfg;
    volatile iNfinity6b0_reg_isp_dpc *isp_dpc_cfg;
    volatile iNfinity6b0_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile iNfinity6b0_reg_isp_rgbir *isp_rgbir_cfg;
    volatile iNfinity6b0_reg_isp_lsc *isp_lsc_cfg;
    volatile iNfinity6b0_reg_isp_af *isp_af_cfg;
    volatile iNfinity6b0_reg_isp_sta *isp_sta_cfg;
    volatile iNfinity6b0_reg_isp_af1 *isp_af1_cfg;
    volatile iNfinity6b0_reg_isp_alsc *isp_alsc_cfg;
    volatile iNfinity6b0_reg_isp_hdr *isp_hdr_cfg;
    volatile iNfinity6b0_reg_isp_log *isp_log_cfg;
    volatile iNfinity6b0_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile iNfinity6b0_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile iNfinity6b0_reg_isp_ci *isp_ci_cfg;
    volatile iNfinity6b0_reg_isp_bnr *isp_bnr_cfg;
    volatile iNfinity6b0_reg_isp_bpfc *isp_bpfc_cfg;
    volatile iNfinity6b0_reg_isp_3dnr0 *isp_3dnr0_cfg;
    volatile iNfinity6b0_reg_isp_3dnr2 *isp_3dnr2_cfg;
    volatile iNfinity6b0_reg_isp_3dnr3 *isp_3dnr3_cfg;
    volatile iNfinity6b0_reg_isp_3dnr4 *isp_3dnr4_cfg;
    volatile iNfinity6b0_reg_isp_3dnr5 *isp_3dnr5_cfg;
    volatile iNfinity6b0_reg_isp_gnr0 *isp_gnr0_cfg;
    volatile iNfinity6b0_reg_isp_gnr1 *isp_gnr1_cfg;
    volatile iNfinity6b0_reg_isp_yee0 *isp_yee0_cfg;
    volatile iNfinity6b0_reg_isp_yee1 *isp_yee1_cfg;
    volatile iNfinity6b0_reg_isp_yee2 *isp_yee2_cfg;
    volatile iNfinity6b0_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile iNfinity6b0_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile iNfinity6b0_reg_isp_shp *isp_shp_cfg;
    volatile iNfinity6b0_reg_isp_yuv *isp_yuv_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma0_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma1_cfg;
    volatile iNfinity6b0_reg_isp_dma0 *wdma2_cfg;
    volatile iNfinity6b0_reg_isp_dma_fbc *dma_fbc_cfg;
    volatile iNfinity6b0_reg_isp_dma1 *rdma0_cfg;
    volatile iNfinity6b0_reg_isp_dma1 *rdma1_cfg;
    volatile iNfinity6b0_reg_isp_mload *mload_cfg;
    volatile iNfinity6b0_reg_isp_rot *rot_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} isp_hal_handle;

#endif
