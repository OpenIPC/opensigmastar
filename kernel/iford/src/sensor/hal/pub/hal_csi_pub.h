#ifndef _IMPL_SENSOR_HAL_PUB_HAL_CSI_PUB_H_
#define _IMPL_SENSOR_HAL_PUB_HAL_CSI_PUB_H_

#include "../../drv/inc/csi/drv_csi.h"
#include "cam_os_wrapper.h"

void HalCsiAnaSkipHsInHSRXMode(u32 usmipi_pad, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);

void HalCsiMacYuv4228bitOutMode(u32 usmipi_pad, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);

void HalCsiMacVirtualChannelHsyncMode(u32 usmipi_pad, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);

void HalCsiMacCkgMac(u32 usmipi_pad, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);

void HalCsiMacDtEnable(u32 usmipi_pad, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);

void HalCsiMacHDRType(u32 usmipi_pad, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);

void HalCsiMacVCEn(u32 id, u8 vc_en);

void HalCsiMacSoftwareReset(u32 id, CsiOnOff_e csi_on_off);

void HalCsiAtopPdCh(u32 id, u8 nEn);

void HalCsiAtopPdSel(u32 id, u8 nLaneMode, u8 nSensorLane);

void HalCsiAnaGetDatalaneStatus(u32 usmipi_pad, Csi_Datalane_status_t *pCfg);

void HalCsiMacClearRptInt(u32 usmipi_pad, u32 clear);

u32 HalCsiMacRptIntMaskGet(u32 usmipi_pad);

u32 HalCsiMacRptIntMaskSet(u32 usmipi_pad, u16 mask);

u32 HalCsiMacGetErrorIntStatus(u32 usmipi_pad);

u32 HalCsiMacErrIntMaskGet(u32 usmipi_pad);

void HalCsiMacErrIntMaskSet(u32 usmipi_pad, u32 mask);

void HalCsiMacClearErrorInt(u32 usmipi_pad, u32 clear);

u32 HalCsiMacGetRptIntStatus(u32 usmipi_pad);

void HalCsiMacGetRecvSize(u32 usmipi_pad, u32 *pPixCnt, u32 *pLineCnt);

u8 HalCsiGetLaneNum(u32 nSNRPadID);

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk);

void HalCsiRegInit(u32 usmipi_pad);

void HalCsiRegUninit(u32 usmipi_pad);

u32 HalCSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap);

u32 HalCSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

void HalCsiHwReset(u32 usmipi_pad);

void HalCsiMacInit(u32 usmipi_pad);

void HalCsiAnaLaneInit(u32 usmipi_pad);

void HalCsiAnaSetLane(u32 usmipi_pad, u16 lane);

void HalCsiSetPatGen(u32 u32mipi_pad, u32 u32lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable);

s32 HalCsiConvertSnrClkId(u32 u32SnrPad, u32 *u32ClkId);

void HalCsiMacUserDef(u32 id, u8 user_def_dt, u8 packet_bit);

void HalCsiMacMaskRptInt(u32 usmipi_pad, u32 mask);

void HalCsiMacMaskErrorInt(u32 usmipi_pad, u32 mask);

void HalCsiMacForceErrorInt(u32 usmipi_pad, u32 clear);

void HalCsiMipiRx22Sel(u32 usmipi_pad, u8 nNum);

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum);

s32 HalCsiDummy(void);

int HalCsiShowLaneInfo(void *m, u32 nSNRPadID);

#endif
