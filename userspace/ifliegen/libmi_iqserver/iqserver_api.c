#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "mi_sys.h"
#include "mi_isp.h"
#include "mi_isp_iq.h"
#include "mi_iqserver.h"

#include "iqserver_type.h"
#include "iqserver_common.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_net_fun.h"
#include "iqserver_uart_func.h"

#define IQSERVER_API_FILE "iqserver_api.c"
#define IQSERVER_BUFF_SIZE (50 * 1024)
#define IQSERVER_USB_RESPONSE_SIZE 32
#define IQSERVER_SOCK_TIMEOUT_MS 120000
#define IQSERVER_SOCK_BUFF_SIZE (128 * 1024)
#define IQSERVER_LISTEN_PORT 9876
#define IQSERVER_THREAD_STACK_SIZE (500 * 1024)
#define IQSERVER_SELECT_TIMEOUT_MS 1000
#define IQSERVER_UART_START_CMD "iq uart start"

void *MI_IQSERVER_ThreadNetworkCmdHandle(void *arg);
void *MI_IQSERVER_ThreadNetworkListenHandle(void *arg);
void *MI_IQSERVER_ThreadLinuxUartCmdHandle(void *arg);
void *MI_IQSERVER_ThreadUartListenHandle(void *arg);

MI_U32 g_usbBufSize = 150 * 1024;


static volatile int g_bNetCmdHdlExit = 0;
static volatile int g_bNetListenHdlExit = 0;
static pthread_t g_threadNetCmdHdl;
static pthread_t g_threadNetListenHdl;
static pthread_t g_threadUartCmdHdl;
static pthread_t g_threadUartListenHdl;
static volatile MI_BOOL g_isThreadRuning = FALSE;
static volatile MI_U8 g_bUartCmdHdlExit = 0;
static volatile MI_U8 g_bUartListenHdlExit = 0;
static volatile MI_BOOL g_isUartThreadRuning = FALSE;
static MI_BOOL g_usbInit = FALSE;
static MI_IQSERVER_UsbInfo_t g_usbInfo;

