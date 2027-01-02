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

#include "iqserver_common.h"
#include "iqserver_net_fun.h"

#define IQSERVER_NET_FILE "iqserver_net_fun.c"
#define RAW_DATA_FILE "/tmp/raw_data.raw"

MI_U32 g_sleepTime = 1000;

MI_S32 MI_IQSERVER_MstSetSockNoDelay(MI_S32 Sock)
{
    MI_U32 opt = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

MI_S32 MI_IQSERVER_MstSetSockKeepAlive(MI_S32 Sock)
{
    MI_U32 opt = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return setsockopt(Sock, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
}

MI_S32 MI_IQSERVER_MstSetSockReuseAddr(MI_S32 Sock, MI_U32 ReuseAddr)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_REUSEADDR, &ReuseAddr, sizeof(ReuseAddr));
}

MI_S32 MI_IQSERVER_MstSetSockSendTimeout(MI_S32 Sock, MI_U32 SendTimeO)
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

MI_S32 MI_IQSERVER_MstSetSockRecvTimeout(MI_S32 Sock, MI_U32 RecvTimeO)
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

MI_S32 MI_IQSERVER_MstSetSockSendBuf(MI_S32 Sock, MI_U32 SendBuf)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_SNDBUF, &SendBuf, sizeof(SendBuf));
}

MI_S32 MI_IQSERVER_MstSetSockRecvBuf(MI_S32 Sock, MI_U32 RcvBuf)
{
    if (Sock < 0)
        return -1;
    return setsockopt(Sock, SOL_SOCKET, SO_RCVBUF, &RcvBuf, sizeof(RcvBuf));
}

MI_S32 MI_IQSERVER_MstSetSockNoBlock(MI_S32 Sock)
{
    MI_U32 bNoBlock = 1;

    if (Sock < 0)
    {
        return -1;
    }
    return ioctl(Sock, FIONBIO, &bNoBlock);
}

MI_S32 MI_IQSERVER_MstSetSockAttr(MI_S32 Sock, MI_U32 SndTimeO, MI_U32 RcvTimeO, MI_U32 SndBuf, MI_U32 RcvBuf)
{
    MI_S32 ret = 0;

    if (Sock < 0)
    {
        return -1;
    }

    if (MI_IQSERVER_MstSetSockKeepAlive(Sock) != 0)
    {
        return -1;
    }

    if (SndTimeO && MI_IQSERVER_MstSetSockSendTimeout(Sock, SndTimeO) < 0) ret = -1;
    if (RcvTimeO && MI_IQSERVER_MstSetSockRecvTimeout(Sock, RcvTimeO) < 0) ret = -1;
    if (SndBuf && MI_IQSERVER_MstSetSockSendBuf(Sock, SndBuf) < 0) ret = -1;
    if (RcvBuf && MI_IQSERVER_MstSetSockRecvBuf(Sock, RcvBuf) < 0) ret = -1;

    return ret;
}

MI_S32 MI_IQSERVER_MstSockListen(MI_U32 Port)
{
    MI_S32 ListenSock = -1;
    struct sockaddr_in SockAddr;

    ListenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (ListenSock < 0)
    {
        printf("[%s][%s] create socket failed\n", IQSERVER_NET_FILE, __func__);
        return -1;
    }

    printf("[%s][%s] listenSock=%d\n", IQSERVER_NET_FILE, __func__, ListenSock);

    memset(&SockAddr, 0, sizeof(SockAddr));
    SockAddr.sin_family = AF_INET;
    SockAddr.sin_port = htons(Port);
    SockAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (MI_IQSERVER_MstSetSockReuseAddr(ListenSock, 1) != 0)
    {
        MI_IQSERVER_MstSockClose(ListenSock);
        return -1;
    }

    if (bind(ListenSock, (struct sockaddr *)&SockAddr, sizeof(SockAddr)) < 0)
    {
        MI_IQSERVER_MstSockClose(ListenSock);
        printf("[%s][%s] bind failed,%s \n", IQSERVER_NET_FILE, __func__, strerror(errno));
        return -1;
    }

    if (listen(ListenSock, 1) < 0)
    {
        MI_IQSERVER_MstSockClose(ListenSock);
        printf("[%s][%s] listen failed \n", IQSERVER_NET_FILE, __func__);
        return -1;
    }

    return ListenSock;
}

MI_S32 MI_IQSERVER_MstSockConnect(const char *hostname, const char *serv)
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
        if (sockfd < 0)
            continue;

        if (connect(sockfd, res->ai_addr, res->ai_addrlen) == 0)
            break;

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

MI_S32 MI_IQSERVER_MstListenSockCreate(MI_U32 Port)
{
    MI_S32 Sock = -1;

    Sock = MI_IQSERVER_MstSockListen(Port);
    if (Sock >= 0)
    {
        if (MI_IQSERVER_MstSetSockNoDelay(Sock) != 0)
        {
            MI_IQSERVER_MstSockClose(Sock);
            return -1;
        }
        MI_IQSERVER_MstSetSockAttr(Sock, 0, 0, 4096, 4096);
        g_sleepTime = 1000;
    }

    return Sock;
}

