#include "cam_os_wrapper.h"
#include "../../../drv/pub/drv_csi.h"
#include "../inc/Mercury6_reg_csi2_mac_2lane.h"
#include "../inc/Mercury6_reg_csi2_mac_4lane.h"
#include "../inc/Mercury6_reg_dphy_ana_2lane.h"
#include "../inc/Mercury6_reg_dphy_ana_4lane.h"
#include "../inc/Mercury6_reg_dphy_dig_2lane.h"
#include "../inc/Mercury6_reg_dphy_dig_4lane.h"
#include "../inc/Mercury6_reg_CLKGEN.h"
#include "../inc/Mercury6_reg_csi2_mipi0.h"
#include "../pub/hal_csi.h"
#include "../../../drv/inc/csi_log.h"

void HalCsiMac_ECCOff(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);
void HalCsiMac_RemoveErroneousSOT(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_MACFuncMode(u32 id, CSI_MAC_FUNC_MODE_e csi_func_mode);
void HalCsiMac_VirtualChannelEnable(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off);
void HalCsiMac_RemoveErroneousFS(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);
void HalCsiMac_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);
void HalCsiMac_VirtualChannelVsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode);
void HalCsiMac_DebugEnable(u32 id, CSI_ONOFF_e csi_on_off);
u32 HalCsiMac_PhyIntMaskGet(u32 id);
void HalCsiMac_PhyIntMask(u32 id, u32 csi_phy_int_mask);
void HalCsiMac_PhyIntForce(u32 id, u32 csi_phy_int_force);
void HalCsiMac_PhyIntClear(u32 id, u32 csi_phy_int_clear);
void HalCsiMac_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);
void HalCsiMac_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_MacEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_SOT_EOT_Sel(u32 id, u32 csi_raw_l_sot_sel, u32 csi_sot_sel, u32 csi_eot_sel);
void HalCsiMac_ReportFrameNum(u32 id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num);
void HalCsiMac_ReportLineNum(u32 id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num);
u32 HalCsiMac_FSMIntMaskGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
u32 HalCsiMac_FSMIntSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
u32 HalCsiMac_FSMIntRawSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
void HalCsiMac_FSMIntMask(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_mask);
void HalCsiMac_FSMIntForce(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_force);
void HalCsiMac_FSMIntClear(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_clear);
void HalCsiMac_UD1_8TO16BitOutputMode(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);
u32 HalCsiMac_GetRptIntStatus(u32 id);
void HalCsiMac_MaskRptInt(u32 id, u32 mask);
void HalCsiMac_ClearRptInt(u32 id, u32 clear);
u32 HalCsiMac_GetErrorIntStatus(u32 id);
void HalCsiMac_MaskErrorInt(u32 id, u32 mask);
u32 HalCsiMac_ErrIntMaskGet(u32 id);
void HalCsiMac_ErrIntMaskSet(u32 id, u32 mask);
void HalCsiMac_ForceErrorInt(u32 id, u32 clear);
void HalCsiMac_ClearErrorInt(u32 id, u32 clear);
void HalCsiAna_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);
void HalCsiAna_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);
void HalCsiAna_DmuxClear(u32 id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en);
void HalCsiAna_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_ClockDivide4Dot5XEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_LPTX_VREG_TSET_EN(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_LPTX_VREG_select(u32 id, u32 csi_lptx_vreg_sel);
void HalCsiAna_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg);
void HalCsiAna_Sw_LPCD_Enable(u32 id, u32 csi_sw_lpcd_en);
void HalCsiAna_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_HsrxPreTest(u32 id, u32 csi_hx_pre_test);
void HalCsiAna_HSRXClockSkew(u32 id, CSI_ONOFF_e csi_on_off, u32 csi_rxclk_dly);
void HalCsiAna_LprefTest(u32 id, u32 csi_lpref_test);
void HalCsiAna_TrimBit(u32 id, u32 csi_trim_bit);
void HalCsiAna_UlpsSetting(u32 id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps);
void HalCsiAna_ClockLaneSetting(u32 id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, u32 csi_pd_dphy_delay, u32 csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en);
void HalCsiAna_SetLP_TXp(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp);
void HalCsiAna_SetLP_TXn(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn);
void HalCsiAna_SetLP_TXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en);
void HalCsiAna_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);
void HalCsiAna_SetOutconf(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf);
void HalCsiAna_SetHsTxData(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy);
void HalCsiAna_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);
void HalCsiAna_TestModeEnable(u32 id, u8 uEnable);
void HalCsiAna_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);
void HalCsiAna_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en);
void HalCsiAna_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);
void HalCsiAna_SkewDelay(u32 id, CSI_DATA_LANE_e csi_data_lane, u32 csi_skew_dly, CSI_ONOFF_e csi_skew_en);
void HalCsiAna_HSRXSetting(u32 id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add);
void HalCsiAna_SpacedOneHotDecodeErrorClear(u32 id, CSI_ONOFF_e csi_osh_decode_err_clr);
void HalCsiAna_LpBistSetting(u32 id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, u32 csi_lp_bist_sw_pat);
void HalCsiDig_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz);
inline void HalCsiDig_Enable8b9bDecode(u32 id, CSI_ONOFF_e csi_en_8b9b_decode);
void HalCsiDig_HsDataParallelToSerialMsb_LsbSwap(u32 id, CSI_ONOFF_e csi_hs_ml_swap);
void HalCsiDig_HsRxDelayForRetiming(u32 id, u32 csi_hs_rx_dly);
void HalCsiDig_ClearDataLaneSyncSkew(u32 id, CSI_ONOFF_e csi_clr_sync_skew);
void HalCsiDig_EnableSyncPatternWith1BitError(u32 id, CSI_ONOFF_e csi_en_err_sot_hs);
void HalCsiDig_LpRxDelayForRetiming(u32 id, u32 csi_lp_rx_dly);
void HalCsiDig_EnableEscapeMode(u32 id, CSI_ONOFF_e csi_esc_en);
void HalCsiDig_ClearSkewOverFlag(u32 id, CSI_ONOFF_e csi_clear);
void HalCsiDig_SampleSkewIndexOnce(u32 id, CSI_ONOFF_e csi_sample_skew);
void HalCsiDig_EnableReportRuntimeSkewIndex(u32 id, CSI_ONOFF_e csi_runtime_skew);
void HalCsiDig_EnableDataChannelDeskew(u32 id, CSI_ONOFF_e csi_en_data_ch);
void HalClkGen_SelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalClkGen_SelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalClkGen_SelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalCsiMac4Lane_ECCOff(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_RemoveErroneousSOT(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_MACFuncMode(u32 id, CSI_MAC_FUNC_MODE_e csi_func_mode);
void HalCsiMac4Lane_VirtualChannelEnable(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_RemoveErroneousFS(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode);
void HalCsiMac4Lane_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);
void HalCsiMac4Lane_VirtualChannelVsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode);
void HalCsiMac4Lane_DebugEnable(u32 id, CSI_ONOFF_e csi_on_off);
u32 HalCsiMac4Lane_PhyIntMaskGet(u32 id, u32 csi_lane2_3);
void HalCsiMac4Lane_PhyIntMask(u32 id, u32 csi_lane2_3, u32 csi_phy_int_mask);
void HalCsiMac4Lane_PhyIntForce(u32 id, u32 csi_lane2_3, u32 csi_phy_int_force);
void HalCsiMac4Lane_PhyIntClear(u32 id, u32 csi_lane2_3, u32 csi_phy_int_clear);
void HalCsiMac4Lane_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac4Lane_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);
void HalCsiMac4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_MacEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_SOT_EOT_Sel(u32 id, u32 csi_raw_l_sot_sel, u32 csi_sot_sel, u32 csi_eot_sel);
void HalCsiMac4Lane_ReportFrameNum(u32 id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num);
void HalCsiMac4Lane_ReportLineNum(u32 id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num);
u32 HalCsiMac4Lane_FSMIntMaskGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
u32 HalCsiMac4Lane_FSMIntSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
u32 HalCsiMac4Lane_FSMIntRawSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type);
void HalCsiMac4Lane_FSMIntMask(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_mask);
void HalCsiMac4Lane_FSMIntForce(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_force);
void HalCsiMac4Lane_FSMIntClear(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_clear);
void HalCsiMac4Lane_UD1_8TO16BitOutputMode(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiMac4Lane_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);
u32 HalCsiMac4Lane_GetRptIntStatus(u32 id);
void HalCsiMac4Lane_MaskRptInt(u32 id, u32 mask);
void HalCsiMac4Lane_ClearRptInt(u32 id, u32 clear);
u32 HalCsiMac4Lane_GetErrorIntStatus(u32 id);
void HalCsiMac4Lane_MaskErrorInt(u32 id, u32 mask);
void HalCsiMac4Lane_ErrIntMaskSet(u32 id, u32 mask);
u32 HalCsiMac4Lane_ErrIntMaskGet(u32 id);
void HalCsiMac4Lane_ForceErrorInt(u32 id, u32 clear);
void HalCsiMac4Lane_ClearErrorInt(u32 id, u32 clear);
void HalCsiAna4Lane_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);
void HalCsiAna4Lane_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);
void HalCsiAna4Lane_DmuxClear(u32 id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en);
void HalCsiAna4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_ClockDivide4Dot5XEnable(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_LPTX_VREG_TSET_EN(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_LPTX_VREG_select(u32 id, u32 csi_lptx_vreg_sel);
void HalCsiAna4Lane_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg);
void HalCsiAna4Lane_Sw_LPCD_Enable(u32 id, u32 csi_sw_lpcd_en);
void HalCsiAna4Lane_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off);
void HalCsiAna4Lane_HsrxPreTest(u32 id, u32 csi_hx_pre_test);
void HalCsiAna4Lane_HSRXClockSkew(u32 id, CSI_ONOFF_e csi_on_off, u32 csi_rxclk_dly);
void HalCsiAna4Lane_LprefTest(u32 id, u32 csi_lpref_test);
void HalCsiAna4Lane_TrimBit(u32 id, u32 csi_trim_bit);
void HalCsiAna4Lane_UlpsSetting(u32 id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps);
void HalCsiAna4Lane_ClockLaneSetting(u32 id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, u32 csi_pd_dphy_delay, u32 csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en);
void HalCsiAna4Lane_SetLP_TXp(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp);
void HalCsiAna4Lane_SetLP_TXn(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn);
void HalCsiAna4Lane_SetLP_TXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en);
void HalCsiAna4Lane_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);
void HalCsiAna4Lane_SetOutconf(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf);
void HalCsiAna4Lane_SetHsTxData(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy);
void HalCsiAna4Lane_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en);
void HalCsiAna4Lane_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);
void HalCsiAna4Lane_TestModeEnable(u32 id, u8 uEnable);
void HalCsiAna4Lane_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);
void HalCsiAna4Lane_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);
void HalCsiAna4Lane_SkewDelay(u32 id, CSI_DATA_LANE_e csi_data_lane, u32 csi_skew_dly, CSI_ONOFF_e csi_skew_en);
void HalCsiAna4Lane_HSRXSetting(u32 id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add);
void HalCsiAna4Lane_SpacedOneHotDecodeErrorClear(u32 id, CSI_ONOFF_e csi_osh_decode_err_clr);
void HalCsiAna4Lane_LpBistSetting(u32 id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, u32 csi_lp_bist_sw_pat);
void HalCsiDig4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz);
void HalCsiDig4Lane_Enable8b9bDecode(u32 id, CSI_ONOFF_e csi_en_8b9b_decode);
void HalCsiDig4Lane_HsDataParallelToSerialMsb_LsbSwap(u32 id, CSI_ONOFF_e csi_hs_ml_swap);
void HalCsiDig4Lane_HsRxDelayForRetiming(u32 id, u32 csi_hs_rx_dly);
void HalCsiDig4Lane_ClearDataLaneSyncSkew(u32 id, CSI_ONOFF_e csi_clr_sync_skew);
void HalCsiDig4Lane_EnableSyncPatternWith1BitError(u32 id, CSI_ONOFF_e csi_en_err_sot_hs);
void HalCsiDig4Lane_LpRxDelayForRetiming(u32 id, u32 csi_lp_rx_dly);
void HalCsiDig4Lane_EnableEscapeMode(u32 id, CSI_ONOFF_e csi_esc_en);
void HalCsiDig4Lane_ClearSkewOverFlag(u32 id, CSI_ONOFF_e csi_clear);
void HalCsiDig4Lane_SampleSkewIndexOnce(u32 id, CSI_ONOFF_e csi_sample_skew);
void HalCsiDig4Lane_EnableReportRuntimeSkewIndex(u32 id, CSI_ONOFF_e csi_runtime_skew);
void HalCsiDig4Lane_EnableDataChannelDeskew(u32 id, CSI_ONOFF_e csi_en_data_ch);
void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum);
u8 HalCsiGetLaneNum(u32 nSNRPadID);
s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk);
void HalCsiMipi_MipiRx22Sel(u32 id, u8 nNum);
void HalCsiMipi_SelRxClk(u32 id, CSI_SELECT_RXCLK rxclk_sel);
inline void HalCsi_RegInit(u32 id);
void HalCsi_RegUninit(u32 id);
void HalCsi_SetIoPad(void);
void HalCsiMipi4Lane_MipiRx11Sel(u32 id, u8 nNum);
void HalCsiMipi4Lane_SelRx11Clk(u32 id, CSI_SELECT_RXCLK rxclk_sel);
s32 HalCsi_Dummy(void);