void *MI_IQSERVER_ThreadNetworkCmdHandle(void *arg)
{
    MI_S32 ret = 0;
    MI_S32 Sock = *(MI_S32 *)arg;
    MI_IQSERVER_CmdHeader_t CmdHeader;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_Buff_t stGetBuf;
    MI_IQSERVER_Buff_t stISPBuf;

    memset(&stCmdData, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stGetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));

    if (pthread_detach(pthread_self()) != 0)
    {
        IQSERVER_ERR("thread detach fail.\n");
        goto exit;
    }

    if (Sock < 0)
        goto exit;

    IQSERVER_INFO("socket timeout %d, buf size %d\n", IQSERVER_SOCK_TIMEOUT_MS, IQSERVER_SOCK_BUFF_SIZE);
    MI_IQSERVER_MstSetSockAttr(Sock, IQSERVER_SOCK_TIMEOUT_MS, IQSERVER_SOCK_TIMEOUT_MS, IQSERVER_SOCK_BUFF_SIZE,
                               IQSERVER_SOCK_BUFF_SIZE);
    MI_IQSERVER_MstSetSockNoBlock(Sock);

    stCmdData.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stCmdData.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc cmddata fail\n");
        goto exit;
    }

    stGetBuf.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stGetBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc getbuf fail\n");
        goto exit;
    }

    stCmdData.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;
    stGetBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, (void **)&stISPBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("vpe alloc isp buffer failed:%d\n", ret);
        goto exit;
    }
    stISPBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    while (!g_bNetCmdHdlExit)
    {
        ret = MI_IQSERVER_MstSelect(&Sock, 1, 0x1, IQSERVER_SELECT_TIMEOUT_MS);
        if (ret == -1)
        {
            IQSERVER_ERR("select failed\n");
            break;
        }

        if (ret != 0 && ret == (Sock | 0x10000))
        {
            memset(&CmdHeader, 0, sizeof(MI_IQSERVER_CmdHeader_t));

            ret = MI_IQSERVER_MstNoBlockRecv(Sock, (char *)&CmdHeader, sizeof(MI_IQSERVER_CmdHeader_t),
                                   sizeof(MI_IQSERVER_CmdHeader_t));
            if (ret <= 0)
            {
                IQSERVER_WARN("sock colse:ret=%d\n", ret);
                break;
            }
            else if (ret != sizeof(MI_IQSERVER_CmdHeader_t))
            {
                IQSERVER_ERR("sock ret(%d)!=len(%zu)\n", ret, sizeof(MI_IQSERVER_CmdHeader_t));
                continue;
            }

            if (CmdHeader.CmdLen <= 1)
            {
                MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                continue;
            }

            if (CmdHeader.CmdType == E_MI_IQSERVER_CMD_UPLOAD_FILE)
            {
                IQSERVER_INFO("buff size is %u, data size is %u\n", stCmdData.u32Size, CmdHeader.CmdLen);
                ret = MI_IQSERVER_MstNoBlockRecvWriteToFile(Sock, stCmdData.stBuffArray.pBufAddr,
                                                    stCmdData.stBuffArray.u32BuffSize, CmdHeader.CmdLen);
                if (ret != CmdHeader.CmdLen)
                {
                    IQSERVER_ERR("receive error ret(%d)!=len(%u)\n", ret, CmdHeader.CmdLen);
                    MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    continue;
                }
            }
            else
            {
                if (MI_IQSERVER_CheckBuffSize(&stCmdData.stBuffArray, CmdHeader.CmdLen) == -1)
                {
                    IQSERVER_ERR("cmd data alloc failed, size:%u\n", CmdHeader.CmdLen);
                    break;
                }

                ret = MI_IQSERVER_MstNoBlockRecv(Sock, stCmdData.stBuffArray.pBufAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                if (ret != CmdHeader.CmdLen)
                {
                    IQSERVER_ERR("receive error ret(%d)!=len(%u)\n", ret, CmdHeader.CmdLen);
                    MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    continue;
                }
                stCmdData.stBuffArray.u32ContentSize = CmdHeader.CmdLen;
            }

            ret = MI_IQSERVER_ProcessCmd(CmdHeader, &stCmdData, &stGetBuf, &stISPBuf);
            if (ret != 0)
            {
                if (ret < 0)
                    IQSERVER_ERR("Parse Command error ret = %d\n", ret);
                else
                    IQSERVER_ERR("Parse Command error ret = 0x%x\n", ret);
                MI_IQSERVER_ReleaseData(&stGetBuf);
                MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                continue;
            }

            ret = MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_OK, stGetBuf.u32Size,
                                                 E_MI_IQSERVER_PROTOCOL_NETWORK);
            if (ret == 0 && stGetBuf.u32Size && stGetBuf.stBuffArray.pBufAddr)
                MI_IQSERVER_SendResponseData(&Sock, &stGetBuf, stGetBuf.u32Size, E_MI_IQSERVER_PROTOCOL_NETWORK);
            else
                MI_IQSERVER_ReleaseData(&stGetBuf);

            stGetBuf.u32Type = E_MI_IQSERVER_BUFF_IQ;
            stGetBuf.u32Size = 0;
            stGetBuf.stBuffArray.u64Handle = 0;
            stGetBuf.stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
            stGetBuf.stBuffArray.u32ContentSize = 0;
            stGetBuf.stBuffArray.pVirAddr = NULL;
            memset(&stGetBuf.stBuffArray.stPictureInfo, 0, sizeof(MI_IQSERVER_PictureInfo_t));
            if (stGetBuf.stBuffArray.pBufAddr)
                memset(stGetBuf.stBuffArray.pBufAddr, 0, stGetBuf.stBuffArray.u32BuffSize);
        }
    }

exit:
    if (stCmdData.stBuffArray.pBufAddr)
        free(stCmdData.stBuffArray.pBufAddr);
    if (stGetBuf.stBuffArray.pBufAddr)
        free(stGetBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr)
        MI_ISP_Free_IQDataBuf(stISPBuf.stBuffArray.pBufAddr);
    MI_IQSERVER_MstSockClose(Sock);
    g_isThreadRuning = FALSE;
    pthread_exit(NULL);
}

