#ifndef _GYRO_IOCTL_H_
#define _GYRO_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_gyro_datatype.h"

enum
{
    E_GYRO_CMD_SET_SAMPLERATE_DIV,
    E_GYRO_CMD_SET_GYRO_RANGE,
    E_GYRO_CMD_GET_GYRO_RANGE,
    E_GYRO_CMD_GET_GYRO_SENSITIVITY,
    E_GYRO_CMD_READ_GYRO_XYZ,
    E_GYRO_CMD_SET_ACCEL_RANGE,
    E_GYRO_CMD_GET_ACCEL_RANGE,
    E_GYRO_CMD_GET_ACCEL_SENSITIVITY,
    E_GYRO_CMD_READ_ACCEL_XYZ,
    E_GYRO_CMD_READ_TEMP,
    E_GYRO_CMD_ENABLE_DEV,
    E_GYRO_CMD_READ_FIFODATA,
    E_GYRO_CMD_MAX,
};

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

#define MI_GYRO_IOCTL_MAGIC 'i'
#define MI_GYRO_SET_SAMPLERATE_DIV _IOW(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_SET_SAMPLERATE_DIV, GYRO_SampleRateDiv_t)
#define MI_GYRO_SET_GYRO_RANGE _IOW(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_SET_GYRO_RANGE, GYRO_GyroRange_t)
#define MI_GYRO_GET_GYRO_RANGE _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_GET_GYRO_RANGE, GYRO_GyroRange_t)
#define MI_GYRO_GET_GYRO_SENSITIVITY _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_GET_GYRO_SENSITIVITY, GYRO_Sensitivity_t)
#define MI_GYRO_READ_GYRO_XYZ _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_READ_GYRO_XYZ, GYRO_GyroXYZ_t)
#define MI_GYRO_SET_ACCEL_RANGE _IOW(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_SET_ACCEL_RANGE, GYRO_AccelRange_t)
#define MI_GYRO_GET_ACCEL_RANGE _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_GET_ACCEL_RANGE, GYRO_AccelRange_t)
#define MI_GYRO_GET_ACCEL_SENSITIVITY _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_GET_ACCEL_SENSITIVITY, GYRO_Sensitivity_t)
#define MI_GYRO_READ_ACCEL_XYZ _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_READ_ACCEL_XYZ, GYRO_AccelXYZ_t)
#define MI_GYRO_READ_TEMP _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_READ_TEMP, GYRO_ReadTemp_t)
#define MI_GYRO_ENABLE_DEV _IOW(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_ENABLE_DEV, Gyro_EnableDev_t)
#define MI_GYRO_READ_FIFODATA _IOWR(MI_GYRO_IOCTL_MAGIC, E_GYRO_CMD_READ_FIFODATA, Gyro_ReadFifoData_t)

#endif
