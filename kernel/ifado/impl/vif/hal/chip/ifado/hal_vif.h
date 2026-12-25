#ifndef _IMPL_VIF_HAL_CHIP_IFADO_HAL_VIF_H_
#define _IMPL_VIF_HAL_CHIP_IFADO_HAL_VIF_H_

#include "../../pub/hal_vif_datatype_pub.h"
#include "cam_os_wrapper.h"
#include "hal_vif_datatype.h"
#include "hal_vif_wdma.h"

void *HAL_VIF_GetHandle(VifHandleId_e handle_id);

u32 *HAL_VIF_GetChnBaseAddr(u32 chn_id);

u32 HAL_VIF_GetGrpId(u32 subdev_id, VifDeviceType_e dev_type);

void HAL_VIF_SensorSwReset(u32 grp_id, VifOnOff_e OnOff);

void HAL_VIF_SensorChannelEnable(u32 grp_id, VifOnOff_e OnOff);

void *HAL_VIF_GetVif0Reg(void);
void HAL_VIF_SetPclkSource(u32 chn_id, VifPclk_e eClk, u8 inverse, u8 gating);

void HAL_VIF_SelectSource(u32 grp_id, VifGroupSource_e src);

void HAL_VIF_SetPatternGenPclkSrc(u32 grp_id);

void HAL_VIF_Crop(u32 chn_id, u32 x, u32 y, u32 width, u32 height);

void HAL_VIF_CropEnable(u32 chn_id, VifOnOff_e OnOff);

void HAL_VIF_SensorFormatGroup(u32 chn_id, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format);

void HAL_VIF_Vif2IspLineCnt0(u32 chn_id, u32 LineCnt);

void HAL_VIF_Vif2IspLineCnt1(u32 chn_id, u32 LineCnt);

void HAL_VIF_Vif2IspPixCnt(u32 chn_id, u64 PixCnt);

void HAL_VIF_MaskFrameSync(u32 chn_id, VifOnOff_e OnOff);

void HAL_VIF_SensorMask(u32 chn_id, VifOnOff_e OnOff);

u32 HAL_VIF_GetSensorMask(u32 chn_id);

void HAL_VIF_SensorMaskSel(u32 chn_id, u8 u8Mode);

int HAL_VIF_IrqClkEn(u32 grp_id, u32 bEn);

void HAL_VIF_AffMerge(u32 u32AFifoId, u32 u32MergeEn);

void HAL_VIF_GpioSelectWM(VifCmdqIf_t *handle, u32 offset, u32 mask, u32 level);

void HAL_VIF_GpioRead(u32 offset, u32 mask, u32 *value);

void HAL_VIF_FifoMuxSelect(u32 afifo_id, u32 chn_id, u32 u32AllVCEn);

void HAL_VIF_AffReset(u32 afifo_id);

void HAL_VIF_AffClkEnable(u32 afifo_id, u8 nEnable);

void HAL_VIF_PipeCropEnable(u32 pipe, u32 enable);

void HAL_VIF_PipeCrop(u32 pipe, u32 pxl_st, u32 width, u32 line_st, u32 height);

void HAL_VIF_VcMux2PipeSelectMask(u32 pipe_id, u8 OnOff, u32 afifo_id, u32 chn_id, VifAFifoType_e afifo_type);

int HAL_VIF_PipeRawStoreMode(u32 pipe_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode);

s32 HAL_VIF_PipeReset(u32 pipe_id);

u32 HAL_VIF_GetVifToIspRealtimePipe(u32 isp_pipe_id);

void HAL_VIF_SensorHsyncPolarity(u32 chn_id, VifSensorPolarity_e polarity);

void HAL_VIF_SensorVsyncPolarity(u32 chn_id, VifSensorPolarity_e polarity);

void HAL_VIF_SensorHsyncPolarityBt656(u32 chn_id, VifSensorPolarity_e polarity);

void HAL_VIF_SensorVsyncPolarityBt656(u32 chn_id, VifSensorPolarity_e polarity);

void HAL_VIF_SensorRgbIn(u32 chn_id, VifSensorInputFormat_e format);

void HAL_VIF_SensorYc16Bit(u32 chn_id, VifSensorYcInputFormat_e format);

int HAL_VIF_ShowInfo(u32 chn_id, void *m);

int HAL_VIF_GetInfo(u32 chn_id, HalVifInfo_t *pInfo);

void HAL_VIF_ItuTdmEnable(u32 group, VifOnOff_e OnOff);

void HAL_VIF_PatTgenEn(u32 grp_id, VifOnOff_e OnOff);

void HAL_VIF_PatDgenEn(u32 grp_id, VifOnOff_e OnOff);

void HAL_VIF_PatSensorArray(u32 grp_id, VifBayerMode_e bayer);

void HAL_VIF_PatDeRate(u32 grp_id, int rate);

void HAL_VIF_PatDgen4PMode(u32 grp_id, u32 nEnable);

void HAL_VIF_PatGenInit(u32 grp_id, VifPatInfoParam_t *tVifPatInfo);

void HAL_VIF_PatternGenPclkSrc(u32 grp_id);

void HAL_VIF_ParallelPclkSrc(u32 grp_id);

void HAL_VIF_FifoMuxSelectWM(VifCmdqIf_t *handle, u32 afifo_id, u32 chn_id, u32 u32AllVCEn);

#endif
