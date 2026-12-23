#ifndef _AO_IOCTL_H_
#define _AO_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"

enum
{
    E_MI_AO_CMD_SET_PUB_ATTR,
    E_MI_AO_CMD_GET_PUB_ATTR,
    E_MI_AO_CMD_ENABLE,
    E_MI_AO_CMD_DISABLE,
    E_MI_AO_CMD_ENABLE_CHN,
    E_MI_AO_CMD_DISABLE_CHN,
    E_MI_AO_CMD_SEND_FRAME,
    E_MI_AO_CMD_PAUSE_DEV,
    E_MI_AO_CMD_RESUME_DEV,
    E_MI_AO_CMD_CLEAR_CHN_BUF,
    E_MI_AO_CMD_QUERY_CHN_STAT,
    E_MI_AO_CMD_SET_VOLUME,
    E_MI_AO_CMD_GET_VOLUME,
    E_MI_AO_CMD_SET_LR_VOLUME,
    E_MI_AO_CMD_GET_LR_VOLUME,
    E_MI_AO_CMD_SET_MUTE,
    E_MI_AO_CMD_GET_MUTE,
    E_MI_AO_CMD_CLR_PUB_ATTR,
    E_MI_AO_CMD_UPDATE_QUEUE_STATUS,
    E_MI_AO_CMD_GET_AO_START_PTS,
    E_MI_AO_CMD_READ_AO_DATA,
    E_MI_AO_CMD_LSEEK_AO_DATA,
    E_MI_AO_CMD_INIT,
    E_MI_AO_CMD_DEINIT,
    E_MI_AO_CMD_SET_CHN_PARAM,
    E_MI_AO_CMD_GET_CHN_PARAM,
    E_MI_AO_CMD_SET_SRC_GAIN,
    E_MI_AO_CMD_GET_CHIP_DEV_NUM,
    E_MI_AO_CMD_SET_DEV_MMA_BUF_ADDR,
    E_MI_AO_CMD_MAX,
};

#define MI_AO_SET_PUB_ATTR _IOW('i', E_MI_AO_CMD_SET_PUB_ATTR, MI_AO_SetPubAttr_t)
#define MI_AO_GET_PUB_ATTR _IOWR('i', E_MI_AO_CMD_GET_PUB_ATTR, MI_AO_GetPubAttr_t)
#define MI_AO_ENABLE _IOW('i', E_MI_AO_CMD_ENABLE, MI_AUDIO_DEV)
#define MI_AO_DISABLE _IOW('i', E_MI_AO_CMD_DISABLE, MI_AUDIO_DEV)
#define MI_AO_ENABLE_CHN _IOW('i', E_MI_AO_CMD_ENABLE_CHN, MI_AO_EnableChn_t)
#define MI_AO_DISABLE_CHN _IOW('i', E_MI_AO_CMD_DISABLE_CHN, MI_AO_DisableChn_t)
#define MI_AO_SEND_FRAME _IOW('i', E_MI_AO_CMD_SEND_FRAME, MI_AO_SendFrame_t)
#define MI_AO_PAUSE_DEV _IOW('i', E_MI_AO_CMD_PAUSE_DEV, MI_AO_PauseDev_t)
#define MI_AO_RESUME_DEV _IOW('i', E_MI_AO_CMD_RESUME_DEV, MI_AO_ResumeDev_t)
#define MI_AO_CLEAR_CHN_BUF _IOW('i', E_MI_AO_CMD_CLEAR_CHN_BUF, MI_AO_ClearChnBuf_t)
#define MI_AO_QUERY_CHN_STAT _IOWR('i', E_MI_AO_CMD_QUERY_CHN_STAT, MI_AO_QueryChnStat_t)
#define MI_AO_SET_VOLUME _IOW('i', E_MI_AO_CMD_SET_VOLUME, MI_AO_SetVolume_t)
#define MI_AO_GET_VOLUME _IOWR('i', E_MI_AO_CMD_GET_VOLUME, MI_AO_GetVolume_t)
#define MI_AO_SET_LR_VOLUME _IOW('i', E_MI_AO_CMD_SET_LR_VOLUME, MI_AO_SetLRVolume_t)
#define MI_AO_GET_LR_VOLUME _IOWR('i', E_MI_AO_CMD_GET_LR_VOLUME, MI_AO_GetLRVolume_t)
#define MI_AO_SET_MUTE _IOW('i', E_MI_AO_CMD_SET_MUTE, MI_AO_SetMute_t)
#define MI_AO_GET_MUTE _IOWR('i', E_MI_AO_CMD_GET_MUTE, MI_AO_GetMute_t)
#define MI_AO_CLR_PUB_ATTR _IOW('i', E_MI_AO_CMD_CLR_PUB_ATTR, MI_AUDIO_DEV)
#define MI_AO_UPDATE_QUEUE_STATUS _IOW('i', E_MI_AO_CMD_UPDATE_QUEUE_STATUS, MI_AO_QueueStatus_t)
#define MI_AO_GET_AO_START_PTS _IOWR('i', E_MI_AO_CMD_GET_AO_START_PTS, MI_AO_AoStartPts_t)
#define MI_AO_READ_AO_DATA _IOWR('i', E_MI_AO_CMD_READ_AO_DATA, MI_AO_AoData_t)
#define MI_AO_LSEEK_AO_DATA _IOW('i', E_MI_AO_CMD_LSEEK_AO_DATA, MI_AO_AoLseek_t)
#define MI_AO_INIT _IO('i', E_MI_AO_CMD_INIT)
#define MI_AO_DEINIT _IO('i', E_MI_AO_CMD_DEINIT)
#define MI_AO_SET_CHN_PARAM _IOW('i', E_MI_AO_CMD_SET_CHN_PARAM, MI_AO_SetChnParam_t)
#define MI_AO_GET_CHN_PARAM _IOWR('i', E_MI_AO_CMD_GET_CHN_PARAM, MI_AO_GetChnParam_t)
#define MI_AO_SET_SRC_GAIN _IOW('i', E_MI_AO_CMD_SET_SRC_GAIN, MI_AO_SetSrcGain_t)
#define MI_AO_GET_CHIP_DEV_NUM _IOWR('i', E_MI_AO_CMD_GET_CHIP_DEV_NUM, MI_AO_GetChipDevNum_t)
#define MI_AO_SET_DEV_MMA_BUF_ADDR _IOW('i', E_MI_AO_CMD_SET_DEV_MMA_BUF_ADDR, MI_AO_SetDevMmaBuf_t)

