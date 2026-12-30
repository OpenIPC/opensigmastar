#include "../../../drv/pub/drv_csi.h"
#include "../inc/iNfinity6B0_reg_csi2_mac.h"
#include "../inc/iNfinity6B0_reg_dphy_ana.h"
#include "../inc/iNfinity6B0_reg_dphy_dig.h"
#include "../inc/iNfinity6B0_reg_CLKGEN.h"
#include "../inc/iNfinity6B0_reg_chiptop.h"
#include "../pub/hal_csi.h"
#include "../../../drv/inc/csi_log.h"
#include "../../../../vif/hal/infinity6b0/inc/arch/infinity6b0_reg_clkgen.h"

void HalCsiMac_ECCOff(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);
void HalCsiMac_RemoveErroneousSOT(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_MACFuncMode(unsigned int id, CSI_MAC_FUNC_MODE_e csi_func_mode);
void HalCsiMac_VirtualChannelEnable(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off);
void HalCsiMac_RemoveErroneousFS(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_YUV422_8bitOutMode(unsigned int id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);
void HalCsiMac_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);
void HalCsiMac_VirtualChannelVsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode);
void HalCsiMac_DebugEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
unsigned int HalCsiMac_PhyIntMaskGet(unsigned int id);
void HalCsiMac_PhyIntMask(unsigned int id, unsigned int csi_phy_int_mask);
void HalCsiMac_PhyIntForce(unsigned int id, unsigned int csi_phy_int_force);
void HalCsiMac_PhyIntClear(unsigned int id, unsigned int csi_phy_int_clear);
void HalCsiMac_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2);
void HalCsiMac_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_MacEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_SOT_EOT_Sel(unsigned int id, unsigned int csi_raw_l_sot_sel, unsigned int csi_sot_sel, unsigned int csi_eot_sel);
void HalCsiMac_ReportFrameNum(unsigned int id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num);
void HalCsiMac_ReportLineNum(unsigned int id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num);
unsigned int HalCsiMac_FSMIntMaskGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
unsigned int HalCsiMac_FSMIntSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
unsigned int HalCsiMac_FSMIntRawSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
void HalCsiMac_FSMIntMask(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_mask);
void HalCsiMac_FSMIntForce(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_force);
void HalCsiMac_FSMIntClear(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_clear);
void HalCsiMac_UD1_8TO16BitOutputMode(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);
unsigned int HalCsiMac_GetRptIntStatus(unsigned int id);
void HalCsiMac_MaskRptInt(unsigned int id, unsigned int mask);
void HalCsiMac_ClearRptInt(unsigned int id, unsigned int clear);
unsigned int HalCsiMac_GetErrorIntStatus(unsigned int id);
void HalCsiMac_MaskErrorInt(unsigned int id, unsigned int mask);
unsigned int HalCsiMac_ErrIntMaskGet(unsigned int id);
unsigned int HalCsiMac_ErrIntMaskSet(unsigned int id, unsigned int mask);
void HalCsiMac_ForceErrorInt(unsigned int id, unsigned int clear);
void HalCsiMac_ClearErrorInt(unsigned int id, unsigned int clear);
void HalCsiAna_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx);
void HalCsiAna_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1);
void HalCsiAna_DmuxClear(unsigned int id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en);
void HalCsiAna_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_ClockDivide4Dot5XEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_LPTX_VREG_TSET_EN(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_LPTX_VREG_select(unsigned int id, unsigned int csi_lptx_vreg_sel);
void HalCsiAna_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg);
void HalCsiAna_Sw_LPCD_Enable(unsigned int id, unsigned int csi_sw_lpcd_en);
void HalCsiAna_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_HsrxPreTest(unsigned int id, unsigned int csi_hx_pre_test);
void HalCsiAna_HSRXClockSkew(unsigned int id, CSI_ONOFF_e csi_on_off, unsigned int csi_rxclk_dly);
void HalCsiAna_LprefTest(unsigned int id, unsigned int csi_lpref_test);
void HalCsiAna_TrimBit(unsigned int id, unsigned int csi_trim_bit);
void HalCsiAna_UlpsSetting(unsigned int id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps);
void HalCsiAna_ClockLaneSetting(unsigned int id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, unsigned int csi_pd_dphy_delay, unsigned int csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en);
void HalCsiAna_SetLP_TXp(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp);
void HalCsiAna_SetLP_TXn(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn);
void HalCsiAna_SetLP_TXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en);
void HalCsiAna_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);
void HalCsiAna_SetOutconf(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf);
void HalCsiAna_SetHsTxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy);
void HalCsiAna_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);
void HalCsiAna_TestModeEnable(unsigned int id, unsigned char uEnable);
void HalCsiAna_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);
void HalCsiAna_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en);
void HalCsiAna_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns);
void HalCsiAna_SkewDelay(unsigned int id, CSI_DATA_LANE_e csi_data_lane, unsigned int csi_skew_dly, CSI_ONOFF_e csi_skew_en);
void HalCsiAna_HSRXSetting(unsigned int id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add);
void HalCsiAna_SpacedOneHotDecodeErrorClear(unsigned int id, CSI_ONOFF_e csi_osh_decode_err_clr);
void HalCsiAna_LpBistSetting(unsigned int id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, unsigned int csi_lp_bist_sw_pat);
void HalCsiDig_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz);
void HalCsiDig_Enable8b9bDecode(unsigned int id, CSI_ONOFF_e csi_en_8b9b_decode);
void HalCsiDig_HsDataParallelToSerialMsb_LsbSwap(unsigned int id, CSI_ONOFF_e csi_hs_ml_swap);
void HalCsiDig_HsRxDelayForRetiming(unsigned int id, unsigned int csi_hs_rx_dly);
void HalCsiDig_ClearDataLaneSyncSkew(unsigned int id, CSI_ONOFF_e csi_clr_sync_skew);
void HalCsiDig_EnableSyncPatternWith1BitError(unsigned int id, CSI_ONOFF_e csi_en_err_sot_hs);
void HalCsiDig_LpRxDelayForRetiming(unsigned int id, unsigned int csi_lp_rx_dly);
void HalCsiDig_EnableEscapeMode(unsigned int id, CSI_ONOFF_e csi_esc_en);
void HalCsiDig_ClearSkewOverFlag(unsigned int id, CSI_ONOFF_e csi_clear);
void HalCsiDig_SampleSkewIndexOnce(unsigned int id, CSI_ONOFF_e csi_sample_skew);
void HalCsiDig_EnableReportRuntimeSkewIndex(unsigned int id, CSI_ONOFF_e csi_runtime_skew);
void HalCsiDig_EnableDataChannelDeskew(unsigned int id, CSI_ONOFF_e csi_en_data_ch);
void HalClkGen_SelectMacLptxFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);
void HalClkGen_SelectMacFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);
void HalClkGen_SelectNsFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv);
void HalCsiMac4Lane_ECCOff(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_RemoveErroneousSOT(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_MACFuncMode(unsigned int id, CSI_MAC_FUNC_MODE_e csi_func_mode);
void HalCsiMac4Lane_VirtualChannelEnable(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_RemoveErroneousFS(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_YUV422_8bitOutMode(unsigned int id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);
void HalCsiMac4Lane_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);
void HalCsiMac4Lane_VirtualChannelVsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode);
void HalCsiMac4Lane_DebugEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
unsigned int HalCsiMac4Lane_PhyIntMaskGet(unsigned int id, unsigned int csi_lane2_3);
void HalCsiMac4Lane_PhyIntMask(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_mask);
void HalCsiMac4Lane_PhyIntForce(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_force);
void HalCsiMac4Lane_PhyIntClear(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_clear);
void HalCsiMac4Lane_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2);
void HalCsiMac4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_MacEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_SOT_EOT_Sel(unsigned int id, unsigned int csi_raw_l_sot_sel, unsigned int csi_sot_sel, unsigned int csi_eot_sel);
void HalCsiMac4Lane_ReportFrameNum(unsigned int id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num);
void HalCsiMac4Lane_ReportLineNum(unsigned int id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num);
unsigned int HalCsiMac4Lane_FSMIntMaskGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
unsigned int HalCsiMac4Lane_FSMIntSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
unsigned int HalCsiMac4Lane_FSMIntRawSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type);
void HalCsiMac4Lane_FSMIntMask(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_mask);
void HalCsiMac4Lane_FSMIntForce(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_force);
void HalCsiMac4Lane_FSMIntClear(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_clear);
void HalCsiMac4Lane_UD1_8TO16BitOutputMode(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);
unsigned int HalCsiMac4Lane_GetRptIntStatus(unsigned int id);
void HalCsiMac4Lane_MaskRptInt(unsigned int id, unsigned int mask);
void HalCsiMac4Lane_ClearRptInt(unsigned int id, unsigned int clear);
unsigned int HalCsiMac4Lane_GetErrorIntStatus(unsigned int id);
void HalCsiMac4Lane_MaskErrorInt(unsigned int id, unsigned int mask);
void HalCsiMac4Lane_ErrIntMaskSet(unsigned int id, unsigned int mask);
unsigned int HalCsiMac4Lane_ErrIntMaskGet(unsigned int id);
void HalCsiMac4Lane_ForceErrorInt(unsigned int id, unsigned int clear);
void HalCsiMac4Lane_ClearErrorInt(unsigned int id, unsigned int clear);
void HalCsiAna4Lane_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx);
void HalCsiAna4Lane_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1, unsigned int csi_ckg_rx_lp_d2, unsigned int csi_ckg_rx_lp_d3);
void HalCsiAna4Lane_DmuxClear(unsigned int id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en);
void HalCsiAna4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_ClockDivide4Dot5XEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_LPTX_VREG_TSET_EN(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_LPTX_VREG_select(unsigned int id, unsigned int csi_lptx_vreg_sel);
void HalCsiAna4Lane_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg);
void HalCsiAna4Lane_Sw_LPCD_Enable(unsigned int id, unsigned int csi_sw_lpcd_en);
void HalCsiAna4Lane_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_HsrxPreTest(unsigned int id, unsigned int csi_hx_pre_test);
void HalCsiAna4Lane_HSRXClockSkew(unsigned int id, CSI_ONOFF_e csi_on_off, unsigned int csi_rxclk_dly);
void HalCsiAna4Lane_LprefTest(unsigned int id, unsigned int csi_lpref_test);
void HalCsiAna4Lane_TrimBit(unsigned int id, unsigned int csi_trim_bit);
void HalCsiAna4Lane_UlpsSetting(unsigned int id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps);
void HalCsiAna4Lane_ClockLaneSetting(unsigned int id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, unsigned int csi_pd_dphy_delay, unsigned int csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en);
void HalCsiAna4Lane_SetLP_TXp(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp);
void HalCsiAna4Lane_SetLP_TXn(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn);
void HalCsiAna4Lane_SetLP_TXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en);
void HalCsiAna4Lane_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);
void HalCsiAna4Lane_SetOutconf(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf);
void HalCsiAna4Lane_SetHsTxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy);
void HalCsiAna4Lane_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en);
void HalCsiAna4Lane_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);
void HalCsiAna4Lane_TestModeEnable(unsigned int id, unsigned char uEnable);
void HalCsiAna4Lane_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);
void HalCsiAna4Lane_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns);
void HalCsiAna4Lane_SkewDelay(unsigned int id, CSI_DATA_LANE_e csi_data_lane, unsigned int csi_skew_dly, CSI_ONOFF_e csi_skew_en);
void HalCsiAna4Lane_HSRXSetting(unsigned int id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add);
void HalCsiAna4Lane_SpacedOneHotDecodeErrorClear(unsigned int id, CSI_ONOFF_e csi_osh_decode_err_clr);
void HalCsiAna4Lane_LpBistSetting(unsigned int id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, unsigned int csi_lp_bist_sw_pat);
void HalCsiDig4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz);
void HalCsiDig4Lane_Enable8b9bDecode(unsigned int id, CSI_ONOFF_e csi_en_8b9b_decode);
void HalCsiDig4Lane_HsDataParallelToSerialMsb_LsbSwap(unsigned int id, CSI_ONOFF_e csi_hs_ml_swap);
void HalCsiDig4Lane_HsRxDelayForRetiming(unsigned int id, unsigned int csi_hs_rx_dly);
void HalCsiDig4Lane_ClearDataLaneSyncSkew(unsigned int id, CSI_ONOFF_e csi_clr_sync_skew);
void HalCsiDig4Lane_EnableSyncPatternWith1BitError(unsigned int id, CSI_ONOFF_e csi_en_err_sot_hs);
void HalCsiDig4Lane_LpRxDelayForRetiming(unsigned int id, unsigned int csi_lp_rx_dly);
void HalCsiDig4Lane_EnableEscapeMode(unsigned int id, CSI_ONOFF_e csi_esc_en);
void HalCsiDig4Lane_ClearSkewOverFlag(unsigned int id, CSI_ONOFF_e csi_clear);
void HalCsiDig4Lane_SampleSkewIndexOnce(unsigned int id, CSI_ONOFF_e csi_sample_skew);
void HalCsiDig4Lane_EnableReportRuntimeSkewIndex(unsigned int id, CSI_ONOFF_e csi_runtime_skew);
void HalCsiDig4Lane_EnableDataChannelDeskew(unsigned int id, CSI_ONOFF_e csi_en_data_ch);
void HalCsiSetLaneNum(unsigned int nSNRPadID, unsigned char nLaneNum);
unsigned char HalCsiGetLaneNum(unsigned int nSNRPadID);
int HalCsiConvertCsiClk(unsigned int nClk, CSI_CLK_e *eClk);
void HalCsiRx22Sel(unsigned char nSel);
void HalCsiSelRxClk(unsigned char nSel);
void HalCsi_RegInit(unsigned int id);
void HalCsi_RegUninit(unsigned int id);