volatile CSImac4Lane_t *g_ptCSI4Lane[2];
volatile CSImac_t *g_ptCSI[2];
volatile DPHYAna4Lane_t *g_ptDPHYAna4Lane[2];
volatile DPHYAna_t *g_ptDPHYAna[2];
volatile DPHYdig4Lane_t *g_ptDPHYdig4Lane[2];
volatile DPHYdig_t *g_ptDPHYdig[2];

volatile MIPIGroup_t *g_ptMipi[2];
volatile u32 g_MipiMode;

volatile void *g_ptClkGen;

volatile void *g_ptChipTop;

u8 g_CSILaneSupportNum[4];

u32 g_CSILaneSelect[4][5] = {
    {2, 4, 3, 1, 0},
    {2, 0, 1, 3, 4},
};
u32 g_CSILanePNSwap[4][5] = {
    {1, 1, 1, 1, 1},
};

void HalCsiMac_ECCOff(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ecc_off = csi_on_off;
}

void HalCsiMac_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off)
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

    if (csi_on_off == CSI_DISABLE)
        pcsi_handle->reg_lane_en &= ~csi_hal_data_lane;
    else
        pcsi_handle->reg_lane_en |= csi_hal_data_lane;
}

void HalCsiMac_RemoveErroneousSOT(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rm_err_sot = csi_on_off;
}

