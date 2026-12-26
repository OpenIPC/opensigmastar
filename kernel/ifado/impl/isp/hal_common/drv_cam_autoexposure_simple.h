#ifndef _IMPL_ISP_HAL_COMMON_DRV_CAM_AUTOEXPOSURE_SIMPLE_H_
#define _IMPL_ISP_HAL_COMMON_DRV_CAM_AUTOEXPOSURE_SIMPLE_H_

#include "isp_3a_if.h"

#include "../../common/hal_common/mhal_common.h"
#include "ifado/iq_apiset.h"

typedef struct
{
    MS_U32 u4SensorGain;
    MS_U32 u4PrevSensorGain;
    MS_U32 u4ISPGain;
    MS_U32 u4PrevISPGain;
    MS_U32 u4TotalGain;
    MS_U32 u4PrevTotalGain;
    MS_U32 u4SensorUSec;
    MS_U32 u4PrevSensorUSec;
    MS_U16 u2Fnx10;
    MS_U16 u2PrevFnx10;
    MS_U64 u8PrevTotalEnergy;
    MS_U64 u8TargetTotalEnergy;
    MS_U32 u4ShutterStepGain;
    MS_CAM_BOOL bLimited;
    MS_U16 u2HWMinAperture;
    MS_U16 u2HWMaxAperture;
    MS_U32 u4MinISPGain;
    MS_U32 u4MinSensorGain;
    MS_U32 u4MinShutter;
    MS_U32 u4MaxISPGain;
    MS_U32 u4MaxSensorGain;
    MS_U32 u4MaxShutter;
    MS_U32 u4HWSensorMinUS;
    MS_U32 u4HWSensorMinGain;
    MS_U32 u4HWSensorMaxUS;
    MS_U32 u4HWSensorMaxGain;
    MS_U32 u4HWSensorShutterStepNS;
    MS_U32 u4HWISPMaxGain;
} AE_EXPOVAL;

struct __cam_ae_handle_t
{
    MS_U8 dummy;
    AE_EXPOVAL strPlainLongExpo;
    AE_EXPOVAL strPlainShortExpo;
};

typedef struct __cam_ae_handle_t cam_ae_handle_t;

AeHandle DrvAeInit(ISP_CFG_BUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DrvAeRelease(AeHandle Handle);
MS_S32 DrvAeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

#endif
