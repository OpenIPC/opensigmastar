#ifndef _IQSERVER_CMD_HANDLE_H_
#define _IQSERVER_CMD_HANDLE_H_

#include "iqserver_type.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MI_IQSERVER_PROTOCOL_NETWORK = 0,
    E_MI_IQSERVER_PROTOCOL_UVC = 1,
    E_MI_IQSERVER_PROTOCOL_UART = 2,
} MI_IQSERVER_ProtocolType_e;

typedef enum
{
    E_MI_IQSERVER_PICTURE_SCL = 0,
    E_MI_IQSERVER_PICTURE_JPEG = 1,
} MI_IQSERVER_PictureType_e;

typedef struct
{
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32PixelFormat;
} RawDataInfo_t;

MI_S32 SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen, MI_IQSERVER_ProtocolType_e ProtocolType);

MI_S32 SendResponseData(int Sock, MI_U8 *SndBuf, MI_U32 SndLen, MI_IQSERVER_ProtocolType_e ProtocolType);

int SendResponseDataArray(int Sock, MI_IQSERVER_BuffArray_t *pBufArray, MI_U32 SndLen);
void ReleaseResponseDataArray(MI_IQSERVER_Buff_t *pGetBuf);

int MI_IQSERVER_CheckBuffSize(MI_IQSERVER_Buff_t *pbuff, MI_U32 data_size);

int MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);

int MI_IQSERVER_GetPicture(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);

int MI_IQSERVER_SetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pISPBuf);

int MI_IQSERVER_GetApi(MI_U32 ispDevId, MI_U32 ispChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);

int MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);

int MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 CmdLen, MI_IQSERVER_Buff_t *pGetBuf);

#endif
