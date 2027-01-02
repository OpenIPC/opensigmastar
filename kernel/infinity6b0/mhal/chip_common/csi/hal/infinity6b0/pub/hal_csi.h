#ifndef _MHAL_CHIP_COMMON_CSI_HAL_INFINITY6B0_PUB_HAL_CSI_H_
#define _MHAL_CHIP_COMMON_CSI_HAL_INFINITY6B0_PUB_HAL_CSI_H_

#include "../../../drv/pub/drv_csi.h"
#include "../inc/iNfinity6B0_reg_CLKGEN.h"
#include "../inc/iNfinity6B0_reg_csi2_mac.h"
#include "../inc/iNfinity6B0_reg_dphy_ana.h"
#include "../inc/iNfinity6B0_reg_dphy_dig.h"

extern volatile CSImac_t *g_ptCSI4Lane[2];

extern volatile CSImac_t *g_ptCSI[1];

extern volatile DPHYAna_t *g_ptDPHYAna4Lane[2];

extern volatile DPHYAna_t *g_ptDPHYAna[1];

extern volatile DPHYdig_t *g_ptDPHYdig4Lane[2];

extern volatile DPHYdig_t *g_ptDPHYdig[1];

extern volatile iNfinity6B0_reg_CLKGEN *g_ptClkGen;

extern volatile void *g_ptMipi0;

extern volatile unsigned int g_MipiMode;

extern unsigned int g_CSILaneSelect[1][5];

extern unsigned int g_CSILanePNSwap[1][5];

typedef enum
{
    CSI_CLK_DISABLE = -1,
    CSI_CLK_12M = 0,
    CSI_CLK_216M = 1,
    CSI_CLK_288M = 2,
    CSI_CLK_172M = 3,
    CSI_CLK_123M = 4,
    CSI_CLK_86M = 5,
} CSI_CLK_e;

void HalClkGen_SelectMacLptxFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);

void HalClkGen_SelectMacFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);

void HalClkGen_SelectNsFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);

void HalCsiMac4Lane_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);

void HalCsiMac4Lane_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);

void HalCsiMac4Lane_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);

void HalCsiMac4Lane_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2);

void HalCsiMac4Lane_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off);

void HalCsiMac4Lane_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);

unsigned int HalCsiMac4Lane_GetErrorIntStatus(unsigned int id);

unsigned int HalCsiMac4Lane_ErrIntMaskGet(unsigned int id);

void HalCsiMac4Lane_ErrIntMaskSet(unsigned int id, unsigned int mask);

void HalCsiMac4Lane_MaskErrorInt(unsigned int id, unsigned int mask);

void HalCsiMac4Lane_ClearErrorInt(unsigned int id, unsigned int clear);

void HalCsiAna4Lane_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx);

void HalCsiAna4Lane_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1, unsigned int csi_ckg_rx_lp_d2, unsigned int csi_ckg_rx_lp_d3);

void HalCsiAna4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg);

void HalCsiAna4Lane_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off);

void HalCsiAna4Lane_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);

void HalCsiAna4Lane_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en);

void HalCsiAna4Lane_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);

void HalCsiAna4Lane_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);

void HalCsiAna4Lane_TestModeEnable(unsigned int id, unsigned char uEnable);

void HalCsiAna4Lane_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns);

void HalCsiDig4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz);

void HalCsiSetLaneNum(unsigned int nSNRPadID, unsigned char nLaneNum);

unsigned char HalCsiGetLaneNum(unsigned int nSNRPadID);

int HalCsiConvertCsiClk(unsigned int nClk, CSI_CLK_e *eClk);

void HalCsiRx22Sel(unsigned char nSel);

void HalCsiSelRxClk(unsigned char nSel);

void HalCsi_RegInit(unsigned int id);

void HalCsi_RegUninit(unsigned int id);

#endif
