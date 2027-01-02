#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "iqserver_net_fun.h"

#define IQSERVER_ERR(line, fmt, args...) \
    do \
    { \
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, line); \
        printf(fmt, ##args); \
        printf("\033[0m"); \
    } while (0)

#define RAW_DATA_FILE "/tmp/raw_data.raw"

MI_S32 mst_Set_Sock_NoDelay(MI_S32 Sock);
MI_S32 mst_Set_Sock_KeepAlive(MI_S32 Sock);
MI_S32 mst_Set_Sock_ReuseAddr(MI_S32 Sock, MI_U32 ReuseAddr);
MI_S32 mst_Set_Sock_SendTimeout(MI_S32 Sock, MI_U32 SendTimeO);
MI_S32 mst_Set_Sock_RecvTimeout(MI_S32 Sock, MI_U32 RecvTimeO);
MI_S32 mst_Set_Sock_SendBuf(MI_S32 Sock, MI_U32 SendBuf);
MI_S32 mst_Set_Sock_RecvBuf(MI_S32 Sock, MI_U32 RcvBuf);
MI_S32 mst_Set_Sock_NoBlock(MI_S32 Sock);
MI_S32 mst_Set_Sock_Attr(MI_S32 Sock, MI_U32 SndTimeO, MI_U32 RcvTimeO, MI_U32 SndBuf, MI_U32 RcvBuf);
MI_S32 mst_Sock_Listen(MI_U32 Ip, MI_U32 Port);
MI_S32 mst_Sock_Connect(const char *hostname, const char *serv);
MI_S32 mst_ListenSockCreate(MI_U32 Ip, MI_U32 Port);
MI_S32 mst_ConnectSockCreate(const char *Domain, const char *Port);
MI_S32 mst_Sock_Close(MI_S32 sock);
MI_S32 mst_Select(MI_S32 *sockfdArray, MI_S32 sockfdNum, MI_U32 sockfdType, MI_U32 timeout);
MI_S32 mst_Sock_Accept(MI_S32 Sock, struct sockaddr *pSockAddr, MI_S32 *pSockAddrLen);
static inline void mst_File_Close(FILE *fp);
MI_S32 mst_NoBlock_Recv_WriteTo_File(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize);
MI_S32 mst_NoBlock_Recv(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize);
MI_S32 mst_NoBlock_Send(MI_S32 Sock, char *SndBuf, MI_S32 Size);

MI_U32 SleepTime = 1000;

MI_S32 mst_Set_Sock_NoDelay(MI_S32 Sock)
{
    MI_U32 opt = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

MI_S32 mst_Set_Sock_KeepAlive(MI_S32 Sock)
{
    MI_U32 opt = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
}

MI_S32 mst_Set_Sock_ReuseAddr(MI_S32 Sock, MI_U32 ReuseAddr)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_REUSEADDR, &ReuseAddr, sizeof(ReuseAddr));
}

MI_S32 mst_Set_Sock_SendTimeout(MI_S32 Sock, MI_U32 SendTimeO)
{
    struct timeval sendTo;

    if (Sock < 0)
    {
        return -1;
    }

    sendTo.tv_sec = SendTimeO / 1000;
    sendTo.tv_usec = (SendTimeO % 1000) * 1000;

    return setsockopt(Sock, SOL_SOCKET, SO_SNDTIMEO, &sendTo, sizeof(sendTo));
}

MI_S32 mst_Set_Sock_RecvTimeout(MI_S32 Sock, MI_U32 RecvTimeO)
{
    struct timeval rcvTo;

    if (Sock < 0)
    {
        return -1;
    }

    rcvTo.tv_sec = RecvTimeO / 1000;
    rcvTo.tv_usec = (RecvTimeO % 1000) * 1000;

    return setsockopt(Sock, SOL_SOCKET, SO_RCVTIMEO, &rcvTo, sizeof(rcvTo));
}

