#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "../drv_ms_rwcfg.h"
#include "../iford/iq_apiset.h"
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
    static unsigned int fcount;
    u32 uVar1;
    u32 uVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;

    MVar4 = input_param->AvgBlkX;
    MVar3 = input_param->AvgBlkY;
    output_param->Change = 0;
    output_param->i4BVx16384 = 0x4000;
    output_param->SensorGain = 0x1000;
    output_param->IspGain = 0x400;
    output_param->Shutter = 20000;
    uVar1 = 0;
    output_param->SensorGainHDR = 0x400;
    output_param->IspGainHDR = 0x400;
    output_param->ShutterHDR = 1000;
    for (uVar2 = 0; uVar2 != MVar3 * MVar4; uVar2 = uVar2 + 1)
        uVar1 = uVar1 + input_param->avgs[uVar2].y;
    uVar1 = ((u32)(uVar1) / (u32)(uVar2));
    output_param->AvgYx10 = uVar1 * 10;
    output_param->SensorGain = input_param->SensorGain;
    output_param->Shutter = input_param->Shutter;
    output_param->SensorGainHDR = input_param->SensorGainHDR;
    output_param->ShutterHDR = input_param->ShutterHDR;
    uVar2 = fcount + 1;
    if ((fcount & 3) != 0)
    {
        fcount = uVar2;
        return 0;
    }
    fcount = uVar2;
    if (uVar1 < 0x28)
    {
        uVar1 = input_param->Shutter;
        if (uVar1 < 0x8235)
        {
            uVar1 = uVar1 + (uVar1 * 10) / 100;
            if (uVar1 < 0x8236)
            {
                output_param->Shutter = uVar1;
            }
            else
                output_param->Shutter = 0x8235;
        }
        else
        {
            MVar3 = input_param->SensorGain + (input_param->SensorGain * 10) / 100;
            if (0xfa000 < MVar3)
                MVar3 = 0xfa000;
        LAB_6003a88c:
            output_param->SensorGain = MVar3;
        }
    }
    else if (uVar1 < 0x39)
    {
        if (uVar2 != 1)
            goto LAB_6003a858;
    }
    else
    {
        uVar1 = input_param->SensorGain;
        if (0x800 < uVar1)
        {
            MVar3 = uVar1 - (uVar1 * 10) / 100;
            if (MVar3 < 0x800)
                MVar3 = 0x800;
            goto LAB_6003a88c;
        }
        uVar1 = input_param->Shutter - (input_param->Shutter * 10) / 100;
        if (uVar1 < 0x96)
        {
            output_param->Shutter = 0x96;
        }
        else
            output_param->Shutter = uVar1;
    }
    output_param->Change = 1;
LAB_6003a858:
    output_param->SensorGainHDR = output_param->SensorGain;
    output_param->ShutterHDR = output_param->Shutter >> 4;
    return 0;
}

MS_S32 DrvAeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    *(u32 *)((int)Handle + 100) = (u32)init_param->shutter_min;
    *(MS_U32 *)((int)Handle + 0x6c) = init_param->shutter_max;
    *(u32 *)((int)Handle + 0x68) = (u32)init_param->sensor_gain_min;
    *(MS_U32 *)((int)Handle + 0x70) = init_param->sensor_gain_max;
    *(MS_U32 *)((int)Handle + 0x78) = init_param->isp_gain_max;
    *(MS_U32 *)((int)Handle + 0x74) = init_param->shutter_step;
    *(u32 *)((int)Handle + 0xdc) = (u32)init_param->shutterHDRShort_min;
    *(MS_U32 *)((int)Handle + 0xe4) = init_param->shutterHDRShort_max;
    *(u32 *)((int)Handle + 0xe0) = (u32)init_param->sensor_gainHDRShort_min;
    *(MS_U32 *)((int)Handle + 0xe8) = init_param->sensor_gainHDRShort_max;
    *(MS_U32 *)((int)Handle + 0xf0) = init_param->isp_gain_max;
    *(MS_U32 *)((int)Handle + 0xec) = init_param->shutterHDRShort_step;
    return 0;
}

MS_S32 DrvAeRelease(AeHandle Handle)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    if (ae_handle)
        CamOsMemRelease(ae_handle);

    return 0;
}

