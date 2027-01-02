#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <termios.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_type.h"
#include "mi_iqserver.h"
#include "mi_vpe.h"
#include "mi_syscall.h"

int MI_IQSERVER_CheckBuffSize(MI_IQSERVER_Buff_t *pbuff, MI_U32 data_size);
int MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_GetApi(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);
int MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_GetPicture(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
int MI_IQSERVER_SetApi(int channel, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType);
int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType);
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen, MI_IQSERVER_ProtocolType_e ProtocolType);
int mst_ConnectSockCreate(const char *Domain, const char *Port);
int mst_ListenSockCreate(int Ip, int Port);
int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize);
int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);
MI_S32 mst_OpenUartDevice(char *dev);
int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout);
int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf);
int mst_Set_Sock_NoBlock(int Sock);
int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen);
int mst_Sock_Close(int sock);
void mst_UartFdClose(MI_S32 fd);
MI_S32 mst_UartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);
MI_S32 mst_UartSelect(MI_S32 fd, MI_U32 timeout);

extern MI_IQSERVER_Buff_t iqsvr_buff;
extern MI_IQSERVER_BuffArray_t iqsvr_buff_array;
static pthread_t threadHdl;
static pthread_t threadConn;
static pthread_t threadUart;
static int bConnExit;
static int bHdlExit;
static const char *ConnectPort = "9876";
static const char *ServerDomain = "";
static volatile MI_BOOL ISThreadRuning;
static volatile MI_BOOL bListenRuning;
static MI_U8 bUartConnExit;
MI_BOOL ISUartThreadRuning;
MI_S32 g_vpeChn;
char iqserver_data_path[32] = "/config/iqfile/";
MI_S32 (*g_CustFunc)(MI_U16, MI_U32, MI_U8 *);

static MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data)
{
    printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, 72);
    puts("please call MI_IQSERVER_SetCustFunc() to set custom function");
    printf("\033[0m");
    return 0;
}

static MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;

    pGetBuf->u32ContentSize = 0;
    switch (CmdHeader.CmdType)
    {
        case 1:
        {
            if (pCmdData->u32ContentSize < 16)
                break;
            MI_U16 data_type = *(MI_U16 *)(pCmdData->pAddr);
            MI_U32 length = *(MI_U32 *)(pCmdData->pAddr + 4);
            MI_U8 *addr = (pCmdData->pAddr + 16);
            if (length != (pCmdData->u32ContentSize - 16))
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 104);
                printf("data length(%d) is not equal to buff content size(%d)\n", length, pCmdData->u32ContentSize - 16);
                printf("\033[0m");
                if (length > pCmdData->u32ContentSize - 16)
                    break;
            }
            ret = g_CustFunc(data_type, length, addr);
        }
            break;
        case 3:
            ret = MI_IQSERVER_GetCameraMode(pCmdData, CmdHeader.CmdLen, pGetBuf);
            ret = 0;
            break;
        case 2:
            ret = 0;
            break;
        case 4:
            ret = MI_IQSERVER_GetPicture(g_vpeChn, pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case 5:
            ret = MI_IQSERVER_SetApi(g_vpeChn, pCmdData, CmdHeader.CmdLen, pISPBuf);
            break;
        case 6:
            ret = MI_IQSERVER_GetApi(g_vpeChn, pCmdData, CmdHeader.CmdLen, pGetBuf, pISPBuf);
            break;
        case 8:
            ret = MI_IQSERVER_DownloadFile(pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case 7:
        default:
            break;
    }
    return ret;
}

