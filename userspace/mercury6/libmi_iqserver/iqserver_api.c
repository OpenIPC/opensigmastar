#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp.h"
#include "mi_iqserver.h"
#include "iqserver_type.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_net_fun.h"
#include "iqserver_uart_func.h"

extern int pthread_setname_np(pthread_t thread, const char *name);

#define IQSERVER_ERR(line, fmt, args...) \
    do \
    { \
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define IQSERVER_WARN(line, fmt, args...) \
    do \
    { \
        printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define IQSERVER_INFO(line, fmt, args...) \
    do \
    { \
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define IQSERVER_BUFF_SIZE (0xC800)

static MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data);
static MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);
void thread_cmd_handle(void *arg);
void thread_listen_handle();
MI_U8 getIspUartDebugEnable();
void process_uart_cmd(void *arg);
static inline void getPidByName(pid_t *pid, char *task_name);
void thread_uart_listen_handle();
MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *));
MI_S32 MI_IQSERVER_SetDataPath(char *path);
MI_S32 MI_IQSERVER_Open();
MI_S32 MI_IQSERVER_Close();

static pthread_t threadHdl;

static pthread_t threadConn;

static pthread_t threadUart;

static int bConnExit;

static int bHdlExit;

static MI_BOOL ISThreadRuning;

static MI_U8 bUartConnExit;

MI_BOOL ISUartThreadRuning;

MI_U32 g_ispDev;

MI_U32 g_ispChn;

char iqserver_data_path[32] = "/config/iqfile/";

extern MI_IQSERVER_BuffArray_t iqsvr_buff_array;

extern MI_IQSERVER_Buff_t iqsvr_buff;

MI_S32 (*g_CustFunc)(MI_U16, MI_U32, MI_U8 *);

static MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data)
{
    IQSERVER_WARN(73, "please call MI_IQSERVER_SetCustFunc() to set custom function\n");

    return 0;
}

static MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    int ret = -1;

    pGetBuf->u32ContentSize = 0;

    switch (CmdHeader.CmdType)
    {
        case E_MI_IQSERVER_CMD_CUST_DEF:
        {
            MI_U16 data_type = *(MI_U16 *)pCmdData->pAddr;
            MI_U32 length = *(MI_U32 *)(pCmdData->pAddr + 4);
            MI_U8 *addr = pCmdData->pAddr + 16;

            if (length != pCmdData->u32ContentSize - 16)
            {
                IQSERVER_ERR(106, "data length(%d) is not equal to buff content size(%d)\n", length, pCmdData->u32ContentSize - 16);
            }
            if (pCmdData->u32ContentSize < 16 || length > pCmdData->u32ContentSize - 16)
            {
                break;
            }
            ret = g_CustFunc(data_type, length, addr);
            break;
        }
        case E_MI_IQSERVER_CMD_SET_MODE:
            ret = MI_IQSERVER_OK;
            break;
        case E_MI_IQSERVER_CMD_GET_MODE:
            MI_IQSERVER_GetCameraMode(pCmdData, CmdHeader.CmdLen, pGetBuf);
            ret = MI_IQSERVER_OK;
            break;
        case E_MI_IQSERVER_CMD_GET_PIC:
            ret = MI_IQSERVER_GetPicture(g_ispDev, g_ispChn, pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case E_MI_IQSERVER_CMD_SET_API:
            ret = MI_IQSERVER_SetApi(g_ispDev, g_ispChn, pCmdData, CmdHeader.CmdLen, pISPBuf);
            break;
        case E_MI_IQSERVER_CMD_GET_API:
            ret = MI_IQSERVER_GetApi(g_ispDev, g_ispChn, pCmdData, CmdHeader.CmdLen, pGetBuf, pISPBuf);
            break;
        case E_MI_IQSERVER_CMD_DOWNLOAD_FILE:
            ret = MI_IQSERVER_DownloadFile(pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case E_MI_IQSERVER_CMD_UPLOAD_FILE:
            ret = MI_IQSERVER_UploadFile(pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        default:
            break;
    }

    return ret;
}

void thread_cmd_handle(void *arg)
{
    int ret;
    int Sock = (int)(intptr_t)arg;
    MI_IQSERVER_CmdHeader_t CmdHeader;
    MI_IQSERVER_Buff_t CmdData;
    MI_IQSERVER_Buff_t GetBuf;
    MI_IQSERVER_Buff_t ISPBuf;
    pthread_detach(pthread_self());

    if (Sock >= 0)
    {
        mst_Set_Sock_Attr(Sock, 3000, 3000, 8192, 8192);
        mst_Set_Sock_NoBlock(Sock);

        CmdData.u32ContentSize = 0;
        GetBuf.u32ContentSize = 0;
        memset(&ISPBuf, 0, sizeof(ISPBuf));
        CmdData.pAddr = (MI_U8 *)malloc(IQSERVER_BUFF_SIZE);
        CmdData.u32Size = IQSERVER_BUFF_SIZE;
        GetBuf.pAddr = (MI_U8 *)malloc(IQSERVER_BUFF_SIZE);
        GetBuf.u32Size = IQSERVER_BUFF_SIZE;

        if (NULL == CmdData.pAddr || NULL == GetBuf.pAddr)
        {
            IQSERVER_ERR(198, "malloc buffer failed\n");
            goto EXIT;
        }

        ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, (void **)&ISPBuf);
        ISPBuf.u32Size = IQSERVER_BUFF_SIZE;

        if (NULL == ISPBuf.pAddr)
        {
            IQSERVER_ERR(205, "vpe alloc isp buffer failed:%d\n", ret);
        }

        while (!bConnExit)
        {
            ret = mst_Select(&Sock, 1, 0x1, 1000);
            if (-1 == ret)
            {
                IQSERVER_ERR(213, "select failed\n");
                break;
            }

            if (ret != 0 && ret == (Sock | 0x10000))
            {
                int len;

                memset(&CmdHeader, 0, sizeof(CmdHeader));

                ret = mst_NoBlock_Recv(Sock, (char *)&CmdHeader, sizeof(CmdHeader), sizeof(CmdHeader));
                if (ret <= 0)
                {
                    IQSERVER_WARN(227, "sock colse:ret=%d\n", ret);
                    break;
                }
                else if (ret != sizeof(CmdHeader))
                {
                    IQSERVER_ERR(232, "sock ret(%d)!=len(%d)\n", ret, sizeof(CmdHeader));
                    continue;
                }

                if (CmdHeader.CmdLen <= 1)
                {
                    SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    continue;
                }

                if (E_MI_IQSERVER_CMD_UPLOAD_FILE == CmdHeader.CmdType)
                {
                    len = mst_NoBlock_Recv_WriteTo_File(Sock, (char *)CmdData.pAddr, CmdData.u32Size, CmdHeader.CmdLen);
                    if (len != CmdHeader.CmdLen)
                    {
                        IQSERVER_ERR(248, "receive error ret(%d)!=len(%d)\n", len, CmdHeader.CmdLen);
                        SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                        continue;
                    }
                }
                else
                {
                    if (-1 == MI_IQSERVER_CheckBuffSize(&CmdData, CmdHeader.CmdLen))
                    {
                        IQSERVER_ERR(257, "cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                        break;
                    }
                    len = mst_NoBlock_Recv(Sock, (char *)CmdData.pAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                    if (len != CmdHeader.CmdLen)
                    {
                        IQSERVER_ERR(263, "receive error ret(%d)!=len(%d)\n", len, CmdHeader.CmdLen);
                        SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                        continue;
                    }

                    CmdData.u32ContentSize = CmdHeader.CmdLen;
                }

                ret = MI_IQSERVER_ProcessCmd(CmdHeader, &CmdData, &GetBuf, &ISPBuf);
                if (ret != 0)
                {
                    IQSERVER_ERR(273, "Parse Command error ret = 0x%x\n", ret);
                    SendResponseHeader(Sock, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    ReleaseResponseDataArray(&GetBuf);
                    continue;
                }

                ret = SendResponseHeader(Sock, E_MI_IQSERVER_RES_OK, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_NETWORK);
                if (0 == ret && GetBuf.u32ContentSize && GetBuf.pAddr)
                {
                    if (GetBuf.pAddr == (MI_U8 *)&iqsvr_buff_array)
                    {
                        ret = SendResponseDataArray(Sock, &iqsvr_buff_array, GetBuf.u32ContentSize);
                        IQSERVER_INFO(284, "send data array ret = %d\n", ret);
                    }
                    else
                    {
                        SendResponseData(Sock, GetBuf.pAddr, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_NETWORK);
                    }
                }

                ReleaseResponseDataArray(&GetBuf);
                if (GetBuf.pAddr)
                    memset(GetBuf.pAddr, 0, GetBuf.u32Size);
            }
        }

EXIT:
        if (CmdData.pAddr)
            free(CmdData.pAddr);
        if (GetBuf.pAddr)
            free(GetBuf.pAddr);
        if (ISPBuf.pAddr)
            MI_ISP_Free_IQDataBuf(ISPBuf.pAddr);

        mst_Sock_Close(Sock);
    }

    ISThreadRuning = FALSE;
    pthread_exit(NULL);
}

void thread_listen_handle()
{
    int ret;
    int hConnSock = -1;
    int hListenSock = -1;
    struct sockaddr_in addr;
    pthread_detach(pthread_self());

    while (!bHdlExit)
    {
        if (hListenSock < 0)
        {
            hListenSock = mst_ListenSockCreate(0, 9876);
            if (hListenSock < 0)
            {
                printf("[%s][%s] create listen port failed \n", __FILE__, __func__);
                return;
            }
        }

        ret = mst_Select(&hListenSock, 1, 0x1, 1000);
        if (-1 == ret)
        {
            printf("[%s][%s] mst_Select failed,%s \n", __FILE__, __func__, strerror(errno));
            mst_Sock_Close(hListenSock);
            hListenSock = -1;
            continue;
        }

        if (ret != 0 && ret == (hListenSock | 0x10000))
        {
            int len = sizeof(struct sockaddr_in);
            hConnSock = mst_Sock_Accept(hListenSock, (struct sockaddr *)&addr, &len);
            if (hConnSock < 0)
            {
                printf("[%s][%s] accept failed,%s \n", __FILE__, __func__, strerror(errno));
                mst_Sock_Close(hListenSock);
                hListenSock = -1;
                continue;
            }

            if (TRUE == ISThreadRuning)
            {
                printf("iq server only for one client!\n");
                mst_Sock_Close(hConnSock);
                hConnSock = -1;
                continue;
            }

            ISThreadRuning = TRUE;
            if (0 != pthread_create(&threadConn, NULL, (void *(*)(void *))thread_cmd_handle, (void *)(intptr_t)hConnSock))
            {
                ISThreadRuning = FALSE;
                mst_Sock_Close(hConnSock);
            }
        }
    }

    mst_Sock_Close(hListenSock);
    pthread_exit(NULL);
}

MI_U8 getIspUartDebugEnable()
{
    MI_U8 ret = 0;
    FILE *fd = NULL;
    char buf[256] = {0};
    char section[64] = {0};
    char value[16] = {0};
    fd = fopen("/tmp/isp_uart", "r");
    if (NULL == fd)
    {
        return ret;
    }

    if (NULL != fgets(buf, sizeof(buf), fd))
    {
        ret = sscanf(buf, "%[^=]=%s\n", section, value);
        if (2 == ret && 0 == strcmp(section, "nIspUartEnable") && 0 == strcmp(value, "1"))
        {
            ret = 1;
        }
        else
        {
            ret = 0;
        }
    }

    fclose(fd);

    return ret;
}

void process_uart_cmd(void *arg)
{
    MI_S32 ttyfd = (MI_S32)(intptr_t)arg;
    MI_S32 ret;
    MI_IQSERVER_Buff_t CmdData;
    MI_IQSERVER_Buff_t GetBuf;
    MI_IQSERVER_Buff_t ISPBuf;
    MI_IQSERVER_CmdHeader_t CmdHeader;
    pthread_detach(pthread_self());

    if (ttyfd >= 0)
    {
        CmdData.u32ContentSize = 0;
        GetBuf.u32ContentSize = 0;
        memset(&ISPBuf, 0, sizeof(ISPBuf));
        CmdData.pAddr = (MI_U8 *)malloc(IQSERVER_BUFF_SIZE);
        CmdData.u32Size = IQSERVER_BUFF_SIZE;
        GetBuf.pAddr = (MI_U8 *)malloc(IQSERVER_BUFF_SIZE);
        GetBuf.u32Size = IQSERVER_BUFF_SIZE;

        if (NULL == GetBuf.pAddr || NULL == CmdData.pAddr)
        {
            IQSERVER_ERR(432, "malloc buffer failed\n");
            goto EXIT;
        }

        ret = MI_ISP_Alloc_IQDataBuf(IQSERVER_BUFF_SIZE, (void **)&ISPBuf);
        ISPBuf.u32Size = IQSERVER_BUFF_SIZE;
        if (NULL == ISPBuf.pAddr)
        {
            IQSERVER_ERR(439, "vpe alloc isp buffer failed:%d\n", ret);
        }

        while (!bUartConnExit)
        {
            ret = mst_UartSelect(ttyfd, 1000);
            if (-1 == ret)
            {
                IQSERVER_ERR(448, "select failed\n");
                break;
            }
            else if (0 == ret)
            {
                continue;
            }
            else
            {
                int len;

                memset(&CmdHeader, 0, sizeof(CmdHeader));

                ret = mst_UartRead(ttyfd, (char *)&CmdHeader, sizeof(CmdHeader), sizeof(CmdHeader));
                if (ret != sizeof(CmdHeader))
                {
                    IQSERVER_INFO(463, "uart close.\n");
                    break;
                }

                if (CmdHeader.CmdLen <= 1)
                {
                    SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
                    continue;
                }

                if (-1 == MI_IQSERVER_CheckBuffSize(&CmdData, CmdHeader.CmdLen))
                {
                    IQSERVER_ERR(475, "cmd data alloc failed, size:%d\n", CmdHeader.CmdLen);
                    break;
                }

                len = mst_UartRead(ttyfd, (char *)CmdData.pAddr, CmdHeader.CmdLen, CmdHeader.CmdLen);
                if (len != CmdHeader.CmdLen)
                {
                    IQSERVER_ERR(483, "receive error ret(%d)!=len(%d)\n", len, CmdHeader.CmdLen);
                    SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
                    continue;
                }

                CmdData.u32ContentSize = CmdHeader.CmdLen;
                ret = MI_IQSERVER_ProcessCmd(CmdHeader, &CmdData, &GetBuf, &ISPBuf);
                if (ret != 0)
                {
                    IQSERVER_ERR(492, "Parse Command error ret = 0x%x\n", ret);
                    SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_ERROR, 0, E_MI_IQSERVER_PROTOCOL_UART);
                    ReleaseResponseDataArray(&GetBuf);
                    continue;
                }

                ret = SendResponseHeader(ttyfd, E_MI_IQSERVER_RES_OK, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_UART);
                if (0 == ret && GetBuf.u32ContentSize && GetBuf.pAddr)
                {
                    if (GetBuf.pAddr == (MI_U8 *)&iqsvr_buff_array)
                    {
                        ret = SendResponseDataArray(ttyfd, &iqsvr_buff_array, GetBuf.u32ContentSize);
                        IQSERVER_INFO(503, "send data array ret = %d\n", ret);
                    }
                    else
                    {
                        SendResponseData(ttyfd, GetBuf.pAddr, GetBuf.u32ContentSize, E_MI_IQSERVER_PROTOCOL_UART);
                    }
                }

                ReleaseResponseDataArray(&GetBuf);
                if (GetBuf.pAddr)
                {
                    memset(GetBuf.pAddr, 0, GetBuf.u32Size);
                }
            }
        }

EXIT:
        if (CmdData.pAddr)
        {
            free(CmdData.pAddr);
        }

        if (GetBuf.pAddr)
        {
            free(GetBuf.pAddr);
        }

        if (ISPBuf.pAddr)
        {
            MI_ISP_Free_IQDataBuf(ISPBuf.pAddr);
        }

        mst_UartFdClose(ttyfd);
    }

    ISUartThreadRuning = FALSE;
    pthread_exit(NULL);
}

static inline void getPidByName(pid_t *pid, char *task_name)
{
    DIR *dir;
    struct dirent *ptr;
    FILE *fp;
    char filepath[512] = {0};
    char cur_task_name[128] = {0};
    char buf[1024] = {0};
    dir = opendir("/proc");
    if (NULL != dir)
    {
        while ((ptr = readdir(dir)) != NULL)
        {
            if ((strcmp(ptr->d_name, ".") == 0) || (strcmp(ptr->d_name, "..") == 0))
                continue;

            if (DT_DIR != ptr->d_type)
                continue;

            sprintf(filepath, "/proc/%s/status", ptr->d_name);
            fp = fopen(filepath, "r");
            if (NULL != fp)
            {
                if (fgets(buf, sizeof(buf) - 1, fp) == NULL)
                {
                    fclose(fp);
                    continue;
                }

                sscanf(buf, "%*s %s", cur_task_name);
                if (!strcmp(task_name, cur_task_name))
                {
                    sscanf(ptr->d_name, "%d", pid);
                    fclose(fp);
                    break;
                }

                fclose(fp);
            }
        }
        closedir(dir);
    }
}

void thread_uart_listen_handle()
{
    MI_S32 ret;
    MI_S32 ttyFd = -1;
    char strStart[13] = {0};
    pthread_detach(pthread_self());

    while (!bHdlExit)
    {
        if (ttyFd < 0)
        {
            ttyFd = mst_OpenUartDevice("/dev/ttyS0");
            if (ttyFd < 0)
            {
                printf("[%s][%s] create listen port failed \n", __FILE__, __func__);
                return;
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
        else if (0 == ret)
        {
            continue;
        }

        ret = mst_UartRead(ttyFd, strStart, sizeof(strStart), sizeof(strStart));
        if (ret != sizeof(strStart))
        {
            continue;
        }

        if (memcmp(strStart, "iq uart start", sizeof(strStart)))
        {
            continue;
        }

        IQSERVER_INFO(635, "uart connect start.\n");

        if (ISThreadRuning || ISUartThreadRuning)
        {
            usleep(30 * 1000);
            continue;
        }

        ISUartThreadRuning = TRUE;
        if (0 != pthread_create(&threadUart, NULL, (void *(*)(void *))process_uart_cmd, (void *)(intptr_t)ttyFd))
        {
            ISUartThreadRuning = FALSE;
        }
    }

    mst_UartFdClose(ttyFd);
    pthread_exit(NULL);
}

MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *))
{
    if (NULL == func)
        return MI_ERR_IQSERVER_NULL_PTR;
    g_CustFunc = func;
    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_SetDataPath(char *path)
{
    if (NULL == path)
    {
        return MI_ERR_IQSERVER_NULL_PTR;
    }

    if (snprintf(iqserver_data_path, sizeof(iqserver_data_path), "%s/", path) >= (int)sizeof(iqserver_data_path))
    {
        IQSERVER_ERR(672, "setDataPath failed, path:%s\n", path);
        return MI_ERR_IQSERVER_FAIL;
    }
    if (access(iqserver_data_path, R_OK) != 0)
    {
        IQSERVER_ERR(672, "setDataPath failed, path:%s\n", iqserver_data_path);
        return MI_ERR_IQSERVER_FAIL;
    }

    return MI_IQSERVER_OK;
}

/* The shell on the serial port, stopped while the server uses the port. */
static pid_t g_stoppedShPid = -1;

static void _MI_IQSERVER_ContinueSh(void)
{
    if (g_stoppedShPid > 0)
        kill(g_stoppedShPid, SIGCONT);
    g_stoppedShPid = -1;
}

MI_S32 MI_IQSERVER_Open()
{
    if (NULL == g_CustFunc)
    {
        g_CustFunc = _MI_IQSERVER_DefCustFunc;
    }

    memset(&iqsvr_buff, 0, sizeof(MI_IQSERVER_Buff_t));
    memset(&iqsvr_buff_array, 0, sizeof(MI_IQSERVER_BuffArray_t));

    bConnExit = 0;
    bHdlExit = 0;

    pthread_create(&threadHdl, NULL, (void *(*)(void *))thread_listen_handle, NULL);
    pthread_setname_np(threadHdl, "IQSERVER_LISTEN");

    if (getIspUartDebugEnable())
    {
        IQSERVER_INFO(696, "isp uart debug enable.\n");
        pid_t pid = -1;
        getPidByName(&pid, "sh");
        IQSERVER_INFO(699, "sh pid is %d.\n", pid);
        if (pid > 0)
        {
            kill(pid, SIGSTOP);
            g_stoppedShPid = pid;

            if (0 == pthread_create(&threadHdl, NULL, (void *(*)(void *))thread_uart_listen_handle, NULL))
                pthread_setname_np(threadHdl, "IQSERVER_UART_LISTEN");
            else
                _MI_IQSERVER_ContinueSh();
        }
    }

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_Close()
{
    bConnExit = 1;
    bUartConnExit = 1;
    bHdlExit = 1;
    _MI_IQSERVER_ContinueSh();
    IQSERVER_INFO(717, "iqserver closed\n");

    return MI_IQSERVER_OK;
}