MI_S32 mst_Set_Sock_SendBuf(MI_S32 Sock, MI_U32 SendBuf)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_SNDBUF, &SendBuf, sizeof(SendBuf));
}

MI_S32 mst_Set_Sock_RecvBuf(MI_S32 Sock, MI_U32 RcvBuf)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_RCVBUF, &RcvBuf, sizeof(RcvBuf));
}

MI_S32 mst_Set_Sock_NoBlock(MI_S32 Sock)
{
    MI_U32 bNoBlock = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return ioctl(Sock, FIONBIO, &bNoBlock);
}

MI_S32 mst_Set_Sock_Attr(MI_S32 Sock, MI_U32 SndTimeO, MI_U32 RcvTimeO, MI_U32 SndBuf, MI_U32 RcvBuf)
{
    MI_S32 ret = 0;

    if (Sock < 0)
    {
        return -1;
    }

    mst_Set_Sock_KeepAlive(Sock);

    if (SndTimeO && mst_Set_Sock_SendTimeout(Sock, SndTimeO) < 0) ret = -1;
    if (RcvTimeO && mst_Set_Sock_RecvTimeout(Sock, RcvTimeO) < 0) ret = -1;
    if (SndBuf && mst_Set_Sock_SendBuf(Sock, SndBuf) < 0) ret = -1;
    if (RcvBuf && mst_Set_Sock_RecvBuf(Sock, RcvBuf) < 0) ret = -1;

    return ret;
}

MI_S32 mst_Sock_Listen(MI_U32 Ip, MI_U32 Port)
{
    MI_S32 ListenSock = -1;
    struct sockaddr_in SockAddr;

    ListenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (ListenSock < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] create socket failed\n", __FILE__, __func__);
        return -1;
    }

    printf("[%s][%s] ListenSock=%d\n", __FILE__, __func__, ListenSock);

    memset(&SockAddr, 0, sizeof(SockAddr));
    SockAddr.sin_family = AF_INET;
    SockAddr.sin_port = htons(Port);
    SockAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    mst_Set_Sock_ReuseAddr(ListenSock, 1);

    if (bind(ListenSock, (struct sockaddr *)&SockAddr, sizeof(SockAddr)) < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] bind failed,%s \n", __FILE__, __func__, strerror(errno));
        return -1;
    }

    if (listen(ListenSock, 1) < 0)
    {
        mst_Sock_Close(ListenSock);
        printf("[%s][%s] listen failed \n", __FILE__, __func__);
        return -1;
    }

    return ListenSock;
}

MI_S32 mst_Sock_Connect(const char *hostname, const char *serv)
{
    MI_S32 sockfd, n;
    struct addrinfo hints, *res, *ressave;

    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if ((n = getaddrinfo(hostname, serv, &hints, &res)) != 0)
    {
        printf("tcp connect error for %s, %s:%s\n", hostname, serv, gai_strerror(n));
        return -1;
    }

    ressave = res;

    do
    {
        sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (sockfd >= 0)
        {
            if (connect(sockfd, res->ai_addr, res->ai_addrlen) == 0)
                break;
        }
        close(sockfd);
    } while ((res = res->ai_next) != NULL);

    if (res == NULL)
    {
        printf("tcp_connect error for %s, %s\n", hostname, serv);
        freeaddrinfo(ressave);
        return -1;
    }

    freeaddrinfo(ressave);

    return sockfd;
}

MI_S32 mst_ListenSockCreate(MI_U32 Ip, MI_U32 Port)
{
    MI_S32 Sock = -1;

    Sock = mst_Sock_Listen(Ip, Port);
    if (Sock >= 0)
    {
        mst_Set_Sock_NoDelay(Sock);
        mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
        SleepTime = 1000;
    }

    return Sock;
}

MI_S32 mst_ConnectSockCreate(const char *Domain, const char *Port)
{
    MI_S32 Sock = -1;

    Sock = mst_Sock_Connect(Domain, Port);
    if (Sock >= 0)
    {
        mst_Set_Sock_NoDelay(Sock);
        mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
        SleepTime = 10000;
    }

    return Sock;
}