void thread_cmd_handle(void *arg)
{
    int ret = 1;
    int Sock = *(MI_U32 *)(arg);
    MI_IQSERVER_CmdHeader_t CmdHeader;
    MI_IQSERVER_Buff_t CmdData;
    MI_IQSERVER_Buff_t GetBuf;
    MI_IQSERVER_Buff_t ISPBuf;

    pthread_detach(pthread_self());
    if (Sock >= 0)
    {
        mst_Set_Sock_Attr(Sock, 3000, 3000, 8192, 8192);
        mst_Set_Sock_NoBlock(Sock);
        memset(&CmdData, 0, sizeof(MI_IQSERVER_Buff_t));
        memset(&GetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
        memset(&ISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));
        CmdData.pAddr = malloc(51200);
        CmdData.u32Size = 51200;
        GetBuf.pAddr = malloc(51200);
        GetBuf.u32Size = 51200;
        if (CmdData.pAddr == NULL || GetBuf.pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 196);
            puts("malloc buffer failed");
            printf("\033[0m");
        }
        ret = MI_VPE_Alloc_IspDataBuf(51200, (void **)&ISPBuf.pAddr);
        if (ISPBuf.pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 203);
            printf("vpe alloc isp buffer failed:%d\n", ret);
            printf("\033[0m");
        }
        ISPBuf.u32Size = 51200;
        if (CmdData.pAddr == NULL || GetBuf.pAddr == NULL || ISPBuf.pAddr == NULL)
            goto out;
        while (bConnExit == 0)
        {
            ret = mst_Select(&Sock, 1, 1, 1000);
            if (ret == -1)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 211);
                puts("select failed");
                printf("\033[0m");
                break;
            }
            if (ret != MI_SUCCESS)
            {
                if (ret != (Sock | 0x10000))
                {
                    continue;
                }
                int len = 8;
                memset(&CmdHeader, 0, len);
                ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, len, len);
                if (ret <= 0)
                {
                    printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, 225);
                    printf("sock colse:ret=%d\n", ret);
                    printf("\033[0m");
                    break;
                }
                if (ret != len)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 230);
                    printf("sock ret(%d)!=len(%d)\n", ret, len);
                    printf("\033[0m");
                }
                else if (CmdHeader.CmdLen <= 1)
                {
                    SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                }
                else
                {
                    if (MI_IQSERVER_CheckBuffSize(&CmdData, CmdHeader.CmdLen) == -1)
                    {
                        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 242);
                        printf("cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                        printf("\033[0m");
                        break;
                    }
                    ret = mst_NoBlock_Recv(Sock, CmdData.pAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                    if (CmdHeader.CmdLen != ret)
                    {
                        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 249);
                        printf("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
                        printf("\033[0m");
                        SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    }
                    else
                    {
                        CmdData.u32ContentSize = CmdHeader.CmdLen;
                        ret = MI_IQSERVER_ProcessCmd(CmdHeader, &CmdData, &GetBuf, &ISPBuf);
                        if (ret != MI_SUCCESS)
                        {
                            if (ret < 0)
                            {
                                if (ret != -2)
                                {
                                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 262);
                                    printf("Parse Command error ret = %d\n", ret);
                                    printf("\033[0m");
                                }
                            }
                            else
                            {
                                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 267);
                                printf("Parse Command error ret = 0x%x\n", ret);
                                printf("\033[0m");
                            }
                            SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                            ReleaseResponseDataArray(&GetBuf);
                        }
                        else
                        {
                            ret = SendResponseHeader(Sock, E_MI_IQSERVER_RES_OK, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_NETWORK);
                            if (ret == MI_SUCCESS && GetBuf.u32ContentSize != 0 && GetBuf.pAddr != NULL)
                            {
                                if (GetBuf.pAddr == (MI_U8 *)&iqsvr_buff_array)
                                {
                                    ret = SendResponseDataArray(Sock, &iqsvr_buff_array, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_NETWORK);
                                    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 279);
                                    printf("send data array ret = %d\n", ret);
                                    printf("\033[0m");
                                }
                                else
                                {
                                    ret = SendResponseData(Sock, GetBuf.pAddr, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_NETWORK);
                                }
                            }
                            ReleaseResponseDataArray(&GetBuf);
                            if (GetBuf.pAddr != NULL)
                            {
                                memset(GetBuf.pAddr, 0, GetBuf.u32Size);
                            }
                        }
                    }
                }
            }
        }