MI_S32 MI_IQSERVER_MstConnectSockCreate(const char *Domain, const char *Port)
{
    MI_S32 Sock = -1;

    Sock = MI_IQSERVER_MstSockConnect(Domain, Port);
    if (Sock >= 0)
    {
        if (MI_IQSERVER_MstSetSockNoDelay(Sock) != 0)
        {
            MI_IQSERVER_MstSockClose(Sock);
            return -1;
        }
        MI_IQSERVER_MstSetSockAttr(Sock, 0, 0, 4096, 4096);
        g_sleepTime = 10000;
    }

    return Sock;
}

MI_S32 MI_IQSERVER_MstSockClose(MI_S32 sock)
{
    if (sock < 0)
    {
        return -1;
    }

    close(sock);

    return 0;
}

MI_S32 MI_IQSERVER_MstSelect(MI_S32 *sockfdArray, MI_S32 sockfdNum, MI_U32 sockfdType, MI_U32 timeout)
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
        printf("[%s][%s] maxfd=%d \n", IQSERVER_NET_FILE, __func__, maxfd);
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

MI_S32 MI_IQSERVER_MstSockAccept(MI_S32 Sock, struct sockaddr *pSockAddr, MI_S32 *pSockAddrLen)
{
    MI_S32 ret = -1;

    do
    {
        ret = accept(Sock, pSockAddr, (socklen_t *)pSockAddrLen);
    } while (ret < 0 && ECONNABORTED == errno);

    return ret;
}

static void _MI_IQSERVER_MstFileClose(FILE *fp)
{
    if (fclose(fp) != 0)
    {
        IQSERVER_WARN("fail to close file.\n");
    }
}

MI_S32 MI_IQSERVER_MstNoBlockRecvWriteToFile(MI_S32 Sock, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize)
{
    FILE *fp = NULL;
    MI_S32 ret = 0;
    MI_U32 TryTime = 0;
    MI_U32 Received = 0;
    MI_U32 first_read = 1;
    char HeaderData[16] = {0};

    if (Sock <= 0 || NULL == pRcvBuf || 0 == BufSize || 0 == RcvSize)
    {
        return -1;
    }

    fp = fopen(RAW_DATA_FILE, "wb");
    if (NULL == fp)
    {
        printf("file open %s fail\n", RAW_DATA_FILE);
        return -1;
    }

    while (Received < RcvSize)
    {
        memset(pRcvBuf, 0, BufSize);
        ret = recv(Sock, pRcvBuf, BufSize, 0);
        if (0 == ret)
        {
            break;
        }
        else if (ret < 0)
        {
            if (EAGAIN != errno && EINTR != errno)
            {
                break;
            }
            if (TryTime++ >= 500)
            {
                break;
            }
            usleep(10 * 1000);
            continue;
        }

        TryTime = 0;
        Received += ret;

        if (first_read)
        {
            if (ret <= sizeof(HeaderData))
            {
                break;
            }
            memcpy(HeaderData, pRcvBuf, sizeof(HeaderData));
            if (fwrite(pRcvBuf + sizeof(HeaderData), ret - sizeof(HeaderData), 1, fp) != 1)
            {
                break;
            }
            first_read = 0;
        }
        else if (fwrite(pRcvBuf, ret, 1, fp) != 1)
        {
            printf("write %s fail, errno is %d, desc=%s\n", RAW_DATA_FILE, errno, strerror(errno));
            break;
        }
    }

    _MI_IQSERVER_MstFileClose(fp);
    if (Received == RcvSize)
    {
        memcpy(pRcvBuf, HeaderData, sizeof(HeaderData));
    }
    else if (remove(RAW_DATA_FILE) != 0)
    {
        printf("remove %s fail.\n", RAW_DATA_FILE);
    }

    return Received;
}

MI_S32 MI_IQSERVER_MstNoBlockRecv(MI_S32 Sock, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize)
{
    MI_S32 ret = 0;
    MI_U32 TryTime = 0;
    MI_U32 Received = 0;

    if (Sock <= 0 || NULL == pRcvBuf || 0 == BufSize || 0 == RcvSize)
    {
        return -1;
    }

    while (Received < RcvSize)
    {
        ret = recv(Sock, pRcvBuf + Received, RcvSize - Received, 0);
        if (0 == ret)
        {
            return -1;
        }
        else if (ret < 0)
        {
            if (EINTR != errno && EAGAIN != errno)
            {
                return -1;
            }
            if (TryTime++ >= 500)
            {
                break;
            }
            usleep(10 * 1000);
            continue;
        }

        TryTime = 0;
        Received += ret;
    }

    return Received;
}

MI_S32 MI_IQSERVER_MstNoBlockSend(MI_S32 Sock, char *SndBuf, MI_S32 Size)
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
            if (EAGAIN == errno || EINTR == errno)
            {
                if (TryTime++ >= 4000)
                    break;
                usleep(g_sleepTime);
                continue;
            }
            else
            {
                IQSERVER_ERR("send data error[%d]:%s\n", errno, strerror(errno));
                return -1;
            }
        }

        TryTime = 0;
        SndBuf += Sended;
        TotalSize -= Sended;
    }

    return Size - TotalSize;
}
