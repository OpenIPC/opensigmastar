#ifndef _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_PRIVATE_H_

#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "infinity6d_reg_dsc_dec0.h"
#include "infinity6d_reg_dsc_dec1.h"
#include "infinity6d_reg_dsc_enc0.h"
#include "infinity6d_reg_dsc_enc1.h"
#include "infinity6d_reg_isp0.h"
#include "infinity6d_reg_isp1.h"
#include "infinity6d_reg_isp2.h"
#include "infinity6d_reg_isp_af.h"
#include "infinity6d_reg_isp_af1.h"
#include "infinity6d_reg_isp_alsc.h"
#include "infinity6d_reg_isp_ci.h"
#include "infinity6d_reg_isp_ct_spk.h"
#include "infinity6d_reg_isp_decomp.h"
#include "infinity6d_reg_isp_dmag_fbc.h"
#include "infinity6d_reg_isp_dmag_fbd.h"
#include "infinity6d_reg_isp_dmagr.h"
#include "infinity6d_reg_isp_dmagw.h"
#include "infinity6d_reg_isp_dnr00.h"
#include "infinity6d_reg_isp_dnr01.h"
#include "infinity6d_reg_isp_dnr02.h"
#include "infinity6d_reg_isp_dnr03.h"
#include "infinity6d_reg_isp_dobc.h"
#include "infinity6d_reg_isp_dpc.h"
#include "infinity6d_reg_isp_ee.h"
#include "infinity6d_reg_isp_fbcd.h"
#include "infinity6d_reg_isp_gain0.h"
#include "infinity6d_reg_isp_gain1.h"
#include "infinity6d_reg_isp_hdr.h"
#include "infinity6d_reg_isp_hdr1.h"
#include "infinity6d_reg_isp_ldc.h"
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
#include "infinity6d_reg_isp_vif.h"
#include "infinity6d_reg_isp_wdma420.h"
#include "infinity6d_reg_isp_wdr0.h"
#include "infinity6d_reg_isp_wdr1.h"
#include "infinity6d_reg_isp_wdr2.h"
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
#include "infinity6d_reg_sgrdma.h"
#include "infinity6d_reg_sgrgrp.h"
#include "infinity6d_reg_sgwdma.h"
#include "infinity6d_reg_sgwgrp.h"
#include "ms_platform.h"

typedef struct
{
    char ae0[4096] __attribute__((aligned(16)));
    char awb[34560] __attribute__((aligned(16)));
    char histo0[512] __attribute__((aligned(16)));
    char histo1[512] __attribute__((aligned(16)));
    char af[7168] __attribute__((aligned(16)));
    char awb_short_frame[34560] __attribute__((aligned(16)));
    char histo0_short_frame[512] __attribute__((aligned(16)));
    char rgbir[512] __attribute__((aligned(16)));
} __attribute__((aligned(16))) HalIspStaticMem_t;

typedef struct
{
    volatile infinity6d_reg_sgwgrp *sgwgrp_cfg;
    volatile infinity6d_reg_isp_dmag_fbc *dmaw_top_cfg;
    volatile infinity6d_reg_isp_dmagw *dmaw_chn[4];
    volatile infinity6d_reg_sgwdma *sgw_chn[4];
} IspRegWdmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_sgrgrp *sgrgrp_cfg;
    volatile infinity6d_reg_isp_dmag_fbd *dmar_top_cfg;
    volatile infinity6d_reg_isp_dmagr *dmar_chn[4];
    volatile infinity6d_reg_sgrdma *sgr_chn[4];
} IspRegRdmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_sgwgrp *grpwdma420;
    volatile infinity6d_reg_sgwdma *sgw420_chn[4];
    volatile infinity6d_reg_isp_wdma420 *dma420_cfg;
} IspRegImgdmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_sgwgrp *sgwgrp_cfg;
    volatile infinity6d_reg_sgwdma *sgw_chn[4];
    volatile infinity6d_reg_sgrgrp *sgrgrp_cfg;
    volatile infinity6d_reg_sgrdma *sgr_chn[4];
} IspReg3dnrDmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_sgwgrp *sgwgrp_cfg;
    volatile infinity6d_reg_sgwdma *sgw_chn[4];
    volatile infinity6d_reg_sgrgrp *sgrgrp_cfg;
    volatile infinity6d_reg_sgrdma *sgr_chn[4];
} IspRegWdrDmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_sgwgrp *sgwgrp_cfg;
    volatile infinity6d_reg_sgwdma *sgw_chn[4];
    volatile infinity6d_reg_sgrgrp *sgrgrp_cfg;
    volatile infinity6d_reg_sgrdma *sgr_chn[4];
} IspRegTnrDmaCfg_t;

typedef struct
{
    volatile infinity6d_reg_dsc_enc0 *enc0_cfg;
    volatile infinity6d_reg_dsc_enc1 *enc1_cfg;
    volatile infinity6d_reg_dsc_dec0 *dec0_cfg;
    volatile infinity6d_reg_dsc_dec1 *dec1_cfg;
} IspRegDscCfg_t;