out:
        if (CmdData.pAddr != NULL)
        {
            free(CmdData.pAddr);
        }
        if (GetBuf.pAddr != NULL)
        {
            free(GetBuf.pAddr);
        }
        if (ISPBuf.pAddr != NULL)
        {
            MI_VPE_Free_IspDataBuf(ISPBuf.pAddr);
        }
        mst_Sock_Close(Sock);
    }
    ISThreadRuning = 0;
    pthread_exit(0);
}

static MI_U32 get_server_listen_port(void)
{
    FILE *fd = NULL;
    char buf[256] = {0};
    char value[16] = {0};
    char section[64] = {0};
    MI_U32 port = 9876;

    fd = fopen("/tmp/iqserver_config", "r");
    if (fd == NULL)
    {
        return port;
    }
    if (fgets(buf, 256, fd) != 0 && sscanf(buf, "%63[^=]=%15s\n", section, value) == 2 && strcmp(&section[0], "nListenPort") == 0)
    {
        port = atoi(value);
        if (port == 0 || port > 65535)
        {
            printf("[%s]wrong port %s, 9876 is used\n", __FUNCTION__, value);
            port = 9876;
        }
    }
    fclose(fd);
    fd = NULL;
    return port;
}

void thread_listen_handle(void)
{
    int ret = -1;
    int hConnSock = -1;
    static int hWorkSock;
    int hListenSock = -1;
    struct sockaddr_in addr;

    pthread_setname_np(pthread_self(), "IQSERVER_LISTEN");
    pthread_detach(pthread_self());
    MI_U32 nListenPort = get_server_listen_port();
    printf("[%s][%s]server listen port is %d\n", "iqserver_api.c", __FUNCTION__, nListenPort);
    while (bHdlExit == 0)
    {
        if (hListenSock < 0)
        {
            hListenSock = mst_ListenSockCreate(0, nListenPort);
            if (hListenSock < 0)
            {
                printf("[%s][%s] create listen port failed \n", "iqserver_api.c", __FUNCTION__);
                bListenRuning = 0;
                return;
            }
        }
        ret = mst_Select(&hListenSock, 1, 1, 1000);
        if (ret == -1)
        {
            printf("[%s][%s] mst_Select failed,%s \n", "iqserver_api.c", __FUNCTION__, strerror(errno));
            mst_Sock_Close(hListenSock);
            hListenSock = -1;
        }
        else if (ret != MI_SUCCESS && ret == (hListenSock | 0x10000))
        {
            int len = 16;
            hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&addr, &len);
            if (hConnSock < 0)
            {
                printf("[%s][%s] accept failed,%s \n", "iqserver_api.c", __FUNCTION__, strerror(errno));
                mst_Sock_Close(hListenSock);
                hListenSock = -1;
            }
            else if (ISThreadRuning == 1)
            {
                puts("iq server only for one client!");
                mst_Sock_Close(hConnSock);
                hConnSock = -1;
            }
            else
            {
                /* A connection that is refused later must not change the worker's socket. */
                hWorkSock = hConnSock;
                ISThreadRuning = 1;
                if (pthread_create(&threadConn, 0, (void * (*)(void *))&thread_cmd_handle, &hWorkSock) != 0)
                {
                    mst_Sock_Close(hConnSock);
                    hConnSock = -1;
                    ISThreadRuning = 0;
                }
            }
        }
    }
    mst_Sock_Close(hListenSock);
    bListenRuning = 0;
    pthread_exit(0);
}

