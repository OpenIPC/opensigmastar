#ifndef _MI_GYRO_DATATYPE_H_
#define _MI_GYRO_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_ERR_GYRO_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_GYRO, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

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
