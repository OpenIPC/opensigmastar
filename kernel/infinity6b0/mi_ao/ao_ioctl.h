#ifndef _INTERFACE_SRC_AO_AO_IOCTL_H_
#define _INTERFACE_SRC_AO_AO_IOCTL_H_

#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"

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

struct MI_AO_PauseChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_PauseChn_s MI_AO_PauseChn_t;

struct MI_AO_ResumeChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_ResumeChn_s MI_AO_ResumeChn_t;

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
    MI_S32 s32VolumeDb;
};

typedef struct MI_AO_SetVolume_s MI_AO_SetVolume_t;

struct MI_AO_GetVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32VolumeDb;
};

typedef struct MI_AO_GetVolume_s MI_AO_GetVolume_t;

struct MI_AO_SetMute_s
{
    MI_AUDIO_DEV AoDevId;
    MI_BOOL bEnable;
};

typedef struct MI_AO_SetMute_s MI_AO_SetMute_t;

struct MI_AO_GetMute_s
{
    MI_AUDIO_DEV AoDevId;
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

struct MI_AO_EnableReSmp_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AUDIO_SampleRate_e eInSampleRate;
};

typedef struct MI_AO_EnableReSmp_s MI_AO_EnableReSmp_t;

struct MI_AO_DisableReSmp_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_DisableReSmp_s MI_AO_DisableReSmp_t;

struct MI_AO_SetVqeAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_VqeConfig_t stVqeConfig;
};

typedef struct MI_AO_SetVqeAttr_s MI_AO_SetVqeAttr_t;

struct MI_AO_EnableVqe_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_EnableVqe_s MI_AO_EnableVqe_t;

struct MI_AO_DisableVqe_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_DisableVqe_s MI_AO_DisableVqe_t;

struct MI_AO_SetAdecAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_AdecConfig_t stAdecConfig;
};

typedef struct MI_AO_SetAdecAttr_s MI_AO_SetAdecAttr_t;

struct MI_AO_EnableAdec_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_EnableAdec_s MI_AO_EnableAdec_t;

struct MI_AO_DisableAdec_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct MI_AO_DisableAdec_s MI_AO_DisableAdec_t;

enum
{
    E_MI_AO_CMD_SET_PUB_ATTR,
    E_MI_AO_CMD_GET_PUB_ATTR,
    E_MI_AO_CMD_ENABLE,
    E_MI_AO_CMD_DISABLE,
    E_MI_AO_CMD_ENABLE_CHN,
    E_MI_AO_CMD_DISABLE_CHN,
    E_MI_AO_CMD_SEND_FRAME,
    E_MI_AO_CMD_PAUSE_CHN,
    E_MI_AO_CMD_RESUME_CHN,
    E_MI_AO_CMD_CLEAR_CHN_BUF,
    E_MI_AO_CMD_QUERY_CHN_STAT,
    E_MI_AO_CMD_SET_VOLUME,
    E_MI_AO_CMD_GET_VOLUME,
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
    E_MI_AO_CMD_ENABLE_RESMP,
    E_MI_AO_CMD_DISABLE_RESMP,
    E_MI_AO_CMD_SET_VQE_ATTR,
    E_MI_AO_CMD_ENABLE_VQE,
    E_MI_AO_CMD_DISABLE_VQE,
    E_MI_AO_CMD_SET_ADEC_ATTR,
    E_MI_AO_CMD_ENABLE_ADEC,
    E_MI_AO_CMD_DISABLE_ADEC,
    E_MI_AO_CMD_MAX,
};

#endif