void thread_connect_handle(void)
{
    int ret = -1;
    int hConnSock = -1;
    char *ServerSend = "LinkFromIQServer";
    char *ReturnHead = "your ID:";
    char ServerReturn[16];
    char CharID[8];
    int ID;
    pthread_t threadConn;

    pthread_detach(pthread_self());
    while (bHdlExit == 0)
    {
        if (hConnSock < 0)
        {
            hConnSock = mst_ConnectSockCreate(ServerDomain, ConnectPort);
            if (hConnSock < 0)
            {
                printf("[%s][%s] create connect port failed \n", "iqserver_api.c", __FUNCTION__);
                return;
            }
        }
        ret = mst_Select(&hConnSock, 1, 2, 1000);
        if (ret == -1)
        {
            printf("[%s][%s] mst_Select failed,%s \n", "iqserver_api.c", __FUNCTION__, strerror(errno));
            mst_Sock_Close(hConnSock);
            hConnSock = -1;
        }
        else if (ret != MI_SUCCESS)
        {
            if (ret != (hConnSock | 0x20000))
            {
                continue;
            }
            ret = mst_NoBlock_Send(hConnSock, ServerSend, strlen(ServerSend));
            if (strlen(ServerSend) != ret)
            {
                printf("[%s][%s] mst_NoBlock_Send failed \n", "iqserver_api.c", __FUNCTION__);
                mst_Sock_Close(hConnSock);
                hConnSock = -1;
            }
            else
            {
                memset(ServerReturn, 0, 16);
                ret = mst_NoBlock_Recv(hConnSock, &ServerReturn[0], 16, strlen(ReturnHead) + 4);
                if (ret <= 0)
                {
                    printf("[%s][%s] mst_NoBlock_Recv failed \n", "iqserver_api.c", __FUNCTION__);
                    mst_Sock_Close(hConnSock);
                    hConnSock = -1;
                }
                else if ((strlen(ReturnHead) + 4) != ret)
                {
                    printf("[%s][%s] Recv lenth is not match :%d\n", "iqserver_api.c", __FUNCTION__, ret);
                    mst_Sock_Close(hConnSock);
                    hConnSock = -1;
                }
                else
                {
                    strcpy(&CharID[0], &ServerReturn[strlen(ReturnHead)]);
                    ID = atoi(CharID);
                    if (ID == 0)
                    {
                        printf("[%s][%s] CharID is not match :%s\n", "iqserver_api.c", __FUNCTION__, CharID);
                        mst_Sock_Close(hConnSock);
                        hConnSock = -1;
                    }
                    else
                    {
                        printf("ID:%d\n", ID);
                        pthread_create(&threadConn, 0, (void * (*)(void *))&thread_cmd_handle, &hConnSock);
                        pthread_join(threadConn, 0);
                    }
                }
            }
        }
    }
    mst_Sock_Close(hConnSock);
    pthread_exit(0);
}

MI_U8 getIspUartDebugEnable(void)
{
    MI_U8 ret = 0;
    FILE *fd = NULL;
    char buf[256] = {0};
    char section[64] = {0};
    char value[16] = {0};

    fd = fopen("/tmp/isp_uart", "r");
    if (fd == NULL)
    {
        return ret;
    }
    if (fgets(buf, 256, fd) != 0)
    {
        if (sscanf(buf, "%63[^=]=%15s\n", section, value) == 2 && strcmp(&section[0], "nIspUartEnable") == 0 && strcmp(&value[0], "1") == 0)
        {
            ret = 1;
        }
    }
    fclose(fd);
    fd = NULL;
    return ret;
}

