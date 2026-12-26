#ifndef _HAL_CSI_PUB_H_
#define _HAL_CSI_PUB_H_


#include "cam_os_wrapper.h"
#include "drv_csi.h"
#include "drv_ss_cus_sensor.h"
#include "mi_common_datatype.h"

typedef struct
{
    u16 u16Status[8];
    u8 u8LaneCnt;
} Csi_Datalane_status_t;

s32 HAL_CSI_IsValidPad(u32 usmipi_pad);

void HAL_CSI_AnaSkipHsInHSRXMode(u32 usmipi_pad, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HAL_CSI_AnaGetDatalaneStatus(u32 usmipi_pad, Csi_Datalane_status_t *pCfg);

void HAL_CSI_MacYuv4228bitOutMode(u32 usmipi_pad, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);

void HAL_CSI_MacVirtualChannelHsyncMode(u32 usmipi_pad, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);

void HAL_CSI_MacCkgMac(u32 usmipi_pad, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HAL_CSI_MacDtEnable(u32 usmipi_pad, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HAL_CSI_MacHDRType(u32 usmipi_pad, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);

void HAL_CSI_MacVCEn(u32 id, u8 vc_en);

void HAL_CSI_MacSoftwareReset(u32 id, CsiOnOff_e csi_on_off);

void HAL_CSI_AtopPdCh(u32 id, u8 nEn);

void HAL_CSI_MacClearRptInt(u32 usmipi_pad, u32 clear);

u32 HAL_CSI_MacRptIntMaskGet(u32 usmipi_pad);

u32 HAL_CSI_MacRptIntMaskSet(u32 usmipi_pad, u16 mask);

u32 HAL_CSI_MacGetErrorIntStatus(u32 usmipi_pad);

u32 HAL_CSI_MacErrIntMaskGet(u32 usmipi_pad);

void HAL_CSI_MacErrIntMaskSet(u32 usmipi_pad, u32 mask);

void HAL_CSI_MacClearErrorInt(u32 usmipi_pad, u32 clear);

u32 HAL_CSI_MacGetRptIntStatus(u32 usmipi_pad);

void HAL_CSI_MacGetRecvSize(u32 usmipi_pad, u32 *pPixCnt, u32 *pLineCnt, MI_BOOL clearEnable);

void HAL_CSI_SetLaneNum(u32 nSNRPadID, u8 nLaneNum);

u8 HAL_CSI_GetLaneNum(u32 nSNRPadID);

s32 HAL_CSI_ConvertCsiClk(CUS_CSI_CLK eClk, u32 *u32Clk);

void HAL_CSI_RegInit(u32 usmipi_pad);

void HAL_CSI_RegUninit(u32 usmipi_pad);

u32 HAL_CSI_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap);

u32 HAL_CSI_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

void HAL_CSI_HwReset(u32 usmipi_pad);

void HAL_CSI_MacInit(u32 usmipi_pad);

void HAL_CSI_AnaLaneInit(u32 usmipi_pad);

void HAL_CSI_AnaSetLane(u32 usmipi_pad, u16 lane);

void HAL_CSI_SetPatGen(u32 u32mipi_pad, u32 u32lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable);

s32 HAL_CSI_ConvertSnrClkId(u32 u32SnrPad, u32 *u32ClkId);

u32 HAL_CSI_GetBankIDbySnrPad(u32 usmipi_pad);

void HAL_CSI_AnaHsRxTxAttribute(u32 usmipi_pad, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);

void HAL_CSI_AnaMCGConfig(u32 usmipi_pad, u8 hs_mcg_disable, u8 hs_mcg_en, u8 _hs_mcg_end_mode);

void HAL_CSI_AnaLpAttribute(u32 usmipi_pad, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);

void HAL_CSI_AnaDynGatingClkNsEnable(u32 usmipi_pad, CsiOnOff_e csi_on_off);

void HAL_CSI_AnaPowerDownLptxVreg(u32 usmipi_pad, u32 csi_pd_lptx_vreg);

void HAL_CSI_AnaPdHsMode(u32 usmipi_pad, CsiOnOff_e csi_on_off);

void HAL_CSI_AnaPdWholeDphyAnalog(u32 usmipi_pad, CsiOnOff_e csi_on_off);

void HAL_CSI_AnaSetLpRxEnable(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en);

void HAL_CSI_AnaSetHsTxPolarity(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol);

void HAL_CSI_AnaTestModeEnable(u32 usmipi_pad, u8 uEnable);

void HAL_CSI_AnaSetLaneSelect(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap);

void HAL_CSI_AnaSetHsRxData(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en);

void HAL_CSI_AnaDigSoftwareReset(u32 usmipi_pad, CsiOnOff_e csi_sw_rstz);

void HAL_CSI_DigSetLaneSelect(u32 usmipi_pad, CsiDataLane_e ch, u32 sel);

void HAL_CSI_DigEnableDataChannelDeskew(u32 usmipi_pad, CsiOnOff_e csi_en_data_ch, u32 num_lane);

void HAL_CSI_MacDataLaneEnable(u32 usmipi_pad, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off);

void HAL_CSI_MacUserDef(u32 id, u8 user_def_dt, u8 packet_bit);

void HAL_CSI_MacMcgMac(u32 usmipi_pad, u8 mac_mcg_disable, u8 mac_mcg_en, u8 mac_mcg_end_mode);

void HAL_CSI_MacDontCareDt(u32 usmipi_pad, CsiOnOff_e csi_on_off);

void HAL_CSI_MacMaskRptInt(u32 usmipi_pad, u32 mask);

void HAL_CSI_MacMaskErrorInt(u32 usmipi_pad, u32 mask);

void HAL_CSI_MacForceErrorInt(u32 usmipi_pad, u32 clear);

void HAL_CSI_MipiRx22Sel(u32 usmipi_pad, u8 nNum);

void HAL_CSI_AtopRxInit(u32 usmipi_pad, u8 nNumLane);

void HAL_CSI_MipiSelRxClk(u32 usmipi_pad, CsiSelectRxClk_e rxclk_sel);

s32 HAL_CSI_Dummy(void);

void HAL_CSI_MacMcgDelayConfig(u32 usmipi_pad, u8 hs_mcg_delay_en, u8 hs_mcg_delay);

#endif
