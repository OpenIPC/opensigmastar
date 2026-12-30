#ifndef _GYRO_IOCTL_H_
#define _GYRO_IOCTL_H_

#include <sys/ioctl.h>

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

#define MI_GYRO_GYRO_SENSOR_SET_SAMPLE_RATE_DIV   _IOW('i', 0, GYRO_SampleRateDiv_t)
#define MI_GYRO_GYRO_SENSOR_SET_GYRO_RANGE        _IOW('i', 1, GYRO_GyroRange_t)
#define MI_GYRO_GYRO_SENSOR_GET_GYRO_RANGE        _IOWR('i', 2, GYRO_GyroRange_t)
#define MI_GYRO_GYRO_SENSOR_GET_GYRO_SENSITIVITY  _IOWR('i', 3, GYRO_Sensitivity_t)
#define MI_GYRO_GYRO_SENSOR_READ_GYRO_XYZ         _IOWR('i', 4, GYRO_GyroXYZ_t)
#define MI_GYRO_GYRO_SENSOR_SET_ACCEL_RANGE       _IOW('i', 5, GYRO_AccelRange_t)
#define MI_GYRO_GYRO_SENSOR_GET_ACCEL_RANGE       _IOWR('i', 6, GYRO_AccelRange_t)
#define MI_GYRO_GYRO_SENSOR_GET_ACCEL_SENSITIVITY _IOWR('i', 7, GYRO_Sensitivity_t)
#define MI_GYRO_GYRO_SENSOR_READ_ACCEL_XYZ        _IOWR('i', 8, GYRO_AccelXYZ_t)
#define MI_GYRO_GYRO_SENSOR_READ_TEMP             _IOWR('i', 9, GYRO_ReadTemp_t)
#define MI_GYRO_GYRO_SENSOR_ENABLE_DEV            _IOW('i', 10, Gyro_EnableDev_t)
#define MI_GYRO_GYRO_SENSOR_READ_FIFO_DATA        _IOWR('i', 11, Gyro_ReadFifoData_t)

#endif
