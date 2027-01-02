/*
 * The threads for the network and the serial port are shared with infinity6c.
 * Open starts only the protocol that was chosen, the network by default.
 */
#include "../../infinity6c/libmi_iqserver/iqserver_api.c"
#include "iqserver_usb.h"

static MI_S32 _MI_IQSERVER_StartThread(pthread_t *thread, void *(*func)(), const char *name)
{
    MI_S32 ret = 0;
    pthread_attr_t attr;

    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
    ret = pthread_create(thread, &attr, func, NULL);
    IQSERVER_INFO("create %s listen thread ret is %d\n", name, ret);
    pthread_attr_destroy(&attr);

    return ret;
}

/* The shell on the serial port, stopped while the server uses the port. */
static pid_t g_stoppedShPid = -1;

static void _MI_IQSERVER_ContinueSh(void)
{
    if (g_stoppedShPid > 0)
        kill(g_stoppedShPid, SIGCONT);
    g_stoppedShPid = -1;
}

static MI_S32 _MI_IQSERVER_UartOpen(void)
{
    MI_S32 ret = 0;
    pid_t pid = -1;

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
    ret = _MI_IQSERVER_StartThread(&threadUartListenHdl, thread_uart_listen_handle, "uart");
    if (ret == 0)
        MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_UART);
    else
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

    MI_IQSERVER_SetProtocolType(type);

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_Open(void)
{
    switch (MI_IQSERVER_GetProtocolType())
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            bNetCmdHdlExit = 0;
            bNetListenHdlExit = 0;
            return _MI_IQSERVER_StartThread(&threadNetListenHdl, thread_network_listen_handle, "network");
        case E_MI_IQSERVER_PROTOCOL_UVC:
            return MI_IQSERVER_UsbOpen();
        case E_MI_IQSERVER_PROTOCOL_UART:
            return _MI_IQSERVER_UartOpen();
        default:
            return -1;
    }
}

MI_S32 MI_IQSERVER_Close(void)
{
    switch (MI_IQSERVER_GetProtocolType())
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            bNetCmdHdlExit = 1;
            bNetListenHdlExit = 1;
            break;
        case E_MI_IQSERVER_PROTOCOL_UVC:
            MI_IQSERVER_UsbClose();
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            bUartCmdHdlExit = 1;
            bUartListenHdlExit = 1;
            _MI_IQSERVER_ContinueSh();
            break;
        default:
            break;
    }
    IQSERVER_INFO("iqserver closed\n");

    return MI_IQSERVER_OK;
}
