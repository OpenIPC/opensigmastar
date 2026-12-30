#ifndef _AI_IOCTL_H_
#define _AI_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_AI_SetPubAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stAttr;
} MI_AI_SetPubAttr_t;

typedef struct MI_AI_GetPubAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stAttr;
} MI_AI_GetPubAttr_t;

typedef struct MI_AI_EnableChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableChn_t;

typedef struct MI_AI_DisableChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableChn_t;

typedef struct MI_AI_SetChnParam_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_ChnParam_t stChnParam;
} MI_AI_SetChnParam_t;

typedef struct MI_AI_GetChnParam_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_ChnParam_t stChnParam;
} MI_AI_GetChnParam_t;

typedef struct MI_AI_SetVqeVolume_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_S32 s32VolumeDb;
} MI_AI_SetVqeVolume_t;

typedef struct MI_AI_SetExtAecChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_CHN AiAECSndChn;
} MI_AI_SetExtAecChn_t;

typedef struct MI_AI_GetChipDevNum_s
{
    MI_U8 u8ChipDevNum;
} MI_AI_GetChipDevNum_t;

typedef struct MI_AI_MuteChn_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_BOOL bMute;
} MI_AI_MuteChn_t;

typedef struct MI_AI_EnableReSmp_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AUDIO_SampleRate_e eOutSampleRate;
} MI_AI_EnableReSmp_t;

typedef struct MI_AI_DisableReSmp_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableReSmp_t;

typedef struct MI_AI_SetVqeAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AUDIO_DEV AoDevId;
    MI_AI_CHN AoChn;
    MI_AI_VqeConfig_t stVqeConfig;
} MI_AI_SetVqeAttr_t;

typedef struct MI_AI_EnableVqe_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableVqe_t;

typedef struct MI_AI_DisableVqe_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableVqe_t;

typedef struct MI_AI_SetAencAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_AencConfig_t stAencConfig;
} MI_AI_SetAencAttr_t;

typedef struct MI_AI_EnableAenc_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableAenc_t;

typedef struct MI_AI_DisableAenc_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableAenc_t;

typedef struct MI_AI_SetAedAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_AedConfig_t stAedConfig;
} MI_AI_SetAedAttr_t;

typedef struct MI_AI_EnableAed_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableAed_t;

typedef struct MI_AI_DisableAed_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableAed_t;

typedef struct MI_AI_SetSslInitAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_SslInitAttr_t stSslInitAttr;
} MI_AI_SetSslInitAttr_t;

typedef struct MI_AI_SetSslConfigAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_SslConfigAttr_t stSslConfigAttr;
} MI_AI_SetSslConfigAttr_t;

typedef struct MI_AI_EnableSsl_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableSsl_t;

typedef struct MI_AI_DisableSsl_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableSsl_t;

typedef struct MI_AI_SetBfInitAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_BfInitAttr_t stBfInitAttr;
} MI_AI_SetBfInitAttr_t;

typedef struct MI_AI_SetBfConfigAttr_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_AI_BfConfigAttr_t stBfConfigAttr;
    MI_U8 u8Den;
    MI_U8 u8Num;
} MI_AI_SetBfConfigAttr_t;

typedef struct MI_AI_EnableBf_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_EnableBf_t;

typedef struct MI_AI_DisableBf_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
} MI_AI_DisableBf_t;

typedef struct MI_AI_SetBfDoa_s
{
    MI_AUDIO_DEV AiDevId;
    MI_AI_CHN AiChn;
    MI_S32 s32BfDoa;
} MI_AI_SetBfDoa_t;

#define MI_AI_SET_PUB_ATTR        _IOW('i', 0, MI_AI_SetPubAttr_t)
#define MI_AI_GET_PUB_ATTR        _IOWR('i', 1, MI_AI_GetPubAttr_t)
#define MI_AI_ENABLE              _IOW('i', 2, MI_AUDIO_DEV)
#define MI_AI_DISABLE             _IOW('i', 3, MI_AUDIO_DEV)
#define MI_AI_ENABLE_CHN          _IOW('i', 4, MI_AI_EnableChn_t)
#define MI_AI_DISABLE_CHN         _IOW('i', 5, MI_AI_DisableChn_t)
#define MI_AI_SET_CHN_PARAM       _IOW('i', 6, MI_AI_SetChnParam_t)
#define MI_AI_GET_CHN_PARAM       _IOWR('i', 7, MI_AI_GetChnParam_t)
#define MI_AI_CLR_PUB_ATTR        _IOW('i', 8, MI_AUDIO_DEV)
#define MI_AI_SET_VQE_VOLUME      _IOW('i', 9, MI_AI_SetVqeVolume_t)
#define MI_AI_INIT                _IO('i', 10)
#define MI_AI_DE_INIT             _IO('i', 11)
#define MI_AI_SET_EXT_AEC_CHN     _IOW('i', 12, MI_AI_SetExtAecChn_t)
#define MI_AI_GET_DEV_NUM_OF_CHIP _IOWR('i', 13, MI_AI_GetChipDevNum_t)
#define MI_AI_SET_MUTE            _IOW('i', 14, MI_AI_MuteChn_t)
#define MI_AI_ENABLE_RE_SMP       _IOW('i', 15, MI_AI_EnableReSmp_t)
#define MI_AI_DISABLE_RE_SMP      _IOW('i', 16, MI_AI_DisableReSmp_t)
#define MI_AI_SET_VQE_ATTR        _IOW('i', 17, MI_AI_SetVqeAttr_t)
#define MI_AI_ENABLE_VQE          _IOW('i', 18, MI_AI_EnableVqe_t)
#define MI_AI_DISABLE_VQE         _IOW('i', 19, MI_AI_DisableVqe_t)
#define MI_AI_SET_AENC_ATTR       _IOW('i', 20, MI_AI_SetAencAttr_t)
#define MI_AI_ENABLE_AENC         _IOW('i', 21, MI_AI_EnableAenc_t)
#define MI_AI_DISABLE_AENC        _IOW('i', 22, MI_AI_DisableAenc_t)
#define MI_AI_SET_AED_ATTR        _IOW('i', 23, MI_AI_SetAedAttr_t)
#define MI_AI_ENABLE_AED          _IOW('i', 24, MI_AI_EnableAed_t)
#define MI_AI_DISABLE_AED         _IOW('i', 25, MI_AI_DisableAed_t)
#define MI_AI_SET_SSL_INIT_ATTR   _IOW('i', 26, MI_AI_SetSslInitAttr_t)
#define MI_AI_SET_SSL_CONFIG_ATTR _IOW('i', 27, MI_AI_SetSslConfigAttr_t)
#define MI_AI_ENABLE_SSL          _IOW('i', 28, MI_AI_EnableSsl_t)
#define MI_AI_DISABLE_SSL         _IOW('i', 29, MI_AI_DisableSsl_t)
#define MI_AI_SET_BF_INIT_ATTR    _IOW('i', 30, MI_AI_SetBfInitAttr_t)
#define MI_AI_SET_BF_CONFIG_ATTR  _IOW('i', 31, MI_AI_SetBfConfigAttr_t)
#define MI_AI_ENABLE_BF           _IOW('i', 32, MI_AI_EnableBf_t)
#define MI_AI_DISABLE_BF          _IOW('i', 33, MI_AI_DisableBf_t)
#define MI_AI_SET_BF_ANGLE        _IOWR('i', 34, MI_AI_SetBfDoa_t)

#endif
