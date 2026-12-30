#define MI_MODULE_NAME "shadow"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_shadow.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "shadow_ioctl.h"

typedef struct MI_SHADOW_CallbackThreadInfo_s
{
    MI_HANDLE hShadow;
    void *pafCallback[19];
    void *pUsrData;
    MI_U8 *pDumpBuf;
    CamOsThread pthrCb;
    MI_BOOL bRun;
} MI_SHADOW_CallbackThreadInfo_t;

static MI_S8 g_u8CmdBuffer[8][32];
static MI_SHADOW_CallbackThreadInfo_t _stCallbackInfo;

MI_MODULE_DEFINE()

MI_S32 _MI_SHADOW_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32Result)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetCallbackResult_t stSetCallbackResult = {0};

    stSetCallbackResult.hShadow = hShadow;
    stSetCallbackResult.s32Result = s32Result;
    s32Ret = MI_SYSCALL(MI_SHADOW_SET_CALLBACK_RESULT, &stSetCallbackResult);
    return s32Ret;
}

static void *_MI_SHADOW_WaitCallbackThread(void *p)
{
    MI_SHADOW_CallbackInfo_t stCallbackInfo = {0};
    MI_SHADOW_CopyDumpBufFromUser_t stCopyDumpBufFromUser = {0};
    MI_SHADOW_Callback pfCallback = NULL;
    MI_SHADOW_DumpCallback pfDump = NULL;
    MI_SHADOW_CmdCallback pfCmd = NULL;
    int i;

    while (_stCallbackInfo.bRun != 0)
    {
        memset(&stCallbackInfo, 0, sizeof(MI_SHADOW_CallbackInfo_t));
        stCallbackInfo.s32TimeOutMs = 500;
        stCallbackInfo.hShadow = _stCallbackInfo.hShadow;
        memset(g_u8CmdBuffer, 0, 256);
        for (i = 0; i <= 7U; i++)
        {
            stCallbackInfo.argv[i] = &g_u8CmdBuffer[i][0];
        }
        MI_SYSCALL(MI_SHADOW_WAIT_CALLBACK, &stCallbackInfo);
        if (stCallbackInfo.eCallbackEvent == MI_SHADOW_CALLBACK_EVENT_EXIT)
        {
            DBG_INFO(112, "Shadow Callback Exit\n");
            break;
        }
        if (stCallbackInfo.eCallbackEvent == MI_SHADOW_CALLBACK_EVENT_TIMEOUT)
        {
            continue;
        }
        DBG_INFO(121, "Shadow Callback(%d)\n", stCallbackInfo.eCallbackEvent);
        if (stCallbackInfo.eCallbackEvent <= MI_SHADOW_CALLBACK_EVENT_ONUNBINDOUTPUTPORT)
        {
            pfCallback = _stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfCallback != NULL)
            {
                MI_S32 s32Result = 31;
                s32Result = pfCallback(&stCallbackInfo.stChnCurryPort, &stCallbackInfo.stChnPeerPort, _stCallbackInfo.pUsrData);
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
            else
            {
                MI_S32 s32Result = 0;
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
        }
        else if (stCallbackInfo.eCallbackEvent <= MI_SHADOW_CALLBACK_EVENT_ONHELP)
        {
            pfDump = _stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfDump != NULL)
            {
                MI_S32 s32Result = 31;
                s32Result = pfDump(stCallbackInfo.hShadow, stCallbackInfo.u32DevId, _stCallbackInfo.pDumpBuf);
                stCopyDumpBufFromUser.hShadow = stCallbackInfo.hShadow;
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
        else if (stCallbackInfo.eCallbackEvent <= MI_SHADOW_CALLBACK_EVENT_CMDDUMPIMAGE)
        {
            pfCmd = _stCallbackInfo.pafCallback[stCallbackInfo.eCallbackEvent];
            if (pfCmd != NULL)
            {
                MI_S32 s32Result = 31;
                s32Result = pfCmd(stCallbackInfo.hShadow, stCallbackInfo.u32DevId, stCallbackInfo.argc, &stCallbackInfo.argv[0], NULL);
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
            else
            {
                MI_S32 s32Result = 0;
                _MI_SHADOW_SetCallbackResult(stCallbackInfo.hShadow, s32Result);
            }
        }
    }
    DBG_INFO(183, "Exit\n");
    return NULL;
}

static void _MI_SHADOW_CreateWaitCallbackThead(MI_HANDLE hShadow, MI_SHADOW_RegisterDevParams_t *pstDevParams)
{
    _stCallbackInfo.pafCallback[0] = pstDevParams->OnBindInputPort;
    _stCallbackInfo.pafCallback[1] = pstDevParams->OnBindOutputPort;
    _stCallbackInfo.pafCallback[2] = pstDevParams->OnUnBindInputPort;
    _stCallbackInfo.pafCallback[3] = pstDevParams->OnUnBindOutputPort;
    _stCallbackInfo.pafCallback[5] = pstDevParams->OnDumpDevAttr;
    _stCallbackInfo.pafCallback[6] = pstDevParams->OnDumpChannelAttr;
    _stCallbackInfo.pafCallback[7] = pstDevParams->OnDumpInputPortAttr;
    _stCallbackInfo.pafCallback[8] = pstDevParams->OnDumpOutPortAttr;
    _stCallbackInfo.pafCallback[9] = pstDevParams->OnHelp;
    _stCallbackInfo.pafCallback[11] = pstDevParams->CmdDebugLevel;
    _stCallbackInfo.pafCallback[12] = pstDevParams->CmdCheckPoint;
    _stCallbackInfo.pafCallback[13] = pstDevParams->CmdSelfChecking;
    _stCallbackInfo.pafCallback[14] = pstDevParams->CmdWorkModeEnable;
    _stCallbackInfo.pafCallback[15] = pstDevParams->CmdChnEnable;
    _stCallbackInfo.pafCallback[16] = pstDevParams->CmdDumpAllEnable;
    _stCallbackInfo.pafCallback[17] = pstDevParams->CmdDumpImage;
    _stCallbackInfo.pUsrData = pstDevParams->pUsrData;
    _stCallbackInfo.pDumpBuf = pstDevParams->pDumpBuf;
    if (_stCallbackInfo.pafCallback[0] != NULL || _stCallbackInfo.pafCallback[1] != NULL || _stCallbackInfo.pafCallback[2] != NULL || _stCallbackInfo.pafCallback[3] != NULL || _stCallbackInfo.pafCallback[5] != NULL || _stCallbackInfo.pafCallback[6] != NULL || _stCallbackInfo.pafCallback[7] != NULL || _stCallbackInfo.pafCallback[8] != NULL || _stCallbackInfo.pafCallback[9] != NULL || _stCallbackInfo.pafCallback[11] != NULL || _stCallbackInfo.pafCallback[12] != NULL || _stCallbackInfo.pafCallback[13] != NULL || _stCallbackInfo.pafCallback[14] != NULL || _stCallbackInfo.pafCallback[15] != NULL || _stCallbackInfo.pafCallback[16] != NULL || _stCallbackInfo.pafCallback[17] != NULL)
    {
        _stCallbackInfo.bRun = 1;
        _stCallbackInfo.hShadow = hShadow;
        CamOsThreadCreate(&_stCallbackInfo.pthrCb, 0, _MI_SHADOW_WaitCallbackThread, 0);
        CamOsThreadSetName(&_stCallbackInfo.pthrCb, "MI_SHADOW_WaitCallbackThread");
    }
}

MI_S32 MI_SHADOW_RegisterDev(MI_SHADOW_RegisterDevParams_t *pstDevParams, MI_HANDLE *phShadow)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_RegisterDev_t stRegisterDev = {0};

    if (pstDevParams != NULL && phShadow != NULL)
    {
        memset(&stRegisterDev, 0, sizeof(MI_SHADOW_RegisterDev_t));
        memcpy(&stRegisterDev.stModDevInfo, pstDevParams, sizeof(MI_SHADOW_ModuleDevInfo_t));
        s32Ret = MI_SYSCALL(MI_SHADOW_REGISTER_DEV, &stRegisterDev);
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
    MI_S32 s32Ret = 31;
    MI_SHADOW_UnRegisterDev_t stUnRegDev;

    stUnRegDev.hShadow = 0;
    stUnRegDev.hShadow = hShadow;
    _stCallbackInfo.bRun = 0;
    MI_SYSCALL(MI_SHADOW_EXIT_EVENT_THREAD, (MI_SHADOW_RegisterDev_t *)&stUnRegDev);
    if (_stCallbackInfo.pthrCb != NULL)
    {
        CamOsThreadJoin(_stCallbackInfo.pthrCb);
    }
    s32Ret = MI_SYSCALL(MI_SHADOW_UNREGISTER_DEV, &stUnRegDev);
    return s32Ret;
}

MI_S32 MI_SHADOW_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_GetOutputPortBuf_t stGetOutputPortBuf = {0};

    if (pstBufConfig != NULL && pstBufInfo != NULL)
    {
        memset(&stGetOutputPortBuf, 0, sizeof(MI_SHADOW_GetOutputPortBuf_t));
        stGetOutputPortBuf.stGetPortBuf.hShadow = hShadow;
        stGetOutputPortBuf.stGetPortBuf.u32ChnId = u32ChnId;
        stGetOutputPortBuf.stGetPortBuf.u32PortId = u32PortId;
        memcpy(&stGetOutputPortBuf.stBufCfg, pstBufConfig, sizeof(MI_SYS_BufConf_t));
        s32Ret = MI_SYSCALL(MI_SHADOW_GET_OUTPUT_PORT_BUF, &stGetOutputPortBuf);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstBufInfo, &stGetOutputPortBuf.stGetPortBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
            *phBufHandle = stGetOutputPortBuf.stGetPortBuf.hBufHandle;
        }
        else
        {
            memset(pstBufInfo, 26, sizeof(MI_SYS_BufInfo_t));
        }
    }
    if (pbBlockedByRateCtrl != NULL)
    {
        *pbBlockedByRateCtrl = stGetOutputPortBuf.bBlockedByRateCtrl;
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_GetPortBuf_t stGetPortBuf = {0};

    if (pstBufInfo != NULL)
    {
        memset(&stGetPortBuf, 0, sizeof(MI_SHADOW_GetPortBuf_t));
        stGetPortBuf.hShadow = hShadow;
        stGetPortBuf.u32ChnId = u32ChnId;
        stGetPortBuf.u32PortId = u32PortId;
        s32Ret = MI_SYSCALL(MI_SHADOW_GET_INPUT_PORT_BUF, &stGetPortBuf);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstBufInfo, &stGetPortBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
            *phBufHandle = stGetPortBuf.hBufHandle;
        }
        else
        {
            memset(pstBufInfo, 241, sizeof(MI_SYS_BufInfo_t));
        }
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_FinishBuf_t stFinishBuf = {0};

    stFinishBuf.hBufHandle = hBufHandle;
    stFinishBuf.hShadow = hShadow;
    s32Ret = MI_SYSCALL(MI_SHADOW_FINISH_BUF, &stFinishBuf);
    return s32Ret;
}

MI_S32 MI_SHADOW_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_FinishBuf_t stRewindBuf = {0};

    stRewindBuf.hBufHandle = hBufHandle;
    stRewindBuf.hShadow = hShadow;
    s32Ret = MI_SYSCALL(MI_SHADOW_REWIND_BUF, &stRewindBuf);
    return s32Ret;
}

MI_S32 MI_SHADOW_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_WaitOnInputTaskAvailable_t stWaitBufAvailable = {0};

    stWaitBufAvailable.hShadow = hShadow;
    stWaitBufAvailable.u32TimeOutMs = u32TimeOutMs;
    s32Ret = MI_SYSCALL(MI_SHADOW_WAIT_ON_INPUT_TASK_AVAILABLE, &stWaitBufAvailable);
    return s32Ret;
}