void process_uart_cmd(void *arg)
{
    MI_S32 ttyfd = *(MI_U32 *)(arg);
    MI_S32 ret = 1;
    MI_IQSERVER_Buff_t CmdData;
    MI_IQSERVER_Buff_t GetBuf;
    MI_IQSERVER_Buff_t ISPBuf;
    MI_IQSERVER_CmdHeader_t CmdHeader;

    pthread_detach(pthread_self());
    if (ttyfd >= 0)
    {
        memset(&CmdData, 0, sizeof(MI_IQSERVER_Buff_t));
        memset(&GetBuf, 0, sizeof(MI_IQSERVER_Buff_t));
        memset(&ISPBuf, 0, sizeof(MI_IQSERVER_Buff_t));
        CmdData.pAddr = malloc(51200);
        CmdData.u32Size = 51200;
        GetBuf.pAddr = malloc(51200);
        GetBuf.u32Size = 51200;
        if (CmdData.pAddr == NULL || GetBuf.pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 544);
            puts("malloc buffer failed");
            printf("\033[0m");
        }
        ret = MI_VPE_Alloc_IspDataBuf(51200, (void **)&ISPBuf.pAddr);
        if (ISPBuf.pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 551);
            printf("vpe alloc isp buffer failed:%d\n", ret);
            printf("\033[0m");
        }
        ISPBuf.u32Size = 51200;
        if (CmdData.pAddr == NULL || GetBuf.pAddr == NULL || ISPBuf.pAddr == NULL)
            goto out;
        while (bUartConnExit == 0)
        {
            ret = mst_UartSelect(ttyfd, 1000);
            if (ret == -1)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 560);
                puts("select failed");
                printf("\033[0m");
                break;
            }
            if (ret == MI_SUCCESS)
            {
                continue;
            }
            int len = 8;
            memset(&CmdHeader, 0, len);
            ret = mst_UartRead(ttyfd, (char *)&CmdHeader, len, len);
            if (ret != len)
            {
                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 575);
                puts("uart close.");
                printf("\033[0m");
                break;
            }
            if (CmdHeader.CmdLen <= 1)
            {
                SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
            }
            else
            {
                if (MI_IQSERVER_CheckBuffSize(&CmdData, CmdHeader.CmdLen) == -1)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 587);
                    printf("cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                    printf("\033[0m");
                    break;
                }
                ret = mst_UartRead(ttyfd, CmdData.pAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                if (CmdHeader.CmdLen != ret)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 595);
                    printf("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
                    printf("\033[0m");
                    SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
                }
                else
                {
                    CmdData.u32ContentSize = CmdHeader.CmdLen;
                    ret = MI_IQSERVER_ProcessCmd(CmdHeader, &CmdData, &GetBuf, &ISPBuf);
                    if (ret != MI_SUCCESS)
                    {
                        if (ret < 0)
                        {
                            if (ret != -2)
                            {
                                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 608);
                                printf("Parse Command error ret = %d\n", ret);
                                printf("\033[0m");
                            }
                        }
                        else
                        {
                            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 613);
                            printf("Parse Command error ret = 0x%x\n", ret);
                            printf("\033[0m");
                        }
                        SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
                        ReleaseResponseDataArray(&GetBuf);
                    }
                    else
                    {
                        ret = SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_OK, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_UART);
                        if (ret == MI_SUCCESS && GetBuf.u32ContentSize != 0 && GetBuf.pAddr != NULL)
                        {
                            if (GetBuf.pAddr == (MI_U8 *)&iqsvr_buff_array)
                            {
                                ret = SendResponseDataArray(ttyfd, &iqsvr_buff_array, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_UART);
                                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 625);
                                printf("send data array ret = %d\n", ret);
                                printf("\033[0m");
                            }
                            else
                            {
                                ret = SendResponseData(ttyfd, GetBuf.pAddr, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_UART);
                            }
                        }
                        ReleaseResponseDataArray(&GetBuf);
                        if (GetBuf.pAddr != NULL)
                        {
                            memset(GetBuf.pAddr, 0, GetBuf.u32Size);
                        }
                    }
                }
            }
        }
out:
        if (CmdData.pAddr != NULL)
        {
            free(CmdData.pAddr);
        }
        if (GetBuf.pAddr != NULL)
        {
            free(GetBuf.pAddr);
        }
        if (ISPBuf.pAddr != NULL)
        {
            MI_VPE_Free_IspDataBuf(ISPBuf.pAddr);
        }
        mst_UartFdClose(ttyfd);
    }
    ISUartThreadRuning = 0;
    pthread_exit(0);
}

static void getShPidByName(pid_t *pid)
{
    FILE *fp = NULL;
    char buffer[10] = {0};

    fp = popen("ps -e | grep '/bin/sh' | awk '{print $1}'", "r");
    if (fp == NULL)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 668);
        puts("get sh pid fail.");
        printf("\033[0m");
        return;
    }
    while (fgets(buffer, 10, fp) != 0)
    {
        *pid = atoi(buffer);
        break;
    }
    pclose(fp);
}