void HalCsiMac_MACFuncMode(u32 id, CSI_MAC_FUNC_MODE_e csi_func_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_fun_md = csi_func_mode;
}

void HalCsiMac_VirtualChannelEnable(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off)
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

    if (csi_on_off == CSI_DISABLE)
        pcsi_handle->reg_vc_en &= ~csi_hal_vc;
    else
        pcsi_handle->reg_vc_en |= csi_hal_vc;
}

void HalCsiMac_RemoveErroneousFS(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rm_err_fs = csi_on_off;
}

void HalCsiMac_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMac_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode)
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

void HalCsiMac_VirtualChannelVsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode)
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

void HalCsiMac_DebugEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_debug_en = csi_on_off;
}

u32 HalCsiMac_PhyIntMaskGet(u32 id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_phy_int_mask;
}

void HalCsiMac_PhyIntMask(u32 id, u32 csi_phy_int_mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_mask = csi_phy_int_mask;
}

void HalCsiMac_PhyIntForce(u32 id, u32 csi_phy_int_force)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_force = csi_phy_int_force;
}

void HalCsiMac_PhyIntClear(u32 id, u32 csi_phy_int_clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_phy_int_clr = csi_phy_int_clear;
    pcsi_handle->reg_phy_int_clr = 0;
    pcsi_handle->reg_phy_int_mask &= ~csi_phy_int_clear;
}

void HalCsiMac_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ckg_csi_mac = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ckg_csi_mac_lptx = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_ckg_ns = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_dt_en = csi_dt_en;
    pcsi_handle->reg_dt_en_1 = csi_dt_en_1;
    pcsi_handle->reg_dt_en_2 = csi_dt_en_2;

    if (csi_dt_en & 0x4)
        pcsi_handle->reg_embedded_en = 1;
}

void HalCsiMac_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_sw_rst = csi_on_off;
}

void HalCsiMac_MacEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_en = csi_on_off;
}

void HalCsiMac_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_dont_care_dt = csi_on_off;
}

void HalCsiMac_SOT_EOT_Sel(u32 id, u32 csi_raw_l_sot_sel, u32 csi_sot_sel, u32 csi_eot_sel)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_raw_l_sot_sel = csi_raw_l_sot_sel;
    pcsi_handle->reg_sot_sel = csi_sot_sel;
    pcsi_handle->reg_eot_sel = csi_eot_sel;
}

void HalCsiMac_ReportFrameNum(u32 id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rpt_fnum_cond = csi_rpt_frm_num;
}

void HalCsiMac_ReportLineNum(u32 id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_rpt_lnum_cond = csi_rpt_line_num;
}

