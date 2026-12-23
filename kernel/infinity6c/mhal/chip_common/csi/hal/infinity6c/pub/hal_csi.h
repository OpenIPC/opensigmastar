#ifndef _MHAL_CHIP_COMMON_CSI_HAL_INFINITY6C_PUB_HAL_CSI_H_
#define _MHAL_CHIP_COMMON_CSI_HAL_INFINITY6C_PUB_HAL_CSI_H_

#include "../../../drv/pub/drv_csi.h"
#include "../inc/infinity6c_reg_csi2_mac_2lane.h"
#include "../inc/infinity6c_reg_csi2_mac_4lane.h"
#include "../inc/infinity6c_reg_csi2_mipi0.h"
#include "../inc/infinity6c_reg_dphy_ana_2lane.h"
#include "../inc/infinity6c_reg_dphy_ana_4lane.h"
#include "../inc/infinity6c_reg_dphy_dig_2lane.h"
#include "../inc/infinity6c_reg_dphy_dig_4lane.h"
#include "cam_os_wrapper.h"

extern u32 g_au32CsiBanks[];

extern u32 g_au32CsiAtopBanks[];

extern u32 g_au32CsiClkGenBanks[];

extern volatile DPHYAna4Lane_t *g_ptAna4Lane[];

extern volatile DPHYdig4Lane_t *g_ptDig4Lane[];

extern volatile CSImac4Lane_t *g_ptMac4Lane[];

extern volatile DPHYAna_t *g_ptAna2Lane[];

extern volatile DPHYdig_t *g_ptDig2Lane[];

extern volatile CSImac_t *g_ptMac2Lane[];

extern volatile MIPIGroup_t *g_ptMipiAtop[];

extern volatile void *g_ptClkGen[];

extern volatile void *g_ptChipTop;

extern volatile u16 *g_ptOtp[];

extern volatile u32 g_u32MipiMode;

extern u32 g_au32CsiAnaLaneSelect[3][9];

extern u32 g_au32CsiAnaLanePnSwap[3][9];

extern u32 g_au32CsiDigLaneSelect[3][9];

extern u32 g_au32CsiDigLanePnSwap[3][9];

extern u32 g_au32OtpBanks[];

typedef enum
{
    E_CSI_CLK_DISABLE = -1,
    E_CSI_CLK_432M = 0,
    E_CSI_CLK_384M = 1,
    E_CSI_CLK_320M = 2,
    E_CSI_CLK_288M = 3,
    E_CSI_CLK_240M = 4,
    E_CSI_CLK_216M = 5,
    E_CSI_CLK_172M = 6,
    E_CSI_CLK_144M = 7,
} CsiClk_e;

void HalClkGenSelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalClkGenSelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalClkGenSelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv);

void HalCsiMacDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off);

void HalCsiMacYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);

void HalCsiMacVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);

void HalCsiMacCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMacCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMacCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMacDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HalCsiMacDontCareDt(u32 id, CsiOnOff_e csi_on_off);

void HalCsiMacHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);

u32 HalCsiMacGetRptIntStatus(u32 id);

void HalCsiMacMaskRptInt(u32 id, u32 mask);

void HalCsiMacClearRptInt(u32 id, u32 clear);

u32 HalCsiMacRptIntMaskGet(u32 id);

u32 HalCsiMacRptIntMaskSet(u32 id, u16 mask);

u32 HalCsiMacGetErrorIntStatus(u32 id);

void HalCsiMacMaskErrorInt(u32 id, u32 mask);

u32 HalCsiMacErrIntMaskGet(u32 id);

void HalCsiMacErrIntMaskSet(u32 id, u32 mask);

void HalCsiMacClearErrorInt(u32 id, u32 clear);

void HalCsiMacGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt);

void HalCsiAnaHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);

void HalCsiAnaLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);

void HalCsiAnaSoftwareReset(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAnaDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAnaPowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg);

void HalCsiAnaPdHsMode(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAnaPdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAnaSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en);

void HalCsiAnaSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en);

void HalCsiAnaSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol);

void HalCsiAnaSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap);

void HalCsiAnaTestModeEnable(u32 id, u8 uEnable);

void HalCsiAnaSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HalCsiDigSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz);

void HalCsiDigEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane);

void HalCsiDigSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel);

void HalCsiMac4LaneDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off);

void HalCsiMac4LaneYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);

void HalCsiMac4LaneVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);

void HalCsiMac4LaneCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMac4LaneCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMac4LaneCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMac4LaneDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HalCsiMac4LaneDontCareDt(u32 id, CsiOnOff_e csi_on_off);

void HalCsiMac4LaneHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);

u32 HalCsiMac4LaneGetRptIntStatus(u32 id);

void HalCsiMac4LaneMaskRptInt(u32 id, u32 mask);

void HalCsiMac4LaneClearRptInt(u32 id, u32 clear);

u32 HalCsiMac4LaneRptIntMaskGet(u32 id);

u32 HalCsiMac4LaneRptIntMaskSet(u32 id, u16 mask);

u32 HalCsiMac4LaneGetErrorIntStatus(u32 id);

u32 HalCsiMac4LaneErrIntMaskGet(u32 id);

void HalCsiMac4LaneErrIntMaskSet(u32 id, u32 mask);

void HalCsiMac4LaneMaskErrorInt(u32 id, u32 mask);

void HalCsiMac4LaneClearErrorInt(u32 id, u32 clear);

void HalCsiMac4LaneGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt);

void HalCsiAna4LaneHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);

void HalCsiAna4LaneLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);

void HalCsiAna4LaneSoftwareReset(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAna4LaneDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAna4LanePowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg);

void HalCsiAna4LanePdHsMode(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAna4LanePdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAna4LaneSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en);

void HalCsiAna4LaneSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_hsrx_en, CsiOnOff_e csi_sw_hsrx_en);

void HalCsiAna4LaneSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol);

void HalCsiAna4LaneSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap);

void HalCsiAna4LaneTestModeEnable(u32 id, u8 uEnable);

void HalCsiAna4LaneSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HalCsiDig4LaneSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz);

void HalCsiDig4LaneEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane);

void HalCsiDig4LaneSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel);

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum);

u8 HalCsiGetLaneNum(u32 nSNRPadID);

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk);

void HalCsiRegInit(u32 id);

void HalCsiRegUninit(u32 id);

void HalCsiAtop4LaneRxInit(u32 id, u8 nNumLane);

void HalCsiAtopRxInit(u32 id, u8 nNumLane);

u32 HalCSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap);

u32 HalCSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

#endif
