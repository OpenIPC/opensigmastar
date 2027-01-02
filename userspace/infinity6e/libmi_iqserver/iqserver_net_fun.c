#define MI_MODULE_NAME "iqserver"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <sys/select.h>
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
#include "mi_syscall.h"

int SleepTime = 1000;

int mst_Set_Sock_NoDelay(int Sock)
{
    int opt = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, 6, 1, &opt, 4);
}

int mst_Set_Sock_KeepAlive(int Sock)
{
    int opt = 1;
    int idle = 60;
    int interval = 10;
    int count = 3;

    if (Sock < 0)
    {
        return -1;
    }
    /* A client that is gone without a word keeps the others out: notice it after a minute and a half, not two hours. */
    setsockopt(Sock, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
    setsockopt(Sock, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof(interval));
    setsockopt(Sock, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof(count));
    return setsockopt(Sock, 1, 9, &opt, 4);
}

int mst_Set_Sock_ReuseAddr(int Sock, int ReuseAddr)
{
    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, 1, 2, &ReuseAddr, 4);
}

int mst_Set_Sock_SendTimeout(int Sock, int SendTimeO)
{
    struct timeval sendTo;

    if (Sock < 0)
    {
        return -1;
    }
    sendTo.tv_sec = SendTimeO / 1000;
    sendTo.tv_usec = (SendTimeO % 1000) * 1000;
    return setsockopt(Sock, 1, 21, &sendTo, 8);
}

int mst_Set_Sock_RecvTimeout(int Sock, int RecvTimeO)
{
    struct timeval rcvTo;

    if (Sock < 0)
    {
        return -1;
    }
    rcvTo.tv_sec = RecvTimeO / 1000;
    rcvTo.tv_usec = (RecvTimeO % 1000) * 1000;
    return setsockopt(Sock, 1, 20, &rcvTo, 8);
}

int mst_Set_Sock_SendBuf(int Sock, int SendBuf)
{
    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, 1, 7, &SendBuf, 4);
}

int mst_Set_Sock_RecvBuf(int Sock, int RcvBuf)
{
    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, 1, 8, &RcvBuf, 4);
}

int mst_Set_Sock_NoBlock(int Sock)
{
    int bNoBlock = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return ioctl(Sock, 21537, &bNoBlock);
}

int mst_Sock_Close(int sock);

int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf)
{
    int ret = 0;

    if (Sock < 0)
    {
        return -1;
    }
    mst_Set_Sock_KeepAlive(Sock);
    if (SndTimeO != 0 && mst_Set_Sock_SendTimeout(Sock, SndTimeO) < 0)
    {
        ret = -1;
    }
    if (RcvTimeO != 0 && mst_Set_Sock_RecvTimeout(Sock, RcvTimeO) < 0)
    {
        ret = -1;
    }
    if (SndBuf != 0 && mst_Set_Sock_SendBuf(Sock, SndBuf) < 0)
    {
        ret = -1;
    }
    if (RcvBuf != 0 && mst_Set_Sock_RecvBuf(Sock, RcvBuf) < 0)
    {
        ret = -1;
    }
    return ret;
}

int mst_Sock_Listen(int Ip, int Port)
{
    int ListenSock = -1;
    struct sockaddr_in SockAddr;

    ListenSock = socket(2, 1, 0);
    if (ListenSock < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] create socket failed\n", "iqserver_net_fun.c", __FUNCTION__);
        return -1;
    }
    printf("[%s][%s] ListenSock=%d\n", "iqserver_net_fun.c", __FUNCTION__, ListenSock);
    memset(&SockAddr, 0, sizeof(struct sockaddr_in));
    SockAddr.sin_family = 2;
    SockAddr.sin_port = htons(Port);
    SockAddr.sin_addr.s_addr = htonl(0);
    mst_Set_Sock_ReuseAddr(ListenSock, 1);
    if (bind(ListenSock, (struct sockaddr *)&SockAddr, 16) < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] bind failed,%s \n", "iqserver_net_fun.c", __FUNCTION__, strerror(errno));
        return -1;
    }
    if (listen(ListenSock, 1) < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] listen failed \n", "iqserver_net_fun.c", __FUNCTION__);
        return -1;
    }
    return ListenSock;
}

int mst_Sock_Connect(const char *hostname, const char *serv)
{
    int sockfd;
    int n;
    struct addrinfo hints = {0};
    struct addrinfo *res;
    struct addrinfo *ressave;

    hints.ai_family = 2;
    hints.ai_socktype = 1;
    n = getaddrinfo(hostname, serv, &hints, &res);
    if (n != 0)
    {
        printf("tcp connect error for %s, %s:%s\n", hostname, serv, gai_strerror(n));
        return -1;
    }
    ressave = res;
    do
    {
        sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (sockfd < 0)
        {
            close(sockfd);
        }
        else
        {
            if (connect(sockfd, res->ai_addr, res->ai_addrlen) == 0)
            {
                break;
            }
            close(sockfd);
        }
        res = res->ai_next;
    } while (res != NULL);
    if (res == NULL)
    {
        printf("tcp_connect error for %s, %s\n", hostname, serv);
        freeaddrinfo(ressave);
        return -1;
    }
    freeaddrinfo(ressave);
    return sockfd;
}

int mst_ListenSockCreate(int Ip, int Port)
{
    int Sock = -1;

    Sock = mst_Sock_Listen(Ip, Port);
    if (Sock >= 0)
    {
        mst_Set_Sock_NoDelay(Sock);
        mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
        SleepTime = 1000;
    }
    return Sock;
}

