#ifndef _MI_AIO_DEP_DATATYPE_H_
#define _MI_AIO_DEP_DATATYPE_H_

#include "mi_sys_datatype.h"

#define MI_AUDIO_MAX_CHN_NUM (16)

typedef enum
{
    E_MI_AUDIO_ALGORITHM_MODE_DEFAULT,
    E_MI_AUDIO_ALGORITHM_MODE_USER,
    E_MI_AUDIO_ALGORITHM_MODE_MUSIC,
    E_MI_AUDIO_ALGORITHM_MODE_INVALID,
} MI_AUDIO_AlgorithmMode_e;

typedef enum
{
    E_MI_AUDIO_SAMPLE_RATE_8000 = 8000,
    E_MI_AUDIO_SAMPLE_RATE_11025 = 11025,
    E_MI_AUDIO_SAMPLE_RATE_12000 = 12000,
    E_MI_AUDIO_SAMPLE_RATE_16000 = 16000,
    E_MI_AUDIO_SAMPLE_RATE_22050 = 22050,
    E_MI_AUDIO_SAMPLE_RATE_24000 = 24000,
    E_MI_AUDIO_SAMPLE_RATE_32000 = 32000,
    E_MI_AUDIO_SAMPLE_RATE_44100 = 44100,
    E_MI_AUDIO_SAMPLE_RATE_48000 = 48000,
    E_MI_AUDIO_SAMPLE_RATE_96000 = 96000,
    E_MI_AUDIO_SAMPLE_RATE_INVALID,
} MI_AUDIO_SampleRate_e;

typedef enum
{
    E_MI_AUDIO_BIT_WIDTH_16,
    E_MI_AUDIO_BIT_WIDTH_24,
    E_MI_AUDIO_BIT_WIDTH_32,
    E_MI_AUDIO_BIT_WIDTH_MAX,
} MI_AUDIO_BitWidth_e;

typedef enum
{
    E_MI_AUDIO_MODE_I2S_MASTER,
    E_MI_AUDIO_MODE_I2S_SLAVE,
    E_MI_AUDIO_MODE_TDM_MASTER,
    E_MI_AUDIO_MODE_TDM_SLAVE,
    E_MI_AUDIO_MODE_MAX,
} MI_AUDIO_Mode_e;

typedef enum
{
    E_MI_AUDIO_SOUND_MODE_MONO,
    E_MI_AUDIO_SOUND_MODE_STEREO,
    E_MI_AUDIO_SOUND_MODE_QUEUE,
    E_MI_AUDIO_SOUND_MODE_MAX,
} MI_AUDIO_SoundMode_e;

typedef enum
{
    E_MI_AUDIO_HPF_FREQ_80 = 80,
    E_MI_AUDIO_HPF_FREQ_120 = 120,
    E_MI_AUDIO_HPF_FREQ_150 = 150,
    E_MI_AUDIO_HPF_FREQ_INVALID,
} MI_AUDIO_HpfFreq_e;

typedef enum
{
    E_MI_AUDIO_NR_SPEED_LOW,
    E_MI_AUDIO_NR_SPEED_MID,
    E_MI_AUDIO_NR_SPEED_HIGH,
} MI_AUDIO_NrSpeed_e;

typedef enum
{
    E_MI_AUDIO_I2S_FMT_I2S_MSB,
    E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB,
} MI_AUDIO_I2sFmt_e;

typedef enum
{
    E_MI_AUDIO_I2S_MCLK_0,
    E_MI_AUDIO_I2S_MCLK_12_288M,
    E_MI_AUDIO_I2S_MCLK_16_384M,
    E_MI_AUDIO_I2S_MCLK_18_432M,
    E_MI_AUDIO_I2S_MCLK_24_576M,
    E_MI_AUDIO_I2S_MCLK_24M,
    E_MI_AUDIO_I2S_MCLK_48M,
} MI_AUDIO_I2sMclk_e;

