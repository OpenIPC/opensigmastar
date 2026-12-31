#ifndef _AE_EXPO_TBL_H_
#define _AE_EXPO_TBL_H_

#include "MsTypes.h"

typedef struct
{
    u32 u4FNumx10;
    u32 u4USec;
    u32 u4TotalGain;
    u32 u4SensorGain;
} AE_EXPO_POINT;

typedef struct
{
    u32 u4NumPoints;
    u32 u4MinISPGain;
    u32 u4MinSensorGain;
    u32 u4MinUSec;
    u32 u4MaxISPGain;
    u32 u4MaxSensorGain;
    u32 u4MaxUSec;
    AE_EXPO_POINT ExpoTbl[16];
} AE_EXPO_TBL;

#endif