u32 HalCsiMac_FSMIntMaskGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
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

u32 HalCsiMac_FSMIntSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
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

u32 HalCsiMac_FSMIntRawSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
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

void HalCsiMac_FSMIntMask(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_mask)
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

void HalCsiMac_FSMIntForce(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_force)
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

void HalCsiMac_FSMIntClear(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_clear)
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

void HalCsiMac_UD1_8TO16BitOutputMode(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_8to16_mode = csi_on_off;
}

void HalCsiMac_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off)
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
        break;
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
    case CSI_HDR_MODE_EMBEDDED_RAW16:
        pcsi_handle->reg_8to16_mode = csi_on_off;
        pcsi_handle->reg_lef_num = 0;
        pcsi_handle->reg_sef0_num = 0;
        break;
    default:
        break;
    }
}

u32 HalCsiMac_GetRptIntStatus(u32 id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_mac_rpt_int_src;
}

void HalCsiMac_MaskRptInt(u32 id, u32 mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMac_ClearRptInt(u32 id, u32 clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_rpt_int_clr |= clear;
    pcsi_handle->reg_mac_rpt_int_clr = 0;
    pcsi_handle->reg_mac_rpt_int_mask &= ~clear;
}

u32 HalCsiMac_GetErrorIntStatus(u32 id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_mac_err_int_src;
}

void HalCsiMac_MaskErrorInt(u32 id, u32 mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_mask |= mask;
}

u32 HalCsiMac_ErrIntMaskGet(u32 id)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    return pcsi_handle->reg_mac_err_int_mask;
}

void HalCsiMac_ErrIntMaskSet(u32 id, u32 mask)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_mask = mask;
}

void HalCsiMac_ForceErrorInt(u32 id, u32 clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_force |= clear;
}

void HalCsiMac_ClearErrorInt(u32 id, u32 clear)
{
    volatile CSImac_t *pcsi_handle = g_ptCSI[id];

    pcsi_handle->reg_mac_err_int_clr |= (u16)clear;
    pcsi_handle->reg_mac_err_int_clr = 0;
    pcsi_handle->reg_mac_err_int_mask &= ~(u16)clear;
}

void HalCsiAna_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pcsi_ana_handle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pcsi_ana_handle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAna_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
    pcsi_ana_handle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
    pcsi_ana_handle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
}

void HalCsiAna_DmuxClear(u32 id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dmux_clear = csi_dmux_clear;
    pcsi_ana_handle->reg_dmux_clear_en = csi_dmux_clear_en;
}

void HalCsiAna_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_sw_rstz = csi_on_off;
}

void HalCsiAna_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAna_ClockDivide4Dot5XEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_clk4p5_diven = csi_on_off;
}

void HalCsiAna_LPTX_VREG_TSET_EN(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_ldo_tst = csi_on_off;
}

void HalCsiAna_LPTX_VREG_select(u32 id, u32 csi_lptx_vreg_sel)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_ldo_vset = csi_lptx_vreg_sel;
}

void HalCsiAna_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAna_Sw_LPCD_Enable(u32 id, u32 csi_sw_lpcd_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_en_sw_lpcd = csi_sw_lpcd_en;
}

void HalCsiAna_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAna_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_pd_dphy = csi_on_off;
}

void HalCsiAna_HsrxPreTest(u32 id, u32 csi_hx_pre_test)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_hsrx_pre_test = csi_hx_pre_test;
}

void HalCsiAna_HSRXClockSkew(u32 id, CSI_ONOFF_e csi_on_off, u32 csi_rxclk_dly)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_rxclk_dly = csi_rxclk_dly;
    pcsi_ana_handle->reg_rxclk_skewen = csi_on_off;
}

void HalCsiAna_LprefTest(u32 id, u32 csi_lpref_test)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_lpref_test = csi_lpref_test;
}

void HalCsiAna_TrimBit(u32 id, u32 csi_trim_bit)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_trim_rterm = csi_trim_bit;
}

void HalCsiAna_UlpsSetting(u32 id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dis_cd_ulps = csi_dis_cd_ulps;
    pcsi_ana_handle->reg_sw_ulps = csi_sw_ulps;
    pcsi_ana_handle->reg_en_ulps = csi_en_ulps;
    pcsi_ana_handle->reg_en_pd_ib_dphy_ulps = csi_en_pd_ib_dphy_ulps;
}

void HalCsiAna_ClockLaneSetting(u32 id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, u32 csi_pd_dphy_delay, u32 csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_sw_dphy_cken = csi_sw_dphy_cken;
    pcsi_ana_handle->reg_en_sw_dphy_cken = csi_sw_en_sw_dphy_cken;
    pcsi_ana_handle->reg_sw_clklane_en = csi_sw_clklane_en;
    pcsi_ana_handle->reg_pd_dphy_delay = csi_pd_dphy_delay;
    pcsi_ana_handle->reg_en_sw_clklane_en = csi_en_sw_clklane_en;
}

void HalCsiAna_SetLP_TXp(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp)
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

void HalCsiAna_SetLP_TXn(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn)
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

void HalCsiAna_SetLP_TXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en)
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

void HalCsiAna_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en)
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

void HalCsiAna_SetOutconf(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf)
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

void HalCsiAna_SetHsTxData(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy)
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

void HalCsiAna_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol)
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

void HalCsiAna_TestModeEnable(u32 id, u8 uEnable)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    if (uEnable)
        pcsi_ana_handle->reg_dummy0 = 0x4000;
    else
        pcsi_ana_handle->reg_dummy0 = 0x0;
}

void HalCsiAna_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap)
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

void HalCsiAna_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    switch (csi_data_ch)
    {
    case CSI_CHANNEL_0:
        pcsi_ana_handle->reg_sw_hsrx_en_ch0 = csi_sw_hsrx_en;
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

void HalCsiAna_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns;
    pcsi_ana_handle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns;
}

