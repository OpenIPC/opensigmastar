#ifndef _MHAL_AUDIO_DATATYPE_H_
#define _MHAL_AUDIO_DATATYPE_H_

typedef struct MHAL_AUDIO_I2sCfg_s MHAL_AUDIO_I2sCfg_t;
typedef struct MHAL_AUDIO_MixerCfg_s MHAL_AUDIO_MixerCfg_t;
typedef struct MHAL_AUDIO_PcmCfg_s MHAL_AUDIO_PcmCfg_t;

#include "mhal_audio_common.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MHAL_AUDIO_RATE_8K = 8000,
    E_MHAL_AUDIO_RATE_11K = 11000,
    E_MHAL_AUDIO_RATE_12K = 12000,
    E_MHAL_AUDIO_RATE_16K = 16000,
    E_MHAL_AUDIO_RATE_22K = 22000,
    E_MHAL_AUDIO_RATE_24K = 24000,
    E_MHAL_AUDIO_RATE_32K = 32000,
    E_MHAL_AUDIO_RATE_44K = 44000,
    E_MHAL_AUDIO_RATE_48K = 48000,
    E_MHAL_AUDIO_RATE_96K = 96000,
    E_MHAL_AUDIO_RATE_192K = 192000,
} MHAL_AUDIO_Rate_e;

typedef enum
{
    E_MHAL_AUDIO_BITWIDTH_16 = 0,
    E_MHAL_AUDIO_BITWIDTH_24 = 1,
    E_MHAL_AUDIO_BITWIDTH_32 = 2,
} MHAL_AUDIO_BitWidth_e;

typedef enum
{
    E_MHAL_AUDIO_I2S_FMT_I2S = 0,
    E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY = 1,
} MHAL_AUDIO_I2sFmt_e;

typedef enum
{
    E_MHAL_AUDIO_MODE_I2S_MASTER = 0,
    E_MHAL_AUDIO_MODE_I2S_SLAVE = 1,
    E_MHAL_AUDIO_MODE_TDM_MASTER = 2,
    E_MHAL_AUDIO_MODE_TDM_SLAVE = 3,
} MHAL_AUDIO_I2sMode_e;

typedef enum
{
    E_MHAL_AUDIO_MCK_NULL = 0,
    E_MHAL_AUDIO_MCK_12_288M = 1,
    E_MHAL_AUDIO_MCK_16_384M = 2,
    E_MHAL_AUDIO_MCK_18_432M = 3,
    E_MHAL_AUDIO_MCK_22_5792M = 4,
    E_MHAL_AUDIO_MCK_24_576M = 5,
    E_MHAL_AUDIO_MCK_32_768M = 6,
    E_MHAL_AUDIO_MCK_36_864M = 7,
    E_MHAL_AUDIO_MCK_49_152M = 8,
    E_MHAL_AUDIO_MCK_76_8M = 9,
    E_MHAL_AUDIO_MCK_24M = 10,
    E_MHAL_AUDIO_MCK_48M = 11,
} MHAL_AUDIO_I2sMck_e;

typedef enum
{
    E_MHAL_AUDIO_4WIRE_OFF = 0,
    E_MHAL_AUDIO_4WIRE_ON = 1,
} MHAL_AUDIO_I2s4WireMode_e;

typedef enum
{
    E_MHAL_AUDIO_GAIN_FADING_0 = 0,
    E_MHAL_AUDIO_GAIN_FADING_1 = 1,
    E_MHAL_AUDIO_GAIN_FADING_2 = 2,
    E_MHAL_AUDIO_GAIN_FADING_3 = 3,
    E_MHAL_AUDIO_GAIN_FADING_4 = 4,
    E_MHAL_AUDIO_GAIN_FADING_5 = 5,
    E_MHAL_AUDIO_GAIN_FADING_6 = 6,
    E_MHAL_AUDIO_GAIN_FADING_7 = 7,
    E_MHAL_AUDIO_GAIN_FADING_NUM = 8,
} MHAL_AUDIO_GainFading_e;

typedef enum
{
    E_MHAL_AUDIO_INT_CALLBACK_TYPE_NONE = 0,
    E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE = 1,
    E_MHAL_AUDIO_INT_CALLBACK_AO_XRUN = 2,
    E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN = 3,
} MHAL_AUDIO_IntCallBackType_e;

