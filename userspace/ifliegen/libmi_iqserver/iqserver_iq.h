#ifndef _IQSERVER_IQ_H_
#define _IQSERVER_IQ_H_

#include "iqserver_type.h"

MI_S32 MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_VencCfgRunCmd(char *device, char *cmd);
MI_S32 MI_IQSERVER_GetBoardInfo(MI_U16 apiId, char **buffer);
MI_S32 MI_IQSERVER_SetApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                          MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 MI_IQSERVER_GetApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                          MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);
MI_S32 MI_IQSERVER_LoadIQXml(FILE_TRANSFER_Type_e eType, char *pDataPath, char **pData, MI_S32 *data_size);

#endif