void *MI_IQSERVER_ThreadNetworkListenHandle(void *arg)
{
    MI_S32 ret = 0;
    MI_S32 s32Size = 0;
    MI_S32 hConnSock = -1;
    MI_S32 hListenSock = -1;
    struct sockaddr_in stSockAddr;
    pthread_attr_t attr;

    if (pthread_detach(pthread_self()) != 0)
    {
        IQSERVER_ERR("thread detach fail.\n");
        return NULL;
    }

    while (!g_bNetListenHdlExit)
    {
        if (hListenSock < 0)
        {
            hListenSock = MI_IQSERVER_MstListenSockCreate(IQSERVER_LISTEN_PORT);
            if (hListenSock < 0)
            {
                printf("[%s][%s] create listen port failed \n", IQSERVER_API_FILE, __func__);
                return NULL;
            }
        }

        ret = MI_IQSERVER_MstSelect(&hListenSock, 1, 0x1, IQSERVER_SELECT_TIMEOUT_MS);
        if (ret == -1)
        {
            printf("[%s][%s] MI_IQSERVER_MstSelect failed,%s \n", IQSERVER_API_FILE, __func__, strerror(errno));
            MI_IQSERVER_MstSockClose(hListenSock);
            hListenSock = -1;
            continue;
        }

        if (ret != 0 && ret == (hListenSock | 0x10000))
        {
            if (g_isThreadRuning)
            {
                IQSERVER_INFO("iqserver new connect and exit old.\n");
                g_bNetCmdHdlExit = 1;
                while (g_isThreadRuning)
                    usleep(10 * 1000);
            }

            s32Size = sizeof(struct sockaddr_in);
            hConnSock = MI_IQSERVER_MstSockAccept(hListenSock, (struct sockaddr *)&stSockAddr, &s32Size);
            if (hConnSock < 0)
            {
                printf("[%s][%s] accept failed,%s \n", IQSERVER_API_FILE, __func__, strerror(errno));
                continue;
            }

            g_bNetCmdHdlExit = 0;
            if (pthread_attr_init(&attr) != 0)
            {
                IQSERVER_ERR("thread attr init fail.\n");
                MI_IQSERVER_MstSockClose(hConnSock);
                break;
            }

            if (pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE) != 0)
            {
                IQSERVER_ERR("thread attr set stack size fail.\n");
                pthread_attr_destroy(&attr);
                MI_IQSERVER_MstSockClose(hConnSock);
                break;
            }

            g_isThreadRuning = TRUE;
            if (pthread_create(&g_threadNetCmdHdl, &attr, MI_IQSERVER_ThreadNetworkCmdHandle, &hConnSock) == 0)
            {
                MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_NETWORK);
            }
            else
            {
                g_isThreadRuning = FALSE;
                MI_IQSERVER_MstSockClose(hConnSock);
            }

            if (pthread_attr_destroy(&attr) != 0)
            {
                IQSERVER_ERR("thread destroy fail.\n");
                break;
            }
        }
    }

    MI_IQSERVER_MstSockClose(hListenSock);
    pthread_exit(NULL);
}

static inline void _MI_IQSERVER_GetShPidByName(pid_t *pid)
{
    FILE *fp = NULL;
    char buffer[10] = {0};

    fp = popen("ps -e | grep '/bin/sh' | awk '{print $1}'", "r");
    if (fp == NULL)
    {
        IQSERVER_ERR("get sh pid fail.\n");
        return;
    }

    if (fgets(buffer, sizeof(buffer), fp) != NULL)
        *pid = atoi(buffer);
    pclose(fp);
}

