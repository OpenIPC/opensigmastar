#ifndef _IQSERVER_NET_FUN_H_
#define _IQSERVER_NET_FUN_H_

#include <sys/socket.h>

#include "iqserver_visibility.h"
#include "mi_common_datatype.h"

IQSERVER_LOCAL_BEGIN

extern MI_U32 SleepTime;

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
MI_S32 mst_NoBlock_Recv_WriteTo_File(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize);
MI_S32 mst_NoBlock_Recv(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize);
MI_S32 mst_NoBlock_Send(MI_S32 Sock, char *SndBuf, MI_S32 Size);

IQSERVER_LOCAL_END

#endif