void CamOsPrintf(const char *, ...);

volatile CSImac_t *g_ptCSI4Lane[2];

volatile CSImac_t *g_ptCSI[1];

volatile DPHYAna_t *g_ptDPHYAna4Lane[2];

volatile DPHYAna_t *g_ptDPHYAna[1];

volatile DPHYdig_t *g_ptDPHYdig4Lane[2];

volatile DPHYdig_t *g_ptDPHYdig[1];

volatile unsigned int g_MipiMode;

volatile iNfinity6B0_reg_CLKGEN *g_ptClkGen;

volatile void *g_ptMipi0;

volatile iNfinity6B0_reg_chiptop *g_ptChipTop;

unsigned int g_CSILaneSelect[1][5] = {{2, 0, 1, 3, 4}};

unsigned int g_CSILanePNSwap[1][5] = {{1, 1, 1, 1, 1}};

unsigned char g_CSILaneSupportNum[1];

void HalCsiMac_ECCOff(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ecc_off = csi_on_off;
}

void HalCsiMac_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];
    unsigned int csi_hal_data_lane;

    switch (csi_data_lane)
    {
    case CSI_DATA_LANE_1:
        csi_hal_data_lane = 0x2;
        break;
    case CSI_DATA_LANE_2:
        csi_hal_data_lane = 0x4;
        break;
    case CSI_DATA_LANE_3:
        csi_hal_data_lane = 0x8;
        break;
    case CSI_DATA_LANE_0:
    default:
        csi_hal_data_lane = 0x1;
        break;
    }

    if (csi_on_off)
        pcsi_handle->reg_lane_en |= csi_hal_data_lane;
    else
        pcsi_handle->reg_lane_en &= ~csi_hal_data_lane;
}

void HalCsiMac_RemoveErroneousSOT(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rm_err_sot = csi_on_off;
}

void HalCsiMac_MACFuncMode(unsigned int id, CSI_MAC_FUNC_MODE_e csi_func_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_fun_md = csi_func_mode;
}