void *MI_IQSERVER_ThreadLinuxUartCmdHandle(void *arg)
{
    MI_S32 ttyfd = *(MI_S32 *)arg;
    MI_S32 ret = 0;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_Buff_t stGetBuf;
    MI_IQSERVER_Buff_t stISPBuf;
    MI_IQSERVER_CmdHeader_t CmdHeader;

    memset(&stCmdData, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stGetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));

    if (pthread_detach(pthread_self()) != 0)
    {
        IQSERVER_ERR("thread detach fail.\n");
        goto exit;
    }

    if (ttyfd < 0)
        goto exit;

    stCmdData.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stCmdData.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc cmddata fail\n");
        goto exit;
    }

    stGetBuf.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stGetBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc getbuf fail\n");
        goto exit;
    }

    stCmdData.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;
    stGetBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, (void **)&stISPBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("vpe alloc isp buffer failed:%d\n", ret);
        goto exit;
    }
    stISPBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    while (!g_bUartCmdHdlExit)
    {
        ret = MI_IQSERVER_MstUartSelect(ttyfd, IQSERVER_SELECT_TIMEOUT_MS);
        if (ret == -1)
        {
            IQSERVER_ERR("select failed\n");
            break;
        }
        else if (ret == 0)
        {
            continue;
        }

        memset(&CmdHeader, 0, sizeof(MI_IQSERVER_CmdHeader_t));

        ret = MI_IQSERVER_MstUartRead(ttyfd, (char *)&CmdHeader, sizeof(MI_IQSERVER_CmdHeader_t),
                           sizeof(MI_IQSERVER_CmdHeader_t));
        if (ret != sizeof(MI_IQSERVER_CmdHeader_t))
        {
            IQSERVER_INFO("uart close.\n");
            break;
        }

        if (CmdHeader.CmdLen <= 1)
        {
            MI_IQSERVER_SendResponseHeader(&ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
            continue;
        }

        if (MI_IQSERVER_CheckBuffSize(&stCmdData.stBuffArray, CmdHeader.CmdLen) == -1)
        {
            IQSERVER_ERR("cmd data alloc failed, size:%u\n", CmdHeader.CmdLen);
            break;
        }

        ret = MI_IQSERVER_MstUartRead(ttyfd, stCmdData.stBuffArray.pBufAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
        if (ret != CmdHeader.CmdLen)
        {
            IQSERVER_ERR("receive error ret(%d)!=len(%u)\n", ret, CmdHeader.CmdLen);
            MI_IQSERVER_SendResponseHeader(&ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
            continue;
        }
        stCmdData.stBuffArray.u32ContentSize = CmdHeader.CmdLen;

        ret = MI_IQSERVER_ProcessCmd(CmdHeader, &stCmdData, &stGetBuf, &stISPBuf);
        if (ret != 0)
        {
            IQSERVER_ERR("Parse Command error ret = 0x%x\n", ret);
            MI_IQSERVER_ReleaseData(&stGetBuf);
            MI_IQSERVER_SendResponseHeader(&ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
            continue;
        }

        ret = MI_IQSERVER_SendResponseHeader(&ttyfd, E_MI_IQSERVER_RES_OK, stGetBuf.u32Size,
                                             E_MI_IQSERVER_PROTOCOL_UART);
        if (ret == 0 && stGetBuf.u32Size && stGetBuf.stBuffArray.pBufAddr)
            MI_IQSERVER_SendResponseData(&ttyfd, &stGetBuf, stGetBuf.u32Size, E_MI_IQSERVER_PROTOCOL_UART);
        else
            MI_IQSERVER_ReleaseData(&stGetBuf);

        stGetBuf.u32Type = E_MI_IQSERVER_BUFF_IQ;
        stGetBuf.u32Size = 0;
        stGetBuf.stBuffArray.u64Handle = 0;
        stGetBuf.stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
        stGetBuf.stBuffArray.u32ContentSize = 0;
        stGetBuf.stBuffArray.pVirAddr = NULL;
        memset(&stGetBuf.stBuffArray.stPictureInfo, 0, sizeof(MI_IQSERVER_PictureInfo_t));
        if (stGetBuf.stBuffArray.pBufAddr)
            memset(stGetBuf.stBuffArray.pBufAddr, 0, stGetBuf.stBuffArray.u32BuffSize);
    }

exit:
    if (stCmdData.stBuffArray.pBufAddr)
        free(stCmdData.stBuffArray.pBufAddr);
    if (stGetBuf.stBuffArray.pBufAddr)
        free(stGetBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr)
        MI_ISP_Free_IQDataBuf(stISPBuf.stBuffArray.pBufAddr);
    MI_IQSERVER_MstUartFdClose(ttyfd);
    g_isUartThreadRuning = FALSE;
    pthread_exit(NULL);
}

void *MI_IQSERVER_ThreadUartListenHandle(void *arg)
{
    MI_S32 ret = 0;
    MI_S32 ttyFd = -1;
    char strStart[14] = {0};
    pthread_attr_t attr;
    MI_U32 len = strlen(IQSERVER_UART_START_CMD);

    if (pthread_detach(pthread_self()) != 0)
    {
        IQSERVER_ERR("thread detach fail.\n");
        return NULL;
    }

    while (!g_bUartListenHdlExit)
    {
        if (ttyFd < 0)
        {
            ttyFd = MI_IQSERVER_MstOpenUartDevice("/dev/ttyS0");
            if (ttyFd < 0)
            {
                printf("[%s][%s] create listen port failed \n", IQSERVER_API_FILE, __func__);
                return NULL;
            }
        }

        if (g_isUartThreadRuning)
        {
            usleep(30 * 1000);
            continue;
        }

        ret = MI_IQSERVER_MstUartSelect(ttyFd, 3);
        if (ret < 0)
        {
            printf("[%s][%s] MI_IQSERVER_MstSelect failed,%s \n", IQSERVER_API_FILE, __func__, strerror(errno));
            MI_IQSERVER_MstUartFdClose(ttyFd);
            ttyFd = -1;
            continue;
        }
        else if (ret == 0)
        {
            continue;
        }

        ret = MI_IQSERVER_MstUartRead(ttyFd, strStart, len, len);
        if (ret != len)
            continue;

        strStart[len] = '\0';
        if (strcmp(strStart, IQSERVER_UART_START_CMD) != 0)
            continue;

        IQSERVER_INFO("uart connect start.\n");

        if (g_isThreadRuning || g_isUartThreadRuning)
        {
            usleep(30 * 1000);
            continue;
        }

        if (pthread_attr_init(&attr) != 0)
        {
            IQSERVER_ERR("thread attr init fail.\n");
            break;
        }

        if (pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE) != 0)
        {
            IQSERVER_ERR("thread attr set stack size fail.\n");
            pthread_attr_destroy(&attr);
            break;
        }

        g_isUartThreadRuning = TRUE;
        if (pthread_create(&g_threadUartCmdHdl, &attr, MI_IQSERVER_ThreadLinuxUartCmdHandle, &ttyFd) != 0)
            g_isUartThreadRuning = FALSE;

        if (pthread_attr_destroy(&attr) != 0)
        {
            IQSERVER_ERR("thread destroy fail.\n");
            break;
        }
    }

    if (g_isUartThreadRuning)
        return NULL;

    MI_IQSERVER_MstUartFdClose(ttyFd);
    pthread_exit(NULL);
}

MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *))
{
    if (func == NULL)
        return MI_ERR_IQSERVER_NULL_PTR;

    MI_IQSERVER_SetInternalCustFunc(func);

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_SetDataPath(char *path)
{
    return MI_IQSERVER_SetIQDataPath(path);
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

static MI_S32 _MI_IQSERVER_NetworkInit(void)
{
    MI_S32 ret = 0;
    pthread_attr_t attr;

    g_bNetCmdHdlExit = 0;
    g_bNetListenHdlExit = 0;

    if (pthread_attr_init(&attr) != 0)
    {
        IQSERVER_ERR("thread attr init fail.\n");
        return -1;
    }

    if (pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE) != 0)
    {
        IQSERVER_ERR("thread attr set stack size fail.\n");
        ret = -1;
    }
    else
    {
        ret = pthread_create(&g_threadNetListenHdl, &attr, MI_IQSERVER_ThreadNetworkListenHandle, NULL);
        IQSERVER_INFO("create network listen thread ret is %d\n", ret);
        if (ret != 0)
            IQSERVER_ERR("thread create fail.\n");
    }

    if (pthread_attr_destroy(&attr) != 0)
    {
        IQSERVER_ERR("thread destroy fail.\n");
        ret = -1;
    }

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

static MI_S32 _MI_IQSERVER_UartInit(void)
{
    MI_S32 ret = 0;
    pid_t pid = -1;
    pthread_attr_t attr;

    g_bUartCmdHdlExit = 0;
    g_bUartListenHdlExit = 0;

    if (pthread_attr_init(&attr) != 0)
    {
        IQSERVER_ERR("thread attr init fail.\n");
        return -1;
    }

    if (pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE) != 0)
    {
        IQSERVER_ERR("thread attr set stack size fail.\n");
        pthread_attr_destroy(&attr);
        return -1;
    }

    if (MI_IQSERVER_GetUartDebugEnable())
    {
        IQSERVER_INFO("isp uart debug enable.\n");
        _MI_IQSERVER_GetShPidByName(&pid);
        IQSERVER_INFO("sh pid is %d.\n", pid);
        if (pid > 0)
        {
            kill(pid, SIGSTOP);
            g_stoppedShPid = pid;

            ret = pthread_create(&g_threadUartListenHdl, &attr, MI_IQSERVER_ThreadUartListenHandle, NULL);
            IQSERVER_INFO("create uart listen thread ret is %d\n", ret);
            if (ret == 0)
            {
                MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_UART);
            }
            else
            {
                IQSERVER_ERR("thread create fail.\n");
                _MI_IQSERVER_ContinueSh();
            }
        }
    }

    if (pthread_attr_destroy(&attr) != 0)
    {
        IQSERVER_ERR("thread destroy fail.\n");
        ret = -1;
    }

    return ret;
}

