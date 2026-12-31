#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>

#include "iqserver_net_fun.h"

int SleepTime = 1000;

int mst_Set_Sock_NoDelay(int Sock)
{
	int opt = 1;

	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

int mst_Set_Sock_KeepAlive(int Sock)
{
	int opt = 1;

	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
}

int mst_Set_Sock_ReuseAddr(int Sock, int ReuseAddr)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_REUSEADDR, &ReuseAddr, sizeof(ReuseAddr));
}

int mst_Set_Sock_SendTimeout(int Sock, int SendTimeO)
{
	struct timeval sendTo;

	if (Sock <= 0)
		return -1;
	sendTo.tv_sec = SendTimeO / 1000;
	sendTo.tv_usec = (SendTimeO % 1000) * 1000;
	return setsockopt(Sock, SOL_SOCKET, SO_SNDTIMEO, &sendTo, sizeof(sendTo));
}

int mst_Set_Sock_RecvTimeout(int Sock, int RecvTimeO)
{
	struct timeval rcvTo;

	if (Sock <= 0)
		return -1;
	rcvTo.tv_sec = RecvTimeO / 1000;
	rcvTo.tv_usec = (RecvTimeO % 1000) * 1000;
	return setsockopt(Sock, SOL_SOCKET, SO_RCVTIMEO, &rcvTo, sizeof(rcvTo));
}

int mst_Set_Sock_SendBuf(int Sock, int SendBuf)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_SNDBUF, &SendBuf, sizeof(SendBuf));
}

int mst_Set_Sock_RecvBuf(int Sock, int RcvBuf)
{
	if (Sock <= 0)
		return -1;
	return setsockopt(Sock, SOL_SOCKET, SO_RCVBUF, &RcvBuf, sizeof(RcvBuf));
}

int mst_Set_Sock_NoBlock(int Sock)
{
	int bNoBlock = 1;

	if (Sock <= 0)
		return -1;
	return ioctl(Sock, FIONBIO, &bNoBlock);
}

int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf)
{
	int ret = 0;

	if (Sock <= 0)
		return -1;

	mst_Set_Sock_KeepAlive(Sock);
	if (SndTimeO && mst_Set_Sock_SendTimeout(Sock, SndTimeO) < 0)
		ret = -1;
	if (RcvTimeO && mst_Set_Sock_RecvTimeout(Sock, RcvTimeO) < 0)
		ret = -1;
	if (SndBuf && mst_Set_Sock_SendBuf(Sock, SndBuf) < 0)
		ret = -1;
	if (RcvBuf && mst_Set_Sock_RecvBuf(Sock, RcvBuf) < 0)
		ret = -1;

	return ret;
}

int mst_Sock_Listen(int Ip, int Port)
{
	int ListenSock;
	struct sockaddr_in SockAddr;

	printf("[%s][%s] start \n", __FILE__, __func__);

	ListenSock = socket(AF_INET, SOCK_STREAM, 0);
	if (ListenSock <= 0) {
		printf("[%s][%s] create socket failed\n", __FILE__, __func__);
		return -1;
	}
	printf("[%s][%s] ListenSock=%d\n", __FILE__, __func__, ListenSock);

	SockAddr.sin_family = AF_INET;
	SockAddr.sin_port = htons(Port);
	SockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
	mst_Set_Sock_ReuseAddr(ListenSock, 1);

	if (bind(ListenSock, (struct sockaddr *)&SockAddr, sizeof(SockAddr)) < 0) {
		mst_Sock_Close(ListenSock);
		printf("[%s][%s] bind failed,%s \n", __FILE__, __func__, strerror(errno));
		return -1;
	}
	if (listen(ListenSock, 1) < 0) {
		mst_Sock_Close(ListenSock);
		printf("[%s][%s] listen failed \n", __FILE__, __func__);
		return -1;
	}

	printf("[%s][%s] end \n", __FILE__, __func__);
	return ListenSock;
}

int mst_Sock_Connect(const char *hostname, const char *serv)
{
	int sockfd, n;
	struct addrinfo hints, *res, *ressave;

	memset(&hints, 0, sizeof(struct addrinfo));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	if ((n = getaddrinfo(hostname, serv, &hints, &res)) != 0) {
		printf("tcp connect error for %s, %s:%s\n", hostname, serv, gai_strerror(n));
		return -1;
	}

	ressave = res;
	do {
		sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
		if (sockfd < 0)
			continue;
		if (connect(sockfd, res->ai_addr, res->ai_addrlen) == 0)
			break;
		close(sockfd);
	} while ((res = res->ai_next) != NULL);

	if (res == NULL) {
		printf("tcp_connect error for %s, %s\n", hostname, serv);
		freeaddrinfo(ressave);
		return -1;
	}

	freeaddrinfo(ressave);
	return sockfd;
}

