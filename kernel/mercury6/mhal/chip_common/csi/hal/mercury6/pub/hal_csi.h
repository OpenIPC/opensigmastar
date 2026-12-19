#ifndef _CHIP_COMMON_CSI_HAL_MERCURY6_PUB_HAL_CSI_H_
#define _CHIP_COMMON_CSI_HAL_MERCURY6_PUB_HAL_CSI_H_

#include "../../../drv/pub/drv_csi.h"
#include "../inc/Mercury6_reg_csi2_mac_2lane.h"
#include "../inc/Mercury6_reg_csi2_mac_4lane.h"
#include "../inc/Mercury6_reg_csi2_mipi0.h"
#include "../inc/Mercury6_reg_dphy_ana_2lane.h"
#include "../inc/Mercury6_reg_dphy_ana_4lane.h"
#include "../inc/Mercury6_reg_dphy_dig_2lane.h"
#include "../inc/Mercury6_reg_dphy_dig_4lane.h"
#include "cam_os_wrapper.h"

extern volatile CSImac4Lane_t *g_ptCSI4Lane[];

extern volatile CSImac_t *g_ptCSI[];

extern volatile DPHYAna4Lane_t *g_ptDPHYAna4Lane[];

extern volatile DPHYAna_t *g_ptDPHYAna[];

extern volatile DPHYdig4Lane_t *g_ptDPHYdig4Lane[];

extern volatile DPHYdig_t *g_ptDPHYdig[];

extern volatile MIPIGroup_t *g_ptMipi[];

extern volatile CSImac_t *g_ptCSI1Lane[];

extern volatile DPHYAna_t *g_ptDPHYAna1Lane[];

extern volatile DPHYdig_t *g_ptDPHYdig1Lane[];

extern volatile void *g_ptClkGen;

extern volatile void *g_ptChipTop;

extern volatile u32 g_MipiMode;

extern u32 g_CSILaneSelect[4][5];

extern u32 g_CSILanePNSwap[4][5];

typedef enum
{
    CSI_CLK_DISABLE = -1,
    CSI_CLK_216M = 0,
    CSI_CLK_240M = 1,
    CSI_CLK_172M = 2,
    CSI_CLK_144M = 3,
    CSI_CLK_86M = 4,
    CSI_CLK_40M = 5,
} CSI_CLK_e;

void HalClkGen_SelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalClkGen_SelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalClkGen_SelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalCsiMac_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);

void HalCsiMac_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);

void HalCsiMac_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);

void HalCsiMac_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HalCsiMac_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiMac_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);

u32 HalCsiMac_GetErrorIntStatus(u32 id);

void HalCsiMac_MaskErrorInt(u32 id, u32 mask);

u32 HalCsiMac_ErrIntMaskGet(u32 id);

void HalCsiMac_ErrIntMaskSet(u32 id, u32 mask);

void HalCsiMac_ClearErrorInt(u32 id, u32 clear);

void HalCsiAna_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);

void HalCsiAna_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);

void HalCsiAna_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg);

void HalCsiAna_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);

void HalCsiAna_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en);

void HalCsiAna_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);

void HalCsiAna_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);

void HalCsiAna_TestModeEnable(u32 id, u8 uEnable);

void HalCsiAna_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HalCsiDig_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz);

void HalCsiMac4Lane_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);

void HalCsiMac4Lane_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);

void HalCsiMac4Lane_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);

void HalCsiMac4Lane_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HalCsiMac4Lane_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiMac4Lane_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);

u32 HalCsiMac4Lane_GetErrorIntStatus(u32 id);

u32 HalCsiMac4Lane_ErrIntMaskGet(u32 id);

void HalCsiMac4Lane_ErrIntMaskSet(u32 id, u32 mask);

void HalCsiMac4Lane_MaskErrorInt(u32 id, u32 mask);

void HalCsiMac4Lane_ClearErrorInt(u32 id, u32 clear);

void HalCsiAna4Lane_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);

void HalCsiAna4Lane_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);

void HalCsiAna4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg);

void HalCsiAna4Lane_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);

void HalCsiAna4Lane_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en);

void HalCsiAna4Lane_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);

void HalCsiAna4Lane_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);

void HalCsiAna4Lane_TestModeEnable(u32 id, u8 uEnable);

void HalCsiAna4Lane_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HalCsiDig4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz);

void HalCsiMipi4Lane_MipiRx11Sel(u32 id, u8 nNum);

void HalCsiMipi4Lane_SelRx11Clk(u32 id, CSI_SELECT_RXCLK rxclk_sel);

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum);

u8 HalCsiGetLaneNum(u32 nSNRPadID);

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk);

void HalCsiMipi_MipiRx22Sel(u32 id, u8 nNum);

void HalCsiMipi_SelRxClk(u32 id, CSI_SELECT_RXCLK rxclk_sel);

void HalCsi_RegInit(u32 id);

void HalCsi_RegUninit(u32 id);

#endif