MI_S32 MI_SHADOW_EnableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 1;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.bEnable = 1;
    s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = 31;
    MI_S32 retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 1;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.bEnable = 0;
    do
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret != 18)
        {
            break;
        }
        CamOsMsSleep(5);
    } while ((retry++) <= 99);
    if (retry > 99)
    {
        DBG_WRN(417, "Failed To DisableChn, Device Busy, Retry Count: %d\n", retry);
    }
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(421, "Failed To DisableChn, ret: %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_EnableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 0;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.u32PortId = u32PortId;
    stChnStatus.bInputPort = 0;
    stChnStatus.bEnable = 1;
    s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = 31;
    MI_S32 retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 0;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.u32PortId = u32PortId;
    stChnStatus.bInputPort = 0;
    stChnStatus.bEnable = 0;
    do
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret != 18)
        {
            break;
        }
        CamOsMsSleep(5);
    } while ((retry++) > 100);
    if (retry > 100)
    {
        DBG_WRN(465, "Failed To DisableOutputPort, Device Busy, Retry Count: %d\n", retry);
    }
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(468, "Failed To DisableOutputPort, ret: %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_EnableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 0;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.u32PortId = u32PortId;
    stChnStatus.bInputPort = 1;
    stChnStatus.bEnable = 1;
    s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
    return s32Ret;
}

