#ifndef _GYRO_IOCTL_H_
#define _GYRO_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_gyro_datatype.h"

struct GYRO_SampleRateDiv_s
{
    MI_U8 u8Devid;
    MI_U8 u8Div;
};

typedef struct GYRO_SampleRateDiv_s GYRO_SampleRateDiv_t;

struct GYRO_GyroRange_s
{
    MI_U8 u8Devid;
    GyroSensorGyroRange_e eGyroRange;
};

typedef struct GYRO_GyroRange_s GYRO_GyroRange_t;

struct GYRO_Sensitivity_s
{
    MI_U8 u8Devid;
    MI_U16 u16SensitivityDen;
    MI_U16 u16SensitivityMol;
};

typedef struct GYRO_Sensitivity_s GYRO_Sensitivity_t;

struct GYRO_GyroXYZ_s
{
    MI_U8 u8Devid;
    MI_S16 s16x;
    MI_S16 s16y;
    MI_S16 s16z;
};

typedef struct GYRO_GyroXYZ_s GYRO_GyroXYZ_t;

struct GYRO_AccelRange_s
{
    MI_U8 u8Devid;
    GyroSensorAccelRange_e eAccelRange;
};

typedef struct GYRO_AccelRange_s GYRO_AccelRange_t;

struct GYRO_AccelXYZ_s
{
    MI_U8 u8Devid;
    MI_S16 s16x;
    MI_S16 s16y;
    MI_S16 s16z;
};

typedef struct GYRO_AccelXYZ_s GYRO_AccelXYZ_t;

struct GYRO_ReadTemp_s
{
    MI_U8 u8Devid;
    MI_S16 s16temp;
};

typedef struct GYRO_ReadTemp_s GYRO_ReadTemp_t;

struct Gyro_EnableDev_s
{
    MI_U8 u8Devid;
    MI_BOOL bEnFifoMode;
    MI_U8 u8FifoModeType;
};

typedef struct Gyro_EnableDev_s Gyro_EnableDev_t;

struct Gyro_ReadFifoData_s
{
    MI_U8 u8DevId;
    MI_U16 u16FifoCnt;
    MI_U8 u8Data[512];
};

typedef struct Gyro_ReadFifoData_s Gyro_ReadFifoData_t;

#endif
