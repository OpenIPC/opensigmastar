#ifndef _SHADOW_IOCTL_H_
#define _SHADOW_IOCTL_H_

#include <sys/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"

enum
{
    E_MI_SHADOW_CMD_REGISTER_DEV,
    E_MI_SHADOW_CMD_UNREGISTER_DEV,
    E_MI_SHADOW_CMD_GET_OUTPUTPORT_BUFFER,
    E_MI_SHADOW_CMD_GET_INPUTPORT_BUFFER,
    E_MI_SHADOW_CMD_FINISH_BUFFER,
    E_MI_SHADOW_CMD_REWIND_BUFFER,
    E_MI_SHADOW_CMD_WAIT_BUFFER_AVAIlLABLE,
    E_MI_SHADOW_CMD_WAIT_CALLBACK,
    E_MI_SHADOW_CMD_SET_CALLBACK_RESULT,
    E_MI_SHADOW_CMD_SET_CHANNEL_STATUS,
    E_MI_SHADOW_CMD_SET_INPUTPORT_BUFFER_EXTCONF,
    E_MI_SHADOW_CMD_SET_OUTPUTPORT_BUFFER_EXTCONF,
    E_MI_SHADOW_CMD_ExitEventThread,
    E_MI_SHADOW_CMD_CopyDumpBufFromUser,
    E_MI_SHADOW_CMD_MAX,
};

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

#define MI_SHADOW_REGISTER_DEV                 _IOWR('i', E_MI_SHADOW_CMD_REGISTER_DEV, MI_SHADOW_RegisterDev_t)
#define MI_SHADOW_UNREGISTER_DEV               _IOW('i', E_MI_SHADOW_CMD_UNREGISTER_DEV, MI_SHADOW_UnRegisterDev_t)
#define MI_SHADOW_GET_OUTPUTPORT_BUFFER        _IOWR('i', E_MI_SHADOW_CMD_GET_OUTPUTPORT_BUFFER, MI_SHADOW_GetOutputPortBuf_t)
#define MI_SHADOW_GET_INPUTPORT_BUFFER         _IOWR('i', E_MI_SHADOW_CMD_GET_INPUTPORT_BUFFER, MI_SHADOW_GetPortBuf_t)
#define MI_SHADOW_FINISH_BUFFER                _IOW('i', E_MI_SHADOW_CMD_FINISH_BUFFER, MI_SHADOW_FinishBuf_t)
#define MI_SHADOW_REWIND_BUFFER                _IOW('i', E_MI_SHADOW_CMD_REWIND_BUFFER, MI_SHADOW_FinishBuf_t)
#define MI_SHADOW_WAIT_BUFFER_AVAILABLE        _IOW('i', E_MI_SHADOW_CMD_WAIT_BUFFER_AVAIlLABLE, MI_SHADOW_WaitOnInputTaskAvailable_t)
#define MI_SHADOW_WAIT_CALLBACK                _IOWR('i', E_MI_SHADOW_CMD_WAIT_CALLBACK, MI_SHADOW_CallbackInfo_t)
#define MI_SHADOW_SET_CALLBACK_RESULT          _IOW('i', E_MI_SHADOW_CMD_SET_CALLBACK_RESULT, MI_SHADOW_SetCallbackResult_t)
#define MI_SHADOW_SET_CHANNEL_STATUS           _IOW('i', E_MI_SHADOW_CMD_SET_CHANNEL_STATUS, MI_SHADOW_SetChannelStatus_t)
#define MI_SHADOW_SET_INPUTPORT_BUFFER_EXTCONF _IOWR('i', E_MI_SHADOW_CMD_SET_INPUTPORT_BUFFER_EXTCONF, MI_SHADOW_SetPortExtraConf_t)
#define MI_SHADOW_SET_OUTPUTPORT_BUFFER_EXTCONF \
    _IOWR('i', E_MI_SHADOW_CMD_SET_OUTPUTPORT_BUFFER_EXTCONF, MI_SHADOW_SetPortExtraConf_t)
#define MI_SHADOW_EXIT_EVENT_THREAD            _IOWR('i', E_MI_SHADOW_CMD_ExitEventThread, MI_SHADOW_RegisterDev_t)
#define MI_SHADOW_COPY_DUMP_BUF_FROM_USER      _IOWR('i', E_MI_SHADOW_CMD_CopyDumpBufFromUser, MI_SHADOW_CopyDumpBufFromUser_t)

#endif
