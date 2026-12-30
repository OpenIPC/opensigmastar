#ifndef _MI_GYRO_IMPL_H_
#define _MI_GYRO_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_gyro_datatype.h"

int GyroSensor_IMPL_SetSampleRateDiv(MI_U8 u8DevId, MI_U8 u8Div);

int GyroSensor_IMPL_SetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e eFullScaleRange);

int GyroSensor_IMPL_GetGyroRange(MI_U8 u8DevId, GyroSensorGyroRange_e *peFullScaleRange);

int GyroSensor_IMPL_GetGyroSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol);

int GyroSensor_IMPL_ReadGyro_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z);

int GyroSensor_IMPL_SetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e eFullScaleRange);

int GyroSensor_IMPL_GetAccelRange(MI_U8 u8DevId, GyroSensorAccelRange_e *peFullScaleRange);

int GyroSensor_IMPL_GetAccelSensitivity(MI_U8 u8DevId, MI_U16 *pu16SensitivityDen, MI_U16 *pu16SensitivityMol);

int GyroSensor_IMPL_ReadAccel_XYZ(MI_U8 u8DevId, MI_S16 *ps16X, MI_S16 *ps16Y, MI_S16 *ps16Z);

int GyroSensor_IMPL_ReadTemp(MI_U8 u8DevId, MI_S16 *s16Temp);

int GyroSensor_IMPL_EnableDev(MI_U8 u8DevId, MI_BOOL bEnFifoMode, MI_U8 u8FifoModeType);

int GyroSensor_IMPL_ReadFifoData(MI_U8 u8DevId, MI_U16 *pu16FifoCnt, MI_U8 *pu8Data);

MI_S32 Gyro_Icg20660_Init(void);

MI_S32 Gyro_Icg20660_Deinit(void);

#endif
