#ifndef _DRV_VIF_API_H_
#define _DRV_VIF_API_H_

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;
typedef struct DRV_VIF_SensorCfg_s DRV_VIF_SensorCfg_t;
typedef struct DRV_VIF_BufConf_s VifBufConf_t;
typedef struct DRV_VIF_ChnCfg_s VifChnCfg_t;
typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;
typedef struct DRV_VIF_InputCfg_s VifInputCfg_t;
typedef struct DRV_VIF_OutputCfg_s VifOutputCfg_t;
typedef struct DRV_VIF_PatGenCfg_s VifPatGenCfg_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_vif_ai_datatype.h"
#include "hal_vif_sta_datatype.h"
#include "mi_common_datatype.h"

s32 DRV_VIF_Init(VifPMStatus_e ePmStatus);

s32 DRV_VIF_Deinit(VifPMStatus_e ePmStatus);

s32 DRV_VIF_SensorCfg(u32 input_id, DRV_VIF_SensorCfg_t sensor_cfg);

s32 DRV_VIF_VirtGetDrvCap(VifResType_e eType, u32 res_id, void *resource);

s32 DRV_VIF_VirtInputCfg(u32 input_id, VifInputCfg_t input_cfg);

s32 DRV_VIF_VirtEnableInput(u32 input_id);

s32 DRV_VIF_VirtDisableInput(u32 input_id);

s32 DRV_VIF_VirtChnCfg(u32 virt_chn_id, VifChnCfg_t chn_cfg);

s32 DRV_VIF_VirtEnableChn(u32 chn_id);

s32 DRV_VIF_VirtDisableChn(u32 chn_id);

s32 DRV_VIF_VirtOutputCfg(u32 virt_output_id, u32 virt_chn_id, VifOutputCfg_t *output_cfg);

s32 DRV_VIF_VirtEnableOutput(u32 output_id);

s32 DRV_VIF_VirtDisableOutput(u32 output_id);

s32 DRV_VIF_VirtQueryOutputInfo(u32 output_id, VifOutputInfoType_e info_type, void *output_info);

s32 DRV_VIF_VirtQueryStsInfo(u32 output_id, VifFramesInfo_t *buff_info);

s32 DRV_VIF_VirtQueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info);

s32 DRV_VIF_VirtStreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync);

s32 DRV_VIF_VirtGetStreamStatus(u32 chn_id, MI_BOOL *bOnOff);

s32 DRV_VIF_CheckQueueRoom(u32 output_id);
s32 DRV_VIF_QueueBuff(u32 output_id, VifBufConf_t *buff_cfg);

s32 DRV_VIF_PatGenConfig(u32 input_id, VifPatGenCfg_t *tVifPatGen);

s32 DRV_VIF_DataGenEnable(u32 input_id, u8 Enable);

void DRV_VIF_FreePipe(u8 outputId);

int DRV_VIF_GetAiPipeMsg(DRV_VIF_AiPipeParam_t stPipeParam, DRV_VIF_AiPipeMsg_t *pstPipeMsg);

s32 DRV_VIF_GetMetaDataSize(MI_U8 u8DevId, MI_U32 *pu32MetaDataSize);

s32 DRV_VIF_CfaTransSet(u32 snr_pad, u8 cfa_en, u8 out_bayer_id);

void DRV_VIF_CfaTransSetToReg(u32 outputid);

s32 DRV_VIF_GetDrvCap(VifResType_e eType, u32 res_id, void *resource);

s32 DRV_VIF_InputCfg(u32 input_id, VifInputCfg_t input_cfg);

s32 DRV_VIF_EnableInput(u32 input_id);

s32 DRV_VIF_DisableInput(u32 input_id);

s32 DRV_VIF_ChnCfg(u32 chnId, VifChnCfg_t chn_cfg);

s32 DRV_VIF_EnableChn(u32 chnId);

s32 DRV_VIF_DisableChn(u32 chnId);

s32 DRV_VIF_QueryChnInfo(u32 chnId, VifChnInfoType_e info_type, void *chn_info);

s32 DRV_VIF_OutputCfg(u32 output_id, u32 chnId, VifOutputCfg_t *output_cfg);

s32 DRV_VIF_EnableOutput(u32 output_id);

s32 DRV_VIF_DisableOutput(u32 output_id);

s32 DRV_VIF_QueryOutputInfo(u32 output_id, VifOutputInfoType_e info_type, void *output_info);

s32 DRV_VIF_QueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info);

s32 DRV_VIF_QueryStsInfo(u32 output_id, VifFramesInfo_t *buff_info);

s32 DRV_VIF_DequeueBuff(u32 output_id, VifFrameInfo_t *buff_info);

s32 DRV_VIF_StreamOnOff(u32 chnId, MI_BOOL bOnOff, MI_BOOL bFrameSync);

s32 DRV_VIF_GetStreamStatus(u32 chnId, MI_BOOL *bOnOff);

s32 DRV_VIF_VirtQueryInputInfo(u32 input_id, VifInputInfoType_e info_type, VifInputInfo_t *input_info);

s32 DRV_VIF_VirtQueryChnInfo(u32 chn_id, VifChnInfoType_e info_type, void *chn_info);

s32 DRV_VIF_IqParamSet(u8 nSensorPad, VIF_IqCfg_t *iqcfg);

s32 DRV_VIF_NormalWdmaCfg(u16 wdma_id, u16 width, u16 height, VIF_DATAPRECISION in_prec);

s32 DRV_VIF_NormalWdmaQueueBuff(u16 wdma_id, u64 addr, u16 multi_push_en);

s32 DRV_VIF_StaWdmaQueueBuff(u8 ae_pipe, u8 af_pipe, u64 phy_addr_ae, u64 phy_addr_af, u32 ae_size, u32 af_size);

s32 DRV_VIF_MultiPushSet(VIF_MultiPush_t cfg);

s32 DRV_VIF_GetAiPathCfg(DRV_VIF_AiCfgDesc_t cfg_desc, DRV_VIF_AiPathCfg_t *ai_cfg);

void DRV_VIF_SetStaRegUpdateMode(VIF_StaUpdateCfg_t *sta_cfg);

s32 DRV_VIF_StaSetUpdate(void *pIspVifStaParam);

void DRV_VIF_SaclerDownSet(u16 wdma_id, scalercfg_t *cfg);

void DRV_VIF_Log12to8Set(u16 wdma_id, log12to8cfg_t *cfg);

s32 DRV_VIF_ObcParamSet(u32 snr_pad, VifAeObcGain_t *ae_obc_cfg, VifAfObcGain_t *af_obc_cfg);

int DRV_VIF_PipeLogicIdToPhyId(u8 logic_id, u8 *phy_id);

#endif
