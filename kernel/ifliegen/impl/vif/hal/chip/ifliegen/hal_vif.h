#ifndef _HAL_VIF_H_
#define _HAL_VIF_H_

typedef struct DRV_VIF_DrvVifRegDumpOpt_s DRV_VIF_DrvVifRegDumpOpt_t;
typedef struct HAL_VIF_CmdqIf_s VifCmdqIf_t;

#include "cam_os_wrapper.h"
#include "drv_vif_common.h"
#include "hal_vif_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_wdma.h"

void *HAL_VIF_GetHandle(VifHandleId_e handle_id);

u32 *HAL_VIF_GetChnBaseAddr(u32 chnId);

u32 HAL_VIF_GetGrpId(u32 subdev_id, VifDeviceType_e dev_type);

void HAL_VIF_SensorSwReset(u32 grpId, VifOnOff_e OnOff);

void HAL_VIF_SensorChannelEnable(u32 grpId, VifOnOff_e OnOff);

void HAL_VIF_SetPclkSource(u32 group, VifPclk_e eClk, u8 inverse, u8 gating);

void HAL_VIF_GetPclkSource(u32 grp_id, VifGroupSource_e intf, VifPclk_e *eClk);

void HAL_VIF_SelectSource(u32 grpId, VifGroupSource_e src);

void HAL_VIF_Crop(u32 chnId, u32 x, u32 y, u32 width, u32 height);

void HAL_VIF_CropEnable(u32 chnId, VifOnOff_e OnOff);

void HAL_VIF_SensorFormatGroup(u32 chnId, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format);

void HAL_VIF_Vif2IspLineCnt0(u32 chnId, u32 LineCnt);

void HAL_VIF_Vif2IspLineCnt1(u32 chnId, u32 LineCnt);

void HAL_VIF_Vif2IspPixCnt(u32 chnId, u64 PixCnt);

void HAL_VIF_MaskFrameSync(u32 chnId, VifOnOff_e OnOff);

void HAL_VIF_SensorMask(u32 chnId, VifOnOff_e OnOff);

u32 HAL_VIF_GetSensorMask(u32 chnId);

void HAL_VIF_SensorMaskSel(u32 chnId, u8 u8Mode);

int HAL_VIF_IrqClkEn(u32 grpId, u32 bEn);

void HAL_VIF_AffMerge(u32 u32AFifoId, u32 u32MergeEn);

void HAL_VIF_FifoMuxSelect(u32 afifo_id, u32 chnId, u32 u32AllVCEn);

void HAL_VIF_FifoMuxSelectWM(VifCmdqIf_t *handle, u32 afifo_id, u32 chn_id, u32 u32AllVCEn);

void HAL_VIF_AffReset(u32 afifo_id);

void HAL_VIF_AffClkEnable(u32 afifo_id, u8 nEnable);

void HAL_VIF_PipeCropEnable(u32 pipe, u32 enable);

void HAL_VIF_PipeCrop(u32 pipe, u32 pxl_st, u32 width, u32 line_st, u32 height);

void HAL_VIF_VcMux2PipeSelectMask(u32 pipe_id, u8 OnOff, u32 afifo_id, u32 chnId, VifAFifoType_e afifo_type);

int HAL_VIF_PipeRawStoreMode(u32 pipe_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode);

s32 HAL_VIF_PipeReset(u32 pipe_id);

void HAL_VIF_CfaTransEnable(u8 IspDevId, void *pCmdqIfHnd, u32 pipe, u32 enable);

void HAL_VIF_CfaTransFormatSet(u8 IspDevId, void *pCmdqIfHnd, u32 pipe, u8 src_format, u8 dst_format);

void HAL_VIF_GetPipeRawFetchMode(void);

u32 HAL_VIF_GetVifToIspRealtimePipe(u32 isp_pipe_id);

u32 HAL_VIF_RealtimeToIspCfg(u32 pipe_id, u32 nEn);

void HAL_VIF_RealtimeToSclCfg(WINDOW_SIZE size, u32 nEn);

u32 HAL_VIF_GetVifToSclRealtimePipe(u32 isp_pipe_id);

void HAL_VIF_SensorHsyncPolarity(u32 chnId, VifSensorPolarity_e polarity);

void HAL_VIF_SensorVsyncPolarity(u32 chnId, VifSensorPolarity_e polarity);

void HAL_VIF_SensorHsyncPolarityBt656(u32 chnId, VifSensorPolarity_e polarity);

void HAL_VIF_SensorVsyncPolarityBt656(u32 chnId, VifSensorPolarity_e polarity);

void HAL_VIF_SensorRgbIn(u32 chnId, VifSensorInputFormat_e format);

void HAL_VIF_SensorYc16Bit(u32 chnId, VifSensorYcInputFormat_e format);

void HAL_VIF_ItuTdmEnable(u32 group, VifOnOff_e OnOff);

void HAL_VIF_PatTgenEn(u32 grpId, VifOnOff_e OnOff);

void HAL_VIF_PatDgenEn(u32 grpId, VifOnOff_e OnOff);

void HAL_VIF_PatSensorArray(u32 grpId, VifBayerMode_e bayer);

void HAL_VIF_PatDeRate(u32 grpId, int rate);

void HAL_VIF_PatDgen4PMode(u32 grpId, u32 nEnable);

void HAL_VIF_PatGenInit(u32 grpId, VifPatInfoParam_t *tVifPatInfo);

void HAL_VIF_HdrModeEn(u32 grp_id, u8 nHdrMode);

void HAL_VIF_HdrVsyncModeSet(u32 grpId, u8 nVsyncMode);

void HAL_VIF_HdrColorIndex(u32 grpId, u8 nF2ColorIndex);

void HAL_VIF_HdrOffsetSet(u32 grpId, u8 nOffsetLines);

int HAL_VIF_GetCfaDstFmt(u8 pipe, u8 *dst_fmt);

int HAL_VIF_GetCfaEnStatus(u8 pipe, u8 *en);

void HAL_VIF_RegDump(DRV_VIF_DrvVifRegDumpOpt_t *p_opt);

#endif
