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

#include "iqserver_cmd_handle.h"
#include "iqserver_common.h"
#include "iqserver_mi_api.h"
#include "iqserver_net_fun.h"
#include "iqserver_type.h"
#include "iqserver_uart_func.h"
#include "mi_iqserver.h"

#define IQSERVER_BUFF_SIZE (50 * 1024)
#define IQSERVER_LISTEN_PORT 9876
#define IQSERVER_THREAD_STACK_SIZE (500 * 1024)
#define IQSERVER_SELECT_TIMEOUT_MS 1000
#define IQSERVER_UART_START_CMD "iq uart start"

IQSERVER_LOCAL_BEGIN

void *thread_network_cmd_handle(void *arg);
void *thread_network_listen_handle(void *arg);
void *thread_linux_uart_cmd_handle(void *arg);
void *thread_uart_listen_handle();

IQSERVER_LOCAL_END

static int bNetCmdHdlExit = 0;
static int bNetListenHdlExit = 0;
static pthread_t threadNetCmdHdl;
static pthread_t threadNetListenHdl;
static pthread_t threadUartCmdHdl;
static pthread_t threadUartListenHdl;
static MI_BOOL ISThreadRuning = FALSE;
static MI_U8 bUartCmdHdlExit = 0;
static MI_U8 bUartListenHdlExit = 0;
static MI_BOOL ISUartThreadRuning = FALSE;