void HalCsiMac_VirtualChannelEnable(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];
    unsigned int csi_hal_vc;

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_1:
        csi_hal_vc = 0x2;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        csi_hal_vc = 0x4;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        csi_hal_vc = 0x8;
        break;
    case CSI_VIRTUAL_CHANNEL_0:
    default:
        csi_hal_vc = 0x1;
        break;
    }

    if (csi_on_off)
        pcsi_handle->reg_vc_en |= csi_hal_vc;
    else
        pcsi_handle->reg_vc_en &= ~csi_hal_vc;
}

void HalCsiMac_RemoveErroneousFS(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rm_err_fs = csi_on_off;
}

void HalCsiMac_YUV422_8bitOutMode(unsigned int id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMac_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_0:
        pcsi_handle->reg_vc0_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_1:
        pcsi_handle->reg_vc1_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        pcsi_handle->reg_vc2_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        pcsi_handle->reg_vc3_hs_mode = csi_vc_ch_hsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMac_VirtualChannelVsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_0:
        pcsi_handle->reg_vc0_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_1:
        pcsi_handle->reg_vc1_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        pcsi_handle->reg_vc2_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        pcsi_handle->reg_vc3_vs_mode = csi_vc_ch_vsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMac_DebugEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_debug_en = csi_on_off;
}

unsigned int HalCsiMac_PhyIntMaskGet(unsigned int id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_phy_int_mask;
}

void HalCsiMac_PhyIntMask(unsigned int id, unsigned int csi_phy_int_mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_mask = csi_phy_int_mask;
}

void HalCsiMac_PhyIntForce(unsigned int id, unsigned int csi_phy_int_force)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_force = csi_phy_int_force;
}

void HalCsiMac_PhyIntClear(unsigned int id, unsigned int csi_phy_int_clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_clr = csi_phy_int_clear;
    pcsi_handle->reg_phy_int_clr = 0;
    pcsi_handle->reg_phy_int_mask &= ~csi_phy_int_clear;
}

void HalCsiMac_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ckg_csi_mac = ((csi_mac_div & 0xF) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ckg_csi_mac_lptx = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    g_ptCSI[id]->reg_ckg_ns = csi_mac_gate & 1 | (csi_mac_inv & CSI_CLK_POLARITY_LOW_ACTIVE) << 1 | (csi_mac_div & 7) << 2;
}

void HalCsiMac_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_dt_en = csi_dt_en;
    pcsi_handle->reg_dt_en_1 = csi_dt_en_1;
    pcsi_handle->reg_dt_en_2 = csi_dt_en_2;
}

void HalCsiMac_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_sw_rst = csi_on_off;
}

void HalCsiMac_MacEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_en = csi_on_off;
}

void HalCsiMac_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_dont_care_dt = csi_on_off;
}

void HalCsiMac_SOT_EOT_Sel(unsigned int id, unsigned int csi_raw_l_sot_sel, unsigned int csi_sot_sel, unsigned int csi_eot_sel)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_raw_l_sot_sel = csi_raw_l_sot_sel;
    pcsi_handle->reg_sot_sel = csi_sot_sel;
    pcsi_handle->reg_eot_sel = csi_eot_sel;
}

void HalCsiMac_ReportFrameNum(unsigned int id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rpt_fnum_cond = csi_rpt_frm_num;
}

void HalCsiMac_ReportLineNum(unsigned int id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rpt_lnum_cond = csi_rpt_line_num;
}

unsigned int HalCsiMac_FSMIntMaskGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_handle->reg_data_lane0_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_handle->reg_data_lane1_fsm_sts_int_mask;
    default:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_mask;
    }
}

unsigned int HalCsiMac_FSMIntSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_handle->reg_data_lane0_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_handle->reg_data_lane1_fsm_sts_int_src;
    default:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_src;
    }
}

unsigned int HalCsiMac_FSMIntRawSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_handle->reg_data_lane0_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_handle->reg_data_lane1_fsm_sts_int_raw_src;
    default:
        return pcsi_handle->reg_clk_lane_fsm_sts_int_raw_src;
    }
}

void HalCsiMac_FSMIntMask(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_handle->reg_clk_lane_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_handle->reg_data_lane0_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_handle->reg_data_lane1_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    default:
        break;
    }
}

void HalCsiMac_FSMIntForce(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_force)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_handle->reg_clk_lane_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_handle->reg_data_lane0_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_handle->reg_data_lane1_fsm_sts_int_force = csi_fsm_int_force;
        break;
    default:
        break;
    }
}

void HalCsiMac_FSMIntClear(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_handle->reg_clk_lane_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_handle->reg_clk_lane_fsm_sts_int_clr = 0;
        pcsi_handle->reg_clk_lane_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_handle->reg_data_lane0_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_handle->reg_data_lane0_fsm_sts_int_clr = 0;
        pcsi_handle->reg_data_lane0_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_handle->reg_data_lane1_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_handle->reg_data_lane1_fsm_sts_int_clr = 0;
        pcsi_handle->reg_data_lane1_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    default:
        break;
    }
}

void HalCsiMac_UD1_8TO16BitOutputMode(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_8to16_mode = csi_on_off;
}

void HalCsiMac_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    switch (csi_hdr_mode)
    {
    case CSI_HDR_MODE_SONY_290_326:
        pcsi_handle->reg_sony_hdr = csi_on_off;
        if (csi_on_off)
        {
            pcsi_handle->reg_lef_num = 1;
            pcsi_handle->reg_sef0_num = 2;
        }
        else
        {
            pcsi_handle->reg_lef_num = 0;
            pcsi_handle->reg_sef0_num = 0;
        }
    case CSI_HDR_MODE_EMBEDDED_RAW8:
        pcsi_handle->reg_raw8_ed = csi_on_off;
        pcsi_handle->reg_lef_num = 0;
        pcsi_handle->reg_sef0_num = 0;
        break;
    case CSI_HDR_MODE_EMBEDDED_RAW10:
        pcsi_handle->reg_raw10_ed = csi_on_off;
        pcsi_handle->reg_lef_num = 0;
        pcsi_handle->reg_sef0_num = 0;
        break;
    case CSI_HDR_MODE_EMBEDDED_RAW12:
        pcsi_handle->reg_raw12_ed = csi_on_off;
        pcsi_handle->reg_lef_num = 0;
        pcsi_handle->reg_sef0_num = 0;
        break;
    default:
        break;
    }
}

unsigned int HalCsiMac_GetRptIntStatus(unsigned int id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_mac_rpt_int_src;
}

void HalCsiMac_MaskRptInt(unsigned int id, unsigned int mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMac_ClearRptInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_rpt_int_clr |= clear;
    pcsi_handle->reg_mac_rpt_int_clr = 0;
    pcsi_handle->reg_mac_rpt_int_mask &= ~clear;
}

unsigned int HalCsiMac_GetErrorIntStatus(unsigned int id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_mac_err_int_src;
}

void HalCsiMac_MaskErrorInt(unsigned int id, unsigned int mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_mask |= mask;
}

unsigned int HalCsiMac_ErrIntMaskGet(unsigned int id)
{
    return 0;
}

unsigned int HalCsiMac_ErrIntMaskSet(unsigned int id, unsigned int mask)
{
    return 0;
}

void HalCsiMac_ForceErrorInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_force |= clear;
}

void HalCsiMac_ClearErrorInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_clr |= clear;
    pcsi_handle->reg_mac_err_int_clr = 0;
    pcsi_handle->reg_mac_err_int_mask &= ~clear;
}

void HalCsiAna_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pcsi_ana_handle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pcsi_ana_handle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAna_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
    pcsi_ana_handle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
    pcsi_ana_handle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
}

void HalCsiAna_DmuxClear(unsigned int id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dmux_clear = csi_dmux_clear;
    pcsi_ana_handle->reg_dmux_clear_en = csi_dmux_clear_en;
}

void HalCsiAna_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptDPHYAna[id]->reg_ana_sw_rstz = csi_on_off;
}

