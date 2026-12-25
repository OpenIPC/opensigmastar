#include "../../../common/hal_common/mhal_common.h"
#include "mi_common_datatype.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/iq_apiset.h"
#include "../isp_3a_if.h"
#include "../drv_cam_autoexposure_simple.h"
#include "cam_os_wrapper.h"

AeHandle DrvAeInit(ISP_CFG_BUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DrvDoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DrvAeRelease(AeHandle Handle);
MS_S32 DrvAeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

AeHandle DrvAeInit(ISP_CFG_BUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)CamOsMemCalloc(1, sizeof(cam_ae_handle_t));

    return (AeHandle)ae_handle;
}

MS_S32 DrvDoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param)
{
    int AE_period = 4;
    static unsigned int fcount = 0;
    unsigned int max = input_param->AvgBlkX * input_param->AvgBlkY;
    unsigned int avg = 0;
    unsigned int n = 0;
    MI_U32 y_lower = 40;
    MI_U32 y_upper = 56;
    MI_U32 change_ratio = 10;
    MI_U32 Gain_Min = 1024 * 2;
    MI_U32 Gain_Max = 1024 * 1000;
    MI_U32 Shutter_Min = 150;
    MI_U32 Shutter_Max = 33333;

    output_param->Change = 0;
    output_param->i4BVx16384 = 16384;
    output_param->SensorGain = 4096;
    output_param->IspGain = 1024;
    output_param->Shutter = 20000;

    for (n = 0; n < max; ++n)
    {
        avg += input_param->avgs[n].y;
    }
    if (max != 0)
    {
        avg /= max;
    }

    output_param->AvgYx10 = avg * 10;
    output_param->SensorGain = input_param->SensorGain;
    output_param->Shutter = input_param->Shutter;

    if (++fcount % AE_period != 1)
    {
        return 0;
    }

    if (avg < y_lower)
    {
        if (input_param->Shutter < Shutter_Max)
        {
            output_param->Shutter = input_param->Shutter + input_param->Shutter * change_ratio / 100;
            if (output_param->Shutter > Shutter_Max)
                output_param->Shutter = Shutter_Max;
        }
        else
        {
            output_param->SensorGain = input_param->SensorGain + input_param->SensorGain * change_ratio / 100;
            if (output_param->SensorGain > Gain_Max)
                output_param->SensorGain = Gain_Max;
        }
        output_param->Change = 1;
    }
    else if (avg > y_upper)
    {
        if (input_param->SensorGain > Gain_Min)
        {
            output_param->SensorGain = input_param->SensorGain - input_param->SensorGain * change_ratio / 100;
            if (output_param->SensorGain < Gain_Min)
                output_param->SensorGain = Gain_Min;
        }
        else
        {
            output_param->Shutter = input_param->Shutter - input_param->Shutter * change_ratio / 100;
            if (output_param->Shutter < Shutter_Min)
                output_param->Shutter = Shutter_Min;
        }
        output_param->Change = 1;
    }
    else if (fcount == 1)
    {
        output_param->Change = 1;
    }


    return 0;
}

MS_S32 DrvAeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    ae_handle->strPlainLongExpo.u4HWSensorMinUS = init_param->shutter_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxUS = init_param->shutter_max;
    ae_handle->strPlainLongExpo.u4HWSensorMinGain = init_param->sensor_gain_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxGain = init_param->sensor_gain_max;
    ae_handle->strPlainLongExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainLongExpo.u4HWSensorShutterStepNS = init_param->shutter_step;

    return 0;
}

MS_S32 DrvAeRelease(AeHandle Handle)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    if (ae_handle)
        CamOsMemRelease(ae_handle);

    return 0;
}

