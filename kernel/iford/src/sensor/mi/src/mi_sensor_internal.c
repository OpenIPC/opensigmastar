#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "sensor/mi_sensor_internal.h"
#include "../../drv/inc/sensorif/drv_sensor_if.h"

MI_S32 MI_SENSOR_IMPL_GetSnrPmStatus(MI_SNR_PADID ePADId, MI_U32 *pValue);

MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId);

MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId, MI_BOOL bReopen);

mi_sensor_internal_apis_t g_mi_sensor_internal_apis = {
    .mi_sensor_GetSwitchSensorId          = DRV_SENSOR_IF_GetCurSwitchId,
    .mi_sensor_SwitchSensor               = DRV_SENSOR_IF_SwitchId,
    .mi_sensor_GetCurRes                  = DRV_SENSOR_IF_GetCurRes,
    .mi_sensor_GetSnrInfo                 = DRV_SENSOR_IF_GetSnrInfo,
    .DRV_SENSOR_IF_Exist                  = DRV_SENSOR_IF_Exist,
    .DRV_SENSOR_IF_Init                   = DRV_SENSOR_IF_Init,
    .DRV_SENSOR_IF_DeInit                 = DRV_SENSOR_IF_DeInit,
    .DRV_SENSOR_IF_SetUs                  = DRV_SENSOR_IF_SetUs,
    .DRV_SENSOR_IF_GetUs                  = DRV_SENSOR_IF_GetUs,
    .DRV_SENSOR_IF_TryShutter             = DRV_SENSOR_IF_TryShutter,
    .DRV_SENSOR_IF_SetGain                = DRV_SENSOR_IF_SetGain,
    .DRV_SENSOR_IF_GetGain                = DRV_SENSOR_IF_GetGain,
    .DRV_SENSOR_IF_TryGain                = DRV_SENSOR_IF_TryGain,
    .DRV_SENSOR_IF_AeNotify               = DRV_SENSOR_IF_AeNotify,
    .DRV_SENSOR_IF_FrameEndNotify         = DRV_SENSOR_IF_FrameEndNotify,
    .DRV_SENSOR_IF_GetInfo                = DRV_SENSOR_IF_GetInfo,
    .DRV_SENSOR_IF_GetPlaneMode           = DRV_SENSOR_IF_GetPlaneMode,
    .DRV_SENSOR_IF_GetPlaneInfo           = DRV_SENSOR_IF_GetPlaneInfo,
    .DRV_SENSOR_IF_GetPlaneInfoByChn      = DRV_SENSOR_IF_GetPlaneInfoByChn,
    .DRV_SENSOR_IF_SetFPS                 = DRV_SENSOR_IF_SetFPS,
    .DRV_SENSOR_IF_GetFPS                 = DRV_SENSOR_IF_GetFPS,
    .DRV_SENSOR_IF_SetOrien               = DRV_SENSOR_IF_SetOrien,
    .DRV_SENSOR_IF_GetOrien               = DRV_SENSOR_IF_GetOrien,
    .DRV_SENSOR_IF_I2cRead                = DRV_SENSOR_IF_I2cRead,
    .DRV_SENSOR_IF_I2cWrite               = DRV_SENSOR_IF_I2cWrite,
    .DRV_SENSOR_IF_EarlyInitSync          = DRV_SENSOR_IF_EarlyInitSync,
    .DRV_SENSOR_IF_EarlyInitStreamOn      = DRV_SENSOR_IF_EarlyInitStreamOn,
    .DRV_SENSOR_IF_ShowInfo               = DRV_SENSOR_IF_ShowInfo,
    .DRV_SENSOR_IF_ExSensorConvertMclk    = DRV_SENSOR_IF_ExSensorConvertMclk,
    .DRV_SENSOR_IF_SetAnaLaneSelect       = DRV_SENSOR_IF_SetAnaLaneSelect,
    .DRV_SENSOR_IF_SetAnaLaneSwap         = DRV_SENSOR_IF_SetAnaLaneSwap,
    .DRV_SENSOR_IF_SetExternalConfig      = DRV_SENSOR_IF_SetExternalConfig,
    .DRV_SENSOR_IF_GetParllelPinPol       = DRV_SENSOR_IF_GetParllelPinPol,
    .DRV_SENSOR_IF_GetParallelPinMsbShift = DRV_SENSOR_IF_GetParallelPinMsbShift,
    .DRV_SENSOR_IF_SetDev2SnrPadMap       = NULL,
    .DRV_SENSOR_IF_Dev2SnrPadId           = DRV_SENSOR_IF_Dev2SnrPadId,
    .DRV_SENSOR_IF_GetDevIdBySnrPadId     = DRV_SENSOR_IF_GetDevIdBySnrPadId,
    .DRV_SENSOR_IF_SnrPad2GroupId         = DRV_SENSOR_IF_SnrPad2GroupId,
    .DRV_SENSOR_IF_SetVifSetIoPad         = _DRV_SENSOR_IF_SetVifSetIoPad,
    .DRV_SENSOR_IF_SkipFrameCbRegister    = _DRV_SENSOR_IF_Register_CallBack,
    .DRV_SENSOR_IF_SkipFrameCbUnRegister  = _DRV_SENSOR_IF_UnRegister_CallBack,
    .mi_sensor_GetSnrPmStatus             = MI_SENSOR_IMPL_GetSnrPmStatus,
    .mi_sensor_PreSuspend                 = MI_SENSOR_IMPL_PreSuspend,
    .mi_sensor_ExitPreSuspend             = MI_SENSOR_IMPL_ExitPreSuspend,
    .DRV_SENSOR_IF_GetUserDefInfo         = DRV_SENSOR_IF_GetUserDefInfo,
    .DRV_SENSOR_IF_SetISPConverStatus     = DRV_SENSOR_IF_SetISPConverStatus,
    .DRV_SENSOR_IF_VcmSetPos              = DRV_SENSOR_IF_VcmSetPos,
    .DRV_SENSOR_IF_VcmGetCurPos           = DRV_SENSOR_IF_VcmGetCurPos,
    .DRV_SENSOR_IF_VcmGetMinMaxPos        = DRV_SENSOR_IF_VcmGetMinMaxPos,
    .DRV_SENSOR_IF_FrameStartNotify       = DRV_SENSOR_IF_FrameStartNotify,
};