void HalCsiAna_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAna_ClockDivide4Dot5XEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_clk4p5_diven = csi_on_off;
}

void HalCsiAna_LPTX_VREG_TSET_EN(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_ldo_tst = csi_on_off;
}

void HalCsiAna_LPTX_VREG_select(unsigned int id, unsigned int csi_lptx_vreg_sel)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ldo_vset = csi_lptx_vreg_sel;
}

void HalCsiAna_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAna_Sw_LPCD_Enable(unsigned int id, unsigned int csi_sw_lpcd_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_sw_lpcd = csi_sw_lpcd_en;
}

void HalCsiAna_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAna_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_dphy = csi_on_off;
}

void HalCsiAna_HsrxPreTest(unsigned int id, unsigned int csi_hx_pre_test)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_hsrx_pre_test = csi_hx_pre_test;
}

void HalCsiAna_HSRXClockSkew(unsigned int id, CSI_ONOFF_e csi_on_off, unsigned int csi_rxclk_dly)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_rxclk_dly = csi_rxclk_dly;
    pcsi_ana_handle->reg_rxclk_skewen = csi_on_off;
}

void HalCsiAna_LprefTest(unsigned int id, unsigned int csi_lpref_test)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_lpref_test = csi_lpref_test;
}

void HalCsiAna_TrimBit(unsigned int id, unsigned int csi_trim_bit)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_trim_rterm = csi_trim_bit;
}

void HalCsiAna_UlpsSetting(unsigned int id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dis_cd_ulps = csi_dis_cd_ulps;
    pcsi_ana_handle->reg_sw_ulps = csi_sw_ulps;
    pcsi_ana_handle->reg_en_ulps = csi_en_ulps;
    pcsi_ana_handle->reg_en_pd_ib_dphy_ulps = csi_en_pd_ib_dphy_ulps;
}

void HalCsiAna_ClockLaneSetting(unsigned int id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, unsigned int csi_pd_dphy_delay, unsigned int csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_sw_dphy_cken = csi_sw_dphy_cken;
    pcsi_ana_handle->reg_en_sw_dphy_cken = csi_sw_en_sw_dphy_cken;
    pcsi_ana_handle->reg_sw_clklane_en = csi_sw_clklane_en;
    pcsi_ana_handle->reg_pd_dphy_delay = csi_pd_dphy_delay;
    pcsi_ana_handle->reg_en_sw_clklane_en = csi_en_sw_clklane_en;
}

void HalCsiAna_SetLP_TXp(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_lptx_dinp0 = csi_lptx_dinp;
        pcsi_ana_handle->reg_en_sw_lptx_dinp0 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_lptx_dinp1 = csi_lptx_dinp;
        pcsi_ana_handle->reg_en_sw_lptx_dinp1 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_lptx_dinp2 = csi_lptx_dinp;
        pcsi_ana_handle->reg_en_sw_lptx_dinp2 = csi_en_sw_lptx_dinp;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetLP_TXn(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_lptx_dinn0 = csi_lptx_dinn;
        pcsi_ana_handle->reg_en_sw_lptx_dinn0 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_lptx_dinn1 = csi_lptx_dinn;
        pcsi_ana_handle->reg_en_sw_lptx_dinn1 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_lptx_dinn2 = csi_lptx_dinn;
        pcsi_ana_handle->reg_en_sw_lptx_dinn2 = csi_en_sw_lptx_dinn;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetLP_TXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_lptx_en0 = csi_lptx_en;
        pcsi_ana_handle->reg_en_sw_lptx_en0 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_lptx_en1 = csi_lptx_en;
        pcsi_ana_handle->reg_en_sw_lptx_en1 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_lptx_en2 = csi_lptx_en;
        pcsi_ana_handle->reg_en_sw_lptx_en2 = csi_sw_lptx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_lprx_en0 = csi_lprx_en;
        pcsi_ana_handle->reg_en_sw_lprx_en0 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_lprx_en1 = csi_lprx_en;
        pcsi_ana_handle->reg_en_sw_lprx_en1 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_lprx_en2 = csi_lprx_en;
        pcsi_ana_handle->reg_en_sw_lprx_en2 = csi_sw_lprx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetOutconf(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_outconf_ch0_bit = csi_outconf_ch;
        pcsi_ana_handle->reg_en_sw_outconf_ch0_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_outconf_ch1_bit = csi_outconf_ch;
        pcsi_ana_handle->reg_en_sw_outconf_ch1_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_outconf_ch2_bit = csi_outconf_ch;
        pcsi_ana_handle->reg_en_sw_outconf_ch2_bit = csi_en_sw_outconf;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetHsTxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_dati_dphy_ch0_bit = csi_dati_dphy;
        pcsi_ana_handle->reg_en_sw_dati_dphy_ch0_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_dati_dphy_ch1_bit = csi_dati_dphy;
        pcsi_ana_handle->reg_en_sw_dati_dphy_ch1_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_dati_dphy_ch2_bit = csi_dati_dphy;
        pcsi_ana_handle->reg_en_sw_dati_dphy_ch2_bit = csi_en_sw_dati_dphy;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_ds_pol_ch0 = csi_ds_pol;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_ds_pol_ch1 = csi_ds_pol;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_ds_pol_ch2 = csi_ds_pol;
        break;
    default:
        break;
    }
}

void HalCsiAna_TestModeEnable(unsigned int id, unsigned char uEnable)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    if (uEnable)
        pcsi_ana_handle->reg_dummy0 = 0x4000;
    else
        pcsi_ana_handle->reg_dummy0 = 0x0;
}

void HalCsiAna_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_en_sw_ch0_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana_handle->reg_sw_ch0_lanesel = csi_sw_ch_lanesel;
        pcsi_ana_handle->reg_ch0_dat_sel = csi_ch_dat_sel;
        pcsi_ana_handle->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_en_sw_ch1_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana_handle->reg_sw_ch1_lanesel = csi_sw_ch_lanesel;
        pcsi_ana_handle->reg_ch1_dat_sel = csi_ch_dat_sel;
        pcsi_ana_handle->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_en_sw_ch2_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana_handle->reg_sw_ch2_lanesel = csi_sw_ch_lanesel;
        pcsi_ana_handle->reg_ch2_dat_sel = csi_ch_dat_sel;
        pcsi_ana_handle->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    default:
        break;
    }
}

void HalCsiAna_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_ds_pol_ch0 = csi_sw_hsrx_en;
        pcsi_ana_handle->reg_en_sw_hsrx_en_ch0 = csi_en_sw_hsrx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana_handle->reg_sw_hsrx_en_ch1 = csi_sw_hsrx_en;
        pcsi_ana_handle->reg_en_sw_hsrx_en_ch1 = csi_en_sw_hsrx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana_handle->reg_sw_hsrx_en_ch2 = csi_sw_hsrx_en;
        pcsi_ana_handle->reg_en_sw_hsrx_en_ch2 = csi_en_sw_hsrx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns;
    pcsi_ana_handle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns;
}

void HalCsiAna_SkewDelay(unsigned int id, CSI_DATA_LANE_e csi_data_lane, unsigned int csi_skew_dly, CSI_ONOFF_e csi_skew_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_lane)
    {
    case CSI_DATA_LANE_0:
        pcsi_ana_handle->reg_d0_skew_dly = csi_skew_dly;
        pcsi_ana_handle->reg_d0_skew_en = csi_skew_en;
        break;
    case CSI_DATA_LANE_1:
        pcsi_ana_handle->reg_d1_skew_dly = csi_skew_dly;
        pcsi_ana_handle->reg_d1_skew_en = csi_skew_en;
        break;
    default:
        break;
    }
}

void HalCsiAna_HSRXSetting(unsigned int id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_auto_skip_en = csi_auto_skip_en;
    pcsi_ana_handle->reg_ofs_add = csi_ofs_add;
}

void HalCsiAna_SpacedOneHotDecodeErrorClear(unsigned int id, CSI_ONOFF_e csi_osh_decode_err_clr)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_osh_decode_err_clr = csi_osh_decode_err_clr;
}

