#define MI_MODULE_NAME "shadow"


#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#include "mi_print.h"

MI_S32 _MI_SHADOW_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32Result);












static inline int _MI_WRAPPER_DEVICE_Open(void)
{
    if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())
    {
        int flags;

        stDeviceAttr.midev_fd = open(MI_DEVICE_OPEN_PATH, O_RDWR);
        stDeviceAttr.mipid    = getpid();
        flags                 = fcntl(stDeviceAttr.midev_fd, F_GETFD);
        fcntl(stDeviceAttr.midev_fd, F_SETFD, flags | FD_CLOEXEC);
    }
    if (stDeviceAttr.midev_fd < 0)
    {
        printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));
    }
    return stDeviceAttr.midev_fd;
}



typedef struct MI_SHADOW_CallbackThreadInfo_s
{
    MI_HANDLE hShadow;
    void *pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDMAX + 1];
    void *pUsrData;
    MI_U8 *pDumpBuf;
    CamOsThread pthrCb;
    MI_BOOL bRun;
} MI_SHADOW_CallbackThreadInfo_t;

static MI_S8 g_u8CmdBuffer[8][32];

static MI_SHADOW_CallbackThreadInfo_t _stCallbackInfo;

















inline MI_S32 _MI_SHADOW_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32Result)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_SetCallbackResult_t stSetCallbackResult;

    stSetCallbackResult.hShadow   = hShadow;
    stSetCallbackResult.s32Result = s32Result;
    s32Ret                        = MI_SYSCALL(MI_SHADOW_SET_CALLBACK_RESULT, &stSetCallbackResult);

    return s32Ret;
}