void thread_uart_listen_handle(void)
{
    MI_S32 ret = -1;
    MI_S32 ttyFd = -1;
    char strStart[13] = {0};

    pthread_setname_np(pthread_self(), "IQSERVER_UART_L");
    pthread_detach(pthread_self());
    while (bHdlExit == 0)
    {
        if (ttyFd < 0)
        {
            ttyFd = mst_OpenUartDevice("/dev/ttyS0");
            if (ttyFd < 0)
            {
                printf("[%s][%s] create listen port failed \n", "iqserver_api.c", __FUNCTION__);
                return;
            }
        }
        if (ISUartThreadRuning == 0)
        {
            ret = mst_UartSelect(ttyFd, 3);
            if (ret < 0)
            {
                printf("[%s][%s] mst_Select failed,%s \n", "iqserver_api.c", __FUNCTION__, strerror(errno));
                mst_UartFdClose(ttyFd);
                ttyFd = -1;
                continue;
            }
            if (ret == MI_SUCCESS)
            {
                continue;
            }
            ret = mst_UartRead(ttyFd, &strStart[0], 13, 13);
            if (ret != 13)
            {
                continue;
            }
            if (memcmp(strStart, "iq uart start", 13) != 0)
            {
                continue;
            }
            printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 728);
            puts("uart connect start.");
            printf("\033[0m");
        }
        if (ISThreadRuning != 0 || ISUartThreadRuning != 0)
        {
            usleep(30000);
        }
        else
        {
            ISUartThreadRuning = 1;
            if (pthread_create(&threadUart, 0, (void * (*)(void *))&process_uart_cmd, &ttyFd) != 0)
                ISUartThreadRuning = 0;
        }
    }
    mst_UartFdClose(ttyFd);
    pthread_exit(0);
}

MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *))
{
    if (func == NULL)
    {
        return 2;
    }
    g_CustFunc = func;
    return 0;
}

MI_S32 MI_IQSERVER_SetDataPath(char *path)
{
    if (path == NULL || strlen(path) + 2 > sizeof(iqserver_data_path))
    {
        return 2;
    }
    sprintf(iqserver_data_path, "%s/", path);
    if (access(iqserver_data_path, 4) != 0)
    {
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 765);
        printf("setDataPath failed, path:%s\n", iqserver_data_path);
        printf("\033[0m");
        return 1;
    }
    return 0;
}

MI_S32 MI_IQSERVER_Open(MI_U16 width, MI_U16 height, MI_S32 vpeChn)
{
    MI_SNR_PlaneInfo_t stSnrPlane0Info;
    int i;

    /* The threads of a server that was closed a moment ago still use the picture buffers and the port. */
    for (i = 0; i < 500 && bHdlExit != 0 && (bListenRuning != 0 || ISThreadRuning != 0); i++)
    {
        usleep(10000);
    }
    g_vpeChn = vpeChn;
    g_CustFunc = _MI_IQSERVER_DefCustFunc;
    memset(&iqsvr_buff, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&iqsvr_buff_array, 0, sizeof(MI_IQSERVER_BuffArray_t));
    memset(&stSnrPlane0Info, 0, sizeof(MI_SNR_PlaneInfo_t));
    bConnExit = 0;
    bHdlExit = 0;
    bUartConnExit = 0;
    bListenRuning = 1;
    if (pthread_create(&threadHdl, 0, (void * (*)(void *))&thread_listen_handle, 0) != 0)
    {
        bListenRuning = 0;
        return 1;
    }
    if (getIspUartDebugEnable() != 0)
    {
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 807);
        puts("isp uart debug enable.");
        printf("\033[0m");
        pid_t pid = -1;
        getShPidByName(&pid);
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 810);
        printf("sh pid is %d.\n", pid);
        printf("\033[0m");
        if (pid > 0)
        {
            kill(pid, 19);
            pthread_create(&threadHdl, 0, (void * (*)(void *))&thread_uart_listen_handle, 0);
        }
    }
    return 0;
}

MI_S32 MI_IQSERVER_Close(void)
{
    bConnExit = 1;
    bHdlExit = 1;
    bUartConnExit = 1;
    printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 828);
    puts("iqserver closed");
    printf("\033[0m");
    return 0;
}