void HalCsiAna_SkewDelay(u32 id, CSI_DATA_LANE_e csi_data_lane, u32 csi_skew_dly, CSI_ONOFF_e csi_skew_en)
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

void HalCsiAna_HSRXSetting(u32 id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_auto_skip_en = csi_auto_skip_en;
    pcsi_ana_handle->reg_ofs_add = csi_ofs_add;
}

void HalCsiAna_SpacedOneHotDecodeErrorClear(u32 id, CSI_ONOFF_e csi_osh_decode_err_clr)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_osh_decode_err_clr = csi_osh_decode_err_clr;
}

void HalCsiAna_LpBistSetting(u32 id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, u32 csi_lp_bist_sw_pat)
{
    volatile DPHYAna_t *pcsi_ana_handle = g_ptDPHYAna[id];

    pcsi_ana_handle->reg_dphy_lp_bist_mode = csi_lp_bist_mode;
    pcsi_ana_handle->reg_dphy_lp_bist_en = csi_lp_bist_en;
    pcsi_ana_handle->reg_dphy_lp_bist_sw_pat = csi_lp_bist_sw_pat;
}

void HalCsiDig_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz)
{
    volatile DPHYdig_t *pcsi_dig_handle = g_ptDPHYdig[id];

    pcsi_dig_handle->reg_sw_rstz = 0;
    pcsi_dig_handle->reg_sw_rstz = csi_sw_rstz;
}

inline void HalCsiDig_Enable8b9bDecode(u32 id, CSI_ONOFF_e csi_en_8b9b_decode)
{
}

void HalCsiDig_HsDataParallelToSerialMsb_LsbSwap(u32 id, CSI_ONOFF_e csi_hs_ml_swap)
{
}

void HalCsiDig_HsRxDelayForRetiming(u32 id, u32 csi_hs_rx_dly)
{
}

void HalCsiDig_ClearDataLaneSyncSkew(u32 id, CSI_ONOFF_e csi_clr_sync_skew)
{
}

void HalCsiDig_EnableSyncPatternWith1BitError(u32 id, CSI_ONOFF_e csi_en_err_sot_hs)
{
}

void HalCsiDig_LpRxDelayForRetiming(u32 id, u32 csi_lp_rx_dly)
{
}

void HalCsiDig_EnableEscapeMode(u32 id, CSI_ONOFF_e csi_esc_en)
{
}

void HalCsiDig_ClearSkewOverFlag(u32 id, CSI_ONOFF_e csi_clear)
{
}

void HalCsiDig_SampleSkewIndexOnce(u32 id, CSI_ONOFF_e csi_sample_skew)
{
}

void HalCsiDig_EnableReportRuntimeSkewIndex(u32 id, CSI_ONOFF_e csi_runtime_skew)
{
}

void HalCsiDig_EnableDataChannelDeskew(u32 id, CSI_ONOFF_e csi_en_data_ch)
{
}

void HalClkGen_SelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile Mercury6_reg_CLKGEN *pcsi_clkgen_handle = (volatile Mercury6_reg_CLKGEN *)g_ptClkGen;
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        pcsi_clkgen_handle->reg_ckg_csi_mac_lptx_top_i_m00 = value;
        break;
    case 1:
        pcsi_clkgen_handle->reg_ckg_csi_mac_lptx_top_i_m10 = value;
        break;
    case 2:
        pcsi_clkgen_handle->reg_ckg_csi_mac_lptx_top_i_m01 = value;
        break;
    case 3:
        pcsi_clkgen_handle->reg_ckg_csi_mac_lptx_top_i_m11 = value;
        break;
    default:
        CSI_ERR("[%s] err, over CSI pad number \n", __FUNCTION__);
        break;
    }
}

void HalClkGen_SelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile Mercury6_reg_CLKGEN *pcsi_clkgen_handle = (volatile Mercury6_reg_CLKGEN *)g_ptClkGen;
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        pcsi_clkgen_handle->reg_ckg_csi_mac_top_i_m00 = value;
        break;
    case 1:
        pcsi_clkgen_handle->reg_ckg_csi_mac_top_i_m10 = value;
        break;
    case 2:
        pcsi_clkgen_handle->reg_ckg_csi_mac_top_i_m01 = value;
        break;
    case 3:
        pcsi_clkgen_handle->reg_ckg_csi_mac_top_i_m11 = value;
        break;
    default:
        CSI_ERR("[%s] err, over CSI pad number \n", __FUNCTION__);
        break;
    }
}

void HalClkGen_SelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile Mercury6_reg_CLKGEN *pcsi_clkgen_handle = (volatile Mercury6_reg_CLKGEN *)g_ptClkGen;
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        pcsi_clkgen_handle->reg_ckg_ns_top_i_m00 = value;
        break;
    case 1:
        pcsi_clkgen_handle->reg_ckg_ns_top_i_m10 = value;
        break;
    case 2:
        pcsi_clkgen_handle->reg_ckg_ns_top_i_m01 = value;
        break;
    case 3:
        pcsi_clkgen_handle->reg_ckg_ns_top_i_m11 = value;
        break;
    default:
        CSI_ERR("[%s] err, over CSI pad number \n", __FUNCTION__);
        break;
    }
}

void HalCsiMac4Lane_ECCOff(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ecc_off = csi_on_off;
}

void HalCsiMac4Lane_DataLaneEnable(u32 id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];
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

    if (csi_on_off == CSI_DISABLE)
        pcsi_mac4lane_handle->reg_lane_en &= ~csi_hal_data_lane;
    else
        pcsi_mac4lane_handle->reg_lane_en |= csi_hal_data_lane;
}

void HalCsiMac4Lane_RemoveErroneousSOT(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_rm_err_sot = csi_on_off;
}

void HalCsiMac4Lane_MACFuncMode(u32 id, CSI_MAC_FUNC_MODE_e csi_func_mode)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_fun_md = csi_func_mode;
}

