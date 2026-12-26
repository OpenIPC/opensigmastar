#ifndef _INTERFACE_INCLUDE_IPU_IPU_INTERFACE_H_
#define _INTERFACE_INCLUDE_IPU_IPU_INTERFACE_H_

#include "ipu_common_datatype.h"
#include "ipu_std_datatype.h"
#include "ipu_task.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_internal_datatype.h"

typedef struct
{
    MI_U32 u32Freq;
} MI_IPU_ModParam_t;

MI_S32 MI_IPU_IMPL_DeviceLock(pid_t tgid);

MI_S32 MI_IPU_IMPL_DeviceUnlock(void);

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId, pid_t tgid);

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId, pid_t tgid);

MI_S32 MI_IPU_IMPL_CreateDev(MI_IPU_DevParam_t *pstDevParam, pid_t tgid);

MI_S32 MI_IPU_IMPL_DestroyDev(MI_IPU_DestroyParam_t *pstDestroyParam, pid_t tgid);

MI_S32 MI_IPU_IMPL_ResetDev(MI_U32 u32ResetIpu);

MI_S32 MI_IPU_IMPL_RecoverDevStat(MI_U32 u32ResetIpu);

MI_S32 MI_IPU_IMPL_CheckImgEfuse(MI_U32 u32ImgEfuse);

MI_S32 MI_IPU_IMPL_SyncInterProcessRes(MI_IPU_SyncInterProcessRes_t *pstSyncRes);

MI_S32 MI_IPU_IMPL_CreateCHN(MI_IPU_Model_Info_t *pstInfo, pid_t tgid);

MI_S32 MI_IPU_IMPL_DestroyCHN(MI_IPU_CHN *pu32ChnId, pid_t tgid);

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *pstVector, pid_t tgid);

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer);

MI_S32 MI_IPU_IMPL_CancelInvoke(MI_IPU_CancelInvokeParam_t *pstCancelParam);

MI_S32 MI_IPU_TrackThreadInit(pid_t tgid);

MI_S32 MI_IPU_TrackThreadExit(pid_t tgid);

MI_S32 MI_IPU_Init(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct **ppstDrvStruct);

MI_S32 MI_IPU_Deinit(ipu_dev_t **ppstIpuDev);

#endif
