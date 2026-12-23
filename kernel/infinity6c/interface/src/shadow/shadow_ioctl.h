#ifndef _INTERFACE_SRC_SHADOW_SHADOW_IOCTL_H_
#define _INTERFACE_SRC_SHADOW_SHADOW_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_shadow_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SHADOW_RegisterDev_s
{
    MI_SHADOW_ModuleDevInfo_t stModDevInfo;
    MI_HANDLE hShadow;
};

typedef struct MI_SHADOW_RegisterDev_s MI_SHADOW_RegisterDev_t;

struct MI_SHADOW_GetPortBuf_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hBufHandle;
};

typedef struct MI_SHADOW_GetPortBuf_s MI_SHADOW_GetPortBuf_t;

struct MI_SHADOW_GetOutputPortBuf_s
{
    MI_SHADOW_GetPortBuf_t stGetPortBuf;
    MI_SYS_BufConf_t stBufCfg;
    MI_BOOL bBlockedByRateCtrl;
};

typedef struct MI_SHADOW_GetOutputPortBuf_s MI_SHADOW_GetOutputPortBuf_t;

struct MI_SHADOW_FinishBuf_s
{
    MI_HANDLE hShadow;
    MI_SYS_BUF_HANDLE hBufHandle;
};

typedef struct MI_SHADOW_FinishBuf_s MI_SHADOW_FinishBuf_t;

struct MI_SHADOW_WaitOnInputTaskAvailable_s
{
    MI_HANDLE hShadow;
    MI_S32 u32TimeOutMs;
};

typedef struct MI_SHADOW_WaitOnInputTaskAvailable_s MI_SHADOW_WaitOnInputTaskAvailable_t;

struct MI_SHADOW_CallbackInfo_s
{
    MI_HANDLE hShadow;
    MI_U32 u32DevId;
    MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent;
    MI_SYS_ChnPort_t stChnCurryPort;
    MI_SYS_ChnPort_t stChnPeerPort;
    MI_U8 argc;
    MI_S8 *argv[20];
    MI_S32 s32TimeOutMs;
};

typedef struct MI_SHADOW_CallbackInfo_s MI_SHADOW_CallbackInfo_t;

struct MI_SHADOW_SetCallbackResult_s
{
    MI_HANDLE hShadow;
    MI_S32 s32Result;
};

typedef struct MI_SHADOW_SetCallbackResult_s MI_SHADOW_SetCallbackResult_t;

struct MI_SHADOW_UnRegisterDev_s
{
    MI_HANDLE hShadow;
};

typedef struct MI_SHADOW_UnRegisterDev_s MI_SHADOW_UnRegisterDev_t;

struct MI_SHADOW_SetChannelStatus_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_BOOL bEnable;
    MI_BOOL bChn;
    MI_BOOL bInputPort;
};

typedef struct MI_SHADOW_SetChannelStatus_s MI_SHADOW_SetChannelStatus_t;

struct MI_SHADOW_SetPortExtraConf_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
};

typedef struct MI_SHADOW_SetPortExtraConf_s MI_SHADOW_SetPortExtraConf_t;

struct MI_SHADOW_CopyDumpBufFromUser_s
{
    MI_HANDLE hShadow;
    MI_U8 *pDumpBuf;
};

typedef struct MI_SHADOW_CopyDumpBufFromUser_s MI_SHADOW_CopyDumpBufFromUser_t;

#endif
