#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../pub/isp_3a_if.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"

AeHandle DrvAeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DrvDoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DrvAeRelease(AeHandle Handle);

AeHandle DrvAeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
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
    MI_U32 HDR_Ratio = 16;

    output_param->Change = 0;
    output_param->i4BVx16384 = 16384;
    output_param->SensorGain = 4096;
    output_param->IspGain = 1024;
    output_param->Shutter = 20000;
    output_param->SensorGainHDR = 1024;
    output_param->IspGainHDR = 1024;
    output_param->ShutterHDR = 1000;

    for (n = 0; n < max; ++n)
    {
        avg += input_param->avgs[n].y;
    }
    avg /= max;

    output_param->AvgYx10 = avg * 10;
    output_param->SensorGain = input_param->SensorGain;
    output_param->Shutter = input_param->Shutter;
    output_param->SensorGainHDR = input_param->SensorGainHDR;
    output_param->ShutterHDR = input_param->ShutterHDR;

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

    output_param->SensorGainHDR = output_param->SensorGain;
    output_param->ShutterHDR = output_param->Shutter / HDR_Ratio;

    return 0;
}

MS_S32 DrvAeRelease(AeHandle Handle)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    if (ae_handle)
        CamOsMemRelease(ae_handle);

    return 0;
}
