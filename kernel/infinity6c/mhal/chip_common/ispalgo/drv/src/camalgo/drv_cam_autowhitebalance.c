#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../pub/isp_3a_if.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"

MS_S32 DrvDoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);
AwbHandle DrvAwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
MS_S32 DrvAwbRelease(AwbHandle Handle);

MS_S32 DrvDoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
{
    static MI_U32 count = 0;
    MI_U32 avg_r = 0;
    MI_U32 avg_g = 0;
    MI_U32 avg_b = 0;
    MI_U32 tar_rgain = 1024;
    MI_U32 tar_bgain = 1024;
    MI_U32 x = 0;
    MI_U32 y = 0;
    MI_U32 xStr = input_param->tBlock.u2BlkNum_x >> 2;
    MI_U32 xEnd = xStr + (input_param->tBlock.u2BlkNum_x >> 1);
    MI_U32 yStr = input_param->tBlock.u2BlkNum_y > 2 ? 1 : 0;
    MI_U32 yEnd = yStr + (input_param->tBlock.u2BlkNum_y >> 1);

    xStr = (xStr == 0) ? 1 : xStr;
    xEnd = (xEnd == 0) ? 2 : xEnd;
    yStr = (yStr == 0) ? 1 : yStr;
    yEnd = (yEnd == 0) ? 2 : yEnd;
    if (xEnd < xStr)
        xEnd = xStr + 1;

    output_param->tGain.nRgain = input_param->CurRgain;
    output_param->tGain.nGrgain = input_param->CurGgain;
    output_param->tGain.nGbgain = input_param->CurGgain;
    output_param->tGain.nBgain = input_param->CurBgain;
    output_param->Change = 1;
    output_param->nColorTmp = 6000;

    if (++count % 4 != 1)
        return 1;

    for (y = yStr; y != yEnd; ++y)
    {
        for (x = xStr; x < xEnd; ++x)
        {
            avg_r += input_param->pAwbStatis->Avgs[y * input_param->tBlock.u2BlkNum_x + x].uAvgR;
            avg_g += input_param->pAwbStatis->Avgs[y * input_param->tBlock.u2BlkNum_x + x].uAvgG;
            avg_b += input_param->pAwbStatis->Avgs[y * input_param->tBlock.u2BlkNum_x + x].uAvgB;
        }
    }

    x = (xEnd - xStr) * (y - yStr);
    avg_r = (avg_r < x) ? 1 : avg_r / x;
    avg_g = (avg_g < x) ? 1 : avg_g / x;
    avg_b = (avg_b < x) ? 1 : avg_b / x;

    tar_rgain = (avg_g * 1024) / avg_r;
    tar_bgain = (avg_g * 1024) / avg_b;

    if (tar_rgain > input_param->CurRgain)
    {
        if (tar_rgain - input_param->CurRgain < 384)
            output_param->tGain.nRgain = tar_rgain;
        else
            output_param->tGain.nRgain = input_param->CurRgain + (tar_rgain - input_param->CurRgain) / 10;
    }
    else
    {
        if (input_param->CurRgain - tar_rgain < 384)
            output_param->tGain.nRgain = tar_rgain;
        else
            output_param->tGain.nRgain = input_param->CurRgain - (input_param->CurRgain - tar_rgain) / 10;
    }

    if (tar_bgain > input_param->CurBgain)
    {
        if (tar_bgain - input_param->CurBgain < 384)
            output_param->tGain.nBgain = tar_bgain;
        else
            output_param->tGain.nBgain = input_param->CurBgain + (tar_bgain - input_param->CurBgain) / 10;
    }
    else
    {
        if (input_param->CurBgain - tar_bgain < 384)
            output_param->tGain.nBgain = tar_bgain;
        else
            output_param->tGain.nBgain = input_param->CurBgain - (input_param->CurBgain - tar_bgain) / 10;
    }

    output_param->Change = 1;
    output_param->tGain.nGrgain = 1024;
    output_param->tGain.nGbgain = 1024;

    if (count == 1)
    {
        output_param->tGain.nRgain = tar_rgain;
        output_param->tGain.nBgain = tar_bgain;
    }

    return 1;
}

AwbHandle DrvAwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)CamOsMemCalloc(1, sizeof(cam_awb_handle_t));

    if (awb_handle == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
    }

    pOutput->tGain.nRgain = pInput->InitRgain;
    pOutput->tGain.nGrgain = pInput->InitGgain;
    pOutput->tGain.nGbgain = pInput->InitGgain;
    pOutput->tGain.nBgain = pInput->InitBgain;

    return (AwbHandle)awb_handle;
}

MS_S32 DrvAwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle)
        CamOsMemRelease(awb_handle);

    return 0;
}
