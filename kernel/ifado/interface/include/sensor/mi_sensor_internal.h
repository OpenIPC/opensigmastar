#ifndef _INTERFACE_INCLUDE_SENSOR_MI_SENSOR_INTERNAL_H_
#define _INTERFACE_INCLUDE_SENSOR_MI_SENSOR_INTERNAL_H_

#include "../../../impl/sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../impl/sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "cam_os_wrapper.h"
#include "drv_ss_cus_sensor.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct mi_sensor_internal_apis_s
{
    MI_S32 (*mi_sensor_GetSwitchSensorId)(MI_U32, MI_U32 *);
    MI_S32 (*mi_sensor_SwitchSensor)(MI_U32, MI_U32);
    MI_S32 (*mi_sensor_GetCurRes)(MI_U32, MI_U8 *, MI_SNR_Res_t *);
    MI_S32 (*mi_sensor_GetSnrInfo)(MI_U32, MI_SNR_INTERNAL_Info_t *);
    MI_S32 (*DRV_SENSOR_IF_Exist)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_Init)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_DeInit)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_SetUs)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_GetUs)(MI_U32, MI_U32 *);
    MI_U32 (*DRV_SENSOR_IF_TryShutter)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_SetGain)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_GetGain)(MI_U32, MI_U32 *);
    MI_U32 (*DRV_SENSOR_IF_TryGain)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_AeNotify)(MI_U32, SensorNotifyType_e);
    void (*DRV_SENSOR_IF_FrameEndNotify)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_GetInfo)(MI_U32, MI_SNR_PADInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_GetPlaneMode)(MI_U32, MI_U8 *);
    MI_S32 (*DRV_SENSOR_IF_GetPlaneInfo)(MI_U32, MI_U32, MI_SNR_PlaneInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_GetPlaneInfoByChn)(MI_U32, SensorPlaneInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_SetFPS)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_GetFPS)(MI_U32, MI_U32 *);
    MI_S32 (*DRV_SENSOR_IF_SetOrien)(MI_U32, MI_BOOL, MI_BOOL);
    MI_S32 (*DRV_SENSOR_IF_GetOrien)(MI_U32, MI_BOOL *, MI_BOOL *);
    MI_S32 (*DRV_SENSOR_IF_I2cRead)(MI_U32, SensorI2cParam_t *);
    MI_S32 (*DRV_SENSOR_IF_I2cWrite)(MI_U32, const SensorI2cParam_t *);
    MI_S32 (*DRV_SENSOR_IF_EarlyInitSync)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_EarlyInitStreamOn)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_ShowInfo)(void *);
    MI_S32 (*DRV_SENSOR_IF_ExSensorConvertMclk)(MI_U32);
    int (*DRV_SENSOR_IF_SetAnaLaneSelect)(MI_U32, MI_U32, unsigned char *);
    int (*DRV_SENSOR_IF_SetAnaLaneSwap)(MI_U32, MI_U32, unsigned char *);
    int (*DRV_SENSOR_IF_SetExternalConfig)(int, int, MI_SYSCFG_SENSOR_ExternalConfig_t *);
    void (*DRV_SENSOR_IF_GetParllelPinPol)(u32, u32 *, u32 *);
    u32 (*DRV_SENSOR_IF_GetParallelPinMsbShift)(u32);
    int (*DRV_SENSOR_IF_SetDev2SnrPadMap)(u8, u8, u8, u8);
    int (*DRV_SENSOR_IF_Dev2SnrPadId)(u8, u8, u8 *, u8 *);
    u32 (*DRV_SENSOR_IF_GetDevIdBySnrPadId)(u32);
    int (*DRV_SENSOR_IF_SnrPad2GroupId)(u8, u8 *, u8 *);
    int (*DRV_SENSOR_IF_SetVifSetIoPad)(u32, CUS_SENIF_BUS, u32);
    void (*DRV_SENSOR_IF_SkipFrameCbRegister)(vif_to_sensorif_callback_t);
    void (*DRV_SENSOR_IF_SkipFrameCbUnRegister)(void);
    MI_S32 (*mi_sensor_GetSnrPmStatus)(MI_SNR_PADID, MI_U32 *);
    MI_S32 (*mi_sensor_PreSuspend)(MI_SNR_PADID);
    MI_S32 (*mi_sensor_ExitPreSuspend)(MI_SNR_PADID, MI_BOOL);
    MI_S32 (*DRV_SENSOR_IF_GetUserDefInfo)(MI_U32, CUS_UserDefSnrInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_SetISPConverStatus)(MI_U32, MI_BOOL);
    MI_S32 (*DRV_SENSOR_IF_VcmSetPos)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_VcmGetCurPos)(MI_U32, MI_U32 *);
    MI_S32 (*DRV_SENSOR_IF_VcmGetMinMaxPos)(MI_U32, MI_U32 *, MI_U32 *);
    void (*DRV_SENSOR_IF_FrameStartNotify)(MI_U32, void *);
};

typedef struct mi_sensor_internal_apis_s mi_sensor_internal_apis_t;

extern mi_sensor_internal_apis_t g_mi_sensor_internal_apis;

#endif