static void *_MI_SHADOW_WaitCallbackThread(void *p)
{
    MI_SHADOW_CallbackInfo_t stCallbackInfo;
    MI_SHADOW_CopyDumpBufFromUser_t stCopyDumpBufFromUser;

    MI_SHADOW_Callback pfCallback = NULL;
    MI_SHADOW_DumpCallback pfDump = NULL;
    MI_SHADOW_CmdCallback pfCmd   = NULL;
    int i;

    memset(&stCallbackInfo, 0, sizeof(stCallbackInfo));
    memset(&stCopyDumpBufFromUser, 0, sizeof(stCopyDumpBufFromUser));

    while (_stCallbackInfo.bRun)
    {
        memset(&stCallbackInfo, 0, sizeof(stCallbackInfo));
        stCallbackInfo.hShadow      = _stCallbackInfo.hShadow;
        stCallbackInfo.s32TimeOutMs = 500;
        memset(g_u8CmdBuffer, 0, sizeof(g_u8CmdBuffer));
        for (i = 0; i < 8; i++)
        {
            stCallbackInfo.argv[i] = g_u8CmdBuffer[i];
        }

        MI_SYSCALL(MI_SHADOW_WAIT_CALLBACK, &stCallbackInfo);
        if (stCallbackInfo.eCallbackEvent == MI_SHADOW_CALLBACK_EVENT_EXIT)
        {
            DBG_INFO("Shadow Callback Exit\n");
            break;
        }
        else if (stCallbackInfo.eCallbackEvent == MI_SHADOW_CALLBACK_EVENT_TIMEOUT)
        {
            continue;
        }
        else
        {
            DBG_INFO("Shadow Callback(%d)\n", stCallbackInfo.eCallbackEvent);
        }

        if (stCallbackInfo.eCallbackEvent < MI_SHADOW_CALLBACK_EVENT_BINDMAX)
        {
            pfCallback = (MI_SHADOW_Callback)_stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfCallback)
            {
                MI_S32 s32Result =
                    pfCallback(&stCallbackInfo.stChnCurryPort, &stCallbackInfo.stChnPeerPort, _stCallbackInfo.pUsrData);
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
            else
            {
                MI_S32 s32Result = 0;
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
        }
        else if (stCallbackInfo.eCallbackEvent < MI_SHADOW_CALLBACK_EVENT_DUMPMAX)
        {
            pfDump = (MI_SHADOW_DumpCallback)_stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfDump)
            {
                MI_S32 s32Result = pfDump(stCallbackInfo.hShadow, stCallbackInfo.u32DevId, _stCallbackInfo.pDumpBuf);

                stCopyDumpBufFromUser.hShadow  = stCallbackInfo.hShadow;
                stCopyDumpBufFromUser.pDumpBuf = _stCallbackInfo.pDumpBuf;
                MI_SYSCALL(MI_SHADOW_COPY_DUMP_BUF_FROM_USER, &stCopyDumpBufFromUser);
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
            else
            {
                MI_S32 s32Result = 0;
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
        }
        else if (stCallbackInfo.eCallbackEvent < MI_SHADOW_CALLBACK_EVENT_CMDMAX)
        {
            pfCmd = (MI_SHADOW_CmdCallback)_stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfCmd)
            {
                MI_S32 s32Result = pfCmd(stCallbackInfo.hShadow, stCallbackInfo.u32DevId, stCallbackInfo.argc,
                                         stCallbackInfo.argv, NULL);
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
            else
            {
                MI_S32 s32Result = 0;
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
        }
    }

    DBG_INFO("Exit\n");

    return NULL;
}

static inline void _MI_SHADOW_CreateWaitCallbackThead(MI_HANDLE hShadow, MI_SHADOW_RegisterDevParams_t *pstDevParams)
{
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONBINDINPUTPORT]    = pstDevParams->OnBindInputPort;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONBINDOUTPUTPORT]   = pstDevParams->OnBindOutputPort;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONUNBINDINPUTPORT]  = pstDevParams->OnUnBindInputPort;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONUNBINDOUTPUTPORT] = pstDevParams->OnUnBindOutputPort;

    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONDumpDEVATTR]        = pstDevParams->OnDumpDevAttr;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONDumpCHANNELATTR]    = pstDevParams->OnDumpChannelAttr;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONDumpINPUTPORTATTR]  = pstDevParams->OnDumpInputPortAttr;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONDumpOUTPUTPORTATTR] = pstDevParams->OnDumpOutPortAttr;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_ONHELP]               = pstDevParams->OnHelp;

    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDDEBUGLEVEL]      = pstDevParams->CmdDebugLevel;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDCHECKPOINT]      = pstDevParams->CmdCheckPoint;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDSELFCHECKING]    = pstDevParams->CmdSelfChecking;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDWORKMODEENABLE]  = pstDevParams->CmdWorkModeEnable;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDCHNENABLE]       = pstDevParams->CmdChnEnable;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDDUMPALLENABLE]   = pstDevParams->CmdDumpAllEnable;
    _stCallbackInfo.pafCallback[MI_SHADOW_CALLBACK_EVENT_CMDDUMPIMAGE]       = pstDevParams->CmdDumpImage;

    _stCallbackInfo.pUsrData = pstDevParams->pUsrData;
    _stCallbackInfo.pDumpBuf = pstDevParams->pDumpBuf;

    if (!pstDevParams->OnBindInputPort && !pstDevParams->OnBindOutputPort && !pstDevParams->OnUnBindInputPort
        && !pstDevParams->OnUnBindOutputPort && !pstDevParams->OnDumpDevAttr && !pstDevParams->OnDumpChannelAttr
        && !pstDevParams->OnDumpInputPortAttr && !pstDevParams->OnDumpOutPortAttr && !pstDevParams->OnHelp
        && !pstDevParams->CmdDebugLevel && !pstDevParams->CmdCheckPoint && !pstDevParams->CmdSelfChecking
        && !pstDevParams->CmdWorkModeEnable && !pstDevParams->CmdChnEnable && !pstDevParams->CmdDumpAllEnable
        && !pstDevParams->CmdDumpImage)
    {
        return;
    }

    _stCallbackInfo.bRun    = TRUE;
    _stCallbackInfo.hShadow = hShadow;

    CamOsThreadCreate(&_stCallbackInfo.pthrCb, NULL, _MI_SHADOW_WaitCallbackThread, NULL);
    CamOsThreadSetName(&_stCallbackInfo.pthrCb, "MI_SHADOW_WaitCallbackThread");
}