void HalCsiMac4Lane_VirtualChannelEnable(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];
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

    if (csi_on_off == CSI_DISABLE)
        pcsi_mac4lane_handle->reg_vc_en &= ~csi_hal_vc;
    else
        pcsi_mac4lane_handle->reg_vc_en |= csi_hal_vc;
}

void HalCsiMac4Lane_RemoveErroneousFS(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_rm_err_fs = csi_on_off;
}

void HalCsiMac4Lane_YUV422_8bitOutMode(u32 id, CSI_YUV422_8BIT_OUT_MODE_e csi_yuv422_8bit_out_mode)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMac4Lane_VirtualChannelHsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_VirtualChannelVsyncMode(u32 id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e csi_vc_ch_vsync_mode)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_DebugEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_debug_en = csi_on_off;
}

u32 HalCsiMac4Lane_PhyIntMaskGet(u32 id, u32 csi_lane2_3)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3 == 0)
        return pcsi_mac4lane_handle->reg_phy_int_mask;
    else
        return pcsi_mac4lane_handle->reg_phy_int_mask1;
}

void HalCsiMac4Lane_PhyIntMask(u32 id, u32 csi_lane2_3, u32 csi_phy_int_mask)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3 == 0)
        pcsi_mac4lane_handle->reg_phy_int_mask = csi_phy_int_mask;
    else
        pcsi_mac4lane_handle->reg_phy_int_mask1 = csi_phy_int_mask;
}

void HalCsiMac4Lane_PhyIntForce(u32 id, u32 csi_lane2_3, u32 csi_phy_int_force)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3 == 0)
        pcsi_mac4lane_handle->reg_phy_int_force = csi_phy_int_force;
    else
        pcsi_mac4lane_handle->reg_phy_int_force1 = csi_phy_int_force;
}

void HalCsiMac4Lane_PhyIntClear(u32 id, u32 csi_lane2_3, u32 csi_phy_int_clear)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    if (csi_lane2_3 == 0)
    {
        pcsi_mac4lane_handle->reg_phy_int_clr = csi_phy_int_clear;
        pcsi_mac4lane_handle->reg_phy_int_clr = 0;
        pcsi_mac4lane_handle->reg_phy_int_mask &= ~(u16)csi_phy_int_clear;
    }
    else
    {
        pcsi_mac4lane_handle->reg_phy_int_clr1 = csi_phy_int_clear;
        pcsi_mac4lane_handle->reg_phy_int_clr1 = 0;
        pcsi_mac4lane_handle->reg_phy_int_mask1 &= ~(u16)csi_phy_int_clear;
    }
}

void HalCsiMac4Lane_CkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ckg_csi_mac = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4Lane_CkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ckg_csi_mac_lptx = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4Lane_CkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_ckg_ns = (csi_mac_div << 2) | (csi_mac_inv << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4Lane_DtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_dt_en = csi_dt_en;
    pcsi_mac4lane_handle->reg_dt_en_1 = csi_dt_en_1;
    pcsi_mac4lane_handle->reg_dt_en_2 = csi_dt_en_2;

    if (csi_dt_en & 0x4)
        pcsi_mac4lane_handle->reg_embedded_en = 1;
}

void HalCsiMac4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_sw_rst = csi_on_off;
}

void HalCsiMac4Lane_MacEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_en = csi_on_off;
}

void HalCsiMac4Lane_DontCareDt(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_dont_care_dt = csi_on_off;
}

void HalCsiMac4Lane_SOT_EOT_Sel(u32 id, u32 csi_raw_l_sot_sel, u32 csi_sot_sel, u32 csi_eot_sel)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_raw_l_sot_sel = csi_raw_l_sot_sel;
    pcsi_mac4lane_handle->reg_sot_sel = csi_sot_sel;
    pcsi_mac4lane_handle->reg_eot_sel = csi_eot_sel;
}

void HalCsiMac4Lane_ReportFrameNum(u32 id, CSI_REPORT_FRAME_NUM_e csi_rpt_frm_num)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_rpt_fnum_cond = csi_rpt_frm_num;
}

void HalCsiMac4Lane_ReportLineNum(u32 id, CSI_REPORT_LINE_NUM_e csi_rpt_line_num)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_rpt_lnum_cond = csi_rpt_line_num;
}

u32 HalCsiMac4Lane_FSMIntMaskGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

u32 HalCsiMac4Lane_FSMIntSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

u32 HalCsiMac4Lane_FSMIntRawSrcGet(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_FSMIntMask(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_mask)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_FSMIntForce(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_force)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_FSMIntClear(u32 id, CSI_FSM_LANE_TYPE_e csi_lane_type, u32 csi_fsm_int_clear)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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

void HalCsiMac4Lane_UD1_8TO16BitOutputMode(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_8to16_mode = csi_on_off;
}

void HalCsiMac4Lane_HDRType(u32 id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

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
    case CSI_HDR_MODE_EMBEDDED_RAW16:
        pcsi_mac4lane_handle->reg_8to16_mode = csi_on_off;
        pcsi_mac4lane_handle->reg_lef_num = 0;
        pcsi_mac4lane_handle->reg_sef0_num = 0;
        break;
    default:
        break;
    }
}

u32 HalCsiMac4Lane_GetRptIntStatus(u32 id)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    return pcsi_mac4lane_handle->reg_mac_rpt_int_src;
}

void HalCsiMac4Lane_MaskRptInt(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMac4Lane_ClearRptInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_rpt_int_clr |= clear;
    pcsi_mac4lane_handle->reg_mac_rpt_int_clr = 0;
    pcsi_mac4lane_handle->reg_mac_rpt_int_mask &= ~clear;
}

u32 HalCsiMac4Lane_GetErrorIntStatus(u32 id)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    return pcsi_mac4lane_handle->reg_mac_err_int_src;
}

void HalCsiMac4Lane_MaskErrorInt(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_mask |= mask;
}

