#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_PUB_HAL_VIF_H_

#include "hal_vif_reg.h"
#include "vif_datatype.h"

int HalVifSetChnBaseAddr(VIF_CHANNEL_e ch);

void HalVifSetHandle(VifHandleId_e nHandleId, unsigned int nHandle);

unsigned int HalVifGetHandle(VifHandleId_e nHandleId);

unsigned int HalVifGetHandleSize(VifHandleId_e nHandleId);

unsigned int HalVifGetHandleBasePA(VifHandleId_e nHandleId);

int HalVif_ChnID2PhyChn(unsigned int nChnID, unsigned int *nPhyChn);

int HalVif_PhyChn2ChnID(unsigned int nPhyChn, unsigned int *nChnID);

int HalVif_ChnID2DevID(unsigned int nChnID, unsigned int *nDevID);

int HalVif_DevID2ChnID(unsigned int nDevID, unsigned int *nChnID);

int HalVif_GetChnBySNRPadID(unsigned int nSNRPadID, unsigned int *nPhyChn);

unsigned char HalVif_Bt656Field(VIF_CHANNEL_e ch);

void HalVif_LineCropStart(VIF_CHANNEL_e ch, unsigned int crop_start);

void HalVif_LineCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end);

void HalVif_PixCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end);

void HalVif_CropEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_PixCropStart(VIF_CHANNEL_e ch, unsigned int crop_start);

void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e ch, unsigned int bt656_horizontal_crop_size);

void HalVif_BT656VSDelay(VIF_CHANNEL_e ch, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay);

void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e bt656ch_det_en);

void HalVif_BT656InputSelect(VIF_CHANNEL_e ch, unsigned int bt656_input_sel);

void HalVif_SensorSWReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_IFStatusReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_SensorReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_SensorPowerDown(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_SensorChannelEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_HDRen(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_HDRSelect(VIF_CHANNEL_e ch, VIF_HDR_SOURCE_e src);

VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

unsigned int HalVif_GetSensorMask(VIF_CHANNEL_e ch);

void HalVif_SensorFormatLeftSht(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_SensorBitSwap(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);

void HalVif_SensorFormat(VIF_CHANNEL_e ch, VIF_SENSOR_FORMAT_e format);

void HalVif_SensorRgbIn(VIF_CHANNEL_e ch, VIF_SENSOR_INPUT_FORMAT_e format);

void HalVif_SensorFormatExtMode(VIF_CHANNEL_e ch, VIF_SENSOR_BIT_MODE_e mode);

void HalVif_SensorHsDly(VIF_CHANNEL_e ch, VIF_SENSOR_HS_DELAY_e delay);

void HalVif_IrqMask(VIF_CHANNEL_e ch, unsigned int mask);

short unsigned int HalVif_IrqMaskGet(VIF_CHANNEL_e ch);

void HalVif_IrqClr(VIF_CHANNEL_e ch, unsigned int mask);

void HalVif_IrqClr1(VIF_CHANNEL_e ch, unsigned int mask);

void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e ch, unsigned int LineCnt);

void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e ch, unsigned int LineCnt);

unsigned int HalVif_IrqFinalStatus(VIF_CHANNEL_e ch);

void HalVif_SelectSource(VIF_CHANNEL_e ch, VIF_CHANNEL_SOURCE_e src);

void HalVif_Crop(VIF_CHANNEL_e ch, unsigned int x, unsigned int y, unsigned int width, unsigned int height);

void HalVif_SetPclkSource(VIF_CHANNEL_e ch, VifPclk_e eClk, unsigned char inverse, unsigned char gating);

void HalVif_SetMCLK(unsigned int nSNRPadID, unsigned char nGating, unsigned int nMclk);

int HalVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk);

void HalVif_IrqUnMask(VIF_CHANNEL_e ch, unsigned int mask);

void HalVif_GetVifInfo(VIF_CHANNEL_e ch, VifInfo_t *info);

void HalVif_FrameStartIrqMask(short unsigned int ch_bitmask, unsigned char on_off);

void HalVif_FrameStartIrqClr(short unsigned int ch_bitmask);

void HalVifSetAllPadIn(unsigned int nGroup, unsigned int nMode);

void HalVifSetVifSnrPadMode(unsigned char nModeId, unsigned char nMode);

void HalVifSetMCLKSupport(unsigned int nSNRPadID, unsigned int nMclk, unsigned char nSupport);

void HalVif_BT656SE1MX(unsigned int nGroup);

void HalVif_BT656DE2MX(unsigned int nGroup);

void HalVif_BT656SE2MX(unsigned int nGroup);

void HalVif_ParallelPclkSrc(unsigned int nGroup, unsigned int nChn);

void HalVif_LiSt(VIF_CHANNEL_e ch, unsigned int line);

void HalVif_LiCh(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_LiModeEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);

void HalVif_LiEnd(VIF_CHANNEL_e ch, unsigned int line);

int HalVif_SetIOPad(unsigned int nSNRPadID, unsigned int eBusType, unsigned int nPara);

int HalVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);

int HalVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pInfo);

#endif
