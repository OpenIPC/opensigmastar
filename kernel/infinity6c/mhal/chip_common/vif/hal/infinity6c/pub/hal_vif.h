#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_VIF_H_

#include "cam_os_wrapper.h"
#include "hal_vif_reg.h"
#include "vif_datatype.h"
#include <linux/types.h>

s32 HalVifSetChnBaseAddr(VifChannel_e nPhyChn);

void HalVifSetHandle(VifHandleId_e nHandleId, uintptr_t nHandle);

uintptr_t HalVifGetHandle(VifHandleId_e nHandleId);

u32 HalVifGetHandleSize(VifHandleId_e nHandleId);

u32 HalVifGetHandleBasePa(VifHandleId_e nHandleId);

s32 HalVifPhyChn2ChnId(u32 nPhyChn, u32 *nChnID);

s32 HalVifChnID2DevId(u32 nChnID, u32 *nDevID);

s32 HalVifDevId2ChnId(u32 nVifDev, u32 *nVifChn);

s32 HalVifDevId2GroupId(u32 nVifDev, u32 *nVifGroup);

s32 HalVifGroupId2DevId(u32 nVifGroup, u32 *nVifDev);

s32 HalVifGetChnBySnrPadId(u32 nSNRPadID, u32 *nPhyChn);

s32 HalVifGetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID);

s32 HalVifGetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID);

s32 HalVifGetPipePort2IsrCbId(u32 nPipeID, u32 nPortID, VifIsrType_e IsrType, u32 *IsrcbID);

void HalVifCropEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifBt656HorizontalCropSize(VifChannel_e nPhyChn, u32 bt656_horizontal_crop_size);

void HalVifBt656VsDelay(VifChannel_e nPhyChn, VifBt656VsyncDelay_e bt656_vs_delay);

void HalVifBt656ChannelDetectEnable(VifChannel_e nPhyChn, VifOnOff_e bt656ch_det_en);

void HalVifBt656InputSelect(VifChannel_e nPhyChn, u32 bt656_input_sel);

void HalVifSensorSwReset(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifIfStatusReset(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifSensorReset(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff);

void HalVifSensorPowerDown(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff);

void HalVifSensorChannelEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff);

VifChannel_e HalVifGetRealTimePipeSourceInfo(u32 nVifPipe);

VifOnOff_e HalVifSensorMask(VifChannel_e nPhyChn, VifOnOff_e OnOff);

u32 HalVifGetSensorMask(VifChannel_e nPhyChn);

void HalVifSensorMaskSel(VifChannel_e nPhyChn, u8 u8Mode);

void HalVifSensorFormatGroup(VifChannel_e nPhyChn, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format);

void HalVifSensorBitSwap(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifSensorHsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);

void HalVifSensorVsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);

void HalVifSensorHsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);

void HalVifSensorVsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);

void HalVifSensorRgbIn(VifChannel_e nPhyChn, VifSensorInputFormat_e format);

void HalVifSensorYc16Bit(VifChannel_e nPhyChn, VifSensorYcInputFormat_e format);

void HalVifSensorHsDly(VifChannel_e nPhyChn, VifSensorHsDelay_e delay);

void HalVifVif2IspLineCnt0(VifChannel_e nPhyChn, u32 LineCnt);

void HalVifVif2IspLineCnt1(VifChannel_e nPhyChn, u32 LineCnt);

void HalVifSelectSource(VifChannel_e nPhyChn, VifChannelSource_e src);

void HalVifCrop(VifChannel_e nPhyChn, u32 x, u32 y, u32 width, u32 height);

void HalVifSetPclkSource(VifChannel_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating);

void HalVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nGating, u32 nMclk);

s32 HalVifQueryMclk(u32 nSNRPadID, u32 nMclk);

void HalVifItuTdmIrqMask(VifChannel_e nPhyChn, u16 mask);

void HalVifItuTdmIrqUnMask(VifChannel_e nPhyChn, u16 mask);

u16 HalVifItuTdmIrqMaskGet(VifChannel_e nPhyChn);

void HalVifItuTdmIrqClr(VifChannel_e nPhyChn, u32 mask);

u32 HalVifItuTdmIrqFinalStatus(VifChannel_e nPhyChn);