int mst_ConnectSockCreate(const char *Domain, const char *Port)
{
    int Sock = -1;

    Sock = mst_Sock_Connect(Domain, Port);
    if (Sock >= 0)
    {
        mst_Set_Sock_NoDelay(Sock);
        mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
        SleepTime = 10000;
    }
    return Sock;
}

int mst_Sock_Close(int sock)
{
    if (sock >= 0)
    {
        close(sock);
        return 0;
    }
    return -1;
}

int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout)
{
    int maxfd = 0;
    int index = 0;
    int ret = 0;
    fd_set read_fd;
    fd_set *p_read_fd = NULL;
    fd_set write_fd;
    fd_set *p_write_fd = NULL;
    fd_set except_fd;
    fd_set *p_except_fd = NULL;
    struct timeval timeO;
    struct timeval *p_time_out = NULL;

    if (sockfdArray == NULL || sockfdNum <= 0)
    {
        return -1;
    }
    if (timeout > 0)
    {
        timeO.tv_sec = timeout / 1000;
        timeO.tv_usec = (timeout % 1000) * 1000;
        p_time_out = &timeO;
    }
    if ((sockfdType & 1) != 0)
    {
        p_read_fd = &read_fd;
        FD_ZERO(p_read_fd);
    }
    if ((sockfdType & 2) != 0)
    {
        p_write_fd = &write_fd;
        FD_ZERO(p_write_fd);
    }
    if ((sockfdType & 4) != 0)
    {
        p_except_fd = &except_fd;
        FD_ZERO(p_except_fd);
    }
    for (index = 0; index < sockfdNum; index++)
    {
        if (sockfdArray[index] > 0)
        {
            maxfd = sockfdArray[index] < maxfd ? maxfd : sockfdArray[index];
            if (p_read_fd != NULL)
            {
                FD_SET(sockfdArray[index], p_read_fd);
            }
            if (p_write_fd != NULL)
            {
                FD_SET(sockfdArray[index], p_write_fd);
            }
            if (p_except_fd != NULL)
            {
                FD_SET(sockfdArray[index], p_except_fd);
            }
        }
    }
    if (maxfd <= 0)
    {
        printf("[%s][%s] maxfd=%d \n", "iqserver_net_fun.c", __FUNCTION__, maxfd);
        return -1;
    }
    maxfd++;
    while (1)
    {
        ret = select(maxfd, p_read_fd, p_write_fd, p_except_fd, p_time_out);
        if (ret >= 0)
        {
            break;
        }
        if ((errno) != 4)
        {
            break;
        }
    }
    if (ret < 0)
    {
        return -1;
    }
    if (ret == MI_SUCCESS)
    {
        return ret;
    }
    for (index = 0; index < sockfdNum; index++)
    {
        if (sockfdArray[index] >= 0)
        {
            if (p_read_fd != NULL)
            {
                if (!(FD_ISSET(sockfdArray[index], p_read_fd)))
                {
                    continue;
                }
                return sockfdArray[index] | 0x10000;
            }
            if (p_write_fd != NULL)
            {
                if (!(FD_ISSET(sockfdArray[index], p_write_fd)))
                {
                    continue;
                }
                return sockfdArray[index] | 0x20000;
            }
            if (p_except_fd == NULL)
            {
                continue;
            }
            if (!(FD_ISSET(sockfdArray[index], p_except_fd)))
            {
                continue;
            }
            return sockfdArray[index] | 0x40000;
        }
    }
    return 0;
}

int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen)
{
    int ret = -1;

    while (1)
    {
        ret = accept(Sock, pSockAddr, pSockAddrLen);
        if (ret >= 0)
        {
            break;
        }
        if ((errno) != 103)
        {
            break;
        }
    }
    return ret;
}

int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize)
{
    int ret = -1;
    int TryTime = 0;
    int TotalSize = 0;
    int Received = 0;

    if (Sock <= 0 || pRcvBuf == NULL || BufSize <= 0)
    {
        return ret;
    }
    TotalSize = RcvSize >= BufSize ? BufSize : RcvSize;
    TotalSize = RcvSize <= 0 ? BufSize : RcvSize;
    while (Received < TotalSize)
    {
        ret = recv(Sock, &pRcvBuf[Received], TotalSize - Received, 0);
        if (ret == MI_SUCCESS)
        {
            return -1;
        }
        if (ret < 0)
        {
            if ((errno) == 104)
            {
                return -1;
            }
            if ((errno) == 11 || (errno) == 4 || (errno) == 11)
            {
                if ((TryTime++) >= 500)
                {
                    break;
                }
                usleep(10000);
                continue;
            }
            return -1;
        }
        TryTime = 0;
        Received += ret;
        if (RcvSize <= 0)
        {
            break;
        }
    }
    return Received;
}

int mst_NoBlock_Send(int Sock, char *SndBuf, int Size)
{
    int Sended = 0;
    int TryTime = 0;
    int TotalSize = Size;

    if (Sock < 0 || SndBuf == NULL || Size <= 0)
    {
        return 0;
    }
    while (TotalSize > 0)
    {
        Sended = send(Sock, SndBuf, TotalSize, MSG_NOSIGNAL);
        if (Sended == 0)
        {
            return -1;
        }
        if (Sended < 0)
        {
            if ((errno) == 11 || (errno) == 4 || (errno) == 11)
            {
                if ((TryTime++) >= 4000)
                {
                    break;
                }
                usleep(SleepTime);
                continue;
            }
            printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, 439);
            printf("send data error[%d]:%s\n", errno, strerror(errno));
            printf("\033[0m");
            return -1;
        }
        TryTime = 0;
        SndBuf = &SndBuf[Sended];
        TotalSize -= Sended;
    }
    return Size - TotalSize;
}
