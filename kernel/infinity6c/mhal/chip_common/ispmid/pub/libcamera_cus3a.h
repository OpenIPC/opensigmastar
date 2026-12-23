#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_CUS3A_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_CUS3A_H_

#include "../../common/mhal_common.h"

typedef struct
{
    MS_BOOL bAE;
    MS_BOOL bAWB;
    MS_BOOL bAF;
} Cus3AEnable_t;

typedef struct
{
    MS_BOOL bInject3A;
} CusInject3AEnable_t;

typedef struct
{
    MS_U32 Size;
    char sensor_id[32];
    MS_U32 shutter;
    MS_U32 shutter_step;
    MS_U32 shutter_min;
    MS_U32 shutter_max;
    MS_U32 sensor_gain;
    MS_U32 sensor_gain_min;
    MS_U32 sensor_gain_max;
    MS_U32 isp_gain;
    MS_U32 isp_gain_max;
    MS_U32 FNx10;
    MS_U32 fps;
    MS_U32 shutterHDRShort_step;
    MS_U32 shutterHDRShort_min;
    MS_U32 shutterHDRShort_max;
    MS_U32 sensor_gainHDRShort_min;
    MS_U32 sensor_gainHDRShort_max;
    MS_U32 AvgBlkX;
    MS_U32 AvgBlkY;
    MS_U32 u32SensorDelayValidStatsFrame;
} CusAeInitParam_t;

typedef struct
{
    MS_U32 Size;
    char sensor_id[32];
    MS_U32 shutter;
    MS_U32 shutter_step;
    MS_U32 shutter_min;
    MS_U32 shutter_max;
    MS_U32 sensor_gain;
    MS_U32 sensor_gain_min;
    MS_U32 sensor_gain_max;
    MS_U32 isp_gain;
    MS_U32 isp_gain_max;
    MS_U32 FNx10;
    MS_U32 fps;
    MS_U32 shutterHDRShort_step;
    MS_U32 shutterHDRShort_min;
    MS_U32 shutterHDRShort_max;
    MS_U32 sensor_gainHDRShort_min;
    MS_U32 sensor_gainHDRShort_max;
    MS_U32 AvgBlkX;
    MS_U32 AvgBlkY;
    MS_U32 u32SensorDelayValidStatsFrame;
} CusAEInitParam_t;

typedef struct
{
    MS_U8 nDevId;
    MS_U8 nCh;
} CusSync3AChanMap;

typedef struct
{
    MS_U32 Size;
    void *hist1;
    void *hist2;
    MS_U32 AvgBlkX;
    MS_U32 AvgBlkY;
    void *avgs;
    MS_U32 Shutter;
    MS_U32 SensorGain;
    MS_U32 IspGain;
    MS_U32 ShutterHDRShort;
    MS_U32 SensorGainHDRShort;
    MS_U32 IspGainHDRShort;
    MS_U32 PreAvgY;
    MS_U8 HDRCtlMode;
    MS_U32 FNx10;
    MS_U32 CurFPS;
    MS_U32 PreWeightY;
    MS_U8 nChGroupID;
    MS_U32 nChSync3AType;
    MS_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
} __attribute__((packed)) CusAEInfo_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 Shutter;
    MS_U32 SensorGain;
    MS_U32 IspGain;
    MS_U32 ShutterHdrShort;
    MS_U32 SensorGainHdrShort;
    MS_U32 IspGainHdrShort;
    MS_U32 u4BVx16384;
    MS_U32 AvgY;
    MS_U32 HdrRatio;
    MS_U32 FNx10;
    MS_U32 DebandFPS;
    MS_U32 WeightY;
} __attribute__((packed)) CusAEResult_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 AvgBlkX;
    MS_U32 AvgBlkY;
    MS_U32 CurRGain;
    MS_U32 CurGGain;
    MS_U32 CurBGain;
    void *avgs;
    MS_U8 HDRMode;
    void **pAwbStatisShort;
    MS_U32 u4BVx16384;
    MS_S32 WeightY;
    MS_U8 nChGroupID;
    MS_U32 nChSync3AType;
    MS_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
} __attribute__((packed)) CusAWBInfo_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 R_gain;
    MS_U32 G_gain;
    MS_U32 B_gain;
    MS_U32 ColorTmp;
} CusAwbOutput_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 R_gain;
    MS_U32 G_gain;
    MS_U32 B_gain;
    MS_U32 ColorTmp;
} CusAWBResult_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 MinPos;
    MS_U32 MaxPos;
    MS_U32 CurPos;
} __attribute__((packed)) CusAFInfo_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 NextPos;
} __attribute__((packed)) CusAfResult_t;

typedef struct
{
    MS_U32 u32SlaveAddr;
    MS_U32 u32RegLen;
    MS_U32 u32DataLen;
    MS_U32 u32I2cSpeed;
    MS_U32 u32Reg;
    MS_U32 u32Data;
} CusSensorI2cParam;

#endif