void HalCsiAna_LpBistSetting(unsigned int id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, unsigned int csi_lp_bist_sw_pat)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dphy_lp_bist_mode = csi_lp_bist_mode;
    pcsi_ana_handle->reg_dphy_lp_bist_en = csi_lp_bist_en;
    pcsi_ana_handle->reg_dphy_lp_bist_sw_pat = csi_lp_bist_sw_pat;
}

void HalCsiDig_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz)
{
    g_ptDPHYdig[id]->reg_dig_sw_rstz = csi_sw_rstz;
}

void HalCsiDig_Enable8b9bDecode(unsigned int id, CSI_ONOFF_e csi_en_8b9b_decode)
{
    g_ptDPHYdig[id]->reg_en_8b9b_decode = csi_en_8b9b_decode;
}

void HalCsiDig_HsDataParallelToSerialMsb_LsbSwap(unsigned int id, CSI_ONOFF_e csi_hs_ml_swap)
{
    g_ptDPHYdig[id]->reg_hs_ml_swap = csi_hs_ml_swap;
}

void HalCsiDig_HsRxDelayForRetiming(unsigned int id, unsigned int csi_hs_rx_dly)
{
    g_ptDPHYdig[id]->reg_csi_hs_rx_dly = csi_hs_rx_dly;
}

void HalCsiDig_ClearDataLaneSyncSkew(unsigned int id, CSI_ONOFF_e csi_clr_sync_skew)
{
    g_ptDPHYdig[id]->reg_clr_sync_skew = csi_clr_sync_skew;
}

void HalCsiDig_EnableSyncPatternWith1BitError(unsigned int id, CSI_ONOFF_e csi_en_err_sot_hs)
{
    g_ptDPHYdig[id]->reg_en_err_sot_hs = csi_en_err_sot_hs;
}

void HalCsiDig_LpRxDelayForRetiming(unsigned int id, unsigned int csi_lp_rx_dly)
{
    g_ptDPHYdig[id]->reg_csi_lp_rx_dly = csi_lp_rx_dly;
}

void HalCsiDig_EnableEscapeMode(unsigned int id, CSI_ONOFF_e csi_esc_en)
{
    g_ptDPHYdig[id]->reg_esc_en = csi_esc_en;
}

void HalCsiDig_ClearSkewOverFlag(unsigned int id, CSI_ONOFF_e csi_clear)
{
    g_ptDPHYdig[id]->reg_clr_dly_over = csi_clear;
}

void HalCsiDig_SampleSkewIndexOnce(unsigned int id, CSI_ONOFF_e csi_sample_skew)
{
    g_ptDPHYdig[id]->reg_sample_skew = csi_sample_skew;
}

void HalCsiDig_EnableReportRuntimeSkewIndex(unsigned int id, CSI_ONOFF_e csi_runtime_skew)
{
    g_ptDPHYdig[id]->reg_en_runtime_skew = csi_runtime_skew;
}

void HalCsiDig_EnableDataChannelDeskew(unsigned int id, CSI_ONOFF_e csi_en_data_ch)
{
    g_ptDPHYdig[id]->reg_en_deskew = csi_en_data_ch;
}

void HalClkGen_SelectMacLptxFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv)
{
    g_ptClkGen->reg_ckg_mac_lptx = gate & 1 | (inv & 1) << 1 | (freq & 7) << 2;
}

void HalClkGen_SelectMacFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv)
{
    g_ptClkGen->reg_ckg_csi_mac = gate & 1 | (inv & 1) << 1 | (freq & 7) << 2;
}

void HalClkGen_SelectNsFreq(unsigned int id, unsigned int freq, unsigned int gate, unsigned int inv)
{
    g_ptClkGen->reg_ckg_ns = gate & 1 | (inv & 1) << 1 | (freq & 3) << 2;
}

void HalCsiMac4Lane_ECCOff(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_ecc_off = csi_on_off;
}

void HalCsiMac4Lane_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];
    unsigned int csi_hal_data_lane;

    switch (csi_data_lane)
    {
    case CSI_DATA_LANE_1:
        csi_hal_data_lane = 0x2;
        break;
    case CSI_DATA_LANE_2:
        csi_hal_data_lane = 0x4;
        break;
    case CSI_DATA_LANE_3:
        csi_hal_data_lane = 0x8;
        break;
    case CSI_DATA_LANE_0:
    default:
        csi_hal_data_lane = 0x1;
        break;
    }

    if (csi_on_off)
        pcsi_mac4lane_handle->reg_lane_en |= csi_hal_data_lane;
    else
        pcsi_mac4lane_handle->reg_lane_en &= ~csi_hal_data_lane;
}

void HalCsiMac4Lane_RemoveErroneousSOT(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_rm_err_sot = csi_on_off;
}

void HalCsiMac4Lane_MACFuncMode(unsigned int id, CSI_MAC_FUNC_MODE_e csi_func_mode)
{
    g_ptCSI4Lane[id]->reg_fun_md = csi_func_mode;
}

void HalCsiMac4Lane_VirtualChannelEnable(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];
    unsigned int csi_hal_vc;

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_1:
        csi_hal_vc = 0x2;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        csi_hal_vc = 0x4;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        csi_hal_vc = 0x8;
        break;
    case CSI_VIRTUAL_CHANNEL_0:
    default:
        csi_hal_vc = 0x1;
        break;
    }

    if (csi_on_off)
        pcsi_mac4lane_handle->reg_vc_en |= csi_hal_vc;
    else
        pcsi_mac4lane_handle->reg_vc_en &= ~csi_hal_vc;
}

void HalCsiMac4Lane_RemoveErroneousFS(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_rm_err_fs = csi_on_off;
}

void HalCsiMac4Lane_YUV422_8bitOutMode(unsigned int id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode)
{
    g_ptCSI4Lane[id]->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMac4Lane_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_0:
        pcsi_mac4lane_handle->reg_vc0_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_1:
        pcsi_mac4lane_handle->reg_vc1_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        pcsi_mac4lane_handle->reg_vc2_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        pcsi_mac4lane_handle->reg_vc3_hs_mode = csi_vc_ch_hsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMac4Lane_VirtualChannelVsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_vc)
    {
    case CSI_VIRTUAL_CHANNEL_0:
        pcsi_mac4lane_handle->reg_vc0_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_1:
        pcsi_mac4lane_handle->reg_vc1_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_2:
        pcsi_mac4lane_handle->reg_vc2_vs_mode = csi_vc_ch_vsync_mode;
        break;
    case CSI_VIRTUAL_CHANNEL_3:
        pcsi_mac4lane_handle->reg_vc3_vs_mode = csi_vc_ch_vsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMac4Lane_DebugEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_debug_en = csi_on_off;
}

unsigned int HalCsiMac4Lane_PhyIntMaskGet(unsigned int id, unsigned int csi_lane2_3)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3)
        return pcsi_mac4lane_handle->reg_phy_int_mask1;
    else
        return pcsi_mac4lane_handle->reg_phy_int_mask;
}

void HalCsiMac4Lane_PhyIntMask(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_mask)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3)
        pcsi_mac4lane_handle->reg_phy_int_mask1 = csi_phy_int_mask;
    else
        pcsi_mac4lane_handle->reg_phy_int_mask = csi_phy_int_mask;
}

void HalCsiMac4Lane_PhyIntForce(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_force)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3)
        pcsi_mac4lane_handle->reg_phy_int_force1 = csi_phy_int_force;
    else
        pcsi_mac4lane_handle->reg_phy_int_force = csi_phy_int_force;
}

void HalCsiMac4Lane_PhyIntClear(unsigned int id, unsigned int csi_lane2_3, unsigned int csi_phy_int_clear)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3)
    {
        pcsi_mac4lane_handle->reg_phy_int_clr1 = csi_phy_int_clear;
        pcsi_mac4lane_handle->reg_phy_int_clr1 = 0;
        pcsi_mac4lane_handle->reg_phy_int_mask1 &= ~csi_phy_int_clear;
    }
    else
    {
        pcsi_mac4lane_handle->reg_phy_int_clr = csi_phy_int_clear;
        pcsi_mac4lane_handle->reg_phy_int_clr = 0;
        pcsi_mac4lane_handle->reg_phy_int_mask &= ~csi_phy_int_clear;
    }
}

