#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_INC_HAL_ISP_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_INC_HAL_ISP_PRIVATE_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/Infinity6c_reg_dsc_dec0.h"
#include "../pub/Infinity6c_reg_dsc_dec1.h"
#include "../pub/Infinity6c_reg_dsc_enc0.h"
#include "../pub/Infinity6c_reg_dsc_enc1.h"
#include "../pub/Infinity6c_reg_isp0.h"
#include "../pub/Infinity6c_reg_isp1.h"
#include "../pub/Infinity6c_reg_isp2.h"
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
#include "../pub/Infinity6c_reg_sc_linux.h"
#include "../pub/Infinity6c_reg_sgdma_grpr.h"
#include "../pub/Infinity6c_reg_sgdma_grpw.h"
#include "../pub/Infinity6c_reg_sgdmar.h"
#include "../pub/Infinity6c_reg_sgdmaw.h"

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
    volatile Infinity6c_reg_isp0 *isp0_cfg;
    volatile Infinity6c_reg_isp1 *isp1_cfg;
    volatile Infinity6c_reg_isp2 *isp2_cfg;
    volatile Infinity6c_reg_isp_vif *isp_vif0_cfg;
    volatile Infinity6c_reg_isp_vif *isp_vif1_cfg;
    volatile Infinity6c_reg_isp_vif *isp_vif2_cfg;
    volatile Infinity6c_reg_isp_xvr *isp_xvr_cfg;
    volatile Infinity6c_reg_isp_mload *mload_cfg;
    volatile Infinity6c_reg_isp_rot *isp_rot_cfg;
    volatile Infinity6c_reg_isp_decomp *isp_decomp_cfg;
    volatile Infinity6c_reg_isp_gain0 *isp_gain0_cfg;
    volatile Infinity6c_reg_isp_gain1 *isp_gain1_cfg;
    volatile Infinity6c_reg_isp_fpn *isp_fpn_cfg;
    volatile Infinity6c_reg_isp_dpc *isp_dpc_cfg;
    volatile Infinity6c_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile Infinity6c_reg_isp_rgbir *isp_rgbir_cfg;
    volatile Infinity6c_reg_isp_lsc *isp_lsc_cfg;
    volatile Infinity6c_reg_isp_af *isp_af0_cfg;
    volatile Infinity6c_reg_isp_sta *isp_sta_cfg;
    volatile Infinity6c_reg_isp_af1 *isp_af1_cfg;
    volatile Infinity6c_reg_isp_alsc *isp_alsc_cfg;
    volatile Infinity6c_reg_isp_hdr *isp_hdr_cfg;
    volatile Infinity6c_reg_isp_hdr1 *isp_hdr1_cfg;
    volatile Infinity6c_reg_isp_log *isp_log_cfg;
    volatile Infinity6c_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile Infinity6c_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile Infinity6c_reg_isp_wdr2 *isp_wdr2_cfg;
    volatile Infinity6c_reg_isp_ci *isp_ci_cfg;
    volatile Infinity6c_reg_isp_3dnr00 *isp_3dnr0_cfg;
    volatile Infinity6c_reg_isp_3dnr01 *isp_3dnr1_cfg;
    volatile Infinity6c_reg_isp_3dnr02 *isp_3dnr2_cfg;
    volatile Infinity6c_reg_isp_3dnr03 *isp_3dnr3_cfg;
    volatile Infinity6c_reg_sgdmar *isp_3ndr_sgr_ref_cfg;
    volatile Infinity6c_reg_sgdmar *isp_3ndr_sgr_hist_cfg;
    volatile Infinity6c_reg_sgdma_grpr *isp_3ndr_sggrpr_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_3ndr_sgw_ref_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_3ndr_sgw_hist_cfg;
    volatile Infinity6c_reg_sgdma_grpw *isp_3ndr_sggrpw_cfg;
    volatile Infinity6c_reg_isp_mlnr0 *isp_mlnr0_cfg;
    volatile Infinity6c_reg_isp_mlnr1 *isp_mlnr1_cfg;
    volatile Infinity6c_reg_isp_yee00 *isp_yee00_cfg;
    volatile Infinity6c_reg_isp_yee01 *isp_yee01_cfg;
    volatile Infinity6c_reg_isp_yee02 *isp_yee02_cfg;
    volatile Infinity6c_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile Infinity6c_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile Infinity6c_reg_isp_shp *isp_shp_cfg;
    volatile Infinity6c_reg_isp_ee *isp_ee_cfg;
    volatile Infinity6c_reg_isp_xnr_pfc *isp_xnr_cfg;
    volatile Infinity6c_reg_isp_yuv *isp_yuv_cfg;
    volatile Infinity6c_reg_isp_yee10 *isp_yee10_cfg;
    volatile Infinity6c_reg_isp_yee11 *isp_yee11_cfg;
    volatile Infinity6c_reg_isp_yee12 *isp_yee12_cfg;
    volatile Infinity6c_reg_sgdma_grpw *sggrpw420_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw420_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw420_u_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw420_v_cfg;
    volatile Infinity6c_reg_sc_linux *dmaw420_cfg;
    volatile Infinity6c_reg_sgdma_grpw *dmaw_sggrpw0_cfg;
    volatile Infinity6c_reg_sgdma_grpw *dmaw_sggrpw1_cfg;
    volatile Infinity6c_reg_isp_dmagw *dmaw0_cfg;
    volatile Infinity6c_reg_isp_dmagw *dmaw1_cfg;
    volatile Infinity6c_reg_isp_dmagw *dmaw2_cfg;
    volatile Infinity6c_reg_isp_dmagw *dmaw3_cfg;
    volatile Infinity6c_reg_isp_fbcd *isp_fbcd0_cfg;
    volatile Infinity6c_reg_isp_fbcd *isp_fbcd1_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw0_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw1_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw2_cfg;
    volatile Infinity6c_reg_sgdmaw *sgw3_cfg;
    volatile Infinity6c_reg_isp_dmag_fbc *dma_fbc0_cfg;
    volatile Infinity6c_reg_isp_patgen *isp_patgen_p0_cfg;
    volatile Infinity6c_reg_isp_patgen *isp_patgen_r0_cfg;
    volatile Infinity6c_reg_isp_patgen *isp_patgen_p1_cfg;
    volatile Infinity6c_reg_isp_patgen *isp_patgen_r1_cfg;
    volatile Infinity6c_reg_isp_patgen *isp_patgen_p2_cfg;
    volatile Infinity6c_reg_sgdma_grpr *dmar_sggrpr0_cfg;
    volatile Infinity6c_reg_isp_dmagr *dmar0_cfg;
    volatile Infinity6c_reg_isp_dmagr *dmar1_cfg;
    volatile Infinity6c_reg_isp_dmag_fbd *dma_fbd0_cfg;
    volatile Infinity6c_reg_sgdmar *sgr0_cfg;
    volatile Infinity6c_reg_sgdmar *sgr1_cfg;
    volatile Infinity6c_reg_dsc_enc0 *isp_tnr_dsc_enc0_cfg;
    volatile Infinity6c_reg_dsc_enc1 *isp_tnr_dsc_enc1_cfg;
    volatile Infinity6c_reg_dsc_dec0 *isp_tnr_dsc_dec0_cfg;
    volatile Infinity6c_reg_dsc_dec1 *isp_tnr_dsc_dec1_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_wdr_ly2_sgw_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_wdr_ly3_sgw_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_wdr_big_sgw_cfg;
    volatile Infinity6c_reg_sgdma_grpw *isp_wdr_sggrpw_cfg;
    volatile Infinity6c_reg_sgdmar *isp_wdr_ly2_sgr_cfg;
    volatile Infinity6c_reg_sgdmar *isp_wdr_ly3_sgr_cfg;
    volatile Infinity6c_reg_sgdmar *isp_wdr_big_sgr_cfg;
    volatile Infinity6c_reg_sgdma_grpr *isp_wdr_sggrpr_cfg;
    volatile Infinity6c_reg_isp_tnr *isp_tnr_cfg;
    volatile Infinity6c_reg_sgdmaw *isp_tnr_sgw_cfg;
    volatile Infinity6c_reg_sgdma_grpw *isp_tnr_sggrpw_cfg;
    volatile Infinity6c_reg_sgdmar *isp_tnr_sgr_cfg;
    volatile Infinity6c_reg_sgdma_grpr *isp_tnr_sggrpr_cfg;
    volatile Infinity6c_reg_isp_ldc *isp_ldc_cfg;
    volatile Infinity6c_reg_sgdma_grpr *isp_ldc_sggrpr_cfg;
    volatile Infinity6c_reg_sgdmar *isp_ldc_sgr_cfg;
    IspCmdqIf_t *pIspHalRegCmdQ;
    unsigned int nDevId;
    HalIspStaticMem_t *ptHwStatisticsIpMemLayout;
} IspHalHandle_t;

#endif