void HalCsiMac4Lane_ErrIntMaskSet(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_mask = mask;
}

u32 HalCsiMac4Lane_ErrIntMaskGet(u32 id)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    return pcsi_mac4lane_handle->reg_mac_err_int_mask;
}

void HalCsiMac4Lane_ForceErrorInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_force |= clear;
}

void HalCsiMac4Lane_ClearErrorInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pcsi_mac4lane_handle = g_ptCSI4Lane[id];

    pcsi_mac4lane_handle->reg_mac_err_int_clr |= (u16)clear;
    pcsi_mac4lane_handle->reg_mac_err_int_clr = 0;
    pcsi_mac4lane_handle->reg_mac_err_int_mask &= ~(u16)clear;
}

void HalCsiAna4Lane_HsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pcsi_ana4lane_handle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pcsi_ana4lane_handle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAna4Lane_LpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d2 = csi_ckg_rx_lp_d2 << 2;
    pcsi_ana4lane_handle->reg_ckg_rx_lp_d3 = csi_ckg_rx_lp_d3 << 2;
}

void HalCsiAna4Lane_DmuxClear(u32 id, CSI_ONOFF_e csi_dmux_clear, CSI_ONOFF_e csi_dmux_clear_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_dmux_clear = csi_dmux_clear;
    pcsi_ana4lane_handle->reg_dmux_clear_en = csi_dmux_clear_en;
}

void HalCsiAna4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_sw_rstz = csi_on_off;
}

void HalCsiAna4Lane_DynGatingClkNsEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAna4Lane_ClockDivide4Dot5XEnable(u32 id, CSI_ONOFF_e csi_on_off)
{
}

void HalCsiAna4Lane_LPTX_VREG_TSET_EN(u32 id, CSI_ONOFF_e csi_on_off)
{
}

void HalCsiAna4Lane_LPTX_VREG_select(u32 id, u32 csi_lptx_vreg_sel)
{
}

void HalCsiAna4Lane_PowerDown_LPTX_VREG(u32 id, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAna4Lane_Sw_LPCD_Enable(u32 id, u32 csi_sw_lpcd_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_en_sw_lpcd = csi_sw_lpcd_en;
}

void HalCsiAna4Lane_PdHsMode(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAna4Lane_PdWholeDphyAnalog(u32 id, CSI_ONOFF_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_pd_dphy = csi_on_off;
}

void HalCsiAna4Lane_HsrxPreTest(u32 id, u32 csi_hx_pre_test)
{
}

void HalCsiAna4Lane_HSRXClockSkew(u32 id, CSI_ONOFF_e csi_on_off, u32 csi_rxclk_dly)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_rxclk_dly = csi_rxclk_dly;
    pcsi_ana4lane_handle->reg_rxclk_skewen = csi_on_off;
}

void HalCsiAna4Lane_LprefTest(u32 id, u32 csi_lpref_test)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_lpref_test = csi_lpref_test;
}

void HalCsiAna4Lane_TrimBit(u32 id, u32 csi_trim_bit)
{
}

void HalCsiAna4Lane_UlpsSetting(u32 id, CSI_ONOFF_e csi_dis_cd_ulps, CSI_ONOFF_e csi_sw_ulps, CSI_ONOFF_e csi_en_ulps, CSI_ONOFF_e csi_en_pd_ib_dphy_ulps)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[0];

    pcsi_ana4lane_handle->reg_dis_cd_ulps = csi_dis_cd_ulps;
    pcsi_ana4lane_handle->reg_sw_ulps = csi_sw_ulps;
    pcsi_ana4lane_handle->reg_en_ulps = csi_en_ulps;
    pcsi_ana4lane_handle->reg_en_pd_ib_dphy_ulps = csi_en_pd_ib_dphy_ulps;
}

void HalCsiAna4Lane_ClockLaneSetting(u32 id, CSI_ONOFF_e csi_sw_dphy_cken, CSI_ONOFF_e csi_sw_en_sw_dphy_cken, u32 csi_pd_dphy_delay, u32 csi_sw_clklane_en, CSI_ONOFF_e csi_en_sw_clklane_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_sw_dphy_cken = csi_sw_dphy_cken;
    pcsi_ana4lane_handle->reg_en_sw_dphy_cken = csi_sw_en_sw_dphy_cken;
    pcsi_ana4lane_handle->reg_sw_clklane_en = csi_sw_clklane_en;
    pcsi_ana4lane_handle->reg_pd_dphy_delay = csi_pd_dphy_delay;
    pcsi_ana4lane_handle->reg_en_sw_clklane_en = csi_en_sw_clklane_en;
}

void HalCsiAna4Lane_SetLP_TXp(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinp, CSI_ONOFF_e csi_en_sw_lptx_dinp)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetLP_TXn(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_lptx_dinn, CSI_ONOFF_e csi_en_sw_lptx_dinn)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetLP_TXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lptx_en, CSI_ONOFF_e csi_sw_lptx_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetLP_RXEnable(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetOutconf(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_outconf_ch, CSI_ONOFF_e csi_en_sw_outconf)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetHsTxData(u32 id, CSI_CHANNEL_e csi_data_ch, u32 csi_dati_dphy, CSI_ONOFF_e csi_en_sw_dati_dphy)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetHsRxData(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_hsrx_en, CSI_ONOFF_e csi_sw_hsrx_en)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SetHsTxPolarity(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_TestModeEnable(u32 id, u8 uEnable)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    if (uEnable)
        pcsi_ana4lane_handle->reg_dummy0 = 0x4000;
    else
        pcsi_ana4lane_handle->reg_dummy0 = 0x0;
}

void HalCsiAna4Lane_SetLaneSelect(u32 id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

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

void HalCsiAna4Lane_SkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns;
    pcsi_ana4lane_handle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns;
}

void HalCsiAna4Lane_SkewDelay(u32 id, CSI_DATA_LANE_e csi_data_lane, u32 csi_skew_dly, CSI_ONOFF_e csi_skew_en)
{
}

void HalCsiAna4Lane_HSRXSetting(u32 id, CSI_ONOFF_e csi_auto_skip_en, CSI_ONOFF_e csi_ofs_add)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_auto_skip_en = csi_auto_skip_en;
    pcsi_ana4lane_handle->reg_ofs_add = csi_ofs_add;
}

