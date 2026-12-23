#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/sensorif/mhal_sensorif_datatype.h"
#include "../../mhal/include/sensorif/mhal_sensorif.h"

MI_BOOL mi_sensor_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 *pu32SensorId);
MI_BOOL mi_sensor_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 u32SensorId);
MI_BOOL mi_sensor_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MI_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes);

MI_BOOL mi_sensor_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 *pu32SensorId)
{
    MI_BOOL bRet = TRUE;

    if (MHal_SNR_GetSwitchSensorId(eSNRPADId, pu32SensorId) != 0)
    {
        bRet = FALSE;
    }

    return bRet;
}

MI_BOOL mi_sensor_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MI_U32 u32SensorId)
{
    MI_BOOL bRet = TRUE;

    if (MHal_SNR_SwitchSensor(eSNRPADId, u32SensorId) != 0)
    {
        bRet = FALSE;
    }

    return bRet;
}

MI_BOOL mi_sensor_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MI_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes)
{
    MI_BOOL bRet = TRUE;

    if (MHal_SNR_GetCurRes(eSNRPADId, u8CurResIdx, pstCurRes) != 0)
    {
        bRet = FALSE;
    }

    return bRet;
}