int mst_ListenSockCreate(int Ip, int Port)
{
	int Sock = mst_Sock_Listen(Ip, Port);

	if (Sock > 0) {
		mst_Set_Sock_NoDelay(Sock);
		mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
		SleepTime = 1000;
	}
	return Sock;
}

int mst_ConnectSockCreate(const char *Domain, const char *Port)
{
	int Sock = mst_Sock_Connect(Domain, Port);

	if (Sock > 0) {
		mst_Set_Sock_NoDelay(Sock);
		mst_Set_Sock_Attr(Sock, 0, 0, 4096, 4096);
		SleepTime = 10000;
	}
	return Sock;
}

int mst_Sock_Close(int sock)
{
	if (sock <= 0)
		return -1;
	close(sock);
	return 0;
}

int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout)
{
	int maxfd = 0;
	int index;
	int ret;
	fd_set read_fd, *p_read_fd = NULL;
	fd_set write_fd, *p_write_fd = NULL;
	fd_set except_fd, *p_except_fd = NULL;
	struct timeval timeO, *p_time_out = NULL;

	if (sockfdArray == NULL || sockfdNum <= 0)
		return -1;

	if (timeout > 0) {
		timeO.tv_sec = timeout / 1000;
		timeO.tv_usec = (timeout % 1000) * 1000;
		p_time_out = &timeO;
	}
	if (sockfdType & 1) {
		p_read_fd = &read_fd;
		FD_ZERO(p_read_fd);
	}
	if (sockfdType & 2) {
		p_write_fd = &write_fd;
		FD_ZERO(p_write_fd);
	}
	if (sockfdType & 4) {
		p_except_fd = &except_fd;
		FD_ZERO(p_except_fd);
	}

	for (index = 0; index < sockfdNum; index++) {
		if (sockfdArray[index] >= FD_SETSIZE)
			return -1;
		if (sockfdArray[index] > 0) {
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
	if (maxfd <= 0) {
		printf("[%s][%s] maxfd=%d \n", __FILE__, __func__, maxfd);
		return -1;
	}

	while (1) {
		ret = select(maxfd + 1, p_read_fd, p_write_fd, p_except_fd, p_time_out);
		if (ret < 0 && errno == EINTR)
			continue;
		else if (ret < 0)
			return -1;
		else if (ret == 0)
			return 0;

		for (index = 0; index < sockfdNum; index++) {
			if (sockfdArray[index] >= 0) {
				if (p_read_fd) {
					if (FD_ISSET(sockfdArray[index], p_read_fd))
						return sockfdArray[index] | (1 << 16);
				} else if (p_write_fd) {
					if (FD_ISSET(sockfdArray[index], p_write_fd))
						return sockfdArray[index] | (2 << 16);
				} else if (p_except_fd) {
					if (FD_ISSET(sockfdArray[index], p_except_fd))
						return sockfdArray[index] | (4 << 16);
				}
			}
		}
		return 0;
	}
}

int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen)
{
	int ret;

	do {
		ret = accept(Sock, pSockAddr, (socklen_t *)pSockAddrLen);
	} while (ret < 0 && errno == ECONNABORTED);

	return ret;
}

int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize)
{
	int ret;
	int TryTime = 0;
	int TotalSize = BufSize;
	int Received = 0;

	if (Sock <= 0 || pRcvBuf == NULL || BufSize <= 0)
		return -1;

	if (RcvSize > 0)
		TotalSize = RcvSize;
	do {
		ret = recv(Sock, pRcvBuf + Received, TotalSize - Received, 0);
		if (ret == 0)
			return -1;
		if (ret < 0) {
			if (errno == ECONNRESET)
				return -1;
			if (errno == EAGAIN || errno == EINTR) {
				if (TryTime++ >= 500)
					break;
				usleep(10000);
				continue;
			}
			return -1;
		}
		TryTime = 0;
		Received += ret;
		if (RcvSize <= 0)
			break;
	} while (Received < TotalSize);
	return Received;
}

int mst_NoBlock_Send(int Sock, char *SndBuf, int Size)
{
	int Sended;
	int TryTime = 0;
	int TotalSize = Size;

	if (Sock < 0 || SndBuf == NULL || Size <= 0)
		return 0;

	while (TotalSize > 0) {
		Sended = send(Sock, SndBuf, TotalSize, MSG_NOSIGNAL);
		if (Sended == 0)
			return -1;
		if (Sended < 0) {
			if (errno == EAGAIN || errno == EINTR) {
				if (TryTime++ >= 4000)
					break;
				usleep(SleepTime);
				continue;
			}
			return -1;
		}
		TryTime = 0;
		SndBuf += Sended;
		TotalSize -= Sended;
	}
	return Size - TotalSize;
}