MI_S32 mst_Sock_Close(MI_S32 sock)
{
    if (sock < 0)
    {
        return -1;
    }

    close(sock);

    return 0;
}

MI_S32 mst_Select(MI_S32 *sockfdArray, MI_S32 sockfdNum, MI_U32 sockfdType, MI_U32 timeout)
{
    MI_S32 maxfd = 0;
    MI_U32 index = 0;
    MI_S32 ret = 0;

    fd_set read_fd, *p_read_fd = NULL;
    fd_set write_fd, *p_write_fd = NULL;
    fd_set except_fd, *p_except_fd = NULL;

    struct timeval timeO, *p_time_out = NULL;

    if (NULL == sockfdArray || sockfdNum <= 0)
    {
        return -1;
    }

    if (timeout)
    {
        timeO.tv_sec = timeout / 1000;
        timeO.tv_usec = (timeout % 1000) * 1000;
        p_time_out = &timeO;
    }

    if (sockfdType & 0x1)
    {
        p_read_fd = &read_fd;
        FD_ZERO(p_read_fd);
    }

    if (sockfdType & 0x2)
    {
        p_write_fd = &write_fd;
        FD_ZERO(p_write_fd);
    }

    if (sockfdType & 0x4)
    {
        p_except_fd = &except_fd;
        FD_ZERO(p_except_fd);
    }

    for (index = 0; index < sockfdNum; index++)
    {
        if (sockfdArray[index] > 0)
        {
            if (maxfd < sockfdArray[index])
                maxfd = sockfdArray[index];

            if (p_read_fd)
                FD_SET(sockfdArray[index], p_read_fd);
            if (p_write_fd)
                FD_SET(sockfdArray[index], p_write_fd);
            if (p_except_fd)
                FD_SET(sockfdArray[index], p_except_fd);
        }
    }

    if (maxfd <= 0)
    {
        printf("[%s][%s] maxfd=%d \n", __FILE__, __func__, maxfd);
        return -1;
    }

    while (1)
    {
        ret = select(maxfd + 1, p_read_fd, p_write_fd, p_except_fd, p_time_out);

        if (ret < 0 && EINTR == errno)
            continue;
        else if (ret < 0)
            return -1;
        else if (ret == 0)
            return 0;

        for (index = 0; index < sockfdNum; index++)
        {
            if (sockfdArray[index] >= 0)
            {
                if (p_read_fd)
                {
                    if (FD_ISSET(sockfdArray[index], p_read_fd))
                        return sockfdArray[index] | 0x10000;
                }
                else if (p_write_fd)
                {
                    if (FD_ISSET(sockfdArray[index], p_write_fd))
                        return sockfdArray[index] | 0x20000;
                }
                else if (p_except_fd)
                {
                    if (FD_ISSET(sockfdArray[index], p_except_fd))
                        return sockfdArray[index] | 0x40000;
                }
            }
        }

        return 0;
    }
}

MI_S32 mst_Sock_Accept(MI_S32 Sock, struct sockaddr *pSockAddr, MI_S32 *pSockAddrLen)
{
    MI_S32 ret = -1;

    do
    {
        ret = accept(Sock, pSockAddr, (socklen_t *)pSockAddrLen);
    } while (ret < 0 && ECONNABORTED == errno);

    return ret;
}

static inline void mst_File_Close(FILE *fp)
{
    if (fp != NULL)
    {
        fclose(fp);
        fp = NULL;
    }
}

