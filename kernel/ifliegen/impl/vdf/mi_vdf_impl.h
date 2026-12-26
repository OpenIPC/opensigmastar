#ifndef _MI_VDF_IMPL_H_
#define _MI_VDF_IMPL_H_

typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_VDF_DebugShareInfo_t MI_VDF_DebugShareInfo_t;
typedef struct MI_VDF_IMPL_ChnInfo_s MI_VDF_IMPL_ChnInfo_t;
typedef struct MI_VDF_IMPL_DevInfo_s MI_VDF_IMPL_DevInfo_t;
typedef struct MI_VDF_IMPL_ModRefOpsParam_s MI_VDF_IMPL_ModRefOpsParam_t;
typedef struct MI_VDF_IMPL_ModRefOps_s MI_VDF_IMPL_ModRefOps_t;
typedef struct MI_VDF_InputPortAttr_s MI_VDF_InputPortAttr_t;
typedef struct MI_VDF_Mma_s MI_VDF_Mma_t;
typedef struct MI_VDF_OutputPortAttr_s MI_VDF_OutputPortAttr_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_vdf_share_datatype.h"

struct MI_VDF_IMPL_ChnInfo_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_VDF_ChnStauts_e eChnStatus;
    CamOsAtomic_t stAtomTask;
    MI_VDF_OutputPortAttr_t stOutputPortAttr;
    MI_VDF_InputPortAttr_t stInputPortAttr;
    struct CamOsListHead_t stBufList;
    MI_BOOL bChnEnable;
};

typedef struct MI_VDF_IMPL_ChnInfo_s MI_VDF_IMPL_ChnInfo_t;

struct MI_VDF_IMPL_DevInfo_s
{
    MI_BOOL IsSuspend;
    CamOsCondition_t stSuspendWait;
    struct CamOsListHead_t list;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32DevChnNum;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    CamOsRwsem_t astChnLock[16];
    CamOsCondition_t astAllTaskDoneWait[16];
    MI_BOOL abIsWaitTaskDone[16];
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo;
    MI_VDF_Mma_t stDebugShareMma;
    MI_VDF_DebugShareInfo_t *pstDebugShareInfo;
    MI_VDF_Mma_t stDumpMma;
    MI_BOOL bDebugBusy;
    MI_BOOL bClosing;
};

typedef struct MI_VDF_IMPL_DevInfo_s MI_VDF_IMPL_DevInfo_t;

struct MI_VDF_IMPL_ModRefOps_s
{
    MI_S32 (*MI_VDF_WaitDebugCallback)(MI_VDF_IMPL_DevInfo_t *, MI_VDF_CALLBACK_EVENT_e, MI_U8, MI_U8 **);
    char *(*MI_VDF_ParamVdfBufStatus)(MI_VDF_BufType_e);
    void (*MI_VDF_ReleaseDebug)(MI_VDF_IMPL_DevInfo_t *);
};

typedef struct MI_VDF_IMPL_ModRefOps_s MI_VDF_IMPL_ModRefOps_t;

struct MI_VDF_IMPL_ModRefOpsParam_s
{
    MI_VDF_IMPL_ModRefOps_t *pstVdfProcfsOps;
};

typedef struct MI_VDF_IMPL_ModRefOpsParam_s MI_VDF_IMPL_ModRefOpsParam_t;

MI_S32 MI_VDF_IMPL_Init(void);

void MI_VDF_IMPL_DeInit(void);

MI_S32 MI_VDF_IMPL_CreateDev(MI_U32 u32DevId, MI_VDF_Mma_t *pstDebugShareMma);

MI_S32 MI_VDF_IMPL_DestroyDev(MI_U32 u32DevId);

MI_S32 MI_VDF_IMPL_DropBuf(MI_U32 u32DevId, MI_U32 u32ChnId);

MI_S32 MI_VDF_IMPL_MapBufToUser(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBufInfo, MI_SYS_BufInfo_t *pstOutBufInfo);

MI_S32 MI_VDF_IMPL_UnMapBufToUser(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bDrop);

MI_S32 MI_VDF_IMPL_StartChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_VDF_IMPL_StopChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bWaitTask);

MI_S32 MI_VDF_IMPL_DestroyChn(MI_U32 u32DevId, MI_U32 u32ChnId);

MI_S32 MI_VDF_IMPL_CreateChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_VDF_InputPortAttr_t *pstInputPortAttr, MI_VDF_OutputPortAttr_t *pstOutputPortAttr);

#endif
