#ifndef _HAL_ISP_IQ_H_
#define _HAL_ISP_IQ_H_


#include "cam_os_wrapper.h"
#include "drv_isp_ai.h"
#include "hal_reg_isp.h"
#include "hal_vif_ai_datatype.h"
#include "mhal_common.h"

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
    int dither;
    int before_denoise;
    int r_gain;
    int r_offset;
    int gr_gain;
    int gr_offset;
    int b_gain;
    int b_offset;
    int gb_gain;
    int gb_offset;
    u8 bWbgIsHdrMode;
} IqWbgCfg_t;

typedef struct
{
    hal_reg_isp0 isp0_cfg __attribute__((aligned(1)));
    hal_reg_isp1 isp1_cfg __attribute__((aligned(1)));
    hal_reg_isp2 isp2_cfg __attribute__((aligned(1)));
    hal_reg_isp_af isp_af_cfg __attribute__((aligned(1)));
    hal_reg_isp_af1 isp_af1_cfg __attribute__((aligned(1)));
    hal_reg_isp_alsc isp_alsc_cfg __attribute__((aligned(1)));
    hal_reg_isp_ci isp_ci_cfg __attribute__((aligned(1)));
    hal_reg_isp_ct_spk isp_ct_spk_cfg __attribute__((aligned(1)));
    hal_reg_isp_mlnr1 isp_mlnr1_cfg __attribute__((aligned(1)));
    hal_reg_isp_aibnr0 isp_aibnr0_cfg __attribute__((aligned(1)));
    hal_reg_isp_aibnr1 isp_aibnr1_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr03 isp_3dnr3_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr04 isp_3dnr4_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr05 isp_3dnr5_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr06 isp_3dnr6_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr07 isp_3dnr7_cfg __attribute__((aligned(1)));
    hal_reg_isp_decomp isp_decomp_cfg __attribute__((aligned(1)));
    hal_reg_isp_decomp1 isp_decomp1_cfg __attribute__((aligned(1)));
    hal_reg_isp_dpc isp_dpc_cfg __attribute__((aligned(1)));
    hal_reg_isp_ee isp_ee_cfg __attribute__((aligned(1)));
    hal_reg_isp_hdr isp_hdr_cfg __attribute__((aligned(1)));
    hal_reg_isp_hdr1 isp_hdr1_cfg __attribute__((aligned(1)));
    hal_reg_isp_lsc isp_lsc_cfg __attribute__((aligned(1)));
    hal_reg_isp_mload isp_mload_cfg __attribute__((aligned(1)));
    hal_reg_isp_patgen isp_patgen_cfg __attribute__((aligned(1)));
    hal_reg_isp_pxl0 isp_pxl0_cfg __attribute__((aligned(1)));
    hal_reg_isp_pxl1 isp_pxl1_cfg __attribute__((aligned(1)));
    hal_reg_isp_pxl2 isp_pxl2_cfg __attribute__((aligned(1)));
    hal_reg_isp_rot isp_rot_cfg __attribute__((aligned(1)));
    hal_reg_isp_shp0 isp_shp_cfg __attribute__((aligned(1)));
    hal_reg_isp_sta isp_sta_cfg __attribute__((aligned(1)));
    hal_reg_isp_tnr_log isp_tnr_log_cfg __attribute__((aligned(1)));
    hal_reg_isp_tnr isp_tnr_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr3 isp_wdr3_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr4 isp_wdr4_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr5 isp_wdr5_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr6 isp_wdr6_cfg __attribute__((aligned(1)));
    hal_reg_isp_xnr isp_xnr_cfg __attribute__((aligned(1)));
    hal_reg_isp_xvr isp_xvr_cfg __attribute__((aligned(1)));
    hal_reg_isp_xvr2 isp_xvr2_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee0 isp_yee00_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee1 isp_yee01_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee10 isp_yee10_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee11 isp_yee11_cfg __attribute__((aligned(1)));
    hal_reg_isp_yuv0 isp_yuv_cfg __attribute__((aligned(1)));
    hal_reg_isp_vif_lsc0 vif_lsc_cfg __attribute__((aligned(1)));
    hal_reg_isp_fpn isp_fpn_cfg __attribute__((aligned(1)));
    IqWbgCfg_t wbg;
    u32 isp_gain_p0;
    u32 isp_gain_p1;
    u32 isp_gain_post;
    u32 isp_pre_gain;
    u32 isp_post_gain;
    ISP_AiBnrCtrlParamInfo_t AIBNR_INFO;
    ISP_CustomAiBnrInfo_t CUS_AIBNR_INFO;
    MS_U8 u8AIWDR_Scope;
    MS_U8 u8AIWDR_ScopeMax;
    MS_U16 u16AIWDR_Sigma6;
    MS_U16 u16AIWDR_Sigma6Max;
    MS_U16 u16AIWDR_Sigma1;
    MS_U16 u16AIWDR_Sigma1Max;
} __attribute__((aligned(4))) HalIspRegShadow_t;

typedef struct
{
    hal_reg_isp_gain1 isp_gain1_cfg __attribute__((aligned(1)));
    hal_reg_isp_dobc isp_dobc0_cfg __attribute__((aligned(1)));
    hal_reg_isp_dobc1 isp_dobc1_cfg __attribute__((aligned(1)));
    hal_reg_isp_log isp_log_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr0 isp_wdr0_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr1 isp_wdr1_cfg __attribute__((aligned(1)));
    hal_reg_isp_wdr2 isp_wdr2_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr00 isp_3dnr0_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr01 isp_3dnr1_cfg __attribute__((aligned(1)));
    hal_reg_isp_dnr02 isp_3dnr2_cfg __attribute__((aligned(1)));
    hal_reg_isp_mlnr0 isp_mlnr0_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee2 isp_yee02_cfg __attribute__((aligned(1)));
    hal_reg_isp_yee12 isp_yee12_cfg __attribute__((aligned(1)));
    hal_reg_isp_vif_ai0 vif_ai0_cfg __attribute__((aligned(1)));
    hal_reg_isp_vif_gain vif_gain_cfg __attribute__((aligned(1)));
    ogocfg_t vif_ogo_cfg;
    ogocfg_t vif_ogo_p1_cfg;
    aegcfg_t vif_aeg_cfg;
    aegcfg_t vif_aeg_p1_cfg;
} __attribute__((aligned(4))) HalIspRegShadowPerFrame_t;

#endif
