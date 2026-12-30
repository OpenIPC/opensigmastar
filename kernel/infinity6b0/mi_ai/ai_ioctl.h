#ifndef _AI_IOCTL_H_
#define _AI_IOCTL_H_

#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"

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
    E_MI_AI_CMD_INIT,
    E_MI_AI_CMD_DEINIT,
    E_MI_AI_CMD_SET_EXT_AEC_CHN,
    E_MI_AI_CMD_GET_CHIP_DEV_NUM,
    E_MI_AI_CMD_MUTE_CHN,
    E_MI_AI_CMD_ENABLE_RESMP,
    E_MI_AI_CMD_DISABLE_RESMP,
    E_MI_AI_CMD_SET_VQE_ATTR,
    E_MI_AI_CMD_ENABLE_VQE,
    E_MI_AI_CMD_DISABLE_VQE,
    E_MI_AI_CMD_SET_AENC_ATTR,
    E_MI_AI_CMD_ENABLE_AENC,
    E_MI_AI_CMD_DISABLE_AENC,
    E_MI_AI_CMD_SET_AED_ATTR,
    E_MI_AI_CMD_ENABLE_AED,
    E_MI_AI_CMD_DISABLE_AED,
    E_MI_AI_CMD_SET_SSL_INIT_ATTR,
    E_MI_AI_CMD_SET_SSL_CONFIG_ATTR,
    E_MI_AI_CMD_ENABLE_SSL,
    E_MI_AI_CMD_DISABLE_SSL,
    E_MI_AI_CMD_SET_BF_INIT_ATTR,
    E_MI_AI_CMD_SET_BF_CONFIG_ATTR,
    E_MI_AI_CMD_ENABLE_BF,
    E_MI_AI_CMD_DISABLE_BF,
    E_MI_AI_CMD_SET_BF_DOA,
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

struct MI_AI_EnableReSmp_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AUDIO_SampleRate_e eOutSampleRate;
};

typedef struct MI_AI_EnableReSmp_s MI_AI_EnableReSmp_t;

struct MI_AI_DisableReSmp_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableReSmp_s MI_AI_DisableReSmp_t;

struct MI_AI_SetVqeAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AUDIO_DEV AoDevId;
    MI_AI_CHN AoChn;
    MI_AI_VqeConfig_t stVqeConfig;
};

typedef struct MI_AI_SetVqeAttr_s MI_AI_SetVqeAttr_t;

struct MI_AI_EnableVqe_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableVqe_s MI_AI_EnableVqe_t;

struct MI_AI_DisableVqe_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableVqe_s MI_AI_DisableVqe_t;

struct MI_AI_SetAencAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_AencConfig_t stAencConfig;
};

typedef struct MI_AI_SetAencAttr_s MI_AI_SetAencAttr_t;

struct MI_AI_EnableAenc_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableAenc_s MI_AI_EnableAenc_t;

struct MI_AI_DisableAenc_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableAenc_s MI_AI_DisableAenc_t;

struct MI_AI_SetAedAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_AedConfig_t stAedConfig;
};

typedef struct MI_AI_SetAedAttr_s MI_AI_SetAedAttr_t;

struct MI_AI_EnableAed_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableAed_s MI_AI_EnableAed_t;

struct MI_AI_DisableAed_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableAed_s MI_AI_DisableAed_t;

struct MI_AI_SetSslInitAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_SslInitAttr_t stSslInitAttr;
};

typedef struct MI_AI_SetSslInitAttr_s MI_AI_SetSslInitAttr_t;

struct MI_AI_SetSslConfigAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_SslConfigAttr_t stSslConfigAttr;
};

typedef struct MI_AI_SetSslConfigAttr_s MI_AI_SetSslConfigAttr_t;

struct MI_AI_EnableSsl_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableSsl_s MI_AI_EnableSsl_t;

struct MI_AI_DisableSsl_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableSsl_s MI_AI_DisableSsl_t;

struct MI_AI_SetBfInitAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_BfInitAttr_t stBfInitAttr;
};

typedef struct MI_AI_SetBfInitAttr_s MI_AI_SetBfInitAttr_t;

struct MI_AI_SetBfConfigAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_BfConfigAttr_t stBfConfigAttr;
    MI_U8 u8Den;
    MI_U8 u8Num;
};

typedef struct MI_AI_SetBfConfigAttr_s MI_AI_SetBfConfigAttr_t;

