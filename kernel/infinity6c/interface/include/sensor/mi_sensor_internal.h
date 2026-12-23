#ifndef _INTERFACE_INCLUDE_SENSOR_MI_SENSOR_INTERNAL_H_
#define _INTERFACE_INCLUDE_SENSOR_MI_SENSOR_INTERNAL_H_

#include "../../../mhal/include/common/mhal_common.h"
#include "../../../mhal/include/sensorif/mhal_sensorif_datatype.h"
#include "mi_common_datatype.h"

MI_BOOL mi_sensor_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 *pu32SensorId);

MI_BOOL mi_sensor_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 u32SensorId);

MI_BOOL mi_sensor_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MI_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes);

#endif