MI_S32 MI_SHADOW_RegisterDev(MI_SHADOW_RegisterDevParams_t *pstDevParams, MI_HANDLE *phShadow)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_NULL_PTR;
    MI_SHADOW_RegisterDev_t stRegisterDev;

    if (pstDevParams && phShadow)
    {
        memset(&stRegisterDev, 0, sizeof(stRegisterDev));
        stRegisterDev.stModDevInfo = pstDevParams->stModDevInfo;
        s32Ret                     = MI_SYSCALL(MI_SHADOW_REGISTER_DEV, &stRegisterDev);
        if (s32Ret == MI_SUCCESS)
        {
            *phShadow = stRegisterDev.hShadow;
            _MI_SHADOW_CreateWaitCallbackThead(stRegisterDev.hShadow, pstDevParams);
        }
        else
        {
            *phShadow = 0x12345687;
        }
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_UnRegisterDev(MI_HANDLE hShadow)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_UnRegisterDev_t stUnRegDev;

    stUnRegDev.hShadow   = hShadow;
    _stCallbackInfo.bRun = FALSE;
    MI_SYSCALL(MI_SHADOW_EXIT_EVENT_THREAD, &stUnRegDev);
    if (_stCallbackInfo.pthrCb)
    {
        CamOsThreadJoin(_stCallbackInfo.pthrCb);
    }

    s32Ret = MI_SYSCALL(MI_SHADOW_UNREGISTER_DEV, &stUnRegDev);

    return s32Ret;
}


MI_S32 MI_SHADOW_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig,
                                  MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_NULL_PTR;
    MI_SHADOW_GetOutputPortBuf_t stGetOutputPortBuf = {0};

    if (pstBufConfig && pstBufInfo)
    {
        memset(&stGetOutputPortBuf, 0, sizeof(stGetOutputPortBuf));
        stGetOutputPortBuf.stGetPortBuf.hShadow   = hShadow;
        stGetOutputPortBuf.stGetPortBuf.u32ChnId  = u32ChnId;
        stGetOutputPortBuf.stGetPortBuf.u32PortId = u32PortId;
        memcpy(&stGetOutputPortBuf.stBufCfg, pstBufConfig, sizeof(MI_SYS_BufConf_t));
        s32Ret = MI_SYSCALL(MI_SHADOW_GET_OUTPUTPORT_BUFFER, &stGetOutputPortBuf);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstBufInfo, &stGetOutputPortBuf.stGetPortBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
            *phBufHandle = stGetOutputPortBuf.stGetPortBuf.hBufHandle;
        }
        else
        {
            memset(pstBufInfo, 0x1a, sizeof(MI_SYS_BufInfo_t));
        }
    }

    if (pbBlockedByRateCtrl)
    {
        *pbBlockedByRateCtrl = stGetOutputPortBuf.bBlockedByRateCtrl;
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo,
                                 MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_NULL_PTR;
    MI_SHADOW_GetPortBuf_t stGetPortBuf;

    if (pstBufInfo)
    {
        memset(&stGetPortBuf, 0, sizeof(stGetPortBuf));
        stGetPortBuf.hShadow   = hShadow;
        stGetPortBuf.u32ChnId  = u32ChnId;
        stGetPortBuf.u32PortId = u32PortId;
        s32Ret                 = MI_SYSCALL(MI_SHADOW_GET_INPUTPORT_BUFFER, &stGetPortBuf);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstBufInfo, &stGetPortBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
            *phBufHandle = stGetPortBuf.hBufHandle;
        }
        else
        {
            memset(pstBufInfo, 0xf1, sizeof(MI_SYS_BufInfo_t));
        }
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_FinishBuf_t stFinishBuf;

    stFinishBuf.hShadow    = hShadow;
    stFinishBuf.hBufHandle = hBufHandle;
    s32Ret                 = MI_SYSCALL(MI_SHADOW_FINISH_BUFFER, &stFinishBuf);
    return s32Ret;
}

MI_S32 MI_SHADOW_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_FinishBuf_t stRewindBuf;

    stRewindBuf.hShadow    = hShadow;
    stRewindBuf.hBufHandle = hBufHandle;
    s32Ret                 = MI_SYSCALL(MI_SHADOW_REWIND_BUFFER, &stRewindBuf);
    return s32Ret;
}

