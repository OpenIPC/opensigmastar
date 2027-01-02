/*
 * The threads for the network and the serial port are shared with infinity6c.
 * Its MI_IQSERVER_Open and MI_IQSERVER_Close know only these two, so they get
 * other names here and serve the network protocol, which is the default.
 */
#include "mi_iqserver.h"

#pragma GCC visibility push(hidden)

MI_S32 MI_IQSERVER_NetworkOpen(void);
MI_S32 MI_IQSERVER_NetworkClose(void);

#pragma GCC visibility pop

#define MI_IQSERVER_Open MI_IQSERVER_NetworkOpen
#define MI_IQSERVER_Close MI_IQSERVER_NetworkClose
#include "../../infinity6c/libmi_iqserver/iqserver_api.c"
#undef MI_IQSERVER_Open
#undef MI_IQSERVER_Close

#include "iqserver_usb.h"

/* What the application chose. MI_IQSERVER_GetProtocolType() also changes when the serial debug thread starts. */
static MI_IQSERVER_ProtocolType_e g_eSelectedProtocol = E_MI_IQSERVER_PROTOCOL_NETWORK;
static MI_IQSERVER_ProtocolType_e g_eOpenProtocol = E_MI_IQSERVER_PROTOCOL_MAX;

static MI_S32 _MI_IQSERVER_UartOpen(void)
{
    MI_S32 ret = 0;
    pid_t pid = -1;
    pthread_attr_t attr;

    bUartCmdHdlExit = 0;
    bUartListenHdlExit = 0;

    if (!MI_IQSERVER_GetUartDebugEnable())
        return 0;

    IQSERVER_INFO("isp uart debug enable.\n");
    getShPidByName(&pid);
    IQSERVER_INFO("sh pid is %d.\n", pid);
    if (pid <= 0)
        return 0;

    kill(pid, SIGSTOP);
    g_stoppedShPid = pid;

    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
    ret = pthread_create(&threadUartListenHdl, &attr, thread_uart_listen_handle, NULL);
    IQSERVER_INFO("create uart listen thread ret is %d\n", ret);
    pthread_attr_destroy(&attr);
    if (ret != 0)
        _MI_IQSERVER_ContinueSh();

    return ret;
}

MI_S32 MI_IQSERVER_SetProtocol(MI_IQSERVER_ProtocolType_e type)
{
    if (type >= E_MI_IQSERVER_PROTOCOL_MAX)
    {
        IQSERVER_ERR("%d protocol not support.\n", type);
        return -1;
    }

    g_eSelectedProtocol = type;
    MI_IQSERVER_SetProtocolType(type);

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_Open(void)
{
    if (g_eOpenProtocol != E_MI_IQSERVER_PROTOCOL_MAX && g_eOpenProtocol != g_eSelectedProtocol)
        MI_IQSERVER_Close();
    g_eOpenProtocol = g_eSelectedProtocol;

    switch (g_eSelectedProtocol)
    {
        case E_MI_IQSERVER_PROTOCOL_UVC:
            return MI_IQSERVER_UsbOpen();
        case E_MI_IQSERVER_PROTOCOL_UART:
            return _MI_IQSERVER_UartOpen();
        default:
            return MI_IQSERVER_NetworkOpen();
    }
}

MI_S32 MI_IQSERVER_Close(void)
{
    /* The application may have chosen another protocol since it opened the server. */
    MI_IQSERVER_ProtocolType_e eProtocol =
        g_eOpenProtocol != E_MI_IQSERVER_PROTOCOL_MAX ? g_eOpenProtocol : g_eSelectedProtocol;

    g_eOpenProtocol = E_MI_IQSERVER_PROTOCOL_MAX;
    switch (eProtocol)
    {
        case E_MI_IQSERVER_PROTOCOL_UVC:
            MI_IQSERVER_UsbClose();
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            bUartCmdHdlExit = 1;
            bUartListenHdlExit = 1;
            _MI_IQSERVER_ContinueSh();
            break;
        default:
            return MI_IQSERVER_NetworkClose();
    }
    IQSERVER_INFO("iqserver closed\n");

    return MI_IQSERVER_OK;
}
