#ifndef _HAL_VIF_IF_H_
#define _HAL_VIF_IF_H_

typedef struct VifSubdev_s VifSubdev_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_vif_ai_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_sta_datatype.h"
#include "hal_vif_wdma.h"
#include "mi_common_datatype.h"

u32 HAL_VIF_IfGetDevNum(VifDeviceType_e dev_type);

s32 HAL_VIF_IfInit(void);

void HAL_VIF_IfDeInit(void);

void HAL_VIF_IfSubdevInit(VifSubdev_t *sd);

void HAL_VIF_IfSubdevDeInit(VifSubdev_t *sd);

int HAL_VIF_IfIqParamSet(u8 snrpad, VIF_IqCfg_t *cfg);

void HAL_VIF_IfSaclerDownSet(u16 wdmaId, scalercfg_t *cfg);

void HAL_VIF_IfLog12to8Set(u16 wdmaId, log12to8cfg_t *cfg);

s32 HAL_VIF_IfNormalWdmaCfg(u16 wdmaId, u16 width, u16 height, VifIspDataPrecision_e in_prec);

s32 HAL_VIF_IfNormalWdmaQueueBuff(u16 wdmaId, u64 addr, u16 multi_push_en);

int HAL_VIF_IfGetAiPipeMsg(DRV_VIF_AiPipeParam_t stPipeParam, VifAiPipeMsg_t *pst_pipe_msg);

s32 HAL_VIF_IfGetAiPathCfg(DRV_VIF_AiCfgDesc_t cfg_desc, DRV_VIF_AiPathCfg_t *ai_cfg);

int HAL_VIF_IfSnrPadToPipeId(u16 sensorPad, u8 *pipeCnt, u8 *pipeId);

void HAL_VIF_IfPipeIdToSnrPad(u8 pipe_id, u8 *sensor_pad);

s32 HAL_VIF_IfPipeSetCfaTrans(VifSubdev_t *sd, u8 cfa_trans_en, u8 src_format, u8 dst_format);

void HAL_VIF_IfCfaDisable(u8 pipe_id);

void HAL_VIF_IfPipeCfaCfgTabSet(u8 snr_pad, u8 cfa_en, u8 in_bayer_id, u8 out_bayer_id);

void HAL_VIF_IfPipeCfaCfgTabGet(u8 snr_pad, u8 *cfa_en, u8 *in_bayer_id, u8 *out_bayer_id);

s32 HAL_VIF_ObcParamSet(u32 snr_pad, VifAeObcGain_t *ae_obc_cfg, VifAfObcGain_t *af_obc_cfg);

int HAL_VIF_FreePipe(u8 pipeId);

s32 HAL_VIF_IfWdmaCheckRoom(VifSubdev_t *sd);

void HAL_VIF_IfPipePhyIdtoLogicId(u8 *sef_logic_id, u8 *lef_logic_id, u8 sef_phy_id, u8 lef_phy_id, u8 bind_mode, u8 scl_en);

int HAL_VIF_IfPipeLogicIdToPhyId(u8 logic_id, u8 *phy_id);

void HAL_VIF_IfSetStaRegUpdateMode(VIF_StaUpdateCfg_t *sta_cfg);

s32 HAL_VIF_IfStaSetUpdate(void *pIspVifStaParam);

s32 HAL_VIF_IfGetMetaDataSize(u8 u8DevId, MI_U32 *pu32MetaDataSize);

s32 HAL_VIF_IfStaWdmaCfg(void);

s32 HAL_VIF_IfMultiPushSet(VIF_MultiPush_t cfg);

u32 HAL_VIF_IfGetDevCap(u32 dev_id, VifDeviceType_e dev_type);

void HAL_VIF_IfSetPrivOps(VifDeviceType_e dev_type, struct DRV_VIF_SubdevOps_s *ops);

s32 HAL_VIF_IfStaWdmaQueueBuff(VifBufConf_t *buff_cfg);

void HAL_VIF_IfStaParamUpdate(u32 chn_id, VifEventType_e eType, void *pPrivateData);

void HAL_VIF_IfStaParamInit(u32 sensorPad, u32 width, u32 height, DRV_VIF_BindType_e bind_mode);

VifCus3aStaParam_t *HAL_VIF_IfStaParamGet(u32 nSensorPad);

void HAL_VIF_IfStaParamGetAndUpdate(u32 nSensorPad);

int HAL_VIF_IfStaParamSet(u32 u32SensorId, VifCus3aStaParam_t *pVifStaParam);

int HAL_VIF_IfGetCfaDstFmt(u8 pipe, u8 *dst_fmt);

u8 HAL_VIF_IfGrpIdToSnrPad(u8 grp_id);

int HAL_VIF_IfGetCfaEnStatus(u8 pipe, u8 *cfa_en);

#endif