typedef struct
{
    volatile infinity6d_reg_isp0 *isp0_cfg;
    volatile infinity6d_reg_isp1 *isp1_cfg;
    volatile infinity6d_reg_isp2 *isp2_cfg;
    volatile infinity6d_reg_isp_vif *isp_vif_cfg[4];
    volatile infinity6d_reg_isp_xvr *isp_xvr_cfg;
    volatile infinity6d_reg_isp_xvr2 *isp_xvr2_cfg;
    volatile infinity6d_reg_isp_mload *mload_cfg;
    volatile infinity6d_reg_isp_rot *isp_rot_cfg;
    volatile infinity6d_reg_isp_decomp *isp_decomp_cfg;
    volatile infinity6d_reg_isp_gain0 *isp_gain0_cfg;
    volatile infinity6d_reg_isp_gain1 *isp_gain1_cfg;
    volatile infinity6d_reg_isp_dobc *isp_dobc0_cfg;
    volatile infinity6d_reg_isp_dobc *isp_dobc1_cfg;
    volatile infinity6d_reg_isp_dpc *isp_dpc_cfg;
    volatile infinity6d_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile infinity6d_reg_isp_rgbir *isp_rgbir_cfg;
    volatile infinity6d_reg_isp_lsc *isp_lsc_cfg;
    volatile infinity6d_reg_isp_alsc *isp_alsc_cfg;
    volatile infinity6d_reg_isp_af *isp_af_cfg;
    volatile infinity6d_reg_isp_af1 *isp_af1_cfg;
    volatile infinity6d_reg_isp_sta *isp_sta_cfg;
    volatile infinity6d_reg_isp_hdr *isp_hdr_cfg;
    volatile infinity6d_reg_isp_hdr1 *isp_hdr1_cfg;
    volatile infinity6d_reg_isp_log *isp_log_cfg;
    volatile infinity6d_reg_isp_ci *isp_ci_cfg;
    volatile infinity6d_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile infinity6d_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile infinity6d_reg_isp_wdr2 *isp_wdr2_cfg;
    volatile IspRegWdrDmaCfg_t isp_wdr_dma_cfg;
    volatile infinity6d_reg_isp_dnr00 *isp_3dnr0_cfg;
    volatile infinity6d_reg_isp_dnr01 *isp_3dnr1_cfg;
    volatile infinity6d_reg_isp_dnr02 *isp_3dnr2_cfg;
    volatile infinity6d_reg_isp_dnr03 *isp_3dnr3_cfg;
    volatile IspReg3dnrDmaCfg_t isp_3dnr_dma_cfg;
    volatile infinity6d_reg_isp_mlnr0 *isp_mlnr0_cfg;
    volatile infinity6d_reg_isp_mlnr1 *isp_mlnr1_cfg;
    volatile infinity6d_reg_isp_yee0 *isp_yee0_cfg;
    volatile infinity6d_reg_isp_yee1 *isp_yee1_cfg;
    volatile infinity6d_reg_isp_yee2 *isp_yee2_cfg;
    volatile infinity6d_reg_isp_yee10 *isp_yee10_cfg;
    volatile infinity6d_reg_isp_yee11 *isp_yee11_cfg;
    volatile infinity6d_reg_isp_yee12 *isp_yee12_cfg;
    volatile infinity6d_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile infinity6d_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile infinity6d_reg_isp_shp0 *isp_shp0_cfg;
    volatile infinity6d_reg_isp_ee *isp_ee_cfg;
    volatile infinity6d_reg_isp_xnr *isp_xnr_cfg;
    volatile infinity6d_reg_isp_yuv0 *isp_yuv0_cfg;
    volatile infinity6d_reg_isp_tnr_log *isp_tnr_log_cfg;
    volatile infinity6d_reg_isp_ldc *isp_ldc_cfg;
    volatile infinity6d_reg_isp_patgen *isp_patgen_cfg[5];
    volatile IspRegImgdmaCfg_t isp_imgdma_cfg;
    volatile volatile IspRegWdmaCfg_t isp_wdma_cfg[2];
    volatile volatile IspRegRdmaCfg_t isp_rdma_cfg[1];
    volatile infinity6d_reg_isp_fbcd *isp_fbcd_cfg[1];
    volatile volatile IspRegDscCfg_t isp_dsc_cfg[2];
    volatile infinity6d_reg_isp_tnr *isp_tnr_cfg;
    volatile IspRegTnrDmaCfg_t isp_tnr_dma_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    unsigned int nDevId;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} IspHalHandle_t;

struct _IspHalInsideLdcInfo
{
    u32 u32WidthInvFixed;
    u32 u32FiexdPointFractation;
};

typedef struct _IspHalInsideLdcInfo IspHalInsideLdcInfo;

#endif
