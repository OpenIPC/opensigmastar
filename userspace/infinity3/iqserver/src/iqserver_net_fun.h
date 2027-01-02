#ifndef _IQSERVER_NET_FUN_H_
#define _IQSERVER_NET_FUN_H_

#include <sys/socket.h>

int mst_Set_Sock_NoDelay(int Sock);
int mst_Set_Sock_KeepAlive(int Sock);
int mst_Set_Sock_ReuseAddr(int Sock, int ReuseAddr);
int mst_Set_Sock_SendTimeout(int Sock, int SendTimeO);
int mst_Set_Sock_RecvTimeout(int Sock, int RecvTimeO);
int mst_Set_Sock_SendBuf(int Sock, int SendBuf);
int mst_Set_Sock_RecvBuf(int Sock, int RcvBuf);
int mst_Set_Sock_NoBlock(int Sock);
int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf);
int mst_Sock_Listen(int Ip, int Port);
int mst_Sock_Connect(const char *hostname, const char *serv);
int mst_ListenSockCreate(int Ip, int Port);
int mst_ConnectSockCreate(const char *Domain, const char *Port);
int mst_Sock_Close(int sock);
/* sockfdType: 1 read, 2 write, 4 exception; the ready socket is returned with type << 16 */
int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout);
int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen);
int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize);
int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);

#endif