struct MHAL_AUDIO_I2sCfg_s
{
    MHAL_AUDIO_I2sMode_e enMode;
    MHAL_AUDIO_BitWidth_e enWidth;
    MHAL_AUDIO_I2sFmt_e enFmt;
    MHAL_AUDIO_Rate_e enRate;
    MHAL_AUDIO_I2sMck_e enMck;
    MHAL_AUDIO_I2s4WireMode_e en4WireMode;
    MI_U16 u16Channels;
    MI_BOOL bDetailNeed;
    MI_BOOL bWsFmt;
    MI_BOOL bWsInv;
    MI_U8 nWsWidth;
    MI_BOOL bBckInv;
    MI_U8 nShortFF;
};

typedef struct MHAL_AUDIO_I2sCfg_s MHAL_AUDIO_I2sCfg_t;

struct MHAL_AUDIO_PcmCfg_s
{
    MHAL_AUDIO_Rate_e enRate;
    MHAL_AUDIO_BitWidth_e enWidth;
    MI_U16 u16Channels;
    MI_BOOL bInterleaved;
    void *pu8DmaArea;
    MI_PHY phyDmaAddr;
    MI_U32 u32BufferSize;
    MI_U32 u32PeriodSize;
    MI_BOOL u8IsOnlyEvenCh;
    MHAL_AO_ChMode_e enChMode;
    MHAL_AUDIO_Rate_e enMixerRate;
};

typedef struct MHAL_AUDIO_PcmCfg_s MHAL_AUDIO_PcmCfg_t;

struct MHAL_AUDIO_MixerCfg_s
{
    MHAL_AUDIO_Rate_e enMixerRate;
};

typedef struct MHAL_AUDIO_MixerCfg_s MHAL_AUDIO_MixerCfg_t;

typedef struct
{
    MHAL_AUDIO_IntCallBackType_e enType;
    void (*pFunc)(void *);
    void *pParam;
} MHAL_AUDIO_IntCallBackConfig_t;

typedef struct
{
    MI_U32 u32DmaId;
    MI_U32 u32BufferSize;
    MI_U32 u32ReadPos;
    MI_U32 u32WritePos;
    MI_U32 u32LevelCnt;
    MI_U32 u32LocalFifoCnt;
    MI_U32 u32XrunIrqCnt;
    MI_U32 u32PeriodIrqCnt;
    MI_BOOL bIsActive;
} MHAL_AUDIO_DebugDmaConfig_t;

typedef struct
{
    MHAL_AUDIO_Rate_e enRate;
    MI_BOOL bBckInv;
    MI_BOOL bWckInv;
    MI_U64 u64MclkRate;
    MI_U32 u32SwapMode;
    MI_U32 u32AlignMode;
    MI_U32 u32WireMode;
    MI_BOOL bPgm;
    MI_U32 u32Width;
    MI_BOOL bMsMode;
    MI_U32 bShortFF;
    MI_U32 bChannel;
    MI_U8 u8I2sId;
    MI_BOOL bIsI2sRx;
    MI_BOOL bIsActive;
} MHAL_AUDIO_DebugI2sConfig_t;

typedef struct
{
    MI_U64 u64AupllRate;
    MI_U64 u64BachpllRate;
} MHAL_AUDIO_DebugClkConfig_t;

typedef struct
{
    MI_BOOL bKeepDacOn;
    MI_BOOL bKeepAdcOn;
    MI_U64 u64DmicBck;
    MI_U32 u32Amic0Hpf;
    MI_U32 u32Amic1Hpf;
    MI_U32 u32DmicHpf;
} MHAL_AUDIO_DebugDtsConfig_t;

typedef struct
{
    MI_U32 u32DmaId;
    MI_U32 u32Ai;
    MI_BOOL lsLeft;
    MI_S32 nMixId;
    MI_S32 nMuxId;
    MI_BOOL nSrcUse;
    MI_S32 nMixFrom;
    MI_S32 nMixTo;
} MHAL_AUDIO_DebugSrcConfig_t;

typedef struct
{
    MI_U32 u32DebugLevel;
} MHAL_AUDIO_DebugLevelConfig_t;

typedef struct
{
    MHAL_AUDIO_DebugDmaConfig_t stDmaConfig;
    MHAL_AUDIO_DebugI2sConfig_t stI2sConfig;
    MHAL_AUDIO_DebugClkConfig_t stClkConfig;
    MHAL_AUDIO_DebugDtsConfig_t stDtsConfig;
    MHAL_AUDIO_DebugSrcConfig_t stSrcConfig;
    MHAL_AUDIO_DebugLevelConfig_t stLevelConfig;
} MHAL_AUDIO_DebugMsg_t;

#endif
