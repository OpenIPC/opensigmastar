#ifndef _MI_SENSOR_INTERNAL_H_
#define _MI_SENSOR_INTERNAL_H_

typedef struct DRV_SENSOR_MiSnrInfo_s MI_SNR_INTERNAL_Info_t;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfig_s MI_SYSCFG_SENSOR_ExternalConfig_t;
typedef struct mi_sensor_internal_apis_s mi_sensor_internal_apis_t;
typedef struct DRV_SENSOR_VifToSensorifCallback_s vif_to_sensorif_callback_t;

#include "cam_os_wrapper.h"
#include "drv_sensor_if.h"
#include "drv_ss_cus_sensor.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct mi_sensor_internal_apis_s
{
    MI_S32 (*mi_sensor_GetSwitchSensorId)(MI_U32, MI_U32 *);
    MI_S32 (*mi_sensor_SwitchSensor)(MI_U32, MI_U32);
    MI_S32 (*mi_sensor_GetCurRes)(MI_U32, MI_U8 *, MI_SNR_Res_t *);
    MI_S32 (*mi_sensor_GetSnrInfo)(MI_U32, MI_SNR_INTERNAL_Info_t *);
    MI_S32 (*mi_sensor_RegisterSensorFSCb)(void *, void *);
    MI_S32 (*mi_sensor_UnRegisterSensorFSCb)(void);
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
    void (*DRV_SENSOR_IF_SkipFrameCbRegister)(vif_to_sensorif_callback_t);
    void (*DRV_SENSOR_IF_SkipFrameCbUnRegister)(void);
    MI_S32 (*DRV_SENSOR_IF_SetAwbGain)(u32, u32, u32, u32, u8 *);
    MI_S32 (*DRV_SENSOR_IF_SetAwbGainRatio)(u32, u32, u32, u32);
    MI_S32 (*mi_sensor_GetSnrPmStatus)(MI_SNR_PADID, MI_U32 *);
    MI_S32 (*mi_sensor_PreSuspend)(MI_SNR_PADID);
    MI_S32 (*mi_sensor_ExitPreSuspend)(MI_SNR_PADID);
    MI_S32 (*DRV_SENSOR_IF_GetUserDefInfo)(MI_U32, CUS_UserDefSnrInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_SetISPConverStatus)(MI_U32, MI_BOOL);
    MI_S32 (*DRV_SENSOR_IF_VcmSetPos)(MI_U32, MI_U32);
    MI_S32 (*DRV_SENSOR_IF_VcmGetCurPos)(MI_U32, MI_U32 *);
    MI_S32 (*DRV_SENSOR_IF_VcmGetMinMaxPos)(MI_U32, MI_U32 *, MI_U32 *);
    void (*DRV_SENSOR_IF_FrameStartNotify)(MI_U32, void *);
    MI_S32 (*DRV_SENSOR_IF_GetCsiRecvSize)(MI_U32, MI_U32 *, MI_U32 *, MI_BOOL);
    MI_S32 (*DRV_SENSOR_IF_SetHdrType)(MI_U32, CUS_HDR_MODE);
    MI_S32 (*DRV_SENSOR_IF_GetHdrCap)(MI_U32, MI_U32 *);
    MI_S32 (*DRV_SENSOR_IF_GetHDRCompCurve)(u32, SensorCompCurveInfo_t *);
    MI_S32 (*DRV_SENSOR_IF_GetHDRCompCurveTab)(u32, SensorCompCurveTab_t *);
    MI_U32 (*DRV_SENSOR_IF_GetShutterGainShare)(MI_U32);
    MI_S32 (*DRV_SENSOR_IF_SetRegToSnrDirect)(MI_U32, void *);
    MI_S32 (*DRV_SENSOR_IF_GetTempInfo)(MI_U32, MI_U32 *);
};

typedef struct mi_sensor_internal_apis_s mi_sensor_internal_apis_t;

extern mi_sensor_internal_apis_t g_mi_sensor_internal_apis;

#endif
