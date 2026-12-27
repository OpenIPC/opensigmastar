#ifndef _MI_ISP_IMPL_H_
#define _MI_ISP_IMPL_H_

typedef struct MI_ISP_AiWdrAttr_s MI_ISP_AiWdrAttr_t;
typedef struct MI_ISP_ChannelAttr_s MI_ISP_ChannelAttr_t;
typedef struct MI_ISP_ChnParam_s MI_ISP_ChnParam_t;
typedef struct MI_ISP_DevAttr_s MI_ISP_DevAttr_t;
typedef struct MI_ISP_IMPL_AiWdrinfo_s MI_ISP_IMPL_AiWdrinfo_t;
typedef struct MI_ISP_IMPL_InternalCallBackParam_s MI_ISP_IMPL_InternalCallBackParam_t;
typedef struct MI_ISP_IQApiHeader_s MI_ISP_IQApiHeader_t;
typedef struct MI_ISP_LdcAttr_s MI_ISP_LdcAttr_t;
typedef struct MI_ISP_OutPortParam_s MI_ISP_OutPortParam_t;
typedef struct MI_ISP_ZoomAttr_s MI_ISP_ZoomAttr_t;
typedef struct MI_ISP_ZoomEntry_s MI_ISP_ZoomEntry_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_isp_AiBnrAttr_s mi_isp_AiBnrAttr_t;
typedef struct mi_isp_AiDesc_s mi_isp_AiDesc_t;

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"
#include "mi_isp_internal_ipu.h"
#include "mi_sys_datatype.h"

MI_S32 MI_ISP_IMPL_Insmod(void);

MI_S32 MI_ISP_IMPL_Rmmod(void);

MI_S32 MI_ISP_IMPL_Init(void);

MI_S32 MI_ISP_IMPL_DeInit(void);

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr);

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr);

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce);

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId);

MI_S32 MI_ISP_IMPL_SetInsideLdcParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_LdcAttr_t stLdcParam);

MI_S32 MI_ISP_IMPL_SetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);

MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr);

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf);

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam);

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum);

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum, MI_U16 u16SCLOutputPortMask);

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr);

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr);

MI_S32 MI_ISP_IMPL_SetOverlapAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_Overlap_e eOverlap);

MI_S32 MI_ISP_IMPL_GetOverlapAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_Overlap_e *peOverlap);

MI_S32 MI_ISP_IMPL_GetAllMhalChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32MhalChnNum, MI_U32 *pau32MhalChnId);

MI_S32 MI_ISP_IMPL_ReleaseCus3a(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_SetAiBnrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiBnrAttr_t stAiParam);

MI_S32 MI_ISP_IMPL_GetAiBnrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiBnrAttr_t *pstAiParam);

MI_S32 MI_ISP_IMPL_SetAiBnrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t stAiDesc);

MI_S32 MI_ISP_IMPL_GetAiBnrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t *pstAiDesc);

MI_S32 MI_ISP_IMPL_SetAiWdrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_AiWdrAttr_t stAiParam);

MI_S32 MI_ISP_IMPL_GetAiWdrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_AiWdrAttr_t *pstAiParam);

MI_S32 MI_ISP_IMPL_SetAiWdrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t stAiDesc, MI_ISP_IMPL_AiWdrinfo_t stAiWdrInfo);

MI_S32 MI_ISP_IMPL_GetAiWdrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t *pstAiDesc, MI_ISP_IMPL_AiWdrinfo_t *stAiWdrInfo);

#endif