struct MI_AO_SetPubAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stPubAttr;
};

typedef struct MI_AO_SetPubAttr_s MI_AO_SetPubAttr_t;

struct MI_AO_GetPubAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stPubAttr;
};

typedef struct MI_AO_GetPubAttr_s MI_AO_GetPubAttr_t;

struct MI_AO_EnableChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_EnableChn_s MI_AO_EnableChn_t;

struct MI_AO_DisableChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_DisableChn_s MI_AO_DisableChn_t;

struct MI_AO_SendFrame_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AUDIO_Frame_t stData;
    MI_S32 s32MilliSec;
};

typedef struct MI_AO_SendFrame_s MI_AO_SendFrame_t;

struct MI_AO_PauseDev_s
{
    MI_AUDIO_DEV AoDevId;
};

typedef struct MI_AO_PauseDev_s MI_AO_PauseDev_t;

struct MI_AO_ResumeDev_s
{
    MI_AUDIO_DEV AoDevId;
};

typedef struct MI_AO_ResumeDev_s MI_AO_ResumeDev_t;

struct MI_AO_ClearChnBuf_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_ClearChnBuf_s MI_AO_ClearChnBuf_t;

struct MI_AO_QueryChnStat_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnState_t stStatus;
};

typedef struct MI_AO_QueryChnStat_s MI_AO_QueryChnStat_t;

struct MI_AO_SetVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32VolumeDb;
    MI_AO_GainFading_e eFading;
};

typedef struct MI_AO_SetVolume_s MI_AO_SetVolume_t;

struct MI_AO_GetVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32VolumeDb;
};

typedef struct MI_AO_GetVolume_s MI_AO_GetVolume_t;

struct MI_AO_SetLRVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32LeftVolumeDb;
    MI_S32 s32RightVolumeDb;
    MI_AO_GainFading_e eFading;
};

typedef struct MI_AO_SetLRVolume_s MI_AO_SetLRVolume_t;

struct MI_AO_GetLRVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32LeftVolumeDb;
    MI_S32 s32RightVolumeDb;
};

typedef struct MI_AO_GetLRVolume_s MI_AO_GetLRVolume_t;

struct MI_AO_SetMute_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_BOOL bEnable;
};

typedef struct MI_AO_SetMute_s MI_AO_SetMute_t;

struct MI_AO_GetMute_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_BOOL bEnable;
};

typedef struct MI_AO_GetMute_s MI_AO_GetMute_t;

struct MI_AO_QueueStatus_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U64 u64RunTime;
    MI_U64 u64GetTotalSize;
};

typedef struct MI_AO_QueueStatus_s MI_AO_QueueStatus_t;

struct MI_AO_AoStartPts_s
{
    MI_AUDIO_DEV AoDevId;
    MI_U64 *pu64StartPts;
};

typedef struct MI_AO_AoStartPts_s MI_AO_AoStartPts_t;

struct MI_AO_AoData_s
{
    MI_AUDIO_DEV AoDevId;
    MI_U8 *pu8Buff;
    MI_U32 u32Count;
};

typedef struct MI_AO_AoData_s MI_AO_AoData_t;

struct MI_AO_AoLseek_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S64 s64Offset;
    MI_S32 s32Origin;
};

typedef struct MI_AO_AoLseek_s MI_AO_AoLseek_t;

struct MI_AO_SetChnParam_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnParam_t stChnParam;
};

typedef struct MI_AO_SetChnParam_s MI_AO_SetChnParam_t;

struct MI_AO_GetChnParam_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnParam_t stChnParam;
};

typedef struct MI_AO_GetChnParam_s MI_AO_GetChnParam_t;

struct MI_AO_SetSrcGain_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32VolumeDb;
};

typedef struct MI_AO_SetSrcGain_s MI_AO_SetSrcGain_t;

struct MI_AO_GetChipDevNum_s
{
    MI_U8 u8ChipDevNum;
};

typedef struct MI_AO_GetChipDevNum_s MI_AO_GetChipDevNum_t;

struct MI_AO_SetDevMmaBuf_s
{
    MI_AUDIO_DEV AoDevId;
    MI_BOOL bIsDualOs;
    MI_U64 u64AoDevMmaBufAddr;
};

typedef struct MI_AO_SetDevMmaBuf_s MI_AO_SetDevMmaBuf_t;

#endif