typedef struct MI_AUDIO_I2sConfig_s
{
    MI_AUDIO_I2sFmt_e eFmt;
    MI_AUDIO_I2sMclk_e eMclk;
    MI_BOOL bSyncClock;
    MI_U32 u32TdmSlots;
    MI_AUDIO_BitWidth_e eI2sBitWidth;
} MI_AUDIO_I2sConfig_t;

typedef struct MI_AUDIO_Attr_s
{
    MI_AUDIO_SampleRate_e eSamplerate;
    MI_AUDIO_BitWidth_e eBitwidth;
    MI_AUDIO_Mode_e eWorkmode;
    MI_AUDIO_SoundMode_e eSoundmode;
    MI_U32 u32FrmNum;
    MI_U32 u32PtNumPerFrm;
    MI_U32 u32CodecChnCnt;
    MI_U32 u32ChnCnt;
    union
    {
        MI_AUDIO_I2sConfig_t stI2sConfig;
    } WorkModeSetting;
} MI_AUDIO_Attr_t;

typedef struct MI_AUDIO_Frame_s
{
    MI_AUDIO_BitWidth_e eBitwidth;
    MI_AUDIO_SoundMode_e eSoundmode;
    void *apVirAddr[MI_AUDIO_MAX_CHN_NUM];
    MI_U64 u64TimeStamp;
    MI_U32 u32Seq;
    MI_U32 u32Len;
    MI_U32 au32PoolId[2];
    void *apSrcPcmVirAddr[MI_AUDIO_MAX_CHN_NUM];
    MI_U32 u32SrcPcmLen;
} MI_AUDIO_Frame_t;

typedef struct MI_AUDIO_AecFrame_s
{
    MI_AUDIO_Frame_t stRefFrame;
    MI_BOOL bValid;
} MI_AUDIO_AecFrame_t;

typedef struct MI_AUDIO_SaveFileInfo_s
{
    MI_BOOL bCfg;
    MI_U8 szFilePath[256];
    MI_U32 u32FileSize;
} MI_AUDIO_SaveFileInfo_t;

typedef struct MI_AUDIO_HpfConfig_s
{
    MI_AUDIO_AlgorithmMode_e eMode;
    MI_AUDIO_HpfFreq_e eHpfFreq;
} MI_AUDIO_HpfConfig_t;

typedef struct MI_AUDIO_AnrConfig_s
{
    MI_AUDIO_AlgorithmMode_e eMode;
    MI_U32 u32NrIntensity;
    MI_U32 u32NrSmoothLevel;
    MI_AUDIO_NrSpeed_e eNrSpeed;
} MI_AUDIO_AnrConfig_t;

typedef struct AgcGainInfo_s
{
    MI_S32 s32GainMax;
    MI_S32 s32GainMin;
    MI_S32 s32GainInit;
} AgcGainInfo_t;

typedef struct MI_AUDIO_AgcConfig_s
{
    MI_AUDIO_AlgorithmMode_e eMode;
    AgcGainInfo_t stAgcGainInfo;
    MI_U32 u32DropGainMax;
    MI_U32 u32AttackTime;
    MI_U32 u32ReleaseTime;
    MI_S16 s16Compression_ratio_input[5];
    MI_S16 s16Compression_ratio_output[5];
    MI_S32 s32TargetLevelDb;
    MI_S32 s32NoiseGateDb;
    MI_U32 u32NoiseGateAttenuationDb;
} MI_AUDIO_AgcConfig_t;

typedef struct MI_AUDIO_EqConfig_s
{
    MI_AUDIO_AlgorithmMode_e eMode;
    MI_S16 s16EqGainDb[129];
} MI_AUDIO_EqConfig_t;

typedef enum
{
    E_MI_AUDIO_G726_MODE_16,
    E_MI_AUDIO_G726_MODE_24,
    E_MI_AUDIO_G726_MODE_32,
    E_MI_AUDIO_G726_MODE_40,
    E_MI_AUDIO_G726_MODE_INVALID,
} MI_AUDIO_G726Mode_e;

#endif