void HalCsiMac4Lane_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ckg_csi_mac = ((csi_mac_div & 0xF) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4Lane_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ckg_csi_mac_lptx = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4Lane_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    g_ptCSI4Lane[id]->reg_ckg_ns = csi_mac_gate & 1 | (csi_mac_inv & CSI_CLK_POLARITY_LOW_ACTIVE) << 1 | (csi_mac_div & 7) << 2;
}

void HalCsiMac4Lane_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_dt_en = csi_dt_en;
    pcsi_mac4lane_handle->reg_dt_en_1 = csi_dt_en_1;
    pcsi_mac4lane_handle->reg_dt_en_2 = csi_dt_en_2;
}

void HalCsiMac4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_sw_rst = csi_on_off;
}

void HalCsiMac4Lane_MacEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_mac_en = csi_on_off;
}

void HalCsiMac4Lane_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_dont_care_dt = csi_on_off;
}

void HalCsiMac4Lane_SOT_EOT_Sel(unsigned int id, unsigned int csi_raw_l_sot_sel, unsigned int csi_sot_sel, unsigned int csi_eot_sel)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_raw_l_sot_sel = csi_raw_l_sot_sel;
    pcsi_mac4lane_handle->reg_sot_sel = csi_sot_sel;
    pcsi_mac4lane_handle->reg_eot_sel = csi_eot_sel;
}

void HalCsiMac4Lane_ReportFrameNum(unsigned int id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num)
{
    g_ptCSI4Lane[id]->reg_rpt_fnum_cond = csi_rpt_frm_num;
}

void HalCsiMac4Lane_ReportLineNum(unsigned int id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num)
{
    g_ptCSI4Lane[id]->reg_rpt_lnum_cond = csi_rpt_line_num;
}

unsigned int HalCsiMac4Lane_FSMIntMaskGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA2:
        return pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_mask;
    case CSI_FSM_LANE_TYPE_DATA3:
        return pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_mask;
    default:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_mask;
    }
}

unsigned int HalCsiMac4Lane_FSMIntSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA2:
        return pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_src;
    case CSI_FSM_LANE_TYPE_DATA3:
        return pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_src;
    default:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_src;
    }
}

unsigned int HalCsiMac4Lane_FSMIntRawSrcGet(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA0:
        return pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA1:
        return pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA2:
        return pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_raw_src;
    case CSI_FSM_LANE_TYPE_DATA3:
        return pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_raw_src;
    default:
        return pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_raw_src;
    }
}

void HalCsiMac4Lane_FSMIntMask(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_mask)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA2:
        pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    case CSI_FSM_LANE_TYPE_DATA3:
        pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_mask = csi_fsm_int_mask;
        break;
    default:
        break;
    }
}

void HalCsiMac4Lane_FSMIntForce(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_force)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA2:
        pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_force = csi_fsm_int_force;
        break;
    case CSI_FSM_LANE_TYPE_DATA3:
        pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_force = csi_fsm_int_force;
        break;
    default:
        break;
    }
}

void HalCsiMac4Lane_FSMIntClear(unsigned int id, CSI_FSM_LANE_TYPE_e csi_lane_type, unsigned int csi_fsm_int_clear)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_lane_type)
    {
    case CSI_FSM_LANE_TYPE_CLK:
        pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_clr = 0;
        pcsi_mac4lane_handle->reg_clk_lane_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA0:
        pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_clr = 0;
        pcsi_mac4lane_handle->reg_data_lane0_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA1:
        pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_clr = 0;
        pcsi_mac4lane_handle->reg_data_lane1_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA2:
        pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_clr = 0;
        pcsi_mac4lane_handle->reg_data_lane2_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    case CSI_FSM_LANE_TYPE_DATA3:
        pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_clr = csi_fsm_int_clear;
        pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_clr = 0;
        pcsi_mac4lane_handle->reg_data_lane3_fsm_sts_int_mask &= ~csi_fsm_int_clear;
        break;
    default:
        break;
    }
}

void HalCsiMac4Lane_UD1_8TO16BitOutputMode(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptCSI4Lane[id]->reg_8to16_mode = csi_on_off;
}

void HalCsiMac4Lane_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    switch (csi_hdr_mode)
    {
    case CSI_HDR_MODE_SONY_290_326:
        pcsi_mac4lane_handle->reg_sony_hdr = csi_on_off;
        if (csi_on_off)
        {
            pcsi_mac4lane_handle->reg_lef_num = 1;
            pcsi_mac4lane_handle->reg_sef0_num = 2;
        }
        else
        {
            pcsi_mac4lane_handle->reg_lef_num = 0;
            pcsi_mac4lane_handle->reg_sef0_num = 0;
        }
        break;
    case CSI_HDR_MODE_EMBEDDED_RAW8:
        pcsi_mac4lane_handle->reg_raw8_ed = csi_on_off;
        pcsi_mac4lane_handle->reg_lef_num = 0;
        pcsi_mac4lane_handle->reg_sef0_num = 0;
        break;
    case CSI_HDR_MODE_EMBEDDED_RAW10:
        pcsi_mac4lane_handle->reg_raw10_ed = csi_on_off;
        pcsi_mac4lane_handle->reg_lef_num = 0;
        pcsi_mac4lane_handle->reg_sef0_num = 0;
        break;
    case CSI_HDR_MODE_EMBEDDED_RAW12:
        pcsi_mac4lane_handle->reg_raw12_ed = csi_on_off;
        pcsi_mac4lane_handle->reg_lef_num = 0;
        pcsi_mac4lane_handle->reg_sef0_num = 0;
        break;
    default:
        break;
    }
}

unsigned int HalCsiMac4Lane_GetRptIntStatus(unsigned int id)
{
    return g_ptCSI4Lane[id]->reg_mac_rpt_int_src;
}

void HalCsiMac4Lane_MaskRptInt(unsigned int id, unsigned int mask)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMac4Lane_ClearRptInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_rpt_int_clr |= clear;
    pcsi_mac4lane_handle->reg_mac_rpt_int_clr = 0;
    pcsi_mac4lane_handle->reg_mac_rpt_int_mask &= ~clear;
}

unsigned int HalCsiMac4Lane_GetErrorIntStatus(unsigned int id)
{
    return g_ptCSI4Lane[id]->reg_mac_err_int_src;
}

void HalCsiMac4Lane_MaskErrorInt(unsigned int id, unsigned int mask)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_mask |= mask;
}

void HalCsiMac4Lane_ErrIntMaskSet(unsigned int id, unsigned int mask)
{
    g_ptCSI4Lane[id]->reg_mac_err_int_mask = mask;
}

unsigned int HalCsiMac4Lane_ErrIntMaskGet(unsigned int id)
{
    return g_ptCSI4Lane[id]->reg_mac_err_int_mask;
}

void HalCsiMac4Lane_ForceErrorInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_force |= clear;
}

void HalCsiMac4Lane_ClearErrorInt(unsigned int id, unsigned int clear)
{
    volatile CSImac_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_clr |= clear;
    pcsi_mac4lane_handle->reg_mac_err_int_clr = 0;
    pcsi_mac4lane_handle->reg_mac_err_int_mask &= ~clear;
}

void HalCsiAna4Lane_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pcsi_ana4lane_handle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pcsi_ana4lane_handle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAna4Lane_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1, unsigned int csi_ckg_rx_lp_d2, unsigned int csi_ckg_rx_lp_d3)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d2 = csi_ckg_rx_lp_d2 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d3 = csi_ckg_rx_lp_d3 << 2;
}

void HalCsiAna4Lane_DmuxClear(unsigned int id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_dmux_clear = csi_dmux_clear;
    pcsi_ana4lane_handle->reg_dmux_clear_en = csi_dmux_clear_en;
}

