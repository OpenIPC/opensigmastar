#ifndef _IQSERVER_CMD_HANDLE_H_
#define _IQSERVER_CMD_HANDLE_H_

#include "iqserver_mi.h"
#include "iqserver_type.h"

int MiSetViChnAtrribute(S32 viChn, PixelFormat_e PixFormat, ChannelMode_e Mode);
int MiSetVencChnAtrribute(VideoPlayLoadType_e PayLoadType);
int EnableOpMode(S32 viChn, PixelFormat_e PixFormat, VideoPlayLoadType_e PayLoadType, ChannelMode_e Mode);
int DisableOpMode(void);
int GetConfigData(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int SetConfigData(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode);
int SetCameraMode(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode);
int GetCameraMode(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int GetJpegPictureData(char *GetBuf, int *GetLen);
int GetOtherPictureData(char *GetBuf, int *GetLen);
int GetPictureData(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int DownloadFile(char *CmdBuf, int CmdLen, char **GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int UploadFile(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int GetApi(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode);
int SetApi(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode);
int SendResponseHeader(int Sock, IQ_RESPONSE_CODE_E ResCode, int DataLen);
int SendResponseData(int Sock, char *SndBuf, int SndLen);
int ParseAndHandleCmd(int Sock, IQ_CMD_HEADER_S CmdHeader);
void MiInit(void);
int MiExit(void);

#endif
