#ifndef _IQSERVER_CMD_HANDLE_H_
#define _IQSERVER_CMD_HANDLE_H_

#include "iqserver_type.h"
#include "iqserver_visibility.h"

#pragma GCC visibility push(hidden)

MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data);

#pragma GCC visibility pop

IQSERVER_LOCAL_BEGIN

typedef int (*CustFunc)(MI_U16 data_type, MI_U32 length, MI_U8 *data);

MI_S32 MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_PutRawData(void);
#ifdef CHIP_IFORD
MI_S32 MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen);
#else
MI_S32 MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
#endif
MI_S32 MI_IQSERVER_SetInternalCustFunc(CustFunc pCustFun);
MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData,
                              MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 MI_IQSERVER_SendResponseHeader(void *pHandle, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen,
                                      MI_IQSERVER_ProtocolType_e ProtocolType);
MI_S32 MI_IQSERVER_SendResponseData(void *pHandle, MI_IQSERVER_Buff_t *pBuffer, MI_U32 u32DataLen,
                                    MI_IQSERVER_ProtocolType_e ProtocolType);
void MI_IQSERVER_DestroyData(MI_IQSERVER_Buff_t *pBuffer);
void MI_IQSERVER_ReleaseData(MI_IQSERVER_Buff_t *pBuffer);

IQSERVER_LOCAL_END

#endif
