#ifndef _GYRO_IOCTL_H_
#define _GYRO_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_gyro_datatype.h"

typedef struct GYRO_SampleRateDiv_s
{
    MI_U8 u8Devid;
    MI_U8 u8Div;
} GYRO_SampleRateDiv_t;

typedef struct GYRO_GyroRange_s
{
    MI_U8 u8Devid;
    GyroSensorGyroRange_e eGyroRange;
} GYRO_GyroRange_t;

typedef struct GYRO_Sensitivity_s
{
    MI_U8 u8Devid;
    MI_U16 u16SensitivityDen;
    MI_U16 u16SensitivityMol;
} GYRO_Sensitivity_t;

typedef struct GYRO_GyroXYZ_s
{
    MI_U8 u8Devid;
    MI_S16 s16x;
    MI_S16 s16y;
    MI_S16 s16z;
} GYRO_GyroXYZ_t;

typedef struct GYRO_AccelRange_s
{
    MI_U8 u8Devid;
    GyroSensorAccelRange_e eAccelRange;
} GYRO_AccelRange_t;

typedef struct GYRO_AccelXYZ_s
{
    MI_U8 u8Devid;
    MI_S16 s16x;
    MI_S16 s16y;
    MI_S16 s16z;
} GYRO_AccelXYZ_t;

typedef struct GYRO_ReadTemp_s
{
    MI_U8 u8Devid;
    MI_S16 s16temp;
} GYRO_ReadTemp_t;

typedef struct Gyro_EnableDev_s
{
    MI_U8 u8Devid;
    MI_BOOL bEnFifoMode;
    MI_U8 u8FifoModeType;
} Gyro_EnableDev_t;

typedef struct Gyro_ReadFifoData_s
{
    MI_U8 u8DevId;
    MI_U16 u16FifoCnt;
    MI_U8 u8Data[512];
} Gyro_ReadFifoData_t;

#endif
