#ifndef _MI_VIF_IMPL_H_
#define _MI_VIF_IMPL_H_

typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_DevPortStat_s MI_VIF_DevPortStat_t;
typedef struct MI_VIF_VIFDevStatus_s MI_VIF_DevStatus_t;
typedef struct MI_VIF_GroupAttr_s MI_VIF_GroupAttr_t;
typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct MI_VIF_IMPL_InternalCallBackParam_s MI_VIF_IMPL_InternalCallBackParam_t;
typedef struct MI_VIF_OutputPortAttr_s MI_VIF_OutputPortAttr_t;

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"
#include "drv_vif_datatype.h"

MI_S32 MI_VIF_IMPL_DisableHwTimer(MI_U32 u32DevId);

MI_S32 MI_VIF_IMPL_HwTimerHandler(void *pData);

void MI_VIF_IMPL_BuffDoneCheck(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_U32 OutputId);

MI_S32 MI_VIF_IMPL_PortCfg(MI_VIF_DEV devId, MI_VIF_PORT portId);

MI_S32 MI_VIF_IMPL_StreamOnOff(MI_VIF_DEV devId, MI_BOOL bOnOff);

MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP groupId, MI_BOOL bForce);

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_SetDevGroupAttr(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV devId);

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV devId);

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV devId, MI_VIF_DevStatus_t *pstVifDevStatus);

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT portId);

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT portId);

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_DevPortStat_t *pstStat);

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV devId, MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam);

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV devId, MI_VIF_IMPL_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_VIF_IMPL_CustFunction(MI_VIF_DEV devId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData);

MI_S32 MI_VIF_IMPL_Init(void);

MI_S32 MI_VIF_IMPL_DeInit(void);

MI_S32 MI_VIF_IMPL_Insmod(void);

MI_S32 MI_VIF_IMPL_Rmmod(void);

void MI_VIF_IMPL_SleepModeParamUpdate(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_VIF_IMPL_MonitorSensor(MI_VIF_DEV DevId, MI_BOOL bENABLE);

MI_S32 MI_VIF_IMPL_EnableHwTimer(MI_U8 u8DevId);

void MI_VIF_IMPL_ChnEventCallback(u32 u32DrvChnId, VifEventType_e eType, void *pPrivateData);

void MI_VIF_IMPL_OutputEventCallback(u32 u32OutputId, VifFrameEventType_e eType, void *pPrivateData);

void MI_VIF_IMPL_TimerFunc(void *data);

MI_S32 MI_VIF_IMPL_GroupCfg(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_DevCfg(MI_VIF_DEV devId, MI_VIF_DevAttr_t *stDevAttr);

void MI_VIF_IMPL_MonitorPorc(void *data, int pDataSize);

int MI_VIF_IMPL_ResumeEarly(void);

int MI_VIF_IMPL_SuspendLate(void);

#endif
