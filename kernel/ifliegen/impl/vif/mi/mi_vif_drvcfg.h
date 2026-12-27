#ifndef _MI_VIF_DRVCFG_H_
#define _MI_VIF_DRVCFG_H_

typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_GroupAttr_s MI_VIF_GroupAttr_t;
typedef struct MI_VIF_IMPL_BuffInfo_s MI_VIF_IMPL_BuffInfo_t;
typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct DRV_VIF_OutputStat_s VifOutputStat_t;

#include "drv_sensor_if.h"
#include "drv_vif_datatype.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

MI_S32 MI_VIF_DRVCFG_Init(VifPMStatus_e ePmStatus);

MI_S32 MI_VIF_DRVCFG_Deinit(VifPMStatus_e ePmStatus);

MI_S32 MI_VIF_DRVCFG_StreamOnOff(MI_VIF_DEV devId, MI_BOOL bOnOff, MI_BOOL bCheckStatus);

MI_S32 MI_VIF_DRVCFG_PortEnable(MI_VIF_DEV devId, MI_VIF_PORT portld);

MI_S32 MI_VIF_DRVCFG_PortDisable(MI_VIF_DEV devId, MI_VIF_PORT portld);

MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV devId, MI_VIF_PORT portld);

MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV devId, MI_VIF_PORT portld, MI_VIF_IMPL_BuffInfo_t *ptFbInfo);

MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32OutputId, MI_VIF_PORT u32PortId, VifOutputStat_t *pstStat);

MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP groupId);

MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP groupId);

MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP groupId);

MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV devId);

MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV devId);

MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32Group);

MI_S32 MI_VIF_DRVCFG_Resume(MI_VIF_DEV devId);

MI_S32 MI_VIF_DRVCFG_Suspend(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_ExitPreSuspend(MI_VIF_DEV devId);

MI_S32 MI_VIF_DRVCFG_PreSuspend(MI_VIF_DEV devId);

void MI_VIF_DRVCFG_GetSensorStatus(MI_VIF_DEV devId, MI_U32 *status);

int MI_VIF_DRVCFG_GetAiPipeId(DRV_VIF_AiPipeParam_t stPipeParam, DRV_VIF_AiPipeMsg_t *pstPipeMsg);

MI_S32 MI_VIF_DRVCFG_GetMetaDataSize(MI_VIF_DEV u8DevId, MI_U32 *pu32MetaDataSize);

void MI_VIF_DRVCFG_FreePipe(MI_U8 outputId);

void MI_VIF_DRVCFG_BufferFmtCorrect(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_BOOL bWdmaDone);

MI_S32 MI_VIF_DRVCFG_SensorSTR(MI_SNR_PMStatus_e eType, MI_VIF_GROUP groupId, MI_VIF_DEV devId);

void MI_VIF_DRVCFG_DualSensorSTR(MI_SNR_PMStatus_e eType, MI_VIF_DEV devId);

MI_S32 MI_VIF_DRVCFG_GetStreamStatus(MI_VIF_DEV DevId, MI_BOOL *bStreamStatus);

MI_S32 MI_VIF_DRVCFG_GetFrameCnt(MI_U8 vifGroupId, MI_U64 *frameStartCnt);

MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_DEV DevId, MI_U32 u32OutputId, DRV_VIF_FrameInfo_t *pstDrvFrameInfo);

MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32InputId, MI_BOOL bEnable);

#endif
