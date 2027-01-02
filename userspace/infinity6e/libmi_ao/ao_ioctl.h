#ifndef _AO_IOCTL_H_
#define _AO_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_AO_SetPubAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stPubAttr;
} MI_AO_SetPubAttr_t;

typedef struct MI_AO_GetPubAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stPubAttr;
} MI_AO_GetPubAttr_t;

typedef struct MI_AO_EnableChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_EnableChn_t;

typedef struct MI_AO_DisableChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_DisableChn_t;

typedef struct MI_AO_SendFrame_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AUDIO_Frame_t stData;
    MI_S32 s32MilliSec;
} MI_AO_SendFrame_t;

typedef struct MI_AO_PauseChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_PauseChn_t;

typedef struct MI_AO_ResumeChn_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_ResumeChn_t;

typedef struct MI_AO_ClearChnBuf_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_ClearChnBuf_t;

typedef struct MI_AO_QueryChnStat_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnState_t stStatus;
} MI_AO_QueryChnStat_t;

typedef struct MI_AO_SetVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32VolumeDb;
} MI_AO_SetVolume_t;

typedef struct MI_AO_GetVolume_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32VolumeDb;
} MI_AO_GetVolume_t;

typedef struct MI_AO_SetMute_s
{
    MI_AUDIO_DEV AoDevId;
    MI_BOOL bEnable;
} MI_AO_SetMute_t;

typedef struct MI_AO_GetMute_s
{
    MI_AUDIO_DEV AoDevId;
    MI_BOOL bEnable;
} MI_AO_GetMute_t;

typedef struct MI_AO_QueueStatus_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U64 u64RunTime;
    MI_U64 u64GetTotalSize;
} MI_AO_QueueStatus_t;

typedef struct MI_AO_SetChnParam_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnParam_t stChnParam;
} MI_AO_SetChnParam_t;

typedef struct MI_AO_GetChnParam_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_ChnParam_t stChnParam;
} MI_AO_GetChnParam_t;

typedef struct MI_AO_SetSrcGain_s
{
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32VolumeDb;
} MI_AO_SetSrcGain_t;

typedef struct MI_AO_GetChipDevNum_s
{
    MI_U8 u8ChipDevNum;
} MI_AO_GetChipDevNum_t;

typedef struct MI_AO_EnableReSmp_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AUDIO_SampleRate_e eInSampleRate;
} MI_AO_EnableReSmp_t;

typedef struct MI_AO_DisableReSmp_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_DisableReSmp_t;

typedef struct MI_AO_SetVqeAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_VqeConfig_t stVqeConfig;
} MI_AO_SetVqeAttr_t;

typedef struct MI_AO_EnableVqe_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_EnableVqe_t;

typedef struct MI_AO_DisableVqe_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_DisableVqe_t;

typedef struct MI_AO_SetAdecAttr_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    MI_AO_AdecConfig_t stAdecConfig;
} MI_AO_SetAdecAttr_t;

typedef struct MI_AO_EnableAdec_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_EnableAdec_t;

typedef struct MI_AO_DisableAdec_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} MI_AO_DisableAdec_t;

#define MI_AO_SET_PUB_ATTR           _IOW('i', 0, MI_AO_SetPubAttr_t)
#define MI_AO_GET_PUB_ATTR           _IOWR('i', 1, MI_AO_GetPubAttr_t)
#define MI_AO_ENABLE                 _IOW('i', 2, MI_AUDIO_DEV)
#define MI_AO_DISABLE                _IOW('i', 3, MI_AUDIO_DEV)
#define MI_AO_ENABLE_CHN             _IOW('i', 4, MI_AO_EnableChn_t)
#define MI_AO_DISABLE_CHN            _IOW('i', 5, MI_AO_DisableChn_t)
#define MI_AO_SEND_TO_CHN_INPUT_PORT _IOW('i', 6, MI_AO_SendFrame_t)
#define MI_AO_PAUSE_CHN              _IOW('i', 7, MI_AO_PauseChn_t)
#define MI_AO_RESUME_CHN             _IOW('i', 8, MI_AO_ResumeChn_t)
#define MI_AO_CLEAR_CHN_BUF          _IOW('i', 9, MI_AO_ClearChnBuf_t)
#define MI_AO_QUERY_CHN_STAT         _IOWR('i', 10, MI_AO_QueryChnStat_t)
#define MI_AO_SET_VOLUME             _IOW('i', 11, MI_AO_SetVolume_t)
#define MI_AO_GET_VOLUME             _IOWR('i', 12, MI_AO_GetVolume_t)
#define MI_AO_SET_MUTE               _IOW('i', 13, MI_AO_SetMute_t)
#define MI_AO_GET_MUTE               _IOWR('i', 14, MI_AO_GetMute_t)
#define MI_AO_CLR_PUB_ATTR           _IOW('i', 15, MI_AUDIO_DEV)
#define MI_AO_QUEUE_STATUS           _IOW('i', 16, MI_AO_QueueStatus_t)
#define MI_AO_INIT                   _IO('i', 20)
#define MI_AO_DE_INIT                _IO('i', 21)
#define MI_AO_SET_CHN_PARAM          _IOW('i', 22, MI_AO_SetChnParam_t)
#define MI_AO_GET_CHN_PARAM          _IOWR('i', 23, MI_AO_GetChnParam_t)
#define MI_AO_SET_SRC_GAIN           _IOW('i', 24, MI_AO_SetSrcGain_t)
#define MI_AO_GET_DEV_NUM_OF_CHIP    _IOWR('i', 25, MI_AO_GetChipDevNum_t)
#define MI_AO_ENABLE_RE_SMP          _IOW('i', 26, MI_AO_EnableReSmp_t)
#define MI_AO_DISABLE_RE_SMP         _IOW('i', 27, MI_AO_DisableReSmp_t)
#define MI_AO_SET_VQE_ATTR           _IOW('i', 28, MI_AO_SetVqeAttr_t)
#define MI_AO_ENABLE_VQE             _IOW('i', 29, MI_AO_EnableVqe_t)
#define MI_AO_DISABLE_VQE            _IOW('i', 30, MI_AO_DisableVqe_t)
#define MI_AO_SET_ADEC_ATTR          _IOW('i', 31, MI_AO_SetAdecAttr_t)
#define MI_AO_ENABLE_ADEC            _IOW('i', 32, MI_AO_EnableAdec_t)
#define MI_AO_DISABLE_ADEC           _IOW('i', 33, MI_AO_DisableAdec_t)

#endif
