#ifndef _MI_VIF_CHECK_H_
#define _MI_VIF_CHECK_H_

typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_GroupAttr_s MI_VIF_GroupAttr_t;
typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct MI_VIF_IMPL_PortRes_s MI_VIF_IMPL_PortRes_t;
typedef struct MI_VIF_OutputPortAttr_s MI_VIF_OutputPortAttr_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat);

MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV devId);

MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV devId);

MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV devId, MI_VIF_PORT u32PortId);

MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV devId);

MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV devId, MI_BOOL *pbHavePortEnable);

MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV devId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr);

MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV devId, MI_BOOL bEn, MI_BOOL *pbEnStatus);

MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_CHECK_RealtimeBindCheck(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_ModuleId_e eModId);

MI_BOOL MI_VIF_CHECK_AllDevSuspend(void);

MI_BOOL MI_VIF_CHECK_PortNeedCfa(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes);

MI_S32 MI_VIF_CHECK_NeedCrop(MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_WindowSize_t *pstDestSize);

MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_VIF_CHECK_AiIspEnable(MI_VIF_IMPL_DevRes_t *pstDevRes);

#endif
