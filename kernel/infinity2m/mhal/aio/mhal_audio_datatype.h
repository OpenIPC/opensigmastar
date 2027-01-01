#ifndef _CHIP_COMMON_AIO_DRV_PUB_MHAL_AUDIO_DATATYPE_H_
#define _CHIP_COMMON_AIO_DRV_PUB_MHAL_AUDIO_DATATYPE_H_


typedef unsigned char MS_U8;
typedef unsigned short MS_U16;
typedef unsigned int MS_U32;
typedef unsigned long long MS_U64;
typedef signed char MS_S8;
typedef short MS_S16;
typedef int MS_S32;
typedef MS_U64 MS_PHYADDR;
typedef unsigned char MS_BOOL;
typedef void VOID;
typedef MS_U16 MHAL_AUDIO_DEV;

typedef MHAL_AUDIO_DEV MHAL_AUDIO_AiDev_e;

typedef MHAL_AUDIO_DEV MHAL_AUDIO_AoDev_e;

typedef enum
{
    E_MHAL_AUDIO_GAIN_FADING_0, // off
    E_MHAL_AUDIO_GAIN_FADING_1, // 1 sample for a step of the gain
    E_MHAL_AUDIO_GAIN_FADING_2, // 2 samples
    E_MHAL_AUDIO_GAIN_FADING_3, // 4 samples
    E_MHAL_AUDIO_GAIN_FADING_4, // 8 samples
    E_MHAL_AUDIO_GAIN_FADING_5, // 16 samples
    E_MHAL_AUDIO_GAIN_FADING_6, // 32 samples
    E_MHAL_AUDIO_GAIN_FADING_7, // 64 samples
    E_MHAL_AUDIO_GAIN_FADING_NUM,
} MHAL_AUDIO_GainFading_e;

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
} MHAL_AUDIO_Rate_e;

typedef enum
{
    E_MHAL_AUDIO_BITWIDTH_16 = 0,
    E_MHAL_AUDIO_BITWIDTH_32 = 1,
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
    E_MHAL_AUDIO_MCK_24_576M = 4,
    E_MHAL_AUDIO_MCK_24M = 5,
    E_MHAL_AUDIO_MCK_48M = 6,
} MHAL_AUDIO_I2sMck_e;

typedef enum
{
    E_MHAL_AUDIO_4WIRE_OFF = 0,
    E_MHAL_AUDIO_4WIRE_ON = 1,
} MHAL_AUDIO_I2s4WireMode_e;

struct MHAL_AUDIO_I2sCfg_s
{
    MHAL_AUDIO_I2sMode_e eMode;
    MHAL_AUDIO_BitWidth_e eWidth;
    MHAL_AUDIO_I2sFmt_e eFmt;
    MHAL_AUDIO_Rate_e eRate;
    MHAL_AUDIO_I2sMck_e eMck;
    MHAL_AUDIO_I2s4WireMode_e e4WireMode;
    MS_U16 u16Channels;
};

typedef struct MHAL_AUDIO_I2sCfg_s MHAL_AUDIO_I2sCfg_t;

struct MHAL_AUDIO_PcmCfg_s
{
    MHAL_AUDIO_Rate_e eRate;
    MHAL_AUDIO_BitWidth_e eWidth;
    MS_U16 u16Channels;
    MS_BOOL bInterleaved;
    MS_U8 *pu8DmaArea;
    MS_PHYADDR phyDmaAddr;
    MS_U32 u32BufferSize;
    MS_U32 u32PeriodSize;
    MS_U32 u32StartThres;
};

typedef struct MHAL_AUDIO_PcmCfg_s MHAL_AUDIO_PcmCfg_t;

struct MHAL_AUDIO_SineGenCfg_t
{
    MS_BOOL bEnable;
    MS_U8 u8Freq;
    MS_U8 u8Gain;
};

typedef struct MHAL_AUDIO_SineGenCfg_t MHAL_AUDIO_SineGenCfg_t;

#endif
