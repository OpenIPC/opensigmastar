#ifndef _IMPL_VIF_DRV_PUB_DRV_VIF_API_H_
#define _IMPL_VIF_DRV_PUB_DRV_VIF_API_H_

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "mi_common_datatype.h"

s32 DRV_VIF_Init(void);

s32 DRV_VIF_Deinit(void);

s32 DRV_VIF_VirtGetDrvCap(DRV_VIF_ResType_e eType, u32 res_id, void *resource);

s32 DRV_VIF_SensorCfg(u32 input_id, DRV_VIF_SensorCfg_t sensor_cfg);

s32 DRV_VIF_VirtInputCfg(u32 input_id, DRV_VIF_InputCfg_t input_cfg);

s32 DRV_VIF_VirtEnableInput(u32 input_id);

s32 DRV_VIF_VirtDisableInput(u32 input_id);

s32 DRV_VIF_VirtQueryInputInfo(u32 input_id, void *input_info);

s32 DRV_VIF_VirtChnCfg(u32 chn_id, DRV_VIF_ChnCfg_t chn_cfg);

s32 DRV_VIF_VirtEnableChn(u32 chn_id);

s32 DRV_VIF_VirtDisableChn(u32 chn_id);

s32 DRV_VIF_VirtQueryChnInfo(u32 chn_id, DRV_VIF_ChnInfoType_e info_type, void *chn_info);

s32 DRV_VIF_VirtStreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync);

s32 DRV_VIF_VirtGetStreamStatus(u32 chn_id, MI_BOOL *bOnOff);

s32 DRV_VIF_VirtOutputCfg(u32 output_id, u32 chn_id, DRV_VIF_OutputCfg_t *output_cfg);

s32 DRV_VIF_VirtEnableOutput(u32 output_id);

s32 DRV_VIF_VirtDisableOutput(u32 output_id);

s32 DRV_VIF_VirtQueryOutputInfo(u32 output_id, DRV_VIF_OutputInfoType_e info_type, void *output_info);

s32 DRV_VIF_VirtQueryBuffInfo(u32 output_id, DRV_VIF_FrameInfoList_t *buff_info);

s32 DRV_VIF_QueueBuff(u32 output_id, DRV_VIF_BufConf_t *buff_cfg);

s32 DRV_VIF_StreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync);

s32 DRV_VIF_GetStreamStatus(u32 chn_id, MI_BOOL *bOnOff);

s32 DRV_VIF_PatGenConfig(u32 input_id, DRV_VIF_PatGenCfg_t *tVifPatGen);

s32 DRV_VIF_DataGenEnable(u32 input_id, u8 Enable);

#endif
