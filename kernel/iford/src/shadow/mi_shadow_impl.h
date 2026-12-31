#ifndef _IMPL_SHADOW_MI_SHADOW_IMPL_H_
#define _IMPL_SHADOW_MI_SHADOW_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_shadow_datatype.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal.h"

enum MI_SHADOW_IMPL_BUF_STATUS_e
{
    E_MI_SHADOW_BUF_MIN = 0,
    E_MI_SHADOW_BUF_UNCONFIG = 1,
    E_MI_SHADOW_BUF_CONFIGED = 2,
    E_MI_SHADOW_BUF_PREPARED = 3,
    E_MI_SHADOW_BUF_USING = 4,
    E_MI_SHADOW_BUF_DONE = 5,
    E_MI_SHADOW_BUF_RETRY = 6,
    E_MI_SHADOW_BUF_POLLING = 7,
    E_MI_SHADOW_BUF_MAX = 8,
};

typedef enum MI_SHADOW_IMPL_BUF_STATUS_e MI_SHADOW_IMPL_BufStatus_e;

struct MI_SHADOW_IMPL_BufInfoQueueStl_s
{
    MI_SHADOW_IMPL_BufStatus_e status;
    MI_SYS_BufConf_t currBufConf;
    MI_SYS_BufInfo_t *pCurrBufInfo;
    MI_SYS_BUF_HANDLE hCurrBufHandle;
    struct CamOsListHead_t list;
    void *queue;
};

typedef struct MI_SHADOW_IMPL_BufInfoQueueStl_s MI_SHADOW_IMPL_BufInfoQueueStl_t;

struct MI_SHADOW_IMPL_PortBufResQueue_s
{
    MI_BOOL inited;
    CamOsTsem_t semLock;
    struct CamOsListHead_t list;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl_list;
    int total_buf_cout;
};

typedef struct MI_SHADOW_IMPL_PortBufResQueue_s MI_SHADOW_IMPL_PortBufResQueue_t;

struct MI_SHADOW_IMPL_ChnRes_s
{
    MI_BOOL bChnEnable;
    MI_SHADOW_IMPL_PortBufResQueue_t InputBufQ;
    MI_SHADOW_IMPL_PortBufResQueue_t OutputBufQ;
};

typedef struct MI_SHADOW_IMPL_ChnRes_s MI_SHADOW_IMPL_ChnRes_t;

struct MI_SHADOW_IMPL_DevInfo_s
{
    int trace_mode;
    int trace_level;
    struct CamOsListHead_t list;
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U8 u8DevInputPortNum;
    MI_U8 u8DevOutputPortNum;
    MI_U16 u16DevChnNum;
    MI_HANDLE hShadow;
    CamOsCondition_t stWaitCallback;
    CamOsCondition_t stWaitCallbackResult;
    CamOsCondition_t stWaitOnInputTask;
    MI_S32 s32CallbackResult;
    MI_U32 bReceiveEvent;
    MI_U32 bResultEvent;
    MI_U32 bWaitOnInputTaskEvent;
    MI_U8 *pDumpBuf;
    MI_SHADOW_ModuleDevInfo_t stRegDevParams;
    MI_SYS_ChnPort_t stOnCbChnCurryPort;
    MI_SYS_ChnPort_t stOnCbChnPeerPort;
    MI_U8 argc;
    MI_U8 **argv;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes;
    MI_SHADOW_CALLBACK_EVENT_e eLastCallbackEvent;
};

typedef struct MI_SHADOW_IMPL_DevInfo_s MI_SHADOW_IMPL_DevInfo_t;

typedef struct MI_SHADOW_ModRefOps_s
{
    MI_S32 (*MI_SHADOW_SetWakeUpDevCallback)(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo, MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent,
                                             mi_sys_BindChnPort_t *pstChnCurryPort, mi_sys_BindChnPort_t *pstChnPeerPort,
                                             MI_U8 argc, MI_U8 **argv);
    char *(*MI_SHADOW_ParaseShadowBufStatus)(MI_SHADOW_IMPL_BufStatus_e status);
} MI_SHADOW_ModRefOps_t;

typedef struct MI_SHADOW_ModRefDbgOps_s
{
    MI_SHADOW_ModRefOps_t *pstShadowProcfsOps;
} MI_SHADOW_ModRefOpsParam_t;

void MI_SHADOW_IMPL_Init(void);

void MI_SHADOW_IMPL_DeInit(void);

MI_S32 MI_SHADOW_IMPL_RegisterDev(MI_SHADOW_ModuleDevInfo_t *pstModDevInfo, MI_HANDLE *phShadow);

MI_S32 MI_SHADOW_IMPL_UnRegisterDev(MI_HANDLE hShadow);

MI_S32 MI_SHADOW_IMPL_ExitEventThread(MI_HANDLE hShadow);

MI_S32 MI_SHADOW_IMPL_CopyDumpBufFromUser(MI_HANDLE hShadow, MI_U8 *pDumpBuf);

MI_S32 MI_SHADOW_IMPL_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle);

MI_S32 MI_SHADOW_IMPL_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle);

MI_S32 MI_SHADOW_IMPL_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);

MI_S32 MI_SHADOW_IMPL_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);

MI_S32 MI_SHADOW_IMPL_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs);

MI_S32 MI_SHADOW_IMPL_WaitCallBack(MI_HANDLE hShadow, MI_S32 u32TimeOutMs, MI_SYS_ChnPort_t *pstChnCurryPort, MI_SYS_ChnPort_t *pstChnPeerPort, MI_U8 *pu8argc, MI_S8 **argv, MI_SHADOW_CALLBACK_EVENT_e *peCallbackEvent);

void MI_SHADOW_IMPL_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32CallbackResult);

MI_S32 MI_SHADOW_IMPL_SetChannelStatus(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bEnable, MI_BOOL bChn, MI_BOOL bInputPort);

MI_S32 MI_SHADOW_IMPL_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

#endif
