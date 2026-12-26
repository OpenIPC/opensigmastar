#ifndef _IMPL_COMMON_HAL_COMMON_MHAL_EARLYINIT_PARA_H_
#define _IMPL_COMMON_HAL_COMMON_MHAL_EARLYINIT_PARA_H_


typedef struct
{
    short unsigned int u16SnrEarlyFps;
    short unsigned int u16SnrEarlyFlicker;
    long unsigned int u32SnrEarlyShutter;
    long unsigned int u32SnrEarlyGainX1024;
    long unsigned int u32SnrEarlyDGain;
    long unsigned int u32SnrEarlyShutterShort;
    long unsigned int u32SnrEarlyGainX1024Short;
    long unsigned int u32SnrEarlyDGainShort;
    short unsigned int u16SnrEarlyAwbRGain;
    short unsigned int u16SnrEarlyAwbGGain;
    short unsigned int u16SnrEarlyAwbBGain;
    long unsigned int u32SnrEarlyShutterMedium;
    long unsigned int u32SnrEarlyGainX1024Medium;
    long unsigned int u32SnrEarlyDGainMedium;
} __attribute__((packed, aligned(2))) MasterEarlyInitParam_t;

typedef struct
{
    short unsigned int u16SnrEarlyFps;
    short unsigned int u16SnrEarlyFlicker;
    long unsigned int u32SnrEarlyShutter;
    long unsigned int u32SnrEarlyGainX1024;
    long unsigned int u32SnrEarlyDGain;
    long unsigned int u32DeBugLevel_AWB_PERIOD;
    long unsigned int u32DeBugLevel_AeEarlyStageCnt;
    short unsigned int u16SnrEarlyAwbRGain;
    short unsigned int u16SnrEarlyAwbGGain;
    short unsigned int u16SnrEarlyAwbBGain;
} __attribute__((packed, aligned(2))) CusEarlyInitParam_t;

typedef struct
{
    long unsigned int u32Revision;
    long unsigned int u32Size;
    union
    {
        MasterEarlyInitParam_t tMasSnrEarlyInitParam;
        CusEarlyInitParam_t tCusSnrEarlyInitParam;
        unsigned char u8Data[64];
    } u;
} IspSensorEarlyInitParam_t;

#endif