MI_S32 mst_NoBlock_Recv_WriteTo_File(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize)
{
    FILE *fp = NULL;
    MI_S32 ret = 0;
    MI_U32 TryTime = 0;
    MI_U32 TotalSize = 0;
    MI_U32 Received = 0;
    MI_U32 first_read = 1;
    char HeaderData[16] = {0};

    if (Sock <= 0 || NULL == pRcvBuf || BufSize <= 0 || RcvSize < 0)
    {
        return -1;
    }

    fp = fopen(RAW_DATA_FILE, "wb");
    if (NULL == fp)
    {
        printf("file open %s fail\n", RAW_DATA_FILE);
        return -1;
    }

    TotalSize = (RcvSize == 0) ? BufSize : RcvSize;

    while (Received < TotalSize)
    {
        memset(pRcvBuf, 0, BufSize);
        ret = recv(Sock, pRcvBuf, BufSize, 0);
        if (0 == ret)
        {
            mst_File_Close(fp);
            remove(RAW_DATA_FILE);
            return -1;
        }
        else if (ret < 0)
        {
            if (ECONNRESET == errno)
            {
                mst_File_Close(fp);
                remove(RAW_DATA_FILE);
                return -1;
            }
            else if (EINTR == errno || EAGAIN == errno)
            {
                if (TryTime++ >= 500)
                    break;
                usleep(10 * 1000);
                continue;
            }
            else
            {
                mst_File_Close(fp);
                remove(RAW_DATA_FILE);
                return -1;
            }
        }

        TryTime = 0;
        Received += ret;

        if (first_read)
        {
            if (ret > 16)
            {
                first_read = 0;
                memcpy(HeaderData, pRcvBuf, 16);
                if (fwrite(pRcvBuf + 16, ret - 16, 1, fp) != 1)
                {
                    remove(RAW_DATA_FILE);
                    break;
                }
            }
            else
            {
                remove(RAW_DATA_FILE);
                break;
            }
        }
        else
        {
            if (fwrite(pRcvBuf, ret, 1, fp) != 1)
            {
                remove(RAW_DATA_FILE);
                printf("write %s fail, errno is %d, desc=%s\n", RAW_DATA_FILE, errno, strerror(errno));
                break;
            }
        }
    }

    mst_File_Close(fp);
    memcpy(pRcvBuf, HeaderData, 16);

    return Received;
}

MI_S32 mst_NoBlock_Recv(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize)
{
    MI_S32 ret = 0;
    MI_U32 TryTime = 0;
    MI_U32 TotalSize = 0;
    MI_U32 Received = 0;

    if (Sock <= 0 || NULL == pRcvBuf || BufSize <= 0)
    {
        return -1;
    }

    TotalSize = (RcvSize > 0) ? RcvSize : BufSize;

    while (Received < TotalSize)
    {
        ret = recv(Sock, pRcvBuf + Received, TotalSize - Received, 0);
        if (0 == ret)
        {
            return -1;
        }
        else if (ret < 0)
        {
            if (ECONNRESET == errno)
            {
                return -1;
            }
            else if (EAGAIN == errno || EINTR == errno)
            {
                if (TryTime++ >= 500)
                    break;
                usleep(10 * 1000);
                continue;
            }
            else
            {
                return -1;
            }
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

MI_S32 mst_NoBlock_Send(MI_S32 Sock, char *SndBuf, MI_S32 Size)
{
    MI_S32 Sended = 0;
    MI_U32 TryTime = 0;
    MI_U32 TotalSize = Size;

    if (Sock < 0 || NULL == SndBuf || Size <= 0)
    {
        return 0;
    }

    while (TotalSize > 0)
    {
        Sended = send(Sock, SndBuf, TotalSize, MSG_NOSIGNAL);
        if (0 == Sended)
        {
            return -1;
        }
        else if (Sended < 0)
        {
            if (EINTR == errno || EAGAIN == errno)
            {
                if (TryTime++ >= 4000)
                    break;
                usleep(SleepTime);
                continue;
            }
            else
            {
                IQSERVER_ERR(548, "send data error[%d]:%s\n", errno, strerror(errno));
                return -1;
            }
        }

        TryTime = 0;
        SndBuf += Sended;
        TotalSize -= Sended;
    }

    return Size - TotalSize;
}
