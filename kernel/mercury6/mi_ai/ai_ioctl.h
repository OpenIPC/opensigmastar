#ifndef _AI_IOCTL_H_
#define _AI_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"

enum
{
    E_MI_AI_CMD_SET_PUB_ATTR,
    E_MI_AI_CMD_GET_PUB_ATTR,
    E_MI_AI_CMD_ENABLE,
    E_MI_AI_CMD_DISABLE,
    E_MI_AI_CMD_ENABLE_CHN,
    E_MI_AI_CMD_DISABLE_CHN,
    E_MI_AI_CMD_SET_CHN_PARAM,
    E_MI_AI_CMD_GET_CHN_PARAM,
    E_MI_AI_CMD_CLR_PUB_ATTR,
    E_MI_AI_CMD_SET_VQE_VOLUME,
    E_MI_AI_CMD_GET_VQE_VOLUME,
    E_MI_AI_CMD_INIT,
    E_MI_AI_CMD_DEINIT,
    E_MI_AI_CMD_SET_EXT_AEC_CHN,
    E_MI_AI_CMD_GET_CHIP_DEV_NUM,
    E_MI_AI_CMD_MUTE_CHN,
    E_MI_AI_CMD_GET_CHN_MUTE_STATUS,
    E_MI_AI_CMD_GET_CHN_DATA_INFO,
    E_MI_AI_CMD_MAX,
};

struct MI_AI_SetPubAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stAttr;
};

typedef struct MI_AI_SetPubAttr_s MI_AI_SetPubAttr_t;

struct MI_AI_GetPubAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stAttr;
};

typedef struct MI_AI_GetPubAttr_s MI_AI_GetPubAttr_t;

struct MI_AI_EnableChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableChn_s MI_AI_EnableChn_t;

struct MI_AI_DisableChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableChn_s MI_AI_DisableChn_t;

struct MI_AI_SetChnParam_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_ChnParam_t stChnParam;
};

typedef struct MI_AI_SetChnParam_s MI_AI_SetChnParam_t;

struct MI_AI_GetChnParam_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_ChnParam_t stChnParam;
};

typedef struct MI_AI_GetChnParam_s MI_AI_GetChnParam_t;

struct MI_AI_SetVqeVolume_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_S32 s32VolumeDb;
};

typedef struct MI_AI_SetVqeVolume_s MI_AI_SetVqeVolume_t;

struct MI_AI_GetVqeVolume_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_S32 s32VolumeDb;
};

typedef struct MI_AI_GetVqeVolume_s MI_AI_GetVqeVolume_t;

struct MI_AI_SetExtAecChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_CHN AiAECSndChn;
};

typedef struct MI_AI_SetExtAecChn_s MI_AI_SetExtAecChn_t;

struct MI_AI_GetChipDevNum_s
{
    MI_U8 u8ChipDevNum;
};

typedef struct MI_AI_GetChipDevNum_s MI_AI_GetChipDevNum_t;

struct MI_AI_MuteChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_BOOL bMute;
};

typedef struct MI_AI_MuteChn_s MI_AI_MuteChn_t;

struct MI_AI_GetChnMuteStatus_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_BOOL bMute;
};

typedef struct MI_AI_GetChnMuteStatus_s MI_AI_GetChnMuteStatus_t;

struct MI_AI_GetChnDataInfo_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_U32 u32MicDataChnCnt;
    MI_U32 u32SrcDataChnCnt;
};

typedef struct MI_AI_GetChnDataInfo_s MI_AI_GetChnDataInfo_t;

#define MI_AI_SET_PUB_ATTR _IOW('i', E_MI_AI_CMD_SET_PUB_ATTR, MI_AI_SetPubAttr_t)
#define MI_AI_GET_PUB_ATTR _IOWR('i', E_MI_AI_CMD_GET_PUB_ATTR, MI_AI_GetPubAttr_t)
#define MI_AI_ENABLE _IOW('i', E_MI_AI_CMD_ENABLE, MI_AUDIO_DEV)
#define MI_AI_DISABLE _IOW('i', E_MI_AI_CMD_DISABLE, MI_AUDIO_DEV)
#define MI_AI_ENABLE_CHN _IOW('i', E_MI_AI_CMD_ENABLE_CHN, MI_AI_EnableChn_t)
#define MI_AI_DISABLE_CHN _IOW('i', E_MI_AI_CMD_DISABLE_CHN, MI_AI_DisableChn_t)
#define MI_AI_SET_CHN_PARAM _IOW('i', E_MI_AI_CMD_SET_CHN_PARAM, MI_AI_SetChnParam_t)
#define MI_AI_GET_CHN_PARAM _IOWR('i', E_MI_AI_CMD_GET_CHN_PARAM, MI_AI_GetChnParam_t)
#define MI_AI_CLR_PUB_ATTR _IOW('i', E_MI_AI_CMD_CLR_PUB_ATTR, MI_AUDIO_DEV)
#define MI_AI_SET_VQE_VOLUME _IOW('i', E_MI_AI_CMD_SET_VQE_VOLUME, MI_AI_SetVqeVolume_t)
#define MI_AI_GET_VQE_VOLUME _IOWR('i', E_MI_AI_CMD_GET_VQE_VOLUME, MI_AI_GetVqeVolume_t)
#define MI_AI_INIT _IO('i', E_MI_AI_CMD_INIT)
#define MI_AI_DEINIT _IO('i', E_MI_AI_CMD_DEINIT)
#define MI_AI_SET_EXT_AEC_CHN _IOW('i', E_MI_AI_CMD_SET_EXT_AEC_CHN, MI_AI_SetExtAecChn_t)
#define MI_AI_GET_CHIP_DEV_NUM _IOWR('i', E_MI_AI_CMD_GET_CHIP_DEV_NUM, MI_AI_GetChipDevNum_t)
#define MI_AI_MUTE_CHN _IOW('i', E_MI_AI_CMD_MUTE_CHN, MI_AI_MuteChn_t)
#define MI_AI_GET_CHN_MUTE_STATUS _IOWR('i', E_MI_AI_CMD_GET_CHN_MUTE_STATUS, MI_AI_GetChnMuteStatus_t)
#define MI_AI_GET_CHN_DATA_INFO _IOWR('i', E_MI_AI_CMD_GET_CHN_DATA_INFO, MI_AI_GetChnDataInfo_t)

#endif
