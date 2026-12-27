#ifndef _IQSERVER_UART_FUNC_H_
#define _IQSERVER_UART_FUNC_H_

#include "mi_common_datatype.h"

void MI_IQSERVER_MstUartFdClose(MI_S32 fd);

MI_S32 MI_IQSERVER_MstOpenUartDevice(char *dev);

MI_S32 MI_IQSERVER_MstUartSelect(MI_S32 fd, MI_U32 timeout);

MI_S32 MI_IQSERVER_MstUartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);

MI_S32 MI_IQSERVER_MstUartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size);

#endif
