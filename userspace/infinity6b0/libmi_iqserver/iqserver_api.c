#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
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
int SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen);
int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen);
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf);
int SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen);
int mst_ConnectSockCreate(const char *Domain, const char *Port);
int mst_ListenSockCreate(int Ip, int Port);
int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize);
int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);
int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout);
int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf);
int mst_Set_Sock_NoBlock(int Sock);
int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen);
int mst_Sock_Close(int sock);

extern MI_IQSERVER_Buff_t iqsvr_buff;
extern MI_IQSERVER_BuffArray_t iqsvr_buff_array;
static pthread_t threadHdl;
static int bExit;
static const char *ConnectPort = "9876";
static const char *ServerDomain = "";
static int stClint;
/* the thread of the connected client, still to be joined when iHasCreated is set */
static pthread_t threadConn;
static int iHasCreated;
MI_S32 g_vpeChn;
char iqserver_data_path[32] = "/config/iqfile/";
MI_S32 (*g_CustFunc)(MI_U16, MI_U32, MI_U8 *);

static MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data)
{
    printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, 61);
    printf("please call MI_IQSERVER_SetCustFunc() to set custom function\n");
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
                if ((pCmdData->u32ContentSize - 16) != length)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 93);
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
    int bFail = 0;
    int Sock = *(MI_U32 *)(arg);
    MI_IQSERVER_CmdHeader_t CmdHeader;
    MI_IQSERVER_Buff_t CmdData;
    MI_IQSERVER_Buff_t GetBuf;
    MI_IQSERVER_Buff_t ISPBuf;

    if (Sock < 0)
    {
    }
    else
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
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 184);
            printf("malloc buffer failed\n");
            printf("\033[0m");
            bFail = 1;
        }
        ret = MI_VPE_Alloc_IspDataBuf(51200, (void **)&ISPBuf.pAddr);
        if (ISPBuf.pAddr == NULL)
        {
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 192);
            printf("vpe alloc isp buffer failed:%d\n", ret);
            printf("\033[0m");
            bFail = 1;
        }
        ISPBuf.u32Size = 51200;
        while (bExit == 0 && bFail == 0)
        {
            ret = mst_Select(&Sock, 1, 1, 1000);
            if (ret == -1)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 201);
                printf("select failed\n");
                printf("\033[0m");
                break;
            }
            if (ret == MI_SUCCESS || (Sock | 0x10000) != ret)
            {
                continue;
            }
            int len = 8;
            memset(&CmdHeader, 0, len);
            ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, len, len);
            if (ret <= 0)
            {
                printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, 215);
                printf("sock colse:ret=%d\n", ret);
                printf("\033[0m");
                break;
            }
            if (ret != len)
            {
                printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 220);
                printf("sock ret(%d)!=len(%d)\n", ret, len);
                printf("\033[0m");
            }
            else if (CmdHeader.CmdLen <= 1)
            {
                SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
            }
            else
            {
                if (MI_IQSERVER_CheckBuffSize(&CmdData, CmdHeader.CmdLen) == -1)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 232);
                    printf("cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                    printf("\033[0m");
                    break;
                }
                ret = mst_NoBlock_Recv(Sock, CmdData.pAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                if (ret != CmdHeader.CmdLen)
                {
                    printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 239);
                    printf("receive error ret(%d)!=len(%d)\n", ret, CmdHeader.CmdLen);
                    printf("\033[0m");
                    SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
                }
                else
                {
                    CmdData.u32ContentSize = CmdHeader.CmdLen;
                    ret = MI_IQSERVER_ProcessCmd(CmdHeader, &CmdData, &GetBuf, &ISPBuf);
                    if (ret != MI_SUCCESS)
                    {
                        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 248);
                        printf("Parse Command error ret = 0x%x\n", ret);
                        printf("\033[0m");
                        SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0);
                        ReleaseResponseDataArray(&GetBuf);
                    }
                    else
                    {
                        ret = SendResponseHeader(Sock, E_MI_IQSERVER_RES_OK, GetBuf.u32ContentSize);
                        if (ret == MI_SUCCESS && GetBuf.u32ContentSize != 0 && GetBuf.pAddr != NULL)
                        {
                            if (GetBuf.pAddr == (MI_U8 *)&iqsvr_buff_array)
                            {
                                ret = SendResponseDataArray(Sock, &iqsvr_buff_array, GetBuf.u32ContentSize);
                                printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, 259);
                                printf("send data array ret = %d\n", ret);
                                printf("\033[0m");
                            }
                            else
                            {
                                ret = SendResponseData(Sock, GetBuf.pAddr, GetBuf.u32ContentSize);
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
    stClint = 0;
}

void thread_listen_handle(void)
{
    int ret = -1;
    int hConnSock = -1;
    static int hWorkSock;
    int hListenSock = -1;
    struct sockaddr_in addr;

    while (bExit == 0)
    {
        if (hListenSock < 0)
        {
            hListenSock = mst_ListenSockCreate(0, 9876);
            if (hListenSock < 0)
            {
                printf("[%s][%s] create listen port failed \n", "iqserver_api.c", __FUNCTION__);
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
        else if (ret == MI_SUCCESS || (hListenSock | 0x10000) != ret)
        {
            if (iHasCreated == 1 && stClint == 0)
            {
                pthread_join(threadConn, 0);
                iHasCreated = 0;
                continue;
            }
        }
        else
        {
            int len = 16;
            hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&addr, &len);
            if (hConnSock < 0)
            {
                printf("[%s][%s] accept failed,%s \n", "iqserver_api.c", __FUNCTION__, strerror(errno));
                mst_Sock_Close(hListenSock);
                hListenSock = -1;
            }
            else if (iHasCreated == 1)
            {
                puts("iq server only for one client!");
                mst_Sock_Close(hConnSock);
                hConnSock = -1;
            }
            else
            {
                /* A connection that is refused later must not change the worker's socket. */
                hWorkSock = hConnSock;
                iHasCreated = 1;
                stClint = 1;
                if (pthread_create(&threadConn, 0, (void * (*)(void *))&thread_cmd_handle, &hWorkSock) != 0)
                {
                    mst_Sock_Close(hConnSock);
                    hConnSock = -1;
                    iHasCreated = 0;
                    stClint = 0;
                }
            }
        }
    }
    mst_Sock_Close(hListenSock);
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

    while (bExit == 0)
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
        else
        {
            if (ret == MI_SUCCESS || (hConnSock | 0x20000) != ret)
            {
                continue;
            }
            ret = mst_NoBlock_Send(hConnSock, ServerSend, strlen(ServerSend));
            if (ret != strlen(ServerSend))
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
                else if (ret != (strlen(ReturnHead) + 4))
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
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 452);
        printf("setDataPath failed, path:%s\n", iqserver_data_path);
        printf("\033[0m");
        return 1;
    }
    return 0;
}

MI_S32 MI_IQSERVER_Open(MI_U16 width, MI_U16 height, MI_S32 vpeChn)
{
    MI_SNR_PlaneInfo_t stSnrPlane0Info;

    bExit = 0;
    g_vpeChn = vpeChn;
    g_CustFunc = _MI_IQSERVER_DefCustFunc;
    memset(&iqsvr_buff, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&iqsvr_buff_array, 0, sizeof(MI_IQSERVER_BuffArray_t));
    memset(&stSnrPlane0Info, 0, sizeof(MI_SNR_PlaneInfo_t));
    pthread_create(&threadHdl, 0, (void * (*)(void *))&thread_listen_handle, 0);
    pthread_setname_np(threadHdl, "IQSERVER_LISTEN");
    return 0;
}

MI_S32 MI_IQSERVER_Close(void)
{
    bExit = 1;
    pthread_join(threadHdl, 0);
    /* the library may be unloaded next; a custom function of the client may be what calls this */
    if (iHasCreated == 1 && !pthread_equal(threadConn, pthread_self()))
    {
        pthread_join(threadConn, 0);
    }
    iHasCreated = 0;
    return 0;
}