void HalCsiAna4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptDPHYAna4Lane[id]->reg_ana_sw_rstz = csi_on_off;
}

void HalCsiAna4Lane_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptDPHYAna4Lane[id]->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAna4Lane_ClockDivide4Dot5XEnable(unsigned int id, CSI_ONOFF_e csi_on_off)
{
}

void HalCsiAna4Lane_LPTX_VREG_TSET_EN(unsigned int id, CSI_ONOFF_e csi_on_off)
{
}

void HalCsiAna4Lane_LPTX_VREG_select(unsigned int id, unsigned int csi_lptx_vreg_sel)
{
}

void HalCsiAna4Lane_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg)
{
    g_ptDPHYAna4Lane[id]->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAna4Lane_Sw_LPCD_Enable(unsigned int id, unsigned int csi_sw_lpcd_en)
{
    g_ptDPHYAna4Lane[id]->reg_en_sw_lpcd = csi_sw_lpcd_en;
}

void HalCsiAna4Lane_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptDPHYAna4Lane[id]->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAna4Lane_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off)
{
    g_ptDPHYAna4Lane[id]->reg_pd_dphy = csi_on_off;
}

void HalCsiAna4Lane_HsrxPreTest(unsigned int id, unsigned int csi_hx_pre_test)
{
}

void HalCsiAna4Lane_HSRXClockSkew(unsigned int id, CSI_ONOFF_e csi_on_off, unsigned int csi_rxclk_dly)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_rxclk_dly = csi_rxclk_dly;
    pcsi_ana4lane_handle->reg_rxclk_skewen = csi_on_off;
}

void HalCsiAna4Lane_LprefTest(unsigned int id, unsigned int csi_lpref_test)
{
    g_ptDPHYAna4Lane[id]->reg_lpref_test = csi_lpref_test;
}

void HalCsiAna4Lane_TrimBit(unsigned int id, unsigned int csi_trim_bit)
{
}

void HalCsiAna4Lane_UlpsSetting(unsigned int id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[0];

    pcsi_ana4lane_handle->reg_dis_cd_ulps = csi_dis_cd_ulps;
    pcsi_ana4lane_handle->reg_sw_ulps = csi_sw_ulps;
    pcsi_ana4lane_handle->reg_en_ulps = csi_en_ulps;
    pcsi_ana4lane_handle->reg_en_pd_ib_dphy_ulps = csi_en_pd_ib_dphy_ulps;
}

void HalCsiAna4Lane_ClockLaneSetting(unsigned int id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, unsigned int csi_pd_dphy_delay, unsigned int csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_sw_dphy_cken = csi_sw_dphy_cken;
    pcsi_ana4lane_handle->reg_en_sw_dphy_cken = csi_sw_en_sw_dphy_cken;
    pcsi_ana4lane_handle->reg_sw_clklane_en = csi_sw_clklane_en;
    pcsi_ana4lane_handle->reg_pd_dphy_delay = csi_pd_dphy_delay;
    pcsi_ana4lane_handle->reg_en_sw_clklane_en = csi_en_sw_clklane_en;
}

void HalCsiAna4Lane_SetLP_TXp(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_lptx_dinp0 = csi_lptx_dinp;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinp0 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_lptx_dinp1 = csi_lptx_dinp;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinp1 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_lptx_dinp2 = csi_lptx_dinp;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinp2 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_lptx_dinp3 = csi_lptx_dinp;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinp3 = csi_en_sw_lptx_dinp;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_lptx_dinp4 = csi_lptx_dinp;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinp4 = csi_en_sw_lptx_dinp;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetLP_TXn(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_lptx_dinn0 = csi_lptx_dinn;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinn0 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_lptx_dinn1 = csi_lptx_dinn;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinn1 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_lptx_dinn2 = csi_lptx_dinn;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinn2 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_lptx_dinn3 = csi_lptx_dinn;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinn3 = csi_en_sw_lptx_dinn;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_lptx_dinn4 = csi_lptx_dinn;
        pcsi_ana4lane_handle->reg_en_sw_lptx_dinn4 = csi_en_sw_lptx_dinn;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetLP_TXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_lptx_en0 = csi_lptx_en;
        pcsi_ana4lane_handle->reg_en_sw_lptx_en0 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_lptx_en1 = csi_lptx_en;
        pcsi_ana4lane_handle->reg_en_sw_lptx_en1 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_lptx_en2 = csi_lptx_en;
        pcsi_ana4lane_handle->reg_en_sw_lptx_en2 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_lptx_en3 = csi_lptx_en;
        pcsi_ana4lane_handle->reg_en_sw_lptx_en3 = csi_sw_lptx_en;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_lptx_en4 = csi_lptx_en;
        pcsi_ana4lane_handle->reg_en_sw_lptx_en4 = csi_sw_lptx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_lprx_en0 = csi_lprx_en;
        pcsi_ana4lane_handle->reg_en_sw_lprx_en0 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_lprx_en1 = csi_lprx_en;
        pcsi_ana4lane_handle->reg_en_sw_lprx_en1 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_lprx_en2 = csi_lprx_en;
        pcsi_ana4lane_handle->reg_en_sw_lprx_en2 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_lprx_en3 = csi_lprx_en;
        pcsi_ana4lane_handle->reg_en_sw_lprx_en3 = csi_sw_lprx_en;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_lprx_en4 = csi_lprx_en;
        pcsi_ana4lane_handle->reg_en_sw_lprx_en4 = csi_sw_lprx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetOutconf(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_outconf_ch0_bit = csi_outconf_ch;
        pcsi_ana4lane_handle->reg_en_sw_outconf_ch0_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_outconf_ch1_bit = csi_outconf_ch;
        pcsi_ana4lane_handle->reg_en_sw_outconf_ch1_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_outconf_ch2_bit = csi_outconf_ch;
        pcsi_ana4lane_handle->reg_en_sw_outconf_ch2_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_outconf_ch3_bit = csi_outconf_ch;
        pcsi_ana4lane_handle->reg_en_sw_outconf_ch3_bit = csi_en_sw_outconf;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_outconf_ch4_bit = csi_outconf_ch;
        pcsi_ana4lane_handle->reg_en_sw_outconf_ch4_bit = csi_en_sw_outconf;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetHsTxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, unsigned int csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_dati_dphy_ch0_bit = csi_dati_dphy;
        pcsi_ana4lane_handle->reg_en_sw_dati_dphy_ch0_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_dati_dphy_ch1_bit = csi_dati_dphy;
        pcsi_ana4lane_handle->reg_en_sw_dati_dphy_ch1_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_dati_dphy_ch2_bit = csi_dati_dphy;
        pcsi_ana4lane_handle->reg_en_sw_dati_dphy_ch2_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_dati_dphy_ch3_bit = csi_dati_dphy;
        pcsi_ana4lane_handle->reg_en_sw_dati_dphy_ch3_bit = csi_en_sw_dati_dphy;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_dati_dphy_ch4_bit = csi_dati_dphy;
        pcsi_ana4lane_handle->reg_en_sw_dati_dphy_ch4_bit = csi_en_sw_dati_dphy;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_sw_hsrx_en_ch0 = csi_hsrx_en;
        pcsi_ana4lane_handle->reg_en_sw_hsrx_en_ch0 = csi_sw_hsrx_en;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_sw_hsrx_en_ch1 = csi_hsrx_en;
        pcsi_ana4lane_handle->reg_en_sw_hsrx_en_ch1 = csi_sw_hsrx_en;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_sw_hsrx_en_ch2 = csi_hsrx_en;
        pcsi_ana4lane_handle->reg_en_sw_hsrx_en_ch2 = csi_sw_hsrx_en;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_sw_hsrx_en_ch3 = csi_hsrx_en;
        pcsi_ana4lane_handle->reg_en_sw_hsrx_en_ch3 = csi_sw_hsrx_en;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_sw_hsrx_en_ch4 = csi_hsrx_en;
        pcsi_ana4lane_handle->reg_en_sw_hsrx_en_ch4 = csi_sw_hsrx_en;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_ds_pol_ch0 = csi_ds_pol;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_ds_pol_ch1 = csi_ds_pol;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_ds_pol_ch2 = csi_ds_pol;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_ds_pol_ch3 = csi_ds_pol;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_ds_pol_ch4 = csi_ds_pol;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_TestModeEnable(unsigned int id, unsigned char uEnable)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    if (uEnable)
        pcsi_ana4lane_handle->reg_dummy0 = 0x4000;
    else
        pcsi_ana4lane_handle->reg_dummy0 = 0x0;
}

void HalCsiAna4Lane_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana4lane_handle->reg_en_sw_ch0_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_sw_ch0_lanesel = csi_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_ch0_dat_sel = csi_ch_dat_sel;
        pcsi_ana4lane_handle->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_1:
        pcsi_ana4lane_handle->reg_en_sw_ch1_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_sw_ch1_lanesel = csi_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_ch1_dat_sel = csi_ch_dat_sel;
        pcsi_ana4lane_handle->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_2:
        pcsi_ana4lane_handle->reg_en_sw_ch2_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_sw_ch2_lanesel = csi_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_ch2_dat_sel = csi_ch_dat_sel;
        pcsi_ana4lane_handle->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_3:
        pcsi_ana4lane_handle->reg_en_sw_ch3_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_sw_ch3_lanesel = csi_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_ch3_dat_sel = csi_ch_dat_sel;
        pcsi_ana4lane_handle->reg_ch3_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case CSI_CHANNEL_4:
        pcsi_ana4lane_handle->reg_en_sw_ch4_lanesel = csi_en_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_sw_ch4_lanesel = csi_sw_ch_lanesel;
        pcsi_ana4lane_handle->reg_ch4_dat_sel = csi_ch_dat_sel;
        pcsi_ana4lane_handle->reg_ch4_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    default:
        break;
    }
}

