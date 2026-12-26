#ifndef _IQSERVER_NET_FUN_H_
#define _IQSERVER_NET_FUN_H_

#include <sys/socket.h>

#include "mi_common_datatype.h"

MI_S32 MI_IQSERVER_MstSetSockNoDelay(MI_S32 Sock);
MI_S32 MI_IQSERVER_MstSetSockKeepAlive(MI_S32 Sock);
MI_S32 MI_IQSERVER_MstSetSockReuseAddr(MI_S32 Sock, MI_U32 ReuseAddr);
MI_S32 MI_IQSERVER_MstSetSockSendTimeout(MI_S32 Sock, MI_U32 SendTimeO);
MI_S32 MI_IQSERVER_MstSetSockRecvTimeout(MI_S32 Sock, MI_U32 RecvTimeO);
MI_S32 MI_IQSERVER_MstSetSockSendBuf(MI_S32 Sock, MI_U32 SendBuf);
MI_S32 MI_IQSERVER_MstSetSockRecvBuf(MI_S32 Sock, MI_U32 RcvBuf);
MI_S32 MI_IQSERVER_MstSetSockNoBlock(MI_S32 Sock);
MI_S32 MI_IQSERVER_MstSetSockAttr(MI_S32 Sock, MI_U32 SndTimeO, MI_U32 RcvTimeO, MI_U32 SndBuf, MI_U32 RcvBuf);
MI_S32 MI_IQSERVER_MstSockListen(MI_U32 Port);
MI_S32 MI_IQSERVER_MstSockConnect(const char *hostname, const char *serv);
MI_S32 MI_IQSERVER_MstListenSockCreate(MI_U32 Port);
MI_S32 MI_IQSERVER_MstConnectSockCreate(const char *Domain, const char *Port);
MI_S32 MI_IQSERVER_MstSockClose(MI_S32 sock);
MI_S32 MI_IQSERVER_MstSelect(MI_S32 *sockfdArray, MI_S32 sockfdNum, MI_U32 sockfdType, MI_U32 timeout);
MI_S32 MI_IQSERVER_MstSockAccept(MI_S32 Sock, struct sockaddr *pSockAddr, MI_S32 *pSockAddrLen);
MI_S32 MI_IQSERVER_MstNoBlockRecvWriteToFile(MI_S32 Sock, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);
MI_S32 MI_IQSERVER_MstNoBlockRecv(MI_S32 Sock, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);
MI_S32 MI_IQSERVER_MstNoBlockSend(MI_S32 Sock, char *SndBuf, MI_S32 Size);

#endif