static void _MI_IQSERVER_UsbFreeBuf(void)
{
    if (g_usbInfo.stUsbIspBuf.stBuffArray.pBufAddr != NULL)
    {
        MI_ISP_Free_IQDataBuf(g_usbInfo.stUsbIspBuf.stBuffArray.pBufAddr);
        g_usbInfo.stUsbIspBuf.stBuffArray.pBufAddr = NULL;
        g_usbInfo.stUsbIspBuf.stBuffArray.u32BuffSize = 0;
        g_usbInfo.stUsbIspBuf.stBuffArray.u32ContentSize = 0;
    }

    if (g_usbInfo.pCmdBuf != NULL)
    {
        free(g_usbInfo.pCmdBuf);
        g_usbInfo.pCmdBuf = NULL;
    }

    if (g_usbInfo.stUsbBuf.stBuffArray.pBufAddr != NULL)
    {
        free(g_usbInfo.stUsbBuf.stBuffArray.pBufAddr);
        g_usbInfo.stUsbBuf.stBuffArray.pBufAddr = NULL;
    }
}

static MI_S32 _MI_IQSERVER_UsbInit(void)
{
    MI_S32 ret = 0;

    if (g_usbInit)
        return 0;

    memset(&g_usbInfo, 0, sizeof(MI_IQSERVER_UsbInfo_t));
    ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, (void **)&g_usbInfo.stUsbIspBuf.stBuffArray.pBufAddr);
    if (ret != 0)
    {
        IQSERVER_ERR("alloc ISP buf fail.\n");
        goto exit_and_free;
    }
    g_usbInfo.stUsbIspBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;
    g_usbInfo.stUsbIspBuf.stBuffArray.u32ContentSize = 0;

    ret = -1;
    g_usbInfo.pCmdBuf = malloc(IQSERVER_BUFF_SIZE + IQSERVER_USB_RESPONSE_SIZE);
    if (g_usbInfo.pCmdBuf == NULL)
    {
        IQSERVER_ERR("[ERR] Allocal buffer for PCAM_IQCMD.\n");
        goto exit_and_free;
    }

    g_usbInfo.stUsbBuf.stBuffArray.pBufAddr = malloc(g_usbBufSize);
    if (g_usbInfo.stUsbBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("[ERR] Allocal buffer for PCAM_IQDATA.\n");
        goto exit_and_free;
    }
    g_usbInfo.stUsbBuf.stBuffArray.u32BuffSize = g_usbBufSize;
    g_usbInfo.stUsbBuf.stBuffArray.u32ContentSize = g_usbBufSize;
    g_usbInit = TRUE;

    return 0;