void HalCsiAna4Lane_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_csi_rx_clk_skip_ns = 0x13;
    pcsi_ana4lane_handle->reg_csi_rx_data_skip_ns = 0x13;
}

void HalCsiAna4Lane_SkewDelay(unsigned int id, CSI_DATA_LANE_e csi_data_lane, unsigned int csi_skew_dly, CSI_ONOFF_e csi_skew_en)
{
}

void HalCsiAna4Lane_HSRXSetting(unsigned int id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_auto_skip_en = csi_auto_skip_en;
    pcsi_ana4lane_handle->reg_ofs_add = csi_ofs_add;
}

void HalCsiAna4Lane_SpacedOneHotDecodeErrorClear(unsigned int id, CSI_ONOFF_e csi_osh_decode_err_clr)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_osh_decode_err_clr = csi_osh_decode_err_clr;
}

void HalCsiAna4Lane_LpBistSetting(unsigned int id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, unsigned int csi_lp_bist_sw_pat)
{
    volatile DPHYAna_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_dphy_lp_bist_mode = csi_lp_bist_mode;
    pcsi_ana4lane_handle->reg_dphy_lp_bist_en = csi_lp_bist_en;
    pcsi_ana4lane_handle->reg_dphy_lp_bist_sw_pat = csi_lp_bist_sw_pat;
}

void HalCsiDig4Lane_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz)
{
    g_ptDPHYdig4Lane[id]->reg_dig_sw_rstz = csi_sw_rstz;
}

void HalCsiDig4Lane_Enable8b9bDecode(unsigned int id, CSI_ONOFF_e csi_en_8b9b_decode)
{
    g_ptDPHYdig4Lane[id]->reg_en_8b9b_decode = csi_en_8b9b_decode;
}

void HalCsiDig4Lane_HsDataParallelToSerialMsb_LsbSwap(unsigned int id, CSI_ONOFF_e csi_hs_ml_swap)
{
    g_ptDPHYdig4Lane[id]->reg_hs_ml_swap = csi_hs_ml_swap;
}

void HalCsiDig4Lane_HsRxDelayForRetiming(unsigned int id, unsigned int csi_hs_rx_dly)
{
    g_ptDPHYdig4Lane[id]->reg_csi_hs_rx_dly = csi_hs_rx_dly;
}

void HalCsiDig4Lane_ClearDataLaneSyncSkew(unsigned int id, CSI_ONOFF_e csi_clr_sync_skew)
{
    g_ptDPHYdig4Lane[id]->reg_clr_sync_skew = csi_clr_sync_skew;
}

void HalCsiDig4Lane_EnableSyncPatternWith1BitError(unsigned int id, CSI_ONOFF_e csi_en_err_sot_hs)
{
    g_ptDPHYdig4Lane[id]->reg_en_err_sot_hs = csi_en_err_sot_hs;
}

void HalCsiDig4Lane_LpRxDelayForRetiming(unsigned int id, unsigned int csi_lp_rx_dly)
{
    g_ptDPHYdig4Lane[id]->reg_csi_lp_rx_dly = csi_lp_rx_dly;
}

void HalCsiDig4Lane_EnableEscapeMode(unsigned int id, CSI_ONOFF_e csi_esc_en)
{
    g_ptDPHYdig4Lane[id]->reg_esc_en = csi_esc_en;
}

void HalCsiDig4Lane_ClearSkewOverFlag(unsigned int id, CSI_ONOFF_e csi_clear)
{
    g_ptDPHYdig4Lane[id]->reg_clr_dly_over = csi_clear;
}

void HalCsiDig4Lane_SampleSkewIndexOnce(unsigned int id, CSI_ONOFF_e csi_sample_skew)
{
    g_ptDPHYdig4Lane[id]->reg_sample_skew = csi_sample_skew;
}

void HalCsiDig4Lane_EnableReportRuntimeSkewIndex(unsigned int id, CSI_ONOFF_e csi_runtime_skew)
{
    g_ptDPHYdig4Lane[id]->reg_en_runtime_skew = csi_runtime_skew;
}

void HalCsiDig4Lane_EnableDataChannelDeskew(unsigned int id, CSI_ONOFF_e csi_en_data_ch)
{
    g_ptDPHYdig4Lane[id]->reg_en_deskew = csi_en_data_ch;
}

void HalCsiSetLaneNum(unsigned int nSNRPadID, unsigned char nLaneNum)
{
    if (nSNRPadID == 0)
    {
        g_CSILaneSupportNum[0] = nLaneNum;
    }
}

unsigned char HalCsiGetLaneNum(unsigned int nSNRPadID)
{
    if (nSNRPadID == 0)
    {
        return g_CSILaneSupportNum[0];
    }
    return 0;
}

int HalCsiConvertCsiClk(unsigned int nClk, CSI_CLK_e *eClk)
{
    CSI_CLK_e CVar1;

    if (nClk == 0x1e078)
    {
        CVar1 = CSI_CLK_123M;
    }
    else if (nClk < 0x1e079)
    {
        if (nClk == 12000)
        {
            *eClk = CSI_CLK_12M;
            return 0;
        }
        if (nClk != 86000)
        {
            if (nClk == 0)
            {
                *eClk = CSI_CLK_DISABLE;
                return 0;
            }
LAB_000a26f8:
            *eClk = CSI_CLK_DISABLE;
            return -2;
        }
        CVar1 = CSI_CLK_86M;
    }
    else if (nClk == 0x34bc0)
    {
        CVar1 = CSI_CLK_216M;
    }
    else if (nClk == 0x46500)
    {
        CVar1 = CSI_CLK_288M;
    }
    else
    {
        if (nClk != 0x29fe0) goto LAB_000a26f8;
        CVar1 = CSI_CLK_172M;
    }
    *eClk = CVar1;
    return 0;
}

void HalCsiRx22Sel(unsigned char nSel)
{

}

void HalCsiSelRxClk(unsigned char nSel)
{

}

void HalCsi_RegInit(unsigned int id)
{
}

void HalCsi_RegUninit(unsigned int id)
{
}

