#ifndef _MI_GYRO_DATATYPE_H_
#define _MI_GYRO_DATATYPE_H_

#include "mi_common_datatype.h"
#include <cam_os_wrapper.h>

#define FIFO_MAX_CNT (512)

typedef enum
{
    E_GYROSENSOR_ALL_ACCEL_FIFO_EN = 8,
    E_GYROSENSOR_ZG_FIFO_EN = 16,
    E_GYROSENSOR_YG_FIFO_EN = 32,
    E_GYROSENSOR_XG_FIFO_EN = 64,
    E_GYROSENSOR_TEMP_FIFO_EN = 128,
    E_GYROSENSOR_FIFO_MAX_EN = 255,
} GyroSensorEnFifoMode_e;

typedef enum
{
    E_GYROSENSOR_GYRO_RANGE_125,
    E_GYROSENSOR_GYRO_RANGE_250 = 8,
    E_GYROSENSOR_GYRO_RANGE_500 = 16,
    E_GYROSENSOR_GYRO_RANGE_MASK = 24,
} GyroSensorGyroRange_e;

typedef enum
{
    E_GYROSENSOR_ACCEL_RANGE_2G,
    E_GYROSENSOR_ACCEL_RANGE_4G = 8,
    E_GYROSENSOR_ACCEL_RANGE_8G = 16,
    E_GYROSENSOR_ACCEL_RANGE_16G = 24,
} GyroSensorAccelRange_e;

typedef struct MI_Gyro_InitParam_s
{
    MI_U32 u32DevId;
    MI_U8 *u8Data;
} MI_Gyro_InitParam_t;

#endif
