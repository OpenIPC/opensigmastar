#ifndef _SHADOW_IOCTL_H_
#define _SHADOW_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_SHADOW_RegisterDev_s
{
    MI_SHADOW_ModuleDevInfo_t stModDevInfo;
    MI_HANDLE hShadow;
} MI_SHADOW_RegisterDev_t;

typedef struct MI_SHADOW_GetPortBuf_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hBufHandle;
} MI_SHADOW_GetPortBuf_t;

typedef struct MI_SHADOW_GetOutputPortBuf_s
{
    MI_SHADOW_GetPortBuf_t stGetPortBuf;
    MI_SYS_BufConf_t stBufCfg;
    MI_BOOL bBlockedByRateCtrl;
} MI_SHADOW_GetOutputPortBuf_t;

typedef struct MI_SHADOW_FinishBuf_s
{
    MI_HANDLE hShadow;
    MI_SYS_BUF_HANDLE hBufHandle;
} MI_SHADOW_FinishBuf_t;

typedef struct MI_SHADOW_WaitOnInputTaskAvailable_s
{
    MI_HANDLE hShadow;
    MI_S32 u32TimeOutMs;
} MI_SHADOW_WaitOnInputTaskAvailable_t;

typedef struct MI_SHADOW_CallbackInfo_s
{
    MI_HANDLE hShadow;
    MI_U32 u32DevId;
    MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent;
    MI_SYS_ChnPort_t stChnCurryPort;
    MI_SYS_ChnPort_t stChnPeerPort;
    MI_U8 argc;
    MI_S8 *argv[20];
    MI_S32 s32TimeOutMs;
} MI_SHADOW_CallbackInfo_t;

typedef struct MI_SHADOW_SetCallbackResult_s
{
    MI_HANDLE hShadow;
    MI_S32 s32Result;
} MI_SHADOW_SetCallbackResult_t;

typedef struct MI_SHADOW_UnRegisterDev_s
{
    MI_HANDLE hShadow;
} MI_SHADOW_UnRegisterDev_t;

typedef struct MI_SHADOW_SetChannelStatus_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_BOOL bEnable;
    MI_BOOL bChn;
    MI_BOOL bInputPort;
} MI_SHADOW_SetChannelStatus_t;

typedef struct MI_SHADOW_SetPortExtraConf_s
{
    MI_HANDLE hShadow;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
} MI_SHADOW_SetPortExtraConf_t;

typedef struct MI_SHADOW_CopyDumpBufFromUser_s
{
    MI_HANDLE hShadow;
    MI_U8 *pDumpBuf;
} MI_SHADOW_CopyDumpBufFromUser_t;

#define MI_SHADOW_REGISTER_DEV                 _IOWR('i', 0, MI_SHADOW_RegisterDev_t)
#define MI_SHADOW_UNREGISTER_DEV               _IOW('i', 1, MI_SHADOW_UnRegisterDev_t)
#define MI_SHADOW_GET_OUTPUT_PORT_BUF          _IOWR('i', 2, MI_SHADOW_GetOutputPortBuf_t)
#define MI_SHADOW_GET_INPUT_PORT_BUF           _IOWR('i', 3, MI_SHADOW_GetPortBuf_t)
#define MI_SHADOW_FINISH_BUF                   _IOW('i', 4, MI_SHADOW_FinishBuf_t)
#define MI_SHADOW_REWIND_BUF                   _IOW('i', 5, MI_SHADOW_FinishBuf_t)
#define MI_SHADOW_WAIT_ON_INPUT_TASK_AVAILABLE _IOW('i', 6, MI_SHADOW_WaitOnInputTaskAvailable_t)
#define MI_SHADOW_WAIT_CALLBACK                _IOWR('i', 7, MI_SHADOW_CallbackInfo_t)
#define MI_SHADOW_SET_CALLBACK_RESULT          _IOW('i', 8, MI_SHADOW_SetCallbackResult_t)
#define MI_SHADOW_SET_CHANNEL_STATUS           _IOW('i', 9, MI_SHADOW_SetChannelStatus_t)
#define MI_SHADOW_SET_INPUT_PORT_BUF_EXT_CONF  _IOWR('i', 10, MI_SHADOW_SetPortExtraConf_t)
#define MI_SHADOW_SET_OUTPUT_PORT_BUF_EXT_CONF _IOWR('i', 11, MI_SHADOW_SetPortExtraConf_t)
#define MI_SHADOW_EXIT_EVENT_THREAD            _IOWR('i', 12, MI_SHADOW_RegisterDev_t)
#define MI_SHADOW_COPY_DUMP_BUF_FROM_USER      _IOWR('i', 13, MI_SHADOW_CopyDumpBufFromUser_t)

#endif
