#define MI_MODULE_NAME "gyro"

#include "mi_common_datatype.h"
#include "mi_gyro_datatype.h"
#include "mi_gyro.h"
#include "mi_syscall.h"
#include "gyro_ioctl.h"

MI_MODULE_DEFINE()

int GyroSensor_SetSampleRateDiv(MI_U8 u8DevId, MI_U8 u8Div)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_SampleRateDiv_t stSetSampleRate;

    memset(&stSetSampleRate, 0, sizeof(GYRO_SampleRateDiv_t));
    stSetSampleRate.u8Devid = u8DevId;
    stSetSampleRate.u8Div = u8Div;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_SET_SAMPLE_RATE_DIV, &stSetSampleRate);
    return s32Ret;
}

int GyroSensor_SetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e eFullScaleRange)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_GyroRange_t stSetGyroRange;

    memset(&stSetGyroRange, 0, sizeof(GYRO_GyroRange_t));
    stSetGyroRange.u8Devid = u8DevId;
    stSetGyroRange.eGyroRange = eFullScaleRange;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_SET_GYRO_RANGE, &stSetGyroRange);
    return s32Ret;
}

int GyroSensor_GetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e *peFullScaleRange)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_GyroRange_t stGetGyroRange;

    memset(&stGetGyroRange, 0, sizeof(GYRO_GyroRange_t));
    stGetGyroRange.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_GET_GYRO_RANGE, &stGetGyroRange);
    *peFullScaleRange = stGetGyroRange.eGyroRange;
    return s32Ret;
}

int GyroSensor_GetGyroSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_Sensitivity_t stGetGyroSemsitivity;

    memset(&stGetGyroSemsitivity, 0, sizeof(GYRO_Sensitivity_t));
    stGetGyroSemsitivity.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_GET_GYRO_SENSITIVITY, &stGetGyroSemsitivity);
    *pu16SensitivityDen = stGetGyroSemsitivity.u16SensitivityDen;
    *pu16SensitivityMol = stGetGyroSemsitivity.u16SensitivityMol;
    return s32Ret;
}

int GyroSensor_ReadGyro_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_GyroXYZ_t stReadGyroXyz;

    memset(&stReadGyroXyz, 0, sizeof(GYRO_GyroXYZ_t));
    stReadGyroXyz.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_READ_GYRO_XYZ, &stReadGyroXyz);
    *ps16X = stReadGyroXyz.s16x;
    *ps16Y = stReadGyroXyz.s16y;
    *ps16Z = stReadGyroXyz.s16z;
    return s32Ret;
}

int GyroSensor_SetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e eFullScaleRange)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_AccelRange_t stSetAccelRange;

    memset(&stSetAccelRange, 0, sizeof(GYRO_AccelRange_t));
    stSetAccelRange.u8Devid = u8DevId;
    stSetAccelRange.eAccelRange = eFullScaleRange;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_SET_ACCEL_RANGE, &stSetAccelRange);
    return s32Ret;
}

int GyroSensor_GetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e *peFullScaleRange)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_AccelRange_t stGetAccelRange;

    memset(&stGetAccelRange, 0, sizeof(GYRO_AccelRange_t));
    stGetAccelRange.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_GET_ACCEL_RANGE, &stGetAccelRange);
    *peFullScaleRange = stGetAccelRange.eAccelRange;
    return s32Ret;
}

int GyroSensor_GetAccelSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_Sensitivity_t stGetAccelSensitivity;

    memset(&stGetAccelSensitivity, 0, sizeof(GYRO_Sensitivity_t));
    stGetAccelSensitivity.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_GET_ACCEL_SENSITIVITY, &stGetAccelSensitivity);
    *pu16SensitivityDen = stGetAccelSensitivity.u16SensitivityDen;
    *pu16SensitivityMol = stGetAccelSensitivity.u16SensitivityMol;
    return s32Ret;
}

int GyroSensor_ReadAccel_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_AccelXYZ_t stReadAccelXYZ;

    memset(&stReadAccelXYZ, 0, sizeof(GYRO_AccelXYZ_t));
    stReadAccelXYZ.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_READ_ACCEL_XYZ, &stReadAccelXYZ);
    *ps16X = stReadAccelXYZ.s16x;
    *ps16Y = stReadAccelXYZ.s16y;
    *ps16Z = stReadAccelXYZ.s16z;
    return s32Ret;
}

int GyroSensor_ReadTemp(MI_U8 u8DevId, MI_S16 *s16Temp)
{
    MI_S32 s32Ret = MI_ERR_ID;
    GYRO_ReadTemp_t stReadTemp;

    memset(&stReadTemp, 0, sizeof(GYRO_ReadTemp_t));
    stReadTemp.u8Devid = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_READ_TEMP, &stReadTemp);
    *s16Temp = stReadTemp.s16temp;
    return s32Ret;
}

int GyroSensor_EnableDev(MI_U8 u8DevId, MI_BOOL bEnFifoMode, MI_U8 u8FifoModeType)
{
    MI_S32 s32Ret = MI_ERR_ID;
    Gyro_EnableDev_t stEnableDev;

    memset(&stEnableDev, 0, sizeof(Gyro_EnableDev_t));
    stEnableDev.u8Devid = u8DevId;
    stEnableDev.bEnFifoMode = bEnFifoMode;
    stEnableDev.u8FifoModeType = u8FifoModeType;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_ENABLE_DEV, &stEnableDev);
    return s32Ret;
}

int GyroSensor_ReadFifoData(MI_U8 u8DevId, MI_U16 *pu16FifoCnt, MI_U8 *pu8Data)
{
    MI_S32 s32Ret = MI_ERR_ID;
    Gyro_ReadFifoData_t stReadFifoData;

    memset(&stReadFifoData, 0, sizeof(Gyro_ReadFifoData_t));
    stReadFifoData.u8DevId = u8DevId;
    s32Ret = MI_SYSCALL(MI_GYRO_GYRO_SENSOR_READ_FIFO_DATA, &stReadFifoData);
    *pu16FifoCnt = stReadFifoData.u16FifoCnt;
    memcpy(pu8Data, stReadFifoData.u8Data, 512);
    return s32Ret;
}

MI_S32 MI_Gyro_InitDev(MI_Gyro_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_Gyro_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