void HalVifGetVifInfo(VifChannel_e nPhyChn, VifInfo_t *info);

void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode);

u8 HalVifGetDualSnrBind(u32 *SnrPad0, u32 *SnrPad1);

u8 HalVifGetDualSnrConfig(VifDualSnrPWMConfig_e nConfig);

void HalVifSetMclkSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport);

void HalVifBt656PclkSrc(u32 group);

void HalVifParallelPclkSrc(u32 nGroup, u32 nChn);

void HalVifLiCh(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifLiModeEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);

s32 HalVifSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara);

void HalVifMaskFifoVsync(u32 u32AFifo, VifOnOff_e OnOff);

int HalVifShowInfo(VifChannel_e nPhyChn, char *sBuf, unsigned int nStrLen);

int HalVifGetInfo(VifChannel_e nPhyChn, HalVifInfo_t *pInfo);

void HalVifItuSetPadEnable(u32 group, VifOnOff_e OnOff);

void HalVifItuTdmEnable(u32 group, VifOnOff_e OnOff);

void HalVifItuTdmConfig(u32 group, VifBt656ChannelMode_e nVcMode, VifBt656ClkEdge_e edge_mode);

void HalVifItuTdmUvSwap(VifChannel_e nPhyChn, u32 enable);

void HalVifItuTdmYcOutSwap(VifChannel_e nPhyChn, u32 enable);

int HalVifItuTdmGetYcOutSwap(VifChannel_e nPhyChn);

void HalVifFifoMerge(u32 u32DevGroup, u32 u32MergeEn);

void HalVifFifoMuxSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn);

s32 HalVifGetAfifoIDByDevID(u32 nVifDev, u32 *nFifo);

u32 HalVif_GetFifoVifSel(u32 u32AFFO);

u32 HalVif_DevGetFifoMergeStatus(u32 AFifoID);

void HalVifFifoVcEnable(u32 u32DevGroup, u32 u32VCEn);

void HalVifVcMux2PipeSelectMask(VifChannel_e nPhyChn, u32 u32Pipe, VifOnOff_e OnOff, VifAFifoType_e eAFifoType);

void HalVifFrameMask(VifChannel_e nPhyChn, VifFrameRate_e u32Chnfps);

u32 HalVifGetSwWdmaDoneStatus(u32 u32Pipe);

void HalVifClearSwWdmaDoneStatus(u32 u32Pipe);

s32 HalVifCheckPortWorkMode(u32 nVifPipe, u32 nVifPort, u32 nWorkMode);

void HalVifPatTgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifPatDgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifPatSensorArray(VifChannel_e nPhyChn, VifBayerMode_e bayer);

void HalVifPatDeRate(VifChannel_e nPhyChn, int rate);

void HalVifPatFdEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);

void HalVifPatImgWidthM1(VifChannel_e nPhyChn, u32 width);

void HalVifPatImgHeightM1(VifChannel_e nPhyChn, u32 height);

void HalVifPatVsLine(VifChannel_e nPhyChn, u32 line);

void HalVifPatHsPxl(VifChannel_e nPhyChn, u32 pixel);

void HalVifPatHblank(VifChannel_e nPhyChn, u32 blankTime);

void HalVifPatVblank(VifChannel_e nPhyChn, u32 blankTime);

void HalVifPatBlkWidthM1(VifChannel_e nPhyChn, u32 width);

void HalVifPatBlkHeightM1(VifChannel_e nPhyChn, u32 height);

void HalVifPatColorInitIdx(VifChannel_e nPhyChn, u32 colorBarIndex);

void HalVifPatColorPercent(VifChannel_e nPhyChn, u32 colorPercent);

void HalVifPatFrmChgRate(VifChannel_e nPhyChn, u32 changeRate);

void HalVifPatFrmChgX(VifChannel_e nPhyChn, u32 shiftPixel);

void HalVifPatFrmChgY(VifChannel_e nPhyChn, u32 shiftPixel);

void HalVifPatTestYcSwap(VifChannel_e nPhyChn, u32 swap);

void HalVifPatternGenPclkSrc(u32 group);

void HalVifPatDgen4PMode(VifChannel_e nPhyChn, u32 nEnable);

#endif