struct MI_AI_EnableBf_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_EnableBf_s MI_AI_EnableBf_t;

struct MI_AI_DisableBf_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
};

typedef struct MI_AI_DisableBf_s MI_AI_DisableBf_t;

struct MI_AI_SetBfDoa_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_S32 s32BfDoa;
};

typedef struct MI_AI_SetBfDoa_s MI_AI_SetBfDoa_t;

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
#define MI_AI_INIT _IO('i', E_MI_AI_CMD_INIT)
#define MI_AI_DEINIT _IO('i', E_MI_AI_CMD_DEINIT)
#define MI_AI_SET_EXT_AEC_CHN _IOW('i', E_MI_AI_CMD_SET_EXT_AEC_CHN, MI_AI_SetExtAecChn_t)
#define MI_AI_GET_CHIP_DEV_NUM _IOWR('i', E_MI_AI_CMD_GET_CHIP_DEV_NUM, MI_AI_GetChipDevNum_t)
#define MI_AI_MUTE_CHN _IOW('i', E_MI_AI_CMD_MUTE_CHN, MI_AI_MuteChn_t)
#define MI_AI_ENABLE_RESMP _IOW('i', E_MI_AI_CMD_ENABLE_RESMP, MI_AI_EnableReSmp_t)
#define MI_AI_DISABLE_RESMP _IOW('i', E_MI_AI_CMD_DISABLE_RESMP, MI_AI_DisableReSmp_t)
#define MI_AI_SET_VQE_ATTR _IOW('i', E_MI_AI_CMD_SET_VQE_ATTR, MI_AI_SetVqeAttr_t)
#define MI_AI_ENABLE_VQE _IOW('i', E_MI_AI_CMD_ENABLE_VQE, MI_AI_EnableVqe_t)
#define MI_AI_DISABLE_VQE _IOW('i', E_MI_AI_CMD_DISABLE_VQE, MI_AI_DisableVqe_t)
#define MI_AI_SET_AENC_ATTR _IOW('i', E_MI_AI_CMD_SET_AENC_ATTR, MI_AI_SetAencAttr_t)
#define MI_AI_ENABLE_AENC _IOW('i', E_MI_AI_CMD_ENABLE_AENC, MI_AI_EnableAenc_t)
#define MI_AI_DISABLE_AENC _IOW('i', E_MI_AI_CMD_DISABLE_AENC, MI_AI_DisableAenc_t)
#define MI_AI_SET_AED_ATTR _IOW('i', E_MI_AI_CMD_SET_AED_ATTR, MI_AI_SetAedAttr_t)
#define MI_AI_ENABLE_AED _IOW('i', E_MI_AI_CMD_ENABLE_AED, MI_AI_EnableAed_t)
#define MI_AI_DISABLE_AED _IOW('i', E_MI_AI_CMD_DISABLE_AED, MI_AI_DisableAed_t)
#define MI_AI_SET_SSL_INIT_ATTR _IOW('i', E_MI_AI_CMD_SET_SSL_INIT_ATTR, MI_AI_SetSslInitAttr_t)
#define MI_AI_SET_SSL_CONFIG_ATTR _IOW('i', E_MI_AI_CMD_SET_SSL_CONFIG_ATTR, MI_AI_SetSslConfigAttr_t)
#define MI_AI_ENABLE_SSL _IOW('i', E_MI_AI_CMD_ENABLE_SSL, MI_AI_EnableSsl_t)
#define MI_AI_DISABLE_SSL _IOW('i', E_MI_AI_CMD_DISABLE_SSL, MI_AI_DisableSsl_t)
#define MI_AI_SET_BF_INIT_ATTR _IOW('i', E_MI_AI_CMD_SET_BF_INIT_ATTR, MI_AI_SetBfInitAttr_t)
#define MI_AI_SET_BF_CONFIG_ATTR _IOW('i', E_MI_AI_CMD_SET_BF_CONFIG_ATTR, MI_AI_SetBfConfigAttr_t)
#define MI_AI_ENABLE_BF _IOW('i', E_MI_AI_CMD_ENABLE_BF, MI_AI_EnableBf_t)
#define MI_AI_DISABLE_BF _IOW('i', E_MI_AI_CMD_DISABLE_BF, MI_AI_DisableBf_t)
#define MI_AI_SET_BF_DOA _IOWR('i', E_MI_AI_CMD_SET_BF_DOA, MI_AI_SetBfDoa_t)

#endif
