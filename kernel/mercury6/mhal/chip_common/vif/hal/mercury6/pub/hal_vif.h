#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_VIF_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_VIF_H_

#include "cam_os_wrapper.h"
#include "hal_vif_reg.h"
#include "vif_datatype.h"

s32 HalVifSetChnBaseAddr(VIF_CHANNEL_e nPhyChn);

void HalVifSetHandle(VifHandleId_e nHandleId, u32 nHandle);

u32 HalVifGetHandle(VifHandleId_e nHandleId);

u32 HalVifGetHandleSize(VifHandleId_e nHandleId);

u32 HalVifGetHandleBasePA(VifHandleId_e nHandleId);

s32 HalVif_ChnID2PhyChn(u32 nChnID, u32 *nPhyChn);

s32 HalVif_PhyChn2ChnID(u32 nPhyChn, u32 *nChnID);

s32 HalVif_ChnID2DevID(u32 nChnID, u32 *nDevID);

s32 HalVif_DevID2ChnID(u32 nVifDev, u32 *nVifChn);

s32 HalVif_DevID2GroupID(u32 nVifDev, u32 *nVifGroup);

s32 HalVif_GroupID2DevID(u32 nVifGroup, u32 *nVifDev);

s32 HalVif_GetChnBySNRPadID(u32 nSNRPadID, u32 *nPhyChn);

s32 HalVif_GetDevIDBySNRPadID(u32 nSNRPadID, u32 *DevID);

s32 HalVif_GetSNRPadIDByGroupID(u32 group, u32 *nSNRPadID);

s32 HalVif_GetPipePort2ISRCBID(u32 nPipeID, u32 nPortID, u32 *IsrcbID);

u8 HalVif_Bt656Field(VIF_CHANNEL_e nPhyChn);

void HalVif_CropEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e nPhyChn, u32 bt656_horizontal_crop_size);

void HalVif_BT656VSDelay(VIF_CHANNEL_e nPhyChn, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay);

void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e bt656ch_det_en);

void HalVif_BT656InputSelect(VIF_CHANNEL_e nPhyChn, u32 bt656_input_sel);

void HalVif_SensorSWReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_IFStatusReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_SensorReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_SensorPowerDown(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_SensorChannelEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_HDRen(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_HDRSelect(VIF_CHANNEL_e nPhyChn, VIF_HDR_SOURCE_e src);

VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

u32 HalVif_GetSensorMask(VIF_CHANNEL_e nPhyChn);

void HalVif_SensorFormatGroup(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_PIXEL_BIT_SHIFT_e ePixelBitShift, VIF_SENSOR_BIT_MODE_e mode, VIF_SENSOR_FORMAT_e format);

void HalVif_SensorBitSwap(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorRgbIn(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_INPUT_FORMAT_e format);

void HalVif_SensorHsDly(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_HS_DELAY_e delay);

void HalVif_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask);

u16 HalVif_IrqMaskGet(VIF_CHANNEL_e nPhyChn);

void HalVif_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask);

void HalVif_IrqClr1(VIF_CHANNEL_e nPhyChn, u32 mask);

void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e nPhyChn, u32 LineCnt);

void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e nPhyChn, u32 LineCnt);

u32 HalVif_IrqFinalStatus(VIF_CHANNEL_e nPhyChn);

void HalVif_SelectSource(VIF_CHANNEL_e nPhyChn, VIF_CHANNEL_SOURCE_e src);

void HalVif_Crop(VIF_CHANNEL_e nPhyChn, u32 x, u32 y, u32 width, u32 height);

void HalVif_SetPclkSource(VIF_CHANNEL_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating);

void HalVif_SetMCLK(u32 nSNRPadID, u8 nGating, u32 nMclk);

s32 HalVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);

void HalVif_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask);

void HalVif_ITU_TDM_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask);

void HalVif_ITU_TDM_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask);

u16 HalVif_ITU_TDM_IrqMaskGet(VIF_CHANNEL_e nPhyChn);

void HalVif_ITU_TDM_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask);

u32 HalVif_ITU_TDM_IrqFinalStatus(VIF_CHANNEL_e nPhyChn);

void HalVif_GetVifInfo(VIF_CHANNEL_e nPhyChn, VifInfo_t *info);

void HalVif_FrameStartIrqMask(u16 ch_bitmask, u8 on_off);

void HalVif_FrameStartIrqClr(u16 ch_bitmask);

void HalVifSetAllPadIn(u32 nGroup, u32 nMode);

void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode);

u8 HalVifGetVifSnrPadMode(u8 nModeId);

void HalVifSetMCLKSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport);

void HalVif_BT656SE1MX(u32 group);

void HalVif_BT656DE1MX(u32 group);

void HalVif_BT656DE2MX(u32 group);

void HalVif_BT656SE2MX(u32 group);

void HalVif_BT656DE4MX(u32 group);

void HalVif_BT656SE4MX(u32 group);

void HalVif_ParallelPclkSrc(u32 nGroup, u32 nChn);

void HalVif_LiSt(VIF_CHANNEL_e nPhyChn, u32 line);

void HalVif_LiCh(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_LiModeEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);

void HalVif_LiEnd(VIF_CHANNEL_e nPhyChn, u32 line);

s32 HalVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);

int HalVif_ShowInfo(VIF_CHANNEL_e nPhyChn, char *sBuf, unsigned int nStrLen);

int HalVif_GetInfo(VIF_CHANNEL_e nPhyChn, HalVifInfo_t *pInfo);

void HalVif_ITU_SetPadEnable(u32 group, VIF_ONOFF_e OnOff);

void HalVif_ITU_TDMEnable(u32 group, VIF_ONOFF_e OnOff);

void HalVif_ITU_TDMConfig(u32 group, Vif_BT656_CHANNELMode_e nVcMode, VIF_BT656_CLKEDGE_e edge_mode);

void HalVif_ITU_TDM_UVSwap(VIF_CHANNEL_e nPhyChn, u32 enable);

void HalVif_ITU_TDM_YCOutSwap(VIF_CHANNEL_e nPhyChn, u32 enable);

int HalVif_ITU_TDM_GetYCOutSwap(VIF_CHANNEL_e nPhyChn);

void HalVif_FIFOMUXSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn);

void HalVif_FIFOVCEnable(u32 u32DevGroup, u32 u32VCEn);

void HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_e nPhyChn, u32 u32Pipe, VIF_ONOFF_e OnOff);

void HalVif_FrameMask(VIF_CHANNEL_e nPhyChn, VIF_FrameRate_e u32Chnfps);

int HalVif_CheckOTPPipeCapability(u32 nVifPipe);

int HalVif_CheckOTPPortCapability(u32 nVifPort);

#endif
