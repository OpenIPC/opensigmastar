#ifndef __MI_AUDIO_TYPE_H__
#define __MI_AUDIO_TYPE_H__

#include "mi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef S32 AUDIO_DEV;
typedef S32 AIO_CHN;
typedef S32 AENC_CHN;
typedef S32 ADEC_CHN;

typedef enum _AudioSampleRate_e
{
    AUDIO_SAMPLE_RATE_8000 = 8000,
    AUDIO_SAMPLE_RATE_12000 = 12000,
    AUDIO_SAMPLE_RATE_11025 = 11025,
    AUDIO_SAMPLE_RATE_16000 = 16000,
    AUDIO_SAMPLE_RATE_22050 = 22050,
    AUDIO_SAMPLE_RATE_24000 = 24000,
    AUDIO_SAMPLE_RATE_32000 = 32000,
    AUDIO_SAMPLE_RATE_44100 = 44100,
    AUDIO_SAMPLE_RATE_48000 = 48000,
    AUDIO_SAMPLE_RATE_NUM,
} AudioSampleRate_e;

typedef enum _AudioSoundMode_e
{
    AUDIO_SOUND_MODE_MONO = 0,
    AUDIO_SOUND_MODE_STEREO,
    AUDIO_SOUND_MODE_NUM
} AudioSoundMode_e;

typedef enum _AudioBitWidth_e
{
    AUDIO_BITWIDTH_4 = 4,
    AUDIO_BITWIDTH_8 = 8,
    AUDIO_BITWIDTH_16 = 16,
    AUDIO_BITWIDTH_24 = 24,
    AUDIO_BITWIDTH_NUM,
} AudioBitWidth_e;

typedef enum
{
    G726Mode_Unused = 0,
    G726Mode_16,
    G726Mode_24,
    G726Mode_32,
    G726Mode_40,
} Mode_e;

typedef enum _AMRBANDMODE
{
    AMRBandModeUnused = 0,
    AMRBandModeNB0,
    AMRBandModeNB1,
    AMRBandModeNB2,
    AMRBandModeNB3,
    AMRBandModeNB4,
    AMRBandModeNB5,
    AMRBandModeNB6,
    AMRBandModeNB7,
    AMRBandModeWB0,
    AMRBandModeWB1,
    AMRBandModeWB2,
    AMRBandModeWB3,
    AMRBandModeWB4,
    AMRBandModeWB5,
    AMRBandModeWB6,
    AMRBandModeWB7,
    AMRBandModeWB8,
    AMRBandModeKhronosExtensions = 0x6F000000,
    AMRBandModeVendorStartUnused = 0x7F000000,
    AMRBandModeMax = 0x7FFFFFFF
} AMRBandMode_e;

typedef struct _AudioFade_t
{
    BOOL fade;
} AudioFade_t;

typedef struct _AudioMute_t
{
    BOOL mute;
} AudioMute_t;

typedef struct _AudioFrame_t
{
    U8 *bufAddr;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
    U64 timeStamp;
    U32 seq;
    U32 bufLen;
    void *privateData;
} AudioFrame_t;

typedef struct _AudioStream_t
{
    U8 *stream;
    U32 phyAddr;
    U32 len;
    U64 timeStamp;
    U32 seq;
} AudioStream_t;

typedef enum
{
    CHANNEL_LF,
    CHANNEL_RF,
    CHANNEL_MAX
} ChannelType_e;

typedef struct _AudioAttr_t
{
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
    U32 bufferLen;
    ChannelType_e sndmode;
    BOOL abstimemode;
} AioDevAttr_t;

typedef struct _AioAttr_t
{
    Chn_t chn;
    ChannelMode_e mode;
    BOOL bEnable;
} AioChnAttr_t;

typedef void (*pfnAdecStreamDoneCB)(void *pParam);
typedef struct _AdecCallback
{
    pfnAdecStreamDoneCB pCBFunc;
    void *pParam;
} AdecCallback_t;

typedef enum _MediaType_e
{
    MT_PCM = 0,
    MT_G711A,
    MT_G711U,
    MT_G711,
    MT_AMR,
    MT_AAC,
    MT_G726,
    MT_MP3,
    MT_OGG,
    MT_ADPCM,
    MT_OPUS,
    MT_NUM
} MediaType_e;

typedef enum _AUDIO_WNRTYPE
{
    AUDIO_WNROff = 0,
    AUDIO_WNRNormal,
    AUDIO_WNRPlusNF,
} WNRType_e;

typedef struct _AGC_CONFIG_T
{
    S16 AgcGain;
} AGC_CONFIG;

typedef struct _WNR_CONFIG_T
{
    WNRType_e WnrType;
} WNR_CONFIG;

typedef struct _ANR_CONFIG_T
{
    U16 nLevel;
} ANR_CONFIG;

typedef struct _EQ_CONFIG_T
{
    S16 nEqTable[257];
} EQ_CONFIG;
typedef struct AI_VQE_CONFIG_T
{
    AGC_CONFIG AgcCfg;
    WNR_CONFIG WnrCfg;
    ANR_CONFIG AnrCfg;
    EQ_CONFIG EqCfg;
} AI_VQE_CONFIG;

typedef struct AI_ADCCONFIG_T
{
    U16 nMode;
    S16 nGain;
    S16 nPreGain;
} AiAdcConfig_t;

typedef struct _AencAttr_t
{
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
} AencAttr_t;

typedef struct _G726Attr_t
{
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
    Mode_e mode;
} G726Attr_t;

typedef struct _AMRAttr_t
{
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
    AMRBandMode_e mode;
} AMRAttr_t;

typedef enum _AUDIO_OPUSFRAMEDUR
{
    AUDIO_OPUSFrameDur2_5_MS = 0,
    AUDIO_OPUSFrameDur5_MS,
    AUDIO_OPUSFrameDur10_MS,
    AUDIO_OPUSFrameDur20_MS,
    AUDIO_OPUSFrameDur40_MS,
    AUDIO_OPUSFrameDur60_MS,
    AUDIO_OPUSFrameDurMax = 0x7FFFFFFF
} Audio_OpusframeDur;

typedef enum _AUDIO_OPUSVBRTYPE
{
    AUDIO_OPUSVbrOff = 0,
    AUDIO_OPUSVbrOn,
    AUDIO_OPUSVbrConstrained,
    AUDIO_OPUSVbrMax = 0x7FFFFFFF
} Audio_OpusVbrtype;

typedef struct _OPUSAttr_t
{
    AudioSampleRate_e SampleRate;
    AudioBitWidth_e bitWidth;
    AudioSoundMode_e soundMode;
    U32 nBitRate;
    Audio_OpusframeDur eFrameDuration;
    Audio_OpusVbrtype eVbrType;
} OPUSAttr_t;

typedef struct _AencDevChnAttr_t
{
    MediaType_e type;
    union
{
        AencAttr_t g711cfg;
        AencAttr_t AACcfg;
        AencAttr_t adpcmcfg;
        G726Attr_t g726cfg;
        AMRAttr_t amrcfg;
        OPUSAttr_t opuscfg;
    } CodecType;
    U32 oneframemode;
} AencDevAttr_t;

typedef struct _AencChnAttr_t
{
    AencDevAttr_t aencdevattr;
    Chn_t chn;
    ChannelMode_e mode;
    BOOL bEnable;
} AencChnAttr_t;

typedef struct _AdecChnAttr_t
{
    AencDevAttr_t adecdevattr;
    Chn_t chn;
    ChannelMode_e mode;
    BOOL bEnable;
} AdecChnAttr_t;

#ifdef __cplusplus
}
#endif

#endif