void *thread_network_cmd_handle(void *arg)
{
    MI_S32 ret = 0;
    MI_S32 Sock = (MI_S32)(intptr_t)arg;
    MI_IQSERVER_CmdHeader_t CmdHeader;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_Buff_t stGetBuf;
    MI_IQSERVER_Buff_t stISPBuf;

    pthread_detach(pthread_self());

    memset(&stCmdData, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stGetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));

    if (Sock < 0)
        goto exit;

    mst_Set_Sock_Attr(Sock, 3000, 3000, 8 * 1024, 8 * 1024);
    mst_Set_Sock_NoBlock(Sock);

    stCmdData.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    stGetBuf.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stCmdData.stBuffArray.pBufAddr == NULL || stGetBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc buffer failed\n");
        goto exit;
    }
    stCmdData.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;
    stGetBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, &stISPBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("vpe alloc isp buffer failed:%d\n", ret);
        goto exit;
    }
    stISPBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    while (!bNetCmdHdlExit)
    {
        ret = mst_Select(&Sock, 1, 0x1, IQSERVER_SELECT_TIMEOUT_MS);
        if (ret == -1)
        {
            IQSERVER_ERR("select failed\n");
            break;
        }

        if (ret != 0 && ret == (Sock | 0x10000))
        {
            memset(&CmdHeader, 0, sizeof(MI_IQSERVER_CmdHeader_t));

            ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, sizeof(MI_IQSERVER_CmdHeader_t),
                                   sizeof(MI_IQSERVER_CmdHeader_t));
            if (ret <= 0)
            {
                IQSERVER_WARN("sock colse:ret=%d\n", ret);
                break;
            }
            else if (ret != sizeof(MI_IQSERVER_CmdHeader_t))
            {
                IQSERVER_ERR("sock ret(%d)!=len(%d)\n", ret, sizeof(MI_IQSERVER_CmdHeader_t));
                continue;
            }

            if (CmdHeader.CmdLen <= 1)
            {
                MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                continue;
            }

            if (CmdHeader.CmdType == E_MI_IQSERVER_CMD_UPLOAD_FILE)
            {
                IQSERVER_INFO("buff size is %d, data size is %d\n", stCmdData.u32Size, CmdHeader.CmdLen);
                ret = mst_NoBlock_Recv_WriteTo_File(Sock, stCmdData.stBuffArray.pBufAddr,
                                                    stCmdData.stBuffArray.u32BuffSize, CmdHeader.CmdLen);
                if (ret != CmdHeader.CmdLen)
                {
                    IQSERVER_ERR("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
                    MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    continue;
                }
            }
            else
            {
                if (MI_IQSERVER_CheckBuffSize(&stCmdData.stBuffArray, CmdHeader.CmdLen) == -1)
                {
                    IQSERVER_ERR("cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                    break;
                }

                ret = mst_NoBlock_Recv(Sock, stCmdData.stBuffArray.pBufAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                if (ret != CmdHeader.CmdLen)
                {
                    IQSERVER_ERR("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
                    MI_IQSERVER_SendResponseHeader(&Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    continue;
                }
                stCmdData.stBuffArray.u32ContentSize = CmdHeader.CmdLen;
            }

            ret = MI_IQSERVER_ProcessCmd(CmdHeader, &stCmdData, &stGetBuf, &stISPBuf);
            if (ret != 0)
            {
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
    mst_Sock_Close(Sock);
    ISThreadRuning = FALSE;
    pthread_exit(NULL);
}

void *thread_network_listen_handle(void *arg)
{
    MI_S32 ret = 0;
    MI_S32 s32Size = 0;
    MI_S32 hConnSock = -1;
    MI_S32 hListenSock = -1;
    struct sockaddr_in stSockAddr;

    pthread_detach(pthread_self());

    while (!bNetListenHdlExit)
    {
        if (hListenSock < 0)
        {
            hListenSock = mst_ListenSockCreate(0, IQSERVER_LISTEN_PORT);
            if (hListenSock < 0)
            {
                printf("[%s][%s] create listen port failed \n", __FILE__, __func__);
                pthread_exit(NULL);
            }
        }

        ret = mst_Select(&hListenSock, 1, 0x1, IQSERVER_SELECT_TIMEOUT_MS);
        if (ret == -1)
        {
            printf("[%s][%s] mst_Select failed,%s \n", __FILE__, __func__, strerror(errno));
            mst_Sock_Close(hListenSock);
            hListenSock = -1;
            continue;
        }

        if (ret != 0 && ret == (hListenSock | 0x10000))
        {
            s32Size = sizeof(struct sockaddr_in);
            hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&stSockAddr, &s32Size);
            if (hConnSock < 0)
            {
                printf("[%s][%s] accept failed,%s \n", __FILE__, __func__, strerror(errno));
                mst_Sock_Close(hListenSock);
                hListenSock = -1;
                continue;
            }

            if (ISThreadRuning == TRUE)
            {
                printf("iq server only for one client!\n");
                mst_Sock_Close(hConnSock);
                hConnSock = -1;
            }
            else
            {
                pthread_attr_t attr;

                pthread_attr_init(&attr);
                pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
                ISThreadRuning = TRUE;
                if (pthread_create(&threadNetCmdHdl, &attr, thread_network_cmd_handle, (void *)(intptr_t)hConnSock) == 0)
                {
                    MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_NETWORK);
                }
                else
                {
                    ISThreadRuning = FALSE;
                    mst_Sock_Close(hConnSock);
                }
                pthread_attr_destroy(&attr);
            }
        }
    }

    mst_Sock_Close(hListenSock);
    pthread_exit(NULL);
}

static inline void getShPidByName(pid_t *pid)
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

void *thread_linux_uart_cmd_handle(void *arg)
{
    MI_S32 ttyfd = (MI_S32)(intptr_t)arg;
    MI_S32 ret = 0;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_Buff_t stGetBuf;
    MI_IQSERVER_Buff_t stISPBuf;
    MI_IQSERVER_CmdHeader_t CmdHeader;

    pthread_detach(pthread_self());

    memset(&stCmdData, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stGetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&stISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));

    if (ttyfd < 0)
        goto exit;

    stCmdData.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    stGetBuf.stBuffArray.pBufAddr = malloc(IQSERVER_BUFF_SIZE);
    if (stCmdData.stBuffArray.pBufAddr == NULL || stGetBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc buffer failed\n");
        goto exit;
    }
    stCmdData.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;
    stGetBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, &stISPBuf.stBuffArray.pBufAddr);
    if (stISPBuf.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("vpe alloc isp buffer failed:%d\n", ret);
        goto exit;
    }
    stISPBuf.stBuffArray.u32BuffSize = IQSERVER_BUFF_SIZE;

    while (!bUartCmdHdlExit)
    {
        ret = mst_UartSelect(ttyfd, IQSERVER_SELECT_TIMEOUT_MS);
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

        ret = mst_UartRead(ttyfd, (char *)&CmdHeader, sizeof(MI_IQSERVER_CmdHeader_t),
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
            IQSERVER_ERR("cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
            break;
        }

        ret = mst_UartRead(ttyfd, stCmdData.stBuffArray.pBufAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
        if (ret != CmdHeader.CmdLen)
        {
            IQSERVER_ERR("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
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
    mst_UartFdClose(ttyfd);
    ISUartThreadRuning = FALSE;
    pthread_exit(NULL);
}

void *thread_uart_listen_handle()
{
    MI_S32 ret = 0;
    MI_S32 ttyFd = -1;
    char strStart[14] = {0};
    MI_U32 len = strlen(IQSERVER_UART_START_CMD);

    pthread_detach(pthread_self());

    while (!bUartListenHdlExit)
    {
        if (ttyFd < 0)
        {
            ttyFd = mst_OpenUartDevice("/dev/ttyS0");
            if (ttyFd < 0)
            {
                printf("[%s][%s] create listen port failed \n", __FILE__, __func__);
                return NULL;
            }
        }

        if (ISUartThreadRuning)
        {
            usleep(30 * 1000);
            continue;
        }

        ret = mst_UartSelect(ttyFd, 3);
        if (ret < 0)
        {
            printf("[%s][%s] mst_Select failed,%s \n", __FILE__, __func__, strerror(errno));
            mst_UartFdClose(ttyFd);
            ttyFd = -1;
            continue;
        }
        else if (ret == 0)
        {
            continue;
        }

        ret = mst_UartRead(ttyFd, strStart, len, len);
        if (ret != len)
            continue;

        strStart[len] = '\0';
        if (strcmp(strStart, IQSERVER_UART_START_CMD) != 0)
            continue;

        IQSERVER_INFO("uart connect start.\n");

        if (ISThreadRuning || ISUartThreadRuning)
        {
            usleep(30 * 1000);
            continue;
        }
        else
        {
            pthread_attr_t attr;

            pthread_attr_init(&attr);
            pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
            ISUartThreadRuning = TRUE;
            if (pthread_create(&threadUartCmdHdl, &attr, thread_linux_uart_cmd_handle, (void *)(intptr_t)ttyFd) != 0)
                ISUartThreadRuning = FALSE;
            pthread_attr_destroy(&attr);
        }
    }

    mst_UartFdClose(ttyFd);
    pthread_exit(NULL);
}

/* The shell on the serial port, stopped while the server uses the port. */
static pid_t g_stoppedShPid = -1;

static void _MI_IQSERVER_ContinueSh(void)
{
    if (g_stoppedShPid > 0)
        kill(g_stoppedShPid, SIGCONT);
    g_stoppedShPid = -1;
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

#ifndef CHIP_IFORD
MI_S32 MI_IQSERVER_Open(void)
{
    MI_S32 ret = 0;
    pthread_attr_t attr;

    bUartCmdHdlExit = 0;
    bUartListenHdlExit = 0;
    bNetCmdHdlExit = 0;
    bNetListenHdlExit = 0;

    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
    ret = pthread_create(&threadNetListenHdl, &attr, thread_network_listen_handle, NULL);
    IQSERVER_INFO("create network listen thread ret is %d\n", ret);
    pthread_attr_destroy(&attr);
    if (ret == 0)
        MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_NETWORK);

    if (MI_IQSERVER_GetUartDebugEnable())
    {
        pid_t pid = -1;

        IQSERVER_INFO("isp uart debug enable.\n");
        getShPidByName(&pid);
        IQSERVER_INFO("sh pid is %d.\n", pid);
        if (pid > 0)
        {
            kill(pid, SIGSTOP);
            g_stoppedShPid = pid;

            pthread_attr_init(&attr);
            pthread_attr_setstacksize(&attr, IQSERVER_THREAD_STACK_SIZE);
            ret = pthread_create(&threadUartListenHdl, &attr, thread_uart_listen_handle, NULL);
            IQSERVER_INFO("create uart listen thread ret is %d\n", ret);
            pthread_attr_destroy(&attr);
            if (ret == 0)
                MI_IQSERVER_SetProtocolType(E_MI_IQSERVER_PROTOCOL_UART);
            else
                _MI_IQSERVER_ContinueSh();
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_Close(void)
{
    bUartCmdHdlExit = 1;
    bUartListenHdlExit = 1;
    bNetCmdHdlExit = 1;
    bNetListenHdlExit = 1;
    _MI_IQSERVER_ContinueSh();
    IQSERVER_INFO("iqserver closed\n");

    return MI_IQSERVER_OK;
}
#endif