exit_and_free:
    _MI_IQSERVER_UsbFreeBuf();

    return ret;
}

static void _MI_IQSERVER_UsbReleaseData(void)
{
    MI_IQSERVER_BuffArray_t *pHead = &g_usbInfo.stUsbBuf.stBuffArray;

    if (pHead->u64Handle)
    {
        if (pHead->u32MemType == E_MI_IQSERVER_MEM_SYS)
            MI_SYS_ChnOutputPortPutBuf(pHead->u64Handle);
        else if (pHead->u32MemType == E_MI_IQSERVER_MEM_MMA)
            MI_IQSERVER_FreeDmaBuffer(pHead->u64Handle, pHead->pVirAddr, pHead->u32ContentSize);
    }
    MI_IQSERVER_DestroyData(&g_usbInfo.stUsbBuf);

    g_usbInfo.stUsbBuf.u32Size = 0;
    pHead->u64Handle = 0;
    pHead->u32MemType = E_MI_IQSERVER_MEM_SYS;
    pHead->u32ContentSize = 0;
    pHead->pVirAddr = NULL;
}

MI_S32 MI_IQSERVER_Open(void)
{
    MI_S32 ret = -1;

    switch (MI_IQSERVER_GetProtocolType())
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            ret = _MI_IQSERVER_NetworkInit();
            break;
        case E_MI_IQSERVER_PROTOCOL_UVC:
            ret = _MI_IQSERVER_UsbInit();
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            ret = _MI_IQSERVER_UartInit();
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_IQSERVER_SetCmdData(MI_IQSERVER_CMD_TYPE_e type, void *data, MI_U32 len)
{
    if (data == NULL || len < sizeof(MI_U16))
    {
        IQSERVER_ERR("data is invalid.\n");
        return -1;
    }

    switch (type)
    {
        case E_MI_IQSERVER_USB_CMD_LEN:
            if (g_usbInfo.stUsbBuf.u32Type != E_MI_IQSERVER_BUFF_IQ)
                _MI_IQSERVER_UsbReleaseData();
            g_usbInfo.u16DataType = 0;
            g_usbInfo.u16CmdBufPos = 0;
            g_usbInfo.u32DataBufPos = 0;
            g_usbInfo.u16CmdLen = *(MI_U16 *)data;
            break;
        case E_MI_IQSERVER_USB_CMD_TYPE:
            g_usbInfo.u16DataType = *(MI_U16 *)data;
            break;
        default:
            IQSERVER_ERR("usb cmd type %d not support.\n", type);
            return -1;
    }

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_PutBuf(void *data, MI_S32 len)
{
    MI_S32 ret = 0;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_CmdHeader_t stCmdHeader;
    MI_S32 s32CmdRespone[IQSERVER_USB_RESPONSE_SIZE / sizeof(MI_S32)] = {0};

    if (g_usbInfo.u16CmdBufPos + len > IQSERVER_BUFF_SIZE)
    {
        IQSERVER_ERR("receive cmd len %d exceed max size %d\n", len, IQSERVER_BUFF_SIZE);
        return -1;
    }

    if (data == NULL || len < 0 || g_usbInfo.pCmdBuf == NULL)
        return -1;

    if (g_usbInfo.u16CmdBufPos >= g_usbInfo.u16CmdLen)
        return MI_IQSERVER_OK;

    memcpy(g_usbInfo.pCmdBuf + g_usbInfo.u16CmdBufPos, data, len);
    g_usbInfo.u16CmdBufPos += len;
    if (g_usbInfo.u16CmdBufPos < g_usbInfo.u16CmdLen)
        return MI_IQSERVER_OK;

    if (g_usbInfo.u16CmdLen < sizeof(MI_IQSERVER_CmdHeader_t))
        return -1;

    memset(&stCmdData, 0, sizeof(MI_IQSERVER_Buff_t));
    memcpy(&stCmdHeader, g_usbInfo.pCmdBuf, sizeof(MI_IQSERVER_CmdHeader_t));
    stCmdData.stBuffArray.pBufAddr = (char *)g_usbInfo.pCmdBuf + sizeof(MI_IQSERVER_CmdHeader_t);
    stCmdData.stBuffArray.u32ContentSize = g_usbInfo.u16CmdLen - sizeof(MI_IQSERVER_CmdHeader_t);
    ret = MI_IQSERVER_ProcessCmd(stCmdHeader, &stCmdData, &g_usbInfo.stUsbBuf, &g_usbInfo.stUsbIspBuf);
    if (ret == 0)
    {
        s32CmdRespone[0] = 0;
        s32CmdRespone[1] = g_usbInfo.stUsbBuf.u32Size;
        g_usbInfo.u32DataLen = g_usbInfo.stUsbBuf.u32Size;
    }
    else
    {
        s32CmdRespone[0] = -1;
        s32CmdRespone[1] = 0;
        g_usbInfo.stUsbBuf.u32Size = 0;
        if (g_usbInfo.stUsbBuf.stBuffArray.pBufAddr != NULL)
            memset(g_usbInfo.stUsbBuf.stBuffArray.pBufAddr, 0, IQSERVER_BUFF_SIZE);
        if (ret < 0)
            IQSERVER_WARN("Process Command error or not support ret = %d\n", ret);
        else
            IQSERVER_WARN("Process Command error or not support ret = 0x%x\n", ret);
        g_usbInfo.u32DataLen = len;
    }
    memcpy(g_usbInfo.pCmdBuf + g_usbInfo.u16CmdBufPos, s32CmdRespone, IQSERVER_USB_RESPONSE_SIZE);

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_GetBuf(void *data, MI_S32 len)
{
    MI_U32 u32Copy = 0;
    char *pSrc = NULL;
    MI_IQSERVER_BuffArray_t *pHead = &g_usbInfo.stUsbBuf.stBuffArray;

    if (data == NULL || len < 0)
        return -1;

    if (g_usbInfo.u16DataType == 1)
    {
        memset(data, 0, len);
        if (g_usbInfo.pCmdBuf != NULL
            && g_usbInfo.u16CmdBufPos + len <= IQSERVER_BUFF_SIZE + IQSERVER_USB_RESPONSE_SIZE)
            memcpy(data, g_usbInfo.pCmdBuf + g_usbInfo.u16CmdBufPos, len);
        return MI_IQSERVER_OK;
    }
    else if (g_usbInfo.u16DataType != 0)
    {
        return MI_IQSERVER_OK;
    }

    memset(data, 0, len);
    if (g_usbInfo.stUsbBuf.u32Type == E_MI_IQSERVER_BUFF_IQ)
    {
        if (pHead->pBufAddr != NULL && g_usbInfo.u32DataBufPos + len <= g_usbBufSize)
            memcpy(data, pHead->pBufAddr + g_usbInfo.u32DataBufPos, len);
        g_usbInfo.u32DataBufPos += len;
        return MI_IQSERVER_OK;
    }

    if (g_usbInfo.u32DataBufPos < pHead->u32ContentSize)
    {
        u32Copy = pHead->u32ContentSize - g_usbInfo.u32DataBufPos;
        if (u32Copy > len)
            u32Copy = len;

        pSrc = pHead->pVirAddr != NULL ? (char *)pHead->pVirAddr : pHead->pBufAddr;
        if (pSrc != NULL)
            memcpy(data, pSrc + g_usbInfo.u32DataBufPos, u32Copy);
    }

    g_usbInfo.u32DataBufPos += len;
    if (g_usbInfo.u32DataBufPos >= g_usbInfo.stUsbBuf.u32Size)
        _MI_IQSERVER_UsbReleaseData();

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_Close(void)
{
    switch (MI_IQSERVER_GetProtocolType())
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            g_bNetCmdHdlExit = 1;
            g_bNetListenHdlExit = 1;
            break;
        case E_MI_IQSERVER_PROTOCOL_UVC:
            _MI_IQSERVER_UsbFreeBuf();
            g_usbInfo.u16CmdLen = 0;
            g_usbInfo.u16CmdBufPos = 0;
            g_usbInfo.u32DataLen = 0;
            g_usbInfo.u32DataBufPos = 0;
            g_usbInit = FALSE;
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            g_bUartCmdHdlExit = 1;
            g_bUartListenHdlExit = 1;
            _MI_IQSERVER_ContinueSh();
            break;
        default:
            break;
    }
    IQSERVER_INFO("iqserver closed\n");

    return MI_IQSERVER_OK;
}