void HalCsiAna4Lane_SpacedOneHotDecodeErrorClear(u32 id, CSI_ONOFF_e csi_osh_decode_err_clr)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_osh_decode_err_clr = csi_osh_decode_err_clr;
}

void HalCsiAna4Lane_LpBistSetting(u32 id, CSI_ONOFF_e csi_lp_bist_mode, CSI_ONOFF_e csi_lp_bist_en, u32 csi_lp_bist_sw_pat)
{
    volatile DPHYAna4Lane_t *pcsi_ana4lane_handle = g_ptDPHYAna4Lane[id];

    pcsi_ana4lane_handle->reg_dphy_lp_bist_mode = csi_lp_bist_mode;
    pcsi_ana4lane_handle->reg_dphy_lp_bist_en = csi_lp_bist_en;
    pcsi_ana4lane_handle->reg_dphy_lp_bist_sw_pat = csi_lp_bist_sw_pat;
}

void HalCsiDig4Lane_SoftwareReset(u32 id, CSI_ONOFF_e csi_sw_rstz)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_sw_rstz = 0;
    pcsi_dig_handle->reg_sw_rstz = csi_sw_rstz;
}

void HalCsiDig4Lane_Enable8b9bDecode(u32 id, CSI_ONOFF_e csi_en_8b9b_decode)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_en_8b9b_decode = csi_en_8b9b_decode;
}

void HalCsiDig4Lane_HsDataParallelToSerialMsb_LsbSwap(u32 id, CSI_ONOFF_e csi_hs_ml_swap)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_hs_ml_swap = csi_hs_ml_swap;
}

void HalCsiDig4Lane_HsRxDelayForRetiming(u32 id, u32 csi_hs_rx_dly)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_csi_hs_rx_dly = csi_hs_rx_dly;
}

void HalCsiDig4Lane_ClearDataLaneSyncSkew(u32 id, CSI_ONOFF_e csi_clr_sync_skew)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_clr_sync_skew = csi_clr_sync_skew;
}

void HalCsiDig4Lane_EnableSyncPatternWith1BitError(u32 id, CSI_ONOFF_e csi_en_err_sot_hs)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_en_err_sot_hs = csi_en_err_sot_hs;
}

void HalCsiDig4Lane_LpRxDelayForRetiming(u32 id, u32 csi_lp_rx_dly)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_csi_lp_rx_dly = csi_lp_rx_dly;
}

void HalCsiDig4Lane_EnableEscapeMode(u32 id, CSI_ONOFF_e csi_esc_en)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_esc_en = csi_esc_en;
}

void HalCsiDig4Lane_ClearSkewOverFlag(u32 id, CSI_ONOFF_e csi_clear)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_clr_dly_over = csi_clear;
}

void HalCsiDig4Lane_SampleSkewIndexOnce(u32 id, CSI_ONOFF_e csi_sample_skew)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_sample_skew = csi_sample_skew;
}

void HalCsiDig4Lane_EnableReportRuntimeSkewIndex(u32 id, CSI_ONOFF_e csi_runtime_skew)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_en_runtime_skew = csi_runtime_skew;
}

void HalCsiDig4Lane_EnableDataChannelDeskew(u32 id, CSI_ONOFF_e csi_en_data_ch)
{
    volatile DPHYdig4Lane_t *pcsi_dig_handle = g_ptDPHYdig4Lane[id];

    pcsi_dig_handle->reg_en_deskew = csi_en_data_ch;
}

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum)
{
    if (nSNRPadID < 4)
        g_CSILaneSupportNum[nSNRPadID] = nLaneNum;
}

u8 HalCsiGetLaneNum(u32 nSNRPadID)
{
    if (nSNRPadID < 4)
        return g_CSILaneSupportNum[nSNRPadID];
    return 0;
}

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk)
{
    s32 ret = 0;

    switch (nClk)
    {
    case 216000:
        *eClk = CSI_CLK_216M;
        break;
    case 240000:
        *eClk = CSI_CLK_240M;
        break;
    case 172000:
        *eClk = CSI_CLK_172M;
        break;
    case 144000:
        *eClk = CSI_CLK_144M;
        break;
    case 86000:
        *eClk = CSI_CLK_86M;
        break;
    case 40000:
        *eClk = CSI_CLK_40M;
        break;
    case 0:
        *eClk = CSI_CLK_DISABLE;
        break;
    default:
        *eClk = CSI_CLK_DISABLE;
        ret = -2;
        break;
    }

    return ret;
}

void HalCsiMipi_MipiRx22Sel(u32 id, u8 nNum)
{
    volatile MIPIGroup_t *pcsi_handle = g_ptMipi[id];

    pcsi_handle->reg_mipi_rx_2_2_sel = nNum;
}

void HalCsiMipi_SelRxClk(u32 id, CSI_SELECT_RXCLK rxclk_sel)
{
    volatile MIPIGroup_t *pcsi_handle = g_ptMipi[id];

    pcsi_handle->reg_sel_rxclk = rxclk_sel;
}

inline void HalCsi_RegInit(u32 id)
{
}

void HalCsi_RegUninit(u32 id)
{
}

void HalCsi_SetIoPad(void)
{
}

void HalCsiMipi4Lane_MipiRx11Sel(u32 id, u8 nNum)
{
}

void HalCsiMipi4Lane_SelRx11Clk(u32 id, CSI_SELECT_RXCLK rxclk_sel)
{
}

s32 HalCsi_Dummy(void)
{
    return 0;
}