MI_S32 MI_SHADOW_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_WaitOnInputTaskAvailable_t stWaitBufAvailable;

    stWaitBufAvailable.hShadow      = hShadow;
    stWaitBufAvailable.u32TimeOutMs = u32TimeOutMs;
    s32Ret                          = MI_SYSCALL(MI_SHADOW_WAIT_BUFFER_AVAILABLE, &stWaitBufAvailable);
    return s32Ret;
}

MI_S32 MI_SHADOW_EnableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.bEnable    = TRUE;
    stChnStatus.bChn       = TRUE;
    s32Ret                 = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS, retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.bChn       = TRUE;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.bEnable    = FALSE;
    stChnStatus.bInputPort = FALSE;

    do
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret != MI_ERR_SHADOW_BUSY)
        {
            break;
        }
        CamOsMsSleep(5);
    } while (++retry <= 100);

    if (retry >= 100)
    {
        DBG_WRN("Failed To DisableChn, Device Busy, Retry Count: %d\n", retry);
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Failed To DisableChn, ret: %d\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_EnableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.u32PortId  = u32PortId;
    stChnStatus.bEnable    = TRUE;
    stChnStatus.bChn       = FALSE;
    stChnStatus.bInputPort = FALSE;
    s32Ret                 = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = MI_SUCCESS, retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.u32PortId  = u32PortId;
    stChnStatus.bEnable    = FALSE;
    stChnStatus.bChn       = FALSE;
    stChnStatus.bInputPort = FALSE;

    do
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret == MI_ERR_SHADOW_BUSY)
        {
            CamOsMsSleep(5);
        }
        else
        {
            break;
        }
    } while (0);




    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Failed To DisableOutputPort, ret: %d\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_EnableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.u32PortId  = u32PortId;
    stChnStatus.bEnable    = TRUE;
    stChnStatus.bChn       = FALSE;
    stChnStatus.bInputPort = TRUE;
    s32Ret                 = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = MI_SUCCESS, retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow    = hShadow;
    stChnStatus.u32ChnId   = u32ChnId;
    stChnStatus.u32PortId  = u32PortId;
    stChnStatus.bEnable    = FALSE;
    stChnStatus.bChn       = FALSE;
    stChnStatus.bInputPort = TRUE;

    do
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret == MI_ERR_SHADOW_BUSY)
        {
            CamOsMsSleep(5);

            if (retry++ > 1000)
            {
                DBG_WRN("Failed To DisableInputPort, Device Busy, Retry Count: %d\n", retry);
            }
        }
        else
        {
            break;
        }
    } while (1);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Failed To DisableInputPort, ret: %d\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                        MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_NULL_PTR;
    MI_SHADOW_SetPortExtraConf_t stSetPortExtraConf;

    if (pstBufExtraConf)
    {
        stSetPortExtraConf.hShadow        = hShadow;
        stSetPortExtraConf.u32ChnId       = u32ChnId;
        stSetPortExtraConf.u32PortId      = u32PortId;
        stSetPortExtraConf.stBufExtraConf = *pstBufExtraConf;
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_INPUTPORT_BUFFER_EXTCONF, &stSetPortExtraConf);
    }

    return s32Ret;
}


MI_S32 MI_SHADOW_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_NULL_PTR;
    MI_SHADOW_SetPortExtraConf_t stSetPortExtraConf;

    if (pstBufExtraConf)
    {
        stSetPortExtraConf.hShadow        = hShadow;
        stSetPortExtraConf.u32ChnId       = u32ChnId;
        stSetPortExtraConf.u32PortId      = u32PortId;
        stSetPortExtraConf.stBufExtraConf = *pstBufExtraConf;
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_OUTPUTPORT_BUFFER_EXTCONF, &stSetPortExtraConf);
    }

    return s32Ret;
}


MI_S32 MI_SHADOW_InitDev(MI_SHADOW_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_WRAPPER_DEVICE_Open() < 0)
    {
        s32Ret = E_MI_ERR_FAILED;
    }
    else
    {
        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}




MI_S32 MI_SHADOW_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
