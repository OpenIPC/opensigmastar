#ifndef _IMPL_VIF_DRV_PUB_DRV_VIF_API_H_
#define _IMPL_VIF_DRV_PUB_DRV_VIF_API_H_

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "mi_common_datatype.h"

s32 DRV_VIF_Init(void);

s32 DRV_VIF_Deinit(void);

s32 DRV_VIF_GetDrvCap(DRV_VIF_ResType_e eType, u32 res_id, void *resource);

s32 DRV_VIF_InputCfg(u32 input_id, DRV_VIF_InputCfg_t input_cfg);

s32 DRV_VIF_SensorCfg(u32 input_id, DRV_VIF_SensorCfg_t sensor_cfg);

s32 DRV_VIF_EnableInput(u32 input_id);

s32 DRV_VIF_DisableInput(u32 input_id);

s32 DRV_VIF_ChnCfg(u32 chn_id, DRV_VIF_ChnCfg_t chn_cfg);

s32 DRV_VIF_EnableChn(u32 chn_id);

s32 DRV_VIF_DisableChn(u32 chn_id);

s32 DRV_VIF_QueryChnInfo(u32 chn_id, DRV_VIF_ChnInfoType_e info_type, void *chn_info);

s32 DRV_VIF_OutputCfg(u32 output_id, u32 chn_id, DRV_VIF_OutputCfg_t *output_cfg);

s32 DRV_VIF_EnableOutput(u32 output_id);

s32 DRV_VIF_DisableOutput(u32 output_id);

s32 DRV_VIF_QueryOutputInfo(u32 output_id, DRV_VIF_OutputInfoType_e info_type, void *output_info);

s32 DRV_VIF_QueueBuff(u32 output_id, DRV_VIF_BufConf_t *buff_cfg);

s32 DRV_VIF_QueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info);

s32 DRV_VIF_DequeueBuff(u32 output_id, DRV_VIF_FrameInfo_t *buff_info);

s32 DRV_VIF_StreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync);

s32 DRV_VIF_GetStreamStatus(u32 chn_id, MI_BOOL *bOnOff);

s32 DRV_VIF_PatGenConfig(u32 input_id, DRV_VIF_PatGenCfg_t *tVifPatGen);

s32 DRV_VIF_DataGenEnable(u32 input_id, u8 Enable);

s32 DRV_VIF_VirtualGetDrvCap(DRV_VIF_ResType_e eType, u32 res_id, void *resource);

u32 DRV_VIF_VirtualTransToPhyId(u32 output_id);

s32 DRV_VIF_VirtualOutputCfg(u32 output_id, u32 chn_id, DRV_VIF_OutputCfg_t *output_cfg);

s32 DRV_VIF_VirtualEnableOutput(u32 output_id);

s32 DRV_VIF_VirtualDisableOutput(u32 output_id);

s32 DRV_VIF_VirtualQueryOutputInfo(u32 output_id, DRV_VIF_OutputInfoType_e info_type, void *output_info);

s32 DRV_VIF_VirtualQueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info);

#endif
