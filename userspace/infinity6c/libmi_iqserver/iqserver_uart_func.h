#ifndef _IQSERVER_UART_FUNC_H_
#define _IQSERVER_UART_FUNC_H_

#include "iqserver_visibility.h"
#include "mi_common_datatype.h"

IQSERVER_LOCAL_BEGIN

void mst_UartFdClose(MI_S32 fd);

MI_S32 mst_OpenUartDevice(char *dev);

MI_S32 mst_UartSelect(MI_S32 fd, MI_U32 timeout);

MI_S32 mst_UartRead(MI_S32 fd, char *pRcvBuf, MI_U32 BufSize, MI_U32 RcvSize);

MI_S32 mst_UartWrite(MI_S32 fd, char *SndBuf, MI_U32 Size);

IQSERVER_LOCAL_END

#endif
