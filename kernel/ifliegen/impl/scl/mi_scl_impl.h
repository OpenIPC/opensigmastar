#ifndef _MI_SCL_IMPL_H_
#define _MI_SCL_IMPL_H_

typedef struct MI_SCL_ChannelAttr_s MI_SCL_ChannelAttr_t;
typedef struct MI_SCL_ChnParam_s MI_SCL_ChnParam_t;
typedef struct MI_SCL_DevAttr_s MI_SCL_DevAttr_t;
typedef struct MI_SCL_DirectBuf_s MI_SCL_DirectBuf_t;
typedef struct MI_SCL_DirectOsdBuf_s MI_SCL_DirectOsdBuf_t;
typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_OutPortParam_s MI_SCL_OutPortParam_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;

#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

void MI_SCL_IMPL_Insmod(void);

void MI_SCL_IMPL_Rmmod(void);

MI_S32 MI_SCL_IMPL_Init(void);

MI_S32 MI_SCL_IMPL_DeInit(void);

MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);

MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);

MI_S32 MI_SCL_IMPL_CreateDevice(MI_SCL_DEV MultiDevId, MI_SCL_DevAttr_t *pstSclDevAttr);

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId);

MI_S32 MI_SCL_IMPL_AllocRamBuf(MI_U8 u8PortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_IMPL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr);

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_BOOL bForce);

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam);

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam);

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_SCL_IMPL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);

MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam);

MI_S32 MI_SCL_IMPL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t *pstOutPortParam);

MI_S32 MI_SCL_IMPL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId);

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId);

MI_S32 MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_FilterType_e eFilterType);

MI_S32 MI_SCL_IMPL_StretchBufOsd(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_FilterType_e eFilterType);

#endif