MI_S32 MI_SHADOW_DisableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId)
{
    MI_S32 s32Ret = 31;
    MI_S32 retry = 0;
    MI_SHADOW_SetChannelStatus_t stChnStatus = {0};

    stChnStatus.hShadow = hShadow;
    stChnStatus.bChn = 0;
    stChnStatus.u32ChnId = u32ChnId;
    stChnStatus.u32PortId = u32PortId;
    stChnStatus.bInputPort = 1;
    stChnStatus.bEnable = 0;
    while (1)
    {
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_CHANNEL_STATUS, &stChnStatus);
        if (s32Ret != 18)
        {
            break;
        }
        CamOsMsSleep(5);
        if ((retry++) > 1000)
        {
            DBG_WRN(508, "Failed To DisableInputPort, Device Busy, Retry Count: %d\n", retry);
        }
    }
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(516, "Failed To DisableInputPort, ret: %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetPortExtraConf_t stSetPortExtraConf = {0};

    if (pstBufExtraConf != NULL)
    {
        memset(&stSetPortExtraConf, 0, sizeof(MI_SHADOW_SetPortExtraConf_t));
        stSetPortExtraConf.hShadow = hShadow;
        stSetPortExtraConf.u32ChnId = u32ChnId;
        stSetPortExtraConf.u32PortId = u32PortId;
        memcpy(&stSetPortExtraConf.stBufExtraConf, pstBufExtraConf, sizeof(MI_SYS_FrameBufExtraConfig_t));
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_INPUT_PORT_BUF_EXT_CONF, &stSetPortExtraConf);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret = 31;
    MI_SHADOW_SetPortExtraConf_t stSetPortExtraConf = {0};

    if (pstBufExtraConf != NULL)
    {
        memset(&stSetPortExtraConf, 0, sizeof(MI_SHADOW_SetPortExtraConf_t));
        stSetPortExtraConf.hShadow = hShadow;
        stSetPortExtraConf.u32ChnId = u32ChnId;
        stSetPortExtraConf.u32PortId = u32PortId;
        memcpy(&stSetPortExtraConf.stBufExtraConf, pstBufExtraConf, sizeof(MI_SYS_FrameBufExtraConfig_t));
        s32Ret = MI_SYSCALL(MI_SHADOW_SET_OUTPUT_PORT_BUF_EXT_CONF, &stSetPortExtraConf);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_InitDev(MI_SHADOW_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_SHADOW_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
